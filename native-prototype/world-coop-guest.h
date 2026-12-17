#pragma once
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

// Short render-only forecast from inputs the guest has actually sent. The
// authoritative frame still feeds targeting, touch arrival and game audio.
class CoopCranePrediction {
public:
    static constexpr uint64_t TickNs=49000000,InputIntervalNs=16000000;
    static constexpr uint64_t FirstDrawLeadNs=InputIntervalNs/2;
    static constexpr uint64_t RelativeStopQuietNs=40000000;
    static constexpr uint64_t MaxLeadNs=120000000,CorrectionNs=60000000;
    static constexpr uint64_t MaxMotionLeadNs=320000000;
    static constexpr size_t MaxMotionSamples=24;
    static constexpr double MaxCorrection=4.0,MaxContinuousStep=8.0;
    static bool eligible(const CoopWorldFrame& frame){
        return frame.mission.phase==CoopWorldFrame::Mission::Phase::Playing&&
               (frame.cranes[1].flags&19u)==3u&&
               (!(frame.cranes[1].flags&8u)||(frame.cranes[0].flags&1u));
    }
    static ContactVector origin(const CoopWorldFrame& frame){
        const auto& p=frame.cranes[1].position;
        return {p[0]/65536.0,p[1]/65536.0,p[2]/65536.0};
    }
    void reset(){
        pending_.clear();correction_={};confirmed_={};confirmedEligible_=false;
        partner_.reset();
        stoppedAt_.reset();
        stopSequence_=0;
        firstUnpreviewed_=lastUnpreviewed_=0;
        clearRelativeGap();
        correctedAt_=lastInput_=freshAt_=fence_=0;
        correctionDuration_=CorrectionNs;
        moveRate_=1;
    }
    void sent(const CoopCraneInput& input,uint64_t now,const CoopWorldFrame& frame,
              const CarrierInputTables& tables,std::optional<ContactVector> displayed={},uint64_t shownAt=0){
        using Kind=CoopCraneInput::Kind;
        if(input.kind==Kind::Home||input.kind==Kind::SetPause){
            pending_.clear();correction_={};stoppedAt_.reset();lastInput_=0;
            stopSequence_=0;
            firstUnpreviewed_=lastUnpreviewed_=0;
            clearRelativeGap();
            correctionDuration_=CorrectionNs;
            fence_=input.sequence;return;
        }
        if(!eligible(frame)||fence_)return;
        if(input.kind==Kind::StopAt){
            holdStop(frame,now,displayed,shownAt);
            stoppedAt_->x=input.x/65536.0;
            stoppedAt_->z=input.y/65536.0;
            stopSequence_=input.sequence;
            return;
        }
        if(input.kind!=Kind::Analog&&input.kind!=Kind::Relative)return;
        if(!input.x&&!input.y){
            const bool incomplete=!canAimStop(frame);
            holdStop(frame,now,displayed,shownAt);
            if(incomplete)stopSequence_=input.sequence;
            return;
        }
        const bool analog=input.kind==Kind::Analog;
        // Finish a swipe that was already being shown when snapshots went
        // quiet. Bound it by the age of the oldest outstanding sample and
        // require continuous input so a fresh swipe cannot start blind.
        const bool continuingSwipe=!analog&&!lastUnpreviewed_&&lastRelativeAt_&&
            now-lastRelativeAt_<RelativeStopQuietNs&&!pending_.empty()&&
            !pending_.back().analog&&now-pending_.front().at<MaxMotionLeadNs;
        if(analog)clearRelativeGap();
        else lastRelativeAt_=now;
        // Only samples actually received from the local device contribute.
        // A brief snapshot gap can retain those samples without inventing
        // more stick travel after the last one finishes its presentation.
        if(pending_.size()>=MaxMotionSamples||
           (!continuingSwipe&&now-freshAt_>=MaxMotionLeadNs)){
            // The host still receives this sample. A stop at the incomplete
            // displayed position would ask it to undo that movement.
            if(!firstUnpreviewed_)firstUnpreviewed_=input.sequence;
            lastUnpreviewed_=input.sequence;
            return;
        }
        Move move{input.sequence,now,{},analog};
        if(analog){
            CarrierMotion motion;
            if(!motion.queueViewVector(input.x,input.y))return;
            motion.tick();
            move.delta=motion.velocity;
        }else{
            // The host combines raw deltas before quantizing its native tick.
            // Retain small samples even when they add no visible motion yet.
            const auto* prior=pending_.empty()?nullptr:&pending_.back();
            const bool combine=prior&&!prior->analog&&
                prior->relative.firstSequence>frame.craneInputAck&&now-prior->relative.startedAt<TickNs;
            move.rawX=int16_t(input.x);
            move.rawY=int16_t(input.y);
            applyRelativeBatch(move,combine?prior->relative:RelativeBatch{input.sequence,now},tables);
            if(move.delta.length()==0){
                pending_.push_back(move);
                return;
            }
        }
        const auto elapsed=lastInput_?std::clamp(now-lastInput_,uint64_t(1),uint64_t(24000000)):InputIntervalNs;
        lastInput_=now;
        const bool resuming=stoppedAt_.has_value();
        const bool gradual=resuming||(correctionDuration_>CorrectionNs&&correcting(now));
        relativeRest_.reset();
        if(resuming&&!displayed)displayed=stoppedAt_;
        stoppedAt_.reset();
        stopSequence_=0;
        auto anchor=correctionAt(now);
        if(displayed){
            // A second device event can arrive before the next paint.
            // Only the lead from the preceding draw belongs in this anchor.
            const auto displayedLead=shownAt?lead(shownAt):lead(now);
            auto visible=*displayed-origin(frame)-displayedLead;
            visible.y=0;
            if(gradual||visible.length()<=MaxCorrection)anchor=visible;
        }
        // Finish presenting this input sample before resuming any
        // correction that might pull the crane in the other direction.
        // Relative input is an accumulated displacement. Only analog input is
        // a held velocity that needs scaling by the elapsed sampling time.
        if(analog)move.delta=move.delta*(double(elapsed)/TickNs);
        moveRate_=move.delta.length()*1e9/double(elapsed);
        beginCorrection(anchor,now+InputIntervalNs,gradual);
        pending_.push_back(move);
    }
    ContactVector stopPoint(const CoopWorldFrame& frame,uint64_t now,
                            std::optional<ContactVector> displayed,uint64_t shownAt)const{
        if(stoppedAt_)return *stoppedAt_;
        if(relativeRest_)return *relativeRest_;
        auto point=displayed.value_or(position(frame,now));
        // Keep undrawn mouse or touch deltas drained in the same event batch.
        if(!displayed||!shownAt)return point;
        for(const auto& move:pending_)
            if(!move.analog&&move.at>shownAt)point=point+move.delta;
        if(point.x==displayed->x&&point.z==displayed->z)return point;
        return projectBubble(*displayed,point,partnerPoint(frame));
    }
    bool canAimStop(const CoopWorldFrame& frame)const{
        return eligible(frame)&&!fence_&&!lastUnpreviewed_;
    }
    bool holdRelativeGap(const CoopWorldFrame& frame,uint64_t now,
                         std::optional<ContactVector> displayed,uint64_t shownAt){
        if(!eligible(frame)||fence_||!lastRelativeAt_||now-lastRelativeAt_>=RelativeStopQuietNs)return false;
        // A desktop frame with no delta may be between mouse samples. Hold
        // the displayed crane without discarding or stopping the queued motion.
        if(!relativeRest_)relativeRest_=stopPoint(frame,now,displayed,shownAt);
        return true;
    }
    void clearRelativeGap(){
        relativeRest_.reset();
        lastRelativeAt_=0;
    }
    void holdStop(const CoopWorldFrame& frame,uint64_t now,std::optional<ContactVector> displayed,uint64_t shownAt=0){
        if(!eligible(frame)||fence_)return;
        stoppedAt_=stopPoint(frame,now,displayed,shownAt);
        clearRelativeGap();
        pending_.clear();
        correction_={};
        lastInput_=0;
    }
    void discardUnsentFlight(uint64_t first){
        clearRelativeGap();
        while(!pending_.empty()&&pending_.back().sequence>=first)pending_.pop_back();
        if(firstUnpreviewed_>=first)firstUnpreviewed_=lastUnpreviewed_=0;
        else if(lastUnpreviewed_>=first)lastUnpreviewed_=first-1;
        if(!stopSequence_||stopSequence_>=first){
            stoppedAt_.reset();
            stopSequence_=0;
        }
        correction_={};
        correctionDuration_=CorrectionNs;
        lastInput_=pending_.empty()?0:pending_.back().at;
    }
    void received(const CoopWorldFrame& next,uint64_t now,const CarrierInputTables* tables=nullptr){
        const bool wasPredicting=confirmedEligible_&&hasOffset(now);
        const auto old=wasPredicting?presented(confirmed_,now,partner_):ContactVector{};
        const auto nextPoint=origin(next);
        const bool nextEligible=eligible(next);
        const auto difference=nextPoint-confirmed_;
        const bool settling=correctionDuration_>CorrectionNs&&correcting(now);
        const bool discontinuity=!confirmedEligible_||!nextEligible||
            (!stoppedAt_&&!settling&&difference.length()>(wasPredicting?MaxContinuousStep:2.0));
        confirmed_=nextPoint;
        partner_=partnerPoint(next);
        confirmedEligible_=nextEligible;
        freshAt_=now;
        if(fence_&&next.craneInputAck>=fence_)fence_=0;
        if(lastUnpreviewed_&&next.craneInputAck>=lastUnpreviewed_)firstUnpreviewed_=lastUnpreviewed_=0;
        while(!pending_.empty()&&pending_.front().sequence<=next.craneInputAck)pending_.pop_front();
        if(discontinuity){
            clearRelativeGap();
            pending_.clear();correction_={};stoppedAt_.reset();lastInput_=0;
            stopSequence_=0;
            if(!nextEligible)firstUnpreviewed_=lastUnpreviewed_=0;
            correctionDuration_=CorrectionNs;return;
        }
        if(stopSequence_&&next.craneInputAck>=stopSequence_){
            // One accepted resting pose. A blocked sweep resolves to its
            // actual contact point without a lingering correction animation.
            stoppedAt_.reset();stopSequence_=0;
            return;
        }
        // The host may acknowledge or advance after release. Rebase any
        // presentation error during the next deliberate movement instead.
        if(stoppedAt_)return;
        // A single predicted batch can span two actual host ticks. Rebuild
        // the unacknowledged tail using only the deltas the host still owes.
        if(tables&&!pending_.empty()&&!pending_.front().analog){
            const auto first=pending_.front().relative;
            if(first.firstSequence<=next.craneInputAck){
                RelativeBatch batch{pending_.front().sequence,first.startedAt};
                for(auto& move:pending_){
                    if(move.analog||move.relative.firstSequence!=first.firstSequence)break;
                    applyRelativeBatch(move,batch,*tables);
                    batch=move.relative;
                }
            }
        }
        if(settling&&difference.x==0&&difference.z==0)return;
        if(fence_||!wasPredicting){correction_={};return;}
        beginCorrection(old-nextPoint-lead(now),std::max(now,lastInput_+InputIntervalNs),settling);
    }
    bool animating(uint64_t now)const{
        return !fence_&&((!pending_.empty()&&now-pending_.back().at<InputIntervalNs)||
                        correcting(now));
    }
    bool hasOffset(uint64_t now)const{
        return !fence_&&(stoppedAt_||relativeRest_||!pending_.empty()||correcting(now));
    }
    ContactVector position(const CoopWorldFrame& frame,uint64_t now)const{
        const auto base=origin(frame);
        if(!eligible(frame)||!hasOffset(now))return base;
        return presented(base,now,partnerPoint(frame));
    }
private:
    static std::optional<ContactVector> partnerPoint(const CoopWorldFrame& frame){
        if(!(frame.cranes[0].flags&1u))return {};
        const auto& p=frame.cranes[0].position;
        return ContactVector{p[0]/65536.0,p[1]/65536.0,p[2]/65536.0};
    }
    static ContactVector projectBubble(ContactVector from,ContactVector to,
                                       const std::optional<ContactVector>& partner){
        if(!partner)return to;
        const auto hit=CoopCraneBubble::sweep(from,to,*partner);
        if(!hit)return to;
        const auto travel=to-from;
        const double advance=std::max(0.0,hit->fraction-CoopCraneBubble::PositionEpsilon/travel.length());
        return from+travel*advance+CoopCraneBubble::tangent(travel*(1-advance),hit->normal);
    }
    ContactVector presented(ContactVector base,uint64_t now,
                            const std::optional<ContactVector>& partner)const{
        const auto point=relativeRest_.value_or(presentationBase(base)+offset(now));
        // Keep an already displayed stop point while its acknowledgement is in flight.
        if((stoppedAt_||relativeRest_)&&(!partner||(point-*partner).length()>=CoopCraneBubble::Separation))return point;
        return projectBubble(base,point,partner);
    }
    ContactVector presentationBase(ContactVector confirmed)const{
        return stoppedAt_.value_or(confirmed);
    }
    void beginCorrection(ContactVector error,uint64_t start,bool gradual){
        error.y=0;
        const double distance=error.length();
        correctionDuration_=CorrectionNs;
        if(gradual&&distance>0){
            const double speed=std::clamp(moveRate_*.5,.5,8.0);
            correctionDuration_=std::max(CorrectionNs+1,uint64_t(1.5e9*distance/speed));
        }else if(distance>MaxCorrection)error=error*(MaxCorrection/distance);
        correction_=error;
        correctedAt_=start;
    }
    bool correcting(uint64_t now)const{
        return correction_.length()>0&&now<correctedAt_+correctionDuration_;
    }
    ContactVector offset(uint64_t now)const{
        return lead(now)+correctionAt(now);
    }
    ContactVector correctionAt(uint64_t now)const{
        const auto elapsed=now>correctedAt_?now-correctedAt_:0;
        const auto part=1.0-std::min(1.0,double(elapsed)/correctionDuration_);
        return correction_*(part*part*(3-2*part));
    }
    static ContactVector relativeStep(const CarrierInputTables& tables,int16_t x,int16_t y){
        CarrierInputFilter filter;
        CarrierMotion motion;
        int horizontal=0,vertical=0;
        if(!filter.step(tables,CarrierMotion::relativeAxis(x),CarrierMotion::relativeAxis(y),0,horizontal,vertical)||
           !motion.queueViewVector(horizontal,vertical))return {};
        motion.tick();
        return motion.velocity;
    }
    struct RelativeBatch {
        uint64_t firstSequence=0,startedAt=0;
        int16_t x=0,y=0;
        ContactVector step{};
    };
    struct Move {
        uint64_t sequence,at;
        ContactVector delta;
        bool analog;
        RelativeBatch relative{};
        int16_t rawX=0,rawY=0;
    };
    static void applyRelativeBatch(Move& move,RelativeBatch batch,const CarrierInputTables& tables){
        const auto add=[](int16_t current,int16_t amount){
            return int16_t(std::clamp(int32_t(current)+amount,int32_t(INT16_MIN),int32_t(INT16_MAX)));
        };
        batch.x=add(batch.x,move.rawX);
        batch.y=add(batch.y,move.rawY);
        const auto step=relativeStep(tables,batch.x,batch.y);
        move.delta=step-batch.step;
        batch.step=step;
        move.relative=batch;
    }
    ContactVector lead(uint64_t now)const{
        ContactVector result{};
        for(const auto& move:pending_){
            if(move.at>now)continue;
            const auto age=now-move.at;
            const double portion=move.analog?
                double(std::min(age+FirstDrawLeadNs,InputIntervalNs))/InputIntervalNs:1.0;
            result=result+move.delta*portion;
        }
        return result;
    }
    std::deque<Move> pending_;
    std::optional<ContactVector> stoppedAt_,relativeRest_;
    uint64_t lastRelativeAt_=0;
    uint64_t stopSequence_=0,firstUnpreviewed_=0,lastUnpreviewed_=0;
    ContactVector correction_{},confirmed_{};
    bool confirmedEligible_=false;
    std::optional<ContactVector> partner_;
    uint64_t correctedAt_=0,lastInput_=0,freshAt_=0,fence_=0;
    uint64_t correctionDuration_=CorrectionNs;
    double moveRate_=1;
};

// Show the initial attraction or release while the host owns the physical
// action. Identity checks cover objects that retire while an input is in flight.
class CoopGuestEffectPlayback {
    using Graphic=CoopWorldFrame::Graphic;
    struct Effect {
        Graphic graphic;
        std::array<int32_t,3> velocity{};
        uint16_t source=65535;
        uint64_t sourceGeneration=0,birth=0;
        uint32_t tick=0;
        uint8_t spriteSequence=255;
        int duration=10;
        bool started=false;
        double age=0;
    };
public:
    void reset(){effects_.clear();serial_=lastDraw_=0;}
    bool active()const{
        return std::any_of(effects_.begin(),effects_.end(),[](const auto& effect){return effect.age<effect.duration;});
    }
    void receive(const uint8_t* bytes,size_t size,uint64_t epoch,int level,bool sprite=false){
        const size_t payload=sprite?1:3*4+2+8;
        if(size<payload)return;
        auto event=CoopWorldFrame::decode(bytes,size-payload);
        if(!event||event->epoch!=epoch||event->level!=level||event->sequence<=serial_||
           event->graphics.size()!=1||event->graphics.front().kind!=1)return;
        size_t at=size-payload;
        const auto read=[&](unsigned count){
            uint64_t value=0;
            for(unsigned i=0;i<count;++i)value|=uint64_t(bytes[at++])<<(8*i);
            return value;
        };
        Effect effect;
        effect.graphic=event->graphics.front();
        if(sprite){
            effect.spriteSequence=uint8_t(read(1));
            if(effect.spriteSequence<3||effect.spriteSequence>13)return;
            const auto* program=sharedNativeSpriteGraphicCatalog().find(effect.spriteSequence);
            if(!program||program->loop||program->first!=effect.graphic.spriteImage||
               program->first+program->count>631||effect.graphic.model!=620+effect.spriteSequence)return;
            effect.duration=program->count*std::max(1,program->ticks);
        }else{
            for(auto& speed:effect.velocity)speed=int32_t(uint32_t(read(4)));
            effect.source=uint16_t(read(2));
            effect.sourceGeneration=read(8);
        }
        effect.birth=SDL_GetTicksNS();
        effect.tick=event->simulationTick;
        serial_=event->sequence;
        if(effects_.size()==(sprite?64u:16u))effects_.pop_front();
        effects_.push_back(effect);
    }
    void draw(const CoopWorldFrame& authority,const CoopWorldFrame*& current,
              std::optional<CoopWorldFrame>& sample,uint64_t now){
        const auto elapsed=lastDraw_?now-lastDraw_:0;
        lastDraw_=now;
        if(effects_.empty())return;
        if(!sample)sample=*current;
        auto& rows=sample->graphics;
        for(auto& effect:effects_){
            if(current->mission.phase!=CoopWorldFrame::Mission::Phase::Paused&&
               (effect.spriteSequence==255||effect.started)){
                const auto visible=std::min(now-effect.birth,elapsed);
                const double advance=double(visible)/CoopCranePrediction::TickNs;
                effect.age+=effect.spriteSequence==255?advance:std::min(advance,1.0);
            }
            effect.started=true;
            std::erase_if(rows,[&](const Graphic& row){
                return (row.kind==1&&row.ownerSlot==effect.graphic.ownerSlot&&
                        row.ownerGeneration==effect.graphic.ownerGeneration)||
                       (row.kind==0&&row.ownerSlot==effect.source&&row.ownerGeneration==effect.sourceGeneration);
            });
            if(effect.age>=effect.duration)continue;
            auto row=effect.graphic;
            if(effect.spriteSequence!=255){
                const auto* program=sharedNativeSpriteGraphicCatalog().find(effect.spriteSequence);
                row.spriteImage=uint16_t(program->first+int(effect.age)/std::max(1,program->ticks));
                const auto host=std::find_if(authority.graphics.begin(),authority.graphics.end(),[&](const Graphic& actual){
                    return actual.kind==1&&actual.ownerSlot==row.ownerSlot&&actual.ownerGeneration==row.ownerGeneration;
                });
                if(host!=authority.graphics.end())effect.graphic.matrix=row.matrix=host->matrix;
            }
            const auto occupied=[&](uint16_t slot,uint16_t owner){
                return std::any_of(rows.begin(),rows.end(),[&](const auto& present){
                    return present.slot==slot||(present.kind==1&&present.ownerSlot==owner);
                });
            };
            if(occupied(row.slot,row.ownerSlot)){
                std::array<bool,CoopWorldFrame::MaxGraphics> slots{};
                std::array<bool,912> owners{};
                for(const auto& present:rows){
                    slots[present.slot]=true;
                    if(present.kind==1)owners[present.ownerSlot]=true;
                }
                const auto slot=std::find(slots.begin(),slots.end(),false);
                const auto owner=std::find(owners.begin(),owners.end(),false);
                if(slot==slots.end()||owner==owners.end())continue;
                row.slot=uint16_t(slot-slots.begin());
                row.ownerSlot=uint16_t(owner-owners.begin());
            }
            if(effect.spriteSequence==255){
                const double scale=std::pow(double(0xcccc)/65536.0,effect.age);
                for(int axis=0;axis<3;++axis){
                    for(int col=0;col<3;++col)row.matrix[axis*4+col]=int32_t(std::lround(row.matrix[axis*4+col]*scale));
                    row.matrix[axis*4+3]=NativeActorCachedPose::add(row.matrix[axis*4+3],
                        int32_t(std::clamp(std::llround(effect.velocity[axis]*effect.age),-2147483648LL,2147483647LL)));
                }
            }
            rows.push_back(row);
        }
        std::erase_if(effects_,[&](const auto& effect){
            return effect.age>=effect.duration&&int32_t(authority.simulationTick-effect.tick)>=effect.duration&&
                   (current->presentationTick<0||current->presentationTick>=effect.tick+double(effect.duration));
        });
        current=&*sample;
    }
private:
    std::deque<Effect> effects_;
    uint64_t serial_=0,lastDraw_=0;
};

class CoopGuestMagnetMotion {
    using Graphic=CoopWorldFrame::Graphic;
    struct Pose {
        uint16_t slot=0,owner=0;
        uint64_t generation=0,ownerGeneration=0;
        ContactVector position;
        static Pose read(const Graphic& graphic){
            return {graphic.slot,graphic.ownerSlot,graphic.generation,graphic.ownerGeneration,
                SourceCombat::worldPoint({graphic.matrix[3],graphic.matrix[7],graphic.matrix[11]})};
        }
        bool sameOwner(const Pose& pose)const{return owner==pose.owner&&ownerGeneration==pose.ownerGeneration;}
        bool sameOwner(const Graphic& graphic)const{
            return graphic.ownerSlot==owner&&graphic.ownerGeneration==ownerGeneration;
        }
        bool sameGraphic(const Graphic& graphic)const{
            return graphic.slot==slot&&graphic.generation==generation&&sameOwner(graphic);
        }
    };
    struct Preview {
        Pose start;
        std::optional<ContactVector> pickupStep;
        ContactVector pickupAnchor{};
        uint64_t sequence,startedAt,confirmedAt=0;
        double floorOffset=0,lastY=0;
        double landingHeight=0;
        bool landing=false,releaseApplied=false;
        bool bufferedSeek=false,seedFromDraw=false,cancelledSeek=false;
        std::optional<ContactVector> lastLiftPose;
    };
    struct Handoff {Pose actor;uint32_t tick;};
    struct Drop {
        std::optional<Preview> motion;
        std::optional<Handoff> handoff;
        bool sameOwner(const auto& cargo)const{
            return motion?motion->start.sameOwner(cargo):handoff&&handoff->actor.sameOwner(cargo);
        }
    };
public:
    void reset(){displayed_.reset();preview_.reset();drops_.clear();handoff_.reset();approached_.reset();nearby_.clear();}
    void remember(const CoopWorldFrame& drawn,const CoopWorldFrame* authority=nullptr){
        const auto* cargo=target(drawn);
        displayed_=cargo?std::optional(Pose::read(*cargo)):std::nullopt;
        if(authority&&preview_&&preview_->bufferedSeek){
            const auto* carried=target(*authority);
            if(carried&&(carried->knownMaterial&Graphic::GuestFlight)&&preview_->start.sameGraphic(*carried)){
                const auto graphic=std::find_if(drawn.graphics.begin(),drawn.graphics.end(),
                    [&](const auto& row){return preview_->start.sameGraphic(row);});
                if(graphic!=drawn.graphics.end())displayed_=Pose::read(*graphic);
            }
        }
        nearby_.clear();
        if(!authority||(authority->pickupTargets.empty()&&authority->mountedPickupTargets.empty()))return;
        std::array<uint64_t,512> generations{};
        for(const auto* targets:{&authority->pickupTargets,&authority->mountedPickupTargets})
            for(const auto& row:*targets)if(row.preview)generations[row.actor]=row.generation;
        for(const auto& graphic:drawn.graphics){
            if(graphic.kind||graphic.ownerSlot>=generations.size()||
               generations[graphic.ownerSlot]!=graphic.ownerGeneration)continue;
            nearby_.push_back(Pose::read(graphic));
            generations[graphic.ownerSlot]=0;
        }
    }
    std::optional<ContactVector> displayedCargo(const CoopWorldFrame& frame)const{
        const auto* cargo=target(frame);
        if(!cargo||!(cargo->knownMaterial&Graphic::GuestFlight)||!displayed_||
           !displayed_->sameGraphic(*cargo))return {};
        return displayed_->position;
    }
    void begin(const CoopWorldFrame& frame,bool arming,uint64_t sequence,uint64_t now,
               std::optional<ContactVector> crane={},std::optional<ContactVector> releasePoint={}){
        const auto* cargo=target(frame);
        std::array<int32_t,3> pickupStep=frame.magnetPickupStep;
        std::array<int32_t,3> pickupAnchor=frame.pickupAttraction;
        const auto delta=crane.value_or(CoopCranePrediction::origin(frame))-CoopCranePrediction::origin(frame);
        const bool selected=arming&&!sequence&&hostSeeking(frame,cargo);
        const bool emptyArmedSweep=!cargo&&(frame.cranes[1].flags&4u);
        const auto* mounted=arming&&!selected&&(sequence||emptyArmedSweep)?mountedPickup(frame,delta):nullptr;
        if(mounted){
            cargo=mounted;
            const auto offset=SourceCombat::fixedPoint(delta);
            for(size_t axis=0;axis<3;++axis){
                const auto at=NativeActorCachedPose::add(frame.pickupAttraction[axis],offset[axis]);
                pickupAnchor[axis]=at;
                pickupStep[axis]=NativeTankTerrainPreparation::sar(
                    NativeActorCachedPose::add(at,int32_t(0u-uint32_t(cargo->matrix[axis*4+3]))),1);
            }
        }else if(arming&&!selected&&frame.pickupRadius&&std::max(std::abs(delta.x),std::abs(delta.z))<=frame.pickupRadius){
            // Re-evaluate at the displayed position, including contenders
            // that native selection can see but cannot animate locally.
            cargo=nullptr;
            const auto offset=SourceCombat::fixedPoint(delta);
            auto center=frame.pickupCenter;
            for(size_t axis=0;axis<3;++axis)center[axis]=NativeActorCachedPose::add(center[axis],offset[axis]);
            const CoopWorldFrame::PickupTarget* best=nullptr;
            int32_t distance=LevelSimulation::NativeMagnetRadiusSquared;
            for(const auto& row:frame.pickupTargets){
                if(row.position[1]>=center[1])continue;
                const int32_t candidate=LevelSimulation::nativeMagnetCandidateDistance(center,row.position);
                if(candidate<distance){distance=candidate;best=&row;}
            }
            if(best&&best->preview){
                const auto visual=std::find_if(frame.graphics.begin(),frame.graphics.end(),[&](const auto& row){
                    return !row.kind&&row.ownerSlot==best->actor&&row.ownerGeneration==best->generation;
                });
                if(visual!=frame.graphics.end())cargo=&*visual;
                for(size_t axis=0;axis<3;++axis){
                    const auto attraction=NativeActorCachedPose::add(frame.pickupAttraction[axis],offset[axis]);
                    pickupAnchor[axis]=attraction;
                    pickupStep[axis]=NativeTankTerrainPreparation::sar(
                        NativeActorCachedPose::add(attraction,int32_t(0u-uint32_t(best->position[axis]))),1);
                }
            }
        }else if(arming&&!selected&&(!sequence||delta.length()>.5)){
            if(!sequence&&frame.mountedPickupRadius)approached_.reset();
            return;
        }
        if(!arming)approached_.reset();
        if(arming&&!sequence){
            if(!cargo){approached_.reset();return;}
            if(approached_&&approached_->sameOwner(*cargo))return;
        }
        if(!cargo||arming==bool(cargo->knownMaterial&Graphic::GuestFlight)){
            if(!arming){
                std::optional<Pose> lifted;
                double floorOffset=frame.magnetCargoFloorOffset/65536.0;
                if(preview_&&preview_->lastLiftPose){
                    lifted=preview_->start;
                    lifted->position=*preview_->lastLiftPose;
                    floorOffset=preview_->floorOffset;
                }else if((frame.cranes[1].flags&4u)&&cargo&&displayed_&&displayed_->sameGraphic(*cargo)){
                    // A long-running attraction has already handed off to the live host pose.
                    lifted=displayed_;
                }
                if(lifted){
                    Preview fall{*lifted,{},{},sequence,now};
                    fall.floorOffset=floorOffset;
                    fall.lastY=lifted->position.y;
                    fall.cancelledSeek=true;
                    std::erase_if(drops_,[&](const Drop& drop){return drop.sameOwner(*lifted);});
                    drops_.push_back({fall,{}});
                }
                preview_.reset();
            }
            return;
        }
        auto start=displayed_&&displayed_->sameGraphic(*cargo)?*displayed_:Pose::read(*cargo);
        if(arming){
            const auto drawn=std::find_if(nearby_.begin(),nearby_.end(),[&](const auto& pose){return pose.sameGraphic(*cargo);});
            if(drawn!=nearby_.end())start=*drawn;
        }
        if(!arming&&releasePoint)start.position=*releasePoint;
        std::optional<ContactVector> step;
        if(arming){
            const auto velocity=SourceCombat::worldPoint(pickupStep);
            const auto length=velocity.length();
            if(velocity.y<=0||length<=0)return;
            step=length>1.0?velocity*(1.0/length):velocity;
        }
        auto anchor=SourceCombat::worldPoint(pickupAnchor);
        if(step&&anchor.y<=start.position.y)anchor=start.position+*step*2;
        Preview motion{start,step,anchor,sequence,now,0,frame.magnetCargoFloorOffset/65536.0,start.position.y};
        if(arming){
            std::erase_if(drops_,[&](const Drop& drop){return drop.sameOwner(*cargo);});
            motion.bufferedSeek=selected||mounted;
            motion.seedFromDraw=selected;
            preview_=motion;
            approached_=start;
        }else{
            // Each released owner finishes its own fall while the crane handles another part.
            std::erase_if(drops_,[&](const Drop& drop){return drop.sameOwner(*cargo);});
            drops_.push_back({motion,{}});
            preview_.reset();
        }
    }
    void approach(const CoopWorldFrame& frame,const std::array<int32_t,3>& at,uint64_t now){
        if(preview_||handoff_)return;
        const auto* cargo=target(frame);
        if(cargo&&(cargo->knownMaterial&Graphic::GuestFlight))return;
        if(frame.pickupRadius||frame.mountedPickupRadius||hostSeeking(frame,cargo))
            begin(frame,true,0,now,SourceCombat::worldPoint(at));
    }
    bool animating(uint64_t now)const{
        return std::any_of(drops_.begin(),drops_.end(),[](const Drop& drop){return bool(drop.motion);})||
               (preview_&&(preview_->confirmedAt||
                          now-preview_->startedAt<CoopCranePrediction::MaxLeadNs));
    }
    bool previewingPickup(WorldActorLedger::Handle actor)const{
        return preview_&&preview_->pickupStep&&preview_->start.owner==actor.slot&&
               preview_->start.ownerGeneration==actor.generation;
    }
    void draw(const CoopWorldFrame& authority,const CoopWorldFrame*& current,
              std::optional<CoopWorldFrame>& sample,uint64_t now,const ContactWorld* world=nullptr){
        for(auto& drop:drops_)drawMotion(drop.motion,drop.handoff,authority,current,sample,now,world);
        std::erase_if(drops_,[](const Drop& drop){return !drop.motion&&!drop.handoff;});
        drawMotion(preview_,handoff_,authority,current,sample,now,world);
    }
private:
    void drawMotion(std::optional<Preview>& motion,std::optional<Handoff>& handoff,
                    const CoopWorldFrame& authority,const CoopWorldFrame*& current,
                    std::optional<CoopWorldFrame>& sample,uint64_t now,const ContactWorld* world){
        if(handoff){
            const double displayedTick=current->presentationTick<0?current->simulationTick:current->presentationTick;
            if(displayedTick<handoff->tick)drawAuthorityOwner(handoff->actor,authority,current,sample);
            else handoff.reset();
        }
        if(!motion)return;
        auto& release=*motion;
        const auto locate=[&](const CoopWorldFrame& frame){
            return std::find_if(frame.graphics.begin(),frame.graphics.end(),[&](const auto& graphic){
                return release.start.sameGraphic(graphic);
            });
        };
        const auto latest=locate(authority);
        const auto drawn=locate(*current);
        if(!release.pickupStep){
            const auto matches=[&](const auto& receipt){
                return receipt.sequence==release.sequence&&receipt.actor==release.start.owner&&
                       receipt.generation==release.start.ownerGeneration;
            };
            const auto prior=std::find_if(authority.priorReleases.begin(),authority.priorReleases.end(),matches);
            const auto* receipt=matches(authority.releasedCargo)?&authority.releasedCargo:
                prior==authority.priorReleases.end()?nullptr:&*prior;
            // The host reports its latest release. A later receipt cannot revoke this owner's acceptance.
            release.releaseApplied=release.releaseApplied||receipt;
            constexpr double MaxDropTicks=64.0;
            const double elapsedTicks=double(now-release.startedAt)/CoopCranePrediction::TickNs;
            if(latest==authority.graphics.end()||elapsedTicks>=MaxDropTicks||
               (!release.releaseApplied&&authority.magnetInputAck>=release.sequence)){
                // An older buffered frame can still show the attached or
                // airborne actor. Only this owner skips that old pose.
                handoff=Handoff{release.start,authority.simulationTick};
                drawAuthorityOwner(release.start,authority,current,sample);
                motion.reset();
                return;
            }
            if(drawn==current->graphics.end())return;
            // Cover a delayed input receipt while keeping a lost release
            // bounded well before a full free fall.
            constexpr double UnconfirmedDropTicks=5.0;
            const double ticks=release.releaseApplied?elapsedTicks:std::min(elapsedTicks,UnconfirmedDropTicks);
            auto target=release.start.position;
            const double releaseOffset=release.cancelledSeek?0:.25;
            target.y-=releaseOffset+.0625*ticks*(ticks+1);
            if((receipt&&receipt->contacted)||release.landing){
                const auto contact=Pose::read(*latest).position;
                if(!release.landing){
                    release.landing=true;
                    release.landingHeight=contact.y;
                }
                if(std::min(target.y,release.lastY)<=release.landingHeight){
                    handoff=Handoff{release.start,authority.simulationTick};
                    drawAuthorityOwner(release.start,authority,current,sample);
                    motion.reset();
                    return;
                }
                // Keep drawing the fall even if the host has already joined
                // the part to a tank. Align to the confirmed socket at the end.
                const double blend=std::clamp(1-(target.y-release.landingHeight),0.0,1.0);
                target.x+=(contact.x-target.x)*blend;
                target.z+=(contact.z-target.z)*blend;
            }else if(release.releaseApplied)target.y=std::max(target.y,Pose::read(*latest).position.y-.75);
            if(world)target.y=std::max(target.y,std::min(release.start.position.y-releaseOffset,
                world->height(target.x,target.z)/65536.0+release.floorOffset));
            release.lastY=target.y=std::min(release.lastY,target.y);
            translateOwner(release.start,target-Pose::read(*drawn).position,current,sample);
            return;
        }
        if(latest==authority.graphics.end()){
            // Keep a retired pickup out of older buffered draws.
            handoff=Handoff{release.start,authority.simulationTick};
            drawAuthorityOwner(release.start,authority,current,sample);
            motion.reset();
            return;
        }
        if(drawn==current->graphics.end()){
            motion.reset();
            return;
        }
        const bool attached=(latest->knownMaterial&(Graphic::GuestFlight|Graphic::GuestMagnetTarget))==
                            (Graphic::GuestFlight|Graphic::GuestMagnetTarget);
        // The host may already be several lift steps ahead of the buffered view.
        // Move from the last rendered stack pose and continue across attachment.
        if(release.seedFromDraw){
            release.start.position=Pose::read(*drawn).position;
            release.seedFromDraw=false;
        }
        if(attached&&!release.bufferedSeek){
            handoff=Handoff{release.start,authority.simulationTick};
            drawAuthorityOwner(release.start,authority,current,sample);
            motion.reset();
            return;
        }
        const bool accepted=release.sequence?authority.magnetInputAck>=release.sequence:
            bool(latest->knownMaterial&Graphic::GuestMagnetTarget);
        if(accepted&&!release.confirmedAt)release.confirmedAt=now;
        if(!release.sequence&&!release.confirmedAt&&now-release.startedAt>=CoopCranePrediction::MaxLeadNs)
            release.confirmedAt=now;
        const auto latestTime=release.confirmedAt?release.confirmedAt:now;
        const auto elapsed=latestTime-release.startedAt;
        const double ticks=double(elapsed)/CoopCranePrediction::TickNs;
        const auto reach=release.pickupAnchor-release.start.position;
        const double distance=reach.length();
        const double travel=std::min(distance,(ticks+.5)*release.pickupStep->length());
        auto target=release.start.position;
        if(distance>0)target=target+reach*(travel/distance);
        if(release.confirmedAt){
            auto remote=Pose::read(*latest).position;
            if(attached)remote=remote+CoopCranePrediction::origin(*current)-CoopCranePrediction::origin(authority);
            const auto duration=release.bufferedSeek?2*CoopCranePrediction::TickNs:CoopCranePrediction::CorrectionNs;
            const auto weight=std::min(double(now-release.confirmedAt)/duration,1.0);
            if(weight>=1.0||(!release.bufferedSeek&&(remote-target).length()>CoopCranePrediction::MaxContinuousStep)){
                handoff=Handoff{release.start,authority.simulationTick};
                drawAuthorityOwner(release.start,authority,current,sample);
                motion.reset();
                return;
            }
            target=target+(remote-target)*(weight*weight*(3-2*weight));
        }
        release.lastLiftPose=target;
        translateOwner(release.start,target-Pose::read(*drawn).position,current,sample);
    }
    static void translateOwner(const Pose& actor,ContactVector offset,const CoopWorldFrame*& current,
                               std::optional<CoopWorldFrame>& sample){
        const auto delta=SourceCombat::fixedPoint(offset);
        if(!sample)sample=*current;
        for(auto& graphic:sample->graphics)if(!graphic.kind&&actor.sameOwner(graphic))
            for(int axis=0;axis<3;++axis)graphic.matrix[axis*4+3]=NativeActorCachedPose::add(
                graphic.matrix[axis*4+3],delta[axis]);
        current=&*sample;
    }
    static void drawAuthorityOwner(const Pose& actor,const CoopWorldFrame& authority,
                                   const CoopWorldFrame*& current,std::optional<CoopWorldFrame>& sample){
        if(current==&authority)return;
        if(!sample)sample=*current;
        auto& rows=sample->graphics;
        std::erase_if(rows,[&](const Graphic& row){return actor.sameOwner(row);});
        for(auto row:authority.graphics)if(actor.sameOwner(row)){
            if(row.knownMaterial&Graphic::GuestFlight)
                for(int axis=0;axis<3;++axis)row.matrix[axis*4+3]=NativeActorCachedPose::add(
                    row.matrix[axis*4+3],current->cranes[1].position[axis]-authority.cranes[1].position[axis]);
            const auto existing=std::find_if(rows.begin(),rows.end(),[&](const Graphic& old){return old.slot==row.slot;});
            if(existing!=rows.end())*existing=row;
            else rows.push_back(row);
        }
        current=&*sample;
    }
    static const Graphic* mountedPickup(const CoopWorldFrame& frame,ContactVector delta){
        if(!frame.mountedPickupRadius||std::max(std::abs(delta.x),std::abs(delta.z))>frame.mountedPickupRadius)
            return nullptr;
        const auto aim=CoopCranePrediction::origin(frame)+delta;
        const CoopWorldFrame::PickupTarget* best=nullptr;
        int distance=LevelSimulation::NativeMagnetRadiusSquared,runnerUp=distance;
        for(const auto& row:frame.mountedPickupTargets){
            int candidate;
            if(!Crane::magnetDistanceFrom(aim,SourceCombat::worldPoint(row.position),candidate))continue;
            if(candidate<distance){runnerUp=distance;distance=candidate;best=&row;}
            else runnerUp=std::min(runnerUp,candidate);
        }
        // Defer near ties to the host's exact stack/obstacle ordering.
        if(!best||!best->preview||runnerUp-distance<=16)return nullptr;
        const auto graphic=std::find_if(frame.graphics.begin(),frame.graphics.end(),[&](const auto& row){
            return !row.kind&&row.ownerSlot==best->actor&&row.ownerGeneration==best->generation&&
                   !(row.knownMaterial&Graphic::GuestFlight);
        });
        return graphic==frame.graphics.end()?nullptr:&*graphic;
    }
    static bool hostSeeking(const CoopWorldFrame& frame,const Graphic* cargo){
        return (frame.cranes[1].flags&4u)&&frame.magnetPickupStep[1]>0&&cargo&&
               !(cargo->knownMaterial&Graphic::GuestFlight);
    }
    static const Graphic* target(const CoopWorldFrame& frame){
        const Graphic* seeking=nullptr;
        for(const auto& row:frame.graphics){
            if(!(row.knownMaterial&Graphic::GuestMagnetTarget))continue;
            if(row.knownMaterial&Graphic::GuestFlight)return &row;
            if(!seeking)seeking=&row;
        }
        return seeking;
    }
    std::optional<Pose> displayed_;
    std::optional<Pose> approached_;
    std::vector<Pose> nearby_;
    std::optional<Preview> preview_;
    std::optional<Handoff> handoff_;
    std::vector<Drop> drops_;
};

// The guest loads the same level data for drawing. Only host frames supply
// live object state. The guest never advances combat, physics or the mission.
class CoopGuestTankResponses {
public:
    using Sound=CoopWorldFrame::Sound;
    void local(uint64_t sequence,uint8_t sample,uint8_t rank){
        if(pending_.size()>=MaxPending)return;
        Sound sound;
        sound.bank=4;
        sound.sample=sample;
        sound.level=rank;
        sound.gain=uint16_t(std::lround(TankAudio::responseGain(rank)*256));
        local_[sequence%local_.size()]={sequence,sample};
        pending_.push_back(sound);
    }
    void remote(const Sound& sound){
        if(sound.inputSequence&&local_[sound.inputSequence%local_.size()]==
                               std::pair{sound.inputSequence,sound.sample})return;
        if(pending_.size()<MaxPending)pending_.push_back(sound);
    }
    std::optional<Sound> take(){
        if(pending_.empty())return {};
        const auto sound=pending_.front();
        pending_.pop_front();
        return sound;
    }
    void clearPending(){pending_.clear();}
    void reset(){pending_.clear();local_={};}
private:
    static constexpr size_t MaxPending=5;
    std::deque<Sound> pending_;
    std::array<std::pair<uint64_t,uint8_t>,64> local_{};
};

static void constrainCoopGuestPartnerPresentation(const CoopWorldFrame& confirmed,CoopWorldFrame& drawn){
    if(!(confirmed.cranes[0].flags&drawn.cranes[0].flags&drawn.cranes[1].flags&1u))return;
    const auto ordinary=SourceCombat::worldPoint(confirmed.cranes[0].position);
    const auto remote=SourceCombat::worldPoint(drawn.cranes[0].position);
    const auto local=SourceCombat::worldPoint(drawn.cranes[1].position);
    const auto travel=remote-ordinary;
    const double length=travel.length();
    // Limit the delayed pose when the latest host pose is clear. Treat large
    // discontinuities as native recalls instead of sweeping across the map.
    if(length==0||length>8||(ordinary-local).length()<CoopCraneBubble::Separation)return;
    const auto hit=CoopCraneBubble::sweep(ordinary,remote,local);
    if(!hit)return;
    const auto at=SourceCombat::fixedPoint(ordinary+travel*
        std::max(0.,hit->fraction-CoopCraneBubble::PositionEpsilon/length));
    std::array<int32_t,3> delta{};
    for(int axis=0;axis<3;++axis)delta[axis]=at[axis]-drawn.cranes[0].position[axis];
    drawn.cranes[0].position=at;
    for(auto& graphic:drawn.graphics)if(graphic.nodeFlags&CoopWorldFrame::Graphic::HostFlight)
        for(int axis=0;axis<3;++axis)
            graphic.matrix[axis*4+3]=NativeActorCachedPose::add(graphic.matrix[axis*4+3],delta[axis]);
    const auto first=std::find_if(drawn.magnetStrips.begin(),drawn.magnetStrips.end(),
                                  [](const auto& strip){return strip.player==0;});
    if(first!=drawn.magnetStrips.end()){
        // Keep the target fixed, moving only the shared emitter vertex.
        const auto origin=first->from;
        const auto adjust=[&](auto& point){
            if(point!=origin)return;
            for(int axis=0;axis<3;++axis)point[axis]=NativeActorCachedPose::add(point[axis],delta[axis]);
        };
        for(auto& strip:drawn.magnetStrips)if(strip.player==0){
            adjust(strip.previous);
            adjust(strip.from);
            adjust(strip.to);
        }
    }
}

class CoopGuestCampaign {
    GameplayPerformance* performance_=nullptr;
public:
    explicit CoopGuestCampaign(GameplayPerformance* performance=nullptr):performance_(performance){}
    bool connect(const std::string& address, uint16_t port, const CoopLanSession::ContentId& content) {
        ambientAudio_.reset();
        worldAudio_.close();
        audioPhase_.reset();
        commandResponses_.reset();
        playedMagnetCues_={};
        lastSound_=audioSequence_=0;
        lastPaint_=0;
        cameraMoving_=false;
        followingOpeningCamera_=false;
        skyPan_={};
        ambientSequence_=0;
        engineGenerations_.fill(0);
        outcome_.reset();
        sidebar_.reset();
        sidebarVisible_=true;
        showHealth_=false;
        inspectionSequence_=0;
        replica_.reset(0,0);
        prediction_.reset();
        magnetMotion_.reset();
        intakePlayback_.reset();
        spritePlayback_.reset();
        magnetIntents_.clear();
        weatherThunder_.reset();
        displayedFlight_.reset();
        deferredRelative_={};
        deferredActions_.clear();
        minimap_.reset();
        localPing_={};
        localPingAt_=0;
        heardPing_=0;
        simulation_.reset();
        level_.reset();
        sequence_=0;
        inputQueued_=false;
        followsFrame_=0;
        shownSequence_=0;
        shownCursor_={};
        shownGround_.reset();
        shownFriendly_.reset();
        shownClickBlocked_=false;
        commandPreview_.reset();
        selectionPreviews_.clear();
        sceneReadySent_=false;
        guestCursor_.reset();
        cursorStep_=0;
        return session_->connect(address.c_str(),port,content);
    }

    bool resume(const std::shared_ptr<CoopLanSession>& session){
        if(!session||session->state()!=CoopLanSession::State::Ready)return false;
        session_=session;
        sceneReadySent_=false;
        return true;
    }

    void poll() {
        auto lock=background_.guard();
        if(rendererSuspended_)return;
        if(std::exchange(resetSuspendedFlight_,false)){
            if(performance_)performance_->coopSnapshot(GameplayPerformance::CoopDispatchInterval,0,false);
            craneAuthority_.sequence=craneAuthority_.craneInputAck=0;
            prediction_.reset();
            deferredRelative_={};
            discardDeferredActions();
            displayedFlight_.reset();
            selectionPreviews_.clear();
            shownGround_.reset();
            shownFriendly_.reset();
            if(const auto* current=replica_.frame())prediction_.received(*current,SDL_GetTicksNS());
        }
        const auto receive=[&](CoopLanSession::Message type,const uint8_t* bytes,size_t size,uint64_t generation){
            if(generation!=generation_){
                generation_=generation;
                followingOpeningCamera_=false;
                craneAuthority_.sequence=craneAuthority_.craneInputAck=0;
                commandResponses_.reset();
                playedMagnetCues_={};
                replica_.reset(session_->epoch(),session_->level());
                prediction_.reset();
                deferredRelative_={};
                deferredActions_.clear();
                magnetMotion_.reset();
                intakePlayback_.reset();
                spritePlayback_.reset();
                commandPreview_.reset();
                shownGround_.reset();
                shownFriendly_.reset();
                selectionPreviews_.clear();
                magnetIntents_.clear();
                weatherThunder_.reset();
                displayedFlight_.reset();
            }
            if(type==CoopLanSession::Message::FactoryIntake){
                intakePlayback_.receive(bytes,size,session_->epoch(),session_->level());
                return;
            }
            if(type==CoopLanSession::Message::SpriteBurst){
                spritePlayback_.receive(bytes,size,session_->epoch(),session_->level(),true);
                return;
            }
            if(type==CoopLanSession::Message::CraneAuthority){
                const auto* current=replica_.frame();
                if(!current||!CoopCranePrediction::eligible(*current))return;
                size_t cursor=0;
                const auto get=[&](unsigned count){
                    uint64_t value=0;
                    for(unsigned byte=0;byte<count;++byte)value|=uint64_t(bytes[cursor++])<<(byte*8);
                    return value;
                };
                if(size!=CoopLanSession::CraneAuthoritySize||get(8)!=current->epoch)return;
                const auto sequence=get(8);
                const auto ack=get(8);
                const auto tick=uint32_t(get(4));
                if(sequence<=current->sequence||sequence<craneAuthority_.sequence||
                   (sequence==craneAuthority_.sequence&&tick<=craneAuthority_.simulationTick&&ack<=craneAuthority_.craneInputAck)||
                   ack<std::max(craneAuthority_.craneInputAck,current->craneInputAck)||ack>sequence_)return;
                CoopWorldFrame next;
                next.sequence=sequence;
                next.craneInputAck=ack;
                next.simulationTick=tick;
                next.epoch=current->epoch;
                next.mission.phase=CoopWorldFrame::Mission::Phase::Playing;
                for(auto& crane:next.cranes){
                    crane.flags=uint8_t(get(1));
                    for(auto& axis:crane.position)axis=int32_t(uint32_t(get(4)));
                }
                if(!CoopCranePrediction::eligible(next))return;
                craneAuthority_=std::move(next);
                prediction_.received(craneAuthority_,SDL_GetTicksNS(),simulation_?&simulation_->carrierInputTables:nullptr);
                return;
            }
            if(type!=CoopLanSession::Message::Snapshot)return;
            // receive moves the old frame into the replica history on success.
            const auto arrival=SDL_GetTicksNS();
            const auto* last=replica_.frame();
            const auto tick=last?last->simulationTick:0;
            const auto acknowledgement=last?last->craneInputAck:0;
            const auto phase=last?last->mission.phase:CoopWorldFrame::Mission::Phase::Briefing;
            const auto decodeStart=performance_?performance_->begin():0;
            const bool accepted=replica_.receive(bytes,size,arrival);
            if(decodeStart)performance_->end(GameplayPerformance::CoopDecodeCpu,decodeStart);
            if(accepted){
                if(performance_)performance_->coopSnapshot(GameplayPerformance::CoopDispatchInterval,arrival,
                    replica_.frame()->mission.phase==CoopWorldFrame::Mission::Phase::Playing,
                    phase!=CoopWorldFrame::Mission::Phase::Playing);
                const auto& current=*replica_.frame();
                while(!selectionPreviews_.empty()&&selectionPreviews_.front().sequence<=current.craneInputAck)
                    selectionPreviews_.pop_front();
                if(!canUseMagnet(current))magnetIntents_.clear();
                while(!magnetIntents_.empty()&&magnetIntents_.front()<=current.magnetInputAck)
                    magnetIntents_.pop_front();
                if(craneAuthority_.sequence<=current.sequence||!CoopCranePrediction::eligible(current)){
                    const bool hadPose=craneAuthority_.sequence!=0;
                    craneAuthority_.sequence=craneAuthority_.craneInputAck=0;
                    if(hadPose||current.simulationTick!=tick||current.mission.phase!=phase||
                       current.craneInputAck!=acknowledgement)
                        prediction_.received(current,arrival,simulation_?&simulation_->carrierInputTables:nullptr);
                }
            }
        };
        const auto latest=std::exchange(backgroundFrame_,{});
        if(!latest.bytes.empty())receive(CoopLanSession::Message::Snapshot,latest.bytes.data(),latest.bytes.size(),latest.generation);
        session_->poll(receive);
    }

    void suspendNetwork(bool enabled){
        if(!enabled){
            background_.suspend();
            auto lock=background_.guard();
            rendererSuspended_=false;
            return;
        }
        {
            auto lock=background_.guard();
            if(rendererSuspended_)return;
            rendererSuspended_=resetSuspendedFlight_=true;
            // SDL can call the lifecycle watch off the render thread.
            // Send a plain brake without inspecting the replica or prediction.
            if(session_->state()==CoopLanSession::State::Ready){
                suspendedBrake_={session_->epoch(),session_->generation()};
                sendSuspendedBrake();
                if(std::exchange(inputQueued_,false))session_->flush();
            }
        }
        background_.suspend([this]{
            // World frames are complete. Keep only the most recent one while
            // the Android renderer is parked.
            session_->poll([this](auto type,const uint8_t* data,size_t size,uint64_t generation){
                if(type==CoopLanSession::Message::Snapshot){
                    backgroundFrame_.bytes.assign(data,data+size);
                    backgroundFrame_.generation=generation;
                }
            });
            sendSuspendedBrake();
        });
    }
    bool connected() const {
        auto lock=background_.guard();
        return session_->state()==CoopLanSession::State::Ready;
    }
    bool ended() const {
        auto lock=background_.guard();
        return session_->state()==CoopLanSession::State::Lost||session_->state()==CoopLanSession::State::Failed;
    }
    bool returningToLobby() const {
        auto lock=background_.guard();
        return session_->returningToLobby();
    }
    const CoopWorldFrame* frame() const {
        const auto* cached=replica_.frame();
        return connected()||(cached&&cached->mission.terminal())?cached:nullptr;
    }
    ContactVector crane() const {
        const auto* current=frame();
        if(!current)return {};
        const auto& point=current->cranes[1].position;
        return {point[0]/65536.0,point[1]/65536.0,point[2]/65536.0};
    }
    ContactVector localFlightPoint()const{return displayedFlight_.value_or(crane());}
    bool ping(){
        const uint64_t now=SDL_GetTicks();
        if(!level_)return false;
        const auto at=SourceCombat::fixedPoint(localFlightPoint());
        const auto edge=(level_->def.dimension-1)*65536-1;
        const auto x=std::clamp(at[0],0,edge),z=std::clamp(at[2],0,edge);
        if(!send(CoopCraneInput::Kind::Ping,x,z))return false;
        localPing_={1,x,z,0};
        localPingAt_=now;
        playPingSound();
        return true;
    }
    void playPingSound(){playCoopPingCue(worldAudio_);}
    bool takePartnerPing(){
        const auto* current=frame();
        if(!current||!current->pings[0].serial||heardPing_==current->pings[0].serial)return false;
        heardPing_=current->pings[0].serial;
        return current->pings[0].age<1500;
    }
    bool localMagnetArmed() const {
        const auto* current=frame();
        return current&&magnetArmed(*current);
    }

    bool send(CoopCraneInput::Kind kind,int32_t x=0,int32_t y=0,const CoopCraneInput::TankMask& tanks={},
              bool deferClickMotion=false) {
        const auto* current=frame();
        if(!connected()||!current)return false;
        using Phase=CoopWorldFrame::Mission::Phase;
        if(kind==CoopCraneInput::Kind::SetPause){
            if(current->mission.phase!=Phase::Playing&&current->mission.phase!=Phase::Paused)return false;
        }else if(current->mission.phase!=Phase::Playing||(current->cranes[1].flags&3u)!=3u)return false;
        const auto now=SDL_GetTicksNS();
        auto lock=background_.guard();
        if(rendererSuspended_||!sendSuspendedBrake())return false;
        if(kind==CoopCraneInput::Kind::SetPause||kind==CoopCraneInput::Kind::Home)discardDeferredActions();
        flushDeferredActions(now);
        if(kind==CoopCraneInput::Kind::Magnet&&magnetIntents_.size()>=CoopCraneInput::MaxPendingMagnet)
            return false;
        const bool magnetWasArmed=kind==CoopCraneInput::Kind::Magnet&&magnetArmed(*current);
        const bool flight=kind==CoopCraneInput::Kind::Relative||kind==CoopCraneInput::Kind::Analog;
        const auto& authority=flightAuthority(*current);
        const bool stop=flight&&!x&&!y;
        std::optional<ContactVector> releasePoint;
        auto magnetAim=displayedFlight_;
        CoopCraneInput input{kind,session_->epoch(),sequence_+1,x,y,tanks};
        ClickAim click;
        if(kind==CoopCraneInput::Kind::TankClick){
            click=tankClickAim(*current,now,x);
            if(click.blocked)return false;
            if(click.sequence)input.y=int32_t(uint32_t(click.sequence));
            if(click.friendly){
                const auto [row,snapshot]=*click.friendly;
                input={CoopCraneInput::Kind::SelectAt,input.epoch,input.sequence,4*row+(x&3),int32_t(snapshot)};
            }else if(click.context){
                input={CoopCraneInput::Kind::ContextAt,input.epoch,input.sequence,(*click.context)[0],
                       (*click.context)[2],click.tanks};
                input.modifiers=uint8_t(x&3);
                if(click.aimRow!=255&&uint32_t(click.sequence)){
                    input.snapshot=uint32_t(click.sequence);
                    input.aimRow=click.aimRow;
                }
            }else if(click.ground){
                input={CoopCraneInput::Kind::MoveAt,input.epoch,input.sequence,click.cursor.point[0],
                       click.cursor.point[2],click.tanks};
            }
        }else if(stop&&simulation_&&prediction_.canAimStop(authority)){
            const auto at=SourceCombat::fixedPoint(clampFlight(authority,
                prediction_.stopPoint(authority,now,displayedFlight_,lastPaint_)));
            const CoopCraneInput aimed{CoopCraneInput::Kind::StopAt,input.epoch,input.sequence,at[0],at[2]};
            if(aimed.valid())input=aimed;
        }else if(magnetWasArmed){
            if(auto cargo=magnetMotion_.displayedCargo(*current)){
                if(displayedFlight_&&prediction_.canAimStop(*current)){
                    const auto aimed=clampFlight(*current,prediction_.stopPoint(*current,now,displayedFlight_,lastPaint_));
                    cargo->x+=aimed.x-displayedFlight_->x;
                    cargo->z+=aimed.z-displayedFlight_->z;
                }
                const auto at=SourceCombat::fixedPoint(*cargo);
                const CoopCraneInput aimed{CoopCraneInput::Kind::DropAt,input.epoch,input.sequence,at[0],at[2]};
                if(aimed.valid()){
                    input=aimed;
                    releasePoint=*cargo;
                }
            }
        }else if(kind==CoopCraneInput::Kind::Magnet&&displayedFlight_){
            const auto point=prediction_.canAimStop(*current)?clampFlight(*current,
                prediction_.stopPoint(*current,now,displayedFlight_,lastPaint_)):*displayedFlight_;
            const auto at=SourceCombat::fixedPoint(point);
            const CoopCraneInput aimed{CoopCraneInput::Kind::PickAt,input.epoch,input.sequence,at[0],at[2]};
            if(aimed.valid()){
                input=aimed;
                magnetAim=SourceCombat::worldPoint(at);
            }
        }
        if(!input.valid())return false;
        const auto packet=input.encode();
        if(deferredActions_.empty()&&session_->send(CoopLanSession::Message::Crane,packet.data(),packet.size())){
            inputQueued_=true;
        }else{
            const bool clickMotion=deferClickMotion&&input.kind==CoopCraneInput::Kind::Relative&&(x||y);
            const size_t limit=MaxDeferredActions-(clickMotion?1:0);
            if((!clickMotion&&!canDeferAction(input))||deferredActions_.size()>=limit){
                if(simulation_&&stop)prediction_.holdStop(authority,now,displayedFlight_,lastPaint_);
                return false;
            }
            // Retain the already resolved wire command. Re-aiming on retry
            // would apply this press to a different object or destination.
            deferredActions_.push_back({input,now});
        }
        ++sequence_;
        lock.unlock();
        if(kind==CoopCraneInput::Kind::Magnet){
            magnetMotion_.begin(*current,!magnetWasArmed,input.sequence,now,magnetAim,releasePoint);
            magnetIntents_.push_back(input.sequence);
            lastMagnetIntent_=now;
            if(simulation_&&worldAudio_.volume()>0){
                const auto at=magnetAim.value_or(CoopCranePrediction::origin(*current));
                WorldSoundViewScope view;
                WorldSoundView::set(zoom_.scale(),camera_.right-camera_.left,camera_.bottom-camera_.top);
                WorldSoundView::frame={camera_.x+camera_.left,camera_.y+camera_.top,
                                       camera_.x+camera_.right,camera_.y+camera_.bottom,
                                       double((level_->def.dimension-1)*24+48)};
                SourceSceneAudio scene(*simulation_,camera_,worldAudio_);
                if(scene.play({4,18,at.x,at.y,at.z}))
                    playedMagnetCues_[input.sequence%playedMagnetCues_.size()]=input.sequence;
            }
        }
        if(kind==CoopCraneInput::Kind::SetPause)magnetIntents_.clear();
        if(kind==CoopCraneInput::Kind::SetPause||kind==CoopCraneInput::Kind::Home){
            deferredRelative_={};
            magnetMotion_.reset();
            commandPreview_.reset();
        }
        if(kind==CoopCraneInput::Kind::SetPause||kind==CoopCraneInput::Kind::TankBox||
           kind==CoopCraneInput::Kind::TankGroup)selectionPreviews_.clear();
        if((input.kind==CoopCraneInput::Kind::TankClick||input.kind==CoopCraneInput::Kind::SelectAt)&&
           !(x&1)&&click.sequence&&click.cursor.hoverRadar!=65535&&
           selectionPreviews_.size()<16){
            constexpr int firstFriendlyMarker=75;
            constexpr int ranksPerColor=6;
            const int marker=click.cursor.hoverMarker;
            const uint8_t sample=click.hoverSelected?76:67;
            if(marker>=firstFriendlyMarker&&marker<firstFriendlyMarker+7*ranksPerColor&&
               worldAudio_.ready()&&worldAudio_.clip(4,sample))
                commandResponses_.local(input.sequence,sample,uint8_t((marker-firstFriendlyMarker)%ranksPerColor));
            if(click.cursor.hoverRadar==shownCursor_.hoverRadar&&
               click.cursor.hoverRadarGeneration==shownCursor_.hoverRadarGeneration)
                shownHoverSelected_=!click.hoverSelected;
            selectionPreviews_.push_back({input.sequence,click.cursor.hoverRadarGeneration,
                                         click.cursor.hoverRadar,click.cursor.hoverMarker,bool(x&2)});
        }
        if(kind==CoopCraneInput::Kind::TankClick&&(!x||click.ground||click.context)&&click.sequence&&click.cursor.selected&&
           (click.cursor.mode==3||click.cursor.mode==4||click.cursor.mode==5||click.cursor.mode==7))
            commandPreview_=CommandPreview{click.cursor.point,input.sequence,now,click.cursor.mode};
        if(simulation_){
            const auto displayed=flight&&((!x&&!y)||now-lastPaint_<CoopCranePrediction::TickNs)?
                displayedFlight_:std::nullopt;
            prediction_.sent(input,now,authority,simulation_->carrierInputTables,displayed,lastPaint_);
        }
        return true;
    }

    void flushInput(){
        auto lock=background_.guard();
        if(!rendererSuspended_&&sendSuspendedBrake())flushDeferredActions(SDL_GetTicksNS());
        if(std::exchange(inputQueued_,false)&&session_)session_->flush();
    }

    void reportSceneReady(){
        if(sceneReadySent_)return;
        auto lock=background_.guard();
        const uint8_t ready=1;
        sceneReadySent_=session_->send(CoopLanSession::Message::SceneReady,&ready,1);
        if(sceneReadySent_)session_->flush();
    }

    bool paint(int width,int height,bool skyEnabled,std::vector<uint32_t>& pixels,int volume=-1,
               bool smooth=false,bool pickupHighlight=true,bool boostedFlight=false,bool splitScreen=false,
               const char* mousePrompt="") {
        const auto* current=frame();
        if(!current||!(current->cranes[1].flags&1u))return false;
        if(width<640||width>1440||height!=480)throw std::runtime_error("Invalid guest canvas");
        const auto now=SDL_GetTicksNS();
        const auto* confirmed=current;
        // Buffer partner motion while keeping this player's crane and controls current.
        auto sample=smooth?replica_.atPresentationTime(now,true):std::nullopt;
        const auto assumedNs=!sample&&session_->supportsAssumedLoops()?replica_.assumedPresentationNs(now,smooth):0;
        const auto assumedTicks=unsigned(assumedNs/CoopWorldReplica::StepNs);
        if(assumedTicks&&!confirmed->assumedLoops.empty()){
            sample=*confirmed;
            applyCoopAssumedLoops(*sample,assumedTicks);
        }
        if(sample)current=&*sample;
        const bool zoomed=zoom_.active();
        const auto layout=zoom_.layout(width,sidebarVisible_);
        const int rasterWidth=layout.rasterWidth(),rasterHeight=layout.rasterHeight();
        if(!level_) {
            const auto selector="L:"+std::to_string(current->level);
            level_=std::make_unique<LoadedLevel>(selector.c_str());
            simulation_=std::make_unique<LevelSimulation>(*level_,true);
            minimap_=std::make_unique<Minimap>(simulation_->physics.world);
            simulation_->initializePlayableLevelEffects();
            guestCursor_=std::make_unique<CommandMarkers>(simulation_->physics,loadCommandMarkers());
            guestCursor_->enabled=true;
            camera_.reset(level_->world);
            if(!simulation_->initializePlayableBodyProjections(camera_))
                throw std::runtime_error("Guest campaign projection unavailable");
            sidebar_=std::make_unique<FactorySidebar>(level_->meshes,simulation_->factoryOutputs,
                 &level_->powerupArtwork,nativeFactorySidebarRenderer(*simulation_),current->level/6);
            if(volume>=0&&worldAudio_.open()){
                worldAudio_.setVolume(volume);
                ambientAudio_=std::make_unique<TankAudio>(simulation_->drive,worldAudio_,&ambientPitch_);
                ambientAudio_->engines.resize(CoopWorldFrame::MaxEngines);
                ambientAudio_->responseIdentity=[](int slot){return slot;};
                ambientAudio_->deviceSources=[this]{return guestDevices_;};
            }
        }

        simulation_->pickupHighlightEnabled=pickupHighlight;
        const bool localFlight=confirmed->mission.phase==CoopWorldFrame::Mission::Phase::Playing&&
                               (confirmed->cranes[1].flags&3u)==3u;
        const auto& authority=flightAuthority(*confirmed);
        if(localFlight&&(&authority!=confirmed||prediction_.hasOffset(now))){
            const auto at=SourceCombat::fixedPoint(clampFlight(authority,prediction_.position(authority,now)));
            const auto before=current->cranes[1].position;
            if(at!=before){
                if(!sample)sample=*current;
                sample->cranes[1].position=at;
                for(auto& graphic:sample->graphics)if(graphic.knownMaterial&CoopWorldFrame::Graphic::GuestFlight)
                    for(int axis=0;axis<3;++axis)
                        graphic.matrix[axis*4+3]=NativeActorCachedPose::add(
                            graphic.matrix[axis*4+3],at[axis]-before[axis]);
                current=&*sample;
            }
        }
        if(localFlight){
            if(sample)constrainCoopGuestPartnerPresentation(*confirmed,*sample);
            if(magnetArmed(*confirmed))
                magnetMotion_.approach(*confirmed,current->cranes[1].position,now);
            magnetMotion_.draw(*confirmed,current,sample,now,&simulation_->physics.world);
            magnetMotion_.remember(*current,confirmed);
        }else magnetMotion_.reset();
        intakePlayback_.draw(*confirmed,current,sample,now);
        spritePlayback_.draw(*confirmed,current,sample,now);
        const double displayCenterX=camera_.x+(camera_.left+camera_.right)/2.0;
        const double displayCenterY=camera_.y+(camera_.top+camera_.bottom)/2.0;
        camera_.left=layout.left;
        camera_.top=layout.top;
        camera_.right=layout.left+layout.sourceWidth;
        camera_.bottom=layout.top+layout.sourceHeight;
#ifndef __ANDROID__
        camera_.horizontalInsets=splitScreen?
            SplitScreenLayout(width).worldInsets(layout.left,layout.width,layout.sourceWidth,true):
            std::array<int,2>{};
#endif
        cameraMoving_=false;
        if(followsFrame_!=current->sequence||sample||localFlight||current->mission.openingCamera){
            const auto& position=current->cranes[1].position;
            const ContactVector point{position[0]/65536.0,position[1]/65536.0,position[2]/65536.0};
            const double terrain=simulation_->physics.world.height(point.x,point.z)/65536.0;
            const double viewY=(terrain+point.y)/2;
            double targetX=(point.x-point.z)*24+(level_->def.dimension-1)*24+48-
                                 (camera_.left+camera_.right)/2.0;
            double targetY=(point.x+point.z)*12+234-viewY*(6*7.9289566e-05*65536)-(camera_.top+camera_.bottom)/2.0;
            if(const auto& opening=current->mission.openingCamera){
                targetX=(*opening)[0]/256.0-(camera_.left+camera_.right)/2.0;
                targetY=(*opening)[1]/256.0-(camera_.top+camera_.bottom)/2.0;
            }
            if(followsFrame_){
                camera_.move(level_->world,displayCenterX-camera_.x-(camera_.left+camera_.right)/2.0,
                             displayCenterY-camera_.y-(camera_.top+camera_.bottom)/2.0);
                skyPan_.rebase(camera_.x+(camera_.left+camera_.right)/2.0-displayCenterX,
                               camera_.y+(camera_.top+camera_.bottom)/2.0-displayCenterY);
            }
            // The local pose already reflects this draw's input. Match the native
            // camera's settling time while keeping fractional presentation steps.
            const double retention=boostedFlight ? .50 : (localFlight ? 2.0/3.0 : .75);
            const bool opening=current->mission.openingCamera.has_value();
            const bool openingCut=opening&&(!followingOpeningCamera_||
                std::abs(targetX-camera_.x)>layout.sourceWidth*.5||
                std::abs(targetY-camera_.y)>layout.sourceHeight*.5);
            followingOpeningCamera_=opening;
            const double gain=(!followsFrame_||openingCut)?1.0:smooth&&lastPaint_?
                1-std::pow(retention,std::clamp(double(now-lastPaint_)/CoopCranePrediction::TickNs,0.0,1.0)):.25;
            const double beforeX=camera_.x,beforeY=camera_.y;
            const double dx=targetX-beforeX,dy=targetY-beforeY;
            camera_.move(level_->world,dx*gain,dy*gain);
            cameraMoving_=smooth&&(localFlight||current->mission.openingCamera)&&
                ((std::abs(targetX-camera_.x)>.25&&camera_.x!=beforeX)||
                 (std::abs(targetY-camera_.y)>.25&&camera_.y!=beforeY));
            followsFrame_=current->sequence;
        }
        lastPaint_=now;
#ifdef __ANDROID__
        double dx=0,dy=0;
        if(tankticsMobileAnchor(0,0,layout.left,layout.top,layout.left+layout.width,
                               layout.top+layout.height,dx,dy))
            camera_.move(level_->world,dx*layout.sourceWidth/layout.width,dy*layout.sourceHeight/layout.height);
#endif
        WorldSoundViewScope soundView;
        WorldSoundView::set(zoom_.scale(),layout.width,layout.height);
        WorldSoundView::frame={camera_.x+camera_.left,camera_.y+camera_.top,
                               camera_.x+camera_.right,camera_.y+camera_.bottom,
                               double((level_->def.dimension-1)*24+48)};
        const auto& localCrane=current->cranes[1].position;
        const auto position=SourceCombat::worldPoint(localCrane);
        displayedFlight_=CoopCranePrediction::eligible(*confirmed)?std::optional(position):std::nullopt;
        groupCursor=GroupSelection::groundPoint(position.x,position.z,level_->def.dimension,
            simulation_->physics.world.height(position.x,position.z));
        groupCandidates.clear();
        for(const auto& graphic:current->graphics){
            if(graphic.selectionRoot==65535||!(graphic.selectionRoot&0x8000u))continue;
            groupCandidates.push_back({uint16_t(graphic.selectionRoot&0x7fffu),
                GroupSelection::groundPoint(graphic.matrix[3]/65536.0,graphic.matrix[11]/65536.0,
                    level_->def.dimension,graphic.matrix[7])});
        }
        if(!selectionPreviews_.empty()&&current->mission.phase==CoopWorldFrame::Mission::Phase::Playing){
            if(!sample)sample=*current;
            replayTankSelection(*sample);
            current=&*sample;
        }
        shownGround_.reset();
        shownFriendly_.reset();
        shownTankMask_={};
        shownClickBlocked_=false;
        if(!groupBox.active()&&displayedFlight_&&current->cursor.flash==255&&confirmed->aimRadius){
            const auto point=*displayedFlight_;
            const auto origin=CoopCranePrediction::origin(*confirmed);
            const double distance=std::max(std::abs(point.x-origin.x),std::abs(point.z-origin.z));
            if(const auto aim=distance>.0625?lookupFlightAim(*confirmed,point):std::nullopt){
                const bool ground=aim->ground;
                const auto visible=!aim->radar?current->graphics.end():
                    std::find_if(current->graphics.begin(),current->graphics.end(),[&](const auto& row){
                        return sameRadar(row,*aim->radar);
                    });
                const bool friendly=visible!=current->graphics.end();
                const bool changedObject=!friendly&&!ground&&!current->cursor.ground&&!aim->sameObject;
                if(friendly||ground!=current->cursor.ground||changedObject){
                    if(!sample)sample=*current;
                    auto& cursor=sample->cursor;
                    shownClickBlocked_=!friendly&&(!ground||!cursor.selected);
                    cursor.ground=ground;
                    const bool changed=!friendly||cursor.hoverRadar!=visible->ownerSlot||
                        cursor.hoverRadarGeneration!=visible->ownerGeneration;
                    const auto friendlyGraphic=friendly?*visible:CoopWorldFrame::Graphic{};
                    cursor.mode=friendly?1:ground&&cursor.selected?3:255;
                    if(!friendly&&!ground&&cursor.selected&&selectionPreviews_.empty()){
                        const auto& row=confirmed->aimTargets[aim->row];
                        cursor.mode=row.command;
                        cursor.point=row.commandPoint;
                    }
                    for(auto& graphic:sample->graphics){
                        graphic.nodeFlags&=~CoopWorldFrame::Graphic::GuestHover;
                        if(graphic.ownerSlot==cursor.hoverRadar&&graphic.ownerGeneration==cursor.hoverRadarGeneration&&
                           !(graphic.nodeFlags&CoopWorldFrame::Graphic::GuestSelected))graphic.selectionMarker=123;
                    }
                    cursor.hoverRadar=65535;
                    cursor.hoverRadarGeneration=0;
                    cursor.hoverMarker=123;
                    cursor.rangeOwner=65535;
                    cursor.rangeGeneration=0;
                    cursor.range={};
                    if(changed){
                        sample->hoverName.clear();
                        sample->inspection={};
                    }
                    if(friendly){
                        const auto& tank=friendlyGraphic;
                        const auto* target=&confirmed->aimTargets[aim->row];
                        shownFriendly_=std::pair{aim->row,uint32_t(confirmed->sequence)};
                        cursor.hoverRadar=tank.ownerSlot;
                        cursor.hoverRadarGeneration=tank.ownerGeneration;
                        cursor.hoverMarker=target->marker;
                        cursor.point={tank.matrix[3],tank.matrix[7],tank.matrix[11]};
                        for(auto& graphic:sample->graphics){
                            if(graphic.selectionRoot==65535||
                               (graphic.selectionRoot&0x7fffu)!=(tank.selectionRoot&0x7fffu))continue;
                            graphic.nodeFlags|=CoopWorldFrame::Graphic::GuestHover;
                            if(graphic.ownerSlot==tank.ownerSlot&&graphic.ownerGeneration==tank.ownerGeneration)
                                graphic.selectionMarker=target->marker;
                            if((graphic.selectionRoot&0x8000u)&&target->range[1]>0){
                                cursor.rangeOwner=graphic.ownerSlot;
                                cursor.rangeGeneration=graphic.ownerGeneration;
                                cursor.rangeOrigin={graphic.matrix[3],graphic.matrix[7],graphic.matrix[11]};
                                cursor.range=target->range;
                            }
                        }
                    }
                    current=&*sample;
                }
            }
        }
        if(!groupBox.active()&&displayedFlight_&&current->cursor.ground&&current->cursor.selected&&
           current->cursor.flash==255&&(current->cursor.mode==3||!confirmed->cursor.selected)){
            shownTankMask_=selectedTankMask(*current);
            if(!sample)sample=*current;
            sample->cursor.point=groundAim(*displayedFlight_);
            sample->cursor.mode=3;
            if(std::any_of(shownTankMask_.begin(),shownTankMask_.end(),[](uint8_t word){return word!=0;}))
                shownGround_=sample->cursor.point;
            current=&*sample;
        }
        if(groupBox.active()){
            groupBox.move(groupCursor);
            const auto selected=groupTanks(groupBox.region());
            if(!sample)sample=*current;
            for(auto& graphic:sample->graphics)
                if(graphic.selectionRoot!=65535&&CoopCraneInput::includes(selected,graphic.selectionRoot&0x7fffu)){
                    graphic.mode=5u<<5;
                    graphic.knownMaterial|=2u;
                }
            sample->cursor.mode=255;
            sample->cursor.rangeOwner=65535;
            sample->cursor.rangeGeneration=0;
            sample->cursor.range={};
            current=&*sample;
        }
        playSceneAudio(*confirmed);
        playAmbientAudio(*confirmed);
        if(!worldAudio_.responsePlaying()){
            if(const auto command=commandResponses_.take()){
                int rate=command->responseRate;
                if(!rate&&command->sample>=67)
                    if(const auto* clip=worldAudio_.clip(4,67))rate=TankAudio::responseRate(clip->rate,command->level);
                worldAudio_.playResponse(4,command->sample,command->gain/256.0f,rate);
            }
        }

        applyWeather(*current,volume,double(assumedNs)/1e9);
        const double skyX=camera_.x+(camera_.left+camera_.right)/2.0;
        const double skyY=camera_.y+(camera_.top+camera_.bottom)/2.0;
        if(current->mission.phase==CoopWorldFrame::Mission::Phase::Paused)skyPan_.anchor(skyX,skyY);
        else skyPan_.observe(skyX,skyY);
        const WorldSky::View sky{layout.left,layout.top,layout.width,layout.height,
                                layout.sourceWidth,layout.sourceHeight,skyPan_.x,skyPan_.y,
                                weather_.active,weather_.intensity};
        pixels.resize(size_t(width)*height);
        {
            indices_.resize(size_t(rasterWidth)*rasterHeight);
            auto* emission=weather_.active?&weatherEmission_:nullptr;
            if(emission)emission->assign(indices_.size(),0);
            GameplayWorldRasterScope raster(rasterWidth,rasterHeight);
            if(!indexedWorldFrame(level_->world,camera_,indices_,rasterWidth,rasterHeight,rasterWidth,&sky,skyEnabled))
                throw std::runtime_error("Guest terrain frame unavailable");
            auto& liquid=simulation_->liquidSurfaces;
            if(current->liquidStyles.size()!=liquid.size())throw std::runtime_error("Guest liquid groups do not match the level");
            simulation_->liquidSurfaceTicks=current->liquidTick+
                int(std::min<unsigned>(assumedTicks,std::numeric_limits<int32_t>::max()-current->liquidTick));
            for(size_t group=0;group<liquid.size();++group){
                liquid[group].profile=current->liquidStyles[group]>>4;
                liquid[group].band=current->liquidStyles[group]&15;
            }
            simulation_->drawWater(int(camera_.x),int(camera_.y),nullptr,0,indices_.data(),rasterWidth,false,nullptr,emission);
            if(emission)weatherImpactsIndexed(level_->world,weather_,camera_,
                {layout.left,layout.top,layout.sourceWidth,layout.sourceHeight},indices_,rasterWidth,emission);
            const auto markers=guestMarkerGraphics(*current,*confirmed,now,smooth);
            LevelSimulation::NativeGraphicFrameFailure failure;
            if(!simulation_->renderNativeWorldObjectPixels(camera_,camera_,rasterWidth,rasterHeight,sidebarVisible_,sky,skyEnabled,
                 indices_,nullptr,1,&failure,nullptr,emission,
#ifdef __ANDROID__
                 nullptr,
#endif
                 current,markers))
                throw std::runtime_error(std::string("Guest draw: ")+(failure.stage?failure.stage:"unknown")+
                                         " (model "+std::to_string(failure.model)+")");
            if(zoomed){
                zoomPixels_.resize(indices_.size());
                expandWorldIndices(level_->world,indices_,rasterWidth,rasterHeight,rasterWidth,
                                   zoomPixels_.data(),rasterWidth*4);
                drawBriefingArrows(confirmed->mission,zoomPixels_.data(),rasterWidth*4,emission);
                zoom_.composite(zoomPixels_,pixels.data(),width*4,width,sidebarVisible_);
            }else{
                expandWorldIndices(level_->world,indices_,width,height,width,pixels.data(),width*4);
                drawBriefingArrows(confirmed->mission,pixels.data(),width*4,emission);
            }
        }
        weather_.draw(pixels.data(),width*4,{layout.left,layout.top,layout.width,layout.height},
            camera_.x+layout.left,camera_.y+layout.top,double(layout.width)/layout.sourceWidth,
            weather_.active?&weatherEmission_:nullptr,rasterWidth,
            {layout.left,layout.top,layout.sourceWidth,layout.sourceHeight},&level_->world.palette);
        auto pings=confirmed->pings;
        if(localPing_.serial){
            const auto age=SDL_GetTicks()-localPingAt_;
            if(age<CoopWorldFrame::Ping::WorldMs){
                pings[1]=localPing_;
                pings[1].age=uint16_t(age);
            }
        }
        for(const auto& ping:pings)
            drawCoopWorldPing(ping,simulation_->physics.world,camera_,layout,pixels.data(),width*4);
        if(sidebarVisible_){
            const auto& sidebar=sidebar_->art;
            SidebarReadouts readouts;
            readouts.controlGroup=current->cursor.swatch==255?-1:current->cursor.swatch;
            if(current->factory.present){
                if(!showHealth_)readouts.stock=current->factory.stock;
                readouts.production=current->factory.meter;
                if(current->factory.health!=65535)readouts.partomaticHealth=current->factory.health;
            }
            if(showHealth_&&current->inspection.background)readouts.inspectionBackground=2;
            sidebar.draw(level_->world.palette,pixels.data(),width*4,readouts);
            if(showHealth_)drawHealth(*current,pixels,width);
            else sidebar_->drawQueue(current->factory.orders,simulation_->factoryOutputs,
                                     level_->world.palette,pixels.data(),width*4);
            const auto view=minimapViewPoint(simulation_->drive,camera_);
            std::vector<MinimapMarker> markers;
            markers.reserve(current->markers.size());
            for(const auto& marker:current->markers){
                MinimapMarker mapMarker{marker.style(),marker.x/65536.0,marker.z/65536.0};
                if(const int carrier=marker.carrier();carrier>=0&&(current->cranes[carrier].flags&1u)){
                    const auto& point=current->cranes[carrier].position;
                    mapMarker.carrier=carrier;
                    mapMarker.x=point[0]/65536.0;
                    mapMarker.z=point[2]/65536.0;
                }
                markers.push_back(mapMarker);
            }
            for(const auto& ping:pings)appendCoopPingRing(markers,ping);
            std::optional<ContactVector> partner;
            if(current->cranes[0].flags&1u){
                const auto& point=current->cranes[0].position;
                partner=ContactVector{point[0]/65536.0,point[1]/65536.0,point[2]/65536.0};
            }
            minimap_->draw(level_->world.palette,view[0],view[1],markers,pixels.data(),width*4,
                            simulation_->playerCarrier.owner,layout.sourceWidth,layout.sourceHeight,partner);
            sidebar.minimapTrim(level_->world.palette,pixels.data(),width*4);
        }
        paintMission(*current,pixels,width,height,volume,{layout.left,layout.top,layout.width,layout.height},splitScreen,mousePrompt);
        shownSequence_=current->sequence;
        shownCursor_=current->cursor;
        shownHoverSelected_=std::any_of(current->graphics.begin(),current->graphics.end(),[&](const auto& row){
            return !row.kind&&(row.nodeFlags&CoopWorldFrame::Graphic::GuestSelected)&&
                   row.ownerSlot==shownCursor_.hoverRadar&&row.ownerGeneration==shownCursor_.hoverRadarGeneration;
        });
        if(confirmed->mission.phase==CoopWorldFrame::Mission::Phase::Loading)reportSceneReady();
        return true;
    }

    bool dismissOutcome(const SDL_Event& event,SDL_Renderer* renderer){
        return outcome_&&outcome_->dismissShared(event,renderer);
    }
    void resetZoom(){zoom_=GameplayZoom{};}
    bool remapGamepad(GamepadCarrierInput& gamepad,SDL_Event& event,SDL_Window* window,
                     bool paused,bool allowed,bool confirm){
        if(allowed&&event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&gamepad.connected()&&
           event.gbutton.which==SDL_GetGamepadID(gamepad.pad)&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)){
            const auto button=event.gbutton.button;
            if(button==SDL_GAMEPAD_BUTTON_DPAD_LEFT||button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT||
               button==SDL_GAMEPAD_BUTTON_DPAD_UP){
                const auto* current=frame();
                const int recalled=current&&current->cursor.swatch!=255?current->cursor.swatch:-1;
                groupAction(GamepadCarrierInput::swatchInput(button,gamepad.shift(),recalled,gamepad.highlighted));
                return true;
            }
        }
        return simulation_&&gamepad.remap(event,window,paused,allowed,false,simulation_->drive,confirm,false);
    }
    bool sidebarVisible()const{return sidebarVisible_;}
    bool viewKey(const SDL_Event& event){
        if(GameplayView::toggleKey(event)){
            sidebarVisible_=!sidebarVisible_;
            groupBox.cancel();
            followsFrame_=0;
            return true;
        }
        return sidebarVisible_&&minimap_&&minimap_->zoomKey(event);
    }
    GroupSelection& selectionBox(){return groupBox;}
    GroupSelection::Point groupPoint()const{return groupCursor;}
    bool selectBox(const GroupSelection::Region& area){
        return send(CoopCraneInput::Kind::TankBox,0,int32_t(uint32_t(shownSequence_)),groupTanks(area));
    }
    bool groupTouchStarts(float x,float y,int width)const{
        const auto view=zoom_.layout(width,sidebarVisible_);
        return x>=view.left&&x<view.left+view.width&&y>=view.top&&y<view.top+view.height;
    }
    void drawSelectionBox(SDL_Renderer* renderer,int width,float xOffset=0,std::optional<SDL_Rect> clip={})const{
        const auto view=zoom_.layout(width,sidebarVisible_);
        groupBox.draw(renderer,clip.value_or(SDL_Rect{view.left,view.top,view.width,view.height}),[&](GroupSelection::Point point){
            return GroupSelection::Point{xOffset+view.left+(point.x-camera_.x-view.left)*zoom_.scale(),
                                        view.top+(point.y-camera_.y-view.top)*zoom_.scale()};
        });
    }
    bool groupAction(TankGroupInput input){
        return input.action!=TankGroupInput::None&&send(CoopCraneInput::Kind::TankGroup,input.action,input.group);
    }
    int swatchEvent(SDL_Renderer* renderer,const SDL_Event& event)const{
        return sidebarVisible_&&sidebar_&&event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.x>=0&&event.button.y>=0?
            sidebar_->art.swatchEvent(renderer,event):-1;
    }
    void toggleInspection(){showHealth_=!showHealth_;}
#ifdef __ANDROID__
    void mobileSidebar(SDL_Renderer* renderer)const{
        if(sidebar_)tankticsMobileSwatches(renderer,sidebar_->art,sidebarVisible_,level_->world.palette);
    }
#endif
    bool zoom(double wheel,bool flipped){return zoom_.wheel(wheel,flipped);}
    bool advanceZoom(double dt){return zoom_.advance(dt);}
    double movementScale()const{return zoom_.movementScale();}
    struct RelativeFlight {
        std::array<int16_t,2> delta{};
        uint64_t deferredAt=0;
        bool touchDragActive=false;
        bool touchControlled=false;
    };
    void clearDeferredRelative(){deferredRelative_={};prediction_.clearRelativeGap();}
#ifndef __ANDROID__
    bool keyboardFlightPending()const{return keyboardFlightTick_!=0;}
    void resetKeyboardFlight(){
        keyboardFlightFilter_={};
        keyboardFlightVector_={};
        keyboardFlightMouse_={};
        keyboardFlightTick_=0;
    }
    std::optional<std::array<int32_t,2>> keyboardFlight(const std::array<int16_t,2>& mouse,uint64_t now,
                                                       std::optional<bool> secondPlayerBoost={}){
        const auto* confirmed=frame();
        if(!simulation_||!confirmed)return {};
        const auto* keys=SDL_GetKeyboardState(nullptr);
        const int direction=secondPlayerBoost.has_value()?0:CarrierControls::keyboardDirections(keys);
        const int mode=secondPlayerBoost.has_value()?(*secondPlayerBoost?2:0):
                       (keys[SDL_SCANCODE_V]?2:keys[SDL_SCANCODE_C]?1:0);
        if(!direction&&!mode&&!keyboardFlightFilter_.speed){
            if(!keyboardFlightTick_)return {};
            if(now<keyboardFlightTick_)return keyboardFlightVector_;
            resetKeyboardFlight();
            return std::array<int32_t,2>{};
        }
        for(size_t i=0;i<mouse.size();++i)
            keyboardFlightMouse_[i]=int16_t(std::clamp(int(keyboardFlightMouse_[i])+mouse[i],-32768,32767));
        if(now>=keyboardFlightTick_){
            const auto delta=std::exchange(keyboardFlightMouse_,{});
            auto filter=keyboardFlightFilter_;
            if(filter.step(simulation_->carrierInputTables,CarrierMotion::relativeAxis(delta[0]),
                           CarrierMotion::relativeAxis(delta[1]),confirmed->cranes[1].yaw,
                           keyboardFlightVector_[0],keyboardFlightVector_[1],mode,direction))
                keyboardFlightFilter_=filter;
            else keyboardFlightVector_={};
            const auto tick=CoopCranePrediction::TickNs;
            keyboardFlightTick_=keyboardFlightTick_&&now-keyboardFlightTick_<tick?keyboardFlightTick_+tick:now+tick;
        }
        return keyboardFlightVector_;
    }
#endif
    RelativeFlight takeRelativeFlight(CarrierDeviceInput& mouse,uint64_t now){
        RelativeFlight flight{mouse.take()};
        const auto deferred=std::exchange(deferredRelative_,{});
        if(deferred.deferredAt&&now-deferred.deferredAt<CoopCranePrediction::MaxLeadNs){
            flight.deferredAt=deferred.deferredAt;
            for(size_t i=0;i<flight.delta.size();++i)
                flight.delta[i]=int16_t(std::clamp(int(flight.delta[i])+deferred.delta[i],-32768,32767));
        }
        return flight;
    }
    bool sendRelativeFlight(RelativeFlight flight,bool& flightWasActive,uint64_t now,bool sendStop=true){
        const auto [x,y]=relativeAxes(flight.delta);
        const bool moving=x||y;
        if(!moving){
            if(flight.touchDragActive||!sendStop||!flightWasActive)return true;
            const auto* frame=replica_.frame();
            if(!flight.touchControlled&&frame&&simulation_&&
               prediction_.holdRelativeGap(*frame,now,displayedFlight_,lastPaint_))return true;
        }
        if(send(CoopCraneInput::Kind::Relative,x,y,{},!sendStop)){
            flightWasActive=moving;
            return true;
        }
        if(moving&&connected()){
            if(!flight.deferredAt)flight.deferredAt=now;
            deferredRelative_=flight;
        }
        return false;
    }
    std::array<int32_t,2> relativeAxes(const std::array<int16_t,2>& delta)const{
        const auto scale=[&](int16_t axis){
            return int32_t(std::clamp(std::lround(axis*movementScale()),-32768L,32767L));
        };
        return {scale(delta[0]),scale(delta[1])};
    }
    bool mouseMagnet(CarrierDeviceInput& mouse,bool& flightWasActive){
        return sendMouseFlight(mouse,flightWasActive)&&send(CoopCraneInput::Kind::Magnet);
    }
    bool mouseTankClick(CarrierDeviceInput& mouse,bool& flightWasActive,int modifiers){
        return sendMouseFlight(mouse,flightWasActive)&&send(CoopCraneInput::Kind::TankClick,modifiers);
    }
    bool animating()const{return replica_.playingBackAt(SDL_GetTicksNS());}
    bool cameraMoving()const{return cameraMoving_;}
    bool localTankSelected()const{return shownCursor_.selected;}
    uint8_t previewedCommandMode()const{return commandPreview_?commandPreview_->mode:255;}
    std::optional<ContactVector> previewedWaypoint()const{
        if(!commandPreview_||commandPreview_->mode!=3)return {};
        return SourceCombat::worldPoint(commandPreview_->point);
    }
    int activeSoundCount(int bank=-1,int sample=-1)const{return worldAudio_.playing(bank,sample);}
    bool tankResponsePlaying()const{return worldAudio_.responsePlaying();}
    bool previewingPickup(WorldActorLedger::Handle actor)const{return magnetMotion_.previewingPickup(actor);}
    double rainIntensity()const{return weather_.rainIntensity();}
    bool localMagnetAudible()const{return ambientAudio_&&ambientAudio_->magnet.audible&&worldAudio_.volume()>0;}
    bool predicting()const{
        const auto now=SDL_GetTicksNS();
        return !deferredActions_.empty()||prediction_.animating(now)||showingMagnetIntent(now)||magnetMotion_.animating(now)||intakePlayback_.active()||
               spritePlayback_.active()||(session_->supportsAssumedLoops()&&replica_.assumedLoopPending(now))||
               !selectionPreviews_.empty()||
               (commandPreview_&&now-commandPreview_->sentAt<12*CoopCranePrediction::TickNs);
    }

private:
    static constexpr size_t MaxDeferredActions=8;
    static constexpr uint64_t AimedActionRetryNs=250000000;
    struct DeferredAction {CoopCraneInput input;uint64_t pressedAt;};
    bool magnetArmed(const CoopWorldFrame& frame)const{
        return bool(frame.cranes[1].flags&4u)!=(canUseMagnet(frame)&&magnetIntents_.size()%2!=0);
    }
    static bool canDeferAction(const CoopCraneInput& input){
        using Kind=CoopCraneInput::Kind;
        switch(input.kind){
        case Kind::PickAt:case Kind::DropAt:case Kind::SelectAt:case Kind::MoveAt:return true;
        case Kind::ContextAt:return input.snapshot!=0;
        default:return false;
        }
    }
    bool sendSuspendedBrake(){
        if(!suspendedBrake_)return true;
        const auto [epoch,generation]=*suspendedBrake_;
        if(session_->state()!=CoopLanSession::State::Ready||
           epoch!=session_->epoch()||generation!=session_->generation()){
            suspendedBrake_.reset();
            return true;
        }
        const CoopCraneInput brake{CoopCraneInput::Kind::Relative,epoch,sequence_+1,0,0};
        const auto packet=brake.encode();
        if(!session_->send(CoopLanSession::Message::Crane,packet.data(),packet.size()))return false;
        ++sequence_;
        suspendedBrake_.reset();
        inputQueued_=false;
        session_->flush();
        return true;
    }
    void discardDeferredActions(){
        if(deferredActions_.empty())return;
        const auto first=deferredActions_.front().input.sequence;
        if(std::any_of(deferredActions_.begin(),deferredActions_.end(),[](const auto& action){
            return action.input.kind==CoopCraneInput::Kind::Relative;
        })){
            prediction_.discardUnsentFlight(first);
            displayedFlight_.reset();
        }
        const auto oldSize=magnetIntents_.size();
        std::erase_if(magnetIntents_,[&](const auto sequence){return sequence>=first;});
        if(magnetIntents_.size()!=oldSize)magnetMotion_.reset();
        std::erase_if(selectionPreviews_,[&](const auto& preview){return preview.sequence>=first;});
        if(commandPreview_&&commandPreview_->sequence>=first)commandPreview_.reset();
        deferredActions_.clear();
    }
    void flushDeferredActions(uint64_t now){
        if(deferredActions_.empty())return;
        const auto* current=replica_.frame();
        const auto& oldest=deferredActions_.front();
        // Preserve a press and its approach together during a short refusal.
        // Movement by itself still uses the shorter prediction window.
        const bool hasAim=std::any_of(deferredActions_.begin(),deferredActions_.end(),
            [](const auto& action){return canDeferAction(action.input);});
        const uint64_t retryWindow=hasAim?AimedActionRetryNs:CoopCranePrediction::MaxLeadNs;
        if(!current||session_->state()!=CoopLanSession::State::Ready||
           current->mission.phase!=CoopWorldFrame::Mission::Phase::Playing||
           (current->cranes[1].flags&3u)!=3u||session_->epoch()!=oldest.input.epoch||
           now-oldest.pressedAt>=retryWindow){
            discardDeferredActions();
            return;
        }
        while(!deferredActions_.empty()){
            const auto packet=deferredActions_.front().input.encode();
            if(!session_->send(CoopLanSession::Message::Crane,packet.data(),packet.size()))return;
            deferredActions_.pop_front();
            inputQueued_=true;
        }
    }

    struct FlightAim {
        int row=-1;
        bool ground=false,sameObject=false;
        const CoopWorldFrame::Graphic* radar=nullptr;
    };
    struct ClickAim {
        CoopWorldFrame::Cursor cursor{};
        uint64_t sequence=0;
        std::optional<std::pair<int,uint32_t>> friendly;
        CoopCraneInput::TankMask tanks{};
        bool ground=false,blocked=false,hoverSelected=false;
        std::optional<std::array<int32_t,3>> context;
        uint8_t aimRow=255;
    };
    bool sendMouseFlight(CarrierDeviceInput& mouse,bool& flightWasActive){
        const auto now=SDL_GetTicksNS();
        return sendRelativeFlight(takeRelativeFlight(mouse,now),flightWasActive,now,false);
    }
    std::optional<FlightAim> lookupFlightAim(const CoopWorldFrame& confirmed,ContactVector point)const{
        const auto origin=CoopCranePrediction::origin(confirmed);
        const double distance=std::max(std::abs(point.x-origin.x),std::abs(point.z-origin.z));
        if(distance>confirmed.aimRadius||!confirmed.aimRadius)return {};
        std::vector<BodyTargetCandidate> targets;
        targets.reserve(confirmed.aimTargets.size());
        for(const auto& row:confirmed.aimTargets)
            targets.push_back({row.kind,int(targets.size()),{row.x/65536.0,0,row.z/65536.0},{},row.radius,true});
        const auto hit=CarrierControls::targetAt(point,simulation_->bird,targets,simulation_->physics.world);
        FlightAim result{hit.id,hit.kind==0||hit.kind==2};
        if(result.ground)return result;
        if(hit.kind==1&&confirmed.aimTargets[hit.id].radar!=65535){
            const auto slot=confirmed.aimTargets[hit.id].radar;
            const auto radar=std::find_if(confirmed.graphics.begin(),confirmed.graphics.end(),[&](const auto& row){
                return !row.kind&&row.ownerSlot==slot&&row.selectionRoot!=65535;
            });
            if(radar!=confirmed.graphics.end())result.radar=&*radar;
        }
        if(!result.radar&&!confirmed.cursor.ground){
            const auto original=CarrierControls::targetAt(origin,simulation_->bird,targets,simulation_->physics.world);
            result.sameObject=original.kind==hit.kind&&original.id==hit.id;
        }
        return result;
    }
    static bool sameRadar(const CoopWorldFrame::Graphic& graphic,const CoopWorldFrame::Graphic& radar){
        return !graphic.kind&&graphic.ownerSlot==radar.ownerSlot&&graphic.ownerGeneration==radar.ownerGeneration&&
               graphic.selectionRoot==radar.selectionRoot;
    }
    static CoopCraneInput::TankMask selectedTankMask(const CoopWorldFrame& frame){
        CoopCraneInput::TankMask mask{};
        for(const auto& row:frame.graphics)
            if((row.nodeFlags&CoopWorldFrame::Graphic::GuestSelected)&&row.selectionRoot!=65535)
                CoopCraneInput::include(mask,row.selectionRoot&0x7fffu);
        return mask;
    }
    std::array<int32_t,3> groundAim(ContactVector point)const{
        point.y=simulation_->physics.world.height(point.x,point.z)/65536.0;
        return SourceCombat::fixedPoint(point);
    }
    ClickAim tankClickAim(const CoopWorldFrame& confirmed,uint64_t now,int modifiers)const{
        ClickAim click{shownCursor_,shownSequence_,shownFriendly_,shownTankMask_,
                      !modifiers&&shownGround_.has_value(),shownClickBlocked_,shownHoverSelected_};
        if(click.ground)click.cursor.point=*shownGround_;
        if(!simulation_||!displayedFlight_||!prediction_.canAimStop(confirmed))return click;
        const auto point=clampFlight(confirmed,prediction_.stopPoint(confirmed,now,displayedFlight_,lastPaint_));
        if(!click.blocked&&std::hypot(point.x-displayedFlight_->x,point.z-displayedFlight_->z)<1.0/4096)return click;

        const auto aim=lookupFlightAim(confirmed,point);

        const CoopWorldFrame* selection=&confirmed;
        std::optional<CoopWorldFrame> preview;
        if(!selectionPreviews_.empty()){
            preview=confirmed;
            replayTankSelection(*preview);
            selection=&*preview;
        }
        click={.sequence=confirmed.sequence};
        if(aim&&aim->radar){
            const auto& radar=*aim->radar;
            click.friendly=std::pair{aim->row,uint32_t(confirmed.sequence)};
            click.cursor.mode=1;
            click.cursor.hoverRadar=radar.ownerSlot;
            click.cursor.hoverRadarGeneration=radar.ownerGeneration;
            click.cursor.hoverMarker=confirmed.aimTargets[aim->row].marker;
            click.hoverSelected=std::any_of(selection->graphics.begin(),selection->graphics.end(),[&](const auto& row){
                return sameRadar(row,radar)&&(row.nodeFlags&CoopWorldFrame::Graphic::GuestSelected);
            });
        }else{
            click.tanks=selectedTankMask(*selection);
            click.cursor.selected=std::any_of(click.tanks.begin(),click.tanks.end(),[](uint8_t byte){return byte!=0;});
            click.cursor.point=groundAim(point);
            if(aim&&aim->ground&&!(modifiers&1)){
                click.ground=click.cursor.selected;
                click.blocked=!click.ground;
                click.cursor.mode=3;
                return click;
            }
            click.context=click.cursor.point;
            if(aim&&aim->row>=0)click.aimRow=uint8_t(aim->row);
            if(!selectionPreviews_.empty()||!click.cursor.selected)return click;
            if(aim&&aim->ground&&(modifiers&1)&&confirmed.cursor.armed){
                click.cursor.mode=4;
                if(aim->row>=0)click.cursor.point=confirmed.aimTargets[aim->row].commandPoint;
            }else if(aim&&aim->row>=0){
                const auto& row=confirmed.aimTargets[aim->row];
                if(row.command==5||(!(modifiers&1)&&row.command==7)){
                    click.cursor.mode=row.command;
                    click.cursor.point=row.commandPoint;
                }
            }
        }
        return click;
    }
    ContactVector clampFlight(const CoopWorldFrame& frame,ContactVector point)const{
        const auto base=CoopCranePrediction::origin(frame);
        const double high=level_->def.dimension-1.0;
        // Keep a confirmed edge position legal while suppressing outward
        // prediction and still permitting movement back inward.
        point.x=std::clamp(point.x,std::min(1.0,base.x),std::max(high,base.x));
        point.z=std::clamp(point.z,std::min(1.0,base.z),std::max(high,base.z));
        return point;
    }
    void replayTankSelection(CoopWorldFrame& frame)const{
        using Graphic=CoopWorldFrame::Graphic;
        const auto hovered=[&](const Graphic& row){
            return !row.kind&&row.ownerSlot==frame.cursor.hoverRadar&&
                   row.ownerGeneration==frame.cursor.hoverRadarGeneration;
        };
        for(const auto& pending:selectionPreviews_){
            const auto target=[&](const Graphic& row){
                return !row.kind&&row.ownerSlot==pending.radar&&row.ownerGeneration==pending.generation;
            };
            const auto radar=std::find_if(frame.graphics.begin(),frame.graphics.end(),target);
            if(radar==frame.graphics.end())continue;
            const bool select=!(radar->nodeFlags&Graphic::GuestSelected);
            for(auto& row:frame.graphics){
                const bool clicked=target(row);
                if(!clicked&&(pending.extend||!(row.nodeFlags&Graphic::GuestSelected)))continue;
                if(clicked&&select){
                    row.nodeFlags|=Graphic::GuestSelected;
                    row.selectionMarker=pending.marker;
                }else{
                    row.nodeFlags&=~Graphic::GuestSelected;
                    row.selectionMarker=hovered(row)?frame.cursor.hoverMarker:123;
                }
            }
        }
        frame.cursor.selected=std::any_of(frame.graphics.begin(),frame.graphics.end(),[](const Graphic& row){
            return row.nodeFlags&Graphic::GuestSelected;
        });
        if(!frame.cursor.selected&&frame.cursor.flash==255&&frame.cursor.mode==3)frame.cursor.mode=255;
        if(frame.inspection.actorClass==2&&frame.cursor.hoverRadar!=65535)
            frame.inspection.background=std::any_of(frame.graphics.begin(),frame.graphics.end(),[&](const Graphic& row){
                return hovered(row)&&(row.nodeFlags&Graphic::GuestSelected);
            });
    }

    CoopCraneInput::TankMask groupTanks(const GroupSelection::Region& area)const{
        CoopCraneInput::TankMask result{};
        for(const auto& [root,point]:groupCandidates)
            if(area.contains(point))CoopCraneInput::include(result,root);
        return result;
    }
    GroupSelection groupBox;
    GroupSelection::Point groupCursor;
    std::vector<std::pair<uint16_t,GroupSelection::Point>> groupCandidates;
    void drawHealth(const CoopWorldFrame& frame,std::vector<uint32_t>& pixels,int width){
        if(frame.inspection.actorClass==255)return;
        if(inspectionSequence_!=frame.sequence){
            const auto& inspection=frame.inspection;
            auto* context=simulation_->sidebarNativeResources();
            if(!context)return;
            std::vector<NativeSidebarModelPainter::InspectionModel> models;
            for(const auto& model:inspection.models)
                models.push_back({model.id,model.color==65535?-1:int(model.color)});
            NativeSidebarModelPainter::Inputs input{*context->graphicView,*context->rendererView,*context->polygonModels,
                sharedNativeGraphicModels(),*context->polygonRuntime,*context->cachedSpritePixels,
                simulation_->carrierInputTables.sine,*context->rendererClip};
            if(!simulation_->sidebarModelPainter().inspection(input,inspection.actorClass,models,sidebar_->art,0,inspectionModel_))
                return;
            inspectionHealth_.members=inspection.members;
            inspectionHealth_.spans.clear();
            for(const auto& span:inspection.spans)
                inspectionHealth_.spans.push_back({span.left,span.top,span.right,span.bottom,span.color});
            inspectionSequence_=frame.sequence;
        }
        const FactorySidebar::Inspection view{false,0,&inspectionModel_,&inspectionHealth_};
        sidebar_->drawInspection(view,level_->world.palette,pixels.data(),width*4);
    }
    std::span<const CoopWorldFrame::Graphic> guestMarkerGraphics(const CoopWorldFrame& frame,
                      const CoopWorldFrame& confirmed,uint64_t now,bool smooth){
        if(!guestCursor_)return {};
        auto aim=frame.cursor;
        if(commandPreview_){
            const auto& pending=*commandPreview_;
            const auto age=(now-pending.sentAt)/CoopCranePrediction::TickNs;
            if(confirmed.craneInputAck>=pending.sequence||age>=12||
               frame.mission.phase!=CoopWorldFrame::Mission::Phase::Playing)commandPreview_.reset();
            else if(!groupBox.active()){
                aim.point=pending.point;
                aim.mode=pending.mode;
                aim.flash=uint8_t(age);
            }
        }
        auto& markers=*guestCursor_;
        const int wanted=aim.mode==255?-1:0x400e + aim.mode;
        if(wanted<0||markers.mode!=wanted||!cursorStep_)cursorStep_=now;
        markers.setCursor(wanted,SourceCombat::worldPoint(aim.point));
        if(now-cursorStep_>=CoopCranePrediction::TickNs){
            markers.step();
            cursorStep_=now-(now-cursorStep_)%CoopCranePrediction::TickNs;
        }
        markers.flash=aim.flash==255?-1:aim.flash;
        markers.ringCount=aim.rangeOwner==65535?0:40;
        if(markers.ringCount){
            const double displayedTick=frame.presentationTick>=0?frame.presentationTick:frame.simulationTick;
            const auto tick=uint64_t(displayedTick);
            const double alpha=displayedTick-double(tick);
            const auto at=SourceCombat::worldPoint(aim.rangeOrigin);
            const int orbit=int((tick*234)&4095u);
            const int radial=markers.rangeRadius(aim.range[0],aim.range[1],int((tick*125)&4095u));
            const int nextRadial=markers.rangeRadius(aim.range[0],aim.range[1],int(((tick+1)*125)&4095u));
            markers.ringShade=8;
            for(int i=0;i<markers.ringCount;++i){
                const int angle=orbit+i*102;
                markers.ringPoints[i]=MarkerRenderMotion::blend(markers.rangePoint(at,radial,angle),
                    markers.rangePoint(at,nextRadial,angle+234),alpha);
            }
        }
        auto motion=markers.cursorMotion;
        if(smooth&&wanted>=0){
            auto upcoming=motion;
            upcoming.step(aim.mode,markers.data.sine);
            const double alpha=std::clamp(double(now-cursorStep_)/CoopCranePrediction::TickNs,0.0,1.0);
            motion.yaw=(motion.yaw+int(std::lround(partAngularSigned(upcoming.yaw-motion.yaw)*alpha)))&4095;
            motion.scale=int(std::lround(motion.scale+(upcoming.scale-motion.scale)*alpha));
        }
        size_t count=0;
        const auto append=[&](uint16_t model,ContactVector point)->CoopWorldFrame::Graphic&{
            auto& graphic=markerGraphics_[count++];
            graphic={};
            graphic.model=model;
            graphic.kind=1;
            graphic.flags=2;
            graphic.flagMask=0x1e;
            graphic.knownMaterial=7;
            graphic.matrix=NativeActorCachedPose::identity();
            const auto position=SourceCombat::fixedPoint(point);
            for(int axis=0;axis<3;++axis)graphic.matrix[axis*4+3]=position[axis];
            return graphic;
        };
        if(markers.cursorVisible){
            auto& cursor=append(uint16_t(markers.cursorModel()),markers.point);
            const auto matrix=motion.matrix(markers.data.sine);
            for(int row=0;row<3;++row)for(int column=0;column<3;++column)
                cursor.matrix[row*4+column]=matrix[row][column];
            cursor.faceColor=uint8_t(markers.cursorColor());
            cursor.knownMaterial|=8;
        }
        for(int i=0;i<markers.ringCount;++i){
            auto& range=append(979,markers.ringPoints[i]);
            range.palette=0x6009;
            range.shade=uint8_t(markers.ringShade);
        }
        return {markerGraphics_.data(),count};
    }

    void applyWeather(const CoopWorldFrame& frame,int volume,double travelLead){
        const auto& source=frame.weather;
        const bool paused=frame.mission.phase==CoopWorldFrame::Mission::Phase::Paused;
        if(!source.seed||source.seed!=weather_.rainSeed)weather_.impactsArrived=false;
        weather_.active=source.seed!=0;
        weather_.rainSeed=source.seed;
        weather_.time=source.time/1000.0;
        weather_.rainTravel=source.travel/1000.0;
        weather_.rainPhase=source.phase/1000.0;
        weather_.impactTravelOrigin=source.impactOrigin/1000.0;
        weather_.flashAt=source.flashAt?source.flashAt/1000.0:-100;
        weather_.intensity=source.intensity/65535.0;
        weather_.exitWet=source.exitWet/65535.0;
        weather_.departing=source.departing;
        // Continue drop motion while the host owns intensity, lightning and storm transitions.
        weather_.rainTravel+=travelLead*weather_.rainTravelRate();
        weather_.rainAudio(float(std::max(0,volume)*weather_.rainAudioEnvelope()),paused);
        const int effective=int(std::lround(std::max(0,volume)*weather_.intensity));
        if(weather_.stream){
            if(!weather_.active)SDL_ClearAudioStream(weather_.stream);
            SDL_SetAudioStreamGain(weather_.stream,std::clamp(effective/128.f,0.f,1.f)*.45f);
            if(paused)SDL_PauseAudioStreamDevice(weather_.stream);
            else SDL_ResumeAudioStreamDevice(weather_.stream);
        }
        if(!paused&&weather_.active&&weatherThunder_&&source.thunderSerial>*weatherThunder_)
            weather_.playThunder(effective);
        weatherThunder_=source.thunderSerial;
    }

    void playAmbientAudio(const CoopWorldFrame& frame){
        if(!ambientAudio_)return;
        using Phase=CoopWorldFrame::Mission::Phase;
        const bool silent=frame.mission.phase==Phase::Paused;
        if(silent){
            if(ambientSequence_!=frame.sequence){ambientAudio_->reset();engineGenerations_.fill(0);}
            ambientSequence_=frame.sequence;
            return;
        }
        auto& audio=*ambientAudio_;
        const bool armed=localMagnetArmed();
        if(ambientSequence_!=frame.sequence||(audio.magnet.sample>=0)!=armed){
            const auto listener=sourceMissionSoundPoint(*simulation_,camera_);
            audio.mixMagnet(armed,CoopCranePrediction::origin(frame),listener.x,listener.z);
        }
        if(ambientSequence_!=frame.sequence){
            const auto point=[](const auto& p){return ContactVector{p[0]/65536.0,p[1]/65536.0,p[2]/65536.0};};
            const auto listener=sourceMissionSoundPoint(*simulation_,camera_);
            guestDevices_.clear();
            guestDevices_.reserve(frame.devices.size());
            for(const auto& d:frame.devices)
                guestDevices_.push_back({d.slot,d.generation,int(d.kind)-1,d.era,d.state,d.speed,point(d.position),
                    int(d.effect)-1,d.radius,point(d.reference),bool(d.flags&1u),bool(d.flags&2u),bool(d.flags&4u)});
            audio.stepDevices(listener.x,listener.z);
            audio.mixMagnet((frame.cranes[0].flags&4u)!=0,point(frame.cranes[0].position),listener.x,listener.z,true);
            audio.engines.resize(CoopWorldFrame::MaxEngines);
            std::array<bool,CoopWorldFrame::MaxEngines> seen{};
            for(const auto& e:frame.engines){
                if(seen[e.slot])continue;
                seen[e.slot]=true;
                auto& sound=audio.engines[e.slot];
                if(engineGenerations_[e.slot]!=e.generation||sound.bank!=e.bank||sound.sample!=e.sample){
                    audio.stop(e.slot);
                    sound={};
                    engineGenerations_[e.slot]=e.generation;
                }
                sound.bank=e.bank;sound.sample=e.sample;sound.pitch=e.pitch;sound.position=point(e.position);
                audio.mixEngine(e.slot,e.slot,listener.x,listener.z);
            }
            for(size_t slot=0;slot<seen.size();++slot){
                if(seen[slot]||!engineGenerations_[slot])continue;
                audio.stop(int(slot));audio.engines[slot]={};engineGenerations_[slot]=0;
            }
            ambientSequence_=frame.sequence;
        }
        audio.pump();
    }

    void playSceneAudio(const CoopWorldFrame& frame){
        using Phase=CoopWorldFrame::Mission::Phase;
        if(audioSequence_==frame.sequence)return;
        audioSequence_=frame.sequence;
        simulation_->soundPolicy.step();
        const bool paused=frame.mission.phase==Phase::Paused;
        if(paused&&audioPhase_!=Phase::Paused){worldAudio_.reset();commandResponses_.clearPending();}
        if(!paused&&audioPhase_&&worldAudio_.ready()){
            SourceSceneAudio scene(*simulation_,camera_,worldAudio_);
            for(const auto& sound:frame.sounds){
                if(sound.serial<=lastSound_)continue;
                if(sound.guestMagnetToggle()){
                    auto& local=playedMagnetCues_[sound.inputSequence%playedMagnetCues_.size()];
                    if(local==sound.inputSequence){local=0;continue;}
                }else if(sound.controller==1){
                    commandResponses_.remote(sound);
                    continue;
                }
                scene.play({sound.bank,sound.sample,sound.position[0]/65536.0,sound.position[1]/65536.0,
                            sound.position[2]/65536.0,sound.level,sound.sheepMix,sound.gain/256.0f});
            }
        }
        audioPhase_=frame.mission.phase;
        if(!frame.sounds.empty())lastSound_=std::max(lastSound_,frame.sounds.back().serial);
    }

    void drawBriefingArrows(const CoopWorldFrame::Mission& mission,uint32_t* pixels,int pitch,
                            std::vector<uint8_t>* emission){
        if(mission.arrows.empty())return;
        if(!briefingArrows_)briefingArrows_=loadHighlights(level_->world);
        auto& artwork=*briefingArrows_;
        artwork.instances.clear();
        const int cameraX=int(camera_.x),cameraY=int(camera_.y);
        for(const auto& arrow:mission.arrows){
            const MissionHighlightTarget target{{arrow.left,arrow.top,0},arrow.centerX,arrow.width,arrow.height};
            appendMissionArrow(artwork.instances,target,arrow.image,cameraX,cameraY);
        }
        sceneryFrame(artwork,level_->world.palette,cameraX,cameraY,pixels,pitch,nullptr,{},emission);
    }

    void paintMission(const CoopWorldFrame& frame,std::vector<uint32_t>& pixels,int width,int height,
                      int volume,SDL_Rect world,bool splitScreen,const char* mousePrompt){
        static const auto hud=loadGameplayHud();
        const auto& mission=frame.mission;
        const auto& palette=level_->world.palette;
        const int pitch=width*4;
        int hudInset=0;
#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
        if(splitScreen){
            const SplitScreenLayout split(width);
            hudInset=split.rightSource-SplitScreenLayout::sidebarWidth;
            if(mission.phase==CoopWorldFrame::Mission::Phase::Playing)
                hud.mouseConnectionPrompt(mousePrompt,split.rightSource+10,palette,pixels.data(),pitch,
                                          split.rightSource+split.rightWidth-SplitScreenLayout::trim,height);
        }
#endif
        if(splitScreen)hud.text(std::to_string(mission.score),GameplayHud::left(sidebarVisible_)+hudInset,440,palette,pixels.data(),pitch,width,height);
        else hud.draw(mission.clock,mission.score,palette,pixels.data(),pitch,width,height,sidebarVisible_);
        if(!splitScreen&&!frame.hoverName.empty()&&mission.phase==CoopWorldFrame::Mission::Phase::Playing)
            hud.text(frame.hoverName,GameplayHud::left(sidebarVisible_)+hudInset,420,palette,pixels.data(),pitch,width,height);
        if(!splitScreen&&!mission.narration.empty()){
            static const auto font=loadTrainingFont();
            const auto text=trainingControlText(mission.narration,tankticsControllerLastInput);
            const size_t shown=mission.shown*text.size()/mission.narration.size();
            font.draw(text,palette,pixels.data(),pitch,width,height,shown,170);
        }
        if(mission.phase==CoopWorldFrame::Mission::Phase::Paused&&!splitScreen){
            const std::string label="Paused";
            int span=0;
            for(unsigned char c:label)span+=hud.glyphs[c].width;
            hud.text(label,world.x+(world.w-span)/2,world.y+world.h/2,palette,pixels.data(),pitch,width,height);
        }
        if(mission.terminal()){
            if(!outcome_){
                outcome_=std::make_unique<GameplayOutcome>();
                const bool won=mission.phase==CoopWorldFrame::Mission::Phase::Won;
                outcome_->begin(won?0:1,frame.level/6,0,std::max(0,volume),volume>=0);
            }
            outcome_->draw(palette,pixels.data(),pitch,0,width,height,nullptr,world);
        }
    }

    std::shared_ptr<CoopLanSession> session_=std::make_shared<CoopLanSession>();
    struct {std::vector<uint8_t> bytes;uint64_t generation=0;} backgroundFrame_;
    CoopSocketPump background_;
    bool sceneReadySent_=false;
    CoopWorldReplica replica_;
    GameplayZoom zoom_;
    std::vector<uint32_t> zoomPixels_;
    CoopCranePrediction prediction_;
    CoopGuestMagnetMotion magnetMotion_;
    CoopGuestEffectPlayback intakePlayback_,spritePlayback_;
    std::optional<ContactVector> displayedFlight_;
    WorldThunderstorm weather_;
    std::optional<uint32_t> weatherThunder_;
    std::vector<uint8_t> weatherEmission_;
    // Replay only the presses the host has not yet consumed. Movement has
    // its own acknowledgement so a queued toggle cannot stall steering.
    std::deque<uint64_t> magnetIntents_;
    uint64_t lastMagnetIntent_=0;
    static bool canUseMagnet(const CoopWorldFrame& frame){
        return frame.mission.phase==CoopWorldFrame::Mission::Phase::Playing&&(frame.cranes[1].flags&3u)==3u;
    }
    bool showingMagnetIntent(uint64_t now) const {
        return !magnetIntents_.empty()&&now-lastMagnetIntent_<CoopCranePrediction::MaxLeadNs;
    }
    std::unique_ptr<LoadedLevel> level_;
    std::unique_ptr<LevelSimulation> simulation_;
    std::unique_ptr<Minimap> minimap_;
    std::optional<Scenery> briefingArrows_;
    CoopWorldFrame::Ping localPing_{};
    uint64_t localPingAt_=0;
    uint32_t heardPing_=0;
    std::unique_ptr<FactorySidebar> sidebar_;
    bool sidebarVisible_=true;
    WorldSky::Pan skyPan_;
    std::unique_ptr<GameplayOutcome> outcome_;
    WorldAudio worldAudio_;
    WorldSoundPitch ambientPitch_;
    std::unique_ptr<TankAudio> ambientAudio_;
    std::vector<DeviceAmbientSource> guestDevices_;
    std::array<uint64_t,CoopWorldFrame::MaxEngines> engineGenerations_{};
    uint64_t ambientSequence_=0;
    std::optional<CoopWorldFrame::Mission::Phase> audioPhase_;
    CoopGuestTankResponses commandResponses_;
    std::array<uint64_t,64> playedMagnetCues_{};
    uint64_t lastSound_=0,audioSequence_=0;
    Camera camera_;
    std::vector<uint8_t> indices_;
    uint64_t generation_=0,sequence_=0,followsFrame_=0,lastPaint_=0;
    RelativeFlight deferredRelative_;
#ifndef __ANDROID__
    CarrierInputFilter keyboardFlightFilter_;
    std::array<int32_t,2> keyboardFlightVector_{};
    std::array<int16_t,2> keyboardFlightMouse_{};
    uint64_t keyboardFlightTick_=0;
#endif
    std::deque<DeferredAction> deferredActions_;
    bool inputQueued_=false,cameraMoving_=false,followingOpeningCamera_=false;
    bool rendererSuspended_=false,resetSuspendedFlight_=false;
    std::optional<std::pair<uint64_t,uint64_t>> suspendedBrake_;
    uint64_t shownSequence_=0,cursorStep_=0;
    CoopWorldFrame::Cursor shownCursor_{};
    std::optional<std::array<int32_t,3>> shownGround_;
    bool shownClickBlocked_=false,shownHoverSelected_=false;
    std::optional<std::pair<int,uint32_t>> shownFriendly_;
    CoopCraneInput::TankMask shownTankMask_{};
    struct CommandPreview {std::array<int32_t,3> point;uint64_t sequence,sentAt;uint8_t mode;};
    std::optional<CommandPreview> commandPreview_;
    struct SelectionPreview {uint64_t sequence,generation;uint16_t radar;uint8_t marker;bool extend;};
    const CoopWorldFrame& flightAuthority(const CoopWorldFrame& frame)const{
        if(craneAuthority_.sequence>frame.sequence&&craneAuthority_.epoch==frame.epoch&&
           CoopCranePrediction::eligible(frame))return craneAuthority_;
        return frame;
    }
    CoopWorldFrame craneAuthority_;
    std::deque<SelectionPreview> selectionPreviews_;
    bool showHealth_=false;
    uint64_t inspectionSequence_=0;
    ScenerySprite inspectionModel_;
    NativeInspectionHealthReadout inspectionHealth_;
    std::array<CoopWorldFrame::Graphic,41> markerGraphics_{};
    std::unique_ptr<CommandMarkers> guestCursor_;
};

inline bool applyCoopGuestPreference(TrainingSceneHost& host,CoopGuestCampaign& guest,
                                      GameplayPausePanel::Action action){
    using Panel=GameplayPausePanel;
    switch(action){
    case Panel::None:
    case Panel::Toggle:
    case Panel::MainMenu:return false;
    case Panel::ToggleSmoothMotion:host.toggleSmoothMotion();break;
    case Panel::ToggleHighlight:host.toggleHighlight();break;
    case Panel::ToggleSkyboxes:host.toggleSkyboxes();break;
    case Panel::ToggleZoom:
        host.toggleZoom();
        if(!host.modernizations.activeZoom())guest.resetZoom();
        break;
    case Panel::ToggleTankPartPushing:host.toggleTankPartPushing();break;
    case Panel::ToggleGroupSelection:host.toggleGroupSelection();break;
    case Panel::ToggleSmartTanks:host.toggleSmartTanks();break;
    case Panel::ToggleMenuBackdrop:host.toggleMenuBackdrop();break;
    case Panel::ToggleThunderstorms:host.toggleThunderstorms();break;
    case Panel::ToggleFullscreen:host.toggleFullscreen();break;
    case Panel::ToggleWidescreen:host.toggleWidescreen();return true;
    case Panel::Toggle1610:host.toggleWidescreen(1);return true;
#ifndef __ANDROID__
    case Panel::Select43:host.selectClassicAspect();return true;
    case Panel::Toggle219:host.toggleWidescreen(2);return true;
    case Panel::ChangeMouseSensitivity:host.setMouseSensitivity(tankticsMouseSensitivityPercent);break;
#endif
    }
    return false;
}

inline int runCoopGuest(TrainingSceneHost& host,const CoopCampaignGuestRequest& request) {
    if(!host.window||!host.renderer)throw std::runtime_error("Guest window unavailable");
    auto performance=std::make_unique<GameplayPerformance>("coop guest");
    CoopGuestCampaign guest(performance.get());
    if(request.established?!guest.resume(request.established):
       !guest.connect(request.address,request.port,request.content))
        throw std::runtime_error("Could not open the co-op connection");
#ifdef __ANDROID__
    struct AndroidGuestLifecycle {
        static bool watch(void* context,SDL_Event* event){
            auto& guest=*static_cast<CoopGuestCampaign*>(context);
            try{
                if(event->type==SDL_EVENT_WILL_ENTER_BACKGROUND){
                    guest.suspendNetwork(true);
                }else if(event->type==SDL_EVENT_DID_ENTER_FOREGROUND){
                    guest.suspendNetwork(false);
                }
            }catch(const std::exception& error){SDL_Log("Co-op lifecycle: %s",error.what());}
            return true;
        }
        explicit AndroidGuestLifecycle(CoopGuestCampaign& guest):guest(guest){
            if(!SDL_AddEventWatch(watch,&guest))throw std::runtime_error(SDL_GetError());
            tankticsMobileCoopSession(true);
        }
        ~AndroidGuestLifecycle(){
            SDL_RemoveEventWatch(watch,&guest);
            guest.suspendNetwork(false);
            tankticsMobileCoopSession(false);
        }
        CoopGuestCampaign& guest;
    } lifecycle(guest);
#endif
    GameplayViewportScope viewport(host.widescreen,host.wideFormat);
    bool running=true;
    int width=W;
    const int height=H;
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> texture(nullptr,SDL_DestroyTexture);
    const auto resize=[&]{
        width=GameplayViewport::width(host.widescreen,host.wideFormat);
        W=width;
        texture.reset(SDL_CreateTexture(host.renderer,SDL_PIXELFORMAT_ARGB8888,
                                       SDL_TEXTUREACCESS_STREAMING,width,height));
        if(!texture||!SDL_SetTextureScaleMode(texture.get(),SDL_SCALEMODE_NEAREST)||
           !SDL_SetRenderLogicalPresentation(host.renderer,width,height,SDL_LOGICAL_PRESENTATION_LETTERBOX))
            throw std::runtime_error(SDL_GetError());
    };
    resize();
    GameplayPausePanel pausePanel;
    pausePanel.sound=host.pauseSound;
#ifdef __ANDROID__
    MobileGameplayScope mobile(host.window);
#endif
    GamepadCarrierInput gamepad;
    bool wasPaused=false,redraw=false;
    const auto pauseAction=[&](GameplayPausePanel::Action action,bool paused){
        using Panel=GameplayPausePanel;
        if(action==Panel::None)return;
        if(action==Panel::Toggle){guest.send(CoopCraneInput::Kind::SetPause,paused?0:1);return;}
        if(action==Panel::MainMenu){running=false;return;}
        if(applyCoopGuestPreference(host,guest,action))resize();
        redraw=true;
    };
    CarrierDeviceInput mouse;
    std::vector<uint32_t> pixels;
    uint64_t lastControllerSample=0,painted=0,lastDraw=SDL_GetTicksNS();
    bool flightWasActive=false;
    bool groupShift[2]{};
    bool captured=false,paintedInterpolated=false;
    struct ReleaseMouse {
        SDL_Window* window;
        ~ReleaseMouse(){ SDL_SetWindowRelativeMouseMode(window,false); }
    } release{host.window};
#ifdef __ANDROID__
    tankticsMobileControlsSound(host.pauseSound);
    tankticsMobileMinimap(host.renderer,true);
#endif
    const auto groupAvailable=[&]{
        const auto* frame=guest.frame();
        return frame&&host.modernizations.activeGroupSelection()&&
            frame->mission.phase==CoopWorldFrame::Mission::Phase::Playing&&(frame->cranes[1].flags&3u)==3u;
    };
    auto& groupBox=guest.selectionBox();
    const auto finishGroup=[&]{
        groupBox.move(guest.groupPoint());
        if(const auto area=groupBox.finish())guest.selectBox(*area);
        redraw=true;
    };
    MobileGroupSelectionScope touchBox(groupAvailable,[&](int phase,double windowX,double windowY){
        if(!groupAvailable()||phase==GroupSelection::TouchCancel){
            if(groupBox.source==GroupSelection::Source::Touch)groupBox.cancel();
            redraw=true;
            return;
        }
        float x=0,y=0;
        if(phase==GroupSelection::TouchBegin&&SDL_RenderCoordinatesFromWindow(host.renderer,float(windowX),float(windowY),&x,&y)&&
           guest.groupTouchStarts(x,y,width)){
            groupBox.begin(GroupSelection::Source::Touch,guest.groupPoint());
            redraw=true;
        }
        if(phase==GroupSelection::TouchEnd&&groupBox.source==GroupSelection::Source::Touch)finishGroup();
    });
    while(running){
        guest.poll();
        if(guest.returningToLobby())break;
        if(guest.takePartnerPing())guest.playPingSound();
        const auto* frame=guest.frame();
        const bool terminal=frame&&frame->mission.terminal();
        const bool loading=frame&&frame->mission.phase==CoopWorldFrame::Mission::Phase::Loading;
        const bool paused=frame&&frame->mission.phase==CoopWorldFrame::Mission::Phase::Paused;
        if(paused!=wasPaused){
            mouse.discard();
            guest.clearDeferredRelative();
            flightWasActive=false;
            if(paused)pausePanel.opened();
#ifdef __ANDROID__
            else if(pausePanel.page==3)tankticsMobileLayoutEditor(false);
#endif
            wasPaused=paused;
        }
        if(guest.ended()&&!terminal){
            host.coopConnectionLost=true;
            return 0;
        }
        const bool allowed=frame&&frame->mission.phase==CoopWorldFrame::Mission::Phase::Playing&&
                           (frame->cranes[1].flags&3u)==3u;
        if(!allowed){
            guest.clearDeferredRelative();
#ifndef __ANDROID__
            guest.resetKeyboardFlight();
#endif
        }
        const bool controllerFlight=allowed&&(SDL_GetWindowFlags(host.window)&SDL_WINDOW_INPUT_FOCUS);
#ifdef __ANDROID__
        const bool touchFlight=allowed&&!tankticsMobileControllerMode();
#else
        constexpr bool touchFlight=false;
#endif
        if(!controllerFlight&&!touchFlight){gamepad.resetFlight();lastControllerSample=0;}
        if(groupBox.active()&&(!groupAvailable()||
           (groupBox.source==GroupSelection::Source::Controller&&!gamepad.connected()))){
            groupBox.cancel();redraw=true;
        }
        if(host.mediaTick)host.mediaTick();
#ifdef __ANDROID__
        tankticsMobilePaused(!allowed);
        tankticsMobileCoopPing(allowed);
        tankticsMobileMinimap(host.renderer,guest.sidebarVisible());
        tankticsMobileZoomEnabled(allowed&&host.modernizations.activeZoom());
        tankticsMobileMagnetState(guest.localMagnetArmed());
#else
        const bool capture=allowed&&(SDL_GetWindowFlags(host.window)&SDL_WINDOW_INPUT_FOCUS);
        if(capture!=captured){
            captured=capture;
            SDL_SetWindowRelativeMouseMode(host.window,capture);
            mouse.discard();
            guest.clearDeferredRelative();
        }
#endif
        SDL_Event event{};
#ifdef __ANDROID__
        while(tankticsPollEvent(&event)){
#else
        while(SDL_PollEvent(&event)){
#endif
            if(event.type==SDL_EVENT_QUIT){host.quitRequested=true;running=false;continue;}
            if(terminal){
                if((!request.established||guest.ended())&&guest.dismissOutcome(event,host.renderer))running=false;
                continue;
            }
            GamepadCarrierInput::observe(event);
            if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST){groupBox.cancel();groupShift[0]=groupShift[1]=false;redraw=true;}
            if((event.type==SDL_EVENT_KEY_DOWN||event.type==SDL_EVENT_KEY_UP)&&event.key.which!=0xfffffffdu){
                if(event.key.key==SDLK_LSHIFT)groupShift[0]=event.type==SDL_EVENT_KEY_DOWN;
                if(event.key.key==SDLK_RSHIFT)groupShift[1]=event.type==SDL_EVENT_KEY_DOWN;
            }
            if(event.type==SDL_EVENT_GAMEPAD_ADDED||event.type==SDL_EVENT_GAMEPAD_REMOVED){
                gamepad.scan();
                continue;
            }
            double swipe=0;
            if(gamepad.zoomGesture(event,host.window,controllerFlight&&host.modernizations.activeZoom(),swipe)){
                if(swipe)guest.zoom(swipe,false);
                continue;
            }
            if(groupAvailable()&&groupBox.source!=GroupSelection::Source::Touch){
                auto source=GroupSelection::Source::None;
                bool down=false,modifier=false;
                if((event.type==SDL_EVENT_MOUSE_BUTTON_DOWN||event.type==SDL_EVENT_MOUSE_BUTTON_UP)&&
                   event.button.button==SDL_BUTTON_LEFT&&event.button.which!=0xfffffffdu&&
                   guest.swatchEvent(host.renderer,event)<0){
                    source=GroupSelection::Source::Keyboard;down=event.type==SDL_EVENT_MOUSE_BUTTON_DOWN;
                    modifier=groupShift[0]||groupShift[1];
                }else if((event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||event.type==SDL_EVENT_GAMEPAD_BUTTON_UP)&&
                         gamepad.connected()&&event.gbutton.which==SDL_GetGamepadID(gamepad.pad)&&
                         event.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH){
                    source=GroupSelection::Source::Controller;down=event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN;
                    modifier=gamepad.shift();
                }
                if(groupBox.active())groupBox.move(guest.groupPoint());
                const auto action=groupBox.desktopButton(source,down,modifier,guest.groupPoint());
                if(action.consumed){
                    redraw=true;
                    if(action.selected)guest.selectBox(*action.selected);
                    else if(action.additiveClick)guest.mouseTankClick(mouse,flightWasActive,
                        2|(((SDL_GetModState()&SDL_KMOD_CTRL)||gamepad.control())?1:0));
                    continue;
                }
            }
            if(allowed&&!paused&&gamepad.pingPressed(event,host.window)){
                if(guest.ping())redraw=true;
                continue;
            }
            if(guest.remapGamepad(gamepad,event,host.window,paused,allowed,pausePanel.confirmMainMenu))continue;
            if(host.displayEvent(event)){redraw=true;mouse.discard();guest.clearDeferredRelative();continue;}
            const auto action=pausePanel.handle(host.renderer,event,paused);
            if(paused||action!=GameplayPausePanel::None){
                pauseAction(action,paused);
                continue;
            }
            if(!allowed)continue;
            if(allowed&&event.type==SDL_EVENT_KEY_DOWN&&event.key.key==SDLK_Z&&!event.key.repeat){
                if(guest.ping())redraw=true;
                continue;
            }
            if(guest.viewKey(event)){redraw=true;continue;}
            if(const auto group=TankGroupInput::key(event);group.action!=TankGroupInput::None){
                guest.groupAction(group);
                continue;
            }
            if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&event.key.key==SDLK_TAB){
                guest.toggleInspection();
                redraw=true;
                continue;
            }
            if(event.type==SDL_EVENT_MOUSE_WHEEL&&host.modernizations.activeZoom()){
                guest.zoom(event.wheel.y,event.wheel.direction==SDL_MOUSEWHEEL_FLIPPED);
                continue;
            }
            if(event.type==SDL_EVENT_MOUSE_MOTION)mouse.motion(event);
            if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT){
                const auto mods=SDL_GetModState();
                if(const int swatch=guest.swatchEvent(host.renderer,event);swatch>=0){
                    guest.groupAction({(mods&SDL_KMOD_SHIFT)?TankGroupInput::Assign:TankGroupInput::Recall,swatch});
                    continue;
                }
                guest.mouseTankClick(mouse,flightWasActive,(((mods&SDL_KMOD_CTRL)||gamepad.control())?1:0)|
                           (((mods&SDL_KMOD_SHIFT)||gamepad.shift())?2:0));
            }
            if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_RIGHT)
                guest.mouseMagnet(mouse,flightWasActive);
            if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&CarrierControls::factoryReturnKey(event.key.key))
                guest.send(CoopCraneInput::Kind::Home);
        }
        if(!running)break;
        const auto now=SDL_GetTicksNS();
        bool boostedFlight=false;
        if(allowed){
            constexpr auto interval=CoopCranePrediction::InputIntervalNs;
            auto relative=guest.takeRelativeFlight(mouse,now);
            auto kind=CoopCraneInput::Kind::Relative;
            int32_t horizontal=0,vertical=0;
            bool magnet=false;
            const auto setStick=[&](const std::array<int32_t,2>& stick){
                if(!stick[0]&&!stick[1])return;
                kind=CoopCraneInput::Kind::Analog;
                horizontal=CarrierControls::scaleMovementAxis(stick[0],guest.movementScale());
                vertical=CarrierControls::scaleMovementAxis(stick[1],guest.movementScale());
            };
            const auto elapsed=lastControllerSample?now-lastControllerSample:interval;
            lastControllerSample=now;
            const double step=std::min(1.0,double(elapsed)/CoopCranePrediction::TickNs);
#ifdef __ANDROID__
            const auto& delta=relative.delta;
            const auto touch=tankticsMobileFlightStick();
            // Display frames can fall between events in one held drag.
            // Only its release should send an aimed stop for relative input.
            relative.touchControlled=touchFlight;
            relative.touchDragActive=touchFlight&&tankticsMobilePanActive()&&!touch[0]&&!touch[1];
            if(touchFlight)setStick(gamepad.sampleFlight(touch[0],touch[1],touch[0]||touch[1],step));
            const auto point=guest.localFlightPoint();
            double x=0,y=0;
            if(kind!=CoopCraneInput::Kind::Analog&&tankticsMobileSteer(point.x,point.z,x,y,magnet,
                    delta[0]||delta[1]||relative.touchDragActive)){
                kind=CoopCraneInput::Kind::Analog;
                horizontal=int32_t(std::clamp(x*guest.movementScale(),-64.0,64.0)*65536);
                vertical=int32_t(std::clamp(y*guest.movementScale(),-64.0,64.0)*65536);
            }
#endif
            if(kind!=CoopCraneInput::Kind::Analog&&controllerFlight&&!touchFlight)setStick(gamepad.flight(step));
#ifndef __ANDROID__
            bool keyboardActive=false;
            if(controllerFlight&&kind==CoopCraneInput::Kind::Relative){
                if(const auto movement=guest.keyboardFlight(relative.delta,now)){
                    setStick(*movement);
                    kind=CoopCraneInput::Kind::Analog;
                    keyboardActive=true;
                }
            }else{
                if(guest.keyboardFlightPending()&&kind==CoopCraneInput::Kind::Relative)
                    kind=CoopCraneInput::Kind::Analog;
                guest.resetKeyboardFlight();
            }
#endif
            if(kind==CoopCraneInput::Kind::Relative)guest.sendRelativeFlight(relative,flightWasActive,now);
            else{
                const bool moving=horizontal||vertical;
                boostedFlight=moving&&(touchFlight||gamepad.fast());
#ifndef __ANDROID__
                boostedFlight|=moving&&keyboardActive;
#endif
                if((moving||flightWasActive)&&guest.send(kind,horizontal,vertical))flightWasActive=moving;
            }
            if(magnet)guest.send(CoopCraneInput::Kind::Magnet);
        }
        guest.flushInput();
        const auto drawTime=SDL_GetTicksNS();
        if(controllerFlight&&host.modernizations.activeZoom()){
            if(const double amount=gamepad.zoomStick((drawTime-lastDraw)/1e9))guest.zoom(amount,false);
        }
        const bool zoomChanged=allowed&&guest.advanceZoom((drawTime-lastDraw)/1e9);
        lastDraw=drawTime;
        const bool smooth=host.smoothMotion&&allowed;
        const bool playingBack=smooth&&guest.animating();
        const bool predict=allowed&&guest.predicting();
        const auto paintStart=performance->begin();
        if(frame&&(painted!=frame->sequence||playingBack||(smooth&&guest.cameraMoving())||
                  predict||paintedInterpolated||zoomChanged||redraw||groupBox.active())&&
           guest.paint(width,height,host.modernizations.activeSkyboxes(),pixels,host.fxVolume,smooth,host.modernizations.activeHighlight(),boostedFlight)){
            performance->end(GameplayPerformance::CoopPaintCpu,paintStart);
            if(!SDL_UpdateTexture(texture.get(),nullptr,pixels.data(),width*4))throw std::runtime_error(SDL_GetError());
            painted=frame->sequence;
            if(host.weatherAmbienceGain)host.weatherAmbienceGain(float(1-guest.rainIntensity()));
            redraw=false;
            paintedInterpolated=playingBack||predict;
        }
        if(loading&&painted)guest.reportSceneReady();
        if((loading||!painted)&&request.loadingFrame){
            request.loadingFrame();
            continue;
        }
#ifdef __ANDROID__
        guest.mobileSidebar(host.renderer);
#endif
        SDL_SetRenderDrawColor(host.renderer,0,0,0,255);
        if(!SDL_RenderClear(host.renderer))throw std::runtime_error(SDL_GetError());
        if(painted&&!loading){
            if(!SDL_RenderTexture(host.renderer,texture.get(),nullptr,nullptr))throw std::runtime_error(SDL_GetError());
            if(groupBox.active())guest.drawSelectionBox(host.renderer,width);
            if(paused)pausePanel.draw(host.renderer,host.smoothMotion,host.widescreen,host.wideFormat,
                                      host.fullscreen,&host.modernizations);
        }else{
            SDL_SetRenderDrawColor(host.renderer,240,223,88,255);
            SDL_RenderDebugText(host.renderer,24,24,"Waiting for the campaign");
        }
        if(painted&&!loading)performance->frame();
#ifdef __ANDROID__
        if(!tankticsRenderPresent(host.renderer))throw std::runtime_error(SDL_GetError());
#else
        if(!tanktics::present60(host.renderer))throw std::runtime_error(SDL_GetError());
#endif
    }
    if(host.weatherAmbienceGain)host.weatherAmbienceGain(1);
    return 0;
}

#ifndef __ANDROID__
namespace {
struct LocalCoopPackets {
    using Packet=CoopLanSession::ConnectedPeer::Packet;
    std::array<std::deque<Packet>,2> receive;
};

class LocalCoopPeer final:public CoopLanSession::ConnectedPeer {
    std::shared_ptr<LocalCoopPackets> packets_;
    size_t side_;
public:
    LocalCoopPeer(std::shared_ptr<LocalCoopPackets> packets,size_t side)
        :packets_(std::move(packets)),side_(side){}
    bool send(Lane lane,std::span<const uint8_t> bytes)override{
        auto& queue=packets_->receive[1-side_];
        if(queue.size()>=64)return false;
        queue.push_back({lane,{bytes.begin(),bytes.end()}});
        return true;
    }
    Receive poll(Packet& result)override{
        auto& queue=packets_->receive[side_];
        if(queue.empty())return Receive::Idle;
        result=std::move(queue.front());
        queue.pop_front();
        return Receive::Packet;
    }
    void flush()override{}
    bool supportsPresentationMetadata()const override{return true;}
    bool supportsBriefingArrows()const override{return true;}
    bool supportsReleaseHistory()const override{return true;}
    bool supportsCraneAuthority()const override{return true;}
};

class LocalMouseSeats {
    std::array<SDL_MouseID,2> mice_{};
public:
    static bool physical(SDL_MouseID id){return id&&id!=SDL_TOUCH_MOUSEID&&id!=SDL_PEN_MOUSEID;}
    int seat(SDL_MouseID id)const{
        if(!physical(id))return -1;
        if(mice_[0]==id)return 0;
        if(mice_[1]==id)return 1;
        return -1;
    }
    void claim(SDL_MouseID id){
        if(!physical(id)||seat(id)>=0)return;
        const auto open=std::find(mice_.begin(),mice_.end(),SDL_MouseID{});
        if(open!=mice_.end())*open=id;
    }
    int remove(SDL_MouseID id){
        const int player=seat(id);
        if(player>=0)mice_[player]=0;
        return player;
    }
    bool secondAssigned()const{return mice_[1]!=0;}
    const char* prompt(int player)const{
        if(player==0)return mice_[0]?"":"PLAYER 1";
        return mice_[0]&&!mice_[1]?"PLAYER 2":"";
    }
};

class LocalCampaignSecondView final:public LocalCoopView {
    CoopGuestCampaign guest_;
    GamepadCarrierInput gamepad_;
    CarrierDeviceInput pointer_;
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> texture_{nullptr,&SDL_DestroyTexture};
    std::vector<uint32_t> pixels_;
    int textureWidth_=0;
    bool flying_=false,boosted_=false;
    const bool dualMouse_;
    LocalMouseSeats mice_;
    bool boostKeyDown_=false;

    bool secondKeyboard(const SDL_Event& event,bool allowed){
        if(event.type!=SDL_EVENT_KEY_DOWN&&event.type!=SDL_EVENT_KEY_UP)return false;
        const auto key=event.key.key;
        const bool down=event.type==SDL_EVENT_KEY_DOWN;
        if(key==SDLK_N){
            boostKeyDown_=down&&allowed&&mice_.secondAssigned();
            return allowed;
        }
        if(!allowed)return false;
        if(key==SDLK_P||(key==SDLK_M&&!(event.key.mod&(SDL_KMOD_SHIFT|SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI)))){
            if(down&&!event.key.repeat&&mice_.secondAssigned()){
                if(key==SDLK_P){pointer_.discard();guest_.send(CoopCraneInput::Kind::Home);}
                else guest_.ping();
            }
            return true;
        }
        if((event.key.mod&SDL_KMOD_RSHIFT)&&!(event.key.mod&SDL_KMOD_LSHIFT)){
            auto second=event;
            second.key.mod=SDL_Keymod(second.key.mod&~SDL_KMOD_LCTRL);
            const auto action=TankGroupInput::key(second);
            if(action.action!=TankGroupInput::None){
                if(mice_.secondAssigned())guest_.groupAction(action);
                return true;
            }
        }
        return false;
    }

    bool mouseEvent(SDL_Event& event,TrainingSceneHost& host,bool allowed){
        SDL_MouseID id;
        switch(event.type){
        case SDL_EVENT_MOUSE_MOTION:id=event.motion.which;break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:case SDL_EVENT_MOUSE_BUTTON_UP:id=event.button.which;break;
        case SDL_EVENT_MOUSE_WHEEL:id=event.wheel.which;break;
        case SDL_EVENT_MOUSE_REMOVED:
            if(mice_.remove(event.mdevice.which)==1){
                pointer_.discard();
                guest_.selectionBox().cancel();
                boostKeyDown_=false;
            }
            return true;
        default:return false;
        }
        if(!allowed)return false;
        if(!(SDL_GetWindowFlags(host.window)&SDL_WINDOW_INPUT_FOCUS))return true;
        const int player=mice_.seat(id);
        if(player<0){
            // Consume both sides of the claim click before enabling this seat.
            if(event.type==SDL_EVENT_MOUSE_BUTTON_UP&&event.button.button==SDL_BUTTON_LEFT)mice_.claim(id);
            return true;
        }
        if(player==0){
            if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&
               (event.button.button==SDL_BUTTON_MIDDLE||event.button.button==SDL_BUTTON_X1)){
                const auto button=event.button.button;
                event={};
                event.type=SDL_EVENT_KEY_DOWN;
                event.key.windowID=SDL_GetWindowID(host.window);
                event.key.key=button==SDL_BUTTON_MIDDLE?SDLK_HOME:SDLK_Z;
                event.key.down=true;
            }
            return false;
        }
        if(event.type==SDL_EVENT_MOUSE_MOTION)pointer_.motion(event);
        if(event.type==SDL_EVENT_MOUSE_WHEEL&&host.modernizations.activeZoom())
            guest_.zoom(event.wheel.y,event.wheel.direction==SDL_MOUSEWHEEL_FLIPPED);
        if((event.type==SDL_EVENT_MOUSE_BUTTON_DOWN||event.type==SDL_EVENT_MOUSE_BUTTON_UP)&&
           event.button.button==SDL_BUTTON_LEFT){
            const auto mods=SDL_GetModState();
            const bool down=event.type==SDL_EVENT_MOUSE_BUTTON_DOWN;
            const bool shift=(mods&SDL_KMOD_RSHIFT)!=0;
            const int modifiers=((mods&SDL_KMOD_RCTRL)?1:0)|(shift?2:0);
            if(host.modernizations.activeGroupSelection()){
                const auto action=guest_.selectionBox().desktopButton(GroupSelection::Source::Keyboard,
                    down,shift,guest_.groupPoint());
                if(action.selected)guest_.selectBox(*action.selected);
                else if(action.additiveClick)guest_.mouseTankClick(pointer_,flying_,modifiers|2);
                if(action.consumed)return true;
            }
            if(down)guest_.mouseTankClick(pointer_,flying_,modifiers);
        }
        if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
            if(event.button.button==SDL_BUTTON_RIGHT)guest_.mouseMagnet(pointer_,flying_);
            if(event.button.button==SDL_BUTTON_MIDDLE)guest_.send(CoopCraneInput::Kind::Home);
            if(event.button.button==SDL_BUTTON_X1)guest_.ping();
        }
        return true;
    }

public:
    explicit LocalCampaignSecondView(const CoopCampaignHostRequest& request):gamepad_(!request.dualMouse),dualMouse_(request.dualMouse){
        if(!dualMouse_)gamepad_.assign(request.secondaryPad);
        if((!dualMouse_&&!gamepad_.connected())||!guest_.resume(request.localGuest))
            throw std::runtime_error("Could not open the second local co-op view");
    }
    bool event(SDL_Event& input,TrainingSceneHost& host,bool paused,bool allowed,bool confirm)override{
        if(input.type==SDL_EVENT_GAMEPAD_ADDED||input.type==SDL_EVENT_GAMEPAD_REMOVED){
            gamepad_.scan();
            return false;
        }
        if(input.type==SDL_EVENT_WINDOW_FOCUS_LOST){
            pointer_.discard();guest_.selectionBox().cancel();boostKeyDown_=false;return false;
        }
        if(dualMouse_)return secondKeyboard(input,allowed)||mouseEvent(input,host,allowed);
        if(!gamepad_.connected())return false;
        const auto id=SDL_GetGamepadID(gamepad_.pad);
        if((input.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||input.type==SDL_EVENT_GAMEPAD_BUTTON_UP)&&input.gbutton.which!=id)return false;
        if(input.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&input.gaxis.which!=id)return false;
        if(ControllerZoomSwipe::touch(input)&&input.gtouchpad.which!=id)return false;
        if(input.type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN&&input.type!=SDL_EVENT_GAMEPAD_BUTTON_UP&&
           input.type!=SDL_EVENT_GAMEPAD_AXIS_MOTION&&!ControllerZoomSwipe::touch(input))return false;
        double swipe=0;
        if(gamepad_.zoomGesture(input,host.window,allowed&&host.modernizations.activeZoom(),swipe)){
            if(swipe)guest_.zoom(swipe,false);
            return true;
        }
        const bool selectionButton=(input.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||input.type==SDL_EVENT_GAMEPAD_BUTTON_UP)
            &&input.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH;
        if(allowed&&selectionButton&&host.modernizations.activeGroupSelection()){
            const auto point=guest_.groupPoint();
            const auto action=guest_.selectionBox().desktopButton(GroupSelection::Source::Controller,
                input.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN,gamepad_.shift(),point);
            if(action.consumed){
                if(action.selected)guest_.selectBox(*action.selected);
                else if(action.additiveClick)guest_.mouseTankClick(pointer_,flying_,2|(gamepad_.control()?1:0));
                return true;
            }
        }
        if(!paused&&!allowed&&input.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){
            const auto button=input.gbutton.button;
            input={};
            input.type=SDL_EVENT_KEY_DOWN;
            input.key.windowID=SDL_GetWindowID(host.window);
            input.key.key=button==SDL_GAMEPAD_BUTTON_START?SDLK_RETURN:SDLK_SPACE;
            return false;
        }
        if(allowed&&gamepad_.pingPressed(input,host.window)){
            guest_.ping();
            return true;
        }
        if(guest_.remapGamepad(gamepad_,input,host.window,paused,allowed,confirm))return true;
        if(paused||!allowed)return false;
        if(input.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
            if(input.button.button==SDL_BUTTON_RIGHT)guest_.mouseMagnet(pointer_,flying_);
            else guest_.mouseTankClick(pointer_,flying_,(gamepad_.control()?1:0)|(gamepad_.shift()?2:0));
            return true;
        }
        if(input.type==SDL_EVENT_KEY_DOWN&&CarrierControls::factoryReturnKey(input.key.key)){
            guest_.send(CoopCraneInput::Kind::Home);
            return true;
        }
        if(input.type==SDL_EVENT_KEY_DOWN&&GameplayView::toggleKey(input))return true;
        // Pause, its navigation keys and the shared sidebar use the normal host UI.
        return false;
    }

    void update(TrainingSceneHost& host,double dt,bool allowed)override{
        guest_.poll();
        boosted_=false;
        if(dualMouse_){
            if(!allowed||!(SDL_GetWindowFlags(host.window)&SDL_WINDOW_INPUT_FOCUS)){
                pointer_.discard();
                guest_.selectionBox().cancel();
                boostKeyDown_=false;
                const auto kind=guest_.keyboardFlightPending()?CoopCraneInput::Kind::Analog:CoopCraneInput::Kind::Relative;
                if(flying_)guest_.send(kind,0,0);
                guest_.resetKeyboardFlight();
                flying_=false;
            }else{
                const auto now=SDL_GetTicksNS();
                const auto relative=guest_.takeRelativeFlight(pointer_,now);
                if(const auto velocity=guest_.keyboardFlight(relative.delta,now,boostKeyDown_)){
                    const auto scale=guest_.movementScale();
                    const bool moving=(*velocity)[0]||(*velocity)[1];
                    if((moving||flying_)&&guest_.send(CoopCraneInput::Kind::Analog,
                         CarrierControls::scaleMovementAxis((*velocity)[0],scale),
                         CarrierControls::scaleMovementAxis((*velocity)[1],scale)))flying_=moving;
                    boosted_=moving&&boostKeyDown_;
                }else guest_.sendRelativeFlight(relative,flying_,now);
                if(host.modernizations.activeZoom())guest_.advanceZoom(dt);
                else guest_.resetZoom();
            }
        }else if(allowed&&(SDL_GetWindowFlags(host.window)&SDL_WINDOW_INPUT_FOCUS)){
            const auto input=gamepad_.flight(std::clamp(dt/.049,0.0,1.0));
            const bool moving=input[0]||input[1];
            if(moving||flying_){
                const auto scale=guest_.movementScale();
                if(guest_.send(CoopCraneInput::Kind::Analog,CarrierControls::scaleMovementAxis(input[0],scale),
                               CarrierControls::scaleMovementAxis(input[1],scale)))flying_=moving;
            }
            boosted_=moving&&gamepad_.fast();
            if(host.modernizations.activeZoom()){
                if(const double amount=gamepad_.zoomStick(dt))guest_.zoom(amount,false);
            }else guest_.resetZoom();
            guest_.advanceZoom(dt);
        }else{
            gamepad_.resetFlight();
            guest_.selectionBox().cancel();
            if(flying_&&guest_.send(CoopCraneInput::Kind::Analog,0,0))flying_=false;
        }
        if(guest_.selectionBox().active())guest_.selectionBox().move(guest_.groupPoint());
        guest_.flushInput();
    }

    const char* mousePrompt()const override{return dualMouse_?mice_.prompt(0):"";}

    std::string hoverName()const override{
        const auto* frame=guest_.frame();
        return frame&&frame->mission.phase==CoopWorldFrame::Mission::Phase::Playing?frame->hoverName:std::string{};
    }

    bool draw(TrainingSceneHost& host,int width,int height,SDL_Texture* primary,bool split)override{
        if(!guest_.paint(width,height,host.modernizations.activeSkyboxes(),pixels_,0,host.smoothMotion,
                         host.modernizations.activeHighlight(),boosted_,split,dualMouse_?mice_.prompt(1):"")||!split||!primary)return false;
        if(!texture_||textureWidth_!=width){
            texture_.reset(SDL_CreateTexture(host.renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,width,height));
            if(!texture_||!SDL_SetTextureScaleMode(texture_.get(),SDL_SCALEMODE_NEAREST))throw std::runtime_error(SDL_GetError());
            textureWidth_=width;
        }
        if(!SDL_UpdateTexture(texture_.get(),nullptr,pixels_.data(),width*sizeof(uint32_t)))throw std::runtime_error(SDL_GetError());

        const SplitScreenLayout layout(width);
        const float h=float(height),trim=float(SplitScreenLayout::trim);
        const SDL_FRect sidebarSource{0,0,float(SplitScreenLayout::sidebarWidth),h};
        const SDL_FRect sidebar{float(layout.leftWidth),0,sidebarSource.w,h};
        const SDL_FRect left{0,0,float(layout.leftWidth),h},right{float(layout.rightView()),0,float(layout.rightWidth),h};
        const SDL_FRect leftSource{float(layout.leftSource),0,left.w,h},rightSource{float(layout.rightSource),0,right.w,h};
        const SDL_FRect border{width-trim,0,trim,h},outerLeft{0,0,trim,h},outerRight{width-trim,0,trim,h};
        if(!SDL_RenderTexture(host.renderer,primary,&leftSource,&left)||
           !SDL_RenderTexture(host.renderer,texture_.get(),&rightSource,&right)||
           !SDL_RenderTexture(host.renderer,primary,&sidebarSource,&sidebar)||
           !SDL_RenderTextureRotated(host.renderer,primary,&border,&outerLeft,0,nullptr,SDL_FLIP_HORIZONTAL)||
           !SDL_RenderTexture(host.renderer,texture_.get(),&border,&outerRight))throw std::runtime_error(SDL_GetError());
        guest_.drawSelectionBox(host.renderer,width,right.x-rightSource.x,SDL_Rect{int(right.x),8,int(right.w-trim),height-16});
        return true;
    }
};
}

bool prepareLocalCoopSession(CoopCampaignHostRequest& request,int level,std::string& error,bool preferMouse){
    int count=0;
    SDL_JoystickID* pads=SDL_GetGamepads(&count);
    if(count>=2&&pads){request.primaryPad=pads[0];request.secondaryPad=pads[1];}
    SDL_free(pads);
    const bool twoPads=request.primaryPad&&request.secondaryPad;
    request.dualMouse=false;
#ifdef _WIN32
    SDL_MouseID* mice=SDL_GetMice(&count);
    const bool twoMice=mice&&std::count_if(mice,mice+count,LocalMouseSeats::physical)>=2;
    SDL_free(mice);
    request.dualMouse=twoMice&&(preferMouse||!twoPads);
#else
    (void)preferMouse;
#endif
    if(!request.dualMouse&&!twoPads){
        error="Connect two controllers or two mice for split-screen.";
        return false;
    }
    auto link=std::make_shared<LocalCoopPackets>();
    auto host=std::make_shared<CoopLanSession>(),guest=std::make_shared<CoopLanSession>();
    if(!host->hostConnected(std::make_unique<LocalCoopPeer>(link,0),uint8_t(level),SDL_GetTicksNS()|1u,{})||
       !guest->joinConnected(std::make_unique<LocalCoopPeer>(link,1),{})){
        error="Could not start local co-op.";
        return false;
    }
    const auto receive=[](auto,const uint8_t*,size_t,uint64_t){};
    host->poll(receive);
    guest->poll(receive);
    if(host->state()!=CoopLanSession::State::Ready||guest->state()!=CoopLanSession::State::Ready){
        error="Could not connect the two local players.";
        return false;
    }
    request.established=std::move(host);
    request.localGuest=std::move(guest);
    return true;
}

std::unique_ptr<LocalCoopView> openLocalCoopView(const CoopCampaignHostRequest& request){
    return std::make_unique<LocalCampaignSecondView>(request);
}
#endif
