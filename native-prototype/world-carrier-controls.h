#include "world-camera-cadence.h"
#pragma once
// Optional presentation modernization. Never writes to camera/actor simulation
// state; snapshots retain one fixed update of display latency, not prediction.
struct CarrierRenderMotion {
 struct BodyPose {double x=0,y=0,z=0;int group=-1,model=-1,type=-1;uint64_t topology=0,birth=0;uint32_t flags=0;bool active=false,overrideMesh=false;};
 struct NativePose {int slot=-1;uint64_t generation=0;std::array<int32_t,3> point{};uint64_t continuity=0;bool peer=false;};
 struct Pose {double cameraX,cameraY,x,y,z;int held;bool visible;std::vector<BodyPose> bodies;std::vector<NativePose> native;bool attached=false;NativePose peerRig{},peerLoad{};};
 // A packet burst can move the remote crane several authored positions in a
 // native tick. Keep its observed waypoints for a short draw-only catch-up.
 struct PeerPresentation {
  static constexpr double BurstDistance=1.6, WorldUnitsPerSecond=24;
  static constexpr uint64_t MaxTailNs=98000000;
  struct Waypoint {ContactVector point;uint64_t at;};
  std::array<Waypoint,4> waypoints{};
  size_t count=0;
  Waypoint start{};
  std::optional<ContactVector> authority;
  ContactVector bias{};
  static double distance(ContactVector a,ContactVector b){
   const auto delta=a-b;
   return std::hypot(delta.x-delta.z,(delta.x+delta.z)*.5);
  }
  void reset(){*this={};}
  ContactVector sample(uint64_t now){
   while(count&&waypoints[0].at<=now){
    start=waypoints[0];
    for(size_t i=1;i<count;++i)waypoints[i-1]=waypoints[i];
    --count;
   }
   if(!count)return start.point;
   const double phase=double(now-start.at)/double(waypoints[0].at-start.at);
   return start.point+(waypoints[0].point-start.point)*phase;
  }
  void retime(ContactVector visible,uint64_t now){
   start={visible,now};
   std::array<double,4> lengths{};
   double total=0;
   auto from=visible;
   for(size_t i=0;i<count;++i){
    lengths[i]=distance(from,waypoints[i].point);
    total+=lengths[i];
    from=waypoints[i].point;
   }
   if(total==0){count=0;return;}
   const double duration=std::min(double(MaxTailNs),total*1e9/WorldUnitsPerSecond);
   double along=0;
   for(size_t i=0;i<count;++i){
    along+=lengths[i];
    waypoints[i].at=now+uint64_t(std::llround(duration*along/total));
   }
  }
  void observe(ContactVector before,ContactVector exact,ContactVector normal,uint64_t now){
   bias={};
   const bool wasActive=count>0;
   const auto visible=wasActive?sample(now):normal;
   if(!authority||distance(*authority,exact)>0){
    authority=exact;
    if(count==waypoints.size()){count=0;return;}
    if(wasActive||distance(before,exact)>BurstDistance){
     waypoints[count++]={exact,now};
     retime(visible,now);
    }
   }
   if(count||wasActive){
    const auto point=sample(now);
    bias={point.x-normal.x,0,point.z-normal.z};
   }
  }
 };
 Pose previous{},current{};bool valid=false;CameraPresentationCadence panPresentation;
 PeerPresentation peerPresentation;
 static bool sameNative(const NativePose& a,const NativePose& b){
  return a.slot==b.slot&&a.generation==b.generation&&a.continuity==b.continuity;
 }
 void observePeerPresentation(uint64_t now,double alpha,bool smooth){
  const auto& before=previous.peerRig;
  const auto& after=current.peerRig;
  if(!smooth||!valid||after.slot<0||!sameNative(before,after)||!sameNative(previous.peerLoad,current.peerLoad)){
   peerPresentation.reset();
   return;
  }
  const ContactVector first{before.point[0]/65536.,0,before.point[2]/65536.};
  const ContactVector last{after.point[0]/65536.,0,after.point[2]/65536.};
  peerPresentation.observe(first,last,first+(last-first)*std::clamp(alpha,0.,1.),now);
 }
 static BodyPose body(const Components& c,int id,uint32_t flags=0){const auto& p=c.pieces[id];uint64_t topology=1469598103934665603ull;if(p.group>=0&&p.group<int(c.stacks.size()))for(int member:c.stacks[p.group])topology=(topology^uint64_t(member+1))*1099511628211ull;return {p.x+p.offsetX,p.y,p.z+p.offsetZ,p.group,p.model,p.entityType,topology,p.animationBirth,flags,p.active,id<int(c.visualMeshes.size())&&c.visualMeshes[id]>=0};}
 static Pose capture(const Camera& camera,const Crane& crane,const ContactPhysics* physics=nullptr){Pose out{camera.x,camera.y,crane.x,crane.y,crane.z,crane.held,crane.visible,{}};out.attached=crane.attached;out.bodies.reserve(crane.c.pieces.size());for(int id=0;id<int(crane.c.pieces.size());id++)out.bodies.push_back(body(crane.c,id,physics&&id<int(physics->world.parts.size())?physics->world.parts[id].flags:0));return out;}
 void reset(){valid=false;panPresentation.reset();peerPresentation.reset();}
 void shiftView(double x,double y){panPresentation.shift(x,y);if(valid){previous.cameraX+=x;current.cameraX+=x;previous.cameraY+=y;current.cameraY+=y;}}
 // Native player-follow updates can legitimately exceed the heuristic cut
 // distances after a mouse flick, especially when zoomed out. Hosts identify
 // that continuous update explicitly; scripted/unclassified snapshots retain
 // the cut guard. Home, focus and view changes reset their snapshot owner.
 void tick(const Pose& before,const Pose& after,bool continuousFollow=false){if(before.visible!=after.visible||std::abs(after.x-before.x)>=16||std::abs(after.y-before.y)>=16||std::abs(after.z-before.z)>=16)panPresentation.reset();previous=before;current=after;valid=before.visible==after.visible&&(continuousFollow||(std::abs(after.x-before.x)<16&&std::abs(after.y-before.y)<16&&std::abs(after.z-before.z)<16&&std::abs(after.cameraX-before.cameraX)<256&&std::abs(after.cameraY-before.cameraY)<256));}
 static double blend(double a,double b,double alpha){return a+(b-a)*std::clamp(alpha,0.0,1.0);}
 bool matches(const Camera& camera,const Crane& crane)const{return valid&&camera.x==current.cameraX&&camera.y==current.cameraY&&crane.x==current.x&&crane.y==current.y&&crane.z==current.z&&crane.held==current.held&&crane.visible==current.visible&&crane.attached==current.attached;}
 static bool sameBodyIdentity(const BodyPose& a,const BodyPose& b){return a.active&&b.active&&a.model==b.model&&a.type==b.type&&a.birth==b.birth&&a.flags==b.flags&&a.overrideMesh==b.overrideMesh;}
 static bool sameBody(const BodyPose& a,const BodyPose& b){return sameBodyIdentity(a,b)&&a.group==b.group&&a.topology==b.topology;}
 ContactVector rawBodyPosition(const Components& c,int id,double alpha)const{
  if(id<0||id>=int(c.pieces.size()))return {};const auto& part=c.pieces[id];const ContactVector point{part.x+part.offsetX,part.y,part.z+part.offsetZ};
  if(!valid||id>=int(previous.bodies.size())||id>=int(current.bodies.size()))return point;const auto& a=previous.bodies[id];const auto& b=current.bodies[id];const auto now=body(c,id,b.flags);
  const bool cargoHandoff=previous.held!=current.held&&(id==previous.held||id==current.held)&&b.group>=0&&b.group<int(c.stacks.size())&&c.stacks[b.group]==std::vector<int>{id}&&sameBodyIdentity(a,b);
  if((!sameBody(a,b)&&!cargoHandoff)||!sameBody(b,now)||now.x!=b.x||now.y!=b.y||now.z!=b.z||std::abs(a.x-b.x)>=16||std::abs(a.y-b.y)>=16||std::abs(a.z-b.z)>=16)return point;
  return {blend(a.x,b.x,alpha),blend(a.y,b.y,alpha),blend(a.z,b.z,alpha)};
 }
 // Keep the crane and an actually attached load aligned with the displayed map.
 // Invert the existing isometric projection using the actual integer crop delta.
 ContactVector panWorldCorrection()const{if(!panPresentation.known||!panPresentation.armed)return {};const double x=int(panPresentation.display.x)-int(panPresentation.source.x),y=int(panPresentation.display.y)-int(panPresentation.source.y);return {(x+2*y)/48,0,(2*y-x)/48};}
 ContactVector bodyPosition(const Components& c,int id,double alpha)const{auto point=rawBodyPosition(c,id,alpha);if(!valid||!current.attached||current.held<0||current.held>=int(c.pieces.size())||current.held>=int(current.bodies.size())||id<0||id>=int(current.bodies.size())||id>=int(c.pieces.size()))return point;const auto& held=current.bodies[current.held];const auto& part=current.bodies[id];if(!held.active||held.group<0||part.group!=held.group||!sameBody(held,body(c,current.held,held.flags))||!sameBody(part,body(c,id,part.flags)))return point;return point+panWorldCorrection();}
 std::array<int,2> bodyOffset(const Components& c,int id,double alpha)const{
  if(id<0||id>=int(c.pieces.size()))return {};const auto at=bodyPosition(c,id,alpha);const auto& part=c.pieces[id];const double x=at.x-part.x-part.offsetX,y=at.y-part.y,z=at.z-part.z-part.offsetZ;return {int(std::lround((x-z)*24)),int(std::lround((x+z)*12-y*(6*7.9289566e-05*65536)))};
 }
 std::vector<SceneryInstance> selectionInstances(const Scenery& scene,const Camera& camera,const BirdMagnet& bird,int id,double alpha,const std::vector<int>* owners=nullptr)const{auto out=scene.instances;if(!matches(camera,bird.crane))return out;for(size_t i=0;i<out.size();i++){const auto offset=bodyOffset(bird.crane.c,owners&&i<owners->size()?(*owners)[i]:id,alpha);out[i].x+=offset[0];out[i].y+=offset[1];}return out;}
 ContactVector position(const Camera& camera,const Crane& crane,double alpha)const{if(!matches(camera,crane))return {crane.x,crane.y,crane.z};return ContactVector{blend(previous.x,current.x,alpha),blend(previous.y,current.y,alpha),blend(previous.z,current.z,alpha)}+panWorldCorrection();}
 Camera view(const Camera& camera,const Crane& crane,double alpha)const{Camera out=camera;if(matches(camera,crane)){out.x=blend(previous.cameraX,current.cameraX,alpha);out.y=blend(previous.cameraY,current.cameraY,alpha);}return out;}
 Camera mobileView(const Camera& camera,const Crane& crane,double alpha,uint64_t frame,bool eligible,bool manual){auto out=view(camera,crane,alpha);const auto p=panPresentation.sample({out.x,out.y},frame,eligible&&matches(camera,crane),manual,{camera.left,camera.top,camera.right,camera.bottom});out.x=p.x;out.y=p.y;return out;}
 std::vector<SceneryInstance> instances(const Scenery& scene,const Camera& camera,const BirdMagnet& bird,double alpha)const{
  auto out=scene.instances;const auto& crane=bird.crane;if(!matches(camera,crane))return out;
  const auto sampled=position(camera,crane,alpha);const double dx=sampled.x-current.x,dy=sampled.y-current.y,dz=sampled.z-current.z;
  const int px=int(std::lround((dx-dz)*24)),py=int(std::lround((dx+dz)*12-dy*(6*7.9289566e-05*65536)));std::vector<int> sprites;if(bird.enabled)sprites.assign(bird.slots.begin(),bird.slots.end());
  struct Shift {SceneryInstance pose;std::array<int,2> offset;};std::vector<Shift> shifts;const auto& c=crane.c;
  for(int id=0;id<int(c.pieces.size());id++)if(c.pieces[id].active){const auto offset=bodyOffset(c,id,alpha);if(offset[0]||offset[1])shifts.push_back({c.pose(id),offset});}
  for(auto& o:out){if(std::find(sprites.begin(),sprites.end(),o.sprite)!=sprites.end()){o.x+=px;o.y+=py;continue;}for(const auto& shift:shifts)if(o.sprite==shift.pose.sprite&&o.x==shift.pose.x&&o.y==shift.pose.y){o.x+=shift.offset[0];o.y+=shift.offset[1];break;}}return out;
 }
};
void carrierRenderMotionTests(BirdMagnet& bird){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto& crane=bird.crane;const double savedX=crane.x,savedY=crane.y,savedZ=crane.z;const int savedHeld=crane.held;const bool savedVisible=crane.visible,savedEnabled=bird.enabled;Camera camera;camera.x=100;camera.y=200;crane.x=20;crane.y=8;crane.z=20;crane.held=-1;crane.visible=true;bird.enabled=true;
 CarrierRenderMotion motion;const auto before=CarrierRenderMotion::capture(camera,crane);camera.x+=12;camera.y+=6;crane.x+=1;const auto after=CarrierRenderMotion::capture(camera,crane);motion.tick(before,after);Scenery scene;scene.instances={{100,100,bird.slots[0]},{200,200,bird.slots[1]},{300,300,-1}};
 for(double alpha:{0.0,.25,.5,.75,1.0}){const auto view=motion.view(camera,crane,alpha);check(view.x==100+12*alpha&&view.y==200+6*alpha,"Render camera blends fixed snapshots without changing the simulation");const auto draw=motion.instances(scene,camera,bird,alpha);const int x=int(std::lround((alpha-1)*24)),y=int(std::lround((alpha-1)*12));check(draw[0].x==100+x&&draw[0].y==100+y&&draw[1].x==200+x&&draw[1].y==200+y,"Bird and magnet translate together at intermediate render phases");check(draw[2].x==300&&draw[2].y==300,"Presentation leaves unrelated world objects fixed");}
 check(camera.x==112&&camera.y==206&&crane.x==21&&crane.y==8&&crane.z==20&&scene.instances[0].x==100,"Drawing never writes back interpolated camera, actor or picking state");check(motion.view(camera,crane,-1).x==100&&motion.view(camera,crane,2).x==112,"Presentation clamps accumulator endpoints without extrapolation");
 camera.x+=1;check(motion.view(camera,crane,.5).x==camera.x,"Manual or scripted camera relocation snaps instead of blending stale follow state");camera.x-=1;crane.held=0;check(!motion.matches(camera,crane),"Changed pickup identity cannot reuse a stale crane/load frame");crane.held=-1;crane.visible=false;check(!motion.matches(camera,crane),"Visibility transitions discard stale draw motion");crane.visible=true;auto jump=after;jump.x+=100;motion.tick(after,jump);check(!motion.valid,"Teleport-sized actor changes snap");motion.tick(before,after);motion.reset();check(!motion.valid&&motion.view(camera,crane,.5).x==camera.x,"Pause/focus reset immediately returns exact simulation view");
 auto flick=after;flick.x+=20;flick.cameraX+=552;motion.tick(after,flick);check(!motion.valid,"Unclassified large changes retain teleport/camera-cut rejection");motion.tick(after,flick,true);check(motion.valid,"Explicit ordinary player follow admits a real large mouse flick and camera catch-up");auto hidden=flick;hidden.visible=!flick.visible;motion.tick(flick,hidden,true);check(!motion.valid,"Continuous follow cannot bridge a visibility transition");
 // Last fixed update wins during a catch-up frame, independent of render rate.
 motion.tick(before,after);auto next=after;next.cameraX+=12;next.x+=1;motion.tick(after,next);camera.x=next.cameraX;crane.x=next.x;check(motion.view(camera,crane,.5).x==118,"Multiple simulation updates retain only the final adjacent pair");
 for(int id=0;id<int(crane.c.pieces.size());id++)if(crane.c.pieces[id].active){crane.held=id;const auto savedPart=crane.c.pieces[id];const auto a=CarrierRenderMotion::capture(camera,crane);crane.x+=1;crane.c.pieces[id].x+=1;const auto b=CarrierRenderMotion::capture(camera,crane);motion.tick(a,b);scene.instances.push_back(crane.c.pose(id));const auto draw=motion.instances(scene,camera,bird,.5);check(draw.back().x==scene.instances.back().x-12&&draw.back().y==scene.instances.back().y-6,"Captured component follows its physical translation alongside bird and magnet");crane.c.pieces[id]=savedPart;break;}
 Scenery pixelScene;pixelScene.sprites.push_back({1,1,{1},{1}});pixelScene.instances.push_back({20,20,0});const std::vector<SceneryInstance> display{{24,22,0}};std::vector<uint32_t> pixels(W*H,0),palette{0,0xff123456};sceneryFrame(pixelScene,palette,0,0,pixels.data(),W*4,&display);check(pixels[22*W+24]==palette[1]&&pixels[20*W+20]==0,"Ordinary renderer draws the supplied presentation position");check(pixelScene.instances[0].x==20&&pixelScene.instances[0].y==20,"Alternate drawing preserves authoritative picking instances");std::fill(pixels.begin(),pixels.end(),0);sceneryFrame(pixelScene,palette,0,0,pixels.data(),W*4);check(pixels[20*W+20]==palette[1]&&pixels[22*W+24]==0,"Default rendering retains its original exact placement");
 crane.x=savedX;crane.y=savedY;crane.z=savedZ;crane.held=savedHeld;crane.visible=savedVisible;bird.enabled=savedEnabled;std::cout<<checks<<" optional carrier presentation interpolation checks passed\n";
}
void componentRenderMotionTests(BirdMagnet& bird){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto& crane=bird.crane;auto& c=crane.c;const auto savedPieces=c.pieces;const auto savedStacks=c.stacks;const auto savedVisual=c.visualMeshes;const auto savedRender=c.renderPose;const int savedHeld=crane.held;const bool savedEnabled=bird.enabled;crane.held=-1;bird.enabled=false;c.renderPose={};c.pieces.assign(3,{});c.stacks={{0,1},{},{2}};c.visualMeshes.assign(3,-1);
 for(int id=0;id<3;id++){auto& p=c.pieces[id];p.active=true;p.group=id==1?0:id;p.model=id;p.frames.assign(16,{1000+id,100+id*100,100});}Camera camera;CarrierRenderMotion motion;const auto before=CarrierRenderMotion::capture(camera,crane);for(auto& p:c.pieces)p.offsetX=1;const auto after=CarrierRenderMotion::capture(camera,crane);motion.tick(before,after);
 Scenery scene;for(int id=0;id<3;id++)scene.instances.push_back(c.pose(id));scene.instances.push_back({600,400,2000});const auto draw=motion.instances(scene,camera,bird,.5);for(int id=0;id<3;id++)check(draw[id].x==scene.instances[id].x-12&&draw[id].y==scene.instances[id].y-6,"Tank members and independent bodies share the same interpolated world translation");check(draw[3].x==600&&draw[3].y==400,"Static scenery remains at its original world position");
 const auto selection=motion.selectionInstances(scene,camera,bird,1,.5);check(selection[0].x==scene.instances[0].x-12&&selection[0].y==scene.instances[0].y-6,"Selection feedback follows the selected member's displayed translation");
 for(double alpha:{0.0,.25,.5,.75,1.0}){const auto offset=motion.bodyOffset(c,2,alpha);const auto ground=motion.bodyPosition(c,2,alpha);check(ground.x==alpha&&ground.y==0&&ground.z==0,"Ground projection receives the same interpolated world position as component artwork");check(offset==std::array<int,2>{int(std::lround((alpha-1)*24)),int(std::lround((alpha-1)*12))},"Independent body has all intermediate phases and exact endpoints");}check(c.pieces[0].offsetX==1&&c.stacks[0]==std::vector<int>({0,1}),"Object presentation cannot move or regroup authoritative bodies");
 c.pieces[1].active=false;check(motion.bodyOffset(c,1,.5)==std::array<int,2>{},"Retired body cannot reappear through a stale snapshot");c.pieces[1].active=true;c.stacks[0]={0};check(motion.bodyOffset(c,0,.5)==std::array<int,2>{},"Stack breakup invalidates surviving members even with an unchanged root ID");c.stacks[0]={0,1};c.pieces[1].group=1;check(motion.bodyOffset(c,1,.5)==std::array<int,2>{},"Detached member snaps across ownership/topology transition");c.pieces[1].group=0;
 auto pickupBefore=before;pickupBefore.held=-1;auto pickupAfter=after;pickupAfter.held=1;c.stacks[0]={0};c.stacks[1]={1};c.pieces[1].group=1;pickupAfter.bodies[1]=CarrierRenderMotion::body(c,1);crane.held=1;motion.tick(pickupBefore,pickupAfter);check(motion.bodyPosition(c,1,.5).x==.5,"New singleton cargo blends through its observed detachment tick");check(motion.bodyOffset(c,0,.5)==std::array<int,2>{},"Cargo detachment does not smooth the surviving changed stack");auto reborn=pickupAfter;reborn.bodies[1].birth++;motion.tick(pickupBefore,reborn);check(motion.bodyOffset(c,1,.5)==std::array<int,2>{},"Cargo handoff never overrides incarnation identity");c.stacks[0]={0,1};c.stacks[1]={};c.pieces[1].group=0;crane.held=-1;motion.tick(before,after);
 c.pieces[2].animationBirth=1;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Changed incarnation cannot inherit an earlier actor's movement");c.pieces[2].animationBirth=0;c.pieces[2].model=99;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Transformed model identity snaps");c.pieces[2].model=2;
 c.pieces.push_back(c.pieces[2]);check(motion.bodyOffset(c,3,.5)==std::array<int,2>{},"Newly appended body has no invented earlier position");c.pieces.pop_back();auto changed=after;changed.bodies[2].flags=4;motion.tick(before,changed);check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Changed contact/attachment flags snap instead of blending across cargo admission");motion.tick(before,after);
 c.pieces[2].offsetX+=100;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Unscheduled relocation cannot reuse stale body motion");auto relocated=CarrierRenderMotion::capture(camera,crane);motion.tick(after,relocated);check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Large body teleport snaps even after a fixed tick");c.pieces[2].offsetX=1;motion.tick(before,after);motion.reset();check(motion.bodyOffset(c,0,.5)==std::array<int,2>{},"Pause/focus reset discards object histories together with the camera");
 c.pieces=savedPieces;c.stacks=savedStacks;c.visualMeshes=savedVisual;c.renderPose=savedRender;crane.held=savedHeld;bird.enabled=savedEnabled;std::cout<<checks<<" shared object presentation identity/translation checks passed\n";
}
// Shared recovered carrier input and camera preparation. Mission loops own
// control permissions and scripted targets; neither level owns this behavior.
struct CarrierControls {
 CarrierInputTables carrierInputTables=loadCarrierInput();CarrierInputFilter carrierInput;bool relativeActive=false,relativePending=false,analogActive=false,analogWasActive=false;int16_t relativeX=0,relativeY=0;int carrierSpeedMode=0,carrierDirection=0;int32_t analogHorizontal=0,analogVertical=0;double movementScale=1.0;
 static int keyboardDirections(const bool* keys){return CarrierInputFilter::directionBits(keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_A],keys[SDL_SCANCODE_RIGHT]||keys[SDL_SCANCODE_D],keys[SDL_SCANCODE_UP]||keys[SDL_SCANCODE_W],keys[SDL_SCANCODE_DOWN]||keys[SDL_SCANCODE_S]);}
 std::function<bool(ContactVector&)> factoryReturnTarget;std::function<void(ContactVector)> factoryReturnDeparture;std::function<void()> factoryReturnPresentation;
 //492000's native bird-private bit80 guard applies to new packets only.
 std::function<bool()> carrierCommandAdmission;
 bool acceptsCarrierCommand()const{return !carrierCommandAdmission||carrierCommandAdmission();}
 // Idle follow (including Home catch-up) retains its existing update phase.
 // Only an actual movement request needs the newly completed pose/velocity.
 bool activeMovementRequest(const Crane& crane)const{return (relativePending&&(relativeX||relativeY))||carrierSpeedMode||carrierDirection||(analogActive&&(analogHorizontal||analogVertical))||(crane.motion.pending&&(crane.motion.pendingX||crane.motion.pendingZ));}
 static bool factoryReturnKey(SDL_Keycode key){return key==SDLK_HOME||key==SDLK_KP_7||key==SDLK_Q;}
 bool returnFactory(Crane& crane){if(!acceptsCarrierCommand())return false;ContactVector point;if(!factoryReturnTarget||!factoryReturnTarget(point))return false;return crane.returnToFactory(point.x,point.z,[this](ContactVector origin){if(factoryReturnPresentation)factoryReturnPresentation();if(factoryReturnDeparture)factoryReturnDeparture(origin);});}
 bool relative(int16_t x,int16_t y){if(!carrierInputTables.ready)return false;relativeActive=relativePending=true;relativeX=x;relativeY=y;return true;}
 static void spawn(Crane& crane,const BirdMagnet& bird,double x,double z){crane.x=x;crane.z=z;double bodyMin=1e20;for(const auto& v:bird.meshes.parts[bird.nominalMesh()].vertices)bodyMin=std::min(bodyMin,v.y);crane.y=504480/65536.0+bodyMin-crane.art.maxY/65536.0;crane.visible=true;}
 void enable(Crane& crane){if(!carrierInputTables.ready)throw std::runtime_error("Missing original carrier input tables; prepare shared carrier input");relativeActive=true;crane.motion.commanded=true;crane.magnetControl=true;}
 void clear(Crane& crane){relativePending=analogActive=analogWasActive=false;relativeX=relativeY=0;analogHorizontal=analogVertical=0;carrierSpeedMode=carrierDirection=0;carrierInput={};crane.motion.pending=false;crane.pendingMagnet=false;}
 static int32_t scaleMovementAxis(int32_t value,double scale){if(!std::isfinite(scale)||scale<1.0||scale>2.0)throw std::runtime_error("Invalid zoom-scaled carrier movement");if(scale==1.0)return value;const auto scaled=std::llround(double(value)*scale);if(scaled<INT32_MIN||scaled>INT32_MAX)throw std::runtime_error("Zoom-scaled carrier movement overflow");return int32_t(scaled);}
 bool queueMovement(Crane& crane,int32_t horizontal,int32_t vertical)const{return acceptsCarrierCommand()&&crane.motion.queueViewVector(scaleMovementAxis(horizontal,movementScale),scaleMovementAxis(vertical,movementScale));}
 bool idleAtBoundary(const Crane& crane,bool nativeBoundary=false)const{return (nativeBoundary||crane.motion.boundaryContact)&&relativePending&&!relativeX&&!relativeY&&!carrierSpeedMode&&!carrierDirection&&(!analogActive||(!analogHorizontal&&!analogVertical));}
 void prepare(Crane& crane,int bodyYaw,bool disabled=false,bool nativeBoundary=false){
  if(disabled){clear(crane);crane.motion.velocity={};return;}if(!relativeActive)return;
  //Approved precise boundary stop: an idle input must not retain contact tangent velocity or thrust-filter history.
  if(idleAtBoundary(crane,nativeBoundary)&&acceptsCarrierCommand()){carrierInput={};relativePending=false;analogWasActive=false;crane.motion.pending=false;crane.motion.velocity.x=crane.motion.velocity.z=0;return;}
  // Analog neutral is an explicit stop, not the original mouse's absence of
  // a packet. Contact20 intentionally preserves physical velocity for that
  // native idle path; it must not replay the last stick command after release.
  const bool neutral=(analogWasActive&&!analogActive)||(analogActive&&!analogHorizontal&&!analogVertical);
  analogWasActive=analogActive&&(analogHorizontal||analogVertical);
  if(neutral&&acceptsCarrierCommand()){crane.motion.pending=false;crane.motion.velocity.x=crane.motion.velocity.z=0;}
  if(analogActive){carrierInput={};relativePending=false;queueMovement(crane,analogHorizontal,analogVertical);return;}
  int horizontal=0,vertical=0;const auto saved=carrierInput;
  if(carrierInput.step(carrierInputTables,CarrierMotion::relativeAxis(relativePending?relativeX:0),CarrierMotion::relativeAxis(relativePending?relativeY:0),bodyYaw,horizontal,vertical,carrierSpeedMode,carrierDirection))queueMovement(crane,horizontal,vertical);
  else{carrierInput=saved;relativeActive=false;crane.motion.pending=false;crane.status="Unsupported original carrier input arithmetic";}
  relativePending=false;
 }
 static void movementScaleTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};for(const auto& sample:std::array<std::pair<double,double>,5>{{{1,1},{.85,1.3},{.75,1.5},{.65,1.7},{.5,2}}}){const double factor=std::clamp(3.0-2.0*sample.first,1.0,2.0);check(std::abs(factor-sample.second)<1e-12,"Zoom flight multiplier follows the requested continuous linear anchors");const int32_t x=scaleMovementAxis(65536,factor),y=scaleMovementAxis(-32768,factor);check(x==int32_t(std::lround(65536*sample.second))&&y==int32_t(std::lround(-32768*sample.second)),"Every positive and negative input axis receives the same zoom factor");}check(scaleMovementAxis(123456,1)==123456&&scaleMovementAxis(-654321,1)==-654321,"100-percent movement preserves the original input bits");bool refused=false;try{scaleMovementAxis(1,.99);}catch(const std::runtime_error&){refused=true;}check(refused,"Unsupported zoom movement scale is refused rather than silently changing input");std::cout<<checks<<" zoom-scaled all-input crane flight checks passed\n";}
 static std::array<int,2> cameraTarget(const Crane& crane,const BirdMagnet& bird,const ContactPhysics& physics,CameraShake* shake=nullptr){
  //425ab0 predicts XZ;447410 follows a terrain/body midpoint by quarter error.
  const double x=crane.x+crane.motion.velocity.x,z=crane.z+crane.motion.velocity.z,y=(physics.world.height(crane.x,crane.z)/65536.0+bird.bodyY())/2;
  const auto offset=shake?shake->offset(int32_t(std::trunc(x*65536)),int32_t(std::trunc(z*65536))):std::array<int32_t,2>{};const double tx=x+offset[0]/65536.0,tz=z+offset[1]/65536.0;
  const int px=int(std::trunc((tx-tz)*24+(crane.c.dimension-1)*24+48)),py=int(std::trunc((tx+tz)*12+234-y*(6*7.9289566e-05*65536)));
  return {px,py};
 }
 static void follow(const World& world,Camera& camera,const Crane& crane,const BirdMagnet& bird,const ContactPhysics& physics,CameraShake* shake=nullptr){const auto point=cameraTarget(crane,bird,physics,shake);camera.move(world,std::floor((point[0]-camera.x-(camera.left+camera.right)/2)/4),std::floor((point[1]-camera.y-(camera.top+camera.bottom)/2)/4));}
 static std::array<double,2> craneViewPoint(const Crane& crane,const BirdMagnet& bird,ContactVector at){return {(at.x-at.z)*24+(crane.c.dimension-1)*24+48,(at.x+at.z)*12+234-(at.y+bird.bodyY()-crane.y)*(6*7.9289566e-05*65536)};}
 bool followAfterMovement(const Camera& camera,const Crane& crane,const BirdMagnet& bird)const{
  if(activeMovementRequest(crane))return true;if(!crane.motion.velocity.x&&!crane.motion.velocity.z)return false;
  // Finish visible flight using its completed velocity too; release must not
  // predict from the previous direction. Off-screen Home catch-up stays idle.
  const auto p=craneViewPoint(crane,bird,{crane.x,crane.y,crane.z});return p[0]>=camera.x+camera.visibleLeft()&&p[0]<=camera.x+camera.visibleRight()&&p[1]>=camera.y+camera.top&&p[1]<=camera.y+camera.bottom;
 }
 // Optional Smooth Motion framing: a real input burst must not carry a
 // previously visible crane out of view before quarter-error follow responds.
 // Camera-only minimum correction; an already off-screen Home/script pose
 // retains its ordinary catch-up rather than turning into a camera teleport.
 static bool containFlick(const World& world,Camera& camera,const Crane& crane,const BirdMagnet& bird,const CarrierRenderMotion::Pose& before){
  const int left=camera.visibleLeft(),right=camera.visibleRight();
  if(!before.visible||!crane.visible)return false;const auto old=craneViewPoint(crane,bird,{before.x,before.y,before.z});if(old[0]<before.cameraX+left||old[0]>before.cameraX+right||old[1]<before.cameraY+camera.top||old[1]>before.cameraY+camera.bottom)return false;
  const auto at=craneViewPoint(crane,bird,{crane.x,crane.y,crane.z});const double mx=(right-left)/8.0,my=(camera.bottom-camera.top)/8.0;const double dx=at[0]-std::clamp(at[0],camera.x+left+mx,camera.x+right-mx),dy=at[1]-std::clamp(at[1],camera.y+camera.top+my,camera.y+camera.bottom-my);const double x=camera.x,y=camera.y;camera.move(world,dx,dy);return camera.x!=x||camera.y!=y;
 }
 static std::vector<BodyTargetCandidate> componentTargets(const Crane& crane,const ContactPhysics& physics){std::vector<BodyTargetCandidate> out;const auto& c=crane.c;for(size_t group=0;group<c.stacks.size();group++){const auto& members=c.stacks[group];if(members.empty())continue;const int root=members.front(),top=members.back();const auto& p=c.pieces[root];if(!p.active)continue;const bool assembly=members.size()>1;int radius=0;for(int id:members)radius=std::max(radius,BodyTargetQuery::radius(physics.world.parts[id].bounds));auto point=physics.position(top);point.y+=physics.world.parts[top].bounds[3]/65536.0+(assembly?0:.5);const bool carried=crane.held==root&&crane.attached;const bool enabled=assembly?true:BodyTargetQuery::entityEligible(physics.world.parts[root].flags,p.entityType,carried?11:-1);out.push_back({1,int(group),physics.position(root),point,radius,enabled});}return out;}
 static std::array<int,6> targetBounds(const BirdMagnet& bird){
  std::array<int,6> bounds{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN};for(const auto& v:bird.meshes.parts[bird.nominalMesh()].vertices){const double values[]={v.x,v.y,v.z};for(int a=0;a<3;a++){const int n=int(std::lround(values[a]*65536));bounds[a*2]=std::min(bounds[a*2],n);bounds[a*2+1]=std::max(bounds[a*2+1],n);}}
  return bounds;
 }
 static BodyTarget targetAt(ContactVector at,const BirdMagnet& bird,const std::vector<BodyTargetCandidate>& candidates,const ContactWorld& terrain){
  return BodyTargetQuery::find(at,targetBounds(bird),candidates,terrain);
 }
 static BodyTarget target(const Crane& crane,const BirdMagnet& bird,const std::vector<BodyTargetCandidate>& candidates,const ContactWorld& terrain){return targetAt({crane.x,bird.bodyY(),crane.z},bird,candidates,terrain);}
 static ContactVector smoothPoint(ContactVector old,ContactVector target,bool known){auto half=[](double a,double b){return ((int64_t(std::trunc(a*65536))+int64_t(std::trunc(b*65536)))/2)/65536.0;};return known?ContactVector{half(old.x,target.x),half(old.y,target.y),half(old.z,target.z)}:target;}
};
// Shared view state; toggling changes only presentation and camera framing.
struct GameplayView {
 bool sidebarVisible=true;GameplayZoom zoom;
#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
 bool splitScreen=false;
#endif
 SDL_Rect visibleWorldViewport()const{const auto view=zoom.layout(W,sidebarVisible);return {view.left,view.top,view.width,view.height};}
 void aspect(const World& world,Camera& camera,SDL_Renderer* renderer,SDL_Texture*& texture,bool widescreen,int format=0)const{const double centerX=camera.x+(camera.left+camera.right)/2.0,centerY=camera.y+(camera.top+camera.bottom)/2.0;GameplayViewport::recreate(renderer,texture,widescreen,format);apply(camera);camera.move(world,centerX-camera.x-(camera.left+camera.right)/2.0,centerY-camera.y-(camera.top+camera.bottom)/2.0);}
 void apply(Camera& camera)const{
  const auto view=zoom.layout(W,sidebarVisible);
  camera.left=view.left;camera.top=view.top;camera.right=view.left+view.sourceWidth;camera.bottom=view.top+view.sourceHeight;
#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
  camera.horizontalInsets=splitScreen?SplitScreenLayout(W).worldInsets(view.left,view.width,view.sourceWidth,false):std::array<int,2>{};
#endif
 }
 void resetZoom(const World& world,Camera& camera){const double x=camera.x+(camera.left+camera.right)/2.0,y=camera.y+(camera.top+camera.bottom)/2.0;zoom={};apply(camera);camera.move(world,x-camera.x-(camera.left+camera.right)/2.0,y-camera.y-(camera.top+camera.bottom)/2.0);}
 bool zoomWheel(const World&,Camera&,double y,bool flipped=false){return zoom.wheel(y,flipped);}
 bool advanceZoom(const World& world,Camera& camera,double dt){const double x=camera.x+(camera.left+camera.right)/2.0,z=camera.y+(camera.top+camera.bottom)/2.0;if(!zoom.advance(dt))return false;apply(camera);camera.move(world,x-camera.x-(camera.left+camera.right)/2.0,z-camera.y-(camera.top+camera.bottom)/2.0);return true;}
 static bool toggleKey(const SDL_Event& event){return event.type==SDL_EVENT_KEY_DOWN&&event.key.key==SDLK_T&&!event.key.repeat;}
 void toggle(const World& world,Camera& camera,const Crane& crane,const BirdMagnet& bird,const ContactPhysics& physics){sidebarVisible=!sidebarVisible;apply(camera);const auto point=CarrierControls::cameraTarget(crane,bird,physics);camera.move(world,point[0]-camera.x-(camera.left+camera.right)/2,point[1]-camera.y-(camera.top+camera.bottom)/2);}
};
void gameplayViewTests(const World& world,BirdMagnet& bird,const ContactPhysics& physics){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};GameplayView view;Camera camera;view.apply(camera);camera.reset(world);const auto& crane=bird.crane;const auto before=ContactVector{crane.x,crane.y,crane.z},velocity=crane.motion.velocity;const int held=crane.held;const bool armed=crane.magnetArmed;const auto point=CarrierControls::cameraTarget(crane,bird,physics);for(int i=0;i<4;i++){view.toggle(world,camera,crane,bird,physics);check(view.sidebarVisible==bool(i%2)&&camera.left==(i%2?168:8)&&camera.top==8&&camera.right==W-8&&camera.bottom==472,"T alternates exact original sidebar/wide apertures");check(camera.x==std::clamp(double(point[0]-(camera.left+camera.right)/2),-double(camera.left),double(world.w-camera.right))&&camera.y==std::clamp(double(point[1]-240),-8.0,double(world.h-472)),"View toggle recenters shared crane framing within terrain bounds");check((ContactVector{crane.x,crane.y,crane.z}-before).length()==0&&(crane.motion.velocity-velocity).length()==0&&crane.held==held&&crane.magnetArmed==armed,"View toggle preserves crane physics and capture state");}SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_T;check(GameplayView::toggleKey(e),"T keydown requests view toggle");e.key.repeat=true;check(!GameplayView::toggleKey(e),"Held T does not repeatedly toggle");e.key.repeat=false;e.type=SDL_EVENT_KEY_UP;check(!GameplayView::toggleKey(e),"T release leaves view unchanged");std::cout<<checks<<" shared sidebar view and crane framing checks passed\n";}
struct CarrierDeviceInput {
#ifdef __ANDROID__
 static constexpr double mouseSensitivity=1.0;
#else
 static constexpr double mouseSensitivity=1.5;
#endif
 static double activeMouseSensitivity(){
#ifdef __ANDROID__
 return mouseSensitivity;
#else
 return std::clamp(tankticsMouseSensitivityPercent,25,300)/100.0;
#endif
 }

#ifndef __ANDROID__
 static void sensitivityTests(){
  const int saved=tankticsMouseSensitivityPercent;int checks=0;
  for(int percent:{25,100,150,300}){tankticsMouseSensitivityPercent=percent;CarrierDeviceInput input;SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.xrel=1;e.motion.yrel=-1;int x=0,y=0;for(int n=0;n<4;n++){input.motion(e);const auto v=input.take();x+=v[0];y+=v[1];}if(x!=percent/25||y!=-percent/25)throw std::runtime_error("Saved mouse sensitivity must scale both axes with fractional counts preserved");++checks;e.motion.xrel=e.motion.yrel=0;input.motion(e);if(input.take()!=std::array<int16_t,2>{0,0})throw std::runtime_error("Sensitivity must not replay movement after input stops");++checks;}
  tankticsMouseSensitivityPercent=saved;std::cout<<checks<<" configured desktop mouse scaling and zero-input checks passed\n";
 }

#endif
 double x=0,y=0;bool followCamera=true;
 void motion(const SDL_Event& e){if(e.type!=SDL_EVENT_MOUSE_MOTION||!std::isfinite(e.motion.xrel)||!std::isfinite(e.motion.yrel))return;x=std::clamp(x+e.motion.xrel*activeMouseSensitivity(),-32768.0,32767.0);y=std::clamp(y+e.motion.yrel*activeMouseSensitivity(),-32768.0,32767.0);if(e.motion.xrel||e.motion.yrel){followCamera=true;}}
 std::array<int16_t,2> take(){const auto dx=int16_t(std::trunc(x)),dy=int16_t(std::trunc(y));x-=dx;y-=dy;return {dx,dy};}
 void discard(){x=y=0;followCamera=false;}
 // Camera catch-up is independent of the crane's precise native edge stop.
 void returnedHome(){followCamera=true;}
 void resumeAnalogFollow(bool active){if(active)followCamera=true;}
 template<class Simulation>void sample(Simulation& simulation){resumeAnalogFollow(simulation.analogActive);const auto d=take();simulation.carrierRelative(simulation.playerCarrier.owner,d[0],d[1]);}
 template<class Simulation>void clear(Simulation& simulation){discard();simulation.clearDeviceInput();}
};
// Optional controller input for the existing carrier and context cursor. The
// left stick feeds the same physical view-vector command path as mouse flight.

struct ControllerZoomSwipe {
 std::array<bool,2> down{};int finger=-1;bool multiple=false,vertical=false;double startX=0,startY=0,lastY=0;
 void reset(){down={};finger=-1;multiple=vertical=false;}
 static bool touch(const SDL_Event& event){return event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN||event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION||event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_UP;}
 double update(const SDL_Event& event,SDL_JoystickID owner,bool allowed){if(!touch(event)||event.gtouchpad.which!=owner||event.gtouchpad.touchpad!=0)return 0;if(!allowed){reset();return 0;}const auto& e=event.gtouchpad;if(e.finger<0||e.finger>=2||!std::isfinite(e.x)||!std::isfinite(e.y)||e.x<0||e.x>1||e.y<0||e.y>1)return 0;if(event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_UP){down[e.finger]=false;if(!down[0]&&!down[1])reset();return 0;}if(event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN){down[e.finger]=true;if(down[0]&&down[1]){multiple=true;return 0;}if(!multiple){finger=e.finger;startX=e.x;startY=lastY=e.y;vertical=false;}return 0;}if(multiple||e.finger!=finger||!down[e.finger])return 0;const double dx=e.x-startX,dy=e.y-startY;if(!vertical){if(std::abs(dy)<.015||std::abs(dy)<std::abs(dx)*1.2)return 0;vertical=true;}const double delta=e.y-lastY;lastY=e.y;return -delta*5;}
};
struct GamepadCarrierInput {
 ControllerZoomSwipe zoomSwipe;
 SDL_JoystickID assignedPad=0;
 SDL_Gamepad* pad=nullptr;bool initialized=false,swatchInitialized=false,leftTriggerDown=false,rightTriggerDown=false;int highlighted=0;double fastRamp=0,flightX=0,flightY=0;
 explicit GamepadCarrierInput(bool enabled=true){initialized=enabled&&SDL_InitSubSystem(SDL_INIT_GAMEPAD);if(initialized)scan();}
 ~GamepadCarrierInput(){if(pad)SDL_CloseGamepad(pad);if(initialized)SDL_QuitSubSystem(SDL_INIT_GAMEPAD);}
 void assign(SDL_JoystickID id){assignedPad=id;if(pad){SDL_CloseGamepad(pad);pad=nullptr;}scan();}
 void scan(){if(!initialized||(pad&&SDL_GamepadConnected(pad)))return;if(pad){SDL_CloseGamepad(pad);pad=nullptr;}leftTriggerDown=rightTriggerDown=false;int count=0;SDL_JoystickID* ids=SDL_GetGamepads(&count);for(int i=0;i<count&&!pad;i++)if(!assignedPad||assignedPad==ids[i])pad=SDL_OpenGamepad(ids[i]);SDL_free(ids);}
 bool connected()const{return pad&&SDL_GamepadConnected(pad);}
 bool pingPressed(const SDL_Event& event,SDL_Window* window)const{
  return event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&event.gbutton.button==SDL_GAMEPAD_BUTTON_RIGHT_STICK&&
         connected()&&event.gbutton.which==SDL_GetGamepadID(pad)&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS);
 }
 bool shift()const{return connected()&&leftTriggerDown;}
 bool control()const{return connected()&&SDL_GetGamepadButton(pad,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);}
 bool fast()const{return connected()&&(SDL_GetGamepadButton(pad,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));}
 static bool sidebarTrigger(int value,bool& down,bool allowed){const bool next=triggerPressed(value,down),pressed=next&&!down;down=next;return pressed&&allowed;}
 static void sidebarTriggerTests(){bool down=false;int checks=0;auto check=[&](bool value){++checks;if(!value)throw std::runtime_error("R2 sidebar toggle must require a fresh permitted trigger press");};check(!sidebarTrigger(0,down,true));check(sidebarTrigger(9000,down,true));check(!sidebarTrigger(32767,down,true));check(!sidebarTrigger(6000,down,true)&&down);check(!sidebarTrigger(0,down,true)&&!down);check(!sidebarTrigger(9000,down,false)&&down);check(!sidebarTrigger(32767,down,true));check(!sidebarTrigger(0,down,true));check(sidebarTrigger(9000,down,true));std::cout<<checks<<" R2 fresh-press sidebar control checks passed\n";}
 bool zoomGesture(const SDL_Event& event,SDL_Window* window,bool allowed,double& wheel){wheel=0;if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST||event.type==SDL_EVENT_GAMEPAD_REMOVED)zoomSwipe.reset();if(!ControllerZoomSwipe::touch(event))return false;if(!connected()){zoomSwipe.reset();return true;}wheel=zoomSwipe.update(event,SDL_GetGamepadID(pad),allowed&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS));return true;}
 static void observe(const SDL_Event& event){tankticsObserveInputDevice(event);}
 // Only the left stick steers the crane; the right stick controls world zoom.
 // User-requested gain scales movement after the existing curve and V-flight ramp.
 static std::array<double,2> chooseStick(double lx,double ly,double /*rx*/,double /*ry*/){return {lx,ly};}
 static constexpr double movementGain=1.2;
 static double stickSpeed(double magnitude){constexpr double deadzone=1966.0/32767.0,fineEnd=.20,fineSpeed=.5,exponent=3.6,maxFlight=12;if(magnitude<=deadzone)return 0;if(magnitude<=fineEnd)return 8*fineSpeed*(magnitude-deadzone)/(fineEnd-deadzone);const double position=std::clamp((magnitude-fineEnd)/(1-fineEnd),0.0,1.0);return 8*(fineSpeed+(maxFlight-fineSpeed)*std::expm1(exponent*position)/std::expm1(exponent));}
 static bool triggerPressed(int value,bool wasPressed){return value>(wasPressed?4915:8192);}
 // R1 flight keeps its speed and last direction through a centered stick.
 // A small new tilt changes heading while preserving the flight-speed ramp.
 static std::array<double,2> flightVector(double x,double y,bool fastHeld,double& ramp,double& directionX,double& directionY,double step=1.0){const double magnitude=std::hypot(x,y);constexpr double flightDeadzone=2000.0/32767.0,normalDeadzone=1966.0/32767.0;if(magnitude>(fastHeld?flightDeadzone:normalDeadzone)){directionX=x/magnitude;directionY=y/magnitude;}if(!fastHeld){ramp=0;if(magnitude<=normalDeadzone){directionX=directionY=0;return {};}const double speed=movementGain*stickSpeed(magnitude)/8;return {speed*directionX,speed*directionY};}if(directionX==0&&directionY==0)return {};ramp=std::min(CarrierInputFilter::fastMaximum/65536.0,ramp+2*step);const double speed=movementGain*std::max(stickSpeed(magnitude)/8,ramp);return {speed*directionX,speed*directionY};}
 static void curveTests(){constexpr double deadzone=1966.0/32767.0;const double middle=(1+deadzone)/2;const auto right=chooseStick(0.2,0,0.8,-0.3),left=chooseStick(-0.9,0,0.1,0);if(stickSpeed(0)!=0||stickSpeed(deadzone)!=0||stickSpeed(middle)<12||stickSpeed(middle)>16||std::abs(stickSpeed(1)-96)>0.001||stickSpeed(1.4)!=96||right[0]!=0.2||right[1]!=0||left[0]!=-0.9||left[1]!=0)throw std::runtime_error("DualSense flight curve and left-only movement must match the requested settings");double ramp=0,dx=0,dy=0;const auto regular=flightVector(1,0,false,ramp,dx,dy);for(int tick=0;tick<12;tick++)flightVector(1,0,true,ramp,dx,dy);const auto held=flightVector(0,0,true,ramp,dx,dy),turned=flightVector(0,0.08,true,ramp,dx,dy),stopped=flightVector(0,0,false,ramp,dx,dy);if(std::abs(regular[0]-14.4)>0.001||std::abs(regular[1])>0.001||std::abs(held[0]-28.8)>0.001||std::abs(held[1])>0.001||std::abs(turned[0])>0.001||std::abs(turned[1]-28.8)>0.001||stopped[0]!=0||stopped[1]!=0||ramp!=0||dx!=0||dy!=0)throw std::runtime_error("Controller regular and V flight use twenty-percent gain, retain boosted heading through neutral and reset on release");if(triggerPressed(8192,false)||!triggerPressed(8193,false)||!triggerPressed(6000,true)||triggerPressed(4915,true))throw std::runtime_error("DualSense trigger press/release thresholds must remain shallow and stable");if(stickSpeed(.04)!=0||stickSpeed(.08)<=0||stickSpeed(.08)>=stickSpeed(.10)||stickSpeed(.10)>=stickSpeed(.15)||std::abs(stickSpeed(.20)-4)>1e-9||std::abs(stickSpeed(.200001)-stickSpeed(.20))>.001)throw std::runtime_error("Controller fine movement must respond above six percent with a continuous gentle first20 percent range");std::cout<<"25 optional DualSense fine flight, left-only movement and trigger checks passed\n";}
 static double zoomStickAmount(int value,double dt){if(!std::isfinite(dt)||dt<=0)return 0;constexpr int deadzone=1966;const double magnitude=std::clamp((std::abs(value)-deadzone)/double(32767-deadzone),0.0,1.0);return (value>0?-1:1)*magnitude*10*std::min(dt,.1);}
 double zoomStick(double dt)const{return connected()?zoomStickAmount(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHTY),dt):0;}
 void resetFlight(){fastRamp=flightX=flightY=0;}
 std::array<int32_t,2> flight(double step=1.0){
  if(!connected()){resetFlight();return {};}
  const auto axes=chooseStick(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX)/32767.0,
      SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY)/32767.0,0,0);
  const auto movement=sampleFlight(axes[0],axes[1],fast(),step);
  if(movement[0]||movement[1])tankticsControllerLastInput=true;
  return movement;
 }
 std::array<int32_t,2> sampleFlight(double x,double y,bool boosted,double step){
  const auto movement=flightVector(x,y,boosted,fastRamp,flightX,flightY,step);
  return {int32_t(std::lround(movement[0]*65536)),int32_t(std::lround(movement[1]*65536))};
 }
 void steer(CarrierControls& controls){
  const auto vector=flight();
  controls.analogActive=vector[0]||vector[1];
  if(controls.analogActive){controls.analogHorizontal=vector[0];controls.analogVertical=vector[1];}
 }
 // A controller's initial swatch choice must not run again after a manual
 // tank selection. Explicit selection also takes precedence over first recall.
 static void initializeSwatch(TankDrive& drive,bool& initialized,int& current){if(initialized)return;initialized=true;if(drive.controlGroups.recalled<0){current=0;if(drive.selectedGroups().empty())drive.groupAction({TankGroupInput::Recall,0});}}
 static TankGroupInput swatchInput(int button,bool /*shifted*/,int recalled,int& current){
  if(recalled<0){current=0;if(button==SDL_GAMEPAD_BUTTON_DPAD_LEFT||button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT)return {TankGroupInput::Recall,0};}
  if(recalled>=0&&recalled<6)current=recalled;
  if(button==SDL_GAMEPAD_BUTTON_DPAD_LEFT||button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT){current=(current+(button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT?1:5))%6;return {TankGroupInput::Recall,current};}
  if(button==SDL_GAMEPAD_BUTTON_DPAD_UP)return {TankGroupInput::Assign,current};return {};
 }
 static void swatchTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};int current=0;auto r=swatchInput(SDL_GAMEPAD_BUTTON_DPAD_RIGHT,false,-1,current);check(r.action==TankGroupInput::Recall&&r.group==0&&current==0,"First controller swatch input selects swatch one before cycling");r=swatchInput(SDL_GAMEPAD_BUTTON_DPAD_RIGHT,false,0,current);check(r.action==TankGroupInput::Recall&&r.group==1&&current==1,"Next D-pad right recalls the next swatch");r=swatchInput(SDL_GAMEPAD_BUTTON_DPAD_LEFT,false,0,current);check(r.action==TankGroupInput::Recall&&r.group==5,"D-pad left wraps from the actually recalled keyboard/mouse swatch");r=swatchInput(SDL_GAMEPAD_BUTTON_DPAD_RIGHT,true,5,current);check(r.action==TankGroupInput::Recall&&r.group==0,"D-pad cycling always recalls even with Shift held");r=swatchInput(SDL_GAMEPAD_BUTTON_DPAD_UP,true,3,current);check(r.action==TankGroupInput::Assign&&r.group==3,"Shift plus Up assigns the currently selected swatch");r=swatchInput(SDL_GAMEPAD_BUTTON_DPAD_UP,false,3,current);check(r.action==TankGroupInput::Assign&&r.group==3,"Unmodified Up assigns selected tanks to the current swatch");for(int group=0;group<6;group++){r=swatchInput(SDL_GAMEPAD_BUTTON_DPAD_RIGHT,false,group,current);check(r.action==TankGroupInput::Recall&&r.group==(group+1)%6,"All six controller swatches cycle through original recall input");}std::cout<<checks<<" immediate controller swatch selection and assignment checks passed\n";}
 static SDL_Keycode pauseKey(int button,bool confirm){if(confirm)return button==SDL_GAMEPAD_BUTTON_SOUTH?SDLK_Y:button==SDL_GAMEPAD_BUTTON_EAST?SDLK_N:SDLK_UNKNOWN;return button==SDL_GAMEPAD_BUTTON_DPAD_UP?SDLK_UP:button==SDL_GAMEPAD_BUTTON_DPAD_DOWN?SDLK_DOWN:button==SDL_GAMEPAD_BUTTON_DPAD_LEFT?SDLK_LEFT:button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT?SDLK_RIGHT:button==SDL_GAMEPAD_BUTTON_SOUTH?SDLK_RETURN:button==SDL_GAMEPAD_BUTTON_EAST?SDLK_ESCAPE:SDLK_UNKNOWN;}
 bool remap(SDL_Event& event,SDL_Window* window,bool paused,bool controls,bool dialogue,TankDrive& drive,bool confirm=false,bool localSwatches=true){
  if(event.type==SDL_EVENT_GAMEPAD_ADDED||event.type==SDL_EVENT_GAMEPAD_REMOVED){scan();return true;}
  if(event.type==SDL_EVENT_GAMEPAD_AXIS_MOTION){if(event.gaxis.axis==SDL_GAMEPAD_AXIS_RIGHTX||event.gaxis.axis==SDL_GAMEPAD_AXIS_RIGHTY)return true;if(event.gaxis.axis==SDL_GAMEPAD_AXIS_RIGHT_TRIGGER){if(!connected()||event.gaxis.which!=SDL_GetGamepadID(pad))return true;const bool allowed=controls&&!paused&&!dialogue&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS);if(!sidebarTrigger(event.gaxis.value,rightTriggerDown,allowed))return true;SDL_Event mapped{};mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.windowID=SDL_GetWindowID(window);mapped.key.key=SDLK_TAB;event=mapped;return false;}if(localSwatches&&controls&&!paused&&connected()&&event.gaxis.which==SDL_GetGamepadID(pad)&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)&&std::abs(int(event.gaxis.value))>1966){initializeSwatch(drive,swatchInitialized,highlighted);}if(connected()&&event.gaxis.which==SDL_GetGamepadID(pad)&&event.gaxis.axis==SDL_GAMEPAD_AXIS_LEFT_TRIGGER)leftTriggerDown=triggerPressed(event.gaxis.value,leftTriggerDown);return true;}
  if(event.type==SDL_EVENT_GAMEPAD_BUTTON_UP){if(paused&&connected()&&event.gbutton.which==SDL_GetGamepadID(pad)&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)){const auto key=pauseKey(event.gbutton.button,confirm);if(key==SDLK_RETURN||key==SDLK_Y||key==SDLK_N){SDL_Event released{};released.type=SDL_EVENT_KEY_UP;released.key.windowID=SDL_GetWindowID(window);released.key.key=key;event=released;return false;}}return true;}
  if(event.type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN)return false;
  if(!connected()||event.gbutton.which!=SDL_GetGamepadID(pad))return true;
  if(!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS))return true;
  const auto button=event.gbutton.button;
  if(localSwatches&&controls&&!paused){if(button==SDL_GAMEPAD_BUTTON_DPAD_LEFT||button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT)swatchInitialized=true;else initializeSwatch(drive,swatchInitialized,highlighted);}
  SDL_Event mapped{};mapped.key.windowID=SDL_GetWindowID(window);
  if(dialogue&&!paused){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=button==SDL_GAMEPAD_BUTTON_START?SDLK_RETURN:SDLK_SPACE;}
  else if(button==SDL_GAMEPAD_BUTTON_START){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=SDLK_P;}
  else if(paused){mapped.key.key=pauseKey(button,confirm);if(mapped.key.key==SDLK_UNKNOWN)return true;mapped.type=SDL_EVENT_KEY_DOWN;}
  else if(!controls)return true;
  else if(button==SDL_GAMEPAD_BUTTON_DPAD_UP||button==SDL_GAMEPAD_BUTTON_DPAD_LEFT||button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT){if(!localSwatches)return true;const auto action=swatchInput(button,shift(),drive.controlGroups.recalled,highlighted);if(action.action!=TankGroupInput::None)drive.groupAction(action);return true;}
  else if(button==SDL_GAMEPAD_BUTTON_DPAD_DOWN){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=SDLK_T;}
  else if(button==SDL_GAMEPAD_BUTTON_SOUTH||button==SDL_GAMEPAD_BUTTON_WEST){mapped.type=SDL_EVENT_MOUSE_BUTTON_DOWN;mapped.button.windowID=SDL_GetWindowID(window);mapped.button.button=button==SDL_GAMEPAD_BUTTON_SOUTH?SDL_BUTTON_LEFT:SDL_BUTTON_RIGHT;mapped.button.x=-1;mapped.button.y=-1;}
  else if(button==SDL_GAMEPAD_BUTTON_NORTH||button==SDL_GAMEPAD_BUTTON_EAST){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=button==SDL_GAMEPAD_BUTTON_NORTH?SDLK_Q:SDLK_BACKSPACE;}
  else if(button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER||button==SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)return true;
  else return true;
  event=mapped;return false;
 }
};
struct CarrierRelativeMouse {
 SDL_Window* window;bool previous,visible;
 explicit CarrierRelativeMouse(SDL_Window* w):window(w),previous(SDL_GetWindowRelativeMouseMode(w)),visible(SDL_CursorVisible()){if(!SDL_SetWindowRelativeMouseMode(window,true))throw std::runtime_error(SDL_GetError());}
 void pause(bool paused){if(!SDL_SetWindowRelativeMouseMode(window,!paused))throw std::runtime_error(SDL_GetError());if(paused&&!tankticsControllerLastInput)SDL_ShowCursor();else SDL_HideCursor();}
 ~CarrierRelativeMouse(){SDL_SetWindowRelativeMouseMode(window,previous);if(visible)SDL_ShowCursor();else SDL_HideCursor();}
};

std::array<int32_t,3> decodeTrainingCarrierSpawn(const std::vector<uint8_t>& b){if(b.size()!=24||std::memcmp(b.data(),"TNCS",4)||le32(b.data()+4)!=1||le32(b.data()+8))throw std::runtime_error("Invalid Training carrier source identity");std::array<int32_t,3> p{};for(int i=0;i<3;i++)p[i]=int32_t(le32(b.data()+12+i*4));if(p[0]<0||p[0]>=63*65536||p[2]<0||p[2]>=63*65536)throw std::runtime_error("Invalid Training carrier source position");return p;}
std::array<int32_t,3> loadTrainingCarrierSpawn(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-carrier-spawn.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing Training carrier spawn; run build-world.ps1");return decodeTrainingCarrierSpawn(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
