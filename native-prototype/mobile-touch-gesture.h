#pragma once
#include <SDL3/SDL.h>
#include <set>
#include <cmath>
#include <algorithm>
#include <functional>
// Coordinates are logical screen pixels at a480px height, independent of DPI.
struct MobileTouchGesture {
 static constexpr double dragThreshold=4;
 static constexpr double holdSeconds=.30;
 enum Kind{Motion,Command,Magnet,MultiClick};struct Action{Kind kind;double x=0,y=0;};
 std::function<void(Action)> emit;
 std::set<SDL_FingerID> fingers;SDL_FingerID primary=-1;
 bool dragged=false,multiple=false,held=false;double startX=0,startY=0,x=0,y=0,down=0;
 void reset(){fingers.clear();primary=-1;dragged=multiple=held=false;}
 bool holdEligible()const{return primary!=-1&&!dragged&&!multiple&&fingers.size()==1;}
 void advance(double now){if(holdEligible()&&!held&&now-down>=holdSeconds){held=true;if(emit)emit({MultiClick,x,y});}}
 bool anchoring(double now)const{return primary!=-1&&dragged;}
 void input(Uint32 type,SDL_FingerID id,double px,double py,double now){
  if(!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(now))return;
  if(type==SDL_EVENT_FINGER_DOWN){
   if(fingers.empty()){primary=id;startX=x=px;startY=y=py;down=now;dragged=multiple=held=false;}
   else if(fingers.size()==1&&primary!=-1){multiple=true;}
   fingers.insert(id);return;
  }
  if(!fingers.count(id))return;
  if(type==SDL_EVENT_FINGER_MOTION&&id==primary){
   const double dx=px-x,dy=py-y;
   const bool starting=!dragged&&std::hypot(px-startX,py-startY)>=dragThreshold;
   dragged|=starting;
   if(dragged){if(emit)emit({Motion,starting?px-startX:dx,starting?py-startY:dy});}
   x=px;y=py;return;
  }
  if(type==SDL_EVENT_FINGER_UP||type==SDL_EVENT_FINGER_CANCELED){
   if(id==primary){
    const bool normal=type==SDL_EVENT_FINGER_UP;
    if(normal&&!multiple&&!dragged&&std::hypot(px-startX,py-startY)<dragThreshold){advance(now);if(!held&&emit)emit({Command,px,py});}
    primary=-1;
   }
   fingers.erase(id);
  }
 }
};
