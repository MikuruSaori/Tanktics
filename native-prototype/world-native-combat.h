#pragma once
//4b1760: modes, one acquisition update, assignment, then path stages.
// The portable route planner supplies geometry; native flags own arbitration.
struct SourceNativeCombat {
 struct Goal {bool valid=false;double x=0,z=0,radius=0;DriveGoalRegion region;};
 struct State {
  WorldActorLedger::Handle actor;TankExplicitAttack attack;
  SourceAttackTarget pending,active,current;AcquisitionTarget identity;
  Goal pendingMove,move,goal;bool automatic=false,path=false;
 };
 LevelSimulation& sim;SourceAttackTargets targets;std::vector<State> states;
 std::function<void(int,bool)> previousMove;bool localOnly=false;
 explicit SourceNativeCombat(LevelSimulation& s,bool local=false):sim(s),targets(s),previousMove(s.drive.orderAccepted),localOnly(local){
  if(sim.tankControllerStep||sim.combat->pendingOrder)throw std::runtime_error("Native combat phase already bound");
  sim.combat->pendingOrder=[this](int group,int body,bool,bool forced){return request(group,body,forced);};
  sim.drive.orderAccepted=[this](int group,bool actor){if(previousMove)previousMove(group,actor);if(!valid(group))return;auto& state=get(group);auto& goal=state.pendingMove;const auto& order=sim.drive.orders[group];goal={true,order.x,order.z,order.arrivalRadius,order.region};const auto job=sim.drive.searches.find(group);if(job!=sim.drive.searches.end()){goal.x=job->second.search->x;goal.z=job->second.search->z;goal.radius=job->second.radius;goal.region=job->second.search->region;}};
  sim.tankControllerStep=[this](int group){step(group);};
 }
 ~SourceNativeCombat(){sim.tankControllerStep={};sim.combat->pendingOrder={};sim.drive.orderAccepted=previousMove;}
 bool valid(int group)const{return group>=0&&group<int(sim.tanks.size())&&sim.tanks[group].live&&sim.actors.valid(sim.actorOwners.wrapper(group));}
 State& get(int group){states.resize(sim.tanks.size());auto& state=states[group];const auto actor=sim.actorOwners.wrapper(group);if(state.actor.slot!=actor.slot||state.actor.generation!=actor.generation){state={};state.actor=actor;const auto& saved=sim.tanks[group];if(saved.deploymentFactory>=0){state.attack.pending=saved.deploymentTarget;state.pending={saved.deploymentTargetActor,-1,-1,saved.deploymentFactory};}}return state;}
 bool request(int group,int body,bool forced){if(sim.paused||!valid(group))return false;auto& state=get(group);state.pending=targets.capture(body);state.attack.pending=targets.packet(state.pending,forced,state.attack.pending);if(sim.combat->orderAccepted)sim.combat->orderAccepted(group,body);return true;}
 int body(const SourceAttackTarget& target)const{return target.source>=0?SourceCombat::SceneTargetBase+target.source:target.group>=0?sim.combat->targetMember(target.group):target.body;}
 SourceAttackTarget capture(AcquisitionTarget id)const{return targets.capture(id.kind==AcquisitionTarget::Tank?sim.combat->targetMember(id.identity):id.identity);}
 void cancelMovement(int group,State& state){sim.drive.searches.erase(group);sim.drive.orders[group]={};sim.physics.driven[group]=0;sim.physics.driveVelocity[group]={};state.path=false;state.goal={};}
 void resetTarget(int group,State& state){sim.combat->cancel(group);sim.acquisition[group].target={};state.identity={};state.current={};}
 void assign(int group,State& state){TankExplicitAttack::Target facts;ContactVector at;if(!targets.observe(state.current,facts,at)){sim.combat->cancel(group);sim.tanks[group].modes.flags&=~0x8000u;state.identity={};sim.acquisition[group].target={};return;}sim.combat->assignTarget(group,body(state.current),true,state.automatic,false);}
 void step(int group){
  if(sim.paused||!valid(group)||!sim.actorReady(group)||sim.tanks[group].deployment.active())return;
  const auto* assembly=sim.activation.assembly(group);if(localOnly&&(!assembly||assembly->owner!=sim.playerCarrier.owner))return;
  auto& modes=sim.tanks[group].modes;if(modes.flags&0x0f000000u)return;
  if(!sim.bindAcquisition(group))return;auto& state=get(group);auto& controller=sim.acquisition[group];
  const int slot=sim.tankTargets.find(group);if(slot<0)return;const auto& entry=sim.tankTargets.slots[slot];
  const TankAttackRange range(entry.minimum/256,entry.maximum/256);
  TankOrderPhases::visit(modes.flags,[&](auto phase){
   if(phase==TankOrderPhases::AttackInitialize){const auto event=state.attack.initialize(modes.flags);if(event.snapshot)state.active=state.pending;if(event.cancelMovement)cancelMovement(group,state);if(event.resetTarget)resetTarget(group,state);return;}
   if(phase==TankOrderPhases::AttackActive){TankExplicitAttack::Target facts;ContactVector at;targets.observe(state.active,facts,at);const auto origin=sim.physics.position(sim.level.components.stacks[group].front());const int distance=TankAttackRange::distanceSquared(int32_t(std::trunc((at.x-origin.x)*65536)),int32_t(std::trunc((at.z-origin.z)*65536)));const auto event=state.attack.advance(modes.flags,range,distance,facts);
    if(event.cancelMovement)cancelMovement(group,state);if(event.resetTarget)resetTarget(group,state);
    if(event.requestRoute){const TankAttackRouteBounds bounds(range);state.goal={true,std::trunc(at.x),std::trunc(at.z),0,{true,bounds.minimumSquared,bounds.maximumSquared}};}return;}
   const auto event=modes.stepPhase(phase,(modes.flags&0x1000u)!=0);
   if(event.resetTarget)resetTarget(group,state);if(event.cancelMovement)cancelMovement(group,state);
   if(phase==TankOrderPhases::MoveInitialize)state.move=state.pendingMove;
   if(event.startMovement)state.goal=state.move;
  });
  // Acquisition runs once after all mode handlers, even when several ran.
  controller.reset=[this,group,&state](){sim.combat->cancel(group);state.identity={};state.current={};};
  controller.alive=[this,&state](AcquisitionTarget id){if(id!=state.identity){state.current=capture(id);state.identity=id;}TankExplicitAttack::Target facts;ContactVector at;return targets.observe(state.current,facts,at);};
  controller.assign=[](AcquisitionTarget){};
  controller.clock.flags=modes.flags&0xb0008000u;controller.step([this](){return sim.physics.random();},true);
  modes.flags=(modes.flags&~0x30008000u)|(controller.clock.flags&0x30008000u);
  if(modes.flags&0x4000u){modes.flags=(modes.flags&~0x4000u)|0x8000u;sim.combat->cancel(group);state.current=state.active;state.identity={};controller.target={};state.automatic=false;}else if(modes.flags&0x20000000u)state.automatic=true;
  if(modes.flags&0x8000u)assign(group,state);
  //4b1d20 admits the path after mode/weapon work. Deferred A* is still path400.
  if(modes.flags&0x200u){modes.flags=(modes.flags&~0x200u)|0x400u;const auto goal=state.goal;state.path=false;if(goal.valid&&goal.region.valid()){state.path=sim.drive.requestDestination(group,goal.x,goal.z,goal.radius,true,goal.region,false);if(state.path)sim.ordered[group]=1;}}
  if(modes.flags&0x400u){const auto& order=sim.drive.orders[group];if(!state.path||(!order.searchSerial&&!order.waiting&&order.next>=order.route.size())){const bool reached=state.path&&sim.drive.inArrivalArea(group,state.goal.x,state.goal.z,state.goal.radius,state.goal.region);modes.flags&=~0x400u;modes.flags|=reached?0x1000u:0x800u;state.path=false;}}
  // Callbacks must not retain references into a vector that later grows.
  controller.reset={};controller.alive={};controller.assign={};sim.syncTankCommandFlags(group);
 }
};

void sourceNativeCombatTests(){
 LoadedLevel level("L:0");LevelSimulation sim(level,true);auto& c=level.components;auto& p=sim.physics;auto& drive=sim.drive;auto& combat=*sim.combat;
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};int shooter=-1,victim=-1,gun=-1;
 for(const auto& a:sim.activation.assemblies)for(int id:c.stacks[a.group])if(c.pieces[id].kind==2){if(a.owner==1&&c.pieces[id].variant==16&&shooter<0){shooter=a.group;gun=id;}if(a.owner==0&&c.pieces[id].variant==8)victim=a.group;}
 check(shooter>=0&&victim>=0,"Native combat fixture uses actual original enemy cannon and friendly tank");
 std::fill(p.obstacleAlive.begin(),p.obstacleAlive.end(),false);for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={1,1,1,1};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);
 auto place=[&](int group,double x,double z){const int root=c.stacks[group].front();p.translate(group,ContactVector{x,-p.world.parts[root].bounds[2]/65536.0,z}-p.position(root));for(int id:c.stacks[group])c.pieces[id].pitch=c.pieces[id].roll=c.pieces[id].spinYaw=c.pieces[id].localYaw=c.pieces[id].turn=c.pieces[id].yaw=0;p.states[group]={};p.states[group].grounded=true;};
 const auto assemblies=sim.activation.assemblies;for(const auto& a:assemblies)place(a.group,70+a.group%10,90);for(size_t id=0;id<c.pieces.size();id++)if(c.stacks[c.pieces[id].group].size()==1)place(c.pieces[id].group,90+id%10,90);
 place(shooter,20,20);place(victim,20,35);sim.refresh();const int target=combat.targetMember(victim);
 {SourceNativeCombat native(sim);auto& flags=sim.tanks[shooter].modes.flags;native.step(shooter);native.step(shooter);native.step(shooter);
  check(combat.command(shooter,target,true),"Actor attack enters shared native pending queue");
  check(combat.attacks.size()<=size_t(gun)||combat.attacks[gun].target<0,"Pending explicit request does not assign a weapon before its wrapper visit");
  native.step(shooter);check((flags&0x20000u)&&(flags&0x400u)&&!(flags&0x200u)&&drive.orders[shooter].searchSerial,"Out-of-range attack enters native active path while portable search is deferred");
  check(native.states[shooter].attack.active.actor()==sim.actorOwners.wrapper(victim).slot&&native.states[shooter].active.group==victim,"Wrapper visit copies full pending target and generation-safe root");
  check(drive.searches.count(shooter)&&sim.ordered[shooter],"Internal attack approach grants physical movement without a new public move order");
  const auto start=p.position(c.stacks[shooter].front());bool approached=false;for(int tick=0;tick<600;tick++){drive.advancePlanning(2048,0);drive.step();p.step();sim.refresh();native.step(shooter);const auto delta=p.position(c.stacks[victim].front())-p.position(c.stacks[shooter].front());if(delta.length()<8&&!drive.orders[shooter].searchSerial&&!(flags&0x400u)){approached=true;break;}}
  check(approached&&(p.position(c.stacks[shooter].front())-start).length()>6,"Actual physical enemy reaches recovered attack region and completes approach");
  check(combat.attacks[gun].target>=0&&!combat.attacks[gun].automatic&&(flags&0x20000u),"Approach restores explicit weapon assignment without returning the attack mode to idle");
  const int fired=combat.fired;for(int tick=0;tick<60&&combat.fired==fired;tick++)sim.stepCombatActors();check(combat.fired>fired,"Normal global actor scheduling fires after shared native approach");
  const auto seed=p.randomState,pausedFlags=flags;sim.paused=true;native.step(shooter);check(seed==p.randomState&&flags==pausedFlags,"Pause freezes integrated modes and acquisition RNG");sim.paused=false;
  check(sim.actorDestination(shooter,25,22),"A later real movement command is admitted during explicit attack");native.step(shooter);check(!(flags&0x20000u)&&(flags&0x800000u)&&drive.orders[shooter].searchSerial&&native.states[shooter].goal.x==25,"Later native movement phase replaces explicit attack and restores saved move descriptor");
  check(combat.command(shooter,target,true,false,true),"Forced explicit command retains separate original provenance");native.step(shooter);check(native.states[shooter].attack.active.forced()&&(flags&0x20000u)&&!(flags&0x800000u),"Forced pending packet reaches active state on the wrapper visit");
  const auto heldFlags=flags;sim.tanks[shooter].deployment.flags|=0x80;native.step(shooter);check(flags==heldFlags,"Deployment readiness prevents wrapper combat mode advancement");sim.tanks[shooter].deployment.flags&=0x7f;
  const int radar=tankComposition(c,drive.data,victim).radar;check(p.retireDamagedMember(radar),"Integrated target loss fixture retires real radar");p.flushRemovals();sim.refresh();native.step(shooter);check(flags&0x20000u,"Forced attack retains the same live neutralized wrapper");
  check(combat.command(shooter,combat.targetMember(victim),true),"Unforced request can address the same neutralized target");native.step(shooter);check(!(flags&0x20000u)&&(flags&0x100000u),"Unforced native target completion requests the earlier idle phase for next pass");native.step(shooter);check(!(flags&0x20000u)&&combat.attacks[gun].target<0,"Following idle initialization clears any same-pass pending assignment");
 }
 check(!sim.tankControllerStep&&!combat.pendingOrder&&bool(drive.orderAccepted),"Leaving native combat restores route admission and removes owned callbacks");
 std::cout<<checks<<" integrated source native attack pursuit and completion checks passed\n";
}

void sourceNativeWeaponResetTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level,true);auto& c=level.components;auto& p=sim.physics;auto& combat=*sim.combat;int shooter=-1,gun=-1,victim=-1;
 for(const auto& a:sim.activation.assemblies)for(int id:c.stacks[a.group])if(c.pieces[id].kind==2){if(a.owner==0&&c.pieces[id].variant==2){shooter=a.group;gun=id;}if(a.owner==1&&c.pieces[id].variant==19&&victim<0)victim=a.group;}check(shooter>=0&&victim>=0,"Native reset fixture uses original friendly catapult and hostile flame tank");
 std::fill(p.obstacleAlive.begin(),p.obstacleAlive.end(),false);for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={1,1,1,1};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);
 auto place=[&](int group,double x,double z){const int root=c.stacks[group].front();p.translate(group,ContactVector{x,-p.world.parts[root].bounds[2]/65536.0,z}-p.position(root));for(int id:c.stacks[group])c.pieces[id].pitch=c.pieces[id].roll=c.pieces[id].spinYaw=c.pieces[id].localYaw=c.pieces[id].turn=c.pieces[id].yaw=0;p.states[group]={};p.states[group].grounded=true;};
 for(size_t group=0;group<c.stacks.size();group++)if(!c.stacks[group].empty())place(int(group),75.0+int(group)%10,90);place(shooter,20,20);place(victim,20,30);sim.refresh();const int target=combat.targetMember(victim);SourceNativeCombat native(sim);sim.tankControllerStep=[&](int group){if(group==shooter)native.step(group);};
 for(int tick=0;tick<100&&(gun>=int(combat.modelClocks.size())||!combat.modelClocks[gun].active);tick++)sim.stepCombatActors();check(combat.attacks[gun].clock.firing&&combat.attacks[gun].automatic&&combat.modelClocks[gun].program==0,"Normal wrapper acquisition starts actual catapult firing and its original model program");
 combat.attacks[gun].clock.rate=50000;sim.stepCombatActors();const auto progress=combat.attacks[gun].clock.progress;check(combat.modelClocks[gun].frame>0&&progress!=0,"Interrupt fixture retains a real active animation and fractional firing-clock phase");combat.cancel(shooter);check(!combat.attacks[gun].clock.firing&&combat.attacks[gun].target<0&&combat.modelClocks[gun].program<0&&c.visualMeshes[gun]<0,"Original441260 reset clears firing/target/model together");check(combat.attacks[gun].clock.rate==50000&&combat.attacks[gun].clock.progress==progress,"Weapon reset preserves configured rate and fractional clock staging");
 check(combat.command(shooter,target),"Native player order can retarget the interrupted catapult");native.step(shooter);check(!combat.attacks[gun].clock.firing&&combat.attacks[gun].target>=0&&combat.attacks[gun].clock.progress==progress,"Same-wrapper reset and reassignment cannot retain an invisible old firing cycle");bool restarted=false;for(int tick=0;tick<4&&!restarted;tick++){sim.stepCombatActors();restarted=combat.modelClocks[gun].program==0&&combat.modelClocks[gun].active&&combat.modelClocks[gun].frame==0;}check(restarted&&combat.attacks[gun].clock.firing&&combat.attacks[gun].clock.rate==50000,"Interrupted catapult restarts its original model from frame0 through normal actor scheduling");
 const int manualTarget=combat.attacks[gun].target;combat.cancelAutomatic(shooter);check(combat.attacks[gun].target==manualTarget&&combat.attacks[gun].clock.firing,"Legacy automatic-only reset cannot cancel a maintained manual firing cycle");check(combat.assignTarget(shooter,target,true,true,false),"Internal native automatic assignment shares the same existing target");combat.cancelAutomatic(shooter);check(!combat.attacks[gun].clock.firing&&combat.attacks[gun].target<0&&combat.modelClocks[gun].program<0,"Automatic reset applies the same original firing-bit/model policy");
 for(auto& shot:combat.shots)combat.retireShot(shot);place(shooter,20,20);place(victim,20,22);sim.refresh();combat.attacks[gun].clock.rate=65536;check(combat.command(shooter,combat.targetMember(victim)),"Actual catapult accepts a target inside its recovered six-unit minimum range");native.step(shooter);const auto start=p.position(c.stacks[shooter].front());bool retreated=false;for(int tick=0;tick<700;tick++){sim.drive.advancePlanning(2048,0);sim.drive.step();p.step();sim.refresh();native.step(shooter);const auto distance=SourceWeaponAim::range(p.position(combat.targetMember(victim))-p.position(gun));if(distance>=combat.data.weapons[2].minimum&&distance<=combat.data.weapons[2].maximum&&!(sim.tanks[shooter].modes.flags&0x600u)){retreated=true;break;}}
 check(retreated&&(p.position(c.stacks[shooter].front())-start).length()>3,"Integrated original minimum-range attack physically retreats to a valid firing distance");const int fired=combat.fired;for(int tick=0;tick<120&&combat.fired==fired;tick++)sim.stepCombatActors();check(combat.fired>fired,"Retreated catapult resumes its native firing/animation cycle without a fresh public command");
 std::cout<<checks<<" source native weapon reset, animation restart and minimum-range retreat checks passed\n";
}

void sourceTankDeploymentTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 check(TankDeployment::airVelocity(0,true)==-8192&&TankDeployment::airVelocity(65536)==63898&&TankDeployment::airVelocity(-65536,true)==-72090,"Original airborne tank drag precedes gravity with fixed native factor");
 LoadedLevel level("L:0");LevelSimulation sim(level,true);auto& p=sim.physics;auto& c=level.components;SourceNativeCombat native(sim);
 std::fill(p.obstacleAlive.begin(),p.obstacleAlive.end(),false);for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={1,1,1,1};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);
 for(size_t group=0;group<c.stacks.size();group++)if(!c.stacks[group].empty()){const int root=c.stacks[group].front();p.translate(int(group),ContactVector{75.0+int(group)%10,15,90}-p.position(root));}
 const auto seed=p.randomState;const int before=sim.actors.count,group=sim.deployTankTemplate(0,1,20,20,3);check(group>=0,"Deployment constructs an actual original enemy template");
 auto& state=sim.tanks[group];const int root=c.stacks[group].front();const auto members=c.stacks[group];
 check(p.randomState==seed&&sim.actors.count==before+int(members.size())+1&&p.position(root).x==20&&p.position(root).z==20&&p.position(root).y==20,"Native deployment reserves normal actors and sets absolute root height20");
 check(state.deployment.active()&&state.deployment.remainingDelay==3&&!sim.actorReady(group),"Deployment and requested delay block normal tank control");
 bool protectedAll=true;for(int id:members)protectedAll&=(p.world.parts[id].flags&0x40000u)&&!p.protectedParts[id];check(protectedAll,"Every real component receives native damage protection without freezing portable physics");
 check(state.deploymentFactory==sim.factories.front().source&&state.deploymentTarget.actor()==sim.actorOwners.staticActor(state.deploymentFactory,1).slot&&(state.modes.flags&0xc0010000u)==0xc0010000u,"Enemy deployment seeds the actual local factory root attack and native acquisition flags");
 const int health=c.pieces[root].health.value;DamagePacket damage{{100,0,0,0,0,0,0}};sim.damagePart(root,damage);check(c.pieces[root].health.value==health,"Native deployment damage flag protects the actual constructed body");
 sim.paused=true;const auto flags=state.modes.flags;sim.stepTankDeployment(group);sim.stepTankDelay(group);check(state.modes.flags==flags&&state.deployment.remainingDelay==3&&p.states[group].velocity.y==0,"Pause freezes deployment lift/spin and native delay");sim.paused=false;
 sim.stepTankDelay(group);sim.stepTankDeployment(group);check(state.deployment.remainingDelay==2&&p.states[group].velocity.y==8110/65536.0&&c.pieces[root].spinYaw==34,"Wrapper deployment adds exact lift and yaw while advancing the ordinary delay");
 // Start a clean full descent after separately checking wrapper arithmetic.
 p.states[group].velocity={};for(int id:members)c.pieces[id].spinYaw=0;
 bool descending=false;int ticks=0;for(;ticks<1200&&state.deployment.active();ticks++){const auto previous=p.position(root).y;p.step();sim.stepTankDelay(group);native.step(group);sim.stepTankDeployment(group);descending|=p.position(root).y<previous;}
 check(descending&&ticks<1200&&!state.deployment.active(),"Actual template descends through shared physics and releases deployment on terrain penetration");
 check(p.position(root).y+p.world.parts[root].bounds[2]/65536.0>=-1.0/65536&&p.position(root).y<2,"Landing response leaves the original tracks at the terrain surface");
 protectedAll=false;for(int id:members)protectedAll|=(p.world.parts[id].flags&0x40000u)!=0;check(!protectedAll,"Ground contact clears native deployment protection on every surviving component");
 check(state.deployment.remainingDelay==2&&(state.modes.flags&2u)&&!sim.actorReady(group),"Landing reissues saved delay and same wrapper pass consumes its first tick");
 const auto activeYaw=c.pieces[root].spinYaw;sim.stepTankDeployment(group);check(c.pieces[root].spinYaw==activeYaw,"Completed landing cannot keep spinning or applying lift");
 sim.stepTankDelay(group);sim.stepTankDelay(group);check(state.deployment.remainingDelay==0&&(state.modes.flags&2u),"Native landing countdown retains its zero-reaching wrapper update");sim.stepTankDelay(group);check(!(state.modes.flags&2u)&&sim.actorReady(group),"Following zero-count wrapper pass restores readiness");
 native.step(group);check(native.states[group].attack.active.actor()==state.deploymentTarget.actor()&&native.states[group].active.source==state.deploymentFactory&&(state.modes.flags&0x20000u),"First ready combat visit copies original deployment factory order into shared attack runtime");
 damage={{100,0,0,0,0,0,0}};sim.damagePart(root,damage);check(c.pieces[root].health.value<health,"Landed component resumes normal native damage admission");
 const int count=sim.actors.count;check(sim.deployTankTemplate(0,1,-1,20,0)<0&&sim.deployTankTemplate(0,9,20,20,0)<0&&sim.actors.count==count,"Invalid deployment requests cannot allocate partial templates");
 std::cout<<checks<<" source native tank deployment descent, protection and landing checks passed\n";
}

void sourceNativeFiringTargetTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level,true);auto& c=level.components;auto& p=sim.physics;auto& combat=*sim.combat;int shooter=-1,gun=-1,victim=-1;
 for(const auto& a:sim.activation.assemblies)for(int id:c.stacks[a.group])if(c.pieces[id].kind==2){if(a.owner==0&&c.pieces[id].variant==2){shooter=a.group;gun=id;}if(a.owner==1&&c.pieces[id].variant==19&&victim<0)victim=a.group;}check(shooter>=0&&victim>=0,"Firing target fixture uses original friendly catapult and hostile flame tank");
 std::fill(p.obstacleAlive.begin(),p.obstacleAlive.end(),false);for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={1,1,1,1};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);
 auto place=[&](int group,double x,double z){const int root=c.stacks[group].front();p.translate(group,ContactVector{x,-p.world.parts[root].bounds[2]/65536.0,z}-p.position(root));for(int id:c.stacks[group])c.pieces[id].pitch=c.pieces[id].roll=c.pieces[id].spinYaw=c.pieces[id].localYaw=c.pieces[id].turn=c.pieces[id].yaw=0;p.states[group]={};p.states[group].grounded=true;};for(size_t group=0;group<c.stacks.size();group++)if(!c.stacks[group].empty())place(int(group),75.0+int(group)%10,90);place(shooter,20,20);place(victim,20,30);sim.refresh();SourceNativeCombat native(sim);sim.tankControllerStep=[&](int group){if(group==shooter)native.step(group);};
 for(int tick=0;tick<100&&(gun>=int(combat.attacks.size())||!combat.attacks[gun].clock.firing);tick++)sim.stepCombatActors();auto& attack=combat.attacks[gun];const int first=attack.target;check(attack.clock.firing&&first>=0&&c.pieces[first].kind==2&&attack.wrapper==victim,"Ordinary acquisition starts original catapult cycle against weakest hostile weapon");int engine=-1;for(int id:c.stacks[victim])if(c.pieces[id].kind==1){engine=id;break;}check(engine>=0&&combat.assignTarget(shooter,engine,true,true,false)&&attack.target==first,"Accepted maintenance assignment retains current member during native firing cycle");
 const auto packet=sim.projectilePayload(gun,2);int hits=0;while(c.pieces[first].health.value>=0&&hits++<1000)check(sim.projectileHit(packet,first,true),"Actual catapult damage retires the currently latched enemy weapon");p.flushRemovals();sim.refresh();check(!c.pieces[first].active&&combat.targetMember(victim)==engine&&sim.actorReady(victim),"Destroyed hostile weapon leaves original engine and owned wrapper available");native.step(shooter);check(attack.target==first&&attack.clock.firing,"Wrapper maintenance cannot overwrite firing target after its component dies");const int fired=combat.fired;combat.stepWeapon(gun);check(combat.fired==fired&&attack.target<0&&attack.wrapper<0,"Dead firing target ends its cycle without redirecting a scheduled projectile into the engine");int drain=0;while(attack.clock.firing&&drain++<100)combat.stepWeapon(gun);check(drain<100&&!attack.clock.firing,"Original weapon clock drains the invalid member cycle before replacement");native.step(shooter);check(attack.target==engine&&attack.wrapper==victim,"Next non-firing wrapper visit selects surviving engine normally");const auto progress=attack.clock.progress;check(combat.assignTarget(shooter,engine,true,true,false)&&attack.target==engine&&attack.clock.progress==progress,"Non-firing maintenance preserves fractional firing-clock progress");
 std::cout<<checks<<" native firing-member retention and casualty handoff checks passed\n";
}
