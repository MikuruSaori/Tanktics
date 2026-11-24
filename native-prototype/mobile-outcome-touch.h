#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <vector>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include "menu-button-art.h"
#include "platform-mobile.h"
struct MobileOutcomeTouch {
 enum Result{None,Prompt,Retry,Leave};SDL_Rect viewport{0,0,640,480};int buttonHeight=42,hover=-1,pressed=-1;bool dismissHeld=false,touchHeld=false;SDL_FingerID finger=0;
 SDL_FRect button(int i)const{return {float(viewport.x+viewport.w/2-152+i*164),float(viewport.y+viewport.h/2+12),140,float(buttonHeight)};}
 Result handle(const SDL_Event& source,bool audioFinished,bool prompt,bool won,SDL_Renderer* renderer=nullptr){
  if(source.type==SDL_EVENT_WINDOW_FOCUS_LOST||source.type==SDL_EVENT_FINGER_CANCELED){pressed=hover=-1;dismissHeld=touchHeld=false;return None;}if(!audioFinished){pressed=hover=-1;dismissHeld=touchHeld=false;return None;}
  const bool touch=source.type==SDL_EVENT_FINGER_DOWN||source.type==SDL_EVENT_FINGER_UP||source.type==SDL_EVENT_FINGER_MOTION;
  if(!touch&&source.type!=SDL_EVENT_MOUSE_MOTION&&source.type!=SDL_EVENT_MOUSE_BUTTON_DOWN&&source.type!=SDL_EVENT_MOUSE_BUTTON_UP)return None;
  if(!touch&&((source.type!=SDL_EVENT_MOUSE_MOTION&&source.button.button!=SDL_BUTTON_LEFT)||(source.type==SDL_EVENT_MOUSE_MOTION?source.motion.which:source.button.which)==SDL_TOUCH_MOUSEID))return None;
  auto event=source;if(renderer&&!SDL_ConvertEventToRenderCoordinates(renderer,&event))return None;
  const bool down=touch?event.type==SDL_EVENT_FINGER_DOWN:event.type==SDL_EVENT_MOUSE_BUTTON_DOWN,up=touch?event.type==SDL_EVENT_FINGER_UP:event.type==SDL_EVENT_MOUSE_BUTTON_UP;
  if(touch){if(down){if(touchHeld)return None;touchHeld=true;finger=event.tfinger.fingerID;}else if(!touchHeld||finger!=event.tfinger.fingerID)return None;if(up)touchHeld=false;}
  const float x=touch?(renderer?event.tfinger.x:viewport.x+event.tfinger.x*viewport.w):event.type==SDL_EVENT_MOUSE_MOTION?event.motion.x:event.button.x,y=touch?(renderer?event.tfinger.y:viewport.y+event.tfinger.y*viewport.h):event.type==SDL_EVENT_MOUSE_MOTION?event.motion.y:event.button.y;if(x<0||y<0){if(up){pressed=-1;dismissHeld=false;}return None;}
  if(won||!prompt){if(down)dismissHeld=true;if(up){const bool fresh=dismissHeld;dismissHeld=false;return fresh?(won?Leave:Prompt):None;}return None;}
  hover=-1;for(int i=0;i<2;i++){const auto b=button(i);if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)hover=i;}if(down)pressed=hover;if(up){const int before=pressed;pressed=-1;dismissHeld=false;if(before>=0&&before==hover){tankticsMobileHaptic();return before?Leave:Retry;}}return None;
 }
 template<class Font>void draw(const Font& font,const std::vector<uint32_t>& worldPalette,void* target,int pitch,int width,int height)const{
  struct Art{std::array<std::vector<uint8_t>,3> frames;std::vector<uint8_t> palette;Art(){const auto root=std::filesystem::path(SDL_GetBasePath())/"../assets";auto read=[](const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});};palette=read(root/"palette.rgb");if(palette.size()!=768){palette.clear();return;}for(int i=0;i<3;i++){frames[i]=read(root/"screen-21"/("widget_302_"+std::to_string(i)+".idx"));if(frames[i].size()!=1600){palette.clear();return;}}std::vector<std::vector<uint8_t>> normalized(frames.begin(),frames.end());MenuButtonArt::normalizeX(normalized,palette,MenuButtonArt::nearest(palette,0,66,104));for(int i=0;i<3;i++)frames[i]=std::move(normalized[i]);}};static const Art art;
  auto put=[&](int x,int y,uint32_t color){if(x>=0&&y>=0&&x<width&&y<height)reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(y)*pitch)[x]=color;};int fontHeight=0;for(const auto& glyph:font.glyphs)fontHeight=std::max(fontHeight,glyph.height);
  for(int i=0;i<2;i++){const auto b=button(i);const int state=pressed==i&&hover==i?2:hover==i?1:0;if(!art.palette.empty()){const auto pixels=MenuButtonArt::stretch(art.frames[state],int(b.w),int(b.h));for(int y=0;y<int(b.h);y++)for(int x=0;x<int(b.w);x++){const auto index=pixels[size_t(y)*int(b.w)+x];if(index)put(int(b.x)+x,int(b.y)+y,0xff000000u|uint32_t(art.palette[index*3])<<16|uint32_t(art.palette[index*3+1])<<8|art.palette[index*3+2]);}}else for(int y=0;y<int(b.h);y++)for(int x=0;x<int(b.w);x++)put(int(b.x)+x,int(b.y)+y,x==0||y==0||x==int(b.w)-1||y==int(b.h)-1?0xffff0000u:0xff004268u);const std::string label=i?"NO":"YES";const int offset=state==2; font.text(label,int(b.x+b.w/2)-font.textWidth(label)/2+offset,int(b.y+(b.h-fontHeight)/2)+offset,worldPalette,target,pitch,width,height);}
 }
};
