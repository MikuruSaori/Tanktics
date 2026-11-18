#pragma once
#include <SDL3/SDL.h>
#include <set>
#include <cmath>
#include <algorithm>
#include <functional>
// Coordinates are logical screen pixels at a480px height, independent of DPI.
struct MobileTouchGesture {
 enum Kind{Motion,Command,Magnet};struct Action{Kind kind;double x=0,y=0;};
 std::function<void(Action)> emit;
 std::set<SDL_FingerID> fingers;SDL_FingerID primary=-1;
 bool dragged=false,multiple=false,coasting=false;double startX=0,startY=0,x=0,y=0,down=0,last=0,clock=0,released=0,vx=0,vy=0;
 void reset(){fingers.clear();primary=-1;dragged=multiple=coasting=false;vx=vy=0;}
 void stopGlide(){coasting=false;vx=vy=0;}
 bool anchoring(double now)const{return coasting||(primary!=-1&&dragged);}
 void input(Uint32 type,SDL_FingerID id,double px,double py,double now){
  if(!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(now))return;
  if(type==SDL_EVENT_FINGER_DOWN){
   stopGlide();
   if(fingers.empty()){primary=id;startX=x=px;startY=y=py;down=last=clock=now;dragged=multiple=false;}
   else if(fingers.size()==1&&primary!=-1){multiple=true;}
   fingers.insert(id);return;
  }
  if(!fingers.count(id))return;
  if(type==SDL_EVENT_FINGER_MOTION&&id==primary){
   const double dx=px-x,dy=py-y,dt=std::clamp(now-last,1.0/240,.10);
   const bool starting=!dragged&&std::hypot(px-startX,py-startY)>=6;
   dragged|=starting;
   if(dragged){if(emit)emit({Motion,starting?px-startX:dx,starting?py-startY:dy});const double weight=1-std::exp(-dt/.025);vx+=(std::clamp(dx/dt,-1200.,1200.)-vx)*weight;vy+=(std::clamp(dy/dt,-1200.,1200.)-vy)*weight;}
   x=px;y=py;last=clock=now;return;
  }
  if(type==SDL_EVENT_FINGER_UP||type==SDL_EVENT_FINGER_CANCELED){
   if(id==primary){
    const bool normal=type==SDL_EVENT_FINGER_UP;
    if(normal&&!multiple&&!dragged&&now-down<=.30&&std::hypot(px-startX,py-startY)<6){if(emit)emit({Command,px,py});}
    coasting=normal&&!multiple&&dragged&&now-last<.085&&std::hypot(vx,vy)>=60;
    primary=-1;released=clock=now;if(!coasting)vx=vy=0;
   }
   fingers.erase(id);
  }
 }
 void advance(double now){
  if(!coasting||now<=clock)return;
  const double dt=std::min(.05,now-clock);if(dt<.004)return;clock=now;
  if(now-released>.70||std::hypot(vx,vy)<12){stopGlide();return;}
  const double decay=std::exp(-dt/.18),dx=vx*.18*(1-decay),dy=vy*.18*(1-decay);vx*=decay;vy*=decay;x+=dx;y+=dy;if(emit)emit({Motion,dx,dy});
 }
};
