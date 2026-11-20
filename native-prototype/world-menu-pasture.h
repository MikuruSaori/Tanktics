#pragma once
#include <map>
// Included after the normal world implementation. This is an intentional menu
// modernization: original terrain, grazing program401b, model raster and shadows.
// It does not construct a mission, alter saves, or run a second gameplay system.
struct MenuPastureBackdrop::State {
 World world=load("training1");
 ContactWorld ground=loadContact();
 SheepAnimations sheep=decodeSheepAnimations(levelBytes("shared","-sheep-animations.bin"));
 struct Grazer {double x,z;int px,py,yaw;ModelAnimationClock clock;};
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
  int best=-1;
  for(int y=0;y+480<=world.h;y+=48)for(int x=0;x+width<=world.w;x+=48){
   int score=0;for(int yy=12;yy<480;yy+=24)for(int xx=12;xx<width;xx+=24)score+=green(x+xx,y+yy);
   if(score>best){best=score;camera.x=x;camera.y=y;}
  }
  if(best<0)throw std::runtime_error("Menu pasture does not fit original terrain");
  const int margin=(width-640)/2;
  // Scatter on actual grass contact cells with the original isometric projection.
  // Stable spacing keeps the flock out of the menu and prevents overlapping bodies.
  for(int pass=0;pass<2;pass++)for(int x=0;x<ground.dimension;x++)for(int z=0;z<ground.dimension;z++){
   if(std::count_if(flock.begin(),flock.end(),[&](const auto& s){return (s.px<width/2)==(pass==0);})>=16)break;
   const double wx=x+.5,wz=z+.5;if(ground.material(wx,wz)!=1)continue;
   const int px=int(std::lround((wx-wz)*24+(ground.dimension-1)*24+48-camera.x));
   const int py=int(std::lround((wx+wz)*12+234-ground.height(wx,wz)/65536.0*(6*7.9289566e-05*65536)-camera.y));
   if(py<30||py>462||px<24||px>width-24||((px>=margin-20)&&(px<=width-margin+20)))continue;
   if((px<width/2)!=(pass==0))continue;
   bool close=false;for(const auto& other:flock)if(std::hypot(double(px-other.px),double(py-other.py))<48)close=true;
   if(close)continue;Grazer grazer{wx,wz,px,py,int((x*3+z*5)%8)*512,{}};
   grazer.clock.start(4,sheep.programs[4]);for(size_t phase=0;phase<flock.size()%7;phase++)grazer.clock.step(sheep.programs[4]);flock.push_back(grazer);
   if(std::count_if(flock.begin(),flock.end(),[&](const auto& s){return (s.px<width/2)==(pass==0);})>=16)break;
  }
  std::sort(flock.begin(),flock.end(),[](const auto& a,const auto& b){return a.py<b.py;});
  if(flock.empty())throw std::runtime_error("No original grass cells visible beside menu");
  painted=~Uint64(0);
  SDL_Log("Menu pasture: actual Training1 terrain camera=%d,%d canvas=%dx480 original grazing401b sheep=%zu",int(camera.x),int(camera.y),width,flock.size());
 }
 void paint(Uint64 now){
  if(!clock)clock=now;const auto steps=std::min<Uint64>(20,(now-clock)/49);
  if(steps){for(auto& grazer:flock)for(Uint64 n=0;n<steps;n++)grazer.clock.step(sheep.programs[4]);clock=now-(now-clock)%49;}
  if(painted==clock)return;
  struct RestoreWidth {int previous=W;~RestoreWidth(){W=previous;}} restore;
  W=width;frame(world,camera,pixels.data(),width*4,nullptr,false);
  for(const auto& grazer:flock){
   const int mesh=sheep.frames[4][grazer.clock.frame];const auto key=std::make_pair(mesh,grazer.yaw);
   auto found=images.find(key);if(found==images.end())found=images.emplace(key,rasterPartMesh(sheep.meshes,mesh,0,grazer.yaw,0)).first;
   const auto& model=sheep.meshes.parts[mesh];std::array<int,6> bounds{};
   for(int axis=0;axis<3;axis++){double low=1e9,high=-1e9;for(const auto& v:model.vertices){const double value=axis==0?v.x:axis==1?v.y:v.z;low=std::min(low,value);high=std::max(high,value);}bounds[axis*2]=int(low*65536);bounds[axis*2+1]=int(high*65536);}
   const ContactVector position{grazer.x,ground.height(grazer.x,grazer.z)/65536.0,grazer.z};
   objectGroundShadowFrame(ground,model.model,bounds,position,grazer.yaw,world.palette,int(camera.x),int(camera.y),pixels.data(),width*4);
   Scenery scene;scene.sprites.push_back(found->second.sprite);scene.instances.push_back({grazer.px+found->second.x,grazer.py+found->second.y,0});
   sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);
  }
  if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),width*4))throw std::runtime_error(SDL_GetError());painted=clock;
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
