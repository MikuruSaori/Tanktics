#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>

namespace tanktics {
#ifndef __ANDROID__
// Session-only desktop diagnostic; never stored in gameplay preferences.
struct DesktopLiveFps {
 bool visible=false;std::array<uint64_t,240> frames{};int count=0;uint64_t refreshed=0;double fps=0;SDL_Renderer* owner=nullptr;
 void reset(){count=0;refreshed=0;fps=0;owner=nullptr;}
 void presented(SDL_Renderer* renderer,uint64_t now){
  if(owner!=renderer||(count&&(now<=frames[count-1]||now-frames[count-1]>=2000000000ull))){reset();owner=renderer;}
  int keep=0;for(int i=0;i<count;i++)if(now-frames[i]<=1000000000ull)frames[keep++]=frames[i];count=keep;
  if(count==int(frames.size())){std::move(frames.begin()+1,frames.end(),frames.begin());--count;}frames[count++]=now;
  if(count>1&&(!refreshed||now-refreshed>=250000000ull)){fps=(count-1)*1000000000.0/double(now-frames[0]);refreshed=now;}
 }
 bool key(const SDL_Event& event,SDL_Window* window){
  if(event.type!=SDL_EVENT_KEY_DOWN||event.key.key!=SDLK_M||!(event.key.mod&SDL_KMOD_SHIFT)||(event.key.mod&(SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI))||!window||event.key.windowID!=SDL_GetWindowID(window)||SDL_TextInputActive(window))return false;
  if(!event.key.repeat){visible=!visible;reset();}return true;
 }
 void draw(SDL_Renderer* r)const{
  int lw=0,lh=0;SDL_RendererLogicalPresentation mode;float sx=1,sy=1;SDL_Rect viewport{},clip{};SDL_BlendMode blend;float red=0,green=0,blue=0,alpha=0;
  SDL_GetRenderLogicalPresentation(r,&lw,&lh,&mode);SDL_GetRenderScale(r,&sx,&sy);SDL_GetRenderViewport(r,&viewport);SDL_GetRenderClipRect(r,&clip);const bool custom=SDL_RenderViewportSet(r),clipped=SDL_RenderClipEnabled(r);SDL_GetRenderDrawBlendMode(r,&blend);SDL_GetRenderDrawColorFloat(r,&red,&green,&blue,&alpha);
  SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);SDL_SetRenderViewport(r,nullptr);SDL_SetRenderClipRect(r,nullptr);SDL_SetRenderScale(r,1,1);int width=0,height=0;SDL_GetRenderOutputSize(r,&width,&height);
  const float scale=std::max(1.f,height/480.f*1.5f),margin=8*scale;char label[32];if(count>1)SDL_snprintf(label,sizeof(label),"%.1f FPS",fps);else SDL_strlcpy(label,"-- FPS",sizeof(label));const float tw=SDL_strlen(label)*8*scale;
  SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(r,0,0,0,190);const SDL_FRect panel{width-margin-tw-8*scale,margin,tw+8*scale,16*scale};SDL_RenderFillRect(r,&panel);SDL_SetRenderScale(r,scale,scale);SDL_SetRenderDrawColor(r,252,240,0,255);SDL_RenderDebugText(r,(panel.x+4*scale)/scale,(panel.y+4*scale)/scale,label);
  SDL_SetRenderLogicalPresentation(r,lw,lh,mode);SDL_SetRenderViewport(r,custom?&viewport:nullptr);SDL_SetRenderClipRect(r,clipped?&clip:nullptr);SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColorFloat(r,red,green,blue,alpha);
 }
};
inline DesktopLiveFps& desktopLiveFps(){static DesktopLiveFps value;return value;}
inline bool desktopFpsKey(const SDL_Event& event,SDL_Window* window){return desktopLiveFps().key(event,window);}
#else
inline bool desktopFpsKey(const SDL_Event&,SDL_Window*){return false;}
#endif
// Limit submission starts, including rendering and any previous driver wait.
// A driver accepting VSync does not guarantee the requested refresh divisor.
struct PresentationCap60 {
 static constexpr uint64_t period = 16666667;
 uint64_t previous = 0;
 bool known = false;
 uint64_t readyAt(uint64_t now) const {
  if (!known || now < previous || previous > std::numeric_limits<uint64_t>::max() - period) return now;
  return std::max(now, previous + period);
 }
 void submitted(uint64_t now) { previous = now; known = true; }
};
inline PresentationCap60& presentationCap60() {
 static thread_local PresentationCap60 cap;
 return cap;
}
inline uint64_t& lastPresentationWaitNs() { static thread_local uint64_t elapsed = 0; return elapsed; }
inline void waitForPresentation60() {
 const auto now = SDL_GetTicksNS(), target = presentationCap60().readyAt(now);
 if (target > now) SDL_DelayPrecise(target - now);
 lastPresentationWaitNs() = SDL_GetTicksNS() - now;
}
inline bool present60(SDL_Renderer* renderer) {
#ifndef __ANDROID__
 auto& fps=desktopLiveFps();if(fps.visible)fps.draw(renderer);
#endif
 waitForPresentation60();
 presentationCap60().submitted(SDL_GetTicksNS());
 const bool ok=SDL_RenderPresent(renderer);
#ifndef __ANDROID__
 if(ok&&fps.visible)fps.presented(renderer,SDL_GetTicksNS());else if(!fps.visible)fps.reset();
#endif
 return ok;
}
}
