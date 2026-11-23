#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>

// Approved UI modernization. Points stay in world-image coordinates so camera
// following and zoom never move the anchored corner to a different place.
struct GroupSelection {
 struct Point{double x=0,y=0;};
 struct Region{double left=0,top=0,right=0,bottom=0;bool contains(Point p)const{return p.x>=left&&p.x<=right&&p.y>=top&&p.y<=bottom;}};
 enum class Source{None,Keyboard,Controller,Touch};
 enum TouchAction{TouchBegin,TouchMove,TouchEnd,TouchCancel};
 Source source=Source::None;Point anchor{},endpoint{};bool desktopDragged=false;
 bool active()const{return source!=Source::None;}
 static Point groundPoint(double x,double z,int dimension,int32_t height){return {(x-z)*24+(dimension-1)*24+48,(x+z)*12+234-height/65536.0*(6*7.9289566e-05*65536)};}
 static bool finite(Point p){return std::isfinite(p.x)&&std::isfinite(p.y);}
 bool begin(Source device,Point p){if(active()||device==Source::None||!finite(p))return false;source=device;anchor=endpoint=p;desktopDragged=false;return true;}
 struct ButtonResult{bool consumed=false;std::optional<Region> selected;bool additiveClick=false;};
 // Desktop drag starts only on a fresh modified primary-button press. The
 // primary button owns completion; releasing the modifier cannot issue a click.
 ButtonResult desktopButton(Source device,bool down,bool modifier,Point p){
  if(device!=Source::Keyboard&&device!=Source::Controller)return {};
  if(active()){if(source!=device)return {};if(down)return {true,{}};const bool tap=!desktopDragged;const auto area=finish();return {true,tap?std::optional<Region>{}:area,tap};}
  if(down&&modifier&&begin(device,p))return {true,{}};
  return {};
 }
 void move(Point p){if(active()&&finite(p)){endpoint=p;if(std::max(std::abs(p.x-anchor.x),std::abs(p.y-anchor.y))>=4)desktopDragged=true;}}
 Region region()const{return {std::min(anchor.x,endpoint.x),std::min(anchor.y,endpoint.y),std::max(anchor.x,endpoint.x),std::max(anchor.y,endpoint.y)};}
 void cancel(){source=Source::None;desktopDragged=false;}
 std::optional<Region> finish(){if(!active())return {};const auto box=region();cancel();if(box.right-box.left<2||box.bottom-box.top<2)return {};return box;}
 template<class Project>void draw(SDL_Renderer* renderer,SDL_Rect clip,Project project)const{
  if(!active()||!renderer)return;const auto a=project(anchor),b=project(endpoint);if(!finite(a)||!finite(b))return;SDL_FRect box{float(std::min(a.x,b.x)),float(std::min(a.y,b.y)),float(std::abs(a.x-b.x)),float(std::abs(a.y-b.y))};
  SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(renderer,&blend);Uint8 r,g,blue,alpha;SDL_GetRenderDrawColor(renderer,&r,&g,&blue,&alpha);const bool clipped=SDL_RenderClipEnabled(renderer);SDL_Rect before;SDL_GetRenderClipRect(renderer,&before);if(clipped){SDL_Rect intersection;if(!SDL_GetRectIntersection(&before,&clip,&intersection))return;clip=intersection;}
  SDL_SetRenderClipRect(renderer,&clip);SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(renderer,40,235,100,32);SDL_RenderFillRect(renderer,&box);SDL_SetRenderDrawColor(renderer,70,255,130,230);SDL_RenderRect(renderer,&box);if(box.w>3&&box.h>3){box.x++;box.y++;box.w-=2;box.h-=2;SDL_RenderRect(renderer,&box);}SDL_SetRenderClipRect(renderer,clipped?&before:nullptr);SDL_SetRenderDrawBlendMode(renderer,blend);SDL_SetRenderDrawColor(renderer,r,g,blue,alpha);
 }
};

// The touch adapter owns gesture recognition; the normal world owns projection
// and selection. No synthetic Shift key or force-attack mode is left behind.
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
void tankticsMobileGroupSelection(const std::function<bool()>&,const std::function<void(int,double,double)>&);
#else
inline void tankticsMobileGroupSelection(const std::function<bool()>&,const std::function<void(int,double,double)>&){}
#endif
struct MobileGroupSelectionScope {
 MobileGroupSelectionScope(const std::function<bool()>& available,const std::function<void(int,double,double)>& event){tankticsMobileGroupSelection(available,event);}
 ~MobileGroupSelectionScope(){tankticsMobileGroupSelection({},{});}
 MobileGroupSelectionScope(const MobileGroupSelectionScope&)=delete;
};
