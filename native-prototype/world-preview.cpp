#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int W=640,H=480;
struct World {int w=0,h=0,startX=0,startY=0;std::vector<uint32_t> rgb;};
uint32_t le32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
World decode(const std::vector<uint8_t>& b){
 if(b.size()<784||std::memcmp(b.data(),"TNKW",4))throw std::runtime_error("Invalid terrain header");
 const uint32_t version=le32(b.data()+4);if(version!=1&&version!=2)throw std::runtime_error("Unsupported terrain version; rebuild world assets");
 const size_t paletteOffset=version==2?24:16,pixelOffset=paletteOffset+768;
 const uint32_t w=le32(b.data()+8),h=le32(b.data()+12);
 if(w<W||h<H||w>8192||h>8192||b.size()!=pixelOffset+size_t(w)*h)throw std::runtime_error("Invalid terrain dimensions or length");
 World v;v.w=int(w);v.h=int(h);v.rgb.resize(size_t(w)*h);
 const uint32_t startX=version==2?le32(b.data()+16):(w-W)/2,startY=version==2?le32(b.data()+20):(h-H)/2;
 if(startX>w-W||startY>h-H)throw std::runtime_error("Invalid starting camera position");
 v.startX=int(startX);v.startY=int(startY);
 for(size_t i=0;i<v.rgb.size();i++){const size_t p=paletteOffset+size_t(b[pixelOffset+i])*3;v.rgb[i]=0xff000000u|(uint32_t(b[p])<<16)|(uint32_t(b[p+1])<<8)|b[p+2];}
 return v;
}
World load(){const char* base=SDL_GetBasePath();if(!base)throw std::runtime_error(SDL_GetError());std::ifstream f(std::string(base)+"world-assets/training1.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing world-assets/training1.bin; run build-world.ps1");return decode(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
struct Camera {
 double x=0,y=0;
 void reset(const World& w){x=w.startX;y=w.startY;}
 void move(const World& w,double dx,double dy){x=std::clamp(x+dx,0.0,double(w.w-W));y=std::clamp(y+dy,0.0,double(w.h-H));}
};
void frame(const World& world,const Camera& camera,void* pixels,int pitch){
 const int x=int(camera.x),y=int(camera.y);
 for(int row=0;row<H;row++)std::memcpy(static_cast<uint8_t*>(pixels)+size_t(row)*pitch,world.rgb.data()+size_t(y+row)*world.w+x,W*4);
}
void require(bool value,const char* text){if(!value)throw std::runtime_error(text);}
void tests(const World& world){
 int checks=0;auto check=[&](bool v,const char* msg){require(v,msg);checks++;};
 check(world.w==3120&&world.h==1794,"First Training map dimensions");
 Camera c;c.reset(world);c.move(world,-1e9,-1e9);check(c.x==0&&c.y==0,"Camera lower bounds");
 c.move(world,1e9,1e9);check(c.x==world.w-W&&c.y==world.h-H,"Camera upper bounds");
 const int pitch=W*4+32;std::vector<uint8_t> output(size_t(pitch)*H,0xa7);
 for(const auto& pos:std::vector<std::pair<int,int>>{{0,0},{world.w-W,world.h-H},{1240,657}}){
  c.x=pos.first;c.y=pos.second;frame(world,c,output.data(),pitch);
  bool exact=true,padding=true;for(int y=0;y<H;y++){exact&=std::memcmp(output.data()+size_t(y)*pitch,world.rgb.data()+size_t(y+pos.second)*world.w+pos.first,W*4)==0;for(int j=W*4;j<pitch;j++)padding&=output[size_t(y)*pitch+j]==0xa7;}
  check(exact,"Viewport source pixels");check(padding,"Streaming texture pitch padding");
 }
 c.x=500;c.y=500;c.move(world,1,2);check(c.x==501&&c.y==502,"Camera movement");
 c.reset(world);check(c.x==world.startX&&c.y==world.startY,"Camera reset to original setup framing");
 check(world.startX==1308&&world.startY==657,"Recovered high-resolution Training setup");
 // Validate new camera metadata and legacy-cache decoding independently of game art.
 std::vector<uint8_t> fixture(24+768+size_t(W)*H,0);std::memcpy(fixture.data(),"TNKW",4);
 auto set32=[&](size_t p,uint32_t v){for(int i=0;i<4;i++)fixture[p+i]=uint8_t(v>>(8*i));};
 set32(4,2);set32(8,W);set32(12,H);fixture[24]=0x12;fixture[25]=0x34;fixture[26]=0x56;
 auto sample=decode(fixture);check(sample.startX==0&&sample.startY==0&&sample.rgb.front()==0xff123456&&sample.rgb.back()==0xff123456,"Version 2 metadata and palette offsets");
 const auto version2=fixture;fixture.erase(fixture.begin()+16,fixture.begin()+24);set32(4,1);sample=decode(fixture);check(sample.startX==0&&sample.startY==0&&sample.rgb.front()==0xff123456,"Legacy version 1 cache");
 for(int mode=0;mode<3;mode++){fixture=version2;if(mode==0)set32(4,3);if(mode==1)set32(16,1);if(mode==2)fixture.pop_back();bool rejected=false;try{decode(fixture);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject invalid camera/cache metadata");}
 for(const auto& input:std::vector<std::vector<uint8_t>>{{},{'T','N','K','W'},std::vector<uint8_t>(784)}){bool rejected=false;try{decode(input);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject malformed asset");}
 std::cout<<checks<<" native world-preview checks passed\n";
}
}
int main(int argc,char** argv){
 bool automated=argc>1;SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;SDL_Texture* texture=nullptr;
 try{
  if(!automated){const std::string log=std::string(SDL_GetBasePath())+"../tanktics-world.log";std::freopen(log.c_str(),"w",stdout);std::freopen(log.c_str(),"a",stderr);}
  World world=load();Camera camera;camera.reset(world);
  if(argc==2&&std::strcmp(argv[1],"--self-test")==0){tests(world);return 0;}
  const bool smoke=argc==2&&std::strcmp(argv[1],"--smoke")==0;
  const bool capture=argc==3&&std::strcmp(argv[1],"--capture")==0;
  if(automated&&!smoke&&!capture)throw std::runtime_error("Usage: tanktics-world [--self-test | --smoke | --capture FILE.bmp]");
  require(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());
  int width=1280,height=960;SDL_Rect usable{};if(SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(),&usable)){const double scale=std::min({2.0,(usable.w-64)/double(W),(usable.h-64)/double(H)});width=std::max(W,int(W*scale));height=std::max(H,int(H*scale));}
  if(capture){width=W;height=H;}
  window=SDL_CreateWindow("Tanktics - Training 1 terrain preview",width,height,SDL_WINDOW_RESIZABLE|((smoke||capture)?SDL_WINDOW_HIDDEN:0));require(window,SDL_GetError());
  require(SDL_GetWindowSize(window,&width,&height),SDL_GetError());
  renderer=SDL_CreateRenderer(window,nullptr);require(renderer,SDL_GetError());
  require(SDL_SetRenderLogicalPresentation(renderer,W,H,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());
  texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);require(texture,SDL_GetError());
  require(SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST),SDL_GetError());
  bool running=true;Uint64 previous=SDL_GetTicks();int frames=0;
  while(running){
   SDL_Event event;while(SDL_PollEvent(&event)){if(event.type==SDL_EVENT_QUIT)running=false;if(event.type==SDL_EVENT_KEY_DOWN){if(event.key.key==SDLK_ESCAPE)running=false;if(event.key.key==SDLK_HOME)camera.reset(world);}}
   const Uint64 now=SDL_GetTicks();const double dt=std::min((now-previous)/1000.0,0.1);previous=now;
   if(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS){const bool* keys=SDL_GetKeyboardState(nullptr);const int dx=int(keys[SDL_SCANCODE_D]||keys[SDL_SCANCODE_RIGHT])-int(keys[SDL_SCANCODE_A]||keys[SDL_SCANCODE_LEFT]);const int dy=int(keys[SDL_SCANCODE_S]||keys[SDL_SCANCODE_DOWN])-int(keys[SDL_SCANCODE_W]||keys[SDL_SCANCODE_UP]);camera.move(world,dx*240*dt,dy*240*dt);}
   void* pixels=nullptr;int pitch=0;require(SDL_LockTexture(texture,nullptr,&pixels,&pitch),SDL_GetError());frame(world,camera,pixels,pitch);SDL_UnlockTexture(texture);
   require(SDL_SetRenderDrawColor(renderer,0,0,0,255),SDL_GetError());require(SDL_RenderClear(renderer),SDL_GetError());require(SDL_RenderTexture(renderer,texture,nullptr,nullptr),SDL_GetError());
   if(!capture){SDL_FRect strip{0,0,640,30};SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderFillRect(renderer,&strip);SDL_SetRenderDrawColor(renderer,255,255,255,255);SDL_RenderDebugText(renderer,8,4,"Training 1 terrain - water and objects pending");SDL_RenderDebugText(renderer,8,16,"WASD / arrows: pan   Home: starting view   Esc: close");}
   if(capture){SDL_Surface* surface=SDL_RenderReadPixels(renderer,nullptr);require(surface,SDL_GetError());const bool saved=SDL_SaveBMP(surface,argv[2]);SDL_DestroySurface(surface);require(saved,SDL_GetError());running=false;}
   require(SDL_RenderPresent(renderer),SDL_GetError());frames++;
   if(smoke&&frames==3){std::cout<<"World window/streaming-texture smoke passed; "<<width<<" x "<<height<<"\n";running=false;}
   if(!automated)SDL_Delay(8);
  }
  SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';if(!automated)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Tanktics terrain preview",e.what(),window);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return 1;}
}
