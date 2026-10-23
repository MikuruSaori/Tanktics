#pragma once
//Source path ownership and solver types, included after LevelSimulation.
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
struct SourceMissionSystems;
inline SourceNavigationSnapshot sourceNavigationSnapshot(const LevelSimulation& sim,const SourceMissionSystems* systems=nullptr);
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
 struct Query {int tracks=0,owner=0,privateIndex=-1;uint8_t attached=0;bool enemy=false;};
 bool query(WorldActorLedger::Handle actor,Query& out)const{
  const int group=sim.actorOwners.wrapperForActor(actor);if(group<0)return false;const auto stats=tankComposition(sim.level.components,sim.drive.data,group);if(!stats.active)return false;
  const int owner=sim.level.components.pieces[stats.radar].variant,privateIndex=sim.actors.nativeTankIndex(actor);if(owner<0||owner>=int(sim.level.activationSetup.players.size())||privateIndex<0)return false;
  unsigned weight=0;if(group<int(sim.cargo.size())){const auto& cargo=sim.cargo[group];if(cargo.count<0||cargo.count>int(cargo.members.size()))return false;for(int i=0;i<cargo.count;i++){const int type=cargo.members[i].type;if(type<0||type>255)return false;weight+=NativeNavigationPolicy::attachmentWeight(type);}}
  out={sim.level.components.pieces[stats.tracks].variant,owner,privateIndex,uint8_t(weight),sim.level.activationSetup.players[owner].control==2};return true;
 }
 bool local(WorldActorLedger::Handle actor,NativePathDescriptor::Cell from,NativePathDescriptor::Cell to,NativeLocalWaypoint::Result& witnesses){
  Query q;if(!query(actor,q))return false;const int direction=NativeLocalWaypoint::bearing(from[0],from[1],to[0],to[1],[&](){return sim.physics.random();});
  const auto& grid=sim.navigationReservations.grid;witnesses=NativeLocalWaypoint::scan(from[0],from[1],direction,grid.width,grid.height,[&](int x,int z){return grid.admit(x,z,q.tracks,q.owner,q.privateIndex,q.attached,q.enemy,NativeNavigationPolicy::Request::Current)!=NativeNavigationGrid::Admission::Accepted;});return true;
 }
 //Unrepresented input cannot turn into a false NoRoute result. Leave that
 //descriptor pending, and continue any other supported work in registry order.
 template<class Random> int step(const SourceNavigationSnapshot& snapshot,Random random){
  if(sim.paused||!snapshot.completeAlternate())return 0;
  return scheduler.step([&](){sim.navigationReservations.replaceMasks(snapshot.grid);},[&](int index)->uint8_t*{auto* row=lookup(index);Query q;return row&&supported(*row)&&query(row->actor,q)?&row->path.flags:nullptr;},[&](int index,int mode){
   auto& row=*lookup(index);Query q;if(!query(row.actor,q))return false;row.result=nativeSolveDescriptor(row.path,solver,sim.navigationReservations.grid,q.tracks,q.owner,q.privateIndex,q.attached,q.enemy,mode!=0,random);return row.result.ready();
  });
 }
};
