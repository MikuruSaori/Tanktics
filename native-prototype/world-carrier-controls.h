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
 ContactVector bodyPosition(const Components& c,int id,double alpha)const{
  if(id<0||id>=int(c.pieces.size()))return {};const auto& part=c.pieces[id];const ContactVector point{part.x+part.offsetX,part.y,part.z+part.offsetZ};
  if(!valid||id>=int(previous.bodies.size())||id>=int(current.bodies.size()))return point;const auto& a=previous.bodies[id];const auto& b=current.bodies[id];const auto now=body(c,id,b.flags);
  if(!sameBody(a,b)||!sameBody(b,now)||now.x!=b.x||now.y!=b.y||now.z!=b.z||std::abs(a.x-b.x)>=16||std::abs(a.y-b.y)>=16||std::abs(a.z-b.z)>=16)return point;
  return {blend(a.x,b.x,alpha),blend(a.y,b.y,alpha),blend(a.z,b.z,alpha)};
 }
 std::array<int,2> bodyOffset(const Components& c,int id,double alpha)const{
  if(id<0||id>=int(c.pieces.size()))return {};const auto at=bodyPosition(c,id,alpha);const auto& part=c.pieces[id];const double x=at.x-part.x-part.offsetX,y=at.y-part.y,z=at.z-part.z-part.offsetZ;return {int(std::lround((x-z)*24)),int(std::lround((x+z)*12-y*(6*7.9289566e-05*65536)))};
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
 for(double alpha:{0.0,.25,.5,.75,1.0}){const auto offset=motion.bodyOffset(c,2,alpha);const auto ground=motion.bodyPosition(c,2,alpha);check(ground.x==alpha&&ground.y==0&&ground.z==0,"Ground projection receives the same interpolated world position as component artwork");check(offset==std::array<int,2>{int(std::lround((alpha-1)*24)),int(std::lround((alpha-1)*12))},"Independent body has all intermediate phases and exact endpoints");}check(c.pieces[0].offsetX==1&&c.stacks[0]==std::vector<int>({0,1}),"Object presentation cannot move or regroup authoritative bodies");
 c.pieces[1].active=false;check(motion.bodyOffset(c,1,.5)==std::array<int,2>{},"Retired body cannot reappear through a stale snapshot");c.pieces[1].active=true;c.stacks[0]={0};check(motion.bodyOffset(c,0,.5)==std::array<int,2>{},"Stack breakup invalidates surviving members even with an unchanged root ID");c.stacks[0]={0,1};c.pieces[1].group=1;check(motion.bodyOffset(c,1,.5)==std::array<int,2>{},"Detached member snaps across ownership/topology transition");c.pieces[1].group=0;
 c.pieces[2].animationBirth=1;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Changed incarnation cannot inherit an earlier actor's movement");c.pieces[2].animationBirth=0;c.pieces[2].model=99;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Transformed model identity snaps");c.pieces[2].model=2;
 c.pieces.push_back(c.pieces[2]);check(motion.bodyOffset(c,3,.5)==std::array<int,2>{},"Newly appended body has no invented earlier position");c.pieces.pop_back();auto changed=after;changed.bodies[2].flags=4;motion.tick(before,changed);check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Changed contact/attachment flags snap instead of blending across cargo admission");motion.tick(before,after);
 c.pieces[2].offsetX+=100;check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Unscheduled relocation cannot reuse stale body motion");auto relocated=CarrierRenderMotion::capture(camera,crane);motion.tick(after,relocated);check(motion.bodyOffset(c,2,.5)==std::array<int,2>{},"Large body teleport snaps even after a fixed tick");c.pieces[2].offsetX=1;motion.tick(before,after);motion.reset();check(motion.bodyOffset(c,0,.5)==std::array<int,2>{},"Pause/focus reset discards object histories together with the camera");
 c.pieces=savedPieces;c.stacks=savedStacks;c.visualMeshes=savedVisual;c.renderPose=savedRender;crane.held=savedHeld;bird.enabled=savedEnabled;std::cout<<checks<<" shared object presentation identity/translation checks passed\n";
}
// Shared recovered carrier input and camera preparation. Mission loops own
// control permissions and scripted targets; neither level owns this behavior.
struct CarrierControls {
 CarrierInputTables carrierInputTables=loadCarrierInput();CarrierInputFilter carrierInput;bool relativeActive=false,relativePending=false,analogActive=false;int16_t relativeX=0,relativeY=0;int carrierSpeedMode=0,carrierDirection=0;int32_t analogHorizontal=0,analogVertical=0;
 static int keyboardDirections(const bool* keys){return CarrierInputFilter::directionBits(keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_A],keys[SDL_SCANCODE_RIGHT]||keys[SDL_SCANCODE_D],keys[SDL_SCANCODE_UP]||keys[SDL_SCANCODE_W],keys[SDL_SCANCODE_DOWN]||keys[SDL_SCANCODE_S]);}
 std::function<bool(ContactVector&)> factoryReturnTarget;std::function<void(ContactVector)> factoryReturnDeparture;
 static bool factoryReturnKey(SDL_Keycode key){return key==SDLK_HOME||key==SDLK_KP_7||key==SDLK_Q;}
 bool returnFactory(Crane& crane){ContactVector point;if(!factoryReturnTarget||!factoryReturnTarget(point))return false;return crane.returnToFactory(point.x,point.z,factoryReturnDeparture);}
 bool relative(int16_t x,int16_t y){if(!carrierInputTables.ready)return false;relativeActive=relativePending=true;relativeX=x;relativeY=y;return true;}
 static void spawn(Crane& crane,const BirdMagnet& bird,double x,double z){crane.x=x;crane.z=z;double bodyMin=1e20;for(const auto& v:bird.meshes.parts[2].vertices)bodyMin=std::min(bodyMin,v.y);crane.y=504480/65536.0+bodyMin-crane.art.maxY/65536.0;crane.visible=true;}
 void enable(Crane& crane){if(!carrierInputTables.ready)throw std::runtime_error("Missing original carrier input tables; prepare shared carrier input");relativeActive=true;crane.motion.commanded=true;crane.magnetControl=true;}
 void clear(Crane& crane){relativePending=analogActive=false;relativeX=relativeY=0;analogHorizontal=analogVertical=0;carrierSpeedMode=carrierDirection=0;carrierInput={};crane.motion.pending=false;crane.pendingMagnet=false;}
 void prepare(Crane& crane,int bodyYaw,bool disabled=false){
  if(disabled){clear(crane);crane.motion.velocity={};return;}if(!relativeActive)return;
  if(analogActive){carrierInput={};relativePending=false;crane.motion.queueViewVector(analogHorizontal,analogVertical);return;}
  int horizontal=0,vertical=0;const auto saved=carrierInput;
  if(carrierInput.step(carrierInputTables,CarrierMotion::relativeAxis(relativePending?relativeX:0),CarrierMotion::relativeAxis(relativePending?relativeY:0),bodyYaw,horizontal,vertical,carrierSpeedMode,carrierDirection))crane.motion.queueViewVector(horizontal,vertical);
  else{carrierInput=saved;relativeActive=false;crane.motion.pending=false;crane.status="Unsupported original carrier input arithmetic";}
  relativePending=false;
 }
 static std::array<int,2> cameraTarget(const Crane& crane,const BirdMagnet& bird,const ContactPhysics& physics,CameraShake* shake=nullptr){
  //425ab0 predicts XZ;447410 follows a terrain/body midpoint by quarter error.
  const double x=crane.x+crane.motion.velocity.x,z=crane.z+crane.motion.velocity.z,y=(physics.world.height(crane.x,crane.z)/65536.0+bird.bodyY())/2;
  const auto offset=shake?shake->offset(int32_t(std::trunc(x*65536)),int32_t(std::trunc(z*65536))):std::array<int32_t,2>{};const double tx=x+offset[0]/65536.0,tz=z+offset[1]/65536.0;
  const int px=int(std::trunc((tx-tz)*24+(crane.c.dimension-1)*24+48)),py=int(std::trunc((tx+tz)*12+234-y*(6*7.9289566e-05*65536)));
  return {px,py};
 }
 static void follow(const World& world,Camera& camera,const Crane& crane,const BirdMagnet& bird,const ContactPhysics& physics,CameraShake* shake=nullptr){const auto point=cameraTarget(crane,bird,physics,shake);camera.move(world,std::floor((point[0]-camera.x-(camera.left+camera.right)/2)/4),std::floor((point[1]-camera.y-(camera.top+camera.bottom)/2)/4));}
 static std::vector<BodyTargetCandidate> componentTargets(const Crane& crane,const ContactPhysics& physics){std::vector<BodyTargetCandidate> out;const auto& c=crane.c;for(size_t group=0;group<c.stacks.size();group++){const auto& members=c.stacks[group];if(members.empty())continue;const int root=members.front(),top=members.back();const auto& p=c.pieces[root];if(!p.active)continue;const bool assembly=members.size()>1;int radius=0;for(int id:members)radius=std::max(radius,BodyTargetQuery::radius(physics.world.parts[id].bounds));auto point=physics.position(top);point.y+=physics.world.parts[top].bounds[3]/65536.0+(assembly?0:.5);const bool carried=crane.held==root&&crane.attached;const bool enabled=assembly?true:BodyTargetQuery::entityEligible(physics.world.parts[root].flags,p.entityType,carried?11:-1);out.push_back({1,int(group),physics.position(root),point,radius,enabled});}return out;}
 static BodyTarget target(const Crane& crane,const BirdMagnet& bird,const std::vector<BodyTargetCandidate>& candidates,const ContactWorld& terrain){
  std::array<int,6> bounds{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN};for(const auto& v:bird.meshes.parts[2].vertices){const double values[]={v.x,v.y,v.z};for(int a=0;a<3;a++){const int n=int(std::lround(values[a]*65536));bounds[a*2]=std::min(bounds[a*2],n);bounds[a*2+1]=std::max(bounds[a*2+1],n);}}
  return BodyTargetQuery::find({crane.x,bird.bodyY(),crane.z},bounds,candidates,terrain);
 }
 static ContactVector smoothPoint(ContactVector old,ContactVector target,bool known){auto half=[](double a,double b){return ((int64_t(std::trunc(a*65536))+int64_t(std::trunc(b*65536)))/2)/65536.0;};return known?ContactVector{half(old.x,target.x),half(old.y,target.y),half(old.z,target.z)}:target;}
};
// Shared view state; toggling changes only presentation and camera framing.
struct GameplayView {
 bool sidebarVisible=true;
 void aspect(const World& world,Camera& camera,SDL_Renderer* renderer,SDL_Texture*& texture,bool widescreen,bool ten=false)const{const double centerX=camera.x+(camera.left+camera.right)/2.0,centerY=camera.y+(camera.top+camera.bottom)/2.0;GameplayViewport::recreate(renderer,texture,widescreen,ten);apply(camera);camera.move(world,centerX-camera.x-(camera.left+camera.right)/2.0,centerY-camera.y-(camera.top+camera.bottom)/2.0);}
 void apply(Camera& camera)const{camera.left=sidebarVisible?168:8;camera.top=8;camera.right=W-8;camera.bottom=472;}
 static bool toggleKey(const SDL_Event& event){return event.type==SDL_EVENT_KEY_DOWN&&event.key.key==SDLK_T&&!event.key.repeat;}
 void toggle(const World& world,Camera& camera,const Crane& crane,const BirdMagnet& bird,const ContactPhysics& physics){sidebarVisible=!sidebarVisible;apply(camera);const auto point=CarrierControls::cameraTarget(crane,bird,physics);camera.move(world,point[0]-camera.x-(camera.left+camera.right)/2,point[1]-camera.y-(camera.top+camera.bottom)/2);}
};
void gameplayViewTests(const World& world,BirdMagnet& bird,const ContactPhysics& physics){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};GameplayView view;Camera camera;view.apply(camera);camera.reset(world);const auto& crane=bird.crane;const auto before=ContactVector{crane.x,crane.y,crane.z},velocity=crane.motion.velocity;const int held=crane.held;const bool armed=crane.magnetArmed;const auto point=CarrierControls::cameraTarget(crane,bird,physics);for(int i=0;i<4;i++){view.toggle(world,camera,crane,bird,physics);check(view.sidebarVisible==bool(i%2)&&camera.left==(i%2?168:8)&&camera.top==8&&camera.right==W-8&&camera.bottom==472,"T alternates exact original sidebar/wide apertures");check(camera.x==std::clamp(double(point[0]-(camera.left+camera.right)/2),-double(camera.left),double(world.w-camera.right))&&camera.y==std::clamp(double(point[1]-240),-8.0,double(world.h-472)),"View toggle recenters shared crane framing within terrain bounds");check((ContactVector{crane.x,crane.y,crane.z}-before).length()==0&&(crane.motion.velocity-velocity).length()==0&&crane.held==held&&crane.magnetArmed==armed,"View toggle preserves crane physics and capture state");}SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_T;check(GameplayView::toggleKey(e),"T keydown requests view toggle");e.key.repeat=true;check(!GameplayView::toggleKey(e),"Held T does not repeatedly toggle");e.key.repeat=false;e.type=SDL_EVENT_KEY_UP;check(!GameplayView::toggleKey(e),"T release leaves view unchanged");std::cout<<checks<<" shared sidebar view and crane framing checks passed\n";}
struct CarrierDeviceInput {
 double x=0,y=0;bool followCamera=true;
 void motion(const SDL_Event& e){if(e.type!=SDL_EVENT_MOUSE_MOTION||!std::isfinite(e.motion.xrel)||!std::isfinite(e.motion.yrel))return;x=std::clamp(x+e.motion.xrel,-32768.0,32767.0);y=std::clamp(y+e.motion.yrel,-32768.0,32767.0);if(e.motion.xrel||e.motion.yrel)followCamera=true;}
 std::array<int16_t,2> take(){const auto dx=int16_t(std::trunc(x)),dy=int16_t(std::trunc(y));x-=dx;y-=dy;return {dx,dy};}
 void discard(){x=y=0;followCamera=false;}
 template<class Simulation>void sample(Simulation& simulation){const auto d=take();simulation.carrierRelative(simulation.playerCarrier.owner,d[0],d[1]);}
 template<class Simulation>void clear(Simulation& simulation){discard();simulation.clearDeviceInput();}
};
// Optional controller input for the existing carrier and context cursor. The
// left stick feeds the same physical view-vector command path as mouse flight.
struct GamepadCarrierInput {
 SDL_Gamepad* pad=nullptr;bool initialized=false,leftTriggerDown=false,rightTriggerDown=false;int highlighted=0;double fastRamp=0,exponent=4.1,maxFlight=20;Uint64 tuningShownUntil=0;
 GamepadCarrierInput(){initialized=SDL_InitSubSystem(SDL_INIT_GAMEPAD);if(initialized)scan();tuningShownUntil=SDL_GetTicks()+12000;}
 ~GamepadCarrierInput(){if(pad)SDL_CloseGamepad(pad);if(initialized)SDL_QuitSubSystem(SDL_INIT_GAMEPAD);}
 void scan(){if(pad&&SDL_GamepadConnected(pad))return;if(pad){SDL_CloseGamepad(pad);pad=nullptr;}leftTriggerDown=rightTriggerDown=false;int count=0;SDL_JoystickID* ids=SDL_GetGamepads(&count);for(int i=0;i<count&&!pad;i++)pad=SDL_OpenGamepad(ids[i]);SDL_free(ids);}
 bool connected()const{return pad&&SDL_GamepadConnected(pad);}
 bool shift()const{return connected()&&SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>12000;}
 bool fast()const{return connected()&&SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>12000;}
 static void observe(const SDL_Event& event){tankticsObserveInputDevice(event);}
 // 160 relative pixels become 20 fixed flight units, the original C hold-speed ceiling.
 // The previous 18-pixel full-stick response now sits near the curve midpoint.
 static double stickSpeed(double magnitude,double exponent=4.1,double maxFlight=20){constexpr double deadzone=4800.0/32767.0;if(magnitude<=deadzone)return 0;const double position=std::clamp((magnitude-deadzone)/(1-deadzone),0.0,1.0);return maxFlight*8*std::expm1(exponent*position)/std::expm1(exponent);}
 static void curveTests(){constexpr double deadzone=4800.0/32767.0;const double middle=(1+deadzone)/2;if(stickSpeed(0)!=0||stickSpeed(deadzone)!=0||stickSpeed(middle)<16||stickSpeed(middle)>20||std::abs(stickSpeed(1)-160)>0.001||stickSpeed(1.4)!=160||std::abs(stickSpeed(1,4.1,25)-200)>0.001||stickSpeed(middle,6.0,20)>=stickSpeed(middle,4.1,20))throw std::runtime_error("DualSense flight curve must retain its deadzone, midpoint and tunable speed ceiling");std::cout<<"8 optional DualSense flight curve checks passed\n";}
 void steer(CarrierControls& controls){controls.analogActive=false;if(!connected()){fastRamp=0;return;}const double x=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX)/32767.0,y=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY)/32767.0;const double magnitude=std::hypot(x,y);double speed=stickSpeed(magnitude,exponent,maxFlight)/8;if(speed<=0){fastRamp=0;return;}fastRamp=fast()?std::min(20.0,fastRamp+2):0;speed=std::max(speed,fastRamp);controls.analogHorizontal=int32_t(std::lround(speed*65536*x/magnitude));controls.analogVertical=int32_t(std::lround(speed*65536*y/magnitude));controls.analogActive=true;tankticsControllerLastInput=true;}
 bool remap(SDL_Event& event,SDL_Window* window,bool paused,bool controls,bool dialogue,TankDrive& drive){
  if(event.type==SDL_EVENT_GAMEPAD_ADDED||event.type==SDL_EVENT_GAMEPAD_REMOVED){scan();return true;}
  if(event.type==SDL_EVENT_GAMEPAD_AXIS_MOTION){if(dialogue&&!paused&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)&&connected()&&event.gaxis.which==SDL_GetGamepadID(pad)&&(event.gaxis.axis==SDL_GAMEPAD_AXIS_LEFT_TRIGGER||event.gaxis.axis==SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)){bool& previous=event.gaxis.axis==SDL_GAMEPAD_AXIS_LEFT_TRIGGER?leftTriggerDown:rightTriggerDown;const bool pressed=event.gaxis.value>12000;const bool advance=pressed&&!previous;previous=pressed;if(advance){SDL_Event mapped{};mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.windowID=SDL_GetWindowID(window);mapped.key.key=SDLK_SPACE;event=mapped;return false;}}return true;}
  if(event.type==SDL_EVENT_GAMEPAD_BUTTON_UP)return true;
  if(event.type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN)return false;
  if(!connected()||event.gbutton.which!=SDL_GetGamepadID(pad))return true;
  if(!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS))return true;
  const auto button=event.gbutton.button;
  SDL_Event mapped{};mapped.key.windowID=SDL_GetWindowID(window);
  if(dialogue&&!paused){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=button==SDL_GAMEPAD_BUTTON_START?SDLK_RETURN:SDLK_SPACE;}
  else if(button==SDL_GAMEPAD_BUTTON_START){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=SDLK_P;}
  else if(paused){if(button==SDL_GAMEPAD_BUTTON_DPAD_UP||button==SDL_GAMEPAD_BUTTON_DPAD_DOWN){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=button==SDL_GAMEPAD_BUTTON_DPAD_UP?SDLK_UP:SDLK_DOWN;}else if(button==SDL_GAMEPAD_BUTTON_SOUTH){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=SDLK_RETURN;}else return true;}
  else if(!controls)return true;
  else if(button==SDL_GAMEPAD_BUTTON_DPAD_UP||button==SDL_GAMEPAD_BUTTON_DPAD_DOWN){const double direction=button==SDL_GAMEPAD_BUTTON_DPAD_UP?1:-1;if(shift())exponent=std::clamp(std::round((exponent+direction*0.2)*10)/10,1.0,8.0);else if(fast())maxFlight=std::clamp(maxFlight+direction,4.0,40.0);else return true;tuningShownUntil=SDL_GetTicks()+8000;return true;}
  else if(button==SDL_GAMEPAD_BUTTON_DPAD_LEFT||button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT){highlighted=(highlighted+(button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT?1:5))%6;return true;}
  else if(button==SDL_GAMEPAD_BUTTON_SOUTH){drive.groupAction({shift()?TankGroupInput::Assign:TankGroupInput::Recall,highlighted});return true;}
  else if(button==SDL_GAMEPAD_BUTTON_WEST||button==SDL_GAMEPAD_BUTTON_NORTH||button==SDL_GAMEPAD_BUTTON_EAST){mapped.type=SDL_EVENT_KEY_DOWN;mapped.key.key=button==SDL_GAMEPAD_BUTTON_WEST?SDLK_T:button==SDL_GAMEPAD_BUTTON_NORTH?SDLK_Q:SDLK_BACKSPACE;}
  else if(button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER||button==SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER){mapped.type=SDL_EVENT_MOUSE_BUTTON_DOWN;mapped.button.windowID=SDL_GetWindowID(window);mapped.button.button=button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER?SDL_BUTTON_RIGHT:SDL_BUTTON_LEFT;mapped.button.x=-1;mapped.button.y=-1;}
  else return true;
  event=mapped;return false;
 }
 static void drawHighlight(SDL_Renderer* renderer,const GameplaySidebar& sidebar,int group){const auto& swatch=sidebar.image(group);Uint8 r=0,g=0,b=0,a=255;SDL_GetRenderDrawColor(renderer,&r,&g,&b,&a);SDL_SetRenderDrawColor(renderer,255,222,64,255);SDL_FRect border{float(swatch.x-2),float(swatch.y-2),float(swatch.width+4),float(swatch.height+4)};SDL_RenderRect(renderer,&border);SDL_SetRenderDrawColor(renderer,r,g,b,a);}
 void drawTuning(SDL_Renderer* renderer)const{if(!connected()||SDL_GetTicks()>=tuningShownUntil)return;Uint8 r=0,g=0,b=0,a=255;SDL_GetRenderDrawColor(renderer,&r,&g,&b,&a);SDL_SetRenderDrawColor(renderer,0,0,0,220);SDL_FRect background{4,4,318,32};SDL_RenderFillRect(renderer,&background);SDL_SetRenderDrawColor(renderer,255,235,80,255);const std::string values="Expo "+std::to_string(int(std::lround(exponent*10))/10)+"."+std::to_string(int(std::lround(exponent*10))%10)+"  Max "+std::to_string(int(maxFlight));SDL_RenderDebugText(renderer,8,7,values.c_str());SDL_RenderDebugText(renderer,8,21,"R2 + Dpad Up/Down: Expo   L2: Max");SDL_SetRenderDrawColor(renderer,r,g,b,a);}
};
struct CarrierRelativeMouse {
 SDL_Window* window;bool previous,visible;
 explicit CarrierRelativeMouse(SDL_Window* w):window(w),previous(SDL_GetWindowRelativeMouseMode(w)),visible(SDL_CursorVisible()){if(!SDL_SetWindowRelativeMouseMode(window,true))throw std::runtime_error(SDL_GetError());}
 void pause(bool paused){if(!SDL_SetWindowRelativeMouseMode(window,!paused))throw std::runtime_error(SDL_GetError());if(paused&&!tankticsControllerLastInput)SDL_ShowCursor();else SDL_HideCursor();}
 ~CarrierRelativeMouse(){SDL_SetWindowRelativeMouseMode(window,previous);if(visible)SDL_ShowCursor();else SDL_HideCursor();}
};

std::array<int32_t,3> decodeTrainingCarrierSpawn(const std::vector<uint8_t>& b){if(b.size()!=24||std::memcmp(b.data(),"TNCS",4)||le32(b.data()+4)!=1||le32(b.data()+8))throw std::runtime_error("Invalid Training carrier source identity");std::array<int32_t,3> p{};for(int i=0;i<3;i++)p[i]=int32_t(le32(b.data()+12+i*4));if(p[0]<0||p[0]>=63*65536||p[2]<0||p[2]>=63*65536)throw std::runtime_error("Invalid Training carrier source position");return p;}
std::array<int32_t,3> loadTrainingCarrierSpawn(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-carrier-spawn.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing Training carrier spawn; run build-world.ps1");return decodeTrainingCarrierSpawn(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
