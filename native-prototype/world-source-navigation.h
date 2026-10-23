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
  if(state.nativeClass==10||state.nativeClass==11){state.flags=4;row.currentKnown=true;}
  else if(state.nativeClass==3||state.nativeClass==14||state.nativeClass==15||(state.nativeClass>=31&&state.nativeClass<=33)){
   state.flags=4;state.parented=true;row.currentKnown=true;
  }else if(state.nativeClass==23){state.flags=initial&~4u;row.currentKnown=true;}
  else if(body>=0&&(state.nativeClass==0||state.nativeClass==9||state.nativeClass==20||state.nativeClass==28)){
   const auto point=p.position(body);row.x=fixed(point.x);row.z=fixed(point.z);state.flags=p.world.parts[body].flags;
   const int root=c.pieces[body].group;state.parented=sim.actors.valid(sim.actorOwners.wrapper(root))||(sim.carrier.attached&&sim.carrier.held>=0&&c.pieces[sim.carrier.held].group==root)||sim.cargoParent(root)>=0||(p.protectedParts[body]&2);
   const auto worker=std::find_if(sim.factorySheep.begin(),sim.factorySheep.end(),[&](const auto& s){return s.piece==body;});if(worker!=sim.factorySheep.end()&&worker->factory>=0)state.parented=true;
   if(state.nativeClass==0){row.bounds=horizontal(p.world.parts[body].bounds);row.currentKnown=true;}
   else if(body<int(c.meshBindings.size())&&c.meshBindings[body]>=0){row.bounds=horizontal(sourceNavigationMeshBounds(level.meshes.parts.at(c.meshBindings[body])));row.currentKnown=true;}
   // Resource private byte0 has additional runtime writers. C is always
   //true; do not invent its D state from sheep color, pickup category or mode.
   if(state.nativeClass==9)row.alternateKnown=false;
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
    if(state.nativeClass==9)row.alternateKnown=false;
   }else if(state.nativeClass==30){
    std::array<int32_t,4> bounds{{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN}};int children=0;
    for(const auto& child:level.data.entities)if(child.role==7&&child.parent==row.source&&child.mesh>=0){const auto box=horizontal(sourceNavigationMeshBounds(level.meshes.parts.at(child.mesh)));bounds[0]=std::min(bounds[0],box[0]);bounds[1]=std::max(bounds[1],box[1]);bounds[2]=std::min(bounds[2],box[2]);bounds[3]=std::max(bounds[3],box[3]);++children;}
    if(children==3)fromObstacle(index,bounds);
   }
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
inline void sourceNavigationSnapshotTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(const char* selector:{"L:0","L:25","L:5"}){
  LoadedLevel level(selector);LevelSimulation sim(level);auto before=sourceNavigationSnapshot(sim);
  auto complete=[&](const SourceNavigationSnapshot& snapshot){for(const auto& row:snapshot.actors)if(!row.currentKnown)std::cout<<"Unresolved navigation actor "<<row.handle.slot<<" class "<<row.state.nativeClass<<" source "<<row.source<<"\n";return snapshot.completeCurrent();};
  auto find=[&](const SourceNavigationSnapshot& snapshot,WorldActorLedger::Handle h)->const SourceNavigationSnapshot::Actor&{const auto it=std::find_if(snapshot.actors.begin(),snapshot.actors.end(),[&](const auto& row){return row.handle.slot==h.slot&&row.handle.generation==h.generation;});if(it==snapshot.actors.end())throw std::runtime_error("Missing live navigation actor");return *it;};
  check(complete(before)&&before.actors.size()==size_t(sim.actors.count),"Every actual startup native actor has resolved current-request occupancy inputs");
  bool constructors=true,parented=true;for(const auto& row:before.actors){if(row.state.nativeClass==2)constructors&=row.bounds==std::array<int32_t,4>{};if(row.state.nativeClass==0&&row.state.parented)parented&=row.state.mask()==0;}
  check(constructors&&parented,"Saved tanks retain zero constructor bounds and their attached component actors do not duplicate occupancy");
  const auto unknown=sim.actors.allocate();check(!sourceNavigationSnapshot(sim).completeCurrent(),"Unrecovered native actors make destination snapshot explicitly incomplete");sim.actors.release(unknown);
  //Use the actual campaign/tutorial profiles. The independent protection
  //fixture deliberately does not accept Training2's compound predicates.
  std::unique_ptr<SourceMissionSystems> systems;if(level.def.index!=5){systems=std::make_unique<SourceMissionSystems>(sim,level.def.index==25?SourceMissionProfile::Training2:SourceMissionProfile::StoneAge1);systems->audio.point=[](){return ContactVector{};};}
  sim.step();const auto after=sourceNavigationSnapshot(sim,systems.get());
  check(complete(after),"Normal source physics/mission step resolves moving bodies and live protection actors");
  bool posed=true,fields=true;int protectedActors=0;for(const auto& row:after.actors){
   if(row.state.nativeClass==2)posed&=row.bounds==NativeNavigationGrid::tankWrapperBounds;
   if(row.state.nativeClass==26){++protectedActors;fields&=!row.state.parented&&row.currentKnown&&row.state.mask()!=0;}
   if(row.state.nativeClass==27)fields&=row.state.parented&&row.state.mask()==0;
  }
  check(posed,"First committed source pose establishes original half-unit tank footprints independently of component envelopes");
  check(fields,"Actual protection wrappers occupy the grid while their visible shells and protected children remain parented");
  if(level.def.index==0)check(protectedActors>0,"StoneAge1 protection scripts supply actual native wrappers to the shared occupancy producer");
  const auto frozen=after.grid.masks;sim.paused=true;sim.step();check(sourceNavigationSnapshot(sim,systems.get()).grid.masks==frozen,"Pause freezes actual actor positions and protection footprint state");sim.paused=false;
  auto independent=[&](){for(size_t id=0;id<level.components.pieces.size();id++)if(sim.actors.valid(sim.actorOwners.body(int(id)))&&!sim.actors.valid(sim.actorOwners.wrapper(level.components.pieces[id].group))&&!(sim.physics.protectedParts[id]&2))return int(id);return -1;};
  int loose=independent();
  if(loose<0&&systems){for(int ref=0;ref<int(systems->protectedRefs.size());ref++)if(systems->protectedRefs[ref])systems->vm.action({52,false,{ref}},0);systems->fieldOwners.flush();systems->fields.sync();loose=independent();}
  //The finale may have no loose tank parts. Promote an actual source resource
  //through the same registration used by picking it up, preserving its actor.
  if(loose<0)for(size_t obstacle=0;obstacle<sim.physics.world.obstacles.size();obstacle++)if(sim.resourceObstacle(int(obstacle))){loose=sim.registerResource(int(obstacle));if(loose>=0)break;}
  check(loose>=0,"Actual source scene retains an independent actor for carrier-parenting coverage");
  const auto looseActor=sim.actorOwners.body(loose);const auto savedClass=sim.actors.slots[looseActor.slot].nativeClass;const auto savedSpatial=sim.actors.slots[looseActor.slot].nativeSpatialFlags;
  sim.actors.bindNativeMetadata(looseActor,42,savedSpatial);check(!sourceNavigationSnapshot(sim,systems.get()).completeCurrent(),"A body binding cannot stand in for an unsupported native constructor class");sim.actors.bindNativeMetadata(looseActor,savedClass,savedSpatial);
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
