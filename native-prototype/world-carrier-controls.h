#pragma once
// Shared recovered carrier input and camera preparation. Mission loops own
// control permissions and scripted targets; neither level owns this behavior.
struct CarrierControls {
 CarrierInputTables carrierInputTables=loadCarrierInput();CarrierInputFilter carrierInput;bool relativeActive=false,relativePending=false;int16_t relativeX=0,relativeY=0;int carrierSpeedMode=0;
 bool relative(int16_t x,int16_t y){if(!carrierInputTables.ready)return false;relativeActive=relativePending=true;relativeX=x;relativeY=y;return true;}
 static void spawn(Crane& crane,const BirdMagnet& bird,double x,double z){crane.x=x;crane.z=z;double bodyMin=1e20;for(const auto& v:bird.meshes.parts[2].vertices)bodyMin=std::min(bodyMin,v.y);crane.y=504480/65536.0+bodyMin-crane.art.maxY/65536.0;crane.visible=true;}
 void enable(Crane& crane){if(!carrierInputTables.ready)throw std::runtime_error("Missing original carrier input tables; prepare shared carrier input");relativeActive=true;crane.motion.commanded=true;crane.magnetControl=true;}
 void clear(Crane& crane){relativePending=false;relativeX=relativeY=0;carrierSpeedMode=0;carrierInput={};crane.motion.pending=false;crane.pendingMagnet=false;}
 void prepare(Crane& crane,int bodyYaw,bool disabled=false){
  if(disabled){clear(crane);crane.motion.velocity={};return;}if(!relativeActive)return;
  int horizontal=0,vertical=0;const auto saved=carrierInput;
  if(carrierInput.step(carrierInputTables,CarrierMotion::relativeAxis(relativePending?relativeX:0),CarrierMotion::relativeAxis(relativePending?relativeY:0),bodyYaw,horizontal,vertical,carrierSpeedMode))crane.motion.queueViewVector(horizontal,vertical);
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
