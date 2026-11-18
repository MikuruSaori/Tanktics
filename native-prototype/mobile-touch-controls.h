#pragma once
#include "platform-mobile.h"
#include "mobile-touch-gesture.h"
#include <array>
#include <map>
#include <stdexcept>
struct MobileTouchControls {
 SDL_Window* window;SDL_Joystick* joystick=nullptr;SDL_JoystickID id=0;bool paused=false,controllerMode=false,cameraOwned=false,shiftHeld=false,attackHeld=false,flying=false,commandMode=false,magnetOnArrival=false,steering=false,stopPending=false;double goalX=0,goalZ=0,flightStarted=0,flightSampleX=0,flightSampleZ=0;bool flightSample=false;int settledTicks=0;SDL_Keymod inheritedMods=SDL_KMOD_NONE;
 struct Finger{int role;float x,y;bool moved=false;};std::map<SDL_FingerID,Finger> fingers;
 std::array<SDL_FRect,6> swatches{};SDL_FRect mapRect{};bool mapPending=false;double mapX=0,mapY=0;MobileTouchGesture gesture;double anchorClock=0,panX=0,panY=0,worldLeft=168,worldRight=1032,worldTop=8,worldBottom=472;
 struct Button{float x,y;int code;const char* label;};
 inline static constexpr Button buttons[]={
  {.94f,.12f,SDL_GAMEPAD_BUTTON_START,"Pause"},
  {.94f,.57f,SDL_GAMEPAD_BUTTON_NORTH,"Factory"},
  {-1,.34f,-2,"Command"},
  {-1,.57f,-1,"Multiselect"},
  {-1,.80f,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,"Attack"}
 };
 inline static MobileTouchControls* current=nullptr;
 explicit MobileTouchControls(SDL_Window* w):window(w){
  SDL_VirtualJoystickDesc desc{};SDL_INIT_INTERFACE(&desc);desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;desc.name="Tanktics Touch Controls";
  id=SDL_AttachVirtualJoystick(&desc);if(!id||(joystick=SDL_OpenJoystick(id))==nullptr)throw std::runtime_error(SDL_GetError());current=this;
  gesture.emit=[this](auto a){if(a.kind==MobileTouchGesture::Command){int w=0,h=0;SDL_GetWindowSize(window,&w,&h);click(commandMode?SDL_BUTTON_LEFT:SDL_BUTTON_RIGHT,float(a.x*h/480),float(a.y*h/480));}};reset();
 }
 ~MobileTouchControls(){reset();current=nullptr;if(joystick)SDL_CloseJoystick(joystick);if(id)SDL_DetachVirtualJoystick(id);}
 static double now(){return SDL_GetTicksNS()/1e9;}
 void reset(){if(shiftHeld||attackHeld){SDL_SetModState(SDL_Keymod((SDL_GetModState()&~(SDL_KMOD_SHIFT|SDL_KMOD_CTRL))|inheritedMods));shiftHeld=attackHeld=false;}fingers.clear();gesture.reset();flying=steering=magnetOnArrival=flightSample=false;settledTicks=0;stopPending=true;mapPending=false;anchorClock=panX=panY=0;if(!joystick)return;for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++)SDL_SetJoystickVirtualButton(joystick,i,false);for(int i=0;i<SDL_GAMEPAD_AXIS_COUNT;i++)SDL_SetJoystickVirtualAxis(joystick,i,i>=SDL_GAMEPAD_AXIS_LEFT_TRIGGER?-32768:0);SDL_UpdateJoysticks();}
 void controller(bool value){if(value==controllerMode)return;reset();controllerMode=value;cameraOwned=false;if(value)stopPending=false;SDL_Log("Mobile input mode: %s",value?"PC controller":"touch");}
 void pause(bool value){if(value!=paused){paused=value;reset();}}
 void motion(double dx,double dy){if(!dx&&!dy)return;SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(window);e.motion.which=0xfffffffdu;e.motion.x=e.motion.y=-1;e.motion.xrel=float(dx);e.motion.yrel=float(dy);SDL_PushEvent(&e);}
 void click(Uint8 button,float x=-1,float y=-1){for(auto type:{SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}){SDL_Event e{};e.type=type;e.button.windowID=SDL_GetWindowID(window);e.button.which=0xfffffffdu;e.button.button=button;e.button.down=type==SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.x=x;e.button.y=y;SDL_PushEvent(&e);}}
 static bool inside(SDL_FRect r,float x,float y){return r.w>0&&r.h>0&&x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;}
 float buttonX(const Button& b,int width,int height)const{return b.x<0?float((worldLeft+54)*height/480):b.x*width;}
 void button(int index,bool held){const auto code=buttons[index].code;if(code==-2){if(held)commandMode=!commandMode;return;}if(held&&code==SDL_GAMEPAD_BUTTON_NORTH){gesture.reset();cameraOwned=false;}if(code==-1||code==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER){if(!shiftHeld&&!attackHeld)inheritedMods=SDL_Keymod(SDL_GetModState()&(SDL_KMOD_SHIFT|SDL_KMOD_CTRL));if(code==-1)shiftHeld=held;else attackHeld=held;SDL_SetModState(SDL_Keymod((SDL_GetModState()&~(SDL_KMOD_SHIFT|SDL_KMOD_CTRL))|inheritedMods|(shiftHeld?SDL_KMOD_SHIFT:0)|(attackHeld?SDL_KMOD_CTRL:0)));}else SDL_SetJoystickVirtualButton(joystick,code,held);SDL_UpdateJoysticks();}
 bool consume(const SDL_Event& e){
  if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST||e.type==SDL_EVENT_WILL_ENTER_BACKGROUND){reset();return false;}
  if((e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&e.gaxis.which!=id)||(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e.gbutton.which!=id)||(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_Q))cameraOwned=false;
  if(controllerMode){if((e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which==0xfffffffdu)||((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which==0xfffffffdu))return true;return false;}
  if(paused)return false;
  if((e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which==SDL_TOUCH_MOUSEID)||((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which==SDL_TOUCH_MOUSEID))return true;
  if(e.type!=SDL_EVENT_FINGER_DOWN&&e.type!=SDL_EVENT_FINGER_MOTION&&e.type!=SDL_EVENT_FINGER_UP&&e.type!=SDL_EVENT_FINGER_CANCELED)return false;
  const auto& t=e.tfinger;if(!std::isfinite(t.x)||!std::isfinite(t.y))return true;int width=0,height=0;SDL_GetWindowSize(window,&width,&height);if(width<=0||height<=0)return true;
  const float x=t.x*width,y=t.y*height;const double time=e.common.timestamp?e.common.timestamp/1e9:now();
  if(e.type==SDL_EVENT_FINGER_DOWN){
   if(flying)SDL_Log("Mobile flight interrupted by touch");flying=steering=magnetOnArrival=false;stopPending=true;int role=-1;
   for(size_t i=0;i<std::size(buttons);i++)if(std::hypot(x-buttonX(buttons[i],width,height),y-buttons[i].y*height)<height*.065f){role=int(i);break;}
   if(role<0&&inside(mapRect,x,y))role=200;
   if(role<0)for(int i=0;i<6;i++)if(inside(swatches[i],x,y)){role=100+i;break;}
   if(role<0&&(x<worldLeft*height/480||x>=worldRight*height/480||y<worldTop*height/480||y>=worldBottom*height/480))role=300;
   fingers[t.fingerID]={role,x,y,false};if(role>=0&&role<100)button(role,true);
  }
  auto f=fingers.find(t.fingerID);if(f==fingers.end())return true;auto& finger=f->second;
  if(std::hypot(x-finger.x,y-finger.y)>=height*.0125f)finger.moved=true;
  const bool release=e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED;
  if(finger.role<0){const bool stopDrag=release&&gesture.primary==t.fingerID&&gesture.dragged;gesture.input(e.type,t.fingerID,x*480.0/height,y*480.0/height,time);if(stopDrag){steering=false;stopPending=true;panX=panY=0;}}
  else if(release&&finger.role<100){bool held=false;for(const auto& other:fingers)if(other.first!=t.fingerID&&other.second.role==finger.role)held=true;button(finger.role,held);}
  else if(e.type!=SDL_EVENT_FINGER_CANCELED&&finger.role==200&&inside(mapRect,x,y)){cameraOwned=true;mapPending=true;mapX=8+(x-mapRect.x)*144/mapRect.w;mapY=8+(y-mapRect.y)*144/mapRect.h;}
  else if(release&&e.type==SDL_EVENT_FINGER_UP&&!finger.moved&&finger.role>=100&&finger.role<106&&inside(swatches[finger.role-100],x,y))click(SDL_BUTTON_LEFT,x,y);
  if(e.type==SDL_EVENT_FINGER_CANCELED&&finger.role<0){steering=flying=magnetOnArrival=false;stopPending=true;}if(release)fingers.erase(f);return true;
 }
 // World targets feed the existing fixed-clock carrier command backend, never actor teleportation.
 void flyTo(double x,double z,bool magnet=false){if(controllerMode)return;if(!std::isfinite(x)||!std::isfinite(z))return;const bool starting=!flying;gesture.reset();flying=steering=true;stopPending=false;magnetOnArrival=magnet;cameraOwned=true;goalX=x;goalZ=z;flightSample=false;settledTicks=0;flightStarted=now();if(starting)SDL_Log("Mobile flight requested %.3f %.3f magnet=%d",x,z,magnet);}
 bool groundTouch(double& x,double& y)const{if(controllerMode||paused||!gesture.anchoring(now()))return false;x=std::clamp(gesture.x,worldLeft+8,worldRight-8);y=std::clamp(gesture.y,worldTop+8,worldBottom-8);return true;}
 void dragTarget(double x,double z){if(controllerMode)return;if(!std::isfinite(x)||!std::isfinite(z))return;steering=true;stopPending=false;goalX=x;goalZ=z;}
 bool steer(double x,double z,double& h,double& v,bool& magnet){
  h=v=0;magnet=false;if(controllerMode||paused)return false;
  if(stopPending){stopPending=false;return true;}
  if(!steering)return false;const double dx=goalX-x,dz=goalZ-z;const double distance=std::hypot(dx,dz),arrivalTolerance=flying&&magnetOnArrival?1./16:.20;
  if(flying&&now()-flightStarted>20){SDL_Log("Mobile flight blocked/timed out %.3f %.3f",x,z);flying=steering=magnetOnArrival=false;return true;}
  // A fast pass through the target is not arrival: first stop, then allow
  // two stationary fixed updates so the displayed crane/load can settle too.
  const bool stationary=flightSample&&std::hypot(x-flightSampleX,z-flightSampleZ)<1./64;
  flightSampleX=x;flightSampleZ=z;flightSample=true;
  if(flying&&magnetOnArrival){if(distance<arrivalTolerance){settledTicks=stationary?settledTicks+1:0;if(settledTicks<2)return true;}else settledTicks=0;}
  if(distance<arrivalTolerance){if(flying){SDL_Log("Mobile flight arrived %.3f %.3f settled=%d",x,z,settledTicks);magnet=magnetOnArrival;flying=magnetOnArrival=false;}steering=false;return true;}
  // Original V max is20: ground magnet zip uses40; minimap catch-up uses80.
  h=(dx-dz)*8;v=(dx+dz)*8;const double cap=flying?(magnetOnArrival?40:80):20,magnitude=std::hypot(h,v);if(magnitude>cap){h*=cap/magnitude;v*=cap/magnitude;}return true;
 }
 bool anchor(double,double,double left,double top,double right,double bottom,double& dx,double& dy){
  worldLeft=left;worldRight=right;worldTop=top;worldBottom=bottom;const double time=now(),dt=anchorClock?std::clamp(time-anchorClock,0.,.05):1./60;anchorClock=time;dx=dy=0;
  if(controllerMode||paused||!gesture.anchoring(time)){panX=panY=0;return false;}cameraOwned=true;
  const double x=std::clamp(gesture.x,left,right),y=std::clamp(gesture.y,top,bottom),band=96;
  auto pressure=[&](double p,double low,double high){return p<low+band?-(low+band-p)/band:p>high-band?(p-high+band)/band:0.;};
  const double gain=1-std::exp(-dt/.09);auto filtered=[&](double target,double& velocity){if(target==0)velocity=0;else velocity+=(target-velocity)*gain;return velocity*dt;};
  dx=filtered(pressure(x,left,right)*1440,panX);dy=filtered(pressure(y,top,bottom)*1440,panY);return dx!=0||dy!=0;
 }
 void draw(SDL_Renderer* r){
  if(controllerMode||paused)return;int lw=0,lh=0;SDL_RendererLogicalPresentation mode;float sx=1,sy=1;SDL_Rect viewport{},clip{};
  SDL_GetRenderLogicalPresentation(r,&lw,&lh,&mode);SDL_GetRenderScale(r,&sx,&sy);SDL_GetRenderViewport(r,&viewport);SDL_GetRenderClipRect(r,&clip);const bool custom=SDL_RenderViewportSet(r),clipped=SDL_RenderClipEnabled(r);SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r,&blend);Uint8 red,green,blue,alpha;SDL_GetRenderDrawColor(r,&red,&green,&blue,&alpha);
  SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);SDL_SetRenderViewport(r,nullptr);SDL_SetRenderClipRect(r,nullptr);SDL_SetRenderScale(r,1,1);int width=0,height=0;SDL_GetRenderOutputSize(r,&width,&height);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
  const float scale=std::max(1.f,height/480.f);
  for(const auto& b:buttons){const float x=buttonX(b,width,height),y=b.y*height,radius=height*.065f;const bool held=b.code==-2?commandMode:b.code==-1?shiftHeld:b.code==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER?attackHeld:SDL_GetJoystickButton(joystick,b.code);SDL_SetRenderDrawColor(r,held?245:80,held?230:190,held?80:230,held?235:160);for(int i=0;i<48;i++){const double a=i*6.283185307/48,c=(i+1)*6.283185307/48;SDL_RenderLine(r,x+radius*std::cos(a),y+radius*std::sin(a),x+radius*std::cos(c),y+radius*std::sin(c));}SDL_SetRenderScale(r,scale,scale);SDL_SetRenderDrawColor(r,245,230,120,220);const char* label=b.code==-2?(commandMode?"Command":"Magnet"):b.label;SDL_RenderDebugText(r,x/scale-float(SDL_strlen(label))*4,y/scale-4,label);SDL_SetRenderScale(r,1,1);}
  SDL_SetRenderLogicalPresentation(r,lw,lh,mode);SDL_SetRenderViewport(r,custom?&viewport:nullptr);SDL_SetRenderClipRect(r,clipped?&clip:nullptr);SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColor(r,red,green,blue,alpha);
 }
};
