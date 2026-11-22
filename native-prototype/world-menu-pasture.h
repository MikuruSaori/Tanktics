#pragma once
#include <map>
#include "menu-pasture-framing.h"
// Included after the normal world implementation. This is an intentional menu
// modernization: original terrain, grazing program401b, model raster and shadows.
// It does not construct a mission, alter saves, or run a second gameplay system.
struct MenuPastureBackdrop::State {
 World world=load("training2");
 ContactWorld ground=decodeContact(levelBytes("training2","-contact.bin"),levelDefinition("L:25").index,levelDefinition("L:25").dimension);
 std::vector<Water> waters=decodeWaterLayers(levelBytes("training2","-water-layers.bin"),world);
 SheepAnimations sheep=decodeSheepAnimations(levelBytes("shared","-sheep-animations.bin"));
 struct Grazer {double x,z;int px,py,yaw;ModelAnimationClock clock;double previousX=0,previousZ=0;SheepNavigation::Choice goal;int mode=8,timer=50,speed=6553,direction=0;uint32_t seed=1;int burnTicks=0;double panicX=1,panicZ=0,hopY=0,previousHopY=0,hopVelocity=0;int panicSpin=0,hops=0;};
 std::vector<Grazer> flock;
 std::map<std::pair<int,int>,PartMeshImage> images;
 std::vector<uint32_t> pixels;
 SDL_Texture* texture=nullptr;
 SDL_Renderer* owner=nullptr;
 Camera camera;
 int width=0;
 Uint64 clock=0,painted=~Uint64(0);
 uint32_t flockRandom=uint32_t(SDL_GetPerformanceCounter())|1u;
 uint32_t flockRoll(){flockRandom^=flockRandom<<13;flockRandom^=flockRandom>>17;flockRandom^=flockRandom<<5;return flockRandom;}
 double flockUnit(){return (flockRoll()>>8)/16777216.0;}
 #include "world-menu-pasture-cameo.h"
 #include "world-menu-pasture-terrain.h"
 ~State(){if(texture)SDL_DestroyTexture(texture);}

 void layout(int nextWidth){
  width=nextWidth;pixels.resize(size_t(width)*480);flock.clear();
  const auto view=chooseMenuPastureFraming(world.rgb,world.w,world.h,world.palette,waters,width);camera.x=view.x;camera.y=view.y;loadPastureLayout();dressTerrain();plantPasture();
  // Continuous screen-space darts avoid the old cell/hash lattice. Choosing
  // among a small random batch spreads the flock without imposing rows.
  for(int n=0;n<48;n++){
   Grazer chosen{};double best=-1;bool found=false;
   for(int attempt=0;attempt<192;attempt++){
    const double sx=16+flockUnit()*(width-32),sy=20+flockUnit()*450,difference=(sx+camera.x-(ground.dimension-1)*24-48)/24.0;
    double sum=(sy+camera.y-234)/12.0,wx=0,wz=0;for(int refine=0;refine<4;refine++){wx=(sum+difference)/2;wz=(sum-difference)/2;if(wx<2||wz<2||wx>=ground.dimension-2||wz>=ground.dimension-2)break;sum=(sy+camera.y-234+ground.height(wx,wz)/65536.0*(6*7.9289566e-05*65536))/12.0;}
    if(wx<2||wz<2||wx>=ground.dimension-2||wz>=ground.dimension-2||ground.material(wx,wz)!=1||ground.cells[ground.cell(wx,wz)].water||pastureKind[ground.cell(wx,wz)]!=1||!clearPlant(wx,wz))continue;
    const int px=int(std::lround((wx-wz)*24+(ground.dimension-1)*24+48-camera.x)),py=int(std::lround((wx+wz)*12+234-ground.height(wx,wz)/65536.0*(6*7.9289566e-05*65536)-camera.y));if(px<16||px>width-16||py<20||py>470)continue;
    double nearest=1e6;for(const auto& other:flock)nearest=std::min(nearest,std::hypot(double(px-other.px),double(py-other.py)));if(nearest<65)continue;
    const double score=nearest*(.55+flockUnit()*.9);if(score>best){best=score;chosen={wx,wz,px,py,int(flockRoll()&4095),{}};found=true;}if(attempt>=24&&found)break;
   }
   if(!found)break;chosen.seed=flockRoll()|1u;chosen.previousX=chosen.x;chosen.previousZ=chosen.z;chosen.direction=int(flockRoll()%8);chosen.timer=int(flockRoll()%181);chosen.clock.start(4,sheep.programs[4]);for(unsigned phase=flockRoll()%61;phase;--phase)chosen.clock.step(sheep.programs[4]);flock.push_back(chosen);
  }
  #if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
  for(auto& grazer:flock)seedStartingActivity(grazer);
  #endif
  std::sort(flock.begin(),flock.end(),[](const auto& a,const auto& b){return a.py<b.py;});
  if(flock.empty())throw std::runtime_error("No original grass cells visible beside menu");
  painted=~Uint64(0);
  SDL_Log("Menu pasture: actual hilly Training2 grass/water camera=%d,%d canvas=%dx480 original grazing401b sheep=%zu",int(camera.x),int(camera.y),width,flock.size());
 }
 uint32_t random(Grazer& g){g.seed^=g.seed<<13;g.seed^=g.seed>>17;g.seed^=g.seed<<5;return g.seed;}
 void seedStartingActivity(Grazer& g){
  const unsigned activity=random(g)%3;
  if(activity){g.timer=0;step(g);if(activity==2)for(int n=0;n<128&&g.mode==2;++n)step(g);}
  const auto& animation=sheep.programs[g.clock.program];unsigned cycle=0;for(const auto& frame:animation.frames)cycle+=unsigned(std::max(1,frame[1]&63));
  for(unsigned phase=random(g)%cycle;phase;--phase)g.clock.step(animation);
 }
 void program(Grazer& g,int index){if(!g.clock.selected(index))g.clock.start(index,sheep.programs[index]);}
 bool openGrass(double x,double z,const Grazer* self=nullptr)const{
  if(x<2||z<2||x>=ground.dimension-2||z>=ground.dimension-2||ground.material(x,z)!=1||ground.cells[ground.cell(x,z)].water||pastureKind[ground.cell(x,z)]!=1||!clearPlant(x,z))return false;
  for(const auto& other:flock)if(&other!=self&&std::hypot(x-other.x,z-other.z)<.7)return false;return true;
 }
 int bearing(double dx,double dz)const{const int x=int(std::trunc(dx*65536)),z=int(std::trunc(dz*65536)),ax=std::abs(x),az=std::abs(z);int angle=ax>az?1024-terrainAlignmentAngle(az,ax,sheep.meshes.terrainAtan):terrainAlignmentAngle(ax,az,sheep.meshes.terrainAtan);if(x<0)return (z<0?angle+2048:-angle)&4095;return (z<0?2048-angle:angle)&4095;}
 void step(Grazer& g){
  if(g.burnTicks||g.hopY>0){stepBurned(g);return;}const int before=g.mode;
  g.previousX=g.x;g.previousZ=g.z;auto rng=[&](){return random(g);};
  const SheepNavigation::Queries queries{[&](int x,int z){return openGrass(x+.5,z+.5,&g);},[&](int x,int z){return ground.material(x/65536.0,z/65536.0);},[](int){return false;}};
  if(g.mode==8){if(g.timer)--g.timer;else{g.goal=SheepNavigation::initialize(int32_t(g.x*65536),int32_t(g.z*65536),ground.dimension,g.direction,0,queries,rng);if(g.goal.valid()){g.direction=g.goal.direction;g.mode=2;g.timer=g.goal.timer;program(g,g.goal.animation-0x4017);}else g.timer=30;}}
  else if(g.mode==2){if(g.timer)--g.timer;else{const int target=bearing(g.goal.x/65536.0-g.x,g.goal.z/65536.0-g.z);if(SheepNavigation::angleDistance(target,g.yaw)>61){g.yaw=(g.yaw+SheepNavigation::turnStep(target,g.yaw,rng))&4095;program(g,0);}else{g.yaw=target;g.speed=6553+int(rng()%3278);g.mode=1;g.timer=80;program(g,0);}}}
  else{const double dx=g.goal.x/65536.0-g.x,dz=g.goal.z/65536.0-g.z,d=std::hypot(dx,dz),speed=g.speed/65536.0;if(d<.15||!g.timer){g.mode=8;g.timer=50+int(rng()%26);program(g,4);}else{--g.timer;const double scale=std::min(speed,d)/d,nx=g.x+dx*scale,nz=g.z+dz*scale;if(openGrass(nx,nz,&g)){g.yaw=bearing(dx,dz);g.x=std::round(nx*65536)/65536;g.z=std::round(nz*65536)/65536;}else{g.mode=8;g.timer=10+int(rng()%20);program(g,4);}}}
  if(before!=8&&g.mode==8)grazeSound(g);
  g.clock.step(sheep.programs[g.clock.program]);
 }
 void paint(Uint64 now){
  if(!clock)clock=now;const auto steps=std::min<Uint64>(20,(now-clock)/49);
  if(steps){for(Uint64 n=0;n<steps;n++)stepBackground();clock=now-(now-clock)%49;}
  if(painted==now)return;
  struct RestoreWidth {int previous=W;~RestoreWidth(){W=previous;}} restore;
  W=width;pixels=dressedTerrain;
  for(const auto& water:waters)if(water.type==1)waterFrame(water,world.palette,int(camera.x),int(camera.y),int(now/49),pixels.data(),width*4);
  const double alpha=std::clamp(double(now-clock)/49.0,0.0,1.0);
  std::vector<size_t> order(flock.size());for(size_t i=0;i<order.size();i++)order[i]=i;std::sort(order.begin(),order.end(),[&](size_t a,size_t b){return flock[a].x+flock[a].z<flock[b].x+flock[b].z;});
  bool tankDrawn=false;size_t nextPlant=0;
  auto sceneryThrough=[&](double depth){while(nextPlant<plants.size()&&plants[nextPlant].x+plants[nextPlant].z<=depth){if(cameoActive&&!tankDrawn&&cameoX+cameoZ<=plants[nextPlant].x+plants[nextPlant].z){renderCameo(alpha);tankDrawn=true;}renderPlant(plants[nextPlant++]);}if(cameoActive&&!tankDrawn&&cameoX+cameoZ<=depth){renderCameo(alpha);tankDrawn=true;}};
  for(size_t index:order){const auto& grazer=flock[index];const double x=grazer.previousX+(grazer.x-grazer.previousX)*alpha,z=grazer.previousZ+(grazer.z-grazer.previousZ)*alpha;const int yaw=((grazer.yaw+32)&4095)&~63;
   sceneryThrough(x+z);
   const double height=ground.height(x,z)/65536.0+grazer.previousHopY+(grazer.hopY-grazer.previousHopY)*alpha;const int px=int(std::lround((x-z)*24+(ground.dimension-1)*24+48-camera.x)),py=int(std::lround((x+z)*12+234-height*(6*7.9289566e-05*65536)-camera.y));const int margin=(width-640)/2;
   if(px < -128||px>width+128||py < -128||py>608||(px>margin+128&&px<width-margin-128))continue;
   const int mesh=sheep.frames[grazer.clock.program][grazer.clock.frame];const auto key=std::make_pair(mesh,yaw);
   auto found=images.find(key);if(found==images.end())found=images.emplace(key,rasterNativePartMesh(sheep.meshes,sharedNativeMeshShading(),sheep.meshes.parts[mesh],partRotation(0,yaw,0))).first;
   const auto& model=sheep.meshes.parts[mesh];std::array<int,6> bounds{};
   for(int axis=0;axis<3;axis++){double low=1e9,high=-1e9;for(const auto& v:model.vertices){const double value=axis==0?v.x:axis==1?v.y:v.z;low=std::min(low,value);high=std::max(high,value);}bounds[axis*2]=int(low*65536);bounds[axis*2+1]=int(high*65536);}
   const ContactVector position{x,ground.height(x,z)/65536.0,z};
   objectGroundShadowFrame(ground,model.model,bounds,position,yaw,world.palette,int(camera.x),int(camera.y),pixels.data(),width*4);
   Scenery scene;scene.sprites.push_back(found->second.sprite);scene.instances.push_back({px+found->second.x,py+found->second.y,0});
   sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);renderBurning(grazer,x,z,grazer.previousHopY+(grazer.hopY-grazer.previousHopY)*alpha);
  }
  sceneryThrough(std::numeric_limits<double>::infinity());if(!tankDrawn)renderCameo(alpha);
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
void MenuPastureBackdrop::suspend(){if(state)state->configureAudio(0);}
void MenuPastureBackdrop::draw(SDL_Renderer* renderer,int fxVolume){
 int w=0,h=0;if(unavailable||!SDL_GetRenderOutputSize(renderer,&w,&h)||h<=0||w*3<=h*4)return;
 try{if(!state)state=std::make_unique<State>();state->configureAudio((SDL_GetWindowFlags(SDL_GetRenderWindow(renderer))&SDL_WINDOW_INPUT_FOCUS)?fxVolume:0);state->draw(renderer,std::clamp(int(std::lround(w*480.0/h)),641,1600));}
 catch(const std::exception& error){unavailable=true;state.reset();SDL_Log("Optional menu pasture unavailable; menu continues: %s",error.what());}
}
