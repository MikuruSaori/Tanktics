#pragma once
#include "coop-world-frame.h"

inline bool coopTrackLoop(uint16_t selector){
    switch(selector){
    case 5:case 6:case 7:case 8:case 0x1009:case 0x100a:case 0x100b:case 0x100c:
    case 0x2009:case 0x200a:case 0x200b:case 0x200c:case 0x200d:
    case 0x3008:case 0x3009:case 0x300a:case 0x300b:case 0x300c:case 0x4004:case 0x4005:
        return true;
    default:return false;
    }
}

inline std::optional<CoopWorldFrame::AssumedLoop> captureCoopAssumedLoop(
        LevelSimulation& simulation,const LevelSimulation::NativeResourceStartupContext& context,
        const CoopWorldFrame::Graphic& graphic,WorldActorLedger::Handle actor){
    if(graphic.kind||graphic.spriteImage!=65535||!context.clocks||!simulation.actors.valid(actor))return {};
    const auto& owner=context.clocks->owners[actor.slot];
    if(!owner.known||!(owner.model.control>>6))return {};
    const auto& clock=owner.model;
    if(clock.selector==0x4018){
        const auto* sheep=simulation.nativeOwnedSheepPrivate(actor);
        WorldActorLedger::Handle parent;
        if(!sheep||(simulation.nativeSheepMode(*sheep)&0x80007fffu)!=0x20||
           sheep->work<=12||sheep->factory<0||sheep->factory>=int(simulation.factories.size())||
           simulation.factories[sheep->factory].boosted||
           !simulation.nativePhysicalParent(actor,parent)||!simulation.actors.valid(parent)||
           simulation.actors.slots[parent.slot].nativeClass!=15)return {};
    }else if(!coopTrackLoop(clock.selector)||simulation.actors.slots[actor.slot].nativeClass!=0)return {};
    const auto* program=sharedNativeModelGraphicCatalog().find(clock.selector,context.enabledModelBanks);
    if(!program||!(program->flags&1)||clock.frame>=program->frames.size()||
       program->frames[clock.frame][0]!=graphic.model)return {};
    return CoopWorldFrame::AssumedLoop{graphic.slot,clock.selector,clock.frame,clock.control};
}

inline void applyCoopAssumedLoops(CoopWorldFrame& frame,unsigned ticks){
    if(!ticks||frame.mission.phase!=CoopWorldFrame::Mission::Phase::Playing)return;
    std::array<CoopWorldFrame::Graphic*,CoopWorldFrame::MaxGraphics> graphics{};
    for(auto& graphic:frame.graphics)graphics[graphic.slot]=&graphic;
    for(const auto& row:frame.assumedLoops){
        auto* graphic=graphics[row.slot];
        if(!graphic||(!coopTrackLoop(row.selector)&&row.selector!=0x4018))continue;
        const auto* program=sharedNativeModelGraphicCatalog().find(row.selector,15);
        if(!program||!(program->flags&1)||row.frame>=program->frames.size()||
           program->frames[row.frame][0]!=graphic->model)continue;
        NativeModelGraphicClock clock{row.selector,row.frame,row.control};
        int16_t model=graphic->model;
        bool valid=true;
        for(unsigned tick=0;tick<std::min(ticks,2u);++tick){
            std::array<int,3> writes{};
            int count=0;
            if(!clock.advance([&](uint16_t selector){return selector==row.selector?program:nullptr;},writes,count)){
                valid=false;
                break;
            }
            if(count)model=int16_t(writes[count-1]);
        }
        if(valid&&model>=0&&model<982)graphic->model=uint16_t(model);
    }
}

struct CoopGuestHover {
    HoverIdentity dwell;
    WorldActorLedger::Handle actor;
    std::optional<uint64_t> sampledTick;

    void sample(const LevelSimulation& simulation,const BodyTarget& target,uint64_t tick) {
        const auto next=simulation.contextInspectionActor(target);
        if(next.slot!=actor.slot||next.generation!=actor.generation){
            dwell={};
            actor=next;
        }
        if(sampledTick&&*sampledTick==tick)return;
        sampledTick=tick;
        dwell.updateHoverIdentity(target.kind,target.id,simulation.describeHoverIdentity(target));
    }
};

inline bool captureCoopCranePoses(LevelSimulation& simulation,
                                 std::array<CoopWorldFrame::Crane,2>& cranes) {
    const bool near=simulation.coopCranesNear();
    for(int i=0;i<2;++i){
        if(!simulation.carrierPlayers[i]||!simulation.carrierPlayers[i]->activation.initialized)continue;
        const auto& carrier=simulation.carrierPlayer(i);
        const auto& pose=carrier.native.poses[0];
        if(!pose.known)return false;
        auto& crane=cranes[i];
        crane.flags=1u;
        crane.yaw=uint16_t(carrier.bird.yaw&4095);
        if(!simulation.paused&&simulation.nativeCarrierCommandsAllowed(i))crane.flags|=2u;
        if(carrier.crane.magnetEnabled())crane.flags|=4u;
        if(near)crane.flags|=8u;
        if(carrier.crane.motion.contacted)crane.flags|=16u;
        crane.position={pose.world[3],pose.world[7],pose.world[11]};
    }
    return true;
}

// Read the same applied actor and effect matrices that feed the native
// renderer, before viewport clipping and local selection overlays.
inline std::optional<CoopWorldFrame> captureCoopWorldFrame(LevelSimulation& simulation,
                                                          uint64_t epoch,uint64_t sequence,
                                                          const CoopWorldFrame::Mission& mission={},
                                                          CoopGuestHover* guestHover=nullptr,
                                                          const LevelSimulation::CoopTankContext* shown=nullptr,
                                                          bool assumedLoops=false) {
    static_assert(NativeGraphicPool::Capacity == CoopWorldFrame::MaxGraphics);
    if (!simulation.nativeResources || simulation.level.def.index < 0 ||
        simulation.level.def.index >= 24 || !epoch || !sequence) return {};
    auto& context = *simulation.nativeResources;
    std::vector<NativeGraphicPool::Handle> order;
    if (!context.graphics.activeOrder(order)) return {};

    CoopWorldFrame frame;
    frame.epoch = epoch;
    frame.sequence = sequence;
    frame.level = uint8_t(simulation.level.def.index);
    frame.mission=mission;
    frame.simulationTick=uint32_t(simulation.level.powerupTicks);
    frame.liquidTick=simulation.liquidSurfaceTicks;
    frame.liquidStyles.reserve(simulation.liquidSurfaces.size());
    for(const auto& surface:simulation.liquidSurfaces)
        frame.liquidStyles.push_back(uint8_t((surface.profile<<4)|surface.band));
    frame.shieldYaw=uint16_t((simulation.level.powerupTicks*NativeProtectionConstruction::ShellYawStep)&4095u);
    const auto factory=std::find_if(simulation.factories.begin(),simulation.factories.end(),[&](const auto& candidate){
        return candidate.registered()&&candidate.owner==simulation.playerCarrier.owner;
    });
    if(factory!=simulation.factories.end()){
        frame.factory.present=true;
        frame.factory.stock=uint16_t(factory->stock);
        frame.factory.meter=uint16_t(std::max(0,factory->meter));
        if(factory->health.known())
            frame.factory.health=uint16_t(std::max(0,factory->health.children[FactoryHealth::Intake].value));
        frame.factory.orders=factory->preview();
    }
    if(!captureCoopCranePoses(simulation,frame.cranes))return {};
    for(int i=0;i<2;++i){
        if(!(frame.cranes[i].flags&1u))continue;
        const auto& carrier=simulation.carrierPlayer(i);
        const auto& strips=carrier.crane.magnetStreaks.strips;
        const size_t count=std::min(strips.size(),CoopWorldFrame::MaxMagnetStrips/2);
        for(size_t j=0;j<count;++j){
            const auto& strip=strips[j];
            frame.magnetStrips.push_back({uint8_t(i),strip.previous,strip.from,strip.to});
        }
    }
    std::array<uint8_t,WorldActorLedger::Capacity> selectionMarkers;
    selectionMarkers.fill(123);
    std::array<bool,WorldActorLedger::Capacity> selectedRadars{};
    std::array<bool,WorldActorLedger::Capacity> friendlyHover{};
    WorldActorLedger::Handle pickupActor;
    WorldActorLedger::Handle magnetPreviewTarget;
    uint8_t pickupShade=0;
    WorldActorLedger::Handle inspectionAim;
    if(frame.cranes[1].flags&2u){
        const auto& peer=simulation.carrierPlayer(1);
        frame.cursor.swatch=peer.recalledGroup<0?255:uint8_t(peer.recalledGroup);
        if(peer.commandFeedbackTick&&simulation.level.powerupTicks-*peer.commandFeedbackTick<12)
            frame.cursor.flash=uint8_t(simulation.level.powerupTicks-*peer.commandFeedbackTick);
        const auto aim=shown?*shown:simulation.coopTankContext();
        const auto& hover=aim.hit;
        inspectionAim=aim.actor;
        int selectedGroup=-1;
        std::vector<int> selectedGroups;
        selectedGroups.reserve(peer.tankSelection.size());
        for(const auto& entry:peer.tankSelection){
            const int group=simulation.coopSelectionGroup(entry);
            if(group>=0){
                selectedGroup=group;
                selectedGroups.push_back(group);
                frame.cursor.armed|=simulation.selectedArmed(group);
            }
        }
        frame.cursor.selected=selectedGroup>=0;
        const bool terrain=hover.kind==0||hover.kind==2;
        int cursor=terrain?(selectedGroup>=0&&(!simulation.playerCursorDestinationAdmission||
            simulation.playerCursorDestinationAdmission(selectedGroups,aim.ground.x,aim.ground.z))?3:255):0;
        const bool hostile=simulation.hostileTankContext(hover);
        if(hostile||hover.kind==3||simulation.contextFactory(hover)>=0)cursor=255;
        if(hover.kind==1&&hover.id>=0&&hover.id<int(simulation.level.components.stacks.size())&&
           simulation.drive.selectionMember(hover.id)&&simulation.drive.stats(hover.id).ready){
            cursor=1;
            const auto& parts=simulation.level.components.stacks[hover.id];
            const auto tank=simulation.actorOwners.wrapper(hover.id);
            if(!parts.empty()&&simulation.actors.valid(tank)&&simulation.contextMarkers){
                const auto range=simulation.contextMarkers->weaponRange(parts.front());
                if(range[1]>0){
                    frame.cursor.rangeOwner=uint16_t(tank.slot);
                    frame.cursor.rangeGeneration=tank.generation;
                    frame.cursor.rangeOrigin=SourceCombat::fixedPoint(simulation.physics.position(parts.front()));
                    frame.cursor.range=range;
                }
            }
            for(const int body:parts){
                const auto actor=simulation.actorOwners.body(body);
                if(simulation.actors.valid(actor))friendlyHover[actor.slot]=true;
            }
        }
        if(const auto mode=simulation.coopObjectCommandMode(hover,selectedGroup);mode!=255)cursor=mode;
        const bool socket=simulation.playerReceiverSocketDestination&&
            simulation.playerReceiverSocketDestination(-1,aim.ground.x,aim.ground.z);
        if(socket)cursor=3;
        frame.cursor.ground=terrain||socket;
        const bool groundCursor=socket||(cursor==3&&hover.kind==2);
        const auto at=groundCursor?ContactVector{aim.ground.x,simulation.physics.world.height(aim.ground.x,aim.ground.z)/65536.0,aim.ground.z}:hover.point;
        const bool command=frame.cursor.flash!=255&&peer.commandFeedbackMode!=255;
        frame.cursor.mode=command?peer.commandFeedbackMode:uint8_t(cursor);
        frame.cursor.point=SourceCombat::fixedPoint(command?peer.commandFeedbackPoint:at);
        if(guestHover&&mission.phase==CoopWorldFrame::Mission::Phase::Playing){
            const auto inspect=CarrierControls::target(peer.crane,peer.bird,
                simulation.bodyCandidates(peer.crane,true),simulation.physics.world);
            guestHover->sample(simulation,inspect,simulation.level.powerupTicks);
            frame.hoverName=guestHover->dwell.hoverIdentityText.substr(0,CoopWorldFrame::MaxHoverName);
        }
        if(hover.kind==1&&hover.id>=0&&hover.id<int(simulation.tanks.size())&&simulation.tanks[hover.id].live){
            const int radar=tankComposition(simulation.level.components,simulation.drive.data,hover.id).radar;
            const auto actor=simulation.actorOwners.body(radar);
            if(simulation.actors.valid(actor)){
                const int owner=simulation.level.components.pieces[radar].variant;
                const int rank=simulation.rankStyle(hover.id);
                if(owner>=0&&owner<4&&rank>=0&&rank<=5){
                    if(owner==simulation.playerCarrier.owner){
                        const int color=std::clamp(simulation.drive.controlGroups.group(hover.id),0,6);
                        NativeSelectedRankProgram::image(uint8_t(8+6*color+rank),selectionMarkers[actor.slot]);
                        if(simulation.drive.selectionMember(hover.id)&&simulation.drive.stats(hover.id).ready&&
                           selectionMarkers[actor.slot]!=123){
                            frame.cursor.hoverRadar=uint16_t(actor.slot);
                            frame.cursor.hoverRadarGeneration=actor.generation;
                            frame.cursor.hoverMarker=selectionMarkers[actor.slot];
                        }
                    }else selectionMarkers[actor.slot]=uint8_t(117+rank);
                }
            }
        }
        const auto pickup=simulation.pickupHover(peer.crane,hover);
        if(simulation.actors.valid(pickup.actor)){
            const bool damage=pickup.body>=0?simulation.level.components.pieces[pickup.body].damageRow():
                pickup.source>=0&&pickup.source<int(simulation.nativeResourceHealth.size())&&
                simulation.nativeResourceHealth[pickup.source].health.flash.row();
            if(!damage){pickupActor=pickup.actor;pickupShade=simulation.pickupGlowShade();}
            if(!peer.crane.magnetEnabled()&&peer.native.magnetBound&&
               simulation.actors.slots[pickup.actor.slot].nativeClass==0&&
               simulation.physicalLinks.tracked(pickup.actor)&&
               simulation.physicalLinks.parent(pickup.actor).slot<0){
                const auto magnet=peer.native.actors[2];
                WorldActorLedger::Handle target;
                std::array<int32_t,3> point,part;
                if(simulation.findNativeMagnetCandidate(magnet,target)&&NativePhysicalLinks::same(target,pickup.actor)&&
                   simulation.attractNativeMagnetLoad(magnet,target,true)==LevelSimulation::AttachmentPrepared&&
                   simulation.nativeMagnetAttractionPoint(magnet,point)&&
                   simulation.nativeMagnetCandidateAppliedPosition(target,part)&&point[1]>part[1]){
                    magnetPreviewTarget=target;
                    for(int axis=0;axis<3;++axis)frame.magnetPickupStep[axis]=NativeTankTerrainPreparation::sar(
                        NativeActorCachedPose::add(point[axis],int32_t(0u-uint32_t(part[axis]))),1);
                }
            }
        }
    }
    if(simulation.carrierPlayers[1]){
        const auto& peer=simulation.carrierPlayer(1);
        if(peer.crane.magnetEnabled()){
            if(peer.crane.held>=0)magnetPreviewTarget=simulation.actorOwners.body(peer.crane.held);
            else if(peer.native.magnetSelection.known){
                const auto selected=simulation.actors.handle(peer.native.magnetSelection.targets.at(peer.activation.owner));
                if(const auto* grenade=simulation.nativeMagnetGrenade(selected);grenade&&!(grenade->flags&16u)){
                    magnetPreviewTarget=selected;
                    frame.magnetCargoFloorOffset=-grenade->bounds[2];
                }
            }
            // Publish the native seek before a component attaches. Grenades stay independent.
            std::array<int32_t,3> point,part;
            if(!peer.crane.attached&&peer.native.magnetBound&&
               simulation.attractNativeMagnetLoad(peer.native.actors[2],magnetPreviewTarget,true)==LevelSimulation::AttachmentPrepared&&
               simulation.nativeMagnetAttractionPoint(peer.native.actors[2],point)&&
               simulation.nativeMagnetCandidateAppliedPosition(magnetPreviewTarget,part)&&point[1]>part[1]){
                frame.pickupAttraction=point;
                for(size_t axis=0;axis<3;++axis)frame.magnetPickupStep[axis]=NativeTankTerrainPreparation::sar(
                    NativeActorCachedPose::add(point[axis],int32_t(0u-uint32_t(part[axis]))),1);
            }
        }
        if(const auto* cargo=simulation.nativeCarriedContactPose(1))
            frame.magnetCargoFloorOffset=-cargo->bounds[2];
        const auto& release=peer.releasedCargo;
        if(release.sequence)frame.releasedCargo={release.sequence,release.actor.generation,
            uint16_t(release.actor.slot),release.contacted};
        for(const auto& selected:peer.tankSelection){
            const int group=simulation.coopSelectionGroup(selected);
            if(group<0)continue;
            const int color=simulation.drive.controlGroups.group(group);
            const int rank=simulation.rankStyle(group);
            if(color<0||color>6||rank<0||rank>5)continue;
            NativeSelectedRankProgram::image(uint8_t(8+6*color+rank),selectionMarkers[selected.radar.slot]);
            selectedRadars[selected.radar.slot]=selectionMarkers[selected.radar.slot]!=123;
        }
    }
    if(frame.cranes[1].flags&2u){
        const auto& player=simulation.carrierPlayer(1);
        auto* resources=simulation.sidebarNativeResources();
        const auto inspect=[&](WorldActorLedger::Handle actor){
            if(!resources||!resources->graphicView||!simulation.actors.valid(actor))return false;
            const int cls=simulation.actors.slots[actor.slot].nativeClass;
            if(cls!=0&&cls!=2&&cls!=9&&cls!=30&&cls!=34)return false;
            NativeSidebarInspectionFrame display;
            const auto& art=sharedGameplaySidebar(simulation.playerCarrier.era);
            if(!simulation.prepareSidebarInspection(art,*resources->graphicView,true,uint8_t(simulation.tough),display,actor))
                return false;
            auto& panel=frame.inspection;
            panel.actorClass=uint8_t(display.actorClass);
            panel.members=uint8_t(display.health.members);
            panel.background=display.actorClass!=2||std::any_of(player.tankSelection.begin(),player.tankSelection.end(),
                [&](const auto& entry){return NativePhysicalLinks::same(entry.tank,actor)&&simulation.coopSelectionGroup(entry)>=0;});
            for(const auto& m:display.models)panel.models.push_back({m.model,uint16_t(m.prefixColor)});
            for(const auto& span:display.health.spans){
                const int left=std::clamp(span.left,0,168),right=std::clamp(span.right,0,168);
                const int top=std::clamp(span.top,0,480),bottom=std::clamp(span.bottom,0,480);
                if(left<right&&top<bottom)
                    panel.spans.push_back({uint16_t(left),uint16_t(top),uint16_t(right),uint16_t(bottom),span.color});
            }
            return true;
        };
        if(!inspect(inspectionAim)){
            for(auto i=player.tankSelection.rbegin();i!=player.tankSelection.rend();++i)
                if(simulation.coopSelectionGroup(*i)>=0&&inspect(i->tank))break;
        }
    }
    std::array<uint16_t,WorldActorLedger::Capacity> selectionRoots;
    selectionRoots.fill(65535);
    if(frame.cranes[1].flags&2u)for(int group=0;group<int(simulation.level.components.stacks.size());++group){
        const auto& parts=simulation.level.components.stacks[group];
        if(parts.empty()||!simulation.drive.selectionMember(group)||!simulation.drive.stats(group).ready)continue;
        const auto root=simulation.actorOwners.body(parts.front());
        if(!simulation.actors.valid(root))continue;
        for(int body:parts){
            const auto member=simulation.actorOwners.body(body);
            if(simulation.actors.valid(member))selectionRoots[member.slot]=uint16_t(root.slot|(body==parts.front()?0x8000u:0));
        }
    }
    frame.graphics.reserve(order.size());
    for (const auto handle : order) {
        if(simulation.nativeCommandGraphicOwned(context,handle))continue;
        const auto& record = context.graphics.records[handle.slot];
        auto& shellMaterial = context.transientGraphicMetadata[handle.slot];
        // In co-op, either camera can see this shell. Advance its native
        // chrome once even when the host's draw would cull it.
        if(record.kind==0&&simulation.actors.valid(record.owner)&&
           simulation.actors.slots[record.owner.slot].nativeClass==27&&
           !simulation.paused&&shellMaterial.chromeDrawnTick!=simulation.level.powerupTicks&&
           !simulation.stepNativeGraphicChrome(context,handle))return {};
        auto material = shellMaterial;
        if(record.kind==0&&simulation.actors.valid(record.owner))
            simulation.applyCoopCranePaint(context,record.owner,material);
        if (!(material.flagMask & 2u)) return {};
        if (!(material.flagBits & 2u)) continue;
        if (record.owner.slot < 0) return {};

        CoopWorldFrame::Graphic graphic;
        graphic.slot = uint16_t(handle.slot);
        graphic.generation = handle.generation;
        graphic.ownerSlot = uint16_t(record.owner.slot);
        graphic.ownerGeneration = record.owner.generation;
        graphic.model = record.model;
        graphic.kind = record.kind;
        graphic.flags = material.flagBits;
        graphic.flagMask = material.flagMask;
        if(record.kind==0&&simulation.actors.valid(record.owner)){
            const int cls=simulation.actors.slots[record.owner.slot].nativeClass;
            if(cls==0||cls==9)
                if(const auto* body=simulation.nativeBodyContactPose(record.owner);
                   body&&body->liquidShadow.known&&(graphic.flagMask&0x18u)==0x18u&&(graphic.flags&8u))
                    graphic.flags=uint8_t((graphic.flags&~16u)|(body->liquidShadow.graphicFlags&16u));
        }
        if((graphic.flags&graphic.flagMask&26u)==26u)
            simulation.nativeGraphicShadowParameters(context,handle,graphic.shadow);
        graphic.knownMaterial = uint8_t((material.paletteKnown ? 1 : 0) |
                                        (material.modeKnown ? 2 : 0) |
                                        (material.shadeKnown ? 4 : 0) |
                                        (material.faceColorKnown ? 8 : 0) |
                                        (material.chromeFacesKnown ? 16 : 0) |
                                        (material.coopGoldMetal ? 32 : 0));
        if(record.kind==0){
            const bool cargo=simulation.carrierPlayerForCarriedActor(record.owner)==1;
            if(cargo||simulation.carrierPlayerForActor(record.owner)==1)
                graphic.knownMaterial|=CoopWorldFrame::Graphic::GuestFlight;
            if(cargo||NativePhysicalLinks::same(record.owner,magnetPreviewTarget))
                graphic.knownMaterial|=CoopWorldFrame::Graphic::GuestMagnetTarget;
        }
        graphic.chromeFaces=material.chromeFaces;
        graphic.palette = material.palette;
        graphic.mode = material.rawMode;
        graphic.shade = uint8_t(material.shade);
        graphic.faceColor = material.faceColor;
        if(record.kind==0&&simulation.actors.valid(record.owner))
            graphic.selectionMarker=selectionMarkers[record.owner.slot];
        if(record.kind==0&&simulation.actors.valid(record.owner))
            graphic.selectionRoot=selectionRoots[record.owner.slot];
        if(record.kind==0&&NativePhysicalLinks::same(record.owner,pickupActor))graphic.pickupShade=pickupShade;
        if (!simulation.resolveNativeGraphicNodeMatrix(context, handle, graphic.matrix)) return {};
        const auto& binding = context.renderNodes->graphics[handle.slot];
        const auto& node = context.renderNodes->nodes[binding.node.slot];
        graphic.nodeFlags = node.flags & 15u;
        if(record.kind==0&&(simulation.carrierPlayerForActor(record.owner)==0||
                           simulation.carrierPlayerForCarriedActor(record.owner)==0))
            graphic.nodeFlags|=CoopWorldFrame::Graphic::HostFlight;
        if(record.kind==0&&selectedRadars[record.owner.slot])
            graphic.nodeFlags|=CoopWorldFrame::Graphic::GuestSelected;
        if(record.kind==0&&friendlyHover[record.owner.slot])
            graphic.nodeFlags|=CoopWorldFrame::Graphic::GuestHover;
        if (record.model >= sharedNativeGraphicModels().entries.size()) return {};
        const bool cached = sharedNativeGraphicModels().entries[record.model].cached != 65535;
        if (cached) {
            if (!context.clocks) return {};
            const auto& owner = context.clocks->owners[record.owner.slot + (record.kind ? 512 : 0)];
            if (!((material.flagMask & 1u) && !(material.flagBits & 1u)) &&
                owner.known && owner.sprite.sequence != 255) {
                graphic.spriteImage = uint16_t(owner.sprite.image());
            }
        } else {
            LevelSimulation::NativeGraphicLiquidClipPlan clip;
            if (!simulation.prepareNativeGraphicLiquidClip(context, handle, clip)) return {};
            if (clip.clipped) {
                graphic.nodeFlags |= 32u;
                graphic.liquidPlane = clip.plane;
            }
        }
        if(assumedLoops&&mission.phase==CoopWorldFrame::Mission::Phase::Playing&&
           frame.assumedLoops.size()<CoopWorldFrame::MaxAssumedLoops)
            if(auto loop=captureCoopAssumedLoop(simulation,context,graphic,record.owner))frame.assumedLoops.push_back(*loop);
        frame.graphics.push_back(graphic);
    }
    const auto markers=simulation.minimapMarkers(-1,false);
    frame.markers.reserve(markers.size());
    for(const auto& marker:markers)
        frame.markers.push_back({uint8_t(marker.icon|((marker.carrier+1)<<6)),int32_t(std::lround(marker.x*65536)),
                                 int32_t(std::lround(marker.z*65536))});
    if (!frame.valid()) return {};
    return frame;
}
