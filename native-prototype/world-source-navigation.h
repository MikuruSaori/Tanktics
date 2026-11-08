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
 LevelSimulation& sim;std::array<Record,96> records{};NativePathScheduler scheduler;NativeGridPath solver;
 explicit SourceNativePathDescriptors(LevelSimulation& s):sim(s),solver(s.level.def.dimension,s.level.def.dimension){}
 Record* lookup(int index){
  if(index<0||index>=int(records.size()))return nullptr;const auto owner=sim.actors.nativePaths[index];if(sim.actors.nativePathIndex(owner)!=index)return nullptr;
  auto& row=records[index];const auto allocation=sim.actors.nativePathGenerations[index];if(row.actor.slot!=owner.slot||row.actor.generation!=owner.generation||row.allocation!=allocation){row.actor=owner;row.allocation=allocation;row.path.reset(true);row.result={};}return &row;
 }
 Record* forActor(WorldActorLedger::Handle actor){const int index=sim.actors.nativePathIndex(actor);auto* row=lookup(index);return row&&row->actor.slot==actor.slot&&row->actor.generation==actor.generation?row:nullptr;}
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
};
//Original descriptor/node traversal in the shared host. Training4 is the first
//normal mission integration; horizontal forces remain the existing actuator.
struct SourceNativeNavigation {
 SourceNativeCombat& controller;SourceMissionSystems& systems;LevelSimulation& sim;SourceNativePathDescriptors paths;
 struct Cursor {WorldActorLedger::Handle actor;uint16_t node=0xffff;bool fresh=true;NativeWaypointArrival arrival;};std::vector<Cursor> cursors;
 SourceNativeNavigation(SourceNativeCombat& c,SourceMissionSystems& m):controller(c),systems(m),sim(c.sim),paths(sim){}
 Cursor& cursor(int group){if(group>=int(cursors.size()))cursors.resize(group+1);auto& row=cursors[group];const auto actor=sim.actorOwners.wrapper(group);if(row.actor.slot!=actor.slot||row.actor.generation!=actor.generation){row={};row.actor=actor;}return row;}
 void cancel(int group){paths.cancel(sim.actorOwners.wrapper(group));cursor(group).node=0xffff;cursor(group).fresh=true;}
 //4b4690 reads the SOURCE ready descriptor destination for a moving tank.
 //Without ready4 it retains the target applied coordinates; it does not
 //predict from a portable order or invent a new destination.
 bool attackDestination(int group,ContactVector& point){auto* row=paths.forActor(sim.actorOwners.wrapper(group));if(!row)return false;if(row->path.flags&4u){point.x=row->path.x/65536.0;point.z=row->path.z/65536.0;}return true;}
 void finish(int group,SourceNativeCombat::State& state,bool reached){controller.clearWaypoint(group);if(!sim.stopPlayableMovementMotors(group))throw std::runtime_error("Native path completion lost motor owners");auto& flags=sim.tanks[group].modes.flags;flags=(flags&~0x1c00u)|0x10u|(reached?0x1000u:0x800u);state.path=false;state.propulsionRoute=0;auto& order=sim.drive.orders[group];order.route.clear();order.next=0;order.speed=0;order.commanded=order.waiting=false;order.result=reached?DrivePathResult::Reached:DrivePathResult::Failed;paths.cancel(state.actor);}
 void step(int group,SourceNativeCombat::State& state){
  auto& flags=sim.tanks[group].modes.flags;auto& current=cursor(group);auto* row=paths.forActor(state.actor);if(!row)throw std::runtime_error("Missing live native path descriptor");auto& order=sim.drive.orders[group];
  if(flags&0x200u){
   controller.clearWaypoint(group);if(!sim.stopPlayableMovementMotors(group))throw std::runtime_error("Native path initialization lost motor owners");row->path.cancel();flags=(flags&~0x1a00u)|0x410u;state.path=false;state.propulsionRoute=0;current.node=0xffff;const auto goal=state.goal;
   if(!goal.valid||!goal.region.valid()){finish(group,state,false);return;}
   //4b4880 resets the two private arrival words on a fresh point order;
   //4b2160 retries retain the accumulated blocked-waypoint tolerance.
   if(current.fresh)current.arrival.reset(uint16_t(int32_t(goal.radius*256)));
   const int32_t x=int32_t(std::trunc(goal.x*65536)),z=int32_t(std::trunc(goal.z*65536));if(!paths.request(group,x,z,goal.region.enabled?goal.region.minimumSquared:0,goal.region.enabled?goal.region.maximumSquared:0,current.fresh)){finish(group,state,false);return;}current.fresh=true;state.path=true;sim.ordered[group]=1;order={};order.actor=true;order.nativePath=true;order.x=goal.x;order.z=goal.z;order.region=goal.region;order.result=DrivePathResult::Pending;
  }
  if(!(flags&0x400u)||!state.path)return;
  if(row->path.flags&8u)return;
  if(!(row->path.flags&2u))return;
  if(!(row->path.flags&4u)){finish(group,state,false);return;}
  const auto composition=sim.drive.actorStats(group);if(!composition.active){finish(group,state,false);return;}
  if(flags&0x40u){
   //4b26a0/4b2320 reaches the active integer waypoint at half a unit.
   if(order.route.empty())throw std::runtime_error("Native active waypoint lost its actuator target group="+std::to_string(group)+" mode="+std::to_string(flags)+" result="+std::to_string(int(order.result)));const auto at=sim.physics.position(sim.level.components.stacks[group].front());const auto point=order.route.at(order.next);const std::array<int32_t,3> own{{int32_t(std::trunc(at.x*65536)),0,int32_t(std::trunc(at.z*65536))}},target{{int32_t(point[0]*65536),0,int32_t(point[1]*65536)}};
   if(NativeTankSteering::distance(own,target)<=0x8000){controller.clearWaypoint(group);flags|=0x100u;/*4b2320 retains desired motion until the next node visit.*/}return;
  }
  controller.clearWaypoint(group);
  if(current.node==0xffff){current.node=0;if(!sim.startPlayableTankMotors(group))throw std::runtime_error("Native path cursor lost motor start owners");flags&=~0x10u;}
  if(size_t(current.node)+1>=row->path.nodes.size()){finish(group,state,true);return;}
  auto snapshot=sourceNavigationSnapshot(sim,&systems);if(!snapshot.completeCurrent())throw std::runtime_error("Native local waypoint requires complete current actor occupancy");sim.navigationReservations.replaceMasks(snapshot.grid);const int track=sim.level.components.pieces[composition.tracks].variant,owner=sim.level.components.pieces[composition.radar].variant,index=sim.actors.nativeTankIndex(state.actor);const bool enemy=sim.level.activationSetup.players.at(owner).control==2;unsigned weight=0;for(int i=0;i<sim.cargo.at(group).count;i++)weight+=NativeNavigationPolicy::attachmentWeight(sim.cargo[group].members[i].type);
  const auto a=row->path.nodes[current.node],b=row->path.nodes[current.node+1];const int direction=NativeLocalWaypoint::bearing(a[0],a[1],b[0],b[1],[&](){return sim.physics.random();});const auto witnesses=NativeLocalWaypoint::scan(a[0],a[1],direction,sim.level.def.dimension,sim.level.def.dimension,[&](int x,int z){return sim.navigationReservations.grid.admit(x,z,track,owner,index,uint8_t(weight),enemy,NativeNavigationPolicy::Request::Current)!=NativeNavigationGrid::Admission::Accepted;});
  if(!witnesses.clear()){
   if(flags&0xc00000u){const auto* root=sim.nativeTankContactPose(group);if(!root)throw std::runtime_error("Native arrival lost actual tank applied pose");if(current.arrival.blocked({root->pose.world[3],root->pose.world[11]},{row->path.x,row->path.z})){finish(group,state,true);return;}}
   if(size_t(current.node)==row->path.nodes.size()-2){finish(group,state,false);return;}
   //4b2160 retains witnesses and the destination, brakes, then retries mode0.
   row->path.avoidance.append(witnesses);row->path.cancel();controller.clearWaypoint(group);if(!sim.stopPlayableMovementMotors(group))throw std::runtime_error("Native blocked retry lost motor owners");flags=(flags&~0x1c00u)|0x210u;current.fresh=false;state.path=false;order.route.clear();order.speed=0;order.commanded=false;order.result=DrivePathResult::Pending;return;
  }
  ++current.node;order.route.clear();for(const auto node:row->path.nodes)order.route.push_back({{double(node[0]),double(node[1])}});order.next=current.node;order.result=DrivePathResult::Moving;order.nativePath=true;order.actor=true;order.blocked=order.stalled=0;order.routeVersion=++sim.drive.nextRouteVersion;state.propulsionRoute=order.routeVersion;
  //4b22c0 releases old cells, claims the real next integer node and publishes40.
  flags|=0x20u;sim.navigationReservations.claim(state.actor,b[0],b[1],order.routeVersion,current.node);flags=(flags&~0x1e0u)|0x40u;
 }
 void afterPhysics(){bool pending=false;for(int index=0;index<96;index++)if(auto* row=paths.lookup(index))pending|=(row->path.flags&9u)!=0;if(!pending)return;const auto snapshot=sourceNavigationSnapshot(sim,&systems);if(!snapshot.completeAlternate())throw std::runtime_error("Native path solve requires complete alternate actor occupancy");paths.step(snapshot,[&](){return sim.physics.random();});}
};
//Boat-only admission connects recovered routes while land group-radius ownership
//remains on its existing host path. Full training bindings handle every group.
void sourceBindNativeNavigation(SourceNativeCombat& controller,SourceMissionSystems& systems,bool boatsOnly){
 if(controller.nativeNavigationOwner||controller.nativePathStep||controller.nativePathCancel||controller.nativeAttackDestination||controller.sim.nativePathPlanningTick)throw std::runtime_error("Native navigation phase already bound");auto owner=std::make_shared<SourceNativeNavigation>(controller,systems);controller.nativeNavigationOwner=owner;controller.nativePathStep=[owner,boatsOnly](int group,SourceNativeCombat::State& state){if(boatsOnly&&!owner->sim.nativeBoat(group))return false;owner->step(group,state);return true;};controller.nativePathCancel=[owner](int group){owner->cancel(group);};controller.nativeAttackDestination=[owner,boatsOnly](int group,ContactVector& point){return boatsOnly&&!owner->sim.nativeBoat(group)?true:owner->attackDestination(group,point);};controller.sim.nativePathPlanningTick=[owner](){owner->afterPhysics();};
}
inline void sourceNativeWaypointArrivalTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};NativeWaypointArrival arrival;const std::array<int32_t,2> goal{0,0};arrival.reset(1448);check(!arrival.blocked({10*65536,0},goal)&&arrival.current==0,"Blocked distant waypoint cannot grow group arrival tolerance");for(int step=1;step<=3;step++)check(!arrival.blocked({5*65536,0},goal)&&arrival.current==362*step,"Original sqrt increment grows only on blocked visits within maximum");check(arrival.blocked({5*65536,0},goal)&&arrival.current==1448,"Fourth blocked visit reaches original group tolerance without overshooting");check(arrival.blocked({5*65536,0},goal)&&arrival.current==1448,"Further blocked visits clamp original signed private maximum");arrival.reset(0);check(arrival.current==0&&arrival.maximum==0&&!arrival.blocked({65536,0},goal)&&arrival.blocked(goal,goal),"New single-tank order resets prior group tolerance and requires original zero-radius distance");check(NativeWaypointArrival::within({3*65536,4*65536},goal,5*256)&&!NativeWaypointArrival::within({3*65536,4*65536},goal,5*256-1),"Original separate fixed squared spills include exact diagonal boundary only");check(NativeWaypointArrival::within({-3*65536,-4*65536},goal,5*256),"Signed world offsets retain the original squared-distance boundary");arrival.reset(100);check(arrival.blocked({16384,0},goal)&&arrival.current==100,"Small packet radius clamps the first sqrt increment");std::cout<<checks<<" original native blocked-waypoint arrival tolerance checks passed"<<std::endl;
}
inline void sourceNativeGroupedOrderTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto level=std::make_unique<LoadedLevel>("L:0");auto owner=std::make_unique<LevelSimulation>(*level,true);auto& sim=*owner;check(sim.initializePlayableSharedEffects()&&sim.initializePlayableMotorEffects(),"Native grouped movement uses ordinary original StoneAge1 owners");WorldAudio audio;check(audio.open(),"Native grouped fixture retains real local response service");audio.setVolume(0);TankAudio response(sim.drive,audio);response.rank=[&](int group,int event){return sim.tankResponseRank(group,event);};check(sim.bindPlayableTankResponses(response,false),"Native grouped movement binds genuine tank feedback");SourceMissionSystems systems(sim,SourceMissionProfile::StoneAge1);systems.audio.point=[](){return ContactVector{};};check(systems.skipCutscene()>0&&systems.control,"Native grouped fixture completes authored opening");sourceBindNativeNavigation(*systems.nativeCombat,systems,false);sim.physicalInput();std::vector<int> groups;for(const auto& assembly:sim.activation.assemblies)if(assembly.owner==0&&sim.drive.stats(assembly.group).active)groups.push_back(assembly.group);check(groups.size()==2,"Original first level supplies exactly two local tanks");const int first=level->components.stacks[groups[0]].front(),second=level->components.stacks[groups[1]].front();const auto firstAt=sim.physics.position(first),secondAt=sim.physics.position(second);check(sim.drive.select(first)&&sim.drive.selectClick(second,true)&&sim.commandSelectedMove(107,89),"Ordinary two-selection command queues original point packets");auto* navigation=static_cast<SourceNativeNavigation*>(systems.nativeCombat->nativeNavigationOwner.get());for(int frame=0;frame<96;frame++){sim.advanceRoutes(2048,0);sim.step();if(frame%16==0)sim.render();}for(int group:groups)check(navigation->cursor(group).arrival.maximum==1448&&sim.drive.orders[group].nativePath,"Both actual actor cursors receive original group packet tolerance on native paths");check((sim.physics.position(first)-firstAt).length()>.25&&(sim.physics.position(second)-secondAt).length()>.25,"Both original selected tanks physically move through recovered path traversal");check(sim.drive.select(first)&&sim.commandSelectedMove(107,89),"A new single-selection order uses the same normal input owner");for(int frame=0;frame<4;frame++)sim.step();check(navigation->cursor(groups[0]).arrival.maximum==0&&navigation->cursor(groups[0]).arrival.current==0,"New actual single order clears prior group private arrival words");std::cout<<checks<<" actual original selected-pair native movement checks passed"<<std::endl;
}
inline void sourceNativeAttackDestinationTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto level=std::make_unique<LoadedLevel>("L:27");auto simulation=std::make_unique<LevelSimulation>(*level,true);auto& sim=*simulation;WorldAudio audio;check(sim.initializePlayableRetirementOwners(audio,false),"Moving-target destination fixture uses real Training4 cold owners");SourceMissionSystems systems(sim,SourceMissionProfile::Training4);auto& controller=*systems.nativeCombat;auto* owner=static_cast<SourceNativeNavigation*>(controller.nativeNavigationOwner.get());const int group=systems.actors.tankGroup(6);auto* row=owner->paths.forActor(sim.actorOwners.wrapper(group));check(row&&controller.nativeAttackDestination,"Actual native navigation binds the original moving-target destination reader");row->path.x=31*65536+32768;row->path.z=-2*65536-16384;row->path.nodes={{{4,5}},{{6,7}}};const auto nodes=row->path.nodes;
 for(int flags:{0,1,2,4,5,8,12,0xff}){row->path.flags=uint8_t(flags);ContactVector target{45.75,19.5,18.25};check(controller.nativeAttackDestination(group,target),"Actual source descriptor is admitted independently of solve/ready bits");check(target.x==((flags&4)?31.5:45.75)&&target.z==((flags&4)?-2.25:18.25)&&target.y==19.5,"Ready4 selects source descriptor XZ; all other modes retain target applied XZ and Y");check(row->path.flags==flags&&row->path.nodes==nodes&&row->path.x==31*65536+32768&&row->path.z==-2*65536-16384,"Attack destination read cannot reset source route state or consume waypoints");}ContactVector missing{1,2,3};check(!controller.nativeAttackDestination(-1,missing)&&missing.x==1&&missing.y==2&&missing.z==3,"Missing original descriptor refuses without substituting or changing a target");std::cout<<checks<<" original moving-target source descriptor destination checks passed\n";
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
 const auto allocation=first->allocation;first->path.flags=0xa6;first->path.minimumSquared=65536;first->path.maximumSquared=9*65536;first->path.avoidance.append(4,5);first->path.nodes={{{5,6}}};
 check(sim.actors.bindNativeMetadata(actorA,9)&&sim.actors.bindNativeMetadata(actorA,2),"Actual constructor replacement retires and reallocates a descriptor on the same global actor");
 auto* reused=paths.forActor(actorA);check(reused&&reused->allocation!=allocation&&reused->path.nodes.empty()&&!reused->path.avoidance.count&&reused->path.flags==0xa6&&reused->path.minimumSquared==65536&&reused->path.maximumSquared==9*65536,"Descriptor allocation generations reset selected storage even when its global actor generation is unchanged");
 check(sim.actors.nativePathIndex(actorA)!=sim.actors.nativeTankIndex(actorA)&&sim.navigationReservations.grid.reservation(100,100)==-1,"Reused path IDs remain distinct from private tank ownership and retire old reservations");
 check(paths.cancel(actorA)&&reused->path.flags==0xa0,"Source descriptor cancellation applies the recovered flag mask");
 const auto stale=actorB;sim.actors.release(actorB);check(!paths.forActor(stale)&&!paths.cancel(stale),"Retired source actor handles cannot access or cancel descriptor storage");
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

//Read-only comparison of a failed ordinary patrol with recovered native data.
int sourceTraining4AcidWitnesses(LevelSimulation& sim,const SourceMissionSystems& systems,int group,bool log){
 if(!systems.nativeCombat||!systems.nativeCombat->nativeNavigationOwner)return 0;auto* owner=static_cast<SourceNativeNavigation*>(systems.nativeCombat->nativeNavigationOwner.get());const auto* row=owner->paths.forActor(sim.actorOwners.wrapper(group));if(!row)return 0;if(log){const auto at=sim.physics.position(sim.level.components.stacks[group].front());std::cerr<<"Training4 first acid avoidance at="<<at.x<<','<<at.z<<" count="<<int(row->path.avoidance.count)<<" witnesses";for(int i=0;i<row->path.avoidance.count;i++)std::cerr<<' '<<int(row->path.avoidance.cells[i][0])<<','<<int(row->path.avoidance.cells[i][1]);std::cerr<<" nodes";for(const auto point:row->path.nodes)std::cerr<<' '<<int(point[0])<<','<<int(point[1]);std::cerr<<'\n';}return row->path.avoidance.count;
}
void sourceTraining4AcidDiagnostic(LevelSimulation& sim,const SourceMissionSystems& systems,int group,int boulder){
 const auto point=sim.physics.position(boulder);const auto actor=sim.actorOwners.body(boulder);const auto snapshot=sourceNavigationSnapshot(sim,&systems);std::cerr<<"Training4 actual b6 XYZ="<<point.x<<','<<point.y<<','<<point.z<<" active="<<sim.level.components.pieces[boulder].active<<" protected="<<int(sim.physics.protectedParts[boulder])<<" held="<<sim.carrier.held<<" attached="<<sim.carrier.attached<<'\n';for(const auto& row:snapshot.actors)if(row.handle.slot==actor.slot&&row.handle.generation==actor.generation){const auto rectangle=NativeNavigationGrid::actorRectangle(row.x,row.z,row.bounds);std::cerr<<"Training4 b6 navigation flags="<<std::hex<<row.state.flags<<std::dec<<" parented="<<row.state.parented<<" spatial="<<row.state.spatialFlags<<" category="<<row.state.privateWord<<" mask="<<std::hex<<row.state.mask()<<std::dec<<" rectangle="<<rectangle[0]<<','<<rectangle[1]<<','<<rectangle[2]<<','<<rectangle[3]<<'\n';}
 if(systems.nativeCombat&&systems.nativeCombat->nativeNavigationOwner){auto* owner=static_cast<SourceNativeNavigation*>(systems.nativeCombat->nativeNavigationOwner.get());if(const auto* row=owner->paths.forActor(sim.actorOwners.wrapper(group))){std::cerr<<"Training4 acid active descriptor flags="<<int(row->path.flags)<<" witnesses="<<int(row->path.avoidance.count);for(int i=0;i<row->path.avoidance.count;i++)std::cerr<<' '<<int(row->path.avoidance.cells[i][0])<<','<<int(row->path.avoidance.cells[i][1]);std::cerr<<'\n';}}
}
void sourceNativeRouteDiagnostic(LevelSimulation& sim,const SourceMissionSystems& systems,int group){
 auto snapshot=sourceNavigationSnapshot(sim,&systems);if(!snapshot.completeAlternate()){std::cerr<<"Training4 native occupancy incomplete";for(const auto& actor:snapshot.actors)if(!actor.currentKnown||!actor.alternateKnown)std::cerr<<' '<<actor.handle.slot<<':'<<actor.state.nativeClass;std::cerr<<'\n';return;}
 const auto stats=sim.drive.actorStats(group);if(!stats.active)return;
 if(systems.nativeCombat&&systems.nativeCombat->nativeNavigationOwner){auto* actual=static_cast<SourceNativeNavigation*>(systems.nativeCombat->nativeNavigationOwner.get());if(const auto* row=actual->paths.forActor(sim.actorOwners.wrapper(group)))std::cerr<<"Source actual descriptor flags="<<int(row->path.flags)<<" status="<<int(row->result.status)<<" nodes="<<row->path.nodes.size()<<" cursor="<<actual->cursor(group).node<<" witnesses="<<int(row->path.avoidance.count)<<'\n';if(const auto* row=actual->paths.forActor(sim.actorOwners.wrapper(group))){std::cerr<<"Source retained avoidance";for(int i=0;i<row->path.avoidance.count;i++)std::cerr<<' '<<int(row->path.avoidance.cells[i][0])<<','<<int(row->path.avoidance.cells[i][1]);std::cerr<<'\n';}}
 const auto& liveOrder=sim.drive.orders[group];std::cerr<<"Source route level="<<sim.level.def.index<<" result="<<int(liveOrder.result)<<" goal="<<liveOrder.x<<","<<liveOrder.z<<" next="<<liveOrder.next<<"/"<<liveOrder.route.size()<<" flags="<<std::hex<<sim.tanks[group].modes.flags<<std::dec<<"\n";if(systems.nativeCombat){const auto& state=systems.nativeCombat->get(group);std::cerr<<"Source native goal="<<state.goal.valid<<":"<<state.goal.x<<","<<state.goal.z<<" region="<<state.goal.region.enabled<<" path="<<state.path<<"\n";}
 //Isolate the portable failure without applying its candidate or changing orders.
 auto& drive=sim.drive;const auto& order=drive.orders[group];double targetX=order.x,targetZ=order.z;auto region=order.region;if(systems.nativeCombat){const auto& goal=systems.nativeCombat->get(group).goal;if(goal.valid){targetX=goal.x;targetZ=goal.z;region=goal.region;}}TankDrive::Search portable(drive.planningScene(group,true),targetX,targetZ,region);int previous=int(portable.phase);size_t work=0;while(portable.pending()&&work++<200000){previous=int(portable.phase);portable.advance(drive,1);}std::cerr<<"Training4 portable recovery phase="<<int(portable.phase)<<" previous="<<previous<<" work="<<work<<" escape="<<portable.escape<<" seed="<<portable.sx<<','<<portable.sz<<" route="<<portable.route.size()<<'\n';
 const auto at=sim.physics.position(sim.level.components.stacks[group].front());std::cerr<<"Training4 native comparison actual group="<<group<<" at "<<at.x<<','<<at.z<<'\n';const int track=sim.level.components.pieces[stats.tracks].variant,owner=sim.level.components.pieces[stats.radar].variant,index=sim.actors.nativeTankIndex(sim.actorOwners.wrapper(group));const bool enemy=sim.level.activationSetup.players.at(owner).control==2;unsigned weight=0;if(group<int(sim.cargo.size()))for(int i=0;i<sim.cargo[group].count;i++)weight+=NativeNavigationPolicy::attachmentWeight(sim.cargo[group].members[i].type);
 //4a3110 checks the next descriptor edge, not the distant order bearing.
 //Keep real private waypoint reservations; only the RNG copy is consumed.
 snapshot.grid.reservations=sim.navigationReservations.grid.reservations;uint32_t seed=sim.physics.randomState;auto random=[&](){seed=seed*0x41c64e6bu+0x3039;return int(seed>>16)&0x7fff;};NativePathDescriptor descriptor;descriptor.request(int32_t(std::trunc(at.x*65536)),int32_t(std::trunc(at.z*65536)),int32_t(std::trunc(targetX*65536)),int32_t(std::trunc(targetZ*65536)),true);NativePathAvoidance avoidance;
 if(sim.level.def.index==27&&group==systems.actors.tankGroup(6)){for(int ref:{7,8}){const int who=systems.actors.tankGroup(ref);const auto pos=sim.physics.position(sim.level.components.stacks[who].front());std::cerr<<"Training4 s6 enemy "<<ref<<" at "<<pos.x<<','<<pos.z<<'\n';}for(int zz=36;zz<=65;zz++){std::cerr<<"Training4 s6 grid "<<zz<<' ';for(int xx=1;xx<=20;xx++){const auto bits=snapshot.grid.mask(xx,zz);const bool c=snapshot.grid.admit(xx,zz,track,owner,index,uint8_t(weight),enemy,NativeNavigationPolicy::Request::Current)==NativeNavigationGrid::Admission::Accepted,d=snapshot.grid.admit(xx,zz,track,owner,index,uint8_t(weight),enemy,NativeNavigationPolicy::Request::Alternate)==NativeNavigationGrid::Admission::Accepted;std::cerr<<(d?(c?'.':'c'):(bits&0x4000u)?'#':(bits&0x1000u)?'q':'x');}std::cerr<<'\n';}std::cerr<<"Training4 s6 active actuator route";for(const auto& point:order.route)std::cerr<<' '<<point[0]<<','<<point[1];std::cerr<<'\n';}
 for(int pass=0;pass<8;pass++){
  NativeGridPath solver(sim.level.def.dimension,sim.level.def.dimension);const auto result=solver.solve(snapshot.grid,{{descriptor.start[0],descriptor.start[1]}},{{descriptor.goal[0],descriptor.goal[1]}},track,owner,index,uint8_t(weight),enemy,0,0,avoidance,random);std::cerr<<"Training4 native route pass="<<pass<<" status="<<int(result.status)<<" nodes="<<result.nodes.size()<<" retainedWitnesses="<<int(avoidance.count)<<" path";for(const auto& point:result.nodes)std::cerr<<' '<<point[0]<<','<<point[1];std::cerr<<'\n';
  if(result.nodes.size()<2)break;const auto a=result.nodes[0],b=result.nodes[1];const int direction=NativeLocalWaypoint::bearing(a[0],a[1],b[0],b[1],random);const auto witnesses=NativeLocalWaypoint::scan(a[0],a[1],direction,sim.level.def.dimension,sim.level.def.dimension,[&](int xx,int zz){return snapshot.grid.admit(xx,zz,track,owner,index,uint8_t(weight),enemy,NativeNavigationPolicy::Request::Current)!=NativeNavigationGrid::Admission::Accepted;});std::cerr<<"Training4 native next edge "<<a[0]<<','<<a[1]<<" -> "<<b[0]<<','<<b[1]<<" direction="<<direction<<" witnesses";for(int i=0;i<witnesses.count;i++)std::cerr<<' '<<witnesses.blocked[i][0]<<','<<witnesses.blocked[i][1];std::cerr<<'\n';if(witnesses.clear())break;for(const auto& actor:snapshot.actors){const auto rectangle=NativeNavigationGrid::actorRectangle(actor.x,actor.z,actor.bounds);bool contributes=false;for(int i=0;i<witnesses.count;i++)contributes|=witnesses.blocked[i][0]>=rectangle[0]&&witnesses.blocked[i][0]<=rectangle[1]&&witnesses.blocked[i][1]>=rectangle[2]&&witnesses.blocked[i][1]<=rectangle[3];if(contributes&&actor.state.mask())std::cerr<<"Source witness actor="<<actor.handle.slot<<" class="<<actor.state.nativeClass<<" source="<<actor.source<<" at="<<actor.x/65536.0<<","<<actor.z/65536.0<<" mask="<<std::hex<<actor.state.mask()<<std::dec<<"\n";}avoidance.append(witnesses);
 }
}

void sourceNavigationAdmissionDiagnostic(LevelSimulation& sim,const SourceMissionSystems& systems,int group,double x,double z){
 const auto snapshot=sourceNavigationSnapshot(sim,&systems);const auto wrapper=sim.actorOwners.wrapper(group);std::cerr<<"Source admission level="<<sim.level.def.index<<" group="<<group<<" private="<<sim.actors.nativeTankIndex(wrapper)<<" current="<<snapshot.completeCurrent()<<" alternate="<<snapshot.completeAlternate()<<" target="<<x<<','<<z<<" mask="<<std::hex<<snapshot.grid.mask(int(x),int(z))<<std::dec<<" reservation="<<snapshot.grid.reservation(int(x),int(z))<<'\n';
 for(const auto& row:snapshot.actors)if(!row.currentKnown)std::cerr<<"Source unresolved navigation actor="<<row.handle.slot<<" class="<<row.state.nativeClass<<" source="<<row.source<<'\n';
}
