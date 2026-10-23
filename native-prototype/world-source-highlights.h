#pragma once
//4bc040 resolves wrappers once;440ce0 stores the arrow on that actual actor.
// Generation checks are the port's existing lifetime bookkeeping.
struct SourceMissionHighlights {
 struct Request {
  SourceMissionActors::HighlightActor target;bool active=false;int sequence=7;uint32_t revision=0;
  std::array<int,5> geometry{{-1,-1,-1,-1,-1}};std::array<int,4> bounds{};
 };
 LevelSimulation& simulation;SourceMissionActors& actors;std::vector<Request> requests;MissionHighlights arrows;
 SourceMissionHighlights(LevelSimulation& sim,SourceMissionActors& names):simulation(sim),actors(names),requests(WorldActorLedger::Capacity),arrows(loadHighlights(sim.level.world),WorldActorLedger::Capacity){
  arrows.enabled=true;arrows.requested=[this](int slot){const auto& r=requests.at(slot);return r.active&&simulation.actors.valid(r.target.actor);};arrows.sequence=[this](int slot){return requests.at(slot).sequence;};arrows.revision=[this](int slot){return requests.at(slot).revision;};
 }
 SourceMissionHighlights(const SourceMissionHighlights&)=delete;SourceMissionHighlights& operator=(const SourceMissionHighlights&)=delete;
 bool request(int ref,int sequence,bool on){
  if(simulation.paused)return false;const auto target=actors.highlightActor(ref);if(!simulation.actors.valid(target.actor))return false;
  auto& r=requests.at(target.actor.slot);if(!on){r.active=false;return true;}sequence=uint8_t(sequence);if(sequence!=7)throw std::runtime_error("Unrecovered source mission arrow sequence");
  r.target=target;r.active=true;r.sequence=sequence;++r.revision;r.geometry={{-1,-1,-1,-1,-1}};return true;
 }
 void step(){if(!simulation.paused)arrows.step();}
 bool target(int slot,MissionHighlightTarget& out){
  auto& r=requests.at(slot);if(!r.active||!simulation.actors.valid(r.target.actor))return false;auto& sim=simulation;auto& level=sim.level;auto& c=level.components;
  if(r.target.receiver>=0){
   auto* receiver=sim.receiver(r.target.receiver);if(!receiver||level.sourceRetired(receiver->source))return false;const auto& root=level.data.entities.at(receiver->source);const auto& child=level.data.entities.at(receiver->shell);const int mesh=sim.receiverShellMesh(*receiver);
   const std::array<int,5> key{{mesh,receiver->state.shellYaw,root.angles[0],root.angles[1],root.angles[2]}};
   if(r.geometry!=key){auto angles=child.angles;angles[1]=(angles[1]+receiver->state.shellYaw)&4095;const auto geometry=compoundPartMesh(level.meshes,{{mesh,{child.source[0]/65536.0,child.source[1]/65536.0,child.source[2]/65536.0},angles}});const auto image=rasterPartMeshGeometry(level.meshes,geometry,root.angles[0],root.angles[1],root.angles[2],{1,1,1},false,512);r.bounds={{image.x,image.y,image.sprite.width,image.sprite.height}};r.geometry=key;}
   const double x=root.source[0]/65536.0,y=root.source[1]/65536.0,z=root.source[2]/65536.0;out.pose={int(std::floor((x-z)*24+(level.def.dimension-1)*24+48))+r.bounds[0],int(std::floor((x+z)*12+234-y*(6*7.9289566e-05*65536)))+r.bounds[1],0};out.width=r.bounds[2];out.height=r.bounds[3];const auto point=sim.receiverChildPosition(*receiver,receiver->shell);out.centerX=int((point.x-point.z)*24+(level.def.dimension-1)*24+48);return true;
  }
  int body=r.target.body;if(body<0&&r.target.source>=0)body=level.entityToPiece.at(r.target.source);
  if(body>=0){if(!c.pieces.at(body).active)return false;const auto* worker=sim.worker(body);out.pose=worker&&worker->factory>=0?c.meshPose(body):c.pose(body);const auto& sprite=c.artwork.sprites.at(out.pose.sprite);out.width=sprite.width;out.height=sprite.height;out.centerX=c.focus(body)[0];return true;}
  const int source=r.target.source;if(source<0||level.sourceRetired(source))return false;const auto custom=level.sceneOverrides.find(source);out.pose=custom==level.sceneOverrides.end()?level.poses.at(source):custom->second;if(out.pose.sprite<0)return false;const auto& sprite=level.scene.sprites.at(out.pose.sprite);out.width=sprite.width;out.height=sprite.height;const auto& at=level.data.entities.at(source).source;out.centerX=int((at[0]/65536.0-at[2]/65536.0)*24+(level.def.dimension-1)*24+48);return true;
 }
 void update(int cameraX,int cameraY){arrows.update(cameraX,cameraY,[this](int slot,MissionHighlightTarget& out){return target(slot,out);});}
};

void sourceMissionHighlightTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(const auto* selector:{"L:0","L:25"}){
  LoadedLevel level(selector);LevelSimulation sim(level);SourceMissionActors names(sim,loadMissionData(level.def.name,level.def.index));SourceMissionHighlights h(sim,names);
  std::vector<int> refs;for(const auto& record:names.data.program.records)for(const auto* list:{&record.yes,&record.no})for(const auto& command:*list)if(command.opcode==63&&std::find(refs.begin(),refs.end(),command.args[0])==refs.end())refs.push_back(command.args[0]);if(level.def.index==0)refs.push_back(14);
  const int actors=sim.actors.count;const auto bodies=level.components.pieces.size(),sources=level.data.entities.size(),sprites=level.scene.sprites.size(),meshes=level.meshes.parts.size();const auto seed=sim.physics.randomState;
  for(int ref:refs){
   const auto binding=names.highlightActor(ref);check(sim.actors.valid(binding.actor)&&h.request(ref+65536,263,true),"Every original source/Training2 highlight target resolves with native reference/sequence narrowing");h.step();MissionHighlightTarget target;check(h.target(binding.actor.slot,target)&&target.width>0&&target.height>0,"Resolved original actor supplies actual render bounds");
   const int x=target.centerX-W/2,y=target.pose.y-H/2;h.update(x,y);check(h.arrows.artwork.instances.size()==1&&h.arrows.artwork.instances[0].x==target.centerX-16&&h.arrows.frames[binding.actor.slot]==0,"Original script targets draw one actor-bound sequence7 arrow");const auto frame=h.arrows.frames[binding.actor.slot];h.update(x,y);check(h.arrows.frames[binding.actor.slot]==frame,"Render-only source marker updates cannot advance the native arrow clock");check(h.request(ref,0,false),"Native clear resolves the current script actor");h.step();h.update(x,y);check(h.arrows.artwork.instances.empty(),"Cleared original actor leaves no arrow");
  }
  check(sim.actors.count==actors&&level.components.pieces.size()==bodies&&level.data.entities.size()==sources&&level.scene.sprites.size()==sprites&&level.meshes.parts.size()==meshes&&sim.physics.randomState==seed,"Source highlight requests/rendering preserve bodies, source records, sprites, meshes, actors and gameplay RNG");
  const int ref=refs.front();const auto binding=names.highlightActor(ref);h.request(ref,7,true);h.step();h.step();const auto frame=h.arrows.frames[binding.actor.slot];sim.paused=true;check(!h.request(ref,0,false),"Pause rejects source marker state changes");h.step();check(h.arrows.frames[binding.actor.slot]==frame,"Pause freezes source marker animation");sim.paused=false;h.request(ref,0,false);h.step();
  if(level.def.index!=0)continue;
  bool refused=false;try{h.request(17,7,true);}catch(const std::runtime_error&){refused=true;}check(refused,"Unrecovered gate render redirect refuses a guessed target");refused=false;try{h.request(31,7,true);}catch(const std::runtime_error&){refused=true;}check(refused,"Unrecovered factory render redirect refuses a guessed target");
  const int group=names.tankGroup(6),top=level.components.stacks[group].back();const auto original=names.highlightActor(6);check(original.body==top&&original.actor.slot==sim.actorOwners.body(top).slot&&h.request(6,7,true),"Original tank highlight redirects to its current last member");h.step();MissionHighlightTarget target;h.target(original.actor.slot,target);const int cx=target.centerX-W/2,cy=target.pose.y-H/2;
  check(sim.physics.retireDamagedMember(top),"Marker lifetime fixture retires the real original top component");sim.physics.flushRemovals();sim.refresh();names.capture();h.update(cx,cy);check(h.arrows.artwork.instances.empty()&&!sim.actors.valid(original.actor),"A destroyed bound component does not move its arrow to the surviving stack");const auto reused=sim.actors.allocate();check(reused.slot==original.actor.slot&&reused.generation!=original.actor.generation,"Marker fixture reuses the original native global slot");h.update(cx,cy);check(h.arrows.artwork.instances.empty(),"Reused actor slots cannot inherit a former generation's arrow");sim.actors.release(reused);check(h.request(6,7,true)&&names.highlightActor(6).body==level.components.stacks[group].back(),"A later explicit request resolves the tank's new last component");h.step();h.update(cx,cy);check(h.arrows.artwork.instances.size()==1,"Explicit re-request creates the new actor's own arrow");h.request(6,0,false);h.step();
  const auto sheep=names.highlightActor(5);check(sheep.body<0&&h.request(5,7,true),"Unpromoted original sheep binds its existing resource actor");h.step();int obstacle=-1;for(size_t i=0;i<sim.physics.world.sourceObstacles.size();i++)if(sim.physics.world.sourceObstacles[i][0]==1&&sim.physics.world.sourceObstacles[i][1]==names.sources[5])obstacle=int(i);const int body=sim.registerResource(obstacle);sim.render();check(body>=0&&sim.actorOwners.body(body).slot==sheep.actor.slot&&sim.actorOwners.body(body).generation==sheep.actor.generation,"Resource promotion preserves the already highlighted native identity");h.target(sheep.actor.slot,target);const int before=target.centerX;sim.physics.translate(level.components.pieces[body].group,{1,0,0});sim.render();h.target(sheep.actor.slot,target);check(target.centerX==before+24,"Actor-bound resource arrow follows its actual promoted body");h.request(5,0,false);h.step();
  auto& worker=*sim.worker(body);worker.factory=0;worker.mode=0x20;worker.radius=2.7;worker.frame=7;sim.factories[0].addSheep();sim.workerPose(worker);sim.render();h.request(5,7,true);h.step();h.target(sheep.actor.slot,target);check(target.pose.sprite==level.components.dynamicSlots[body]&&target.pose.sprite!=worker.visualSprite,"Running sheep marker uses its own mesh bounds rather than the factory's enlarged depth-mask canvas");h.request(5,0,false);h.step();sim.detachWorker(worker);
  const auto shell=names.highlightActor(32);auto* receiver=sim.receiver(names.sources[32]);check(receiver&&shell.receiver==receiver->source&&shell.actor.slot==sim.actorOwners.staticActor(receiver->source,12).slot&&h.request(32,7,true),"Compound receiver highlight resolves its original shell child");h.step();h.target(shell.actor.slot,target);const int rx=target.centerX-W/2,ry=target.pose.y-H/2;const auto shellFrame=h.arrows.frames[shell.actor.slot];sim.requestReceiver(receiver->source,true);for(int tick=0;tick<4;tick++)sim.stepReceivers();sim.render();h.update(rx,ry);check(h.arrows.artwork.instances.size()==1&&h.arrows.frames[shell.actor.slot]==shellFrame&&sim.actors.valid(shell.actor),"Opening/spinning shell retains actor-bound arrow and render-only clock stability");h.request(32,0,false);h.step();
 }
 std::cout<<checks<<" source mission resolved-actor highlight and render lifecycle checks passed\n";
}
