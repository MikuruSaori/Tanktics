#pragma once
#include <SDL3/SDL.h>
#include <set>
#include <cmath>
#include <algorithm>
#include <functional>
// Coordinates are logical screen pixels at a480px height, independent of DPI.
struct MobileTouchGesture {
 static constexpr double dragThreshold=4;
 static constexpr double holdSeconds=.25;
 enum Kind{Motion,Command,Magnet,MultiClick,AttackPreview,AttackCommand,AttackCancel,BoxBegin,BoxMove,BoxEnd,BoxCancel};struct Action{Kind kind;double x=0,y=0;};
 std::function<void(Action)> emit;
 std::set<SDL_FingerID> fingers;SDL_FingerID primary=-1;
 bool dragged=false,multiple=false,held=false,attackCandidate=false;SDL_FingerID secondary=-1;double secondaryX=0,secondaryY=0;double startX=0,startY=0,x=0,y=0,down=0;
 bool boxSelection=false,boxGesture=false,boxing=false;
 void cancelBox(){if(boxing){boxing=false;if(emit)emit({BoxCancel});}}
 void reset(){cancelBox();cancelAttack();fingers.clear();primary=secondary=-1;dragged=multiple=held=attackCandidate=boxGesture=false;}
 void cancelAttack(){if(attackCandidate){attackCandidate=false;if(emit)emit({AttackCancel});}}
 void cancelChord(){cancelBox();cancelAttack();multiple=true;}
 bool holdEligible()const{return primary!=-1&&!dragged&&!multiple&&fingers.size()==1;}
 void advance(double now){if(holdEligible()&&!held&&now-down>=holdSeconds){held=true;if(boxSelection){boxGesture=boxing=true;if(emit)emit({BoxBegin,startX,startY});}else if(emit)emit({MultiClick,x,y});}}
 bool anchoring(double now)const{return primary!=-1&&dragged&&!boxGesture;}
 void input(Uint32 type,SDL_FingerID id,double px,double py,double now){
  if(!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(now))return;
  if(boxSelection&&(type==SDL_EVENT_FINGER_MOTION||type==SDL_EVENT_FINGER_UP||(type==SDL_EVENT_FINGER_DOWN&&!fingers.empty())))advance(now);
  if(type==SDL_EVENT_FINGER_DOWN){
   if(fingers.count(id))return;
   if(fingers.empty()){primary=id;secondary=-1;startX=x=px;startY=y=py;down=now;dragged=multiple=held=attackCandidate=boxGesture=boxing=false;}
   else if(fingers.size()==1&&primary!=-1&&secondary==-1){cancelBox();attackCandidate=!dragged&&!held&&!multiple;secondary=id;secondaryX=px;secondaryY=py;multiple=true;}
   else cancelChord();
   fingers.insert(id);if(attackCandidate&&id==secondary&&emit)emit({AttackPreview});return;
  }
  if(!fingers.count(id))return;
  if(id==secondary&&std::hypot(px-secondaryX,py-secondaryY)>=dragThreshold)cancelAttack();
  if(id==primary&&std::hypot(px-startX,py-startY)>=dragThreshold)cancelAttack();
  if(type==SDL_EVENT_FINGER_MOTION&&id==primary){
   const double dx=px-x,dy=py-y;
   const bool starting=!dragged&&std::hypot(px-startX,py-startY)>=dragThreshold;
   dragged|=starting;
   if(boxGesture){if(boxing&&emit)emit({BoxMove,px,py});}else if(dragged){if(emit)emit({Motion,starting?px-startX:dx,starting?py-startY:dy});}
   x=px;y=py;return;
  }
  if(type==SDL_EVENT_FINGER_UP||type==SDL_EVENT_FINGER_CANCELED){
   if(type==SDL_EVENT_FINGER_CANCELED){cancelBox();cancelAttack();}
   if(id==primary){
    const bool normal=type==SDL_EVENT_FINGER_UP;
    if(boxGesture){const bool finish=boxing&&normal&&!multiple&&dragged;const bool stationary=boxing&&normal&&!multiple&&!dragged;if(finish){boxing=false;if(emit)emit({BoxEnd,px,py});}else cancelBox();if(stationary&&emit)emit({MultiClick,px,py});}
    else if(normal&&!multiple&&!dragged&&std::hypot(px-startX,py-startY)<dragThreshold){advance(now);if(boxGesture){cancelBox();if(emit)emit({MultiClick,px,py});}else if(!held&&emit)emit({Command,px,py});}
    primary=-1;
   }
   fingers.erase(id);
   if(fingers.empty()){const bool commit=attackCandidate;attackCandidate=false;secondary=-1;if(commit&&emit)emit({AttackCommand});}
  }
 }
};
