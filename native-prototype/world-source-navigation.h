#pragma once
// Original actor identities and constructor footprints over the live source
// scene. This snapshot is not the portable contact broad phase, and does not
// replace the separately cached native spatial-bucket links.
struct SourceNavigationSnapshot {
 struct Actor {
  WorldActorLedger::Handle handle;NativeNavigationActor state;
  int source=-1;int32_t x=0,z=0;std::array<int32_t,4> bounds{};
  bool currentKnown=false,alternateKnown=true;
 };
 NativeNavigationGrid grid;std::vector<Actor> actors;
 explicit SourceNavigationSnapshot(NativeNavigationGrid ground):grid(std::move(ground)){}
 bool completeCurrent()const{return std::all_of(actors.begin(),actors.end(),[](const auto& a){return a.currentKnown;});}
 bool completeAlternate()const{return completeCurrent()&&std::all_of(actors.begin(),actors.end(),[](const auto& a){return a.alternateKnown;});}
};
inline std::array<int32_t,6> sourceNavigationMeshBounds(const PartMesh& mesh){
 if(mesh.vertices.empty())throw std::runtime_error("Missing original navigation mesh vertices");
 std::array<int32_t,6> out{{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN}};
 for(const auto& v:mesh.vertices){const double point[]{v.x,v.y,v.z};for(int axis=0;axis<3;axis++){const int n=int(std::lround(point[axis]*65536));out[axis*2]=std::min(out[axis*2],n);out[axis*2+1]=std::max(out[axis*2+1],n);}}
 return out;
}
inline SourceNavigationSnapshot sourceNavigationSnapshot(const LevelSimulation& sim,const SourceMissionSystems* systems=nullptr){
 SourceNavigationSnapshot result(sim.navigationGround());const auto& level=sim.level;const auto& p=sim.physics;const auto& c=level.components;
 constexpr uint32_t initial=0x40069c0fu;
 auto fixed=[](double n){return int32_t(std::trunc(n*65536));};
 auto horizontal=[](const std::array<int32_t,6>& bounds){return std::array<int32_t,4>{{bounds[0],bounds[1],bounds[4],bounds[5]}};};
 auto obstacle=[&](int source,int kind)->int{for(size_t i=0;i<p.world.sourceObstacles.size();i++){const auto& b=p.world.sourceObstacles[i];if(b[0]==kind&&b[1]==source)return int(i);}return -1;};
 auto parentedByField=[&](int source){if(!systems||source<0)return false;for(size_t ref=0;ref<systems->fields.fields.size();ref++)if(systems->fields.fields[ref].active&&systems->actors.sources[ref]==source)return true;return false;};
 for(int slot=0;slot<WorldActorLedger::Capacity;slot++){
  const auto& live=sim.actors.slots[slot];if(!live.live)continue;
  SourceNavigationSnapshot::Actor row;row.handle=sim.actors.handle(slot);row.source=live.provenance.source;
  auto& state=row.state;state.nativeClass=live.nativeClass;state.spatialFlags=live.nativeSpatialFlags;
  //These constructors have no graphic node. Other supported live nodes are
  //enabled at construction; their ordinary retirement removes the actor.
  state.hasGraphic=state.nativeClass!=2&&state.nativeClass!=11&&state.nativeClass!=13&&state.nativeClass!=22&&state.nativeClass!=26&&state.nativeClass!=30;
  try {
  for(size_t owner=0;owner<level.activationSetup.players.size()&&owner<state.playerControl.size();owner++)state.playerControl[owner]=level.activationSetup.players[owner].control;
  const int body=sim.actorOwners.bodyForActor(row.handle),group=sim.actorOwners.wrapperForActor(row.handle);
  auto pose=[&](const std::array<int32_t,3>& at,const std::array<int32_t,4>& bounds,uint32_t flags){row.x=at[0];row.z=at[2];row.bounds=bounds;state.flags=flags;row.currentKnown=true;};
  auto fromObstacle=[&](int index,const std::array<int32_t,4>& bounds){if(index<0)return false;const auto& o=p.world.obstacles[index];pose(o.position,bounds,o.flags);if(!p.obstacleAlive[index])state.flags&=~4u;return true;};
  // C/D both return false for carrier/bird. The magnet and compound child
  // actors are parented in their actual constructors, not independent roots.
  if(state.nativeClass==19){NativeActorGeometry geometry;if(sim.nativeLiquidDripGeometry(row.handle,geometry)){pose(geometry.position,horizontal(geometry.bounds),NativeLiquidDripRegistry::constructorFlags);}}
  else if(state.nativeClass==10||state.nativeClass==11){state.flags=4;row.currentKnown=true;}
  else if(state.nativeClass==3||state.nativeClass==14||state.nativeClass==15||(state.nativeClass>=31&&state.nativeClass<=33)){
   state.flags=4;state.parented=true;row.currentKnown=true;
  }else if(state.nativeClass==23){state.flags=initial&~4u;row.currentKnown=true;}
  else if(body>=0&&(state.nativeClass==0||state.nativeClass==9||state.nativeClass==20||state.nativeClass==28)){
   const auto point=p.position(body);row.x=fixed(point.x);row.z=fixed(point.z);state.flags=p.world.parts[body].flags;
   const int root=c.pieces[body].group;state.parented=sim.actors.valid(sim.actorOwners.wrapper(root))||(sim.carrier.attached&&sim.carrier.held>=0&&c.pieces[sim.carrier.held].group==root)||sim.cargoParent(root)>=0||(p.protectedParts[body]&2);
   const auto worker=std::find_if(sim.factorySheep.begin(),sim.factorySheep.end(),[&](const auto& s){return s.piece==body;});if(worker!=sim.factorySheep.end()&&worker->factory>=0)state.parented=true;
   if(state.nativeClass==0){row.bounds=horizontal(p.world.parts[body].bounds);row.currentKnown=true;}
   else if(body<int(c.meshBindings.size())&&c.meshBindings[body]>=0){row.bounds=horizontal(sourceNavigationMeshBounds(level.meshes.parts.at(c.meshBindings[body])));row.currentKnown=true;}
  }else if(state.nativeClass==2&&group>=0&&!c.stacks[group].empty()){
   const auto point=p.position(c.stacks[group].front());row.x=fixed(point.x);row.z=fixed(point.z);state.flags=p.motionRootFlags(group);
   row.bounds=live.nativeTankPoseCommitted?NativeNavigationGrid::tankWrapperBounds:std::array<int32_t,4>{};row.currentKnown=true;
   state.parented=sim.carrier.attached&&sim.carrier.held>=0&&c.pieces[sim.carrier.held].group==group;
  }else if(state.nativeClass==21||state.nativeClass==24){
   const auto part=std::find_if(level.structures.parts.begin(),level.structures.parts.end(),[&](const auto& s){return s.runtime==slot&&s.reader==int(live.provenance.reader)&&s.offset==live.provenance.offset;});
   if(part!=level.structures.parts.end()){
    const auto bounds=state.nativeClass==24?std::array<int32_t,4>{{-0xf333,0xf333,-0xf333,0xf333}}:horizontal(sourceNavigationMeshBounds(level.meshes.parts.at(part->mesh)));
    pose(part->position,bounds,state.nativeClass==24?(initial&0xbff77735u)|0x302700u:(initial&0xbfff77ffu)|0x202300u);if(!part->alive)state.flags&=~4u;
   }
  }else if(state.nativeClass==22){
   const auto gate=std::find_if(level.structures.gates.begin(),level.structures.gates.end(),[&](const auto& g){return int(g.runtime)==slot&&g.offset==live.provenance.offset;});
   if(gate!=level.structures.gates.end()){
    const bool xAxis=(gate->yaw&1023)==0&&(gate->yaw&2047)==0;const int x=xAxis?2*65536:0,z=xAxis?0:65536;
    pose(gate->position,{{-x,x,-z,z}},(initial&0xbfff57ffu)|0x200304u);state.privateWord=gate->state.flags;if(!gate->alive||!gate->state.solid)state.flags&=~4u;
   }
  }else if(state.nativeClass==20){
   const auto powerup=std::find_if(level.scenePowerups.begin(),level.scenePowerups.end(),[&](const auto& item){return item.offset==live.provenance.offset;});
   if(powerup!=level.scenePowerups.end()){
    row.source=powerup->source;fromObstacle(powerup->obstacle,horizontal(sourceNavigationMeshBounds(level.meshes.parts.at(powerup->mesh))));
   }
  }else if(row.source>=0&&row.source<int(level.data.entities.size())){
   const auto& e=level.data.entities[row.source];const int index=obstacle(row.source,state.nativeClass==16?3:1);
   if(state.nativeClass==13){fromObstacle(index,{{-0x3c000,0x3c000,-0x3c000,0x3c000}});}
   else if(state.nativeClass==16){fromObstacle(index,{{-65536,65536,-65536,65536}});}
   else if(state.nativeClass==9||state.nativeClass==17||state.nativeClass==25||state.nativeClass==28){
    if(e.mesh>=0)fromObstacle(index,horizontal(sourceNavigationMeshBounds(level.meshes.parts.at(e.mesh))));
    else if(index>=0&&!e.angles[0]&&!e.angles[2])fromObstacle(index,horizontal(p.world.obstacles[index].bounds));
   }else if(state.nativeClass==30){
    std::array<int32_t,4> bounds{{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN}};int children=0;
    for(const auto& child:level.data.entities)if(child.role==7&&child.parent==row.source&&child.mesh>=0){const auto box=horizontal(sourceNavigationMeshBounds(level.meshes.parts.at(child.mesh)));bounds[0]=std::min(bounds[0],box[0]);bounds[1]=std::max(bounds[1],box[1]);bounds[2]=std::min(bounds[2],box[2]);bounds[3]=std::max(bounds[3],box[3]);++children;}
    if(children==3)fromObstacle(index,bounds);
   }
  }
  if(state.nativeClass==9){
   //488d40/488f80 and the supported resource loader establish byte0=0.
   //Its lifetime belongs to the native actor, including static-to-body pickup.
   //Unsupported constructors remain unknown instead of borrowing sheep state.
   row.alternateKnown=live.nativeResourceCategory>=0;
   if(row.alternateKnown)state.privateWord=uint8_t(live.nativeResourceCategory);
  }
  if(state.nativeClass==1){
   const int shot=sim.combat->shotForActor(row.handle);if(shot>=0){const auto& s=sim.combat->shots[shot];state.flags=(initial&0xbfff7fffu)|0xc0008u;state.privateWord=s.payload.type;row.x=fixed(s.position.x);row.z=fixed(s.position.z);row.currentKnown=state.privateWord!=50&&state.privateWord!=51;row.alternateKnown=row.currentKnown;}
  }
  if(systems&&(state.nativeClass==26||state.nativeClass==27)){
   for(size_t ref=0;ref<systems->fieldOwners.refs.size();ref++){
    const auto& pair=systems->fieldOwners.refs[ref];const bool wrapper=state.nativeClass==26;const auto h=wrapper?pair.wrapper:pair.shell;
    if(h.slot!=slot||h.generation!=row.handle.generation)continue;const auto& field=systems->fields.fields[ref];
    if(field.active){const int radius=field.radius;row.x=fixed(field.origin.x);row.z=fixed(field.origin.z);row.bounds={{-radius,radius,-radius,radius}};state.flags=wrapper?(initial&0xbfff77f5u)|0x202304u:(initial&0xfffff7f5u)|0x40204u;state.parented=!wrapper;row.currentKnown=true;}
   }
   if(state.nativeClass==27)for(const auto h:systems->fieldOwners.orphans)if(h.slot==slot&&h.generation==row.handle.generation){state.flags=(initial&0xfffff7f5u)|0x40204u;row.currentKnown=true;}
  }
  if(state.nativeClass!=1&&state.nativeClass!=26&&state.nativeClass!=27&&parentedByField(row.source))state.parented=true;
  if(row.currentKnown){uint32_t mask=state.mask();if(!row.alternateKnown)mask&=~0xaa000000u;const auto bounds=NativeNavigationGrid::actorRectangle(row.x,row.z,row.bounds);result.grid.stampActor(bounds[0],bounds[1],bounds[2],bounds[3],mask);}
  }catch(const std::exception& error){throw std::runtime_error("Native navigation actor "+std::to_string(slot)+" class "+std::to_string(state.nativeClass)+" source "+std::to_string(row.source)+": "+error.what());}
  result.actors.push_back(row);
 }
 return result;
}
//43f2c0/43f0b0 preflight player-selected movement before admitted-count
//radius and packet dispatch. VM/controller requests have their own semantics.
inline bool sourcePlayerDestinationAdmitted(LevelSimulation& sim,const SourceMissionSystems* systems,int group,double x,double z){
 if(!std::isfinite(x)||!std::isfinite(z)||x<0||z<0||x>=sim.physics.world.dimension||z>=sim.physics.world.dimension)return false;
 const auto composition=tankComposition(sim.level.components,sim.drive.data,group);if(!composition.active)return false;
 const auto actor=sim.actorOwners.wrapper(group);const int privateIndex=sim.actors.nativeTankIndex(actor);if(privateIndex<0)return false;
 const int owner=sim.level.components.pieces[composition.radar].variant;if(owner<0||owner>=int(sim.level.activationSetup.players.size()))return false;
 unsigned weight=0;if(group<int(sim.cargo.size())){const auto& cargo=sim.cargo[group];if(cargo.count<0||cargo.count>int(cargo.members.size()))return false;for(int i=0;i<cargo.count;i++){const int nativeClass=cargo.members[i].type;if(nativeClass<0||nativeClass>255)return false;weight+=NativeNavigationPolicy::attachmentWeight(nativeClass);}}
 auto snapshot=sourceNavigationSnapshot(sim,systems);if(!snapshot.completeCurrent())return false;
 sim.navigationReservations.replaceMasks(snapshot.grid);
 const int tracks=sim.level.components.pieces[composition.tracks].variant;const bool enemy=sim.level.activationSetup.players[owner].control==2;
 return sim.navigationReservations.grid.admit(int(std::trunc(x)),int(std::trunc(z)),tracks,owner,privateIndex,uint8_t(weight),enemy)==NativeNavigationGrid::Admission::Accepted;
}
inline void sourcePointApproachTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(int scenario=0;scenario<5;scenario++){LoadedLevel level("L:0");LevelSimulation sim(level,true);auto& p=sim.physics;auto& d=sim.drive;auto& c=level.components;auto& combat=*sim.combat;const bool authored=scenario==4;const int variant=scenario<2||authored?8:2;int group=-1,gun=-1;for(const auto& a:sim.activation.assemblies)if(a.owner==0&&a.ready)for(int id:c.stacks[a.group])if(c.pieces[id].kind==2&&c.pieces[id].variant==variant){group=a.group;gun=id;}check(group>=0&&gun>=0,"Long point approach uses actual original friendly short-range or artillery assembly");std::unique_ptr<SourceMissionSystems> systems;if(authored)systems=std::make_unique<SourceMissionSystems>(sim);else{std::fill(p.obstacleAlive.begin(),p.obstacleAlive.end(),false);for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={1,1,1,1};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);auto place=[&](int id,double x,double z){const int root=c.stacks[id].front();p.translate(id,ContactVector{x,-p.world.parts[root].bounds[2]/65536.0,z}-p.position(root));for(int body:c.stacks[id])c.pieces[body].pitch=c.pieces[body].roll=c.pieces[body].yaw=c.pieces[body].spinYaw=c.pieces[body].localYaw=c.pieces[body].turn=0;p.states[id]={};p.states[id].grounded=true;};for(size_t id=0;id<c.stacks.size();id++)if(!c.stacks[id].empty())place(int(id),75+int(id)%10*3,90+int(id)/10*3);place(group,20,20);sim.refresh();}
 SourceNativeCombat native(sim,true);sim.tankControllerStep=[&](int candidate){if(candidate==group)native.step(candidate);};sim.physicalInput();for(int pass=0;pass<3;pass++)native.step(group);check(d.select(c.stacks[group].back()),"Actual mobile source tank is selected before fixed-point attack");const int root=c.stacks[group].front();const auto initial=p.position(root);ContactVector point=scenario%2?ContactVector{38.5,0,38.5}:ContactVector{20.5,0,44.5};if(authored){bool found=false;for(const auto& receiver:sim.receivers){const auto& at=level.data.entities[receiver.source].source;if(at[0]==115*65536&&at[2]==67*65536){point={115,p.world.height(115,67)/65536.0,67};found=true;}}check(found,"Long point approach uses the authored land-accessible receiver; the far-right water/tree barrier is covered separately");}
 const auto& weapon=combat.data.weapons[variant];check(SourceWeaponAim::range(point-p.position(gun))>weapon.maximum,"Fixed point begins outside the actual original weapon range");sim.context.kind=0;sim.context.id=-1;sim.context.point=point;sim.attackPending=true;int acknowledgements=0;d.response=[&](int,int event){if(event==1)++acknowledgements;};check(sim.applyContext()&&acknowledgements==1&&native.commands.pendingCount==1,"Long point command enters original publication queue with one response");const auto actor=sim.actorOwners.wrapper(group);sim.paused=true;const auto pauseSeed=p.randomState;sim.step();check((p.position(root)-initial).length()==0&&native.commands.pendingCount==1&&p.randomState==pauseSeed,"Pause retains queued point request without movement or RNG");sim.paused=false;const int fired=combat.fired;bool requested=false,moved=false,completed=false;int tick=0;for(;tick<3000;tick++){d.advancePlanning(2048,0);sim.step();const auto& state=native.get(group);requested|=state.path||d.orders[group].searchSerial||d.orders[group].result==DrivePathResult::Moving;moved|=(p.position(root)-initial).length()>8;const auto flags=sim.tanks[group].modes.flags;completed=(flags&0x1000u)&&!(flags&0x400u)&&!state.path;if(combat.fired>fired&&completed)break;if(d.orders[group].result==DrivePathResult::Failed&&!(flags&0x400u))break;}
 const auto position=p.position(root);const int range=SourceWeaponAim::range(point-p.position(gun));std::cout<<"Point approach scenario "<<scenario<<" weapon "<<variant<<" original "<<authored<<" goal "<<point.x<<","<<point.z<<" ticks "<<tick<<" final "<<position.x<<","<<position.z<<" range "<<range/65536.0<<" fired "<<combat.fired-fired<<" flags "<<std::hex<<sim.tanks[group].modes.flags<<std::dec<<" route "<<int(d.orders[group].result)<<" "<<d.orders[group].next<<"/"<<d.orders[group].route.size()<<"\n";
 check(requested&&moved,"Normal wrapper/path/physics phases actually approach the distant fixed point");check(tick<3000&&completed&&combat.fired>fired,"Actual source tank completes long point approach and fires through normal actor scheduling");check(range>=weapon.minimum&&range<=weapon.maximum,"Completed point approach leaves the actual weapon within its original inclusive range");check(native.get(group).active.fixed&&native.get(group).attack.active.mode()==0&&combat.attacks[gun].target==SourceCombat::PointTargetBase+group&&!combat.attacks[gun].automatic,"Long approach preserves the same fixed point and manual weapon priority");check(!sim.navigationReservations.remembered(actor),"Completed point approach releases its original waypoint reservation");for(auto& shot:combat.shots)combat.retireShot(shot);check(native.requestStop(group),"Long point order accepts normal stop replacement");native.commands.commit();native.consumePackets();native.step(group);check(!combat.hasTarget(SourceCombat::PointTargetBase+group),"Normal stop removes the completed fixed target without a gameplay actor");}
 std::cout<<checks<<" original long-range point attack approach, terrain and firing checks passed\n";
}
inline void sourceFactoryRimRoutingTests(){
 LoadedLevel level("L:0");LevelSimulation sim(level,true);SourceMissionSystems systems(sim,SourceMissionProfile::StoneAge1);systems.audio.point=[](){return ContactVector{};};if(!systems.skipCutscene())throw std::runtime_error("Factory rim fixture enters original gameplay");sim.physicalInput();for(int tick=0;tick<40;tick++){sim.advanceRoutes(512,0);sim.step();}
 auto& d=sim.drive;auto& p=sim.physics;auto& c=level.components;int group=-1;for(const auto& a:sim.activation.assemblies)if(a.owner==0&&d.stats(a.group).active){group=a.group;break;}if(group<0)throw std::runtime_error("Factory rim fixture requires an untouched original starter");const int root=c.stacks[group].front();const auto start=p.position(root);const auto& factory=sim.factories.front();const auto& anchor=p.world.obstacles[factory.obstacle];const ContactVector center{anchor.position[0]/65536.0,anchor.position[1]/65536.0,anchor.position[2]/65536.0};const auto direction=ContactVector{start.x-center.x,0,start.z-center.z}.unit();auto goal=center-direction*6;for(int distance:{6,8,10,12}){goal=center-direction*distance;if(d.clearAt(group,goal.x,goal.z,true))break;}
 std::cout<<"Factory rim route start "<<start.x<<","<<start.z<<" center "<<center.x<<","<<center.z<<" goal "<<goal.x<<","<<goal.z<<"\n";
 if(!d.select(d.stats(group).radar)||!sim.destination(goal.x,goal.z))throw std::runtime_error("Original starter must admit a destination across its Part-o-Matic");bool reached=false;int tick=0;for(;tick<1000&&!reached;tick++){sim.advanceRoutes(1024,0);sim.step();const auto at=p.position(root);reached=std::hypot(at.x-goal.x,at.z-goal.z)<.2;}
 if(!reached){const auto at=p.position(root);const auto& o=d.orders[group];std::cerr<<"Factory rim stopped at "<<at.x<<","<<at.y<<","<<at.z<<" yaw "<<d.heading(group)<<" replans "<<o.replans<<" waiting "<<o.waiting<<" next "<<o.next<<"/"<<o.route.size()<<" free "<<d.freeAt(group,at.x,at.z)<<" solidFree "<<p.solidFree(group)<<" status "<<d.status<<"\n";throw std::runtime_error("Actual original starter must detour around the Part-o-Matic rather than stick at its rim");}
 std::cout<<"1 actual original Part-o-Matic crossing route check passed in "<<tick<<" ticks\n";
}
inline void sourcePlayerDestinationTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 {LoadedLevel level("L:0");LevelSimulation sim(level,true);auto& d=sim.drive;std::vector<int> local;for(const auto& assembly:sim.activation.assemblies)if(assembly.owner==0&&d.stats(assembly.group).active)local.push_back(assembly.group);check(local.size()>=2&&!sim.playerDestinationAdmission,"Source fixture starts with original friendly pair and no dangling mission admission callback");const int a=local[0],b=local[1];
  {SourceMissionSystems systems(sim);SourceNativeCombat native(sim);check(bool(sim.playerDestinationAdmission),"Actual mission lifetime binds player packet preflight");auto snapshot=sourceNavigationSnapshot(sim,&systems);int x=-1,z=-1;for(const auto& row:snapshot.actors)if(row.state.nativeClass==28&&!row.state.parented){const auto bounds=NativeNavigationGrid::actorRectangle(row.x,row.z,row.bounds);for(int xx=bounds[0];xx<=bounds[1]&&x<0;xx++)for(int zz=bounds[2];zz<=bounds[3];zz++)if(snapshot.grid.contains(xx,zz)&&(snapshot.grid.mask(xx,zz)&0xf0000u)==0x10000u&&sourcePlayerDestinationAdmitted(sim,&systems,a,xx,zz)&&sourcePlayerDestinationAdmitted(sim,&systems,b,xx,zz)){x=xx;z=zz;break;}if(x>=0)break;}
   check(x>=0,"Actual original crate provides an admissible weighted native destination cell");const auto actorA=sim.actorOwners.wrapper(a),actorB=sim.actorOwners.wrapper(b);sim.navigationReservations.claim(actorB,x,z);check(!sourcePlayerDestinationAdmitted(sim,&systems,a,x,z)&&sourcePlayerDestinationAdmitted(sim,&systems,b,x,z),"Player admission refuses a foreign private reservation while accepting the same actor's reservation");sim.navigationReservations.release(actorB);
   sim.cargo.resize(level.components.stacks.size());const std::array<int,6> bounds{{-16384,16384,-32768,32768,-16384,16384}};const auto tracks=sim.physics.world.parts[tankComposition(level.components,d.data,a).tracks].bounds;
   for(int id=0;id<3;id++)check(sim.cargo[a].attach(1000+id,28,0x80000000u,0,0,bounds,tracks),"Shared original cargo constructor supplies three capacity units for packet preflight");
   check(!sourcePlayerDestinationAdmitted(sim,&systems,a,x,z)&&sourcePlayerDestinationAdmitted(sim,&systems,b,x,z),"Actual weighted-cell preflight sums native attachment cost rather than tank power or weapon load");
   check(d.select(d.stats(a).radar)&&d.selectClick(d.stats(b).radar,true),"Actual selection retains first-selected response anchor and second mobile member");std::vector<std::pair<int,int>> sounds;int responseRank=-1;d.response=[&](int group,int event){sounds.push_back({group,event});if(event==3)responseRank=sim.tankResponseRank(group,event);};sim.tankStatus(a)->setRank(5);sim.tankStatus(b)->setRank(1);
   check(sim.commandSelectedMove(x,z)&&d.searches.empty()&&native.commands.pendingCount==1&&native.commands.pending[0].packet.actor()==actorB.slot&&native.commands.pending[0].packet.word(9)==0,"Point-aware mixed admission dispatches only the eligible tank with native single-member zero radius");check(sounds==std::vector<std::pair<int,int>>{{a,3}}&&responseRank==1&&sim.movementResponseRank==-1,"One player gesture retains its first-selected audio anchor and restores scoped rank state");
   const auto masks=sim.navigationReservations.grid.masks;const auto claims=sim.navigationReservations.grid.reservations;const auto unknown=sim.actors.allocate();check(!sourcePlayerDestinationAdmitted(sim,&systems,b,x,z)&&sim.navigationReservations.grid.masks==masks&&sim.navigationReservations.grid.reservations==claims,"Incomplete actor snapshots refuse before replacing live masks or reservations");sim.actors.release(unknown);
   check(!sourcePlayerDestinationAdmitted(sim,&systems,b,-1,z)&&!sourcePlayerDestinationAdmitted(sim,&systems,b,127,z)&&!sourcePlayerDestinationAdmitted(sim,&systems,b,std::numeric_limits<double>::quiet_NaN(),z),"Player adapter rejects invalid coordinates before native byte indexing");
   sim.navigationReservations.claim(actorA,107,89);check(!sourcePlayerDestinationAdmitted(sim,&systems,b,107,89)&&sim.actorDestination(b,107,89),"Original VM/controller packet path remains separate from player destination preflight");sim.navigationReservations.release(actorA);
  }check(!sim.playerDestinationAdmission,"Mission teardown removes its player admission callback");
 }
 {LoadedLevel level("L:0");LevelSimulation sim(level,true);SourceMissionSystems systems(sim,SourceMissionProfile::StoneAge1);systems.audio.point=[](){return ContactVector{100,3,100};};check(systems.skipCutscene()>0&&systems.control,"Actual starting-pair fixture completes the original briefing");sim.physicalInput();for(int tick=0;tick<40;tick++){sim.advanceRoutes(256,0);sim.step();}auto& d=sim.drive;std::vector<int> local;for(const auto& assembly:sim.activation.assemblies)if(assembly.owner==0&&d.stats(assembly.group).active)local.push_back(assembly.group);check(local.size()==2&&d.select(d.stats(local[0]).radar)&&d.selectClick(d.stats(local[1]).radar,true),"Both untouched original starting tanks are selected together");
  for(int group:local)if(!sourcePlayerDestinationAdmitted(sim,&systems,group,107,89)){const auto snapshot=sourceNavigationSnapshot(sim,&systems);std::cout<<"Starting-pair native admission refused group "<<group<<" mask "<<std::hex<<snapshot.grid.mask(107,89)<<std::dec<<" reservation "<<sim.navigationReservations.grid.reservation(107,89)<<"\n";for(const auto& row:snapshot.actors){const auto bounds=NativeNavigationGrid::actorRectangle(row.x,row.z,row.bounds);if(row.state.mask()&&107>=bounds[0]&&107<=bounds[1]&&89>=bounds[2]&&89<=bounds[3])std::cout<<"Admission contributor actor "<<row.handle.slot<<" class "<<row.state.nativeClass<<" source "<<row.source<<" mask "<<std::hex<<row.state.mask()<<std::dec<<"\n";}}
  std::array<uint64_t,2> previousSearch{{d.orders[local[0]].searchSerial,d.orders[local[1]].searchSerial}};int acknowledgements=0;d.response=[&](int,int event){if(event==3)++acknowledgements;};sim.context.kind=0;sim.context.point={107,sim.physics.world.height(107,89)/65536.0,89};check(sim.applyContext()&&acknowledgements==1,"Actual starting-pair movement near receiver button passes shared native preflight with one command response");
  const auto radius=TankDrive::selectionRadius(2);for(size_t i=0;i<local.size();i++){const int group=local[i];check(d.orders[group].searchSerial==previousSearch[i]&&systems.nativeCombat->commands.contains([&](const auto& command){return command.player&&command.packet.actor()==sim.actorOwners.wrapper(group).slot&&command.packet.word(9)/256.0==radius;}),"Each admitted original starting tank receives the original group region");}
  std::array<bool,2> reached{};bool complete=false;for(int tick=0;tick<1200&&!complete;tick++){sim.advanceRoutes(512,0);sim.step();for(size_t i=0;i<local.size();i++)reached[i]=reached[i]||((sim.tanks[local[i]].modes.flags&0x1000u)&&!(sim.tanks[local[i]].modes.flags&0x400u));complete=reached[0]&&reached[1];}
  for(int group:local){const auto point=sim.physics.position(level.components.stacks[group].front());std::cout<<"Starting-pair route group "<<group<<" at "<<point.x<<","<<point.z<<" flags "<<std::hex<<sim.tanks[group].modes.flags<<std::dec<<"\n";}
  check(complete&&acknowledgements==1,"Both untouched original starting tanks physically complete their admitted group-region move without repeated command audio");
 }
 std::cout<<checks<<" original player destination admission and actual starting-pair route checks passed\n";
}
//Generation-safe descriptor storage over the distinct native path96 registry.
//The original allocator resets selected fields of a reused descriptor rather
//than zeroing its entire storage. Native tank IDs still own reservation cells.
struct SourceNativePathDescriptors {
 struct Record {WorldActorLedger::Handle actor;uint64_t allocation=0;NativePathDescriptor path;NativeGridPath::Result result;};
 LevelSimulation& sim;std::array<Record,96> records{};NativePathScheduler scheduler;NativeGridPath solver;std::shared_ptr<void> commandLifetime=std::make_shared<int>(0);
 explicit SourceNativePathDescriptors(LevelSimulation& s):sim(s),solver(s.level.def.dimension,s.level.def.dimension){if(sim.actors.nativePathRetiring)throw std::runtime_error("Native path buffer retirement already bound");sim.actors.nativePathRetiring=[this](auto actor,int index){if(index<0||index>=int(records.size()))throw std::runtime_error("Native path retirement descriptor outside registry");auto& row=records[index];if(!NativePhysicalLinks::same(row.actor,actor)||row.allocation!=sim.actors.nativePathGenerations[index])return;std::vector<NativePathDescriptor::Cell>().swap(row.path.nodes);row.result={};row.actor={};row.allocation=0;};}
 SourceNativePathDescriptors(const SourceNativePathDescriptors&)=delete;
 SourceNativePathDescriptors& operator=(const SourceNativePathDescriptors&)=delete;
 ~SourceNativePathDescriptors(){commandLifetime.reset();sim.actors.nativePathRetiring={};}
 Record* lookup(int index){
  if(index<0||index>=int(records.size()))return nullptr;const auto owner=sim.actors.nativePaths[index];if(sim.actors.nativePathIndex(owner)!=index)return nullptr;
  auto& row=records[index];const auto allocation=sim.actors.nativePathGenerations[index];if(row.actor.slot!=owner.slot||row.actor.generation!=owner.generation||row.allocation!=allocation){row.actor=owner;row.allocation=allocation;row.path.reset(true);row.result={};}return &row;
 }
 Record* forActor(WorldActorLedger::Handle actor){const int index=sim.actors.nativePathIndex(actor);auto* row=lookup(index);return row&&row->actor.slot==actor.slot&&row->actor.generation==actor.generation?row:nullptr;}
 //Adopt current constructor allocations once when exposing native services.
 //The retained callback itself is read-only, including command preflight. New
 //unadopted allocations refuse until their existing constructor lookup runs.
 LevelSimulation::NativeTankCommandServices tankCommandServices(){for(int index=0;index<int(records.size());index++)lookup(index);LevelSimulation::NativeTankCommandServices services;services.source=&sim;services.owner=commandLifetime;const auto owner=services.owner;services.path=[this,owner](auto actor)->NativePathDescriptor*{if(owner.expired()||!sim.actors.valid(actor))return nullptr;const int index=sim.actors.nativePathIndex(actor);if(index<0||index>=int(records.size()))return nullptr;auto& row=records[index];return NativePhysicalLinks::same(row.actor,actor)&&row.allocation==sim.actors.nativePathGenerations[index]?&row.path:nullptr;};return services;}
 bool request(int group,int32_t x,int32_t z,int32_t minimumSquared,int32_t maximumSquared,bool fresh){
  if(sim.paused||minimumSquared<0||maximumSquared<0||group<0||group>=int(sim.level.components.stacks.size())||sim.level.components.stacks[group].empty())return false;
  auto* row=forActor(sim.actorOwners.wrapper(group));if(!row)return false;const auto at=sim.physics.position(sim.level.components.stacks[group].front());
  row->path.minimumSquared=minimumSquared;row->path.maximumSquared=maximumSquared;row->path.request(int32_t(std::trunc(at.x*65536)),int32_t(std::trunc(at.z*65536)),x,z,fresh);row->result={};return true;
 }
 bool cancel(WorldActorLedger::Handle actor){auto* row=forActor(actor);if(!row)return false;row->path.cancel();return true;}
 bool supported(const Record& row)const{return row.path.start[0]>0&&row.path.start[1]>0&&row.path.start[0]<solver.width&&row.path.start[1]<solver.height&&row.path.goal[0]<solver.width&&row.path.goal[1]<solver.height;}
 //Unrepresented input cannot turn into a false NoRoute result. Leave that
 //descriptor pending, and continue any other supported work in registry order.
 template<class Random> int step(const SourceNavigationSnapshot& snapshot,Random random){
  if(sim.paused||!snapshot.completeAlternate())return 0;
  return scheduler.step([&](){sim.navigationReservations.replaceMasks(snapshot.grid);},[&](int index)->uint8_t*{auto* row=lookup(index);return row&&supported(*row)?&row->path.flags:nullptr;},[&](int index,int mode){
   auto& row=*lookup(index);const int group=sim.actorOwners.wrapperForActor(row.actor);if(group<0)return false;const auto stats=tankComposition(sim.level.components,sim.drive.data,group);if(!stats.active)return false;
   const int owner=sim.level.components.pieces[stats.radar].variant;const int privateIndex=sim.actors.nativeTankIndex(row.actor);if(owner<0||owner>=int(sim.level.activationSetup.players.size())||privateIndex<0)return false;
   unsigned weight=0;if(group<int(sim.cargo.size())){const auto& cargo=sim.cargo[group];if(cargo.count<0||cargo.count>int(cargo.members.size()))return false;for(int i=0;i<cargo.count;i++){const int type=cargo.members[i].type;if(type<0||type>255)return false;weight+=NativeNavigationPolicy::attachmentWeight(type);}}
   const int tracks=sim.level.components.pieces[stats.tracks].variant;row.result=nativeSolveDescriptor(row.path,solver,sim.navigationReservations.grid,tracks,owner,privateIndex,uint8_t(weight),sim.level.activationSetup.players[owner].control==2,mode!=0,random);return row.result.ready();
  });
 }
 //Native4a29a0 scheduler path: refresh only the actor layer of the genuine
 //bound navigation grid, then solve from canonical wrapper/private inputs.
 //An unresolved candidate stays pending; it cannot become a false NoRoute.
 template<class Random> int stepNative(LevelSimulation::NativeResourceStartupContext& context,Random random,std::string* failure=nullptr){
  LevelSimulation::NativeNavigationActorPlan actors;if(!sim.prepareNativeNavigationActors(context,actors,failure))return 0;struct Facts {int tracks=-1,owner=255,index=-1;uint8_t weight=0;bool enemy=false;};std::array<Facts,96> facts{};
  return scheduler.step([&](){sim.commitNativeNavigationActors(context,actors);},[&](int index)->uint8_t*{auto* row=lookup(index);if(!row||!supported(*row))return nullptr;if(!(row->path.flags&0x10u)&&(row->path.flags&9u)){const int group=sim.nativeTankCommandOwner(context,row->actor);WorldActorLedger::Handle track;if(group<0||!sim.tanks[group].attachment.known||!sim.nativeTankFirstTrack(row->actor,track)||track.slot<0){if(failure)*failure="native path track/owner";return nullptr;}const int body=sim.actorOwners.bodyForActor(track);auto& input=facts[index];if(body<0||!sim.nativeTankCargoWeight(group,input.weight)){if(failure)*failure="native path cargo";return nullptr;}input.tracks=sim.level.components.pieces[body].variant;input.owner=sim.tanks[group].attachment.owner;input.index=sim.actors.nativeTankIndex(row->actor);if(NativeNavigationPolicy::movementClass(input.tracks)<0||input.index<0)return nullptr;for(const auto& player:sim.level.activationSetup.players)if(player.owner==input.owner)input.enemy=player.control==2;}return &row->path.flags;},[&](int index,int mode){auto& row=*lookup(index);const auto& input=facts[index];row.result=nativeSolveDescriptor(row.path,solver,sim.navigationReservations.grid,input.tracks,input.owner,input.index,input.weight,input.enemy,mode!=0,random);return row.result.ready();});
 }
 int stepNative(LevelSimulation::NativeResourceStartupContext& context,std::string* failure=nullptr){return stepNative(context,[this](){return NativeWeaponTailRandom::draw(sim.physics.randomState);},failure);}

};
//425bb0 ordered simulation host. All stages use existing canonical services;
//context/mission callbacks are explicit host bindings, never absent no-ops.
struct SourceNativeWorldFrame {
 using Sim=LevelSimulation;using Context=Sim::NativeResourceStartupContext;
 enum Stage {Unavailable=-1,Graphics,Actors,TankReset,Physical,Shake,Navigation,Effects,Transforms,Scenery,Interface,Mission,Complete};
 Sim& sim;Context& context;SourceNativePathDescriptors& paths;std::weak_ptr<void> owner,pathOwner;
 Sim::NativeActorClassVisits visits;Sim::NativePhysicalRootMotion physical;Sim::NativeComponentRemovalServices removal;Sim::NativeCarrierAttachmentServices carry;Sim::NativeTankRetirementServices retirement;
 Sim::NativePhysicalEnvironmentRead environment;Sim::NativePhysicalEnvironmentEmit environmentEmit;
 std::function<bool()> interfaceStep,missionStep;NativeGraphicAnimationPhase::Plan graphics;
 Stage stage=Unavailable;Sim::NativePhysicalFrameStage physicalStage=Sim::PhysicalFrameUnavailable;int unresolved=-1,solved=0;std::string failure;
 SourceNativeWorldFrame(Sim& s,Context& c,SourceNativePathDescriptors& p,Sim::NativeActorClassVisits actors,Sim::NativePhysicalRootMotion motion,Sim::NativeComponentRemovalServices remove,Sim::NativeCarrierAttachmentServices attach,Sim::NativePhysicalEnvironmentRead input,std::function<bool()> ui,std::function<bool()> mission):sim(s),context(c),paths(p),owner(c.clockLifetime),pathOwner(p.commandLifetime),visits(std::move(actors)),physical(std::move(motion)),removal(std::move(remove)),carry(std::move(attach)),environment(std::move(input)),interfaceStep(std::move(ui)),missionStep(std::move(mission)){}
 template<class Envelope,class Packet> bool step(NativeCommandQueue<Envelope>& queue,Packet extract){
  stage=Unavailable;unresolved=-1;solved=0;failure.clear();physicalStage=Sim::PhysicalFrameUnavailable;
  if(sim.paused||sim.bodyDynamics!=Sim::BodyDynamics::NativeConstructor||context.source!=&sim.level||context.frameActorSource||!context.clockLifetime||owner.lock()!=context.clockLifetime||pathOwner.lock()!=paths.commandLifetime||&paths.sim!=&sim||visits.source!=&sim||visits.owner.lock()!=context.clockLifetime||!physical||!environment||!interfaceStep||!missionStep||!context.actorClassPhaseKnown||!context.physicalPhaseKnown)return false;
  stage=Graphics;if(!sim.stepNativeGraphicAnimation(context,graphics))return false;
  stage=Actors;if(!sim.stepNativeActorClassFrame(context,queue,extract,sim.nativeCarrierPacketReceipt(context),visits,&unresolved))return false;
  stage=TankReset;if(!sim.resetNativeTankDamageAccumulators(context))return false;
  stage=Physical;if(!sim.stepNativePhysicalFrame(context,physical,environment,environmentEmit,&removal,&carry,&retirement,&physicalStage,&unresolved))return false;
  stage=Shake;sim.cameraShake.step();
  stage=Navigation;solved=paths.stepNative(context,&failure);if(!failure.empty())return false;
  stage=Effects;if(!sim.stepNativeSharedTransientFrame(context))return false;
  stage=Transforms;if(!sim.nativeSharedActorTransformTick(context)())return false;
  stage=Scenery;if(!sim.flushNativeSharedSceneryDeaths(context))return false;
  stage=Interface;if(!interfaceStep())return false;
  stage=Mission;if(!missionStep())return false;
  stage=Complete;return true;
 }
};
inline void sourceNativeWeapon16BatchTests(LevelSimulation& sim,LevelSimulation::NativeResourceStartupContext& context){
 using Sim=LevelSimulation;using Launch=NativePreciseProjectileLaunch;using Vec=Launch::Vec;int checks=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 auto world=NativeActorCachedPose::identity();world[3]=10*65536;world[7]=20*65536;world[11]=30*65536;Vec point{10*65536,21*65536,40*65536};const auto launch=Launch::prepare(world,{0,65536,65536},&point,-8192,65536,8*65536,2*65536);
 check(launch.position==Vec{10*65536,21*65536,30*65536+8190}&&launch.velocity==Vec{0,0,65538}&&launch.life==9,"Original precision1 launch subtracts saved minZ and one velocity step after independently rounded local translation");
 check(launch.muzzlePosition==Vec{10*65536,20*65536,32*65536}&&launch.muzzleVelocity==Vec{0,0,65536},"Source4a62e0 muzzle uses saved maxZ and APPLIED forward vector independently of projectile local Y/Z");
 point={10*65536,21*65536,31*65536};const auto zero=Launch::prepare(world,{0,65536,65536},&point,-8192,65536,8*65536,0);check(zero.position==point&&zero.velocity==Vec{}&&zero.life==1,"Source zero-distance launch retains the exact muzzle and uses lifetime1");
 point={13*65536,25*65536,31*65536};const auto diagonal=Launch::prepare(world,{0,65536,65536},&point,-8192,65536,8*65536,0);check(diagonal.velocity==Vec{39321,52428,0},"Source velocity scales original delta by one rounded speed/distance ratio, independently of normalized minZ direction");
 const auto fallback=Launch::prepare(world,{0,65536,65536},nullptr,-8192,65536,8*65536,0);check(fallback.position==Vec{655360,1384366,1974843}&&fallback.velocity==Vec{0,-9269,64883}&&fallback.life==9,"Invalid target follows original weapon-range/APPLIED-forward fallback without aim jitter");
 const auto weapon=sim.actors.handle(97);const auto parent=sim.physicalLinks.parent(weapon);auto* pose=sim.nativeBodyContactPose(weapon);check(sim.actors.valid(parent)&&pose&&sim.level.components.pieces[sim.actorOwners.bodyForActor(weapon)].variant==16,"Batch fixture uses the actual observed L:0 native cannon owner");
 auto firing=context.weaponFiring[weapon.slot];firing.currentTarget.bytes.fill(0);const auto at=pose->pose.world;const Vec target{at[3],at[7]+65536,at[11]+6*65536};for(int axis=0;axis<3;axis++)for(int byte=0;byte<4;byte++)firing.currentTarget.bytes[axis*4+byte]=uint8_t(uint32_t(target[axis])>>(byte*8));
 Sim::NativeWeaponTargetServices targets;targets.retirementByte=sim.nativeActorRetirementReader(context);const auto random=sim.physics.randomState;const auto revision=context.clocks->revision;const int actors=sim.actors.count,graphics=context.graphics.count,effects=context.transients.count;const int actorHead=sim.actors.freeHead,graphicHead=context.graphics.freeHead,effectHead=context.transients.freeHead,cursor=sim.combat->shotCursor;Sim::NativeWeapon16Batch batch;
 check(sim.prepareNativeWeapon16Batch(context,parent,weapon,3,pose->pose,firing,targets,batch)&&batch.emissions.size()==3,"Real native batch admission supports all firing events with original prospective global/private/graphic/effect free lists");
 for(size_t i=0;i<batch.emissions.size();i++){const auto& emission=batch.emissions[i];check(emission.projectile&&emission.muzzle&&emission.shot.type==11&&emission.shot.body.model==193&&emission.effect.model==635&&emission.effect.clocks.sprite.sequence==38,"Each source420060 callback stages genuine type11/model193 and kind5(1)/sequence38 muzzle constructors");check(emission.shot.body.pose.world==NativeActorCachedPose::Matrix{}&&emission.shot.body.pose.previousWorld==NativeActorCachedPose::Matrix{}&&(emission.shot.body.privateData[12]&1u)&&emission.shot.body.physics==sim.combat->data.types[11].physics&&(emission.shot.body.flags&0x200000u)&&!(emission.shot.body.flags&0x8000u),"Native launch changes only source logical XYZ/velocity/private lifetime/flags without an early491540 cached-pose update");if(i)check(emission.shot.actorSlot!=batch.emissions[i-1].shot.actorSlot&&emission.shot.shotSlot!=batch.emissions[i-1].shot.shotSlot&&emission.shot.graphicSlot!=batch.emissions[i-1].effect.graphicSlot,"Later source callbacks own distinct actual actor/private/graphic allocations after prior muzzle allocation");}
 check(sim.actors.count==actors&&context.graphics.count==graphics&&context.transients.count==effects&&sim.actors.freeHead==actorHead&&context.graphics.freeHead==graphicHead&&context.transients.freeHead==effectHead&&sim.combat->shotCursor==cursor&&context.clocks->revision==revision&&sim.physics.randomState==random,"Complete batch admission leaves canonical pools private cursor clocks and RNG untouched");
 auto savedGraphics=std::make_unique<NativeGraphicPool>(context.graphics);context.graphics.count=int(context.graphics.records.size());context.graphics.freeHead=-1;auto unknown=firing;unknown.currentTarget.bytes[12]=2;const bool full=sim.prepareNativeWeapon16Batch(context,parent,weapon,2,pose->pose,unknown,{},batch);context.graphics=*savedGraphics;check(full&&batch.emissions.size()==2&&std::none_of(batch.emissions.begin(),batch.emissions.end(),[](const auto& event){return event.projectile||event.muzzle;}),"Original projectile capacity failure skips aim resolution and muzzle allocation for every callback");
 context.transients.freeHead=-1;const bool noMuzzle=sim.prepareNativeWeapon16Batch(context,parent,weapon,2,pose->pose,firing,targets,batch);context.transients.freeHead=effectHead;check(noMuzzle&&std::all_of(batch.emissions.begin(),batch.emissions.end(),[](const auto& event){return event.projectile&&!event.muzzle;}),"Native effect-pool exhaustion retains successful projectiles while skipping only muzzle presentation");
 const bool known=context.transientFlagsKnown[effectHead];context.transientFlagsKnown[effectHead]=false;batch.consumed=71;const bool refused=sim.prepareNativeWeapon16Batch(context,parent,weapon,2,pose->pose,firing,targets,batch);context.transientFlagsKnown[effectHead]=known;check(!refused&&batch.consumed==71&&sim.actors.count==actors&&context.graphics.count==graphics&&context.transients.count==effects&&sim.physics.randomState==random,"Unknown retained muzzle state refuses before any live constructor or partial batch publication");
 std::cout<<checks<<" native precision1 launch and actual cannon allocation-order batch checks passed\n"<<std::flush;
}
inline void sourceNativeWorldFrameIntegrationTests(LevelSimulation& sim,LevelSimulation::NativeResourceStartupContext& context,SourceNativePathDescriptors& paths,LevelSimulation::NativeActorClassVisits visits,LevelSimulation::NativePhysicalRootMotion motion,LevelSimulation::NativeComponentRemovalServices removal,LevelSimulation::NativeCarrierAttachmentServices carry){
 sourceNativeWeapon16BatchTests(sim,context);
 using Sim=LevelSimulation;using Frame=SourceNativeWorldFrame;int checks=0,uiVisits=0,missionVisits=0,flagReads=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 //The existing cold-scene fixture has completed one physical prefix. Its
 //suffix protocol tests deliberately altered timing; resume from that first
 //completed suffix, rather than claiming those injected values are a save.
 context.physicalPhase=0x155;
 std::vector<WorldSoundEvent> sounds;const auto previousSound=sim.physics.sound;struct RestoreSound {LevelSimulation& sim;decltype(previousSound) previous;~RestoreSound(){sim.physics.sound=previous;}} restoreSound{sim,previousSound};sim.physics.sound=[&](const WorldSoundEvent& event){sounds.push_back(event);if(previousSound)previousSound(event);};
 SourceMissionSystems mission(sim,SourceMissionProfile::StoneAge1,&context);sim.physicalInput();
 check(mission.nativeCombat&&sim.missionStep&&sim.physicalControls&&sim.contextMarkers,"Real ordered L:0 frame owns actual campaign VM, published command queue and existing host input interface");
 uint8_t environment=0; //Explicit cold689000 input profile; not a warm-state fallback.
 Frame frame(sim,context,paths,std::move(visits),std::move(motion),std::move(removal),std::move(carry),[&](uint8_t& value){++flagReads;value=environment;return true;},[&](){++uiVisits;return sim.stepContextInterface();},[&](){++missionVisits;sim.missionStep();return true;});
 const auto extract=[](const auto& command){return command.packet;};auto& queue=mission.nativeCombat->commands;
 struct Field {WorldActorLedger::Handle actor,shell;std::array<int32_t,6> nominal;int32_t radius;int16_t yaw;};std::vector<Field> fields;
 for(const auto& pair:mission.fieldOwners.refs)if(sim.actors.valid(pair.wrapper)){auto* root=sim.nativeProtectionContactPose(pair.wrapper);auto* shell=sim.nativeProtectionContactPose(pair.shell);check(root&&shell,"Actual campaign field retains both canonical runtime pose owners");const auto before=*root;const auto beforeShell=*shell;const auto clock=*sim.nativeKnownActorTransformClock(pair.shell);const auto random=sim.physics.randomState;const auto bounds=*sim.nativeContactBounds.local(pair.wrapper);check(sim.stepNativeProtectionPhysicalMotion(context,pair.wrapper,true)&&Sim::sameNativeReceiverPose(root->pose,before.pose)&&root->flags==before.flags&&root->velocity==before.velocity&&root->nominal==before.nominal&&root->radius==before.radius&&Sim::sameNativeReceiverPose(shell->pose,beforeShell.pose)&&*sim.nativeContactBounds.local(pair.wrapper)==bounds&&sim.physics.randomState==random&&sim.nativeKnownActorTransformClock(pair.shell)->remainingMode==clock.remainingMode,"Held protection pose preflight leaves actual family, bounds, force, RNG and independent scale clock unchanged");fields.push_back({pair.wrapper,pair.shell,root->nominal,root->radius,shell->pose.angles[1]});}
 check(!fields.empty(),"Full original campaign creates genuine runtime forcefields rather than suppressing their records");
 const std::vector<uint8_t> background(size_t(NativeIndexedFramebuffer::pitch)*NativeIndexedFramebuffer::height,17);auto framebuffer=std::make_shared<NativeIndexedFramebuffer>(background);
 check(sim.bindNativeGraphicFramebuffer(context,framebuffer)&&sim.initializeNativeTerrainDirtyQueue(context)&&sim.initializeNativeImmediateTriangles(context),"Ordered real scene binds original indexed target and old-frame terrain restoration");
 const auto terrainCells=sim.nativePackedTerrainCellServices(context,sim.nativeTerrainMetadata(context));const auto terrain=sim.nativeProjectedTerrainServices(context,terrainCells);auto& view=*context.graphicView;const std::array<int,4> rectangle{view.word(8),view.word(0xa),view.word(8)+view.word(0x14),view.word(0xa)+view.word(0x16)};
 check(terrainCells.bound&&terrain.bound&&terrain.ready(view,rectangle),"Ordered real scene uses actual native terrain materials shapes and era resources");terrain.draw(view,rectangle);context.drawQueues->reset();std::string initialRenderFailure;if(!sim.emitNativeGraphicFrame(context,false,&initialRenderFailure))throw std::runtime_error("Initial campaign runtime graphic frame: "+initialRenderFailure);const auto pixels=sim.nativeRendererDrawQueueServices(context);check(pixels.bound&&sim.drainNativeDrawQueues(context,pixels),"Primed campaign scene draws actual runtime fields, actors, scenery, liquids and shadows over native terrain");
 const auto initialClass=context.actorClassPhase;const auto initialPhysical=context.physicalPhase;
 sim.paused=true;check(!frame.step(queue,extract)&&frame.stage==Frame::Unavailable&&!uiVisits&&!missionVisits&&!flagReads&&context.actorClassPhase==initialClass&&context.physicalPhase==initialPhysical,"Pause prevents every ordered stage, commands and both global phases");sim.paused=false;
 for(int tick=0;tick<21;tick++){
  std::string eraseFailure;if(!sim.eraseNativeGraphicFrame(context,false,nullptr,&eraseFailure))throw std::runtime_error("Ordered campaign erasure tick="+std::to_string(tick)+" "+eraseFailure);check(sim.drainNativeDirtyTerrain(context,terrainCells),"Repeated native frame restores real terrain beneath previous object and shadow bounds");context.drawQueues->reset();queue.commit();
  if(!frame.step(queue,extract)){std::cout<<"Ordered L:0 frame unresolved tick="<<tick<<" stage="<<int(frame.stage)<<" physical="<<int(frame.physicalStage)<<" actor="<<frame.unresolved<<" class="<<(frame.unresolved>=0?sim.actors.slots[frame.unresolved].nativeClass:-1)<<" detail="<<frame.failure;const auto actor=sim.actors.handle(frame.unresolved);if(auto* sheep=sim.nativeOwnedSheepPrivate(actor))std::cout<<" sheepMode="<<sim.nativeSheepMode(*sheep)<<" animation="<<sheep->animation.program<<":"<<sheep->animation.frame<<" soundReady="<<bool(sim.physics.sound);std::cout<<"\n"<<std::flush;throw std::runtime_error("Actual ordered native campaign frame incomplete");}
  for(const auto& field:fields){const auto* root=sim.nativeProtectionContactPose(field.actor);const auto* shell=sim.nativeProtectionContactPose(field.shell);check(root&&shell&&root->velocity==std::array<int32_t,3>{}&&root->nominal==field.nominal&&root->radius==field.radius&&shell->pose.angles[1]==int16_t(uint16_t(field.yaw+(tick+1)*193)),"Real ordered campaign shell spins once per class interval while held physical wrapper preserves saved size and constrains velocity");}
  std::string renderFailure;if(!sim.emitNativeGraphicFrame(context,false,&renderFailure)||!sim.drainNativeDrawQueues(context,pixels))throw std::runtime_error("Ordered native campaign pixels: "+renderFailure);++checks;
  check(frame.stage==Frame::Complete&&uiVisits==tick+1&&missionVisits==tick+1&&flagReads==tick+1,"Every real ordered frame reaches actual context and campaign VM exactly once");
  check(context.actorClassPhase==((initialClass&0xffff0000u)|uint16_t(initialClass+(tick+1)*0xa3u))&&context.physicalPhase==((initialPhysical&0xffff0000u)|uint16_t(initialPhysical+(tick+1)*0x155u)),"Repeated real native frames advance class and physical low-word clocks once");
 }
 const auto beforeClass=context.actorClassPhase;const auto beforePhysical=context.physicalPhase;const auto beforeFired=sim.combat->fired;const auto beforeUI=uiVisits,beforeMission=missionVisits,beforeReads=flagReads;queue.commit();
 check(!frame.step(queue,extract)&&frame.stage==Frame::Physical&&frame.physicalStage==Sim::PhysicalFrameRoots&&frame.unresolved>=0&&sim.actors.slots[frame.unresolved].nativeClass==1&&context.actorClassPhase==uint16_t(beforeClass+0xa3u)&&context.physicalPhase==beforePhysical&&uiVisits==beforeUI&&missionVisits==beforeMission&&flagReads==beforeReads,"Following frame now completes actual source cannon/class phase and stops explicitly at its still-unbound projectile physical callback");
 const auto projectile=sim.actors.handle(frame.unresolved);const auto* body=sim.nativeProjectileBody(context,projectile);
 check(body&&le32(body->privateData.data())==11&&body->model==193&&(body->privateData[12]&1u)&&body->physics==sim.combat->data.types[11].physics&&body->graphicOwner.lock()==context.clockLifetime&&body->pose.logicalPosition!=std::array<int32_t,3>{}&&body->pose.world==NativeActorCachedPose::Matrix{}&&sim.combat->fired>beforeFired,"Real firing creates the source11 actor/private/model owner and launch fields without invented early cached-pose integration");
 bool muzzle=false;std::vector<NativeTransientPool::Handle> active;check(context.transients.activeOrder(active),"Actual first-shot presentation retains canonical shared effect links");for(const auto effect:active)if(context.transients.records[effect.slot].model==635&&context.clocks->owners[512+effect.slot].sprite.sequence==38)muzzle=true;check(muzzle,"Actual original cannon callback publishes its genuine kind5(1) muzzle after projectile allocation");
 std::cout<<"Native ordered continuation boundary actor="<<projectile.slot<<" projectileType="<<le32(body->privateData.data())<<" stage=physical roots\n";
 std::cout<<checks<<" ordered native L:0 campaign, command, context, protection and21 rendered-frame plus first-native-cannon-shot integration checks passed\n"<<std::flush;
}
inline void sourcePathDescriptorStateTests(){
 LoadedLevel level("L:0");LevelSimulation sim(level);SourceNativePathDescriptors paths(sim);int checks=0,draws=0;
 auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto random=[&](){++draws;return 0u;};std::vector<int> groups;
 for(int group=0;group<int(level.components.stacks.size());group++){const auto stats=tankComposition(level.components,sim.drive.data,group);if(stats.active&&level.components.pieces[stats.radar].variant==0)groups.push_back(group);}
 check(groups.size()>=2,"Descriptor handoff fixture uses two actual locally owned source tank assemblies");
 std::sort(groups.begin(),groups.end(),[&](int a,int b){return sim.actors.nativePathIndex(sim.actorOwners.wrapper(a))<sim.actors.nativePathIndex(sim.actorOwners.wrapper(b));});const int a=groups[0],b=groups[1];const auto actorA=sim.actorOwners.wrapper(a),actorB=sim.actorOwners.wrapper(b);
 auto snapshot=sourceNavigationSnapshot(sim);check(snapshot.completeAlternate(),"Actual source constructor state supplies complete native descriptor occupancy inputs");
 //Isolate descriptor handoff with an explicitly open grid. Original actor
 //identities, allocation lifetimes, tracks, owners and positions stay intact.
 snapshot.grid=NativeNavigationGrid(level.def.dimension,level.def.dimension);snapshot.grid.mask(0,0)=0x4000;
 check(paths.request(a,20*65536,30*65536,0,0,true)&&paths.request(b,22*65536,30*65536,0,0,true),"Both actual source actors submit independent native descriptor requests");
 auto* first=paths.forActor(actorA);auto* second=paths.forActor(actorB);check(first&&second&&first!=second&&first->path.flags==0x21&&second->path.flags==0x21,"Queued descriptors use each tank's distinct path ID and original fresh-mode flags");
 sim.navigationReservations.claim(actorA,100,100);const int reserved=sim.actors.nativeTankIndex(actorA);paths.scheduler.budget=0;
 check(paths.step(snapshot,random)==0&&first->path.flags==0x21&&sim.navigationReservations.grid.mask(0,0)==0x4000&&sim.navigationReservations.grid.reservation(100,100)==reserved,"Zero native solve budget still refreshes occupancy while preserving private-ID waypoint claims and queued work");
 paths.scheduler.budget=1;const auto cursor=paths.scheduler.cursor;auto unknown=snapshot;unknown.actors.front().currentKnown=false;
 check(paths.step(unknown,random)==0&&first->path.flags==0x21&&paths.scheduler.cursor==cursor&&!draws,"Unknown native occupancy cannot publish a false failed route or consume descriptor work/RNG");
 sim.paused=true;check(!paths.request(a,21*65536,31*65536,0,0,true)&&paths.step(snapshot,random)==0&&first->path.flags==0x21&&paths.scheduler.cursor==cursor&&!draws,"Pause freezes actual descriptor submission and scheduler state");sim.paused=false;
 check(paths.step(snapshot,random)==1&&first->path.flags==6&&second->path.flags==0x21&&first->result.ready()&&first->path.nodes.back()==NativePathDescriptor::Cell{{20,30}}&&!first->path.queued,"One normal budget publishes the first complete original flood path through its real owner descriptor");
 check(paths.step(snapshot,random)==1&&second->path.flags==6&&second->result.ready()&&second->path.nodes.back()==NativePathDescriptor::Cell{{22,30}},"The next descriptor receives its own path on the following scheduler update");
 first->path.avoidance.append(10,10);check(paths.request(a,24*65536,32*65536,0,0,false)&&paths.step(snapshot,random)==1&&first->path.flags==6&&first->path.avoidance.count==1,"Actual retry descriptor retains local blocked witnesses through synchronous solve");
 check(paths.request(a,24*65536,32*65536,0,0,true)&&first->path.avoidance.count==1&&paths.step(snapshot,random)==1&&!first->path.avoidance.count,"A new fresh request clears prior avoidance at solve time");
 check(paths.request(a,24*65536,32*65536,0,0,true)&&paths.request(b,23*65536,31*65536,0,0,true),"Unsupported-input fixture submits both requests before changing only its controlled descriptor start");first->path.start={{0,0}};
 check(paths.step(snapshot,random)==1&&first->path.flags==0x21&&second->path.flags==6,"Unrepresented zero-start geometry stays explicitly pending without starving another supported descriptor");
 const auto allocation=first->allocation;const int firstIndex=sim.actors.nativePathIndex(actorA);const auto releaseBuffer=sim.actors.nativePathRetiring;std::vector<int> destroyed;sim.actors.nativePathRetiring=[&](auto actor,int index){check(sim.actors.valid(actor)&&sim.actors.nativeTankIndex(actor)>=0&&sim.actors.nativePathIndex(actor)==index,"Actual source path buffer destruction runs before global and both native descriptor identities are removed");releaseBuffer(actor,index);const auto& row=paths.records[index];check(row.actor.slot<0&&!row.allocation&&row.path.nodes.empty()&&!row.path.nodes.capacity()&&row.result.nodes.empty(),"Physical native path buffer and solver result storage are released through the genuine descriptor event");destroyed.push_back(index);};const auto firstNodes=first->path.nodes,secondNodes=second->path.nodes;bool refused=false;try{sim.actors.initialize({{99,{}}});}catch(const std::runtime_error&){refused=true;}check(refused&&destroyed.empty()&&sim.actors.valid(actorA)&&sim.actors.valid(actorB)&&!secondNodes.empty()&&first->path.nodes==firstNodes&&second->path.nodes==secondNodes,"Invalid scene replay preserves actual live source route buffers without copied callback side effects");first->path.flags=0xa6;first->path.minimumSquared=65536;first->path.maximumSquared=9*65536;first->path.avoidance.append(4,5);first->path.nodes={{{5,6}}};
 check(sim.actors.bindNativeMetadata(actorA,9)&&sim.actors.bindNativeMetadata(actorA,2),"Actual constructor replacement retires and reallocates a descriptor on the same global actor");check(destroyed==std::vector<int>{firstIndex}&&first->actor.slot<0&&!first->path.nodes.capacity()&&first->path.flags==0xa6,"Native descriptor release frees its owned buffer while preserving source retained flags before constructor reuse");
 auto* reused=paths.forActor(actorA);check(reused&&reused->allocation!=allocation&&reused->path.nodes.empty()&&!reused->path.avoidance.count&&reused->path.flags==0xa6&&reused->path.minimumSquared==65536&&reused->path.maximumSquared==9*65536,"Descriptor allocation generations reset selected storage even when its global actor generation is unchanged");
 check(sim.actors.nativePathIndex(actorA)!=sim.actors.nativeTankIndex(actorA)&&sim.navigationReservations.grid.reservation(100,100)==-1,"Reused path IDs remain distinct from private tank ownership and retire old reservations");
 check(paths.cancel(actorA)&&reused->path.flags==0xa0,"Source descriptor cancellation applies the recovered flag mask");
 const auto stale=actorB;const int secondIndex=sim.actors.nativePathIndex(actorB);sim.actors.release(actorB);check(!paths.forActor(stale)&&!paths.cancel(stale)&&destroyed==std::vector<int>({firstIndex,secondIndex}),"Retired source actor handles cannot access cancel or retain their actual descriptor buffer");const auto beforeStale=destroyed;sim.actors.releasePathDescriptor(stale);check(destroyed==beforeStale,"Stale actual source actor cannot free a replacement or repeat its route-buffer callback");reused->path.nodes={{{7,8}}};reused->result.nodes={{{7,8}}};const int reusedIndex=sim.actors.nativePathIndex(actorA),remainingPaths=sim.actors.nativePathCount;sim.actors.reset();check(destroyed.size()==beforeStale.size()+remainingPaths&&std::count(destroyed.begin()+beforeStale.size(),destroyed.end(),reusedIndex)==1&&!sim.actors.valid(actorA)&&paths.records[reusedIndex].path.nodes.empty()&&!paths.records[reusedIndex].path.nodes.capacity(),"Actual native path provider frees the remaining adopted source route during scene reset");
 std::cout<<checks<<" source native descriptor submission, solve and lifetime handoff checks passed\n";
}
inline void sourceNavigationSnapshotTests(){
 sourcePathDescriptorStateTests();
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(const char* selector:{"L:0","L:25","L:5"}){
  LoadedLevel level(selector);LevelSimulation sim(level);auto before=sourceNavigationSnapshot(sim);
  auto complete=[&](const SourceNavigationSnapshot& snapshot){for(const auto& row:snapshot.actors)if(!row.currentKnown)std::cout<<"Unresolved navigation actor "<<row.handle.slot<<" class "<<row.state.nativeClass<<" source "<<row.source<<"\n";return snapshot.completeCurrent();};
  auto find=[&](const SourceNavigationSnapshot& snapshot,WorldActorLedger::Handle h)->const SourceNavigationSnapshot::Actor&{const auto it=std::find_if(snapshot.actors.begin(),snapshot.actors.end(),[&](const auto& row){return row.handle.slot==h.slot&&row.handle.generation==h.generation;});if(it==snapshot.actors.end())throw std::runtime_error("Missing live navigation actor");return *it;};
  check(complete(before)&&before.actors.size()==size_t(sim.actors.count),"Every actual startup native actor has resolved current-request occupancy inputs");
  bool constructors=true,parented=true;for(const auto& row:before.actors){if(row.state.nativeClass==2)constructors&=row.bounds==std::array<int32_t,4>{};if(row.state.nativeClass==0&&row.state.parented)parented&=row.state.mask()==0;}
  check(constructors&&parented,"Saved tanks retain zero constructor bounds and their attached component actors do not duplicate occupancy");
  bool descriptors=true;for(const auto& row:before.actors)if(row.state.nativeClass==2)descriptors&=sim.actors.nativePathIndex(row.handle)>=0&&sim.actors.nativeTankIndex(row.handle)>=0;
  check(descriptors&&sim.actors.nativePathCount==sim.actors.nativeTankCount,"Every actual source tank constructor binds its own independent native path descriptor");
  bool resourceKnown=true;WorldActorLedger::Handle resource;
  for(const auto& row:before.actors)if(row.state.nativeClass==9){resource=row.handle;resourceKnown&=row.alternateKnown&&row.state.privateWord==0&&row.state.blocksC(0)&&!row.state.blocksD(0);}
  check(resourceKnown&&before.completeAlternate(),"Supported original constructors resolve resource C/D separately from sheep appearance and pickup flags");
  if(sim.actors.valid(resource)){
   auto& slot=sim.actors.slots[resource.slot];slot.nativeResourceCategory=-1;
   const auto unknownResource=sourceNavigationSnapshot(sim);check(unknownResource.completeCurrent()&&!unknownResource.completeAlternate()&&!find(unknownResource,resource).alternateKnown,"Missing raw resource category leaves alternate occupancy explicitly unknown while preserving known C occupancy");
   sim.actors.bindNativeResourceCategory(resource,1);const auto changed=sourceNavigationSnapshot(sim);check(find(changed,resource).state.blocksD(0)&&find(changed,resource).state.privateWord==1,"Snapshot reads native resource byte0 instead of assuming zero for every class9 actor");
   sim.actors.bindNativeResourceCategory(resource,0);
  }
  const auto unknown=sim.actors.allocate();check(!sourceNavigationSnapshot(sim).completeCurrent(),"Unrecovered native actors make destination snapshot explicitly incomplete");sim.actors.release(unknown);
  //Use the actual campaign/tutorial profiles. The independent protection
  //fixture deliberately does not accept Training2's compound predicates.
  std::unique_ptr<SourceMissionSystems> systems;if(level.def.index!=5){systems=std::make_unique<SourceMissionSystems>(sim,level.def.index==25?SourceMissionProfile::Training2:SourceMissionProfile::StoneAge1);systems->audio.point=[](){return ContactVector{};};}
  sim.step();const auto after=sourceNavigationSnapshot(sim,systems.get());
  check(complete(after),"Normal source physics/mission step resolves moving bodies and live protection actors");
  check(after.completeAlternate(),"Normal resource updates preserve recovered private category independently of live sheep and field controllers");
  bool posed=true,fields=true;int protectedActors=0;for(const auto& row:after.actors){
   if(row.state.nativeClass==2)posed&=row.bounds==NativeNavigationGrid::tankWrapperBounds;
   if(row.state.nativeClass==26){++protectedActors;fields&=!row.state.parented&&row.currentKnown&&row.state.mask()!=0;}
   if(row.state.nativeClass==27)fields&=row.state.parented&&row.state.mask()==0;
  }
  check(posed,"First committed source pose establishes original half-unit tank footprints independently of component envelopes");
  check(fields,"Actual protection wrappers occupy the grid while their visible shells and protected children remain parented");
  if(level.def.index==0)check(protectedActors>0,"StoneAge1 protection scripts supply actual native wrappers to the shared occupancy producer");
  const auto frozen=after.grid.masks;sim.paused=true;sim.step();check(sourceNavigationSnapshot(sim,systems.get()).grid.masks==frozen,"Pause freezes actual actor positions and protection footprint state");sim.paused=false;
  for(size_t obstacle=0;obstacle<sim.physics.world.obstacles.size();obstacle++)if(sim.resourceObstacle(int(obstacle))){
   const int body=sim.registerResource(int(obstacle));check(body>=0,"Original resource promotion uses the normal pickup registration");
   const auto h=sim.actorOwners.body(body);const auto promoted=sourceNavigationSnapshot(sim,systems.get());
   check(sim.actors.valid(h)&&sim.actors.slots[h.slot].nativeResourceCategory==0&&find(promoted,h).alternateKnown&&find(promoted,h).state.privateWord==0,"Static-to-body resource promotion preserves its constructor private category at the same actor lifetime");
   break;
  }
  auto independent=[&](){for(size_t id=0;id<level.components.pieces.size();id++)if(sim.actors.valid(sim.actorOwners.body(int(id)))&&!sim.actors.valid(sim.actorOwners.wrapper(level.components.pieces[id].group))&&!(sim.physics.protectedParts[id]&2))return int(id);return -1;};
  int loose=independent();
  if(loose<0&&systems){for(int ref=0;ref<int(systems->protectedRefs.size());ref++)if(systems->protectedRefs[ref])systems->vm.action({52,false,{ref}},0);systems->fieldOwners.flush();systems->fields.sync();loose=independent();}
  //The finale may have no loose tank parts. Promote an actual source resource
  //through the same registration used by picking it up, preserving its actor.
  if(loose<0)for(size_t obstacle=0;obstacle<sim.physics.world.obstacles.size();obstacle++)if(sim.resourceObstacle(int(obstacle))){loose=sim.registerResource(int(obstacle));if(loose>=0)break;}
  check(loose>=0,"Actual source scene retains an independent actor for carrier-parenting coverage");
  const auto looseActor=sim.actorOwners.body(loose);const auto savedClass=sim.actors.slots[looseActor.slot].nativeClass;const auto savedSpatial=sim.actors.slots[looseActor.slot].nativeSpatialFlags;const int savedCategory=sim.actors.slots[looseActor.slot].nativeResourceCategory;
  sim.actors.bindNativeMetadata(looseActor,42,savedSpatial);check(!sourceNavigationSnapshot(sim,systems.get()).completeCurrent(),"A body binding cannot stand in for an unsupported native constructor class");sim.actors.bindNativeMetadata(looseActor,savedClass,savedSpatial);
  if(savedCategory>=0){check(sim.actors.slots[looseActor.slot].nativeResourceCategory<0&&sim.actors.bindNativeResourceCategory(looseActor,savedCategory),"Class replacement cannot silently restore the previous resource private allocation");}
  const int held=sim.carrier.held;const bool attached=sim.carrier.attached;sim.carrier.held=loose;sim.carrier.attached=true;
  const auto carried=sourceNavigationSnapshot(sim,systems.get());check(find(carried,sim.actorOwners.body(loose)).state.parented&&find(carried,sim.actorOwners.body(loose)).state.mask()==0,"Attached carrier objects do not leave independent actor stamps");sim.carrier.held=held;sim.carrier.attached=attached;
  if(level.def.index==0){
   const int created=sim.constructTankTemplate(0,0);check(created>=0,"Actual template constructor supplies a new native wrapper");const auto handle=sim.actorOwners.wrapper(created);const auto fresh=sourceNavigationSnapshot(sim,systems.get());
   check(find(fresh,handle).bounds==std::array<int32_t,4>{},"New template constructor does not inherit another wrapper's already committed bounds");sim.step();const auto moved=sourceNavigationSnapshot(sim,systems.get());check(find(moved,handle).bounds==NativeNavigationGrid::tankWrapperBounds,"New template receives normal bounds at its own first physical pose pass");
   sim.actors.release(handle);const auto replacement=sim.actors.allocate({},2);check(replacement.slot==handle.slot&&!sim.actors.slots[replacement.slot].nativeTankPoseCommitted&&!sim.actors.commitNativeTankPose(handle),"Global slot reuse clears footprint phase and stale generations cannot commit a replacement tank");sim.actors.release(replacement);
  }
 }
 std::cout<<checks<<" live source native actor occupancy and constructor-pose checks passed\n";
}

void sourceStoneAge3CourseTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:2");LevelSimulation sim(level,true);SourceMissionSystems systems(sim,sourcePlayableMissionProfile(level.def.index));systems.audio.point=[](){return ContactVector{};};auto& p=sim.physics;auto& c=level.components;auto& d=sim.drive;check(systems.skipCutscene()>0&&systems.control,"Third-stage course enters its actual source gameplay phase");sim.physicalInput();for(int tick=0;tick<40;tick++){sim.advanceRoutes(256,0);sim.step();}std::vector<int> groups;for(const auto& a:sim.activation.assemblies)if(a.owner==0&&d.stats(a.group).active)groups.push_back(a.group);check(groups.size()==2,"Original third map supplies exactly two usable friendly starters");std::array<int,8> liquids{};for(const auto& cell:p.world.cells)if(cell.water)++liquids[cell.type];check(liquids[1]&&liquids[3]&&liquids[4]&&liquids[6]&&!liquids[0]&&!liquids[2]&&!liquids[5],"Third original map retains its water acid deep-water and quicksand materials");std::cout<<"StoneAge3 material cells water "<<liquids[1]<<" acid "<<liquids[3]<<" deep "<<liquids[4]<<" sand "<<liquids[6]<<" groups "<<p.world.liquidRegionCount<<"\n";
 const int group=groups.front(),root=c.stacks[group].front();const auto initial=p.position(root);check(d.select(c.stacks[group].back()),"Actual third-map starter selects through shared player input");ContactVector destination{};bool local=false;for(const auto delta:std::array<std::array<double,2>,4>{{{{4,0}},{{0,4}},{{-4,0}},{{0,-4}}}})if(!local&&d.freeAt(group,initial.x+delta[0],initial.z+delta[1])){destination={initial.x+delta[0],p.world.height(initial.x+delta[0],initial.z+delta[1])/65536.0,initial.z+delta[1]};local=true;}check(local,"Untouched third-map start admits a nearby four-unit destination beside the second real starter");sim.context.kind=0;sim.context.point=destination;check(sim.applyContext(),"Third-map player order enters normal shared native controller scheduling");bool reached=false;int ticks=0;for(;ticks<1200&&!reached;ticks++){sim.advanceRoutes(256,0);sim.step();const auto& order=d.orders[group];reached=c.pieces[root].active&&!order.searchSerial&&!order.waiting&&std::hypot(p.position(root).x-destination.x,p.position(root).z-destination.z)<=.125;}std::cout<<"StoneAge3 local route ticks "<<ticks<<" at "<<p.position(root).x<<","<<p.position(root).z<<" goal "<<destination.x<<","<<destination.z<<"\n";check(reached,"Original third-map starter physically reaches its destination with actual actor AI and mission scheduling");
 auto route=[&](int who,int ref,const char* phase){const int source=systems.actors.sources.at(ref);check(source>=0&&level.data.entities[source].role==11,"Third-stage course uses original named switch identity");const auto& point=level.data.entities[source].source;TankDrive::Search search(d.planningScene(who),point[0]/65536.0,point[2]/65536.0,{});int slices=0;while(search.pending()&&slices++<2000)search.advance(d,256);std::cout<<"StoneAge3 "<<phase<<" group "<<who<<" ref "<<ref<<" goal "<<point[0]/65536.0<<","<<point[2]/65536.0<<" phase "<<search.phase<<" work "<<search.work<<" legs "<<search.route.size()<<"\n";return search;};
 for(int ref:{10,11}){auto search=route(group,ref,"initial");check(search.phase==TankDrive::Search::Ready,"Both original gate-opening triggers are reachable before opening the two conditional gates");}route(group,14,"initial-power");
 // Explicit gate fixture uses the real source predicates, then restores the
 // vehicle's prior pose. No source terrain, wall, liquid or collider is edited.
 const auto before=p.position(root);const auto rank=sim.tankStatus(group)->rank;auto trigger=[&](int x,int z,int value){sim.tankStatus(group)->rank=uint8_t(value);const double xx=x*2+.5,zz=z*2+.5,yy=(p.world.height(xx,zz)-p.world.parts[root].bounds[2])/65536.0;p.translate(group,ContactVector{xx,yy,zz}-p.position(root));systems.step();};trigger(37,47,0);trigger(37,13,1);sim.tankStatus(group)->rank=rank;p.translate(group,before-p.position(root));for(int tick=0;tick<20;tick++)sim.stepGates();check(std::all_of(level.structures.gates.begin(),level.structures.gates.end(),[](const auto& g){return !g.state.solid;}),"All three third-stage gate colliders open through their original mission actions");
 // Compare newly blocked shoreline routes to the recovered original grid flood
 // with complete live actor masks, not just the dry target material or ground grid.
 auto nativeReachable=[&](int who,int ref){const auto& target=level.data.entities[systems.actors.sources.at(ref)].source;const auto at=p.position(c.stacks[who].front());const auto stats=d.stats(who);NativeGridPath solver(p.world.dimension,p.world.dimension);NativePathAvoidance avoidance;const auto occupancy=sourceNavigationSnapshot(sim,&systems);check(occupancy.completeAlternate(),"Original route comparison requires every live actor alternate occupancy mask");const int privateIndex=sim.actors.nativeTankIndex(sim.actorOwners.wrapper(who));const auto result=solver.solve(occupancy.grid,{{int(at.x+.5),int(at.z+.5)}},{{target[0]/65536,target[2]/65536}},c.pieces[stats.tracks].variant,0,privateIndex,0,false,0,0,avoidance,[](){return 0;});std::cout<<"StoneAge3 original actor-grid group "<<who<<" ref "<<ref<<" status "<<int(result.status)<<" nodes "<<result.nodes.size()<<"\n";check(result.status==NativeGridPath::Status::Ready||result.status==NativeGridPath::Status::NoRoute||result.status==NativeGridPath::Status::EndpointsBlocked,"Original route comparison must not interpret solver capacity or trace failure as an unreachable goal");return result.ready();};
 for(int who:groups)for(int ref=10;ref<=17;ref++){auto search=route(who,ref,"open");if(ref==15){const auto& point=level.data.entities[systems.actors.sources.at(ref)].source;check(c.pieces[c.stacks[who].front()].variant==0&&p.world.material(point[0]/65536.0,point[2]/65536.0)==0&&d.data.tracks[0].surfaces[0]==0&&search.phase==TankDrive::Search::Failed,"Original starter tread0 cannot drive material0 at the second power trigger");}else check(search.phase==TankDrive::Search::Ready||!nativeReachable(who,ref),"Third-map starter routes must retain every objective reachable under the original terrain, liquid, scenery and actor rules");}
 const int upgraded=level.entityToPiece.at(0),engine=level.entityToPiece.at(8),radar=level.entityToPiece.at(9);check(upgraded>=0&&engine>=0&&radar>=0&&c.pieces[upgraded].kind==0&&c.pieces[upgraded].variant==1&&c.pieces[engine].kind==1&&c.pieces[engine].variant==0&&c.pieces[radar].kind==3&&c.pieces[radar].variant==0,"Third map supplies original loose tread1, engine0 and friendly radar0 for a capable new assembly");const auto bodyCount=c.pieces.size();for(int part:{engine,radar}){p.translate(c.pieces[part].group,p.position(upgraded)-p.position(part));check(c.stack(part,upgraded,true),"Existing user construction rules assemble actual source parts on the supplied upgraded treads");}sim.refresh();check(sim.actorReady(upgraded)&&d.stats(upgraded).active&&c.pieces.size()==bodyCount&&level.generated.empty()&&d.data.tracks[1].surfaces[0]>0,"Source-built original upgraded vehicle gains material0 mobility without fabricated components or changed surface rules");for(int ref=10;ref<=17;ref++){auto search=route(upgraded,ref,"upgraded");check(search.phase==TankDrive::Search::Ready||!nativeReachable(upgraded,ref),"Source-built upgraded treads retain objectives reachable under the original terrain and actor rules");}groups.push_back(upgraded);
 const auto key=d.sceneKey(group);for(size_t q=0;q<p.world.cells.size();q++)if(p.world.cells[q].type==6&&p.world.cells[q].water)p.liquidKnowledge.observe(p.world.liquidRegion(q/p.world.dimension+.5,q%p.world.dimension+.5),0);check(d.sceneKey(group)!=key,"Actual third-map quicksand discovery invalidates the local owner route scene");for(int who:groups)for(int ref=10;ref<=17;ref++){auto search=route(who,ref,"known-sand");if(ref==15&&who!=upgraded){check(search.phase==TankDrive::Search::Failed,"Quicksand knowledge does not grant original tread0 forbidden material0 mobility");continue;}check(search.phase==TankDrive::Search::Ready||!nativeReachable(who,ref),"After learning quicksand, supported routes agree with original actor-grid reachability");if(search.phase!=TankDrive::Search::Ready)continue;bool safe=true;for(size_t i=1;i<search.route.size();i++)safe&=d.landSegment(who,search.route[i-1][0],search.route[i-1][1],search.route[i][0],search.route[i][1]);check(safe,"Third-map committed course legs avoid discovered quicksand through shared detailed admission");}std::cout<<checks<<" actual StoneAge3 course movement gates objectives and liquid-knowledge checks passed\n";
}
