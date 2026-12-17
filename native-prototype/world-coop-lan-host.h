#pragma once
#include "coop-lan-session.h"
#include "coop-lan-discovery.h"
#include <deque>
#include "world-coop-frame-capture.h"

inline void playCoopPingCue(WorldAudio& audio){
    using Ping=CoopWorldFrame::Ping;
    audio.play(Ping::SoundBank,Ping::SoundSample,Ping::SoundGain,64,Ping::SoundRate);
}

inline CoopWorldFrame::Mission coopMissionPresentation(const LevelSimulation& sim,
                                                        const SourceMissionSystems& systems,
                                                        const TrainingNarration& text){
    using Phase=CoopWorldFrame::Mission::Phase;
    CoopWorldFrame::Mission state;
    state.clock=uint32_t(systems.vm.clock);
    state.score=sim.missionScore.value;
    if(systems.winner>=0)state.phase=systems.winner==sim.playerCarrier.owner?Phase::Won:Phase::Lost;
    else if(sim.paused)state.phase=Phase::Paused;
    else if(!systems.control)state.phase=Phase::Briefing;
    if(!state.terminal()&&!text.text.empty()){
        state.narration=text.lastValue.substr(0,CoopWorldFrame::MaxNarration);
        state.shown=uint16_t(std::min(text.shown,state.narration.size()));
    }
    return state;
}

inline void captureCoopBriefingArrows(SourceMissionHighlights& highlights,CoopWorldFrame::Mission& mission){
    const auto& arrows=highlights.arrows;
    if(!arrows.enabled||!mission.openingCamera)return;
    for(size_t slot=0;slot<arrows.active.size()&&mission.arrows.size()<CoopWorldFrame::MaxBriefingArrows;++slot){
        if(!arrows.active[slot]||!arrows.requested(int(slot)))continue;
        MissionHighlightTarget target;
        if(!highlights.target(int(slot),target)||target.width<=0||target.height<=0)continue;
        if(!std::in_range<int16_t>(target.pose.x)||!std::in_range<int16_t>(target.pose.y)||
           !std::in_range<int16_t>(target.centerX)||!std::in_range<uint16_t>(target.width)||
           !std::in_range<uint16_t>(target.height))continue;
        mission.arrows.push_back({int16_t(target.pose.x),int16_t(target.pose.y),int16_t(target.centerX),
            uint16_t(target.width),uint16_t(target.height),uint8_t(arrows.frames[slot])});
    }
}

// Owns the network guest for one authoritative level. Poll on the simulation
// thread before publishing the native order queue. Destroy before native combat.
class CoopLanHost {
    struct AimContext {
        CarrierPlayerRuntime::TankSelection selection{};
        BodyTarget hit{};
        WorldActorLedger::Handle actor{};
    };
public:
    explicit CoopLanHost(SourceNativeCombat& combat) : combat_(combat) {
        combat_.sim.networkTankClick=[this]{applyGuestClick();};
        combat_.sim.coopSoundObserver=[this](const auto& event){recordSound(event);};
        combat_.sim.coopIntakePresentation=[this](auto effect,auto graphic,const auto& plan){
            recordIntake(effect,graphic,plan);
        };
        combat_.sim.coopSpriteBurstPresentation=[this](auto effect,auto graphic,const auto& plan){
            recordSpriteBurst(effect,graphic,plan);
        };
    }
    ~CoopLanHost() { combat_.sim.networkTankClick={}; combat_.sim.coopSoundObserver={}; combat_.sim.coopIntakePresentation={}; combat_.sim.coopSpriteBurstPresentation={}; close(); }
    CoopLanHost(const CoopLanHost&) = delete;
    CoopLanHost& operator=(const CoopLanHost&) = delete;

    std::function<void()> pingSound;
    bool pingPlayer(int player,int32_t x,int32_t z){
        auto& sim=combat_.sim;
        if(player<0||player>1||sim.paused||!guestGeneration()||
           !sim.nativeCarrierCommandsAllowed(player))return false;
        const int32_t edge=(sim.physics.world.dimension-1)*65536;
        if(x<0||z<0||x>=edge||z>=edge)return false;
        const uint64_t now=SDL_GetTicks();
        pings_[player]={++pingSerial_,x,z,0};
        pingStarts_[player]=now;
        if(pingSound)pingSound();
        return true;
    }
    std::array<CoopWorldFrame::Ping,2> pings()const{
        auto visible=pings_;
        const uint64_t now=SDL_GetTicks();
        for(size_t i=0;i<visible.size();++i){
            const auto age=now-pingStarts_[i];
            if(!visible[i].serial||age>=CoopWorldFrame::Ping::WorldMs)visible[i]={};
            else visible[i].age=uint16_t(age);
        }
        return visible;
    }

    bool listen(uint16_t port, uint64_t epoch, const CoopLanSession::ContentId& content,
                uint32_t bind = ENET_HOST_ANY) {
        close();
        if (combat_.coop.epoch) return false;
        const int level = combat_.sim.level.def.index;
        const int faction = combat_.sim.playerCarrier.owner;
        if (level < 0 || level >= 24 || faction < 0 || faction >= 4)
            return false;
        if (!transport_->listen(port, uint8_t(level), epoch, content, bind)) return false;
        host_ = combat_.coop.begin(epoch, faction);
        return true;
    }

    bool resume(const std::shared_ptr<CoopLanSession>& session){
        if(!session||session->state()!=CoopLanSession::State::Ready||
           session->level()!=combat_.sim.level.def.index||combat_.coop.epoch)return false;
        close();
        transport_=session;
        host_=combat_.coop.begin(session->epoch(),combat_.sim.playerCarrier.owner);
        return combat_.coop.valid(host_);
    }

    void close() {
        background_.suspend();
        discovery_.close();
        lobbyName_.clear();
        port_=0;
        sentStart_=0;
        sounds_.clear();
        pings_={};
        pingStarts_={};
        soundSequence_=0;
        outcomeAt_.reset();
        if(!transport_->returningToLobby())transport_->close();
        transport_=std::make_shared<CoopLanSession>();
        bindGuest(0);
        craneSequence_=0;
        if (combat_.coop.valid(host_)) combat_.coop.leave(host_);
        host_ = {};
        guest_ = {};
        generation_ = 0;
        guestHover_={};
    }

    void poll() {
        if (!combat_.coop.valid(host_)) {
            close();
            return;
        }
        auto lock=background_.guard();
        if(background_.active())return;
        confirmCraneInputs();
        transport_->poll([&](auto message, const uint8_t* data, size_t size, uint64_t generation) {
            bindGuest(generation);
            if (!combat_.coop.valid(guest_)) return;
            if(message==CoopLanSession::Message::SceneReady){guestSceneReady_=true;return;}
            if(message==CoopLanSession::Message::Crane){
                const auto input=CoopCraneInput::decode(data,size);
                if(input&&input->epoch==transport_->epoch()&&input->sequence>craneSequence_){
                    craneSequence_=input->sequence;
                    craneInputTick_=combat_.sim.level.powerupTicks;
                    if(input->kind==CoopCraneInput::Kind::SetPause)pauseRequested_=input->x!=0;
                    else if(input->kind==CoopCraneInput::Kind::Ping)pingPlayer(1,input->x,input->y);
                    else combat_.sim.queueNetworkCrane(*input);
                }
                return;
            }
            if (message != CoopLanSession::Message::Input) return;
            const auto input = CoopCommandSession::decode(data, size);
            if (input && combat_.coop.valid(guest_))
                combat_.submitCoopCommand(guest_, *input);
        });
        if (transport_->state() == CoopLanSession::State::Ready)
            bindGuest(transport_->generation());
        else bindGuest(0);
    }
    bool finishCampaign(int winner,uint64_t now){
        if(winner<0)return false;
        if(!outcomeAt_)outcomeAt_=now;
        if(now-*outcomeAt_<4000)return false;
        auto lock=background_.guard();
        return !background_.active()&&transport_->returnCampaignToLobby(winner==combat_.sim.playerCarrier.owner);
    }

    uint64_t guestGeneration() const { return generation_; }
    bool guestSceneReady()const{return guestSceneReady_;}
    bool supportsPresentationMetadata()const{return transport_->supportsPresentationMetadata();}
    bool supportsBriefingArrows()const{return transport_->supportsBriefingArrows();}
    std::optional<bool> takePauseRequest(){return std::exchange(pauseRequested_,std::nullopt);}
    void suspendNetwork(bool enabled){
        if(!enabled){background_.suspend();return;}
        pauseRequested_.reset();
        background_.suspend([this]{
            // Keep transport acknowledgements running while SDL parks the
            // simulation. Inputs sent for the frozen scene must not be replayed.
            transport_->poll([](auto,const uint8_t*,size_t,uint64_t){});
        });
    }
    void enableRejoin(const std::string& lobbyName,uint16_t port,
                      const CoopLanSession::ContentId& content,uint32_t bind){
        if(lobbyName.empty())return;
        lobbyName_=lobbyName;port_=port;
        if(!port_)return;
        if(!discovery_.start(content,true,bind))SDL_Log("Could not advertise the co-op rejoin slot");
    }
    void advertiseRejoin(bool finished){
        auto lock=background_.guard();
        if(background_.active())return;
        discovery_.advertise(transport_->level(),port_,
            !finished&&transport_->state()==CoopLanSession::State::Listening,lobbyName_,transport_->lobbyRules().tough);
        if(!lobbyName_.empty()&&(!finished||!port_)&&generation_&&generation_!=sentStart_){
#ifdef __ANDROID__
            constexpr uint8_t platform=2;
#else
            constexpr uint8_t platform=1;
#endif
            const auto started=CoopLanSession::lobbyUpdate({5,0,0},platform,0,
                transport_->level(),transport_->epoch(),transport_->lobbyRules());
            if(transport_->send(CoopLanSession::Message::LobbyState,started.data(),started.size()))
                sentStart_=generation_;
        }
    }

    bool publishWorldFrame(uint64_t sequence,const CoopWorldFrame::Mission& mission={},bool reliable=false,
                           const TankAudio* audio=nullptr,const WorldThunderstorm* weather=nullptr) {
        static_assert(CoopWorldFrame::MaxBytes <= CoopLanSession::MaxSnapshot);
        auto lock=background_.guard();
        if(background_.active())return false;
        if (transport_->state() != CoopLanSession::State::Ready) return false;
        confirmCraneInputs();
        publishCranePose(sequence,mission.phase);
        const auto* carrier=combat_.sim.carrierPlayers[1].get();
        const auto targets=carrier?combat_.sim.bodyCandidates(carrier->crane):std::vector<BodyTargetCandidate>{};
        const auto aim=carrier?combat_.sim.coopTankContext(&targets):LevelSimulation::CoopTankContext{};
        if(mission.phase==CoopWorldFrame::Mission::Phase::Playing)combat_.sim.observeSplitSidebarHover(aim.actor);
        auto frame = captureCoopWorldFrame(combat_.sim, transport_->epoch(), sequence,mission,&guestHover_,&aim,
                                           transport_->supportsAssumedLoops());
        if (!frame) return false;
        publishIntakePresentations(*frame);
        publishSpriteBursts(*frame);
        if(!supportsPresentationMetadata()){
            frame->mission.openingCamera.reset();
            for(auto& marker:frame->markers)marker.icon=uint8_t(marker.style());
        }
        if(!supportsBriefingArrows())frame->mission.arrows.clear();
        std::vector<AimContext> aimContexts;
        if(carrier&&(frame->cranes[1].flags&3u)==3u){
            captureAimTargets(*frame,targets,carrier->bird,aimContexts);
            // A guest can release and rearm before this carried snapshot is
            // replaced. The carried actor is excluded by native enumeration.
            if((carrier->crane.held<0||carrier->crane.attached)&&carrier->native.magnetBound){
                capturePickupTargets(*frame,carrier->native.actors[2]);
                if(transport_->supportsMountedPickup())captureMountedPickupTargets(*frame,*carrier);
            }
        }
        if(carrier&&transport_->supportsReleaseHistory())
            for(const auto& receipt:carrier->priorReleases)
                frame->priorReleases.push_back({receipt.sequence,receipt.actor.generation,
                                              uint16_t(receipt.actor.slot),receipt.contacted});
        frame->pings=pings();
        frame->craneInputAck=craneInputAck_;
        frame->magnetInputAck=craneSequence_;
        if(combat_.sim.carrierPlayers[1]){
            const auto& pending=combat_.sim.carrierPlayer(1).pendingMagnetInputs;
            if(!pending.empty())frame->magnetInputAck=pending.front().command.sequence-1;
        }
        if(weather){
            auto& state=frame->weather;
            state.thunderSerial=weather->thunderSerial;
            if(weather->active){
                const auto ms=[](double seconds){return uint32_t(std::lround(std::max(0.0,seconds)*1000));};
                state.seed=weather->rainSeed;
                state.time=ms(weather->time);
                state.travel=ms(weather->rainTravel);
                state.phase=ms(weather->rainPhase);
                state.impactOrigin=ms(weather->impactTravelOrigin);
                state.flashAt=ms(weather->flashAt);
                state.intensity=uint16_t(std::lround(weather->intensity*65535));
                state.exitWet=uint16_t(std::lround(weather->exitWet*65535));
                state.departing=weather->departing;
            }
        }
        if(audio&&mission.phase!=CoopWorldFrame::Mission::Phase::Paused)
            captureAmbient(*frame,*audio);
        for(const auto& pending:sounds_)if(SDL_GetTicks()-pending.at<=350)frame->sounds.push_back(pending.sound);
        const auto bytes = frame->encode();
        if(!transport_->send(CoopLanSession::Message::Snapshot,bytes.data(),bytes.size(),reliable))return false;
        auto& shown=shownContexts_[sequence%shownContexts_.size()];
        shown={uint32_t(sequence),aim,{},std::move(aimContexts)};
        auto& sim=combat_.sim;
        for(const auto& graphic:frame->graphics){
            if(graphic.selectionRoot==65535||!(graphic.selectionRoot&0x8000u))continue;
            const int root=sim.actorOwners.bodyForActor({graphic.ownerSlot,graphic.ownerGeneration});
            if(root<0)continue;
            const int group=sim.level.components.pieces[root].group;
            const auto stats=sim.drive.physicalStats(group);
            shown.tanks.push_back({graphic.ownerSlot,{sim.actorOwners.wrapper(group),sim.actorOwners.body(stats.radar)}});
        }
        return true;
    }

private:
    void publishCranePose(uint64_t sequence,CoopWorldFrame::Mission::Phase phase){
        const auto tick=uint32_t(combat_.sim.level.powerupTicks);
        if(phase!=CoopWorldFrame::Mission::Phase::Playing||lastCranePoseTick_==tick||
           !transport_->supportsCraneAuthority())return;

        // Send before collecting the graphics and aim data for the world snapshot.
        std::array<CoopWorldFrame::Crane,2> cranes{};
        if(!captureCoopCranePoses(combat_.sim,cranes))return;
        std::array<uint8_t,CoopLanSession::CraneAuthoritySize> wire{};
        size_t cursor=0;
        const auto put=[&](uint64_t value,unsigned count){
            for(unsigned byte=0;byte<count;++byte)wire[cursor++]=uint8_t(value>>(byte*8));
        };
        put(transport_->epoch(),8);
        put(sequence,8);
        put(craneInputAck_,8);
        put(tick,4);
        for(const auto& crane:cranes){
            put(crane.flags,1);
            for(const auto axis:crane.position)put(uint32_t(axis),4);
        }
        if(transport_->send(CoopLanSession::Message::CraneAuthority,wire.data(),wire.size()))
            lastCranePoseTick_=tick;
    }

    struct IntakePresentation {
        NativeTransientPool::Handle effect;
        NativeGraphicPool::Handle graphic;
        WorldActorLedger::Handle source;
        NativeActorCachedPose::Matrix matrix;
        std::array<int32_t,3> velocity;
        uint64_t sequence;
        uint32_t tick;
    };
    void recordIntake(NativeTransientPool::Handle effect,NativeGraphicPool::Handle graphic,
                      const LevelSimulation::NativeSharedTransientConstructionPlan& plan){
        if(!transport_||!generation_||!supportsPresentationMetadata())return;
        if(intakePresentations_.size()==16)intakePresentations_.pop_front();
        intakePresentations_.push_back({effect,graphic,plan.intakeSource,plan.state.matrix,
                                      plan.state.velocity,++intakeSerial_,uint32_t(combat_.sim.level.powerupTicks)});
    }
    void publishIntakePresentations(const CoopWorldFrame& frame){
        while(!intakePresentations_.empty()){
            const auto& entrance=intakePresentations_.front();
            const auto render=std::find_if(frame.graphics.begin(),frame.graphics.end(),[&](const auto& row){
                return row.kind==1&&row.slot==entrance.graphic.slot&&row.generation==entrance.graphic.generation&&
                       row.ownerSlot==entrance.effect.slot&&row.ownerGeneration==entrance.effect.generation;
            });
            if(render==frame.graphics.end()){
                if(uint32_t(frame.simulationTick-entrance.tick)<10)return;
                intakePresentations_.pop_front();
                continue;
            }
            CoopWorldFrame event;
            event.epoch=frame.epoch;
            event.level=frame.level;
            event.sequence=entrance.sequence;
            event.simulationTick=entrance.tick;
            event.graphics.push_back(*render);
            event.graphics.front().matrix=entrance.matrix;
            auto bytes=event.encode();
            if(bytes.empty()){
                intakePresentations_.pop_front();
                continue;
            }
            const auto put=[&](uint64_t value,unsigned size){
                for(unsigned i=0;i<size;++i)bytes.push_back(uint8_t(value>>(8*i)));
            };
            for(const auto speed:entrance.velocity)put(uint32_t(speed),4);
            put(entrance.source.slot<0?65535u:uint16_t(entrance.source.slot),2);
            put(entrance.source.generation,8);
            if(!transport_->send(CoopLanSession::Message::FactoryIntake,bytes.data(),bytes.size()))return;
            intakePresentations_.pop_front();
        }
    }
    uint64_t intakeSerial_=0;
    std::deque<IntakePresentation> intakePresentations_;
    struct SpriteBurst {CoopWorldFrame::Graphic graphic;uint8_t sequence;uint32_t tick;uint64_t serial;};
    uint64_t spriteBurstSerial_=0;
    std::deque<SpriteBurst> spriteBursts_;
    void recordSpriteBurst(NativeTransientPool::Handle effect,NativeGraphicPool::Handle graphic,
                           const LevelSimulation::NativeSharedTransientConstructionPlan& plan){
        if(!transport_||!generation_||!transport_->supportsAssumedLoops()||
           plan.clocks.sprite.sequence<3||plan.clocks.sprite.sequence>13)return;
        const auto& context=combat_.sim.nativeResources;
        if(!context||!context->renderNodes||!context->renderNodes->canRelease(context->graphics,graphic))return;
        if(spriteBursts_.size()==64)spriteBursts_.pop_front();
        CoopWorldFrame::Graphic row;
        row.slot=uint16_t(graphic.slot);row.generation=graphic.generation;
        row.ownerSlot=uint16_t(effect.slot);row.ownerGeneration=effect.generation;
        row.model=plan.model;row.kind=1;row.spriteImage=uint16_t(plan.clocks.sprite.image());
        row.matrix=plan.state.matrix;
        row.flags=plan.metadata.flagBits;row.flagMask=plan.metadata.flagMask;
        row.knownMaterial=7;row.palette=plan.metadata.palette;
        row.mode=plan.metadata.rawMode;row.shade=uint8_t(plan.metadata.shade);
        const auto& binding=context->renderNodes->graphics[graphic.slot];
        row.nodeFlags=context->renderNodes->nodes[binding.node.slot].flags&15u;
        spriteBursts_.push_back({row,plan.clocks.sprite.sequence,uint32_t(combat_.sim.level.powerupTicks),++spriteBurstSerial_});
    }
    void publishSpriteBursts(const CoopWorldFrame& frame){
        for(unsigned count=0;count<8&&!spriteBursts_.empty();++count){
            const auto& burst=spriteBursts_.front();
            CoopWorldFrame event;
            event.epoch=frame.epoch;event.level=frame.level;event.sequence=burst.serial;event.simulationTick=burst.tick;
            event.graphics.push_back(burst.graphic);
            auto bytes=event.encode();
            if(!bytes.empty()){
                bytes.push_back(burst.sequence);
                if(!transport_->send(CoopLanSession::Message::SpriteBurst,bytes.data(),bytes.size()))return;
            }
            spriteBursts_.pop_front();
        }
    }

    void captureAimTargets(CoopWorldFrame& frame,const std::vector<BodyTargetCandidate>& targets,
                                  const BirdMagnet& bird,std::vector<AimContext>& contexts)const{
        static_assert(CoopWorldFrame::MaxAimTargets==CoopCraneInput::MaxAimRows);
        const auto& sim=combat_.sim;
        const auto& crane=frame.cranes[1].position;
        int selectedGroup=-1;
        for(const auto& selected:sim.carrierPlayer(1).tankSelection)
            if(const int group=sim.coopSelectionGroup(selected);group>=0)selectedGroup=group;

        const int64_t birdReach=BodyTargetQuery::radius(CarrierControls::targetBounds(bird))+65536;
        for(const uint8_t window:{12,6,3}){
            frame.aimTargets.clear();
            contexts.clear();
            for(const auto& target:targets){
                if(!target.eligible||target.kind<1||target.kind>3||target.id<0)continue;
                const auto point=SourceCombat::fixedPoint(target.position);
                const uint8_t kind=target.kind==2?2:1;
                const int radius=kind==2?0:target.radius;
                const int64_t reach=int64_t(window)*65536+birdReach+radius;
                if(std::abs(int64_t(point[0])-crane[0])>reach||
                   std::abs(int64_t(point[2])-crane[2])>reach)continue;
                CoopWorldFrame::AimTarget row{point[0],point[2],radius,kind};
                CarrierPlayerRuntime::TankSelection selection{};
                const int group=target.id;
                if(target.kind==1&&group<int(sim.level.components.stacks.size())&&
                   sim.drive.selectionMember(group)&&sim.drive.stats(group).ready){
                    selection={sim.actorOwners.wrapper(group),sim.actorOwners.body(sim.drive.physicalStats(group).radar)};
                    const int rank=sim.rankStyle(group);
                    if(sim.coopSelectionGroup(selection)==group&&rank>=0&&rank<=5){
                        const int color=std::clamp(sim.drive.controlGroups.group(group),0,6);
                        NativeSelectedRankProgram::image(uint8_t(8+6*color+rank),row.marker);
                        if(row.marker!=123){
                            row.radar=uint16_t(selection.radar.slot);
                            if(sim.contextMarkers)
                                row.range=sim.contextMarkers->weaponRange(sim.level.components.stacks[group].front());
                        }
                    }
                }
                const BodyTarget hit{target.kind,target.id,target.point};
                row.command=sim.coopObjectCommandMode(hit,selectedGroup);
                row.commandPoint=SourceCombat::fixedPoint(target.point);
                frame.aimTargets.push_back(row);
                contexts.push_back({row.radar==65535?CarrierPlayerRuntime::TankSelection{}:selection,
                                    hit,sim.contextInspectionActor(hit)});
                if(frame.aimTargets.size()>CoopWorldFrame::MaxAimTargets)break;
            }
            if(frame.aimTargets.size()<=CoopWorldFrame::MaxAimTargets){
                frame.aimRadius=window;
                return;
            }
        }
        frame.aimTargets.clear();
        contexts.clear();
    }
    void captureMountedPickupTargets(CoopWorldFrame& frame,const CarrierPlayerRuntime& carrier){
        auto& sim=combat_.sim;
        if(sim.paused||!sim.nativeComponentRemovalReady||!carrier.native.magnetSelection.known)return;
        const auto cached=sim.actors.handle(carrier.native.magnetSelection.targets.at(carrier.activation.owner));
        if(sim.actors.valid(cached)&&
           (sim.nativeMagnetGrenade(cached)||(sim.actors.slots[cached.slot].nativeClass==9&&
                sim.actorOwners.bodyForActor(cached)!=carrier.crane.held)))return;
        std::array<int32_t,3> attraction;
        if(!sim.nativeMagnetAttractionPoint(carrier.native.actors[2],attraction))return;
        const auto& crane=carrier.crane;
        const auto covers=[&](ContactVector point,int radius){
            return std::max(std::abs(point.x-crane.x),std::abs(point.z-crane.z))<=radius+2.01;
        };
        struct Candidate {int top;ContactVector point;};
        std::vector<Candidate> nearby;
        crane.visitMagnetStacks([&](int,int top,ContactVector point){
            if(covers(point,12))nearby.push_back({top,point});
        });
        sim.visitMagnetObstacles([&](int,int,ContactVector point){
            if(covers(point,12))nearby.push_back({-1,point});
        });
        std::array<int32_t,3> center{};
        if(!sim.visitNativeMagnetGrenades(carrier.native.actors[2],center,[&](auto,const auto& point){
            // Mounted rows are scored from the crane rig. A grenade's native
            // query uses the magnet's applied center, so express it in rig space.
            const auto rig=ContactVector{crane.x,crane.y,crane.z};
            const auto relative=SourceCombat::worldPoint(point)-SourceCombat::worldPoint(center);
            const auto contender=rig+relative;
            if(covers(contender,12))nearby.push_back({-1,contender});
        }))return;
        for(const uint8_t radius:{12,6,3}){
            if(size_t(std::count_if(nearby.begin(),nearby.end(),[&](const auto& row){return covers(row.point,radius);}))>
               CoopWorldFrame::MaxPickupTargets)continue;
            bool canPreview=false;
            for(const auto& row:nearby){
                if(!covers(row.point,radius))continue;
                CoopWorldFrame::PickupTarget encoded{65535,0,SourceCombat::fixedPoint(row.point),false};
                const auto top=row.top>=0?sim.actorOwners.body(row.top):WorldActorLedger::Handle{};
                WorldActorLedger::Handle wrapper;
                if(sim.actors.valid(top)&&sim.actors.slots[top.slot].nativeClass==0&&
                   sim.nativePhysicalParent(top,wrapper)&&sim.actors.valid(wrapper)&&
                   sim.actors.slots[wrapper.slot].nativeClass==2&&sim.nativeComponentRemovalReady(row.top)){
                    encoded.actor=uint16_t(top.slot);encoded.generation=top.generation;
                    encoded.preview=canPreview=true;
                }
                frame.mountedPickupTargets.push_back(encoded);
            }
            if(canPreview){
                frame.mountedPickupRadius=radius;
                frame.pickupAttraction=attraction;
            }else frame.mountedPickupTargets.clear();
            return;
        }
    }
    void capturePickupTargets(CoopWorldFrame& frame,WorldActorLedger::Handle magnet){
        auto& sim=combat_.sim;
        std::array<int32_t,3> center{},attraction{};
        if(!sim.nativeMagnetAttractionPoint(magnet,attraction))return;
        const auto covered=[&](const auto& point,int radius){
            // Include every contender within the native two-unit reach
            // of any aiming point inside the advertised square.
            const int64_t reach=int64_t(radius+3)*65536;
            return std::abs(int64_t(point[0])-center[0])<=reach&&
                   std::abs(int64_t(point[2])-center[2])<=reach;
        };
        std::vector<CoopWorldFrame::PickupTarget> nearby;
        if(!sim.visitNativeMagnetCandidates(magnet,center,[&](auto actor,const auto& point){
            if(covered(point,12))nearby.push_back({uint16_t(actor.slot),actor.generation,point,false});
        }))return;
        for(const uint8_t radius:{12,6,3}){
            if(size_t(std::count_if(nearby.begin(),nearby.end(),[&](const auto& row){
                return covered(row.position,radius);
            }))>CoopWorldFrame::MaxPickupTargets)continue;
            frame.pickupRadius=radius;
            frame.pickupCenter=center;
            frame.pickupAttraction=attraction;
            for(auto& row:nearby){
                if(!covered(row.position,radius))continue;
                const WorldActorLedger::Handle actor{int(row.actor),row.generation};
                // A nearer candidate that cannot be previewed still wins
                // the native query and prevents lifting a different object.
                if(sim.physicalLinks.parent(actor).slot<0){
                    const int cls=sim.actors.slots[row.actor].nativeClass;
                    if(cls==0||(cls==1&&sim.nativeMagnetGrenade(actor))){
                        row.preview=sim.attractNativeMagnetLoad(magnet,actor,true)==LevelSimulation::AttachmentPrepared;
                    }else if(cls==9){
                        WorldActorLedger::Handle selected;
                        row.preview=sim.selectNativeMagnetResource(magnet,actor,selected,true,true)==LevelSimulation::AttachmentPrepared;
                        // The ordinary pickup promotes an untouched boulder
                        // to a portable view of this same generation.
                        if(!row.preview&&sim.actorOwners.bodyForActor(actor)<0){
                            NativeActorGeometry geometry;
                            const auto* state=sim.nativeUnparentedBodyContactPose(actor);
                            row.preview=state&&(state->motion.known&1u)&&sim.nativeResourceGeometry(actor,geometry)&&
                                sim.resourceObstacle(geometry.obstacle)&&sim.level.data.entities[geometry.source].subtype==0;
                        }
                    }
                }
                frame.pickupTargets.push_back(row);
            }
            return;
        }
    }
    void confirmCraneInputs(){
        // A frame published in the same tick as socket receipt may still
        // contain the old pose. Confirm only after the world has stepped.
        const auto& sim=combat_.sim;
        if(sim.level.powerupTicks==craneInputTick_)return;
        craneInputAck_=craneSequence_;
        if(sim.carrierPlayers[1]){
            const auto& peer=sim.carrierPlayer(1);
            const auto before=[&](uint64_t sequence){
                if(sequence)craneInputAck_=std::min(craneInputAck_,sequence-1);
            };
            if(peer.pendingFlightTarget)before(peer.pendingFlightTarget->sequence);
            before(peer.pendingMotionFirst);
            if(!peer.deferredCraneInputs.empty())before(peer.deferredCraneInputs.front().sequence);
            for(const auto& magnet:peer.pendingMagnetInputs)before(magnet.priorSwipeFirst);
        }
    }
    void captureAmbient(CoopWorldFrame& frame,const TankAudio& audio)const{
        for(const auto& device:audio.ambientSources){
            if(device.slot<0||device.slot>=TankAudio::PersistentSources||!device.generation||
               ((device.slot<512)!=(device.effectKind<0)))continue;
            const auto fixed=[](ContactVector v){
                return std::array<int32_t,3>{int32_t(std::lround(v.x*65536)),
                    int32_t(std::lround(v.y*65536)),int32_t(std::lround(v.z*65536))};
            };
            frame.devices.push_back({uint16_t(device.slot),uint16_t(device.speed),device.generation,
                uint8_t(device.nativeClass+1),uint8_t(device.era),uint8_t(device.effectKind+1),
                uint8_t((device.referenceKnown?1:0)|(device.parented?2:0)|(device.acid?4:0)),
                device.state,device.radius,fixed(device.position),fixed(device.referencePosition)});
        }
        const auto& sim=combat_.sim;
        for(size_t group=0;group<audio.engines.size();++group){
            const auto& engine=audio.engines[group];
            if(!engine.ready||!engine.tail||engine.bank<0||engine.sample<0||engine.pitch<=1500)continue;
            const auto actor=sim.actorOwners.wrapper(int(group));
            if(!sim.actors.valid(actor))continue;
            frame.engines.push_back({uint16_t(actor.slot),uint16_t(engine.pitch),actor.generation,
                uint8_t(engine.bank),uint8_t(engine.sample),{int32_t(std::lround(engine.position.x*65536)),
                int32_t(std::lround(engine.position.y*65536)),int32_t(std::lround(engine.position.z*65536))}});
        }
    }

    void recordSound(const WorldSoundEvent& event){
        if(!generation_||event.bank<0||event.bank>=5||event.sample<0||event.sample>=255||
           event.sheepMix>3||!std::isfinite(event.gain))return;
        const double axes[]{event.x,event.y,event.z};
        CoopWorldFrame::Sound sound;
        for(int axis=0;axis<3;++axis){
            if(!std::isfinite(axes[axis])||std::abs(axes[axis])>=1024)return;
            sound.position[axis]=int32_t(std::lround(axes[axis]*65536));
        }
        sound.serial=++soundSequence_;
        sound.bank=uint8_t(event.bank);sound.sample=uint8_t(event.sample);
        sound.level=uint8_t(std::clamp(event.level,0,255));sound.sheepMix=event.sheepMix;
        sound.controller=event.coopController;
        sound.inputSequence=event.coopInputSequence;
        if(event.coopResponseRate&&(event.coopResponseRate<1000||event.coopResponseRate>48000))return;
        sound.responseRate=uint16_t(event.coopResponseRate);
        sound.gain=uint16_t(std::lround(std::clamp(event.gain,0.0f,2.0f)*256));
        if(sounds_.size()==CoopWorldFrame::MaxSounds)sounds_.pop_front();
        sounds_.push_back({SDL_GetTicks(),sound});
    }

    CoopCraneInput::TankMask guestTankMask()const{
        const auto& sim=combat_.sim;
        CoopCraneInput::TankMask mask{};
        for(const auto& selected:sim.carrierPlayer(1).tankSelection){
            const int group=sim.coopSelectionGroup(selected);
            if(group<0)continue;
            const auto root=sim.actorOwners.body(sim.level.components.stacks[group].front());
            if(sim.actors.valid(root))CoopCraneInput::include(mask,unsigned(root.slot));
        }
        return mask;
    }
    void applyGuestClick(){
        auto& sim=combat_.sim;
        if(!combat_.coop.valid(guest_)||!sim.carrierPlayers[1])return;
        auto& pending=sim.carrierPlayer(1).pendingTankActions;
        while(!pending.empty()){
            const auto input=pending.front();
            pending.pop_front();
            if(input.kind==CoopCraneInput::Kind::TankGroup){
                sim.applyCoopTankGroup({TankGroupInput::Action(input.x),input.y});
                continue;
            }
            const bool aimedMove=input.kind==CoopCraneInput::Kind::MoveAt;
            const bool aimedContext=input.kind==CoopCraneInput::Kind::ContextAt;
            const uint32_t shownSequence=aimedContext?input.snapshot:aimedMove?0:uint32_t(input.y);
            const auto& shown=shownContexts_[shownSequence%shownContexts_.size()];
            if(shownSequence&&shown.sequence!=shownSequence)continue;
            if(input.kind==CoopCraneInput::Kind::TankBox){
                std::vector<CarrierPlayerRuntime::TankSelection> selected;
                for(const auto& [root,tank]:shown.tanks)
                    if(CoopCraneInput::includes(input.tanks,root))selected.push_back(tank);
                sim.applyCoopTankBox(selected);
                continue;
            }
            const auto before=combat_.commands.pendingCount;
            if(input.kind==CoopCraneInput::Kind::SelectAt){
                const size_t row=unsigned(input.x)/4;
                if(row>=shown.aimContexts.size())continue;
                const int group=sim.coopSelectionGroup(shown.aimContexts[row].selection);
                if(group<0)continue;
                const auto point=sim.physics.position(sim.level.components.stacks[group].front());
                const BodyTarget hit{1,group,point};
                const LevelSimulation::CoopTankContext aim{hit,point,sim.contextInspectionActor(hit)};
                sim.applyCoopTankClick(input.x&3,&aim,!(input.x&1),input.sequence);
            }else if(aimedMove||aimedContext){
                const double x=input.x/65536.0,z=input.y/65536.0;
                if(x>=sim.level.def.dimension||z>=sim.level.def.dimension||guestTankMask()!=input.tanks)continue;
                const ContactVector point{x,sim.physics.world.height(x,z)/65536.0,z};
                const auto& crane=sim.carrierPlayer(1);
                auto hit=CarrierControls::targetAt(point,crane.bird,sim.bodyCandidates(crane.crane),sim.physics.world);
                WorldActorLedger::Handle actor;
                if(aimedContext){
                    actor=sim.contextInspectionActor(hit);
                    if(shownSequence){
                        if(input.aimRow>=shown.aimContexts.size())continue;
                        const auto& expected=shown.aimContexts[input.aimRow];
                        if(expected.actor.slot>=0){
                            if(!sim.actors.valid(expected.actor)||!NativePhysicalLinks::same(actor,expected.actor))continue;
                        }else if(expected.hit.kind!=2||hit.kind!=2||hit.id!=expected.hit.id)continue;
                    }
                }else{
                    const bool socket=sim.playerReceiverSocketDestination&&sim.playerReceiverSocketDestination(-1,x,z);
                    if(!socket&&hit.kind!=0&&hit.kind!=2)continue;
                    hit={0,-1,point};
                }
                const LevelSimulation::CoopTankContext aim{hit,point,actor};
                sim.applyCoopTankClick(aimedContext?input.modifiers:0,&aim,false,input.sequence);
            }else sim.applyCoopTankClick(input.x,shownSequence?&shown.aim:nullptr,false,input.sequence);
            for(size_t i=before;i<combat_.commands.pendingCount;++i){
                auto& command=combat_.commands.pending[i];
                command.peer=guest_;
                command.coopEpoch=combat_.coop.epoch;
            }
        }
    }

    void bindGuest(uint64_t generation) {
        if (generation == generation_) return;
        lastCranePoseTick_.reset();
        guestSceneReady_=false;
        intakePresentations_.clear();
        spriteBursts_.clear();
        if(generation_){
            combat_.sim.clearNetworkCrane();
            if(combat_.sim.carrierPlayers[1]){
                auto& player=combat_.sim.carrierPlayer(1);
                player.tankSelection.clear();
                player.recalledGroup=-1;
                player.commandFeedbackTick.reset();
            }
        }
        craneSequence_=craneInputAck_=0;
        craneInputTick_=combat_.sim.level.powerupTicks;
        pauseRequested_.reset();
        combat_.coop.leave(guest_);
        guest_ = {};
        generation_ = 0;
        guestHover_={};
        shownContexts_={};
        if (!generation) return;
        const auto joined = combat_.coop.join();
        if (!joined) return;
        guest_ = *joined;
        generation_ = generation;
    }

    SourceNativeCombat& combat_;
    CoopGuestHover guestHover_;
    struct ShownContext {
        uint32_t sequence=0;
        LevelSimulation::CoopTankContext aim{};
        std::vector<std::pair<uint16_t,CarrierPlayerRuntime::TankSelection>> tanks;
        std::vector<AimContext> aimContexts;
    };
    std::array<ShownContext,16> shownContexts_{};
    std::shared_ptr<CoopLanSession> transport_=std::make_shared<CoopLanSession>();
    CoopSocketPump background_;
    CoopCommandSession::Peer host_;
    CoopCommandSession::Peer guest_;
    uint64_t generation_ = 0, craneSequence_ = 0;
    uint64_t craneInputTick_=0,craneInputAck_=0;
    std::optional<uint32_t> lastCranePoseTick_;
    std::optional<bool> pauseRequested_;
    bool guestSceneReady_=false;
    CoopLanDiscovery discovery_;
    std::string lobbyName_;
    uint16_t port_=0;
    uint64_t sentStart_=0;
    struct RecordedSound {uint64_t at;CoopWorldFrame::Sound sound;};
    std::deque<RecordedSound> sounds_;
    std::array<CoopWorldFrame::Ping,2> pings_{};
    std::array<uint64_t,2> pingStarts_{};
    uint32_t pingSerial_=0;
    std::optional<uint64_t> outcomeAt_;
    uint64_t soundSequence_=0;
};
