#pragma once
void tankStatusTests(){
 modelEffectTests();
 modelEffectMatrixTests(loadCarrierInput().sine);
 spriteEffectClockTests();
 modelEffectFadeTests();
 modelAnimationClockTests();
 cameraShakeTests();
 const auto effectTables=loadCarrierInput();std::array<uint16_t,128> effectAtan{};std::copy(effectTables.angles.begin()+256,effectTables.angles.begin()+384,effectAtan.begin());groundEffectPoseTests(effectTables.sine,effectAtan);
 projectilePayloadTests();
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};TankStatus s;
 check(s.rank==0&&s.kills==0&&s.experience==0&&!s.flags&&s.step().modelMode==-1,"Fresh wrapper has zeroed rank/status and no model write");
 for(int rank=1;rank<=5;rank++){s.kills=3;s.experience=900;check(s.promote()&&s.rank==rank&&!s.kills&&!s.experience,"Promotion resets rank progress through cap5");}
 s.kills=3;s.experience=900;check(!s.promote()&&s.rank==5&&s.kills==3&&s.experience==900,"Capped promotion preserves progress");check(!s.creditKill()&&s.kills==4&&s.rank==5,"Fourth kill at cap cannot reset progress");
 s.setRank(0);check(!s.demote(),"Rank cannot fall below zero");for(int i=0;i<3;i++)check(!s.creditKill(),"First three kills retain rank");check(s.creditKill()&&s.rank==1&&s.kills==0,"Fourth kill promotes and resets counter");check(s.demote()&&s.rank==0,"Demotion shares rank setter");
 s.setRank(2);s.kills=2;s.experience=70;s.attached(3);check(s.rank==2&&s.kills==2&&s.experience==70,"Radar attachment preserves rank progress");s.attached(1);check(!s.rank&&!s.kills&&!s.experience,"Engine attachment resets nonzero rank");s.setRank(3);s.attached(2);check(!s.rank,"Weapon attachment resets nonzero rank");s.kills=2;s.attached(1);check(s.kills==2,"Rank-zero attachment does not invoke rank setter");
 s={};check(!s.apply(9)&&!s.flags,"Factory health subtype cannot become a tank status");
 for(int subtype:{4,0,8}){s={};check(s.apply(subtype)&&s.projectileStatusMultiplier()==3,"Verified tank status changes future projectile multiplier");TankStatus::Update update;for(int tick=0;tick<400;tick++)update=s.step();check(s.flags&&update.expired==0&&s.remaining==std::array<uint16_t,3>{},"Four hundred decrements retain status on the zero boundary");update=s.step();check(!s.flags&&update.expired&&update.modelMode==0&&update.restoreComponentRate==(subtype==0)&&s.projectileStatusMultiplier()==1,"Following tick expires status and requests exact teardown");}
 s={};s.apply(4);for(int tick=0;tick<399;tick++)s.step();s.apply(4);check(s.remaining[0]==400&&s.step().modelMode==3&&s.remaining[0]==399,"Repeated delivery restarts the original400 counter");
 s={};s.apply(0);s.apply(4);s.remaining[0]=0;auto update=s.step();check(s.flags==2&&s.remaining[1]==399&&update.expired==1&&update.modelMode==0,"Later bit1 expiry overrides bit2 model write in original order");
 s.apply(8);s.flags|=0x18;update=s.step();check(s.flags==6&&!s.remaining[1]&&!s.remaining[2]&&update.expired==0&&update.modelMode==0,"Cancellation schedules teardown after ordinary status ticks");update=s.step();check(!s.flags&&update.expired==6&&update.restoreComponentRate,"Scheduled effects expire together on next tick");
 s.flags=0x10;check(s.projectileStatusMultiplier()==3&&s.step().expired==0&&s.flags==0x10,"Unrelated status bit remains live and affects projectile creation");s={};s.kills=255;check(!s.creditKill()&&s.kills==0,"Kill byte wraps deterministically");
 const int factors[]={65536,68812,72089,75366,78643,85196};for(int rank=0;rank<=5;rank++){s={};s.setRank(uint8_t(rank));check(s.projectileFactor()==factors[rank],"Projectile creation retains exact initialized rank coefficient");s.flags=0x10;check(s.projectileFactor()==factors[rank]*3,"Any original status byte triples the rank coefficient");}s.setRank(6);bool rejected=false;try{s.projectileFactor();}catch(const std::exception&){rejected=true;}check(rejected,"Unsupported rank cannot index past the original table");
 s={};s.setRank(2);s.kills=1;s.experience=91;check(!s.creditFriendlyKill()&&s.rank==2&&s.kills==0&&s.experience==91,"Friendly loss first decrements kill progress without resetting experience");check(s.creditFriendlyKill()&&s.rank==1&&s.kills==3&&s.experience==0,"Friendly loss at zero demotes and restores three-kill progress");s={};s.experience=91;check(!s.creditFriendlyKill()&&s.rank==0&&s.kills==0&&s.experience==91,"Rank-zero friendly loss has no invented negative rank or progress");
 std::cout<<checks<<" shared tank rank and temporary-status checks passed\n";
}
void healthDamageTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};const auto data=loadHealth();
 check(data.models[657].maximum==10&&data.models[942].maximum==10240,"Shared constructor data retains original low and high health values instead of a universal default");
 check(data.models[575].kind==1&&data.models[593].kind==0,"Boulder and sheep retain distinct original damage classes");
 for(int model:{0,8,60,575,593}){const auto h=initializeHealth(data,model);check(h.known&&h.value==1024&&h.maximum==1024&&h.armor==0,"Current source constructors initialize recovered model health");}
 check(initializeComponentHealth(data,0,0,0,false).value==1024,"Same-era component constructor keeps full model health");auto foreign=initializeComponentHealth(data,0,1,0,false);check(foreign.value==512&&foreign.maximum==1024,"Cross-era initialization halves current health without halving model maximum");check(initializeComponentHealth(data,0,5,0,false).value==512,"Era-five compatibility does not bypass the original constructor health comparison");check(initializeComponentHealth(data,0,1,0,true).value==1024,"Original alternate-mode byte bypasses the era penalty");auto odd=data;odd.models[0].maximum=1025;check(initializeComponentHealth(odd,0,1,0,false).value==512,"Positive odd constructor health truncates under the original right shift");
 for(const auto eras:{std::array<int,2>{-1,0},{6,0},{0,5}}){bool rejected=false;try{initializeComponentHealth(data,0,eras[0],eras[1],false);}catch(const std::exception&){rejected=true;}check(rejected,"Unknown health context is rejected instead of guessed");}HealthTotals unknown;unknown.include(PartHealth{});check(!unknown.known&&unknown.members==1,"An uninitialized component cannot fabricate a known assembly health value");
 auto h=initializeHealth(data,575);DamagePacket packet{};packet[0]=100;check(applyHealthDamage(h,0,false,packet)==150&&h.value==874,"Original impact damage uses class-one factor1.5");h.value=150;applyHealthDamage(h,0,false,packet);check(h.value==0,"Zero health is not the original strictly negative destruction threshold");packet[0]=1;applyHealthDamage(h,0,false,packet);check(h.value==-1,"Fractional damage truncates before crossing the negative threshold");
 h=initializeHealth(data,575);h.armor=32768;packet[0]=100;check(applyHealthDamage(h,0,false,packet)==100&&h.value==924,"Armor subtracts from the per-channel multiplier");h.armor=65536;packet={};packet[2]=100;check(applyHealthDamage(h,0,false,packet)==0&&h.value==924,"Armor clamps a negative multiplier to zero");
 h=initializeHealth(data,575);packet={};packet[0]=100;check(applyHealthDamage(h,0x840000,false,packet)==0&&h.value==1024&&packet[0]==100,"Immunity precedes packet mutation");check(applyHealthDamage(h,0x800000,false,packet)==600&&packet[0]==400,"Damage vulnerability mutates the reused signed packet");auto next=initializeHealth(data,575);check(applyHealthDamage(next,0,false,packet)==600,"Subsequent recipients see the original shared-packet mutation");
 h=initializeHealth(data,575);packet={};packet[0]=10;packet[1]=20;check(applyHealthDamage(h,0,true,packet)==0&&h.value==1024&&h.temporary==-30,"Component state-two damage diverts into its private counter");
 packet={};packet[0]=-100;check(applyHealthDamage(h,0,false,packet)==0&&h.value==1024,"Negative damage cannot heal an ordinary body");h.kind=6;packet={};packet[0]=100;check(applyHealthDamage(h,0,false,packet)==0,"Special armor class ignores ordinary channels");packet[6]=100;check(applyHealthDamage(h,0,false,packet)==100,"Seventh channel retains its distinct original class response");
 check(healthShort(65535)==-1&&healthShort(65536)==0&&healthShort(-32769)==32767,"Signed health and packet words wrap deterministically");
 const auto file=std::string(SDL_GetBasePath())+"world-assets/shared-health.bin";std::ifstream f(file,std::ios::binary);const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
 for(int mode=0;mode<6;mode++){auto bad=bytes;if(mode==0)bad.pop_back();if(mode==1)bad[4]=2;if(mode==2)bad[8]=0;if(mode==3)std::fill_n(bad.begin()+12,4,0);if(mode==4)std::fill_n(bad.begin()+16,4,255);if(mode==5)bad[20]=7;bool rejected=false;try{decodeHealth(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed health packages are rejected");}
 std::cout<<checks<<" shared original health and damage checks passed\n";
}
void motionModeTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};ContactMotionMode mode;
 check(!mode.freeKnown(),"Missing original18e is unknown rather than inferred from visibility");mode.request(0,true);check(mode.freeKnown()&&mode.isFree(),"484fa0 enables free motion on an ordinary body");mode.request(0,false);check(mode.freeKnown()&&!mode.isFree(),"484fa0 explicitly clears ordinary free motion");
 mode.bits=0xa5a4;mode.known=0x22;mode.request(0,true);check(mode.bits==0xa5a5&&mode.known==0x23,"Free motion preserves unrelated state and known bits");mode.request(0x80000,false);check(mode.isFree(),"Persistent-free flag80000 suppresses a clear request");mode.request(0x100000,true);check(!mode.isFree(),"Flag100000 blocks activation through the helper's clear branch");mode.request(0x180000,true);check(!mode.isFree(),"Both suppression flags preserve the prior inactive mode");mode.request(0,true);mode.request(0x180000,true);check(mode.isFree(),"Both suppression flags also preserve an existing active mode");
 mode={};mode.request(0x80000,false);check(!mode.freeKnown(),"A suppressed clear cannot fabricate an unknown prior bit");mode.request(0x180000,true);check(!mode.freeKnown(),"A suppressed enable-and-clear leaves unknown state unresolved");mode.request(0x100000,true);check(mode.freeKnown()&&!mode.isFree(),"An actual blocked-activation clear establishes the inactive bit");
 std::cout<<checks<<" shared original motion-mode checks passed\n";
}
void componentAttractionTests(ContactPhysics& p,Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=p.c;const auto world=p.world;const auto pieces=c.pieces;const auto policy=c.allowStack;const bool enabled=p.componentAttraction;
 auto reset=[&](){crane.physics=nullptr;crane.training.reset();crane.reset();c.pieces=pieces;p.world=world;p.reset();p.componentAttraction=true;c.allowStack={};p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);for(int id=0;id<7;id++)c.remove(id);crane.physics=&p;};
 auto add=[&](int id,double x,double z,double y){auto& part=c.pieces[id];part.active=true;part.group=id;part.x=int(std::floor(x));part.z=int(std::floor(z));part.offsetX=x-part.x;part.offsetZ=z-part.z;part.y=y;part.state=0;part.assemblyLockTicks=0;part.era=0;part.airborne=false;c.stacks[id]={id};};
 auto pair=[&](double dx=1.5,double dz=0){reset();add(0,22,22,-p.world.parts[0].bounds[2]/65536.0);const double top=p.position(0).y+p.world.parts[0].bounds[3]/65536.0;add(1,22-dx,22-dz,top-p.world.parts[1].bounds[2]/65536.0+3);p.launch(1);};
 auto tick=[&](){c.stepComponentState([&](int id){p.attractComponent(id,crane.held);});p.step();};
 check(ContactPhysics::componentDistance({1,0,0})==65536&&ContactPhysics::componentDistance({0,2,0})==131072,"Recovered component distance uses all three axes and fixed square-root scale");
 pair();const int soloMasks[4]={0,1,2,0},stackMasks[4]={0,2,6,6};
 for(int upper=0;upper<4;upper++)for(int lower=0;lower<4;lower++){c.pieces[1].kind=upper;c.pieces[0].kind=lower;check((c.attractionTarget(1,0)>=0)==bool(soloMasks[upper]&(1<<lower)),"Original independent attraction kind compatibility");}
 add(3,22,22,4);c.stacks[3].clear();c.pieces[3].group=0;c.stacks[0].push_back(3);
 for(int upper=0;upper<4;upper++)for(int lower=0;lower<4;lower++){c.pieces[1].kind=upper;c.pieces[3].kind=lower;check((c.attractionTarget(1,0)==3)==bool(stackMasks[upper]&(1<<lower)),"Original wrapper attraction resolves its last member");}
 pair();c.pieces[1].era=5;check(p.attractComponent(1)<0,"Contact-era wildcard does not widen original attraction eligibility");c.pieces[1].era=0;
 c.allowStack=[](int,int){return false;};check(p.attractComponent(1)<0,"Source ownership/unsupported-target policy also gates attraction");c.allowStack={};p.protectedParts[0]=1;check(p.attractComponent(1)<0,"Protected lower body cannot attract a part");p.protectedParts[0]=0;
 c.pieces[1].state=8;check(p.attractComponent(1)<0,"Active magnet seeking suppresses assembly attraction");c.pieces[1].state=0;check(p.attractComponent(1,1)<0,"Held part cannot independently attract");c.pieces[1].entityType=9;check(p.attractComponent(1)<0,"Resources are excluded from component-private attraction");c.pieces[1].entityType=0;
 p.states[1].grounded=true;check(p.attractComponent(1)<0,"Grounded component is not pulled into ground-level assembly");p.states[1].grounded=false;c.pieces[1].airborne=false;check(p.attractComponent(1)<0,"Airborne eligibility comes from simulation state");
 pair(2,0);check(p.attractComponent(1)<0,"Axis-aligned two-unit attraction radius is strict");pair(1.5,1.5);check(p.attractComponent(1)==0,"Same-sign diagonal uses recovered three-unit threshold");pair(1.5,-1.5);check(p.attractComponent(1)<0,"Opposite-sign diagonal retains original two-unit threshold");
 pair();check(p.attractComponent(1,0)<0,"A carried lower component cannot attract an independent part");
 pair();p.translate(1,{0,-4,0});check(p.attractComponent(1)<0,"A lower part cannot seek upward into a higher target");
 pair();const auto before=p.position(1);check(p.attractComponent(1)==0&&(p.position(1)-before).length()==0,"Attraction chooses a lower target without translating or parenting");check(p.states[1].velocity.x==.75&&p.states[1].velocity.y==-1.5,"Original component attraction assigns half the XYZ delta");
 add(3,before.x+1,before.z,before.y+p.world.parts[1].bounds[2]/65536.0-p.world.parts[3].bounds[3]/65536.0-.25);c.pieces[3].kind=0;check(p.attractComponent(1)==3,"Nearest compatible target is ranked by full three-dimensional separation");
 pair();c.pieces[1].state=1;c.pieces[1].assemblyLockTicks=0;c.stepComponentState([&](int id){p.attractComponent(id);});check(p.states[1].attracted&&(c.pieces[1].state&1),"Zero lock timer allows the original attraction query without clearing contact lock");pair();
 p.translate(1,{1.0/65536,0,0});p.attractComponent(1);check(p.states[1].velocity.x==49151/65536.0,"Positive odd fixed delta truncates when halved");pair(-1.5,0);p.translate(1,{-1.0/65536,0,0});p.attractComponent(1);check(p.states[1].velocity.x==-49151/65536.0,"Negative odd fixed delta truncates toward zero rather than shifting");
 pair();c.pieces[1].state=1;c.pieces[1].assemblyLockTicks=1;c.stepComponentState([&](int id){p.attractComponent(id);});check(!p.states[1].attracted&&c.pieces[1].state==0,"Lock-expiry tick does not also perform attraction");c.stepComponentState([&](int id){p.attractComponent(id);});check(p.states[1].attracted,"Attraction resumes on the entity tick following lock expiry");
 pair();for(int i=0;i<100&&c.pieces[1].group!=0;i++)tick();check(c.stacks[0]==std::vector<int>({0,1}),"Airborne offset engine approaches and contact-assembles through shared physics");check(!p.states[1].moving&&!c.pieces[1].airborne,"Successful attachment retires independent motion");
 pair();c.pieces[1].state=8;crane.magnetControl=true;crane.held=1;crane.attached=false;crane.cancelMagnetSeek();check(!(c.pieces[1].state&8)&&crane.held<0,"Original candidate cancellation clears only the seeking state");
 c.pieces[1].state=0x3b;crane.held=1;crane.attached=true;check(crane.release(false)&&c.pieces[1].state==0x33,"Physical drop clears seeking bit while preserving lock and unrelated state");
 pair(2.25,1);const double wallX=(p.box(1).center.x+p.box(1).half.x+p.box(0).center.x-p.box(0).half.x)/2;ContactObstacle wall{3,-1,{int(wallX*65536),5*65536,22*65536},0,{-1,1,-5*65536,5*65536,-4*65536,4*65536},4,65536};p.world.obstacles={wall};
 check(p.attractComponent(1)==0,"Thin-wall case starts with a real compatible attraction target");for(int i=0;i<40;i++){tick();check(c.pieces[1].group==1&&p.position(1).x<wallX,"Continuous shared contact prevents thin-wall assembly tunneling");}
 reset();add(3,22.25,21,-p.world.parts[3].bounds[2]/65536.0);add(0,21.125,20.5,3.5);add(1,20,20,6);p.launch(1);
 check(p.attractComponent(1,0)==3,"Attraction can seek a supported lower part past an unrelated carried body");for(int i=0;i<20;i++){c.stepComponentState([&](int id){p.attractComponent(id,0);});p.step(0);}
 check(p.contacts>0&&c.stacks[0]==std::vector<int>{0}&&c.pieces[1].group!=0&&p.states[0].velocity.length()==0,"Carried-body contact cannot steal assembly parenting or wake an independently held child");
 p.world.obstacles.clear();pair();p.componentAttraction=false;check(p.attractComponent(1)<0,"Legacy Training adapter does not silently enable new source entity behavior");
 crane.physics=nullptr;p.world=world;crane.training.reset();crane.reset();c.pieces=pieces;c.allowStack=policy;p.reset();p.componentAttraction=enabled;crane.physics=&p;std::cout<<checks<<" shared airborne component attraction/state checks passed\n";
}
void magnetContactTests(ContactPhysics& p,Crane& crane,BirdMagnet& bird){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=p.c;const auto original=p.world;const auto eligible=crane.eligible;
 {
  const auto saved=c.pieces;auto& part=c.pieces[1];part.state=0x39;part.assemblyLockTicks=12;
  for(int tick=0;tick<11;tick++)c.stepComponentState();check((part.state&1)&&part.assemblyLockTicks==1,"Original dismantle lock lasts eleven complete entity ticks");c.stepComponentState();check(part.state==0x38&&!part.assemblyLockTicks,"Twelfth tick clears only the assembly-lock bit");
  part.state|=1;part.assemblyLockTicks=255;for(int tick=0;tick<20;tick++)c.stepComponentState();check(part.assemblyLockTicks==255&&(part.state&1),"255 lock timer remains permanent");
  part.assemblyLockTicks=0;c.stepComponentState();check(part.state&1,"Zero countdown is not an instruction to unlock serialized state");part.assemblyLockTicks=4;part.active=false;c.stepComponentState();check(part.assemblyLockTicks==4,"Removed component does not advance entity state");
  part.active=true;part.entityType=9;c.stepComponentState();check(part.assemblyLockTicks==4,"Resource private state is not interpreted as component lock state");c.pieces=saved;
 }
 auto reset=[&](){crane.physics=nullptr;crane.training.reset();crane.reset();p.world=original;p.reset();p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);for(int id=0;id<7;id++)c.remove(id);crane.physics=&p;crane.eligible={};crane.tutorial=false;crane.x=crane.z=20.5;crane.y=7;crane.visible=true;};
 auto add=[&](int id,double x,double z,double y){auto& part=c.pieces[id];part.active=true;part.group=id;part.x=int(std::floor(x));part.z=int(std::floor(z));part.offsetX=x-part.x;part.offsetZ=z-part.z;part.y=y;part.airborne=true;c.stacks[id]={id};};
 reset();check(crane.queueMagnet()&&!crane.magnetArmed&&crane.pendingMagnet,"Original magnet request waits for entity phase");check(crane.queueMagnet(),"Repeated request occupies the same pending flag");crane.step();check(crane.magnetArmed&&crane.held<0&&crane.magnetEnabled(),"Empty magnet arms once and remains active without a pixel target");
 auto visual=bird;Scenery scene;visual.install(scene);visual.step();check(visual.magnetOn&&visual.magnetFrame==0,"Existing magnet transform starts when armed empty");visual.step();check(visual.magnetFrame==1,"Armed empty magnet advances the existing transform sequence");
 crane.queueMagnet();crane.prepareMagnet();check(!crane.magnetArmed&&crane.held<0,"Empty magnet can be switched off");
 for(int yaw:{0,512,1024,2048}){crane.yaw=yaw;const auto seek=crane.magnetSeekPoint();check(seek.x==crane.x&&seek.z==crane.z&&seek.y==crane.y-50176/65536.0,"Original composed columnY points below the magnet at every carrier heading");}
 reset();add(1,21,20.5,3);add(2,19.5,20.5,3);add(3,20.5,20.5,7);add(4,22.5,20.5,3);check(crane.nearestMagnetPart()==1,"Candidate selection ranks horizontal distance and rejects equal-height parts");p.protectedParts[1]=true;check(crane.nearestMagnetPart()==2,"Protected nearer component cannot steal selection");crane.eligible=[](int id){return id!=2;};check(crane.nearestMagnetPart()<0,"Ownership/eligibility restrictions and strict two-unit radius are preserved");p.protectedParts[1]=false;crane.eligible={};add(1,21.5,20.5,3);check(crane.nearestMagnetPart()==1,"Equal-distance candidates preserve source registry order");
 for(int id=0;id<7;id++){
  reset();add(id,20.5,20.5,3);const int sourceYaw=c.pieces[id].yaw;const auto root=ContactVector{crane.x,crane.y,crane.z};crane.queueMagnet();crane.prepareMagnet();
  check(crane.held==id&&!crane.attached&&(ContactVector{crane.x,crane.y,crane.z}-root).length()==0,"Magnet selects original component without moving the carrier to it");
  for(int tick=0;tick<80&&!crane.attached;tick++)crane.step();if(!crane.attached){const auto pos=p.position(id);throw std::runtime_error("Magnet capture failed for component "+std::to_string(id)+" at "+std::to_string(pos.x)+","+std::to_string(pos.y)+","+std::to_string(pos.z));}check(crane.attached&&crane.loadFrame,"Every component captures by actual magnet contact through shared seeking");
  check(crane.rigMass==crane.art.mass+p.world.parts[id].mass&&c.pieces[id].yaw==sourceYaw&&std::abs(p.position(id).x-crane.x)<1.0/65536,"Contact capture preserves source yaw and initializes one parent/combined mass");
  check(crane.tryPhysicalPose({crane.x+.25,crane.y,crane.z},crane.yaw)&&std::abs(p.position(id).x-crane.x)<1.0/65536,"Contact-captured load uses the same swept physical carry path");
  const auto position=p.position(id),velocity=crane.motion.velocity;crane.queueMagnet();crane.prepareMagnet();
  check(!crane.attached&&crane.held<0&&!crane.magnetArmed&&crane.rigMass==crane.art.mass&&std::abs(p.position(id).y-position.y+.25)<1.0/65536,"Switch-off releases attached load at original offset without a pointer target");
  check((p.states[c.pieces[id].group].velocity-velocity).length()==0,"Magnet release inherits resolved parent velocity");
 }
 reset();add(1,20.5,20.5,3);add(2,30,30,3);p.launch(2,{.125,.25,.375});const auto unrelated=p.states[2].velocity;crane.queueMagnet();crane.prepareMagnet();crane.step();const auto before=p.position(1);crane.queueMagnet();const auto other=p.states[2].velocity;crane.prepareMagnet();check(crane.held<0&&!crane.magnetArmed&&(p.position(1)-before).length()==0&&p.states[1].velocity.length()==0,"Switch-off cancels seeking without the attached release offset or position reset");check((p.states[2].velocity-other).length()==0&&unrelated.length()>0,"Seeking cancellation does not reset unrelated physics");
 reset();add(1,20.5,20.5,3);crane.queueMagnet();crane.prepareMagnet();crane.eligible=[](int){return false;};crane.prepareMagnet();check(crane.held<0&&crane.magnetArmed,"Invalidated candidate is cleared while magnet remains armed");
 reset();add(1,20.5,20.5,3);ContactObstacle ceiling{};ceiling.kind=3;ceiling.gate=-1;ceiling.mass=65536;ceiling.flags=4;ceiling.position={int(20.5*65536),5*65536,int(20.5*65536)};ceiling.bounds={-3*65536,3*65536,-8192,8192,-3*65536,3*65536};p.world.obstacles={ceiling};crane.queueMagnet();for(int tick=0;tick<30;tick++)crane.step();check(!crane.attached&&p.contacts>0&&p.position(1).y<5,"An intervening solid blocks contact capture rather than being skipped");p.world.obstacles.clear();for(int tick=0;tick<80&&!crane.attached;tick++)crane.step();check(crane.attached,"Seeking resumes and contact-captures after the obstruction clears");
 reset();crane.queueMagnet();crane.reset();check(!crane.magnetControl&&!crane.magnetArmed&&!crane.pendingMagnet,"Reset/menu re-entry clears magnet mode and pending requests");
 crane.physics=nullptr;p.world=original;crane.training.reset();crane.reset();p.reset();crane.eligible=eligible;std::cout<<checks<<" shared armed-magnet contact/lifecycle checks passed\n";
}
void carrierInputTests(Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};
 const auto tables=loadCarrierInput();check(tables.ready&&tables.angles[0]==0&&tables.angles[127]==1023&&tables.angles[128]==1023,"Original input tables decode with distinct sine/cosine and inverse-angle layouts");
 CarrierInputFilter filter;int horizontal=0,vertical=0;
 check(!filter.step({},65536,0,0,horizontal,vertical),"Unknown input tables cannot fabricate control math");
 for(const auto axis:{std::array<int,2>{65536,0},{-65536,0},{0,65536},{0,-65536},{65536,65536},{-65536,65536},{65536,-65536},{-65536,-65536}}){
  filter={};check(filter.step(tables,axis[0],axis[1],0,horizontal,vertical),"Normal source filter supports eight input directions");
  check((axis[0]==0||int64_t(horizontal)*axis[0]>0)&&(axis[1]==0||int64_t(vertical)*axis[1]>0),"Original lookup quadrant preserves mouse direction");
  CarrierMotion first;check(first.queueViewVector(horizontal,vertical),"Filtered view output enters the shared packet producer");const auto x=first.pendingX,z=first.pendingZ;
  check(filter.speed==0&&filter.previousX==0&&filter.previousY==0&&filter.heading==4096,"Normal input does not invent retained speed or coasting");
  check(filter.step(tables,axis[0],axis[1],0,horizontal,vertical),"Repeated diagonal/cardinal input remains in the valid source lookup domain");CarrierMotion repeated;check(repeated.queueViewVector(horizontal,vertical)&&repeated.pendingX==x&&repeated.pendingZ==z,"Repeated normal sample retains exact source packet rounding");
  check(filter.step(tables,0,0,0,horizontal,vertical)&&horizontal==0&&vertical==0,"Normal no-input sample stops without residual cursor drift");
 }
 filter={};check(filter.step(tables,65536,0,0,horizontal,vertical)&&horizontal==tables.sine[1024]&&vertical==0,"Horizontal input uses exact original sine/cosine coefficients");
 filter.speed=4*65536;filter.heading=0;check(filter.step(tables,0,0,0,horizontal,vertical)&&horizontal==tables.sine[1024]*4&&vertical==0&&filter.speed==157284,"Inherited speed mode decays by the recovered fixed float constant");
 filter={};filter.speed=65536;filter.heading=4096;check(filter.step(tables,0,0,512,horizontal,vertical)&&filter.speed==0&&filter.heading==4096,"Inherited stop uses body-relative fallback heading and original sleep threshold");
 filter={};filter.previousX=filter.previousY=10*65536;const auto unchanged=filter;check(!filter.step(tables,65536,65536,0,horizontal,vertical)&&filter.previousX==unchanged.previousX&&filter.previousY==unchanged.previousY,"Unrecovered out-of-domain inverse lookup fails without partial state mutation");
 filter={};check(!filter.step(tables,INT32_MAX,INT32_MAX,0,horizontal,vertical)&&filter.speed==0,"Unsupported fixed arithmetic cannot overflow the input state");
 check(CarrierMotion::relativeAxis(0)==0&&CarrierMotion::relativeAxis(7)==0&&CarrierMotion::relativeAxis(8)==65536,"Original descriptor gain8 retains the six-bit positive threshold");
 check(CarrierMotion::relativeAxis(-1)==-65536&&CarrierMotion::relativeAxis(-8)==-65536&&CarrierMotion::relativeAxis(-9)==-131072,"Original negative descriptor masking rounds down rather than toward zero");
 check(CarrierMotion::relativeAxis(INT16_MIN)==-268435456&&CarrierMotion::relativeAxis(INT16_MAX)==268369920,"Signed descriptor limits use defined intermediate arithmetic");
 for(const auto& input:{std::array<int,4>{65536,0,2,-2},{0,65536,2,2},{-65536,0,-2,2},{0,-65536,-2,-2},{65536,65536,4,0},{-65536,65536,0,4},{65536,-65536,0,-4},{-65536,-65536,-4,0}}){
  CarrierMotion motion;check(motion.queueViewVector(input[0],input[1])&&motion.pending&&motion.pendingX==input[2]&&motion.pendingZ==input[3],"Filtered view vectors produce signed original sum/difference packets in all eight directions");
  motion.tick();check(motion.velocity.x==input[2]/32.0&&motion.velocity.z==input[3]/32.0,"Original packet uses the actual shared command consumer");
 }
 CarrierMotion motion;check(!motion.queueViewVector(0,0)&&!motion.pending,"Zero view vector emits no movement request");motion.queue(16,16);check(motion.queueViewVector(1,0)&&motion.pendingX==0&&motion.pendingZ==0,"A nonzero shifted vector may quantize to a zero packet and supersede an older request");motion.tick();check(motion.velocity.length()==0,"Quantized zero packet does not preserve stale motion");
 check(motion.queueViewVector(-32895,0)&&motion.pendingX==-1&&motion.pendingZ==1,"World-axis shift rounds down before packet division truncates toward zero");const auto previous=motion;check(!motion.queueViewVector(INT32_MAX,INT32_MAX)&&motion.pendingX==previous.pendingX&&motion.pendingZ==previous.pendingZ,"Unsupported intermediate overflow cannot corrupt an already queued command");
 crane.tutorial=false;check(crane.queueClick(100,200)&&crane.pendingClick&&crane.held<0,"Pickup request does not mutate a component in the input phase");check(crane.queueClick(110,220)&&crane.clickX==110&&crane.clickY==220,"One pending request retains the latest targeting-adapter position");check(!crane.queueClick(std::numeric_limits<double>::infinity(),0)&&crane.clickX==110,"Invalid pointer input cannot replace a pending request");
 crane.reset();check(!crane.pendingClick&&!crane.consumeClick(),"Reset/re-entry discards pending interactions");crane.tutorial=true;crane.training.control=false;check(!crane.queueClick(100,200)&&!crane.pendingClick,"Tutorial lock cannot queue a deferred pickup");crane.tutorial=false;
 std::cout<<checks<<" shared carrier input-stage checks passed\n";
}
void carrierContactTests(ContactPhysics& p,Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=p.c;const auto original=p.world;const auto policy=p.integrateGroup;
 auto reset=[&](){crane.physics=nullptr;crane.training.reset();crane.reset();p.world=original;p.reset();p.integrateGroup={};p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);for(int id=0;id<7;id++)c.remove(id);crane.physics=&p;crane.x=crane.z=20.5;crane.y=504480/65536.0;crane.target.valid=true;};
 ContactObstacle wall{};wall.kind=3;wall.gate=-1;wall.flags=4;wall.mass=65536;wall.position={22*65536,8*65536,int(20.5*65536)};wall.bounds={-1024,1024,-4*65536,4*65536,-2*65536,2*65536};
 auto hitWall=[&](){wall.position[0]=22*65536;p.world.obstacles={wall};for(int tick=0;tick<12&&!crane.motion.contacted;tick++){crane.motion.queue(16,0);crane.stepPhysical(3072);}check(crane.motion.contacted,"Shared root update reports original contact20 after hitting a wall");};
 reset();crane.motion.queue(16,-8);check(crane.stepPhysical(3072)&&crane.x==21&&crane.z==20.25&&crane.y==504480/65536.0&&!crane.motion.contacted,"Command packet advances physical root with original units and steady height");crane.stepPhysical(3072);check(crane.motion.velocity.length()==0&&crane.x==21,"Ordinary no-command update stops the free carrier");
 reset();p.world.cells[21*p.world.dimension+20].base=1;crane.motion.queue(32,0);crane.stepPhysical(3072);check(crane.x==21.5&&crane.y==504480/65536.0,"49be40 height follows the prior composed root coordinates");crane.stepPhysical(3072);check(crane.y==(504480+0x3144)/65536.0,"Following update adopts source terrain height without a new movement command");
 reset();hitWall();check(!contactOverlap(crane.rigBox(),p.box(wall))&&crane.motion.velocity.x<0&&crane.motion.velocity.x>-.5,"Swept first contact stops clear and uses shared anchored impulse");
 const auto sweep=crane.physicalSweep({crane.x+1,crane.y,crane.z},0);check(sweep.hit&&sweep.obstacle==&p.world.obstacles[0]&&sweep.targetMass==wall.mass&&sweep.group==-1,"Swept hit retains original collider identity and unscaled source mass");
 CarrierMotion expected;expected.velocity=crane.motion.velocity;expected.command(8*256,0,true);const auto before=crane.x;crane.motion.queue(8,0);crane.stepPhysical(3072);check(crane.x<before&&crane.motion.velocity.x==expected.velocity.x&&!crane.motion.contacted,"Next command adds to collision response rather than overwriting rebound");crane.stepPhysical(3072);check(crane.motion.velocity.length()==0,"Clear contact phase restores ordinary idle stop");crane.motion.queue(-16,0);check(crane.stepPhysical(3072)&&!crane.motion.contacted,"A subsequent clear movement remains available after collision");
 reset();hitWall();const double impactVelocity=crane.motion.velocity.x,impactX=crane.x;crane.stepPhysical(3072);check(crane.x<impactX&&crane.motion.velocity.x==impactVelocity&&!crane.motion.contacted,"No-command contact phase retains response for one free update");crane.stepPhysical(3072);check(crane.motion.velocity.length()==0,"Contact marker clears rather than preserving momentum indefinitely");
 auto addPart=[&](int id,double gap){auto& part=c.pieces[id];part.active=true;part.group=id;part.x=20;part.z=20;part.offsetX=part.offsetZ=.5;part.y=7;c.stacks[id]={id};const auto a=crane.rigBox(),b=p.box(id);p.translate(id,{a.center.x+a.half.x+b.half.x+gap-b.center.x,a.center.y-b.center.y,a.center.z-b.center.z});p.states[id]={};};
 reset();addPart(2,.125);const auto partPosition=p.position(2);crane.motion.queue(16,0);crane.stepPhysical(3072);check(crane.motion.contacted&&p.states[2].moving&&p.states[2].velocity.x>0,"Carrier collision transfers momentum into an eligible loose part");check((p.position(2)-partPosition).length()==0&&!contactOverlap(crane.rigBox(),p.box(2)),"Impulse wakes target without teleporting it or overlapping carrier");
 reset();addPart(2,.125);p.integrateGroup=[](int group){return group!=2;};crane.motion.queue(16,0);crane.stepPhysical(3072);check(crane.motion.contacted&&crane.motion.velocity.x<0&&!p.states[2].moving&&p.states[2].velocity.length()==0,"Unsupported anchored group retains ownership/simulation restrictions during root impulse");
 auto shallowWall=[&](){const auto body=crane.rigBox();wall.position[0]=int((body.center.x+body.half.x+1/64.0-1/16.0)*65536);p.world.obstacles={wall};};
 reset();shallowWall();const auto origin=ContactVector{crane.x,crane.y,crane.z};crane.motion.queue(16,0);check(!crane.stepPhysical(3072)&&crane.motion.contacted&&(ContactVector{crane.x,crane.y,crane.z}-origin).length()==0&&crane.motion.velocity.x<0,"Initial inward command stays blocked but receives the ordinary contact response");
 check(crane.stepPhysical(3072)&&crane.x<origin.x&&!contactOverlap(crane.rigBox(),p.box(wall)),"Following contact phase recovers from penetration by swept response velocity");
 reset();shallowWall();const double overlap=contactSeparation(crane.rigBox(),p.box(wall)).distance,startX=crane.x;crane.motion.queue(-1,0);check(crane.stepPhysical(3072)&&crane.x==startX-1/32.0&&contactOverlap(crane.rigBox(),p.box(wall))&&contactSeparation(crane.rigBox(),p.box(wall)).distance<overlap,"Small outward command reduces penetration without teleporting to a clear pose");
 for(int tick=0;tick<4&&contactOverlap(crane.rigBox(),p.box(wall));tick++)crane.stepPhysical(3072);
 check(!contactOverlap(crane.rigBox(),p.box(wall)),"Incremental contact-phase motion finishes initial-overlap recovery");crane.stepPhysical(3072);crane.motion.queue(-8,0);check(crane.stepPhysical(3072),"Recovered carrier accepts a subsequent command");
 reset();shallowWall();auto second=wall;const auto root=crane.rigBox();second.position[0]=int((root.center.x-root.half.x-1/64.0-.125)*65536);p.world.obstacles.push_back(second);crane.motion.queue(-64,0);check(crane.stepPhysical(3072)&&crane.motion.contacted&&crane.motion.velocity.x>0&&!contactOverlap(crane.rigBox(),p.box(second)),"Separating travel still sweeps and responds to a new obstacle along the escape path");
 reset();shallowWall();second=wall;second.position[0]=int((crane.rigBox().center.x-crane.rigBox().half.x-1/64.0+1/16.0)*65536);p.world.obstacles.push_back(second);const double trapped=crane.x;crane.motion.queue(-16,0);check(!crane.stepPhysical(3072)&&crane.x==trapped,"Conflicting initial contacts remain blocked instead of passing through a second solid");
 reset();const auto body=crane.rigBox();crane.x+=.125-(body.center.x-body.half.x);crane.motion.queue(-16,0);crane.stepPhysical(3072);check(crane.motion.contacted&&crane.motion.velocity.x==0&&crane.rigBox().center.x-crane.rigBox().half.x>=0,"World boundary response clips inward velocity and preserves full body limits");
 for(int id=0;id<7;id++){
  reset();auto& part=c.pieces[id];part.active=true;part.group=id;part.x=20;part.z=20;part.offsetX=part.offsetZ=.5;part.y=3;c.stacks[id]={id};check(crane.grab(id),"Loaded root contact uses ordinary eligible pickup");for(int tick=0;tick<30;tick++)crane.step();check(crane.attached&&crane.loadFrame,"Loaded root fixture captures through actual shared contact lifecycle");crane.stepPhysical(3072);hitWall();const double expected=-contactImpulse(crane.rigMass,-32768,wall.mass*256,0,53083)[0]/65536.0;check(crane.motion.velocity.x==expected&&std::abs(p.position(id).x-crane.x)<1.0/65536&&!contactOverlap(p.box(id),p.box(wall)),"Loaded collision uses combined source mass and preserves parented child clearance");
  shallowWall();const double previous=crane.x;check(crane.stepPhysical(3072)&&crane.x<previous&&!contactOverlap(crane.rigBox(),p.box(wall)),"Each carried component can recover from a new shallow contact without detachment");
  check(crane.attached&&std::abs(p.position(id).x-crane.x)<1.0/65536&&std::abs(p.position(id).y-crane.y-crane.loadLocalY)<1.0/65536,"Recovery advances parent and actual child together");
  const auto releasedVelocity=crane.motion.velocity;check(crane.release()&&(p.states[id].velocity-releasedVelocity).length()==0,"Dropped load inherits resolved root collision velocity");
 }
 for(int side:{-1,1}){
  reset();auto& load=c.pieces[1];load.active=true;load.group=1;load.x=load.z=20;load.offsetX=load.offsetZ=.5;load.y=3;c.stacks[1]={1};check(crane.grab(1),"Parent response starts with shared crane pickup");for(int tick=0;tick<30;tick++)crane.step();check(crane.attached&&crane.loadFrame,"Parent response uses an actual captured child");crane.motion.commanded=true;
  auto& incoming=c.pieces[2];const int type=incoming.entityType;incoming.entityType=9;incoming.active=true;incoming.group=2;incoming.x=incoming.z=20;incoming.offsetX=incoming.offsetZ=.5;incoming.y=5;c.stacks[2]={2};const auto heldBox=p.box(1),incomingBox=p.box(2);p.translate(2,{heldBox.center.x+side*(heldBox.half.x+incomingBox.half.x+.05)-incomingBox.center.x,heldBox.center.y-incomingBox.center.y,heldBox.center.z-incomingBox.center.z});const bool resources=p.resourceDynamics;p.resourceDynamics=true;p.launch(2,{-side*.75,0,0});const auto heldPose=p.position(1);
  const auto v=p.forces(p.states[2].velocity,false,true);const auto momentum=v*double(p.mass(2));crane.step();
  check(crane.motion.contacted&&crane.motion.velocity.x*side<0,"Incoming resource wakes the physical carrier through its captured child in either direction");
  check(!p.states[1].moving&&p.states[1].velocity.length()==0&&crane.attached&&crane.held==1,"Captured child cannot acquire independent velocity or detach under a root impulse");
  check((p.position(1)-heldPose).length()==0&&p.parentBody.group<0&&!p.parentBody.velocity,"Impulse changes parent velocity without teleporting its child or retaining a phase-local alias");
  const auto after=p.states[2].velocity*double(p.mass(2))+crane.motion.velocity*double(crane.rigMass);check((after-momentum).length()<p.mass(2)*.001,"Two-body response uses the complete carrier/load mass and conserves momentum within fixed rounding");
  const auto response=crane.motion.velocity;check(crane.release()&&(p.states[1].velocity-response).length()==0,"Release inherits the carrier response received through child contact");
  incoming.entityType=type;p.resourceDynamics=resources;
 }
 for(int carried:{-1,5}){
  reset();if(carried>=0){auto& part=c.pieces[carried];part.active=true;part.group=carried;part.x=part.z=20;part.offsetX=part.offsetZ=.5;part.y=3;c.stacks[carried]={carried};check(crane.grab(carried),"Carrier/tank response captures through shared pickup");for(int tick=0;tick<30;tick++)crane.step();check(crane.attached,"Carrier/tank response retains a captured load");}crane.stepPhysical(3072);
  c.stacks[0]={0,1};c.stacks[1].clear();for(int id:{0,1}){auto& part=c.pieces[id];part.active=true;part.group=0;part.x=22;part.z=int(crane.z);part.offsetX=0;part.offsetZ=crane.z-part.z;part.y=crane.rigBox().center.y;}c.pieces[1].y=c.pieces[0].y+(c.pieces[0].maxY-c.pieces[1].minY)/65536.0;
  const auto root=crane.rigBox();double left=1e20;for(int id:{0,1})left=std::min(left,p.box(id).center.x-p.box(id).half.x);p.translate(0,{root.center.x+root.half.x+.125-left,0,0});p.states[0].velocity={.125,.25,-.0625};const auto tankVelocity=p.states[0].velocity,tankPosition=p.position(0);p.integrateGroup=[](int group){return group!=0;};
  const double expected=-contactImpulse(p.mass(0),-8192,crane.rigMass,-32768,53083)[1]/65536.0-0x1999/65536.0;crane.motion.queue(16,0);crane.stepPhysical(3072);
  check(crane.motion.contacted&&std::abs(crane.motion.velocity.x-expected)<1.0/65536&&crane.motion.velocity.y==0x1999/65536.0,"Original tank/carrier response keeps a horizontal impulse and upward/away carrier repulsion");check((p.states[0].velocity-tankVelocity).length()==0&&(p.position(0)-tankPosition).length()==0&&!p.states[0].moving,"Tank velocity, position and unsupported activation remain unchanged by carrier impact");
  if(carried>=0){check(crane.attached&&crane.held==carried&&p.states[carried].velocity.length()==0,"Loaded carrier/tank response does not detach or damage an independent child");p.parentBody={carried,crane.rigMass,{crane.x,crane.y,crane.z},&crane.motion.velocity,&crane.motion.contacted};p.impulse(0,carried,{1,0,0},p.mass(carried));p.parentBody={};check((p.states[0].velocity-tankVelocity).length()==0,"Tank-initiated contact through a carried child also restores all tank velocity words");const auto response=crane.motion.velocity;check(crane.release()&&(p.states[carried].velocity-response).length()==0,"Drop inherits the recovered tank/carrier response");}
 }
 crane.physics=nullptr;p.world=original;crane.training.reset();crane.reset();p.reset();p.integrateGroup=policy;std::cout<<checks<<" shared carrier root-contact phase checks passed\n";
}

void carrierSweepTests(ContactPhysics& p,Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=p.c;const auto original=p.world;
 auto reset=[&](int id=1){crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();p.world=original;p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);for(int part=0;part<7;part++)if(part!=id)c.remove(part);auto& part=c.pieces[id];part.x=20;part.z=20;part.offsetX=part.offsetZ=.5;part.y=3;crane.physics=&p;crane.tutorial=false;crane.target.valid=true;};
 const std::array<int,6> bounds{-32768,32768,-32768,32768,-32768,32768};const auto body=contactBounds({20.5,5,20.5},bounds,0);
 ContactObstacle wall{};wall.kind=3;wall.gate=-1;wall.flags=4;wall.mass=65536;wall.position={22*65536,5*65536,int(20.5*65536)};wall.bounds={-1024,1024,-65536,65536,-65536,65536};
 reset();p.world.obstacles={wall};auto hit=p.sceneSweep(body,{5,0,0});check(hit.hit&&!hit.initial&&std::abs(hit.fraction-.196875)<1e-10&&hit.normal.x==-1,"Continuous sweep catches a thin wall with two clear endpoints");
 auto touching=body;touching.center.x=22-1/64.0-.5;check(!p.sceneSweep(touching,{0,0,.2}).hit,"Tangential movement at a solid edge remains possible");check(!p.sceneSweep(touching,{-1,0,0}).hit,"Moving away from contact is not mistaken for penetration");check(p.sceneSweep(touching,{1,0,0}).hit,"Moving into contact is blocked immediately");
 auto inside=body;inside.center.x=22;check(p.sceneSweep(inside,{}).initial,"Initial penetration is distinguished from a later swept collision");
 for(int heading:{0,317,1024,1901}){
  auto rotated=contactBounds({21.6,5,20.5},bounds,heading);const auto separation=contactSeparation(rotated,p.box(wall));const auto outward=separation.normal*.125;
  check(p.sceneSweep(rotated,outward).initial,"Ordinary sweep keeps strict initial-overlap rejection");
  check(!p.sceneSweep(rotated,outward,-1,true).hit,"Opt-in recovery permits only a monotone separating axis at different headings");
  check(p.sceneSweep(rotated,outward*-1,-1,true).initial,"Recovery cannot move deeper into an existing solid");
  check(p.sceneSweep(rotated,{0,0,.125},-1,true).initial,"Tangential initial overlap cannot bypass collision");
 }
 p.world.obstacles[0].flags=0;check(!p.sceneSweep(body,{5,0,0}).hit,"Swept sensors remain non-solid");p.world.obstacles[0].kind=2;p.world.obstacles[0].gate=0;p.interactions.gates[0].solid=true;check(p.sceneSweep(body,{5,0,0}).hit,"Swept closed gate uses shared solidity");p.interactions.gates[0].solid=false;check(!p.sceneSweep(body,{5,0,0}).hit,"Swept open gate permits travel");
 p.world.obstacles.clear();p.protectionShells={wall};check(p.sceneSweep(body,{5,0,0}).hit,"Swept wrapper collision is preserved");p.protectionShells.clear();
 auto& dynamic=c.pieces[2];dynamic.active=true;dynamic.group=2;dynamic.x=22;dynamic.z=20;dynamic.offsetX=0;dynamic.offsetZ=.5;dynamic.y=5;c.stacks[2]={2};p.launch(2,{.1,0,0});const auto state=p.states[2];check(p.sceneSweep(body,{5,0,0}).hit,"Swept rig sees airborne dynamic parts");check(!p.sceneSweep(body,{5,0,0},2).hit,"Explicit carried group exclusion removes self-contact");check(p.states[2].moving==state.moving&&(p.states[2].velocity-state.velocity).length()==0,"Clearance query cannot reset unrelated physics");
 // Original dispatch receives the composed body and the actual contacted
 // child separately. An upper component is not the wrapper's first member.
 c.pieces[1].x=22;c.pieces[1].z=20;c.pieces[1].offsetX=0;c.pieces[1].offsetZ=.5;c.pieces[1].y=dynamic.y-10;c.stacks[1]={1,2};c.stacks[2].clear();dynamic.group=1;
 auto probe=body;probe.center.y=p.box(2).center.y;hit=p.sceneSweep(probe,{5,0,0});check(hit.hit&&hit.group==1&&hit.piece==2&&hit.targetMass==p.mass(1),"Compound sweep retains the actual upper leaf and composed body mass");
 check(!p.sceneSweep(probe,{5,0,0},1).hit,"Compound self-exclusion still operates on the whole group");p.protectedParts[2]=1;check(!p.sceneSweep(probe,{5,0,0}).hit,"A masked child cannot remain a stale dispatch target");p.protectedParts[2]=0;
 c.remove(2);auto tree=wall;tree.kind=4;tree.flags=1;tree.position[1]=0;tree.bounds={-32768,32768,0,6*65536,-32768,32768};p.world.obstacles={tree};p.obstacleAlive={1};hit=p.sceneSweep(body,{5,0,0});check(hit.hit&&hit.piece<0&&hit.group<0&&hit.obstacle==&p.world.obstacles[0],"Scenery keeps source-obstacle identity without fabricating a component leaf");auto high=body;high.center.y=8;check(!p.sceneSweep(high,{5,0,0}).hit,"Flight above canopy remains clear");p.obstacleAlive[0]=0;check(!p.sceneSweep(body,{5,0,0}).hit,"Destroyed scenery is excluded from sweeps");
 p.obstacleAlive[0]=1;auto canopy=body;canopy.center={22,6.25,20.5};check(p.sceneSweep(canopy,{0,.125,0}).initial&&!p.sceneSweep(canopy,{0,.125,0},-1,true).hit,"Canopy-top recovery accepts incremental upward separation");check(p.sceneSweep(canopy,{0,-.125,0},-1,true).initial,"Canopy recovery rejects deeper downward travel");canopy.center={23.25,5,20.5};check(!p.sceneSweep(canopy,{.125,0,0},-1,true).hit&&p.sceneSweep(canopy,{-.125,0,0},-1,true).initial,"Scenery recovery preserves outward slab/radius restrictions");
 p.world.obstacles.clear();const std::array<int,6> small{-6553,6553,-6553,6553,-6553,6553};const auto low=contactBounds({20.5,.4,20.5},small,0);p.world.cells[22*p.world.dimension+20].shape=1;p.world.samples[1024+16]=32768;
 check(p.worldSweep(low,{5,0,0}).hit,"Full-footprint continuous terrain sweep catches one sample column between clear endpoints");check(!p.worldSweep(low,{0,0,1}).hit,"Unrelated terrain column does not block a clear route");p.world.cells[22*p.world.dimension+20].shape=0;
 const auto falling=contactBounds({20.5,1,20.5},bounds,0);hit=p.worldSweep(falling,{0,-1,0});check(hit.hit&&!hit.initial&&std::abs(hit.fraction-.5)<1e-10&&hit.normal.y==1,"Terrain sweep reports first downward support contact");
 auto edge=body;edge.center.x=.5;check(p.worldSweep(edge,{-1,0,0}).hit,"Full body cannot cross world boundary");check(!p.worldSweep(edge,{0,0,1}).hit,"World-boundary tangential travel stays valid");
 edge.center.x=.375;check(p.worldSweep(edge,{.0625,0,0}).initial&&!p.worldSweep(edge,{.0625,0,0},-1,true).hit,"Boundary recovery reduces an existing violation incrementally");check(p.worldSweep(edge,{-.125,0,0},-1,true).initial,"Boundary recovery cannot enlarge the allowed world");
 auto buried=body;buried.center.y=.375;check(p.worldSweep(buried,{0,.0625,0}).initial&&!p.worldSweep(buried,{0,.0625,0},-1,true).hit,"Terrain columns permit strictly upward recovery from shallow overlap");check(p.worldSweep(buried,{0,-.125,0},-1,true).initial,"Terrain recovery rejects increasing penetration");
 for(int id=0;id<7;id++)for(int initialYaw:{0,512})for(int tilt:{0,160}){
  reset(id);auto& part=c.pieces[id];part.pitch=tilt;part.roll=-tilt/2;part.spinYaw=73;crane.yaw=initialYaw;const int sourceYaw=part.yaw;
  check(crane.grab(id),"Parent-frame source pickup");for(int tick=0;tick<30;tick++)crane.step();check(crane.attached&&crane.loadFrame,"Actual capture retains a local orientation frame");
  const auto local=crane.loadLocalRotation;crane.motion.command(0,0);const int heading=(initialYaw+1024)&4095;
  check(crane.tryPhysicalPose({35.5,10,35.5},heading),"Physical pose uses shared swept contacts before carrying a load");check(part.yaw==sourceYaw&&std::abs(p.position(id).y-(crane.y+crane.loadLocalY))<1.0/65536,"Parent transform preserves source yaw and original local attachment height");
  const auto expected=multiplyPartRotation(partRotation(0,heading,0),local);double error=0;for(int col=0;col<3;col++){const auto actual=transformPartVector(col==0,col==1,col==2,part.pitch,part.yaw+part.turn*256+part.spinYaw+part.localYaw,part.roll);for(int row=0;row<3;row++)error=std::max(error,std::abs(actual[row]-expected[row][col]/65536.0));}check(error<.08,"Tilted carried part composes parent yaw rather than simply adding Euler yaw");
  const auto angles=std::array<int,3>{part.pitch,part.roll,part.spinYaw};check(crane.tryPhysicalPose({35.75,10,35.5},heading)&&angles==std::array<int,3>{part.pitch,part.roll,part.spinYaw},"Repeated translation does not accumulate angular quantization");
  auto obstacle=wall;obstacle.position={42*65536,10*65536,int(35.5*65536)};obstacle.bounds={-1024,1024,-8*65536,8*65536,-8*65536,8*65536};p.world.obstacles={obstacle};const auto before=p.position(id);const auto parent=ContactVector{crane.x,crane.y,crane.z};
  check(!crane.tryPhysicalPose({45,10,35.5},heading)&&(p.position(id)-before).length()==0&&(ContactVector{crane.x,crane.y,crane.z}-parent).length()==0&&angles==std::array<int,3>{part.pitch,part.roll,part.spinYaw},"Blocked sweep leaves parent and load pose unchanged");
  check(crane.tryPhysicalPose({35.5,10,35.5},heading),"A blocked command does not prevent a subsequent clear destination");
  check(crane.tryPhysicalPose({35.500003,10.000003,35.500003},heading)&&crane.x==ContactPhysics::quant(35.500003)&&std::abs(p.position(id).x-crane.x)<1.0/65536,"Parent and child commit the same fixed-point destination checked by the sweep");
  const auto released=p.position(id);check(crane.release()&&angles==std::array<int,3>{part.pitch,part.roll,part.spinYaw}&&std::abs(p.position(id).y-released.y+.25)<1.0/65536&&!crane.loadFrame,"Release keeps composed world orientation and clears parent frame");
 }
 crane.physics=nullptr;p.world=original;crane.training.reset();crane.reset();p.reset();std::cout<<checks<<" shared carrier transform and sweep checks passed\n";
}

void seekingTests(ContactPhysics& p,Crane& crane,BirdMagnet& bird){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=p.c;const auto original=p.world;
 auto reset=[&](int id=1){crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();p.world=original;p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);for(int part=0;part<7;part++)if(part!=id)c.remove(part);auto& part=c.pieces[id];part.x=20;part.z=20;part.offsetX=part.offsetZ=.5;part.y=-p.world.parts[id].bounds[2]/65536.0+2;crane.physics=&p;crane.tutorial=false;crane.target.valid=true;check(crane.grab(id),"Seeking fixture pickup");};
 auto aim=[&](ContactVector goal){crane.attachmentPoint=goal;crane.x=goal.x;crane.z=goal.z;crane.y=goal.y+c.pieces[crane.held].maxY/65536.0-crane.art.minY/65536.0;};
 auto ticks=[&](int count){for(int tick=0;tick<count;tick++)crane.step();};
 check(crane.art.mass==65536,"Original zero-mass carrier plus source model71 magnet initializes rig mass");
 const auto weighted=CarrierMotion::captureVelocity(65536,{.5,-.25,1},131072,{-.25,.5,0});
 check((weighted-ContactVector{0,.25,21845/65536.0}).length()==0,"Capture momentum uses recovered mass-weighted fixed-point truncation");
 check(CarrierMotion::captureVelocity(65536,{-3/65536.0,0,0},131072,{1/65536.0,0,0}).length()==0,"Negative sub-unit weighted momentum truncates toward zero");
 bool badMass=false;try{CarrierMotion::captureVelocity(0,{},65536,{});}catch(const std::exception&){badMass=true;}check(badMass,"Uninitialized rig mass cannot silently fabricate capture physics");
 for(int id=0;id<7;id++){
  reset(id);check(crane.rigMass==crane.art.mass&&crane.rigBounds==crane.art.bounds,"Seeking does not add uncaptured load mass or bounds");ticks(30);
  const auto& load=p.world.parts[id];check(crane.attached&&crane.rigMass==crane.art.mass+load.mass,"Every supported component adds source mass exactly once at capture");
  auto bounds=crane.art.bounds;for(int axis:{0,4}){bounds[axis]=std::min(bounds[axis],load.bounds[axis]);bounds[axis+1]=std::max(bounds[axis+1],load.bounds[axis+1]);}bounds[2]+=load.bounds[2]-load.bounds[3];
  check(crane.rigBounds==bounds,"Captured load expands compound envelope using original constructor rule");ticks(2);check(crane.rigMass==crane.art.mass+load.mass,"Repeated captured updates do not duplicate load mass");
  check(crane.release()&&crane.rigMass==crane.art.mass&&crane.rigBounds==crane.art.bounds,"Release restores bare rig mass and bounds");
 }
 reset();ticks(30);crane.x=40;crane.y=10;crane.z=40;check(crane.rigSceneClear(),"Compound clearance excludes its own parented load");
 const auto body=crane.rigBox();ContactObstacle rigWall{};rigWall.kind=3;rigWall.gate=-1;rigWall.flags=4;rigWall.mass=65536;rigWall.position={int(body.center.x*65536),int(body.center.y*65536),int(body.center.z*65536)};rigWall.bounds={-1024,1024,-65536,65536,-65536,65536};p.world.obstacles={rigWall};
 for(int yaw:{0,512,1024,1536})check(!crane.rigSceneClear({},yaw),"Compound scene query detects solids across headings");
 p.world.obstacles[0].flags=0;check(crane.rigSceneClear(),"Non-solid source sensors do not block rig envelope");
 p.world.obstacles[0].kind=2;p.world.obstacles[0].gate=0;p.interactions.gates[0].solid=true;check(!crane.rigSceneClear(),"Closed gate blocks rig envelope");p.interactions.gates[0].solid=false;check(crane.rigSceneClear(),"Open gate permits rig envelope");
 p.world.obstacles.clear();p.protectionShells={rigWall};check(!crane.rigSceneClear(),"Protection wrappers block independent rig volume");p.protectionShells.clear();
 auto& dynamic=c.pieces[2];dynamic.active=true;dynamic.group=2;dynamic.x=40;dynamic.z=40;dynamic.offsetX=dynamic.offsetZ=0;dynamic.y=body.center.y;c.stacks[2]={2};p.launch(2);check(!crane.rigSceneClear(),"Independent airborne components participate in rig scene contacts");
 reset();ticks(30);c.remove(1);crane.sync();check(crane.held<0&&crane.rigMass==crane.art.mass&&crane.rigBounds==crane.art.bounds,"Script removal restores bare rig without stale carried bounds");
 reset();crane.motion.command(4096,0);ticks(30);check(crane.attached&&crane.motion.velocity.x==10922/65536.0,"Physical command mode transfers real capture momentum to combined rig");const auto capturedMomentum=crane.motion.velocity;check(crane.release()&&(p.states[1].velocity-capturedMomentum).length()==0,"Mass-weighted rig velocity is inherited on actual release");
 CarrierMotion command;
 command.queue(1,-1);check(command.velocity.length()==0,"Queued original packet does not execute before entity update");command.tick();check(command.velocity.x==1/32.0&&command.velocity.z==-1/32.0&&!command.pending,"Packet decode sign-extends and restores eight fractional bits before command scaling");
 command.queue(2,3);command.queue(-4,5);command.tick();check(command.velocity.x==-1/8.0&&command.velocity.z==5/32.0,"Latest packet in one update supersedes earlier vectors");command.tick();check(command.velocity.length()==0,"Ordinary update without a command stops previous motion");
 command.queue(16,-16);command.tick(false,true);check(command.pending&&command.velocity.length()==0,"Disabled body defers pending command and executes ordinary stop");command.tick();check(!command.pending&&command.velocity.x==.5&&command.velocity.z==-.5,"Deferred packet executes when body is enabled");
 command.tick(true);check(command.velocity.x==.5,"Flag20 update without input preserves velocity");command={};
 command.velocity={9,.25,-9};command.command(4096,-8192);
 check((command.velocity-ContactVector{.5,.25,-1}).length()==0,"Original ordinary carrier command assigns XZ times eight and preserves Y");
 command.command(-4096,4096);check(command.velocity.x==-.5&&command.velocity.z==.5,"Later ordinary command replaces rather than accumulates velocity");
 command.stop();check(command.velocity.length()==0,"Ordinary carrier stop clears all velocity axes");
 command.command(4096,-4096,true);const double increment=3276/65536.0;
 check(command.velocity.x==increment&&command.velocity.z==-increment,"Flag20 acceleration truncates signed single-precision products toward zero");
 command.command(4096,-4096,true);check(command.velocity.x==2*increment&&command.velocity.z==-2*increment,"Flag20 commands accumulate velocity");
 command.stop(true);check(command.velocity.x==2*increment,"Flag20 stop preserves existing velocity");
 reset();ticks(30);check(crane.attached,"Momentum fixture captures through shared seeking and contacts");
 crane.motion.command(4096,-2048);const auto releaseVelocity=crane.motion.velocity;
 const auto releasePosition=p.position(1);check(crane.release(),"Captured load releases through shared crane");
 check((p.states[1].velocity-releaseVelocity).length()==0,"Captured release inherits carrier translational velocity");
 check(std::abs(p.position(1).y-releasePosition.y+.25)<1.0/65536,"Momentum release retains recovered quarter-unit vertical offset");
 p.step();check(p.position(1).x>releasePosition.x&&p.position(1).z<releasePosition.z,"Inherited momentum enters actual free-body contact integration");
 reset();crane.motion.command(4096,0);check(crane.release(),"Seeking cancellation fixture releases before capture");
 check(p.states[1].velocity.length()==0,"Uncaptured cancellation does not inherit a parent velocity");
 reset();ticks(30);crane.pointerKnown=false;auto pixel=cranePixel(c,1);crane.pointer(pixel[0]+48,pixel[1]+24);
 check(crane.motion.velocity.length()==0,"Pointer adapter does not mistake instantaneous repositioning for physical flight");
 crane.motion.command(4096,0);crane.reset();check(crane.motion.velocity.length()==0,"Scene reset clears carrier command momentum");
 ContactObstacle wall{};wall.kind=3;wall.gate=-1;wall.position={23*65536,0,int(20.5*65536)};wall.bounds={-1024,1024,0,12*65536,-4*65536,4*65536};wall.flags=4;wall.mass=100*65536;
 reset();auto start=p.position(1);aim({26.5,start.y+1,20.5});p.world.obstacles={wall};ticks(40);
 check(!crane.attached&&p.position(1).x<23,"Seeking cannot tunnel through a thin solid structure or capture beyond it");check(p.contacts>0,"Seeking enters existing contact resolution");
 p.world.obstacles.clear();ticks(30);check(crane.attached,"Removing obstruction allows valid capture without another pickup");
 reset();start=p.position(1);auto roof=wall;roof.position={int(start.x*65536),int((start.y+1)*65536),int(start.z*65536)};roof.bounds={-4*65536,4*65536,-1024,1024,-4*65536,4*65536};p.world.obstacles={roof};ticks(30);check(!crane.attached&&p.position(1).y<roof.position[1]/65536.0,"Vertical attraction cannot cross a thin roof");
 reset();start=p.position(1);aim({start.x+.02,start.y,start.z});auto closeWall=wall;closeWall.position={int((start.x+p.box(1).half.x+.01)*65536),0,int(start.z*65536)};p.world.obstacles={closeWall};ticks(10);check(!crane.attached,"Final convergence envelope cannot snap into a solid structure");
 for(int id=0;id<7;id++){reset(id);const auto source=p.position(id),goal=crane.attachmentPoint;crane.step();check(std::abs(p.position(id).y-source.y-(goal.y-source.y)/2)<1.0/65536,"Unobstructed seek retains recovered half-distance motion");ticks(12);check(crane.attached&&(p.position(id)-goal).length()<.0001,"All seven parts reach aligned carrier contact from below");const auto angles=std::array<int,3>{c.pieces[id].pitch,c.pieces[id].roll,c.pieces[id].spinYaw};ticks(4);check(angles==std::array<int,3>{c.pieces[id].pitch,c.pieces[id].roll,c.pieces[id].spinYaw},"Captured parts do not independently roll");check(crane.release(),"Captured part still releases");crane.step();check(p.moving(id),"Released part resumes physics");}
 reset();start=p.position(1);aim({26.5,start.y,20.5});wall.kind=2;wall.gate=0;p.world.obstacles={wall};p.interactions.gates[0].solid=true;ticks(30);check(!crane.attached&&p.position(1).x<23,"Closed gate blocks attraction");p.interactions.gates[0].solid=false;ticks(30);check(crane.attached,"Open gate permits attraction and capture");
 reset();start=p.position(1);aim({26.5,start.y,20.5});wall.kind=3;wall.gate=-1;wall.flags=0;p.world.obstacles={wall};ticks(30);check(crane.attached,"Non-solid sensor does not block attraction");wall.flags=4;
 reset();start=p.position(1);aim({26.5,start.y,20.5});auto tree=wall;tree.kind=4;tree.flags=1;tree.bounds={-32768,32768,0,12*65536,-32768,32768};p.world.obstacles={tree};ticks(30);check(!crane.attached&&p.position(1).x<23,"Tree contact prevents pulling through canopy");aim({p.position(1).x,15,20.5});ticks(30);check(crane.attached,"Seeking can rise clear of a tree before capture");
 reset();start=p.position(1);aim({26.5,start.y,20.5});for(int z=0;z<p.world.dimension;z++)p.world.cells[22*p.world.dimension+z].base=31;ticks(30);check(!crane.attached&&p.position(1).x<22,"Terrain rise blocks seeking rather than teleporting it over the ridge");
 reset();start=p.position(1);aim({start.x,-2,start.z});ticks(30);check(!crane.attached&&p.position(1).y+p.world.parts[1].bounds[2]/65536.0>=-1.0/65536,"Seeking cannot capture below terrain");
 reset();start=p.position(1);aim({start.x,start.y-.02,start.z});crane.step();check(!crane.attached,"Distance tolerance cannot capture from the wrong side of the magnet");
 reset();start=p.position(1);aim({26.5,start.y,20.5});p.protectionShells={wall};ticks(30);check(!crane.attached&&p.position(1).x<23,"Protection wrapper blocks seeking through its shell");
 reset();start=p.position(1);aim({26.5,start.y,20.5});auto& other=c.pieces[2];other.active=true;other.group=2;other.x=23;other.z=20;other.offsetX=0;other.offsetZ=.5;other.y=start.y;c.stacks[2]={2};p.launch(2);p.protectedParts[2]=false;ticks(1);check(p.position(1).x<23,"Seeking checks moving component contacts too");
 reset();crane.tutorial=true;crane.training.control=false;start=p.position(1);ticks(5);check(!crane.attached&&(p.position(1)-start).length()==0,"Tutorial control lock pauses attraction");crane.training.control=true;ticks(20);check(crane.attached,"Tutorial control restoration resumes capture");
 reset();check(crane.release(),"Seeking can be cancelled before capture");crane.training.protectedObjects[1]=true;crane.tutorial=true;crane.training.control=true;check(!crane.grab(1),"Tutorial protection still rejects pickup");
 reset();Scenery rigScene;auto rig=bird;rig.install(rigScene);start=p.position(1);aim({26.5,start.y,20.5});p.world.obstacles={wall};
 for(int tick=0;tick<16;tick++){crane.step();rig.step();rig.update(rigScene);check(!crane.attached&&rig.magnetOn&&rig.frame==(tick+1)%13&&rig.magnetFrame==tick%7,"Bird poses and magnet transform advance during obstructed seeking");}
 p.world.obstacles.clear();ticks(30);check(crane.attached,"Animation fixture captures after clearing obstruction");const int frame=rig.frame,magnetFrame=rig.magnetFrame;rig.step();check(rig.frame==(frame+1)%13&&rig.magnetFrame==(magnetFrame+1)%7,"Bird and magnet animation continue while carrying");
 crane.physics=nullptr;p.world=original;crane.training.reset();crane.reset();p.reset();std::cout<<checks<<" native contact-aware seeking checks passed\n";
 carrierSweepTests(p,crane);carrierContactTests(p,crane);carrierInputTests(crane);magnetContactTests(p,crane,bird);componentAttractionTests(p,crane);healthDamageTests();tankStatusTests();motionModeTests();
}

void contactTests(ContactPhysics& p,Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* label){if(!ok)throw std::runtime_error(label);checks++;};
 auto& c=p.c;const auto original=p.world;
 auto reset=[&](bool flat=true){crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();p.tutorial=false;p.world=original;if(flat){p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);}for(int i=0;i<7;i++)c.remove(i);};
 auto place=[&](int id,double x,double z,double lift=0){auto& v=c.pieces[id];v.active=true;v.group=id;v.airborne=false;c.stacks[id]={id};v.x=int(x);v.z=int(z);v.offsetX=x-v.x;v.offsetZ=z-v.z;v.y=p.world.height(x,z)/65536.0-p.world.parts[id].bounds[2]/65536.0+lift;};
 auto settle=[&](){for(int i=0;i<400;i++)p.step();};
 check(original.obstacles.size()==227&&original.parts.size()==7,"Contact cache population");
 check(original.parts[0].mass==5*65536&&original.parts[1].mass==2*65536&&original.parts[2].mass==65536,"Recovered mass table");
 check(original.surfaces[1]==0x1999,"Recovered flat-terrain restitution");
 check(original.slopeK==18059,"Slope basis constant comes from original trig resource");
 check(p.forces({0.3,0,0},false,false,0).length()<p.forces({0.3,0,0},false,false).length()*0.6,"Ground friction is stronger than air drag");
 auto impulse=contactImpulse(65536,-65536,65536,0,65536);check(impulse[0]==0&&impulse[1]==-65536,"Equal-mass elastic momentum transfer");
 impulse=contactImpulse(65536,-65536,65536,65536,0);check(impulse[0]==0&&impulse[1]==0,"Inelastic opposite momentum cancels");
 p.reset();check(p.random()==0&&p.random()==21467&&p.random()==22420,"Original LCG reference sequence");
 reset();place(0,20,20);place(2,20,20,3);p.launch(2);settle();
 check(c.stacks[0].size()==1&&c.stacks[2].size()==1,"Radar on bare tracks stays unattached");check(p.contacts>0,"Invalid landing invokes physical contact");check(!contactOverlap(p.box(0),p.box(2)),"Invalid landing separates overlapping parts");check(!p.moving(2),"Separated radar settles on terrain");
 const double radarTravel=std::hypot(p.position(2).x-20,p.position(2).z-20);std::cout<<"Radar separation travel: "<<radarTravel<<" world units\n";check(radarTravel<4,"Rejected radar settles near the original landing");
 reset();place(0,20,20);place(1,20,20,3);p.launch(1);settle();check(c.stacks[0]==std::vector<int>({0,1}),"Engine contact attaches to tracks");
 place(2,20,20,5);p.launch(2);settle();check(c.stacks[0]==std::vector<int>({0,1,2}),"Radar contact completes tank");
 reset();place(1,20.375,20.625,4);p.launch(1);settle();check(!p.moving(1)&&!c.pieces[1].airborne,"Terrain drop settles");check(std::abs(p.position(1).x-20.375)<0.0001&&std::abs(p.position(1).z-20.625)<0.0001,"Fractional release coordinates survive landing");
 for(int id:{1,3}){reset(false);p.world.obstacles.clear();int chosen=-1;for(size_t i=0;i<p.world.cells.size();i++){int x=int(i)/63,z=int(i)%63;if(x<2||z<2||x>59||z>59)continue;const auto& cell=p.world.cells[i];if(cell.water-p.world.height(x+.5,z+.5)>4096){chosen=int(i);break;}}check(chosen>=0,"Training has a deep-water fixture");double x=chosen/63+.5,z=chosen%63+.5;place(id,x,z,5);p.launch(id);settle();check(c.pieces[id].active&&p.states[id].submerged,"Fresh loose part sinks and remains active");check(!p.moving(id),"Submerged loose part settles on bed");check(p.entries==1,"Water entry recorded once");crane.physics=&p;crane.tutorial=false;check(crane.grab(id),"Submerged part can be recovered by crane");crane.physics=nullptr;}
 reset();place(1,20,20);ContactObstacle wall{};wall.kind=0;wall.gate=-1;wall.position={21*65536,0,20*65536};wall.bounds={-16384,16384,0,4*65536,-2*65536,2*65536};wall.mass=65536;wall.flags=4;p.world.obstacles={wall};check(!p.move(1,1,0),"Anchored wooden prop blocks inspection movement");
 place(1,21,20,7);p.launch(1);settle();check(!p.moving(1)&&std::abs(p.box(1).center.y-p.box(1).half.y-4)<0.001,"Part dropped onto anchored prop settles on its top");
 place(1,20,20);wall.kind=2;wall.gate=0;p.world.obstacles={wall};p.interactions.reset();check(!p.move(1,1,0),"Closed gate blocks movement");for(int i=0;i<10;i++)p.interactions.gates[0].step(i==0,false);check(!p.interactions.gates[0].solid&&p.move(1,1,0),"Recovered gate threshold permits passage");
 reset(false);p.world.obstacles.erase(std::remove_if(p.world.obstacles.begin(),p.world.obstacles.end(),[](const auto& o){return o.kind!=3;}),p.world.obstacles.end());
 for(const auto& sw:p.world.obstacles)check(!p.solid(sw),"Original switch collision flag makes it sensor-only");
 const auto sw=p.world.obstacles.front();double sx=sw.position[0]/65536.0+0.08,sz=sw.position[2]/65536.0+0.08;place(0,sx,sz,3.2);p.launch(0);settle();
 check(!p.moving(0)&&std::hypot(p.position(0).x-sx,p.position(0).z-sz)<0.01,"Dropped treads stay centered over the button");check(!p.interactions.occupied(c,0),"Loose treads do not activate the button");
 reset();const std::array<std::array<double,2>,4> sectors{{{20.75,20.125},{20.75,20.625},{20.125,20.875},{20.125,20.375}}};
 for(int shape=0;shape<47;shape++){p.world.cells[p.world.cell(20,20)].shape=shape;for(const auto& q:sectors){auto n=p.groundNormal(q[0],q[1]);check(n.y>0.9&&n.y<=1&&std::abs(n.dot(p.downhill(q[0],q[1])))<0.0001,"Slope basis stays bounded and tangent across all shapes/sectors");}}
 reset(false);p.world.obstacles.clear();for(auto& cell:p.world.cells)cell.water=0;bool slopeFound=false;for(int x=3;x<59&&!slopeFound;x++)for(int z=3;z<59;z++){if(p.world.slope(x+.4,z+.6)&&p.world.material(x+.4,z+.6)==0&&!p.world.cells[p.world.cell(x,z)].water){place(1,x+.4,z+.6,3.2);p.launch(1);settle();double travel=std::hypot(p.position(1).x-x-.4,p.position(1).z-z-.6);std::cout<<"Slope drop travel: "<<travel<<" world units from "<<x<<","<<z<<" to "<<p.position(1).x<<","<<p.position(1).z<<" moving="<<p.moving(1)<<"\n";check(!p.moving(1)&&travel<3,"Slope drop settles without an extreme slide");slopeFound=true;break;}}check(slopeFound,"Original Training contains a slope fixture");
 reset(false);crane.training.reset();crane.physics=&p;crane.tutorial=false;check(crane.grab(1),"Raised crane fixture pickup");for(int tick=0;tick<12;tick++)crane.step();auto aim=cranePixel(c,0);crane.pointer(aim[0],aim[1]);check(std::abs(c.pieces[1].y+c.pieces[1].minY/65536.0-crane.target.top-3.2)<0.0001,"Inspection crane carries parts above the former low sightline");crane.physics=nullptr;
 reset();place(1,20,20);wall.kind=4;wall.gate=-1;wall.position={21*65536,0,20*65536};wall.bounds={-32768,32768,0,4*65536,-32768,32768};p.world.obstacles={wall};check(!p.move(1,1,0),"Tree volume blocks inspection movement");
 // Opposing-bank regression: a small uphill velocity must reverse, not permanently sleep.
 reset();for(auto& cell:p.world.cells)cell.material={0,0,0,0};
 for(int fx=0;fx<32;fx++)for(int fz=0;fz<32;fz++)p.world.samples[1024+fx*32+fz]=int(p.world.slopeK*fx/32);
 for(int sector=0;sector<4;sector++)p.world.slopes[4+sector]=7;
 for(int z=0;z<63;z++)p.world.cells[22*63+z].shape=1;
 place(1,22.5,20.5);p.launch(1,{.14,0,0});p.states[1].grounded=true;
 bool reversed=false;double furthest=p.position(1).x;
 for(int tick=0;tick<400;tick++){p.step();furthest=std::max(furthest,p.position(1).x);if(p.states[1].velocity.x<0)reversed=true;}
 check(reversed,"Uphill motion reverses under continuing downhill force");check(furthest>=22.5,"Opposing bank fixture starts uphill");
 check(!p.moving(1)&&p.world.slope(p.position(1).x,p.position(1).z)==0,"Opposing bank part settles only after reaching level ground");
 // A V-shaped two-bank valley also permits resting where terrain opposes further descent.
 reset();for(int fx=0;fx<32;fx++)for(int fz=0;fz<32;fz++){p.world.samples[1024+fx*32+fz]=int(p.world.slopeK*(32-fx)/32);p.world.samples[2048+fx*32+fz]=int(p.world.slopeK*fx/32);}
 for(int sector=0;sector<4;sector++){p.world.slopes[4+sector]=5;p.world.slopes[8+sector]=7;}
 for(int z=0;z<63;z++){p.world.cells[21*63+z].shape=1;p.world.cells[22*63+z].shape=2;}
 p.world.surfaces[0]=0x1999;place(1,21.6,20.5);p.launch(1,{.4,0,0});p.states[1].grounded=true;bool reachedOtherBank=false,returned=false;
 int valleySettleTick=-1;for(int tick=0;tick<400;tick++){p.step();if(p.position(1).x>=22)reachedOtherBank=true;if(reachedOtherBank&&p.states[1].velocity.x<0)returned=true;if(valleySettleTick<0&&!p.moving(1))valleySettleTick=tick;}
 std::cout<<"Valley settles at update "<<valleySettleTick<<"\n";
 check(reachedOtherBank&&returned,"Part crosses a valley and reverses on the opposing bank");check(!p.moving(1)&&std::abs(p.position(1).x-22)<.2,"Terrain crease supports rest without artificial bank sleep");
 check(valleySettleTick>=0&&valleySettleTick<=32,"Low-speed opposing-bank support settles promptly after reversal");
 check(p.creaseAxis(22.5,20.5).length()==0,"Monotonic open bank does not receive crease damping");
 p.reset();place(1,22.4,20.5);p.launch(1,{-.4,0,0});p.states[1].grounded=true;bool reachedLeft=false,reversedRight=false;int reverseSettleTick=-1;
 for(int tick=0;tick<400;tick++){p.step();if(p.position(1).x<22)reachedLeft=true;if(reachedLeft&&p.states[1].velocity.x>0)reversedRight=true;if(reverseSettleTick<0&&!p.moving(1))reverseSettleTick=tick;}
 check(reachedLeft&&reversedRight,"Valley approach from the other bank crosses and reverses");check(reverseSettleTick>=0&&reverseSettleTick<60&&std::abs(p.position(1).x-22)<.2,"Opposite approach settles promptly at the supported crease");
 p.reset();place(1,22.015625,20.5);p.launch(1,{.08,0,.2});p.states[1].grounded=true;p.ground(1);
 check(std::abs(p.states[1].velocity.z-.2)<.00001,"Crease response preserves motion along the valley");check(std::abs(p.states[1].velocity.x)<.02&&p.moving(1),"Crease response damps across-bank chatter without sleeping tangential motion");
 reset();wall.kind=4;wall.gate=-1;wall.position={int(20.5*65536),0,int(20.5*65536)};wall.bounds={-32768,32768,0,4*65536,-32768,32768};p.world.obstacles={wall};place(2,20.5,20.5,7);p.launch(2);crane.physics=&p;crane.tutorial=false;crane.falling=2;bool treeRotated=false;for(int i=0;i<800;i++){crane.step();treeRotated=treeRotated||c.pieces[2].pitch||c.pieces[2].roll;}check(treeRotated,"Tree slide velocity drives original airborne angular response");check(!p.moving(2)&&crane.falling<0,"Radar/tree drop settles and releases crane");check(p.position(2).y+p.world.parts[2].bounds[2]/65536.0<=p.world.height(p.position(2).x,p.position(2).z)/65536.0+0.001,"Radar slides off the tree and settles on terrain");check(crane.grab(2),"Radar remains recoverable after tree contact");crane.physics=nullptr;
 reset();place(2,20,20,7);place(1,25,25);p.launch(2);crane.physics=&p;crane.tutorial=false;crane.falling=2;check(crane.grab(1),"Another settled part can be picked up while radar is falling");for(int i=0;i<200;i++)crane.step();check(crane.held==1&&!p.moving(2),"Released radar continues settling while another part is held");crane.physics=nullptr;
 reset();wall.kind=4;wall.gate=-1;wall.position={int(20.5*65536),0,int(20.5*65536)};wall.bounds={-32768,32768,0,4*65536,-32768,32768};p.world.obstacles={wall};auto adjacent=wall;adjacent.kind=0;adjacent.flags=4;adjacent.position[0]=22*65536;adjacent.bounds={-32768,32768,0,6*65536,-2*65536,2*65536};p.world.obstacles.push_back(adjacent);place(2,20.5,20.5,7);p.launch(2);crane.physics=&p;crane.tutorial=false;crane.falling=2;for(int i=0;i<600;i++)crane.step();check(!p.moving(2),"Tree drop beside taller wood settles without contact deadlock");check(crane.grab(2),"Part is recoverable after adjacent tree and wood contacts");crane.physics=nullptr;
 for(int part=0;part<7;part++)for(double offset:{0.0,0.2}){reset();wall.kind=4;wall.gate=-1;wall.position={int(20.5*65536),0,int(20.5*65536)};wall.bounds={-32768,32768,0,4*65536,-32768,32768};p.world.obstacles={wall};place(part,20.5+offset,20.5+offset,3.2);p.launch(part);crane.physics=&p;crane.tutorial=false;crane.falling=part;for(int i=0;i<400;i++)crane.step();check(!p.moving(part)&&crane.falling<0,"Every loose part settles after sliding off a tree");check(p.position(part).y+p.world.parts[part].bounds[2]/65536.0<0.001,"Every loose part leaves the canopy for terrain");check(crane.grab(part),"Every loose part remains recoverable after sliding off a tree");crane.physics=nullptr;}
 int treeDrops=0;for(const auto& source:original.obstacles){if(source.kind!=4)continue;for(double offset:{0.0,0.2}){reset(false);p.world.obstacles.erase(std::remove_if(p.world.obstacles.begin(),p.world.obstacles.end(),[](const auto& o){return o.kind!=4;}),p.world.obstacles.end());place(2,source.position[0]/65536.0+offset,source.position[2]/65536.0+offset,3.2);p.launch(2);crane.physics=&p;crane.tutorial=false;crane.falling=2;for(int i=0;i<400;i++)crane.step();if(p.moving(2))std::cout<<"Tree slope stall source "<<source.position[0]/65536.0<<","<<source.position[2]/65536.0<<" final "<<p.position(2).x<<","<<p.position(2).z<<" slope="<<p.world.slope(p.position(2).x,p.position(2).z)<<" velocity="<<p.states[2].velocity.x<<","<<p.states[2].velocity.z<<" grounded="<<p.states[2].grounded<<"\n";check(!p.moving(2)&&crane.falling<0,"Radar drop into original tree scenery settles without crane lock");check(p.position(2).y+p.world.parts[2].bounds[2]/65536.0<=p.world.height(p.position(2).x,p.position(2).z)/65536.0+0.001,"Original-tree radar drop ends on terrain rather than canopy");check(crane.grab(2),"Radar is recoverable at every original tree drop fixture");crane.physics=nullptr;treeDrops++;}}std::cout<<treeDrops<<" original-tree radar drop fixtures passed\n";
 for(int part=0;part<7;part++){reset();int slot=0;for(int base:{0,3,4,6})if(base!=part&&slot<3){place(base,20+slot*3,20);slot++;}place(part,23,20,4);p.launch(part);crane.physics=&p;crane.tutorial=false;crane.falling=part;for(int i=0;i<800;i++)crane.step();check(!p.moving(part),"Part dropped among neighboring loose treads settles");check(crane.grab(part),"Part remains recoverable among neighboring loose treads");crane.physics=nullptr;}
 int mixedDrops=0;for(const auto& source:original.obstacles){if(source.kind!=4)continue;for(int part=0;part<7;part++){reset(false);place(part,source.position[0]/65536.0,source.position[2]/65536.0,3.2);p.launch(part);crane.physics=&p;crane.tutorial=false;crane.falling=part;for(int i=0;i<600&&p.moving(part);i++)crane.step();if(p.moving(part))std::cout<<"Mixed stall part "<<part<<" source "<<source.position[0]/65536.0<<","<<source.position[2]/65536.0<<" final "<<p.position(part).x<<","<<p.position(part).y<<","<<p.position(part).z<<"\n";check(!p.moving(part),"All part types settle with all original scenery props present");check(crane.grab(part),"Mixed-scene settled parts remain recoverable");crane.physics=nullptr;mixedDrops++;}}std::cout<<mixedDrops<<" mixed-scene part drops passed\n";
 // Full live pickup/capture/drop path, beyond direct collision-only assembly fixtures.
 reset();place(0,20,20);place(1,23,20);place(2,26,20);crane.physics=&p;crane.tutorial=false;
 auto carryDrop=[&](int part,int target){check(crane.grab(part),"Live physical assembly pickup");for(int tick=0;tick<12;tick++)crane.step();check(crane.attached,"Live physical assembly magnet capture");auto pixel=cranePixel(c,target);crane.pointer(pixel[0],pixel[1]);check(crane.release(),"Live physical assembly release");for(int tick=0;tick<400;tick++)crane.step();};
 carryDrop(1,0);check(c.stacks[0]==std::vector<int>({0,1}),"Captured engine drop assembles onto treads");
 carryDrop(2,1);check(c.stacks[0]==std::vector<int>({0,1,2}),"Captured radar drop completes tank");
 // Actual seek/release timing can place the first overlapping sample below
 // the target's center. Top entry must retain its preceding-frame side.
 for(int delay:{0,1,2,4,8,12}){
  reset();place(0,20.5,20.5);place(1,25.5,20.5);crane.physics=&p;crane.tutorial=false;
  auto source=cranePixel(c,1);crane.pointer(source[0],source[1]);check(crane.grab(1),"Timed assembly fixture pickup");
  auto target=cranePixel(c,0);crane.pointer(target[0],target[1]);for(int tick=0;tick<delay;tick++)crane.step();
  check(crane.release(),"Timed assembly fixture release");for(int tick=0;tick<100;tick++)crane.step();
  check((c.stacks[0]==std::vector<int>({0,1}))==(delay>=4),"Top drop assembles across seek timing without attracting distant early releases");
 }
 reset();place(0,20,20);place(1,25,20);place(2,27,20);crane.physics=&p;crane.tutorial=false;carryDrop(1,0);carryDrop(2,1);
 check(crane.grab(0)&&crane.held==2&&c.stacks[0]==std::vector<int>({0,1}),"New capture path still dismantles only the top part");for(int tick=0;tick<12;tick++)crane.step();check(crane.attached,"Detached top part reaches carried state");
 crane.reset();check(!crane.attached&&crane.held<0,"Reset clears attachment state");crane.physics=nullptr;
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-contact.bin",std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});for(int mode=0;mode<8;mode++){auto b=bytes;if(mode==0)b.pop_back();if(mode==1)b.push_back(0);if(mode==2)b[4]=3;if(mode==3)b[8]=64;if(mode==4)b[28]=1;if(mode==5)b[36]=47;if(mode==6)b[40]=7;if(mode==7)b.back()=127;bool rejected=false;try{decodeContact(b);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed contact cache rejected");}
 reset();place(0,10,10);ContactObstacle shell{};shell.kind=4;shell.gate=10;shell.flags=4;shell.mass=100*65536;shell.position={11*65536,0,10*65536};shell.bounds={-32768,32768,0,4*65536,-32768,32768};p.protectionShells={shell};
 check(!p.move(0,1,0),"Protection wrapper blocks swept inspection movement");check(!p.solidFree(0,{1,0,0}),"Protection wrapper participates in support clearance");
 p.protectionShells[0].gate=0;check(p.collisionObstacles(0).empty(),"Protected child skips its own wrapper");p.protectionShells[0].gate=10;
 p.launch(0,{.5,0,0});p.states[0].grounded=true;p.step();check(!contactOverlap(p.box(0),p.box(p.protectionShells[0])),"Moving part separates from protection wrapper");
 reset();place(0,10,10);place(1,11,10);p.protectedParts[1]=true;check(p.move(0,1,0),"Protected child collision is replaced by its wrapper");
 reset();place(0,10,10);shell.kind=3;shell.gate=-1;p.world.obstacles={shell};check(!p.move(0,1,0),"Ordinary child obstacle initially blocks");p.protectedObstacles={true};check(p.move(0,1,0),"Wrapped static child loses ordinary solidity");
 p.reset();check(p.protectionShells.empty()&&p.protectedObstacles.empty()&&std::none_of(p.protectedParts.begin(),p.protectedParts.end(),[](bool v){return v;}),"Reset clears protection collision adapter");
 p.world=original;crane.training.reset();crane.reset();p.reset();crane.physics=nullptr;std::cout<<checks<<" native contact physics checks passed\n";
}

void alignmentTests(ContactPhysics& p,Crane& crane,PartMeshes& meshes,Scenery& scene){
 int checks=0;auto check=[&](bool value,const char* label){if(!value)throw std::runtime_error(label);checks++;};auto& c=p.c;
 check(meshes.parts.size()==7&&meshes.terrainAtan[127]==511,"Original mesh and terrain atan resources");
 check(terrainAlignmentAngle(65536,65536,meshes.terrainAtan)==511&&terrainAlignmentAngle(-65536,65536,meshes.terrainAtan)==-511,"Original signed angle endpoints");
 check(terrainAlignmentAngle(10,0,meshes.terrainAtan)==0,"Degenerate footprint guard");
 const std::array<int,6> bounds{-65536,65536,-32768,32768,-65536,65536};
 auto flat=terrainAlignmentFootprint([](double,double){return 3*65536;},0,0,bounds,meshes.terrainAtan);check(flat.pitch==0&&flat.roll==0&&flat.height==229376,"Flat terrain anchor and zero tilt");
 auto slopeX=terrainAlignmentFootprint([](double x,double){return int(3*65536+x*16384);},0,0,bounds,meshes.terrainAtan);check(slopeX.roll==156&&slopeX.pitch==0,"Original quarter-slope roll");
 auto slopeZ=terrainAlignmentFootprint([](double,double z){return int(3*65536+z*16384);},0,0,bounds,meshes.terrainAtan);check(slopeZ.pitch==-156&&slopeZ.roll==0,"Original quarter-slope pitch");
 auto vector=transformPartVector(1,0,0,0,1024,0);check(std::abs(vector[0])<1e-9&&std::abs(vector[2]+1)<1e-9,"Original yaw matrix convention");
 vector=transformPartVector(0,1,0,1024,0,0);check(std::abs(vector[1])<1e-9&&std::abs(vector[2]-1)<1e-9,"Original pitch matrix convention");
 vector=transformPartVector(1,0,0,0,0,1024);check(std::abs(vector[0])<1e-9&&std::abs(vector[1]-1)<1e-9,"Original roll matrix convention");
 c.installMeshes(meshes,scene);p.alignmentAtan=&meshes.terrainAtan;
 for(int id=0;id<7;id++)for(int turn:{0,4,8,12}){
  crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();for(int other=0;other<7;other++)if(other!=id)c.remove(other);
  auto& part=c.pieces[id];part.turn=turn;bool found=false;
  for(int x=3;x<59&&!found;x++)for(int z=3;z<59;z++){part.x=x;part.z=z;part.offsetX=.4;part.offsetZ=.6;part.y=(p.world.height(x+.4,z+.6)-p.world.parts[id].bounds[2])/65536.0;auto tilt=terrainAlignment(p.world,part,p.world.parts[id].bounds,meshes.terrainAtan);if(std::abs(tilt.pitch)+std::abs(tilt.roll)>32){found=true;break;}}
  check(found,"Training slope fixture exists for each part/yaw");p.align(id);check((part.pitch||part.roll)&&part.turn==turn,"Slope alignment changes pitch/roll while preserving yaw");c.updateMeshImages(scene);
  auto pose=c.pose(id);check(pose.sprite==c.dynamicSlots[id],"Tilted part uses dynamic mesh sprite");const auto& sprite=c.artwork.sprites[pose.sprite];check(std::count(sprite.coverage.begin(),sprite.coverage.end(),uint8_t(1))>0,"Tilted mesh retains visible coverage");
  const auto pixel=cranePixel(c,id);check(crane.pick(pixel[0],pixel[1])==id,"Tilted mesh remains pixel-pickable");const int pitch=part.pitch,roll=part.roll;crane.physics=&p;crane.tutorial=false;crane.pointer(pixel[0],pixel[1]);const auto beforePickup=p.position(id);check(crane.grab(id),"Tilted part can be picked up");for(int tick=0;tick<4;tick++){crane.pointer(pixel[0],pixel[1]);crane.step();}check(std::hypot(p.position(id).x-beforePickup.x,p.position(id).z-beforePickup.z)<.0001,"Stationary pointer retains pickup XZ target during attraction");check(part.pitch==pitch&&part.roll==roll&&part.turn==turn,"Pickup preserves original world orientation initially");crane.physics=nullptr;
 }
 // Attraction is free-body motion; captured parts are parented and do not roll independently.
 crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();for(int id=1;id<7;id++)c.remove(id);
 auto& carried=c.pieces[0];carried.pitch=120;carried.roll=-80;carried.spinYaw=64;crane.physics=&p;crane.tutorial=false;
 const auto initialPosition=p.position(0);check(crane.grab(0)&&!crane.attached,"Pickup starts magnetic attraction before capture");
 const auto goal=crane.attachmentPoint;crane.step();check(std::abs(p.position(0).y-initialPosition.y-(goal.y-initialPosition.y)/2)<1.0/65536,"Free pickup follows recovered half-distance seeking");
 for(int tick=0;tick<12;tick++)crane.step();check(crane.attached&&(p.position(0)-goal).length()<1.0/65536,"Attraction reaches attached carrier state");
 const auto captured=std::array<int,3>{carried.pitch,carried.roll,carried.spinYaw};check(captured==std::array<int,3>{120,-80,64},"Vertical capture preserves relative orientation");
 for(int tick=0;tick<20;tick++){
  const double x=20+(tick%2)*2,z=20+(tick%3);const double y=p.world.height(x,z)/65536.0;
  crane.pointer((x-z)*24+(c.dimension-1)*24+48,(x+z)*12+234-y*(6*7.9289566e-05*65536));crane.step();
  check((p.position(0)-crane.attachmentPoint).length()<.0001,"Attached part follows carrier translation");
  check(captured==std::array<int,3>{carried.pitch,carried.roll,carried.spinYaw},"Dragging attached part does not accumulate airborne rolling");
 }
 c.updateMeshImages(scene);check(c.pose(0).sprite==c.dynamicSlots[0],"Captured tilted part still uses dynamic mesh");
 const double releaseY=carried.y;check(crane.release()&&!crane.attached&&p.moving(0),"Release detaches and resumes free physics");
 check(std::abs(carried.y-releaseY+.25)<.0001&&captured==std::array<int,3>{carried.pitch,carried.roll,carried.spinYaw},"Release preserves world orientation and original vertical offset");
 p.angularVisible[0]=false;p.angular(0,{.125,0,0});check(captured==std::array<int,3>{carried.pitch,carried.roll,carried.spinYaw},"Original culled-node gate suppresses free angular update");p.angularVisible[0]=true;
 carried.pitch=carried.roll=carried.spinYaw=0;p.angular(0,{.125,0,0});check(carried.roll<0,"Released free part retains original rolling direction");
 check(partAngularMagnitude(8192,65536)==91,"Recovered radius-normalized angular magnitude");
 const auto axial=updatePartAngular(meshes,0,0,0,8192,0,65536);check(axial.roll<0&&axial.pitch==0,"Original incremental matrix axis sign");
 carried.pitch=carried.roll=0;carried.spinYaw=128;c.updateMeshImages(scene);check(c.pose(0).sprite==c.dynamicSlots[0],"Residual airborne yaw uses dynamic mesh even without pitch or roll");
 crane.physics=nullptr;
 std::ifstream meshFile(std::string(SDL_GetBasePath())+"world-assets/training1-part-meshes.bin",std::ios::binary);std::vector<uint8_t> meshBytes((std::istreambuf_iterator<char>(meshFile)),{});
 for(int mode=0;mode<10;mode++){auto b=meshBytes;size_t first=20+1024+size_t(le32(b.data()+12))*65536;if(mode==0)b.pop_back();if(mode==1)b[4]=2;if(mode==2)b[8]=8;if(mode==3)b[12]=33;if(mode==4)b[16]=1;if(mode==5)b[20]=b[21]=255;if(mode==6)b.push_back(0);if(mode==7)b[first+12]=1;if(mode==8)for(int j=0;j<4;j++)b[first+4+j]=0;if(mode==9)b[first+18]=127;bool rejected=false;try{decodePartMeshes(b);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed runtime mesh cache rejected");}
 crane.training.reset();crane.reset();p.reset();p.alignmentAtan=nullptr;std::cout<<checks<<" native terrain alignment checks passed\n";
}

void movingPickupTests(ContactPhysics& p,Crane& crane,PartMeshes& meshes,Scenery& scene){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=p.c;const auto original=p.world;
 auto reset=[&](){crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();p.world=original;p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={0,0,0,0};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);for(int id=0;id<7;id++)c.remove(id);crane.physics=&p;crane.tutorial=false;p.alignmentAtan=&meshes.terrainAtan;};
 auto place=[&](int id,double lift=0){auto& part=c.pieces[id];part.active=true;part.group=id;part.x=20;part.z=20;part.offsetX=part.offsetZ=.5;part.y=-p.world.parts[id].bounds[2]/65536.0+lift;c.stacks[id]={id};};
 for(int id=0;id<7;id++)for(bool falling:{false,true}){
  reset();place(id,falling?6:0);p.launch(id,falling?ContactVector{.1,-.2,0}:ContactVector{.5,0,0});p.states[id].grounded=!falling;p.step();
  check(p.moving(id)&&c.pieces[id].airborne,"Pickup fixture remains physically in motion");c.updateMeshImages(scene);auto pixel=cranePixel(c,id);
  check(crane.pick(pixel[0],pixel[1])==id,"Moving part remains covered-pixel pickable");check(crane.click(pixel[0],pixel[1])&&crane.held==id,"Click catches sliding or falling part");
  check(!p.moving(id)&&p.states[id].velocity.length()==0,"Crane cancels the captured part's old trajectory");
  for(int tick=0;tick<12;tick++)crane.step();check(crane.attached,"Moving pickup reaches attached carrier state");c.updateMeshImages(scene);pixel=cranePixel(c,id);check(crane.pick(pixel[0],pixel[1])<0,"Held part is excluded from picking");
  check(crane.release(),"Caught moving part can be released again");crane.step();check(p.moving(id),"Released part resumes independent physics");
 }
 reset();p.world=original;auto& slopePart=c.pieces[0];place(0);slopePart.x=9;slopePart.z=40;slopePart.offsetX=.4;slopePart.offsetZ=.6;slopePart.y=(p.world.height(9.4,40.6)-p.world.parts[0].bounds[2])/65536.0;p.launch(0);p.states[0].grounded=true;p.step();
 check(p.moving(0)&&(slopePart.pitch||slopePart.roll),"Original hill fixture is still sliding and tilted");c.updateMeshImages(scene);auto hillPixel=cranePixel(c,0);check(crane.click(hillPixel[0],hillPixel[1])&&crane.held==0,"Tilted sliding part uses its current mesh for pickup");
 reset();place(2,7);ContactObstacle tree{};tree.kind=4;tree.gate=-1;tree.position={int(20.5*65536),0,int(20.5*65536)};tree.bounds={-32768,32768,0,4*65536,-32768,32768};tree.flags=1;tree.mass=65536;p.world.obstacles={tree};p.launch(2);for(int tick=0;tick<100&&!p.states[2].treeSliding;tick++)p.step();
 check(p.states[2].treeSliding&&p.moving(2),"Tree fixture is actively sliding off the canopy");c.updateMeshImages(scene);auto treePixel=cranePixel(c,2);check(crane.click(treePixel[0],treePixel[1])&&crane.held==2&&!p.states[2].treeSliding,"Canopy slide can be interrupted by pickup");
 reset();place(0);place(1);place(2);check(c.stack(1,0)&&c.stack(2,0),"Moving assembly pickup fixture");p.launch(0,{.5,0,0});p.states[0].grounded=true;p.step();const auto baseVelocity=p.states[0].velocity;c.updateMeshImages(scene);auto top=cranePixel(c,2);
 check(crane.click(top[0],top[1])&&crane.held==2,"Moving tank pickup selects its top part");check(c.stacks[0]==std::vector<int>({0,1})&&p.states[0].moving&&(p.states[0].velocity-baseVelocity).length()==0,"Lower assembly retains its own motion after top pickup");
 reset();place(1,6);place(2);p.launch(1,{0,-.2,0});crane.tutorial=true;crane.training.control=true;crane.training.protectedObjects[1]=true;
 check(!crane.grab(1)&&p.moving(1),"Tutorial protection still rejects moving pickups");crane.training.protectedObjects[1]=false;crane.training.control=false;check(!crane.grab(1)&&p.moving(1),"Tutorial control lock still applies to moving parts");crane.training.control=true;
 check(crane.grab(1)&&!crane.grab(2),"Moving pickup retains one-item carrier limit");
 crane.physics=nullptr;p.world=original;crane.training.reset();crane.reset();p.reset();p.alignmentAtan=nullptr;std::cout<<checks<<" native moving-part pickup checks passed\n";
}
