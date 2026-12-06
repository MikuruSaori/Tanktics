#pragma once
//4bb680 captures the named runtime UID;425b10 reads that actor's root transform.
// Generation validation uses the port's existing lifetime bookkeeping.
struct SourceMissionCamera {
 SourceMissionActors& names;MissionPresentation& presentation;
 WorldActorLedger::Handle actor;int ref=-1;ContactVector ground;bool nativeActorFollow=false;
 SourceMissionCamera(SourceMissionActors& n,MissionPresentation& p):names(n),presentation(p){}
 bool playerFollow()const{return presentation.cameraMode==0||presentation.cameraMode==1;}
 //482300 ->424830 sets the camera's raw UID/mode1 directly, without a
 //named script reference.425b10 reads its current applied actor position.
 bool followNativeActor(WorldActorLedger::Handle target,bool preflight=false){
  auto& sim=names.simulation;if(sim.paused||!sim.nativeResources||!sim.actors.valid(target)||!sim.nativeActorAppliedPose(*sim.nativeResources,target))return false;
  if(preflight)return true;actor=target;ref=-1;nativeActorFollow=true;presentation.cameraMode=2;presentation.cameraObject=-1;return true;
 }
 bool command(int op,const std::vector<int>& args){
  if(op==24||op==25||op==26)nativeActorFollow=false;
  if(op==24){actor={};ref=-1;return true;}
  if(op==25){ref=uint16_t(args.at(0));if(!names.mapped(ref))throw std::runtime_error("Unmapped source camera actor");actor={};if(!names.gone(ref)&&names.live(ref))actor=names.simulation.actors.handle(names.data.named.at(ref).runtime);return true;}
  if(op==26){const int x=args.at(0),z=args.at(1);auto& sim=names.simulation;if(x<0||z<0||x>=sim.level.def.dimension||z>=sim.level.def.dimension)throw std::runtime_error("Source camera ground target outside reviewed map");ground={double(x),sim.physics.world.height(x,z)/65536.0,double(z)};actor={};ref=-1;return true;}return false;
 }
 bool point(ContactVector& out)const{
  if(presentation.cameraMode==3){out=ground;return true;}
  if(presentation.cameraMode==2&&nativeActorFollow){auto& sim=names.simulation;if(!sim.nativeResources||!sim.actors.valid(actor))return false;const auto* pose=sim.nativeActorAppliedPose(*sim.nativeResources,actor);if(!pose)return false;out=SourceCombat::worldPoint({pose->world[3],pose->world[7],pose->world[11]});return true;}
  if(presentation.cameraMode!=2||ref<0||!names.simulation.actors.valid(actor)||names.gone(ref)||!names.live(ref))return false;
  auto& sim=names.simulation;auto& level=sim.level;if(names.gateRefs.at(ref)>=0){const auto& p=level.structures.gates.at(names.gateRefs[ref]).position;out={p[0]/65536.0,p[1]/65536.0,p[2]/65536.0};return true;}
  if(names.structureRefs.at(ref)>=0){const auto& p=level.structures.parts.at(names.structureRefs[ref]).position;out={p[0]/65536.0,p[1]/65536.0,p[2]/65536.0};return true;}
  const int source=names.sources.at(ref);if(names.data.named.at(ref).type==6){const int group=names.tankGroup(ref);if(group<0||level.components.stacks.at(group).empty())return false;out=sim.physics.position(level.components.stacks[group].front());return true;}
  if(level.data.entities.at(source).role==14){if(!sim.nativeResources)return false;const auto* pose=sim.nativeActorAppliedPose(*sim.nativeResources,actor);if(!pose)return false;out=SourceCombat::worldPoint({pose->world[3],pose->world[7],pose->world[11]});return true;}
  const int body=level.entityToPiece.at(source);if(body>=0){out=sim.physics.position(body);return true;}const auto& p=level.data.entities.at(source).source;out={p[0]/65536.0,p[1]/65536.0,p[2]/65536.0};return true;
 }
 // Reuse the port's existing projection and view bounds. Native water shake
 // and camera dynamics are separate; this adapter does not approximate them.
 bool apply(Camera& camera)const{if(names.simulation.paused)return false;ContactVector at;if(!point(at))return false;auto& level=names.simulation.level;camera.x=int((at.x-at.z)*24+(level.def.dimension-1)*24+48)-(camera.left+camera.right)/2;camera.y=int((at.x+at.z)*12+234-at.y*(6*7.9289566e-05*65536))-(camera.top+camera.bottom)/2;if(nativeActorFollow)camera.x=std::clamp(camera.x,-double(camera.left),double(level.world.w-camera.right));else camera.move(level.world,0,0);return true;}
};

void sourceMissionCameraTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(const auto* selector:{"L:0","L:25"}){LoadedLevel level(selector);LevelSimulation sim(level);SourceMissionActors names(sim,loadMissionData(level.def.name,level.def.index));MissionPresentation presentation;SourceMissionCamera view(names,presentation);auto command=[&](int op,const std::vector<int>& args){presentation.presentationEffect(op,args);return view.command(op,args);};check(view.playerFollow(),"Existing source free play preserves crane follow before script camera commands");const auto seed=sim.physics.randomState;const int count=sim.actors.count;const auto bodies=level.components.pieces.size(),sources=level.data.entities.size();std::vector<int> refs;
  for(const auto& record:names.data.program.records)for(const auto* branch:{&record.yes,&record.no})for(const auto& c:*branch)if(c.opcode==25&&std::find(refs.begin(),refs.end(),c.args[0])==refs.end())refs.push_back(c.args[0]);
  for(int ref:refs){check(command(25,{ref+65536})&&!view.playerFollow()&&sim.actors.valid(view.actor)&&view.actor.slot==int(names.data.named[ref].runtime),"Every actual original camera25 target binds its native root UID with low16 reference narrowing");ContactVector point;check(view.point(point),"Every actual campaign/Training2 named camera root resolves");for(bool sidebar:{true,false}){Camera camera;camera.left=sidebar?104:8;camera.right=632;camera.top=8;camera.bottom=472;camera.reset(level.world);Camera expected=camera;expected.x=int((point.x-point.z)*24+(level.def.dimension-1)*24+48)-(expected.left+expected.right)/2;expected.y=int((point.x+point.z)*12+234-point.y*(6*7.9289566e-05*65536))-(expected.top+expected.bottom)/2;expected.move(level.world,0,0);check(view.apply(camera)&&camera.x==expected.x&&camera.y==expected.y,"Script camera uses current sidebar framing and clamps through existing world bounds");const auto x=camera.x,y=camera.y;sim.paused=true;check(!view.apply(camera)&&camera.x==x&&camera.y==y,"Pause preserves camera position without advancing world state");sim.paused=false;}}
  command(26,{level.def.dimension/2,level.def.dimension/2});ContactVector point;check(view.point(point)&&point.y==sim.physics.world.height(point.x,point.z)/65536.0,"Ground camera command captures actual reviewed map terrain height");command(24,{});check(view.playerFollow()&&!view.point(point)&&!sim.actors.valid(view.actor),"Camera24 restores shared crane follow and clears prior actor focus");check(!view.command(63,{0,7}),"Unrelated highlight commands cannot change source camera binding");check(sim.physics.randomState==seed&&sim.actors.count==count&&level.components.pieces.size()==bodies&&level.data.entities.size()==sources,"Script camera requests/rendering preserve actors, source bodies and gameplay RNG");
  const int ref=0,body=level.entityToPiece[names.sources[ref]];check(body>=0&&command(25,{ref}),"Camera movement fixture targets an actual named loose source component");view.point(point);const auto before=point;sim.physics.translate(level.components.pieces[body].group,{1,0,2});check(view.point(point)&&point.x==before.x+1&&point.z==before.z+2,"Camera follows the actual live actor root rather than authored source coordinates");const auto handle=view.actor;check(sim.physics.retireScriptedMember(body),"Camera lifetime fixture uses actual scripted retirement");sim.physics.flushRemovals();sim.refresh();names.capture();Camera camera;camera.reset(level.world);const auto x=camera.x,y=camera.y;check(!view.point(point)&&!view.apply(camera)&&camera.x==x&&camera.y==y,"Retired camera actor retains the current view without jumping to a replacement");const auto reused=sim.actors.allocate();check(reused.slot==handle.slot&&reused.generation!=handle.generation&&!view.point(point),"Reused native UID cannot inherit an old camera binding");sim.actors.release(reused);command(24,{});check(view.playerFollow(),"Crane camera follow resumes after a retired cutscene target");
 }
 std::cout<<checks<<" source mission camera actor, framing and lifecycle checks passed\n";
}
