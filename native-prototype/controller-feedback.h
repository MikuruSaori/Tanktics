#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
// Presentation only. Borrow the already-open last-input controller; never
// open a device, change gameplay, or make unsupported rumble an error.
struct ControllerFeedback {
 // User2026-11-22: PC vibration disabled; do not re-enable or tune until requested.
 // Android phone haptics have their separate existing owner.
 static constexpr bool enabled=false;
 struct Point {double x,y,z;int damage;};
 inline static SDL_JoystickID device=0;
 inline static bool active=false,focused=true,suspended=true;
 inline static std::array<double,5> view{};
 inline static std::array<Point,16> points{};
 inline static size_t count=0;
 inline static int pending=0;
 inline static double lastImpact=-1;
 static double now(){return SDL_GetTicks()/1000.0;}
 static void clearDamage(){count=0;pending=0;lastImpact=-1;view={};suspended=true;}
 static bool send(int strength,int milliseconds){
  if(!enabled||!device)return false;const std::string error=SDL_GetError();auto* pad=SDL_GetGamepadFromID(device);const auto amplitude=Uint16(std::clamp(strength,0,255)*257);const bool ok=pad&&SDL_RumbleGamepad(pad,amplitude,amplitude,Uint32(milliseconds));if(!ok){if(error.empty())SDL_ClearError();else SDL_SetError("%s",error.c_str());}return ok;
 }
 static bool rumble(int strength,int milliseconds){return active&&focused&&send(strength,milliseconds);}
 static void stop(){send(0,0);clearDamage();}
 static void observe(const SDL_Event& e,bool controllerLast){
  if(active&&!controllerLast)stop();active=controllerLast;
  if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||e.type==SDL_EVENT_GAMEPAD_BUTTON_UP)device=e.gbutton.which;
  else if(e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&controllerLast)device=e.gaxis.which;
  else if(e.type==SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN||e.type==SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION||e.type==SDL_EVENT_GAMEPAD_TOUCHPAD_UP)device=e.gtouchpad.which;
  if(e.type==SDL_EVENT_GAMEPAD_REMOVED&&e.gdevice.which==device){stop();device=0;active=false;}
  if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){stop();focused=false;}else if(e.type==SDL_EVENT_WINDOW_FOCUS_GAINED)focused=true;
 }
 static bool ui(){return rumble(96,18);}
 static void damageAt(int damage,double x,double y,double z){
  if(!enabled||!active||!focused||suspended||damage<=0||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))return;
  for(size_t i=0;i<count;i++)if(points[i].x==x&&points[i].y==y&&points[i].z==z){points[i].damage=std::max(points[i].damage,damage);return;}
  if(count<points.size())points[count++]={x,y,z,damage};else{auto p=std::min_element(points.begin(),points.end(),[](const auto& a,const auto& b){return a.damage<b.damage;});if(p->damage<damage)*p={x,y,z,damage};}
 }
 static bool visible(const Point& point){const double x=(point.x-point.z)*24+view[4],y=(point.x+point.z)*12+234-point.y*(6*7.9289566e-05*65536);return view[2]>view[0]&&view[3]>view[1]&&std::isfinite(x)&&std::isfinite(y)&&x>=view[0]&&x<view[2]&&y>=view[1]&&y<view[3];}
 static bool pump(double time){
  if(!enabled||!active||!focused||suspended){count=0;pending=0;return false;}
  for(size_t i=0;i<count;i++)if(visible(points[i]))pending=std::max(pending,std::clamp(64+int(std::sqrt(double(std::min(points[i].damage,1024)))*4),64,192));count=0;
  if(!pending||(lastImpact>=0&&time-lastImpact<.06))return false;const int strength=pending;pending=0;lastImpact=time;return rumble(strength,12+strength/16);
 }
 static void updateView(double left,double top,double right,double bottom,double offset,bool disabled=false){view={left,top,right,bottom,offset};suspended=disabled;pump(now());}
 struct Scene {Scene(){clearDamage();}~Scene(){stop();}};
};
