#pragma once
// Optional presentation modernization. Never writes to camera/actor simulation
// state; snapshots retain one fixed update of display latency, not prediction.
struct CarrierRenderMotion {
 struct BodyPose {double x=0,y=0,z=0;int group=-1,model=-1,type=-1;uint64_t topology=0,birth=0;uint32_t flags=0;bool active=false,overrideMesh=false;};
 struct Pose {double cameraX,cameraY,x,y,z;int held;bool visible;std::vector<BodyPose> bodies;};
 Pose previous{},current{};bool valid=false;
 static BodyPose body(const Components& c,int id,uint32_t flags=0){const auto& p=c.pieces[id];uint64_t topology=1469598103934665603ull;if(p.group>=0&&p.group<int(c.stacks.size()))for(int member:c.stacks[p.group])topology=(topology^uint64_t(member+1))*1099511628211ull;return {p.x+p.offsetX,p.y,p.z+p.offsetZ,p.group,p.model,p.entityType,topology,p.animationBirth,flags,p.active,id<int(c.visualMeshes.size())&&c.visualMeshes[id]>=0};}
 static Pose capture(const Camera& camera,const Crane& crane,const ContactPhysics* physics=nullptr){Pose out{camera.x,camera.y,crane.x,crane.y,crane.z,crane.held,crane.visible,{}};out.bodies.reserve(crane.c.pieces.size());for(int id=0;id<int(crane.c.pieces.size());id++)out.bodies.push_back(body(crane.c,id,physics&&id<int(physics->world.parts.size())?physics->world.parts[id].flags:0));return out;}
 void reset(){valid=false;}
 void tick(const Pose& before,const Pose& after){previous=before;current=after;valid=before.held==after.held&&before.visible==after.visible&&std::abs(after.x-before.x)<16&&std::abs(after.y-before.y)<16&&std::abs(after.z-before.z)<16&&std::abs(after.cameraX-before.cameraX)<256&&std::abs(after.cameraY-before.cameraY)<256;}
 static double blend(double a,double b,double alpha){return a+(b-a)*std::clamp(alpha,0.0,1.0);}
 bool matches(const Camera& camera,const Crane& crane)const{return valid&&camera.x==current.cameraX&&camera.y==current.cameraY&&crane.x==current.x&&crane.y==current.y&&crane.z==current.z&&crane.held==current.held&&crane.visible==current.visible;}
 static bool sameBody(const BodyPose& a,const BodyPose& b){return a.active&&b.active&&a.group==b.group&&a.model==b.model&&a.type==b.type&&a.topology==b.topology&&a.birth==b.birth&&a.flags==b.flags&&a.overrideMesh==b.overrideMesh;}
 std::array<int,2> bodyOffset(const Components& c,int id,double alpha)const{
  if(!valid||id<0||id>=int(previous.bodies.size())||id>=int(current.bodies.size())||id>=int(c.pieces.size()))return {};const auto& a=previous.bodies[id];const auto& b=current.bodies[id];const auto now=body(c,id,b.flags);
  if(!sameBody(a,b)||!sameBody(b,now)||now.x!=b.x||now.y!=b.y||now.z!=b.z||std::abs(a.x-b.x)>=16||std::abs(a.y-b.y)>=16||std::abs(a.z-b.z)>=16)return {};
  const double x=blend(a.x,b.x,alpha)-b.x,y=blend(a.y,b.y,alpha)-b.y,z=blend(a.z,b.z,alpha)-b.z;return {int(std::lround((x-z)*24)),int(std::lround((x+z)*12-y*(6*7.9289566e-05*65536)))};
 }
 std::vector<SceneryInstance> selectionInstances(const Scenery& scene,const Camera& camera,const BirdMagnet& bird,int id,double alpha,const std::vector<int>* owners=nullptr)const{auto out=scene.instances;if(!matches(camera,bird.crane))return out;for(size_t i=0;i<out.size();i++){const auto offset=bodyOffset(bird.crane.c,owners&&i<owners->size()?(*owners)[i]:id,alpha);out[i].x+=offset[0];out[i].y+=offset[1];}return out;}
 ContactVector position(const Camera& camera,const Crane& crane,double alpha)const{if(!matches(camera,crane))return {crane.x,crane.y,crane.z};return {blend(previous.x,current.x,alpha),blend(previous.y,current.y,alpha),blend(previous.z,current.z,alpha)};}
 Camera view(const Camera& camera,const Crane& crane,double alpha)const{Camera out=camera;if(matches(camera,crane)){out.x=blend(previous.cameraX,current.cameraX,alpha);out.y=blend(previous.cameraY,current.cameraY,alpha);}return out;}
 std::vector<SceneryInstance> instances(const Scenery& scene,const Camera& camera,const BirdMagnet& bird,double alpha)const{
  auto out=scene.instances;const auto& crane=bird.crane;if(!matches(camera,crane))return out;
  const double dx=blend(previous.x,current.x,alpha)-current.x,dy=blend(previous.y,current.y,alpha)-current.y,dz=blend(previous.z,current.z,alpha)-current.z;
  const int px=int(std::lround((dx-dz)*24)),py=int(std::lround((dx+dz)*12-dy*(6*7.9289566e-05*65536)));std::vector<int> sprites;if(bird.enabled)sprites.assign(bird.slots.begin(),bird.slots.end());
  if(crane.held>=0&&crane.held<int(crane.c.pieces.size())){const int group=crane.c.pieces[crane.held].group;for(int id:crane.c.stacks[group])if(crane.c.pieces[id].active)sprites.push_back(crane.c.pose(id).sprite);}
  struct Shift {SceneryInstance pose;std::array<int,2> offset;};std::vector<Shift> shifts;const auto& c=crane.c;const int heldGroup=crane.held>=0&&crane.held<int(c.pieces.size())?c.pieces[crane.held].group:-1;
  for(int id=0;id<int(c.pieces.size());id++)if(c.pieces[id].active&&c.pieces[id].group!=heldGroup){const auto offset=bodyOffset(c,id,alpha);if(offset[0]||offset[1])shifts.push_back({c.pose(id),offset});}
  for(auto& o:out){if(std::find(sprites.begin(),sprites.end(),o.sprite)!=sprites.end()){o.x+=px;o.y+=py;continue;}for(const auto& shift:shifts)if(o.sprite==shift.pose.sprite&&o.x==shift.pose.x&&o.y==shift.pose.y){o.x+=shift.offset[0];o.y+=shift.offset[1];break;}}return out;
 }
};
void carrierRenderMotionTests(BirdMagnet& bird){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto& crane=bird.crane;const double savedX=crane.x,savedY=crane.y,savedZ=crane.z;const int savedHeld=crane.held;const bool savedVisible=crane.visible,savedEnabled=bird.enabled;Camera camera;camera.x=100;camera.y=200;crane.x=20;crane.y=8;crane.z=20;crane.held=-1;crane.visible=true;bird.enabled=true;
 CarrierRenderMotion motion;const auto before=CarrierRenderMotion::capture(camera,crane);camera.x+=12;camera.y+=6;crane.x+=1;const auto after=CarrierRenderMotion::capture(camera,crane);motion.tick(before,after);Scenery scene;scene.instances={{100,100,bird.slots[0]},{200,200,bird.slots[1]},{300,300,-1}};
 for(double alpha:{0.0,.25,.5,.75,1.0}){const auto view=motion.view(camera,crane,alpha);check(view.x==100+12*alpha&&view.y==200+6*alpha,"Render camera blends fixed snapshots without changing the simulation");const auto draw=motion.instances(scene,camera,bird,alpha);const int x=int(std::lround((alpha-1)*24)),y=int(std::lround((alpha-1)*12));check(draw[0].x==100+x&&draw[0].y==100+y&&draw[1].x==200+x&&draw[1].y==200+y,"Bird and magnet translate together at intermediate render phases");check(draw[2].x==300&&draw[2].y==300,"Presentation leaves unrelated world objects fixed");}
 check(camera.x==112&&camera.y==206&&crane.x==21&&crane.y==8&&crane.z==20&&scene.instances[0].x==100,"Drawing never writes back interpolated camera, actor or picking state");check(motion.view(camera,crane,-1).x==100&&motion.view(camera,crane,2).x==112,"Presentation clamps accumulator endpoints without extrapolation");
 camera.x+=1;check(motion.view(camera,crane,.5).x==camera.x,"Manual or scripted camera relocation snaps instead of blending stale follow state");camera.x-=1;crane.held=0;check(!motion.matches(camera,crane),"Changed pickup identity cannot reuse a stale crane/load frame");crane.held=-1;crane.visible=false;check(!motion.matches(camera,crane),"Visibility transitions discard stale draw motion");crane.visible=true;auto jump=after;jump.x+=100;motion.tick(after,jump);check(!motion.valid,"Teleport-sized actor changes snap");motion.tick(before,after);motion.reset();check(!motion.valid&&motion.view(camera,crane,.5).x==camera.x,"Pause/focus reset immediately returns exact simulation view");
 // Last fixed update wins during a catch-up frame, independent of render rate.
 motion.tick(before,after);auto next=after;next.cameraX+=12;next.x+=1;motion.tick(after,next);camera.x=next.cameraX;crane.x=next.x;check(motion.view(camera,crane,.5).x==118,"Multiple simulation updates retain only the final adjacent pair");
 for(int id=0;id<int(crane.c.pieces.size());id++)if(crane.c.pieces[id].active){crane.held=id;const int sprite=crane.c.pose(id).sprite;scene.instances.push_back({400,400,sprite});const auto a=CarrierRenderMotion::capture(camera,crane);crane.x+=1;const auto b=CarrierRenderMotion::capture(camera,crane);motion.tick(a,b);const auto draw=motion.instances(scene,camera,bird,.5);check(draw.back().x==388&&draw.back().y==394,"Captured component uses the same translation as bird and magnet");break;}
 Scenery pixelScene;pixelScene.sprites.push_back({1,1,{1},{1}});pixelScene.instances.push_back({20,20,0});const std::vector<SceneryInstance> display{{24,22,0}};std::vector<uint32_t> pixels(W*H,0),palette{0,0xff123456};sceneryFrame(pixelScene,palette,0,0,pixels.data(),W*4,&display);check(pixels[22*W+24]==palette[1]&&pixels[20*W+20]==0,"Ordinary renderer draws the supplied presentation position");check(pixelScene.instances[0].x==20&&pixelScene.instances[0].y==20,"Alternate drawing preserves authoritative picking instances");std::fill(pixels.begin(),pixels.end(),0);sceneryFrame(pixelScene,palette,0,0,pixels.data(),W*4);check(pixels[20*W+20]==palette[1]&&pixels[22*W+24]==0,"Default rendering retains its original exact placement");
 crane.x=savedX;crane.y=savedY;crane.z=savedZ;crane.held=savedHeld;crane.visible=savedVisible;bird.enabled=savedEnabled;std::cout<<checks<<" optional carrier presentation interpolation checks passed\n";
}
void componentRenderMotionTests(BirdMagnet& bird){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto& crane=bird.crane;auto& c=crane.c;const auto savedPieces=c.pieces;const auto savedStacks=c.stacks;const auto savedVisual=c.visualMeshes;const auto savedRender=c.renderPose;const int savedHeld=crane.held;const bool savedEnabled=bird.enabled;crane.held=-1;bird.enabled=false;c.renderPose={};c.pieces.assign(3,{});c.stacks={{0,1},{},{2}};c.visualMeshes.assign(3,-1);
 for(int id=0;id<3;id++){auto& p=c.pieces[id];p.active=true;p.group=id==1?0:id;p.model=id;p.frames.assign(16,{1000+id,100+id*100,100});}Camera camera;CarrierRenderMotion motion;const auto before=CarrierRenderMotion::capture(camera,crane);for(auto& p:c.pieces)p.offsetX=1;const auto after=CarrierRenderMotion::capture(camera,crane);motion.tick(before,after);
 Scenery scene;for(int id=0;id<3;id++)scene.instances.push_back(c.pose(id));scene.instances.push_back({600,400,2000});const auto draw=motion.instances(scene,camera,bird,.5);for(int id=0;id<3;id++)check(draw[id].x==scene.instances[id].x-12&&draw[id].y==scene.instances[id].y-6,"Tank members and independent bodies share the same interpolated world translation");check(draw[3].x==600&&draw[3].y==400,"Static scenery remains at its original world position");
 const auto selection=motion.selectionInstances(scene,camera,bird,1,.5);check(selection[0].x==scene.instances[0].x-12&&selection[0].y==scene.instances[0].y-6,"Selection feedback follows the selected member's displayed translation");
 for(double alpha:{0.0,.25,.5,.75,1.0}){const auto offset=motion.bodyOffset(c,2,alpha);check(offset==std::array<int,2>{int(std::lround((alpha-1)*24)),int(std::lround((alpha-1)*12))},"Independent body has all intermediate phases and exact endpoints");}check(c.pieces[0].offsetX==1&&c.stacks[0]==std::vector<int>({0,1}),"Object presentation cannot move or regroup authoritative bodies");
 c.pieces[1].active=false;check(motion.bodyOffset(c,1,.5)==std::array<int,2>{},"Retired body cannot reappear through a stale snapshot");c.pieces[1].active=true;c.stacks[0]={0};check(motion.bodyOffset(c,0,.5)==std::array<int,2>{},"Stack breakup invalidates surviving members even with an unchanged root ID");c.stacks[0]={0,1};c.pieces[1].group=1;check(motion.bodyOffset(c,1,.5)==std::array<int,2>{},"Detached member snaps across ownership/topology transition");c.pieces[1].group=0;
 c.pieces[2].animationBirth=1;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Changed incarnation cannot inherit an earlier actor's movement");c.pieces[2].animationBirth=0;c.pieces[2].model=99;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Transformed model identity snaps");c.pieces[2].model=2;
 c.pieces.push_back(c.pieces[2]);check(motion.bodyOffset(c,3,.5)==std::array<int,2>{},"Newly appended body has no invented earlier position");c.pieces.pop_back();auto changed=after;changed.bodies[2].flags=4;motion.tick(before,changed);check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Changed contact/attachment flags snap instead of blending across cargo admission");motion.tick(before,after);
 c.pieces[2].offsetX+=100;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Unscheduled relocation cannot reuse stale body motion");auto relocated=CarrierRenderMotion::capture(camera,crane);motion.tick(after,relocated);check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Large body teleport snaps even after a fixed tick");c.pieces[2].offsetX=1;motion.tick(before,after);motion.reset();check(motion.bodyOffset(c,0,.5)==std::array<int,2>{},"Pause/focus reset discards object histories together with the camera");
 c.pieces=savedPieces;c.stacks=savedStacks;c.visualMeshes=savedVisual;c.renderPose=savedRender;crane.held=savedHeld;bird.enabled=savedEnabled;std::cout<<checks<<" shared object presentation identity/translation checks passed\n";
}
// Shared recovered carrier input and camera preparation. Mission loops own
// control permissions and scripted targets; neither level owns this behavior.
struct CarrierControls {
 CarrierInputTables carrierInputTables=loadCarrierInput();CarrierInputFilter carrierInput;bool relativeActive=false,relativePending=false;int16_t relativeX=0,relativeY=0;int carrierSpeedMode=0,carrierDirection=0;
 static int keyboardDirections(const bool* keys){return CarrierInputFilter::directionBits(keys[SDL_SCANCODE_LEFT],keys[SDL_SCANCODE_RIGHT],keys[SDL_SCANCODE_UP],keys[SDL_SCANCODE_DOWN]);}
 std::function<bool(ContactVector&)> factoryReturnTarget;std::function<void(ContactVector)> factoryReturnDeparture;
 static bool factoryReturnKey(SDL_Keycode key){return key==SDLK_HOME||key==SDLK_KP_7;}
 bool returnFactory(Crane& crane){ContactVector point;if(!factoryReturnTarget||!factoryReturnTarget(point))return false;return crane.returnToFactory(point.x,point.z,factoryReturnDeparture);}
 bool relative(int16_t x,int16_t y){if(!carrierInputTables.ready)return false;relativeActive=relativePending=true;relativeX=x;relativeY=y;return true;}
 static void spawn(Crane& crane,const BirdMagnet& bird,double x,double z){crane.x=x;crane.z=z;double bodyMin=1e20;for(const auto& v:bird.meshes.parts[2].vertices)bodyMin=std::min(bodyMin,v.y);crane.y=504480/65536.0+bodyMin-crane.art.maxY/65536.0;crane.visible=true;}
 void enable(Crane& crane){if(!carrierInputTables.ready)throw std::runtime_error("Missing original carrier input tables; prepare shared carrier input");relativeActive=true;crane.motion.commanded=true;crane.magnetControl=true;}
 void clear(Crane& crane){relativePending=false;relativeX=relativeY=0;carrierSpeedMode=carrierDirection=0;carrierInput={};crane.motion.pending=false;crane.pendingMagnet=false;}
 void prepare(Crane& crane,int bodyYaw,bool disabled=false){
  if(disabled){clear(crane);crane.motion.velocity={};return;}if(!relativeActive)return;
  int horizontal=0,vertical=0;const auto saved=carrierInput;
  if(carrierInput.step(carrierInputTables,CarrierMotion::relativeAxis(relativePending?relativeX:0),CarrierMotion::relativeAxis(relativePending?relativeY:0),bodyYaw,horizontal,vertical,carrierSpeedMode,carrierDirection))crane.motion.queueViewVector(horizontal,vertical);
  else{carrierInput=saved;relativeActive=false;crane.motion.pending=false;crane.status="Unsupported original carrier input arithmetic";}
  relativePending=false;
 }
 static void follow(const World& world,Camera& camera,const Crane& crane,const BirdMagnet& bird,const ContactPhysics& physics,CameraShake* shake=nullptr){
  //425ab0 predicts XZ;447410 follows a terrain/body midpoint by quarter error.
  const double x=crane.x+crane.motion.velocity.x,z=crane.z+crane.motion.velocity.z,y=(physics.world.height(crane.x,crane.z)/65536.0+bird.bodyY())/2;
  const auto offset=shake?shake->offset(int32_t(std::trunc(x*65536)),int32_t(std::trunc(z*65536))):std::array<int32_t,2>{};const double tx=x+offset[0]/65536.0,tz=z+offset[1]/65536.0;
  const int px=int(std::trunc((tx-tz)*24+(crane.c.dimension-1)*24+48)),py=int(std::trunc((tx+tz)*12+234-y*(6*7.9289566e-05*65536)));
  camera.move(world,std::floor((px-camera.x-(camera.left+camera.right)/2)/4),std::floor((py-camera.y-(camera.top+camera.bottom)/2)/4));
 }
 static std::vector<BodyTargetCandidate> componentTargets(const Crane& crane,const ContactPhysics& physics){std::vector<BodyTargetCandidate> out;const auto& c=crane.c;for(size_t group=0;group<c.stacks.size();group++){const auto& members=c.stacks[group];if(members.empty())continue;const int root=members.front(),top=members.back();const auto& p=c.pieces[root];if(!p.active)continue;const bool assembly=members.size()>1;int radius=0;for(int id:members)radius=std::max(radius,BodyTargetQuery::radius(physics.world.parts[id].bounds));auto point=physics.position(top);point.y+=physics.world.parts[top].bounds[3]/65536.0+(assembly?0:.5);const bool carried=crane.held==root&&crane.attached;const bool enabled=assembly?true:BodyTargetQuery::entityEligible(physics.world.parts[root].flags,p.entityType,carried?11:-1);out.push_back({1,int(group),physics.position(root),point,radius,enabled});}return out;}
 static BodyTarget target(const Crane& crane,const BirdMagnet& bird,const std::vector<BodyTargetCandidate>& candidates,const ContactWorld& terrain){
  std::array<int,6> bounds{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN};for(const auto& v:bird.meshes.parts[2].vertices){const double values[]={v.x,v.y,v.z};for(int a=0;a<3;a++){const int n=int(std::lround(values[a]*65536));bounds[a*2]=std::min(bounds[a*2],n);bounds[a*2+1]=std::max(bounds[a*2+1],n);}}
  return BodyTargetQuery::find({crane.x,bird.bodyY(),crane.z},bounds,candidates,terrain);
 }
 static ContactVector smoothPoint(ContactVector old,ContactVector target,bool known){auto half=[](double a,double b){return ((int64_t(std::trunc(a*65536))+int64_t(std::trunc(b*65536)))/2)/65536.0;};return known?ContactVector{half(old.x,target.x),half(old.y,target.y),half(old.z,target.z)}:target;}
};
struct CarrierDeviceInput {
 double x=0,y=0;bool followCamera=true;
 void motion(const SDL_Event& e){if(e.type!=SDL_EVENT_MOUSE_MOTION||!std::isfinite(e.motion.xrel)||!std::isfinite(e.motion.yrel))return;x=std::clamp(x+e.motion.xrel,-32768.0,32767.0);y=std::clamp(y+e.motion.yrel,-32768.0,32767.0);if(e.motion.xrel||e.motion.yrel)followCamera=true;}
 std::array<int16_t,2> take(){const auto dx=int16_t(std::trunc(x)),dy=int16_t(std::trunc(y));x-=dx;y-=dy;return {dx,dy};}
 void discard(){x=y=0;followCamera=false;}
 template<class Simulation>void sample(Simulation& simulation){const auto d=take();simulation.carrierRelative(simulation.playerCarrier.owner,d[0],d[1]);}
 template<class Simulation>void clear(Simulation& simulation){discard();simulation.clearDeviceInput();}
};
struct CarrierRelativeMouse {
 SDL_Window* window;bool previous,visible;
 explicit CarrierRelativeMouse(SDL_Window* w):window(w),previous(SDL_GetWindowRelativeMouseMode(w)),visible(SDL_CursorVisible()){if(!SDL_SetWindowRelativeMouseMode(window,true))throw std::runtime_error(SDL_GetError());}
 void pause(bool paused){if(!SDL_SetWindowRelativeMouseMode(window,!paused))throw std::runtime_error(SDL_GetError());if(paused)SDL_ShowCursor();else SDL_HideCursor();}
 ~CarrierRelativeMouse(){SDL_SetWindowRelativeMouseMode(window,previous);if(visible)SDL_ShowCursor();else SDL_HideCursor();}
};

std::array<int32_t,3> decodeTrainingCarrierSpawn(const std::vector<uint8_t>& b){if(b.size()!=24||std::memcmp(b.data(),"TNCS",4)||le32(b.data()+4)!=1||le32(b.data()+8))throw std::runtime_error("Invalid Training carrier source identity");std::array<int32_t,3> p{};for(int i=0;i<3;i++)p[i]=int32_t(le32(b.data()+12+i*4));if(p[0]<0||p[0]>=63*65536||p[2]<0||p[2]>=63*65536)throw std::runtime_error("Invalid Training carrier source position");return p;}
std::array<int32_t,3> loadTrainingCarrierSpawn(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-carrier-spawn.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing Training carrier spawn; run build-world.ps1");return decodeTrainingCarrierSpawn(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
