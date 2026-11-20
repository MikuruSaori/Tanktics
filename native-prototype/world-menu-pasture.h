#pragma once
#include <map>
// Included after the normal world implementation. This is an intentional menu
// modernization: original terrain, grazing program401b, model raster and shadows.
// It does not construct a mission, alter saves, or run a second gameplay system.
struct MenuPastureBackdrop::State {
 World world=load("training2");
 ContactWorld ground=decodeContact(levelBytes("training2","-contact.bin"));
 std::vector<Water> waters=decodeWaterLayers(levelBytes("training2","-water-layers.bin"),world);
 SheepAnimations sheep=decodeSheepAnimations(levelBytes("shared","-sheep-animations.bin"));
 struct Grazer {double x,z;int px,py,yaw;ModelAnimationClock clock;double previousX=0,previousZ=0;SheepNavigation::Choice goal;int mode=8,timer=50,speed=6553,direction=0;uint32_t seed=1;};
 std::vector<Grazer> flock;
 std::map<std::pair<int,int>,PartMeshImage> images;
 std::vector<uint32_t> pixels;
 SDL_Texture* texture=nullptr;
 SDL_Renderer* owner=nullptr;
 Camera camera;
 int width=0;
 Uint64 clock=0,painted=~Uint64(0);
 ~State(){if(texture)SDL_DestroyTexture(texture);}

 bool green(int x,int y)const {
  const auto c=world.rgb[size_t(y)*world.w+x];const int r=(c>>16)&255,g=(c>>8)&255,b=c&255;
  return g>35&&g>r*1.15&&g>b*1.2;
 }
 void layout(int nextWidth){
  width=nextWidth;pixels.resize(size_t(width)*480);flock.clear();
  // Use one genuine contiguous grass area, not a repeated texture or painted field.
  int best=std::numeric_limits<int>::min();
  // Frame a genuine small water region in the original hilly grass map.
  for(const auto& water:waters)if(water.type==1)for(const auto& pool:water.focus)for(int edge=0;edge<2;edge++)for(int dx=-24;dx<=24;dx+=24)for(int dy=-48;dy<=48;dy+=24){
   const int side=(width-640)/2,x=pool[0]-(edge?width-side/2:side/2)+dx,y=pool[1]-260+dy;
   if(x<0||y<0||x+width>world.w||y+480>world.h)continue;
   int score=0;for(int yy=6;yy<480;yy+=12)for(int xx=6;xx<width;xx+=12){if(xx>=side&&xx<width-side)continue;const auto pixel=world.rgb[size_t(y+yy)*world.w+x+xx];score+=green(x+xx,y+yy)?1:0;if((pixel&0xffffffu)==0)score-=1000;}
   double low=1e9,high=-1e9;for(int gx=1;gx<ground.dimension;gx+=2)for(int gz=1;gz<ground.dimension;gz+=2){const double h=ground.height(gx,gz)/65536.0;const int px=int((gx-gz)*24+(ground.dimension-1)*24+48-x),py=int((gx+gz)*12+234-h*(6*7.9289566e-05*65536)-y);if(px<0||px>=width||py<0||py>=480||(px>=side&&px<width-side))continue;low=std::min(low,h);high=std::max(high,h);}if(high>=low)score+=std::min(100,int((high-low)*20));
   if(score>best){best=score;camera.x=x;camera.y=y;}
  }
  if(best==std::numeric_limits<int>::min())throw std::runtime_error("No original grassy pool fits menu pasture");
  // Seed the whole field, including behind the opaque menu, so animals can
  // naturally disappear behind it and return. Jitter is within real grass cells.
  std::vector<std::pair<uint32_t,Grazer>> candidates;
  for(int x=0;x<ground.dimension;x++)for(int z=0;z<ground.dimension;z++){
   const uint32_t hash=(uint32_t(x)*73856093u)^(uint32_t(z)*19349663u);
   const double wx=x+.2+((hash>>8)&7)*.075,wz=z+.2+((hash>>16)&7)*.075;if(ground.material(wx,wz)!=1)continue;
   const int px=int(std::lround((wx-wz)*24+(ground.dimension-1)*24+48-camera.x));
   const int py=int(std::lround((wx+wz)*12+234-ground.height(wx,wz)/65536.0*(6*7.9289566e-05*65536)-camera.y));
   if(py<20||py>470||px<16||px>width-16)continue;
   candidates.push_back({hash,{wx,wz,px,py,int(hash%8)*512,{}}});
  }
  std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.first<b.first;});
  for(const auto& candidate:candidates){auto grazer=candidate.second;
   bool close=false;for(const auto& other:flock)if(std::hypot(double(grazer.px-other.px),double(grazer.py-other.py))<42)close=true;
   if(close)continue;grazer.seed=candidate.first|1u;grazer.previousX=grazer.x;grazer.previousZ=grazer.z;grazer.direction=int(candidate.first%8);grazer.timer=10+int(candidate.first%66);
   grazer.clock.start(4,sheep.programs[4]);for(size_t phase=0;phase<flock.size()%7;phase++)grazer.clock.step(sheep.programs[4]);flock.push_back(grazer);if(flock.size()>=72)break;
  }
  std::sort(flock.begin(),flock.end(),[](const auto& a,const auto& b){return a.py<b.py;});
  if(flock.empty())throw std::runtime_error("No original grass cells visible beside menu");
  painted=~Uint64(0);
  SDL_Log("Menu pasture: actual hilly Training2 grass/water camera=%d,%d canvas=%dx480 original grazing401b sheep=%zu",int(camera.x),int(camera.y),width,flock.size());
 }
 uint32_t random(Grazer& g){g.seed^=g.seed<<13;g.seed^=g.seed>>17;g.seed^=g.seed<<5;return g.seed;}
 void program(Grazer& g,int index){if(!g.clock.selected(index))g.clock.start(index,sheep.programs[index]);}
 bool openGrass(double x,double z,const Grazer* self=nullptr)const{
  if(x<2||z<2||x>=ground.dimension-2||z>=ground.dimension-2||ground.material(x,z)!=1)return false;
  for(const auto& other:flock)if(&other!=self&&std::hypot(x-other.x,z-other.z)<.7)return false;return true;
 }
 int bearing(double dx,double dz)const{const int x=int(std::trunc(dx*65536)),z=int(std::trunc(dz*65536)),ax=std::abs(x),az=std::abs(z);int angle=ax>az?1024-terrainAlignmentAngle(az,ax,sheep.meshes.terrainAtan):terrainAlignmentAngle(ax,az,sheep.meshes.terrainAtan);if(x<0)return (z<0?angle+2048:-angle)&4095;return (z<0?2048-angle:angle)&4095;}
 void step(Grazer& g){
  g.previousX=g.x;g.previousZ=g.z;auto rng=[&](){return random(g);};
  const SheepNavigation::Queries queries{[&](int x,int z){return openGrass(x+.5,z+.5,&g);},[&](int x,int z){return ground.material(x/65536.0,z/65536.0);},[](int){return false;}};
  if(g.mode==8){if(g.timer)--g.timer;else{g.goal=SheepNavigation::initialize(int32_t(g.x*65536),int32_t(g.z*65536),ground.dimension,g.direction,0,queries,rng);if(g.goal.valid()){g.direction=g.goal.direction;g.mode=2;g.timer=g.goal.timer;program(g,g.goal.animation-0x4017);}else g.timer=30;}}
  else if(g.mode==2){if(g.timer)--g.timer;else{const int target=bearing(g.goal.x/65536.0-g.x,g.goal.z/65536.0-g.z);if(SheepNavigation::angleDistance(target,g.yaw)>61){g.yaw=(g.yaw+SheepNavigation::turnStep(target,g.yaw,rng))&4095;program(g,0);}else{g.yaw=target;g.speed=6553+int(rng()%3278);g.mode=1;g.timer=80;program(g,0);}}}
  else{const double dx=g.goal.x/65536.0-g.x,dz=g.goal.z/65536.0-g.z,d=std::hypot(dx,dz),speed=g.speed/65536.0;if(d<.15||!g.timer){g.mode=8;g.timer=50+int(rng()%26);program(g,4);}else{--g.timer;const double scale=std::min(speed,d)/d,nx=g.x+dx*scale,nz=g.z+dz*scale;if(openGrass(nx,nz,&g)){g.yaw=bearing(dx,dz);g.x=std::round(nx*65536)/65536;g.z=std::round(nz*65536)/65536;}else{g.mode=8;g.timer=10+int(rng()%20);program(g,4);}}}
  g.clock.step(sheep.programs[g.clock.program]);
 }
 void paint(Uint64 now){
  if(!clock)clock=now;const auto steps=std::min<Uint64>(20,(now-clock)/49);
  if(steps){for(Uint64 n=0;n<steps;n++)for(auto& grazer:flock)step(grazer);clock=now-(now-clock)%49;}
  if(painted==now)return;
  struct RestoreWidth {int previous=W;~RestoreWidth(){W=previous;}} restore;
  W=width;frame(world,camera,pixels.data(),width*4,nullptr,false);
  for(const auto& water:waters)if(water.type==1)waterFrame(water,world.palette,int(camera.x),int(camera.y),int(now/49),pixels.data(),width*4);
  const double alpha=std::clamp(double(now-clock)/49.0,0.0,1.0);
  std::vector<size_t> order(flock.size());for(size_t i=0;i<order.size();i++)order[i]=i;std::sort(order.begin(),order.end(),[&](size_t a,size_t b){return flock[a].x+flock[a].z<flock[b].x+flock[b].z;});
  for(size_t index:order){const auto& grazer=flock[index];const double x=grazer.previousX+(grazer.x-grazer.previousX)*alpha,z=grazer.previousZ+(grazer.z-grazer.previousZ)*alpha;const int yaw=((grazer.yaw+32)&4095)&~63;
   const double height=ground.height(x,z)/65536.0;const int px=int(std::lround((x-z)*24+(ground.dimension-1)*24+48-camera.x)),py=int(std::lround((x+z)*12+234-height*(6*7.9289566e-05*65536)-camera.y));const int margin=(width-640)/2;
   if(px < -128||px>width+128||py < -128||py>608||(px>margin+128&&px<width-margin-128))continue;
   const int mesh=sheep.frames[grazer.clock.program][grazer.clock.frame];const auto key=std::make_pair(mesh,yaw);
   auto found=images.find(key);if(found==images.end())found=images.emplace(key,rasterNativePartMesh(sheep.meshes,sharedNativeMeshShading(),sheep.meshes.parts[mesh],partRotation(0,yaw,0))).first;
   const auto& model=sheep.meshes.parts[mesh];std::array<int,6> bounds{};
   for(int axis=0;axis<3;axis++){double low=1e9,high=-1e9;for(const auto& v:model.vertices){const double value=axis==0?v.x:axis==1?v.y:v.z;low=std::min(low,value);high=std::max(high,value);}bounds[axis*2]=int(low*65536);bounds[axis*2+1]=int(high*65536);}
   const ContactVector position{x,ground.height(x,z)/65536.0,z};
   objectGroundShadowFrame(ground,model.model,bounds,position,yaw,world.palette,int(camera.x),int(camera.y),pixels.data(),width*4);
   Scenery scene;scene.sprites.push_back(found->second.sprite);scene.instances.push_back({px+found->second.x,py+found->second.y,0});
   sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);
  }
  if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),width*4))throw std::runtime_error(SDL_GetError());painted=now;
 }
 void draw(SDL_Renderer* renderer,int canvas){
  if(width!=canvas)layout(canvas);
  if(owner!=renderer){if(texture)SDL_DestroyTexture(texture);texture=nullptr;owner=renderer;}
  if(!texture){texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,width,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);painted=~Uint64(0);}
  // Width changes happen only on window/aspect changes, not per-frame.
  float fw=0;SDL_GetTextureSize(texture,&fw,nullptr);const int tw=int(fw);
  if(tw!=width){SDL_DestroyTexture(texture);texture=nullptr;owner=nullptr;draw(renderer,canvas);return;}
  paint(SDL_GetTicks());
  int lw=0,lh=0;SDL_RendererLogicalPresentation mode;SDL_GetRenderLogicalPresentation(renderer,&lw,&lh,&mode);
  struct Restore {SDL_Renderer* r;int w,h;SDL_RendererLogicalPresentation mode;~Restore(){SDL_SetRenderLogicalPresentation(r,w,h,mode);}} restore{renderer,lw,lh,mode};
  SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);SDL_RenderTexture(renderer,texture,nullptr,nullptr);
 }
};
MenuPastureBackdrop::MenuPastureBackdrop()=default;
MenuPastureBackdrop::~MenuPastureBackdrop()=default;
void MenuPastureBackdrop::draw(SDL_Renderer* renderer){
 int w=0,h=0;if(unavailable||!SDL_GetRenderOutputSize(renderer,&w,&h)||h<=0||w*3<=h*4)return;
 try{if(!state)state=std::make_unique<State>();state->draw(renderer,std::clamp(int(std::lround(w*480.0/h)),641,1600));}
 catch(const std::exception& error){unavailable=true;state.reset();SDL_Log("Optional menu pasture unavailable; menu continues: %s",error.what());}
}
