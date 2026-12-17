#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <algorithm>
#include <filesystem>
#include <cmath>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>
// User-approved reminder; no input is consumed or manufactured.
struct CutsceneSkipReminder {
 unsigned hits=0;Uint64 lastHit=0,until=0;bool shown=false;SDL_Texture* texture=nullptr;int width=0,height=0;
 ~CutsceneSkipReminder(){if(texture)SDL_DestroyTexture(texture);}
 void eligibility(bool cutscene){if(!cutscene)hits=0;}
 bool hit(Uint64 now,bool cutscene){eligibility(cutscene);if(shown||!cutscene)return false;hits=hits&&now>=lastHit&&now-lastHit<=1000?hits+1:1;lastHit=now;if(hits<4)return false;shown=true;until=now+4000;return true;}
 void observe(const SDL_Event& event,Uint64 now,bool cutscene){
  if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST){hits=0;return;}
  const bool click=event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT;
  const bool space=event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&event.key.key==SDLK_SPACE;
  if(click||space)hit(now,cutscene);else eligibility(cutscene);
 }
 bool visible(Uint64 now)const{return shown&&now<until;}
 static bool mobile(){
#ifdef __ANDROID__
  return true;
#else
  return false;
#endif
 }
 void prepare(SDL_Renderer* renderer,int textHeight){
  const auto root=std::filesystem::path(SDL_GetBasePath())/"../assets";
  const auto read=[&](const char* name,size_t size){std::ifstream file(root/name,std::ios::binary);std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),{});if(data.size()!=size)throw std::runtime_error("Missing original skip reminder font");return data;};
  const auto metadata=read("newhead-glyphs.bin",2048),letters=read("newhead-pixels.idx",97604),palette=read("palette.rgb",768);
  const auto u16=[&](size_t i){return unsigned(metadata[i])|(unsigned(metadata[i+1])<<8);};const auto u32=[&](size_t i){return u16(i)|(u16(i+2)<<16);};
  const std::string text=mobile()?"TAP PAUSE TO SKIP":"PRESS ENTER TO SKIP";int sourceWidth=0,sourceHeight=0;for(unsigned char c:text){const auto p=size_t(c)*8;const unsigned w=u16(p),h=u16(p+2),offset=u32(p+4);if(w>64||h>64||offset+size_t(w)*h>letters.size())throw std::runtime_error("Invalid original reminder glyph");sourceWidth+=w+1;sourceHeight=std::max(sourceHeight,int(h));}
  std::vector<uint8_t> source(size_t(sourceWidth)*sourceHeight);int left=0;for(unsigned char c:text){const auto p=size_t(c)*8;const int w=u16(p),h=u16(p+2);const unsigned offset=u32(p+4);for(int y=0;y<h;y++)std::copy_n(letters.data()+offset+y*w,w,source.data()+y*sourceWidth+left);left+=w+1;}
  height=textHeight;width=int(std::lround(double(sourceWidth)*height/sourceHeight));std::vector<uint32_t> rgba(size_t(width)*height);for(int y=0;y<height;y++)for(int x=0;x<width;x++){const auto c=source[size_t(y*sourceHeight/height)*sourceWidth+x*sourceWidth/width];if(c)rgba[size_t(y)*width+x]=0xff000000u|uint32_t(palette[c*3])<<16|uint32_t(palette[c*3+1])<<8|palette[c*3+2];}
  auto* surface=SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_ARGB8888,rgba.data(),width*4);if(!surface)throw std::runtime_error(SDL_GetError());texture=SDL_CreateTextureFromSurface(renderer,surface);SDL_DestroySurface(surface);if(!texture||!SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND)||!SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST))throw std::runtime_error(SDL_GetError());
 }
 void draw(SDL_Renderer* renderer,SDL_Rect play,int screenHeight,int textHeight){if(!texture)prepare(renderer,textHeight);if(play.w<=20)return;const float shownWidth=float(std::min(width,play.w-20));const SDL_FRect target{play.x+(play.w-shownWidth)/2.0f,float(screenHeight*2/3),shownWidth,height*shownWidth/width};if(!SDL_RenderTexture(renderer,texture,nullptr,&target))throw std::runtime_error(SDL_GetError());}
};
void cutsceneSkipReminderTests(){
 int checks=0;const auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};CutsceneSkipReminder reminder;for(Uint64 time:{100u,1000u,1900u})check(!reminder.hit(time,true),"Three separated hits do not show the reminder");check(reminder.hit(2800,true)&&reminder.visible(2800)&&reminder.visible(6799)&&!reminder.visible(6800),"Four hits at900ms gaps show the reminder for exactly four seconds");check(!reminder.hit(7000,true)&&!reminder.visible(7000),"Reminder cannot recur later in the same level");CutsceneSkipReminder reset;reset.hit(100,true);reset.hit(1100,true);check(!reset.hit(2101,true)&&reset.hits==1,"A gap above one second starts a new sequence");reset.hit(2200,false);check(!reset.hits&&!reset.shown,"Ordinary gameplay cannot arm the cutscene reminder");SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.key=SDLK_SPACE;event.key.repeat=true;reset.observe(event,2300,true);check(!reset.hits,"Held Space repeats do not count as fresh hits");event.key.repeat=false;reset.observe(event,2400,true);event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.button=SDL_BUTTON_LEFT;reset.observe(event,2500,true);reset.observe(event,2600,true);reset.observe(event,2700,true);check(reset.shown,"Fresh Space and primary clicks form one consecutive advance sequence");std::cout<<checks<<" cutscene reminder timing, once-per-level and input checks passed\n";
}
