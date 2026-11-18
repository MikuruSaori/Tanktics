#pragma once
#include <SDL3/SDL.h>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>

// Android prototype boundary. Desktop input and rendering forward unchanged.
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
#ifdef __ANDROID__
#include <unistd.h>
inline void tankticsMobileInitialize(){
 const char* storage=SDL_GetAndroidInternalStoragePath();
 if(!storage)throw std::runtime_error("Android private storage unavailable");
 const auto directory=std::filesystem::path(storage)/"runtime/native-prototype/bin";
 if(chdir(directory.c_str())!=0)throw std::runtime_error("Android game data not prepared");
 SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");
 SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON,"1");
}
inline std::filesystem::path tankticsHome(const char*){return std::filesystem::current_path().parent_path();}
#else
inline void tankticsMobileInitialize(){}
inline std::filesystem::path tankticsHome(const char* executable){return std::filesystem::absolute(executable).parent_path().parent_path();}
#endif
struct MobileTouchControls {
 SDL_Window* window=nullptr;SDL_Joystick* joystick=nullptr;SDL_JoystickID id=0;
 bool paused=false;std::map<SDL_FingerID,int> fingers;float stickX=0,stickY=0;
 struct Button{float x,y;SDL_GamepadButton button;const char* label;};
 inline static constexpr Button buttons[]={
  {.88f,.67f,SDL_GAMEPAD_BUTTON_SOUTH,"Command"},
  {.74f,.84f,SDL_GAMEPAD_BUTTON_WEST,"Magnet"},
  {.88f,.43f,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,"Fast"},
  {.74f,.59f,SDL_GAMEPAD_BUTTON_NORTH,"Factory"},
  {.90f,.12f,SDL_GAMEPAD_BUTTON_START,"Pause"},
  {.52f,.90f,SDL_GAMEPAD_BUTTON_DPAD_LEFT,"Group -"},
  {.62f,.90f,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,"Group +"}
 };
 inline static MobileTouchControls* current=nullptr;
 explicit MobileTouchControls(SDL_Window* w):window(w){
  SDL_VirtualJoystickDesc desc{};SDL_INIT_INTERFACE(&desc);
  desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
  desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;
  desc.name="Tanktics Touch Controls";id=SDL_AttachVirtualJoystick(&desc);
  if(!id||(joystick=SDL_OpenJoystick(id))==nullptr)throw std::runtime_error(SDL_GetError());
  current=this;reset();
 }
 ~MobileTouchControls(){reset();current=nullptr;if(joystick)SDL_CloseJoystick(joystick);if(id)SDL_DetachVirtualJoystick(id);}
 void reset(){fingers.clear();stickX=stickY=0;if(!joystick)return;for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++)SDL_SetJoystickVirtualButton(joystick,i,false);for(int i=0;i<SDL_GAMEPAD_AXIS_COUNT;i++)SDL_SetJoystickVirtualAxis(joystick,i,i>=SDL_GAMEPAD_AXIS_LEFT_TRIGGER?-32768:0);}
 void pause(bool value){if(value!=paused){paused=value;reset();}}
 bool consume(const SDL_Event& e){
  if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST||e.type==SDL_EVENT_WILL_ENTER_BACKGROUND){reset();return false;}
  if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_AC_BACK){SDL_Event mapped=e;mapped.key.key=SDLK_ESCAPE;SDL_PushEvent(&mapped);return true;}
  if(paused)return false;
  if((e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which==SDL_TOUCH_MOUSEID)||((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which==SDL_TOUCH_MOUSEID))return true;
  if(e.type!=SDL_EVENT_FINGER_DOWN&&e.type!=SDL_EVENT_FINGER_MOTION&&e.type!=SDL_EVENT_FINGER_UP&&e.type!=SDL_EVENT_FINGER_CANCELED)return false;
  const auto& t=e.tfinger;int width=0,height=0;SDL_GetWindowSize(window,&width,&height);if(width<=0||height<=0)return true;
  const float x=t.x*width,y=t.y*height,radius=height*.075f;
  if(e.type==SDL_EVENT_FINGER_DOWN){
   int role=-2;
   if(t.x<.35f&&t.y>.40f){bool occupied=false;for(auto f:fingers)occupied|=f.second==-1;if(!occupied)role=-1;}
   else for(size_t i=0;i<std::size(buttons);i++){const auto& b=buttons[i];const float dx=x-b.x*width,dy=y-b.y*height;if(dx*dx+dy*dy<radius*radius){role=int(i);break;}}
   fingers[t.fingerID]=role;
  }
  auto f=fingers.find(t.fingerID);if(f==fingers.end())return true;
  const int role=f->second;const bool release=e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED;
  if(role==-1){
   stickX=release?0:std::clamp((x-width*.14f)/(height*.14f),-1.f,1.f);
   stickY=release?0:std::clamp((y-height*.76f)/(height*.14f),-1.f,1.f);
   const float length=std::sqrt(stickX*stickX+stickY*stickY);if(length>1){stickX/=length;stickY/=length;}
   SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,Sint16(stickX*32767));
   SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTY,Sint16(stickY*32767));
  }else if(role>=0){bool held=!release;if(release)for(auto other:fingers)if(other.first!=t.fingerID&&other.second==role)held=true;SDL_SetJoystickVirtualButton(joystick,buttons[role].button,held);}
  if(release)fingers.erase(f);SDL_UpdateJoysticks();return true;
 }
 void draw(SDL_Renderer* r){
  if(paused)return;
  int lw=0,lh=0;SDL_RendererLogicalPresentation mode;float sx=1,sy=1;SDL_Rect viewport{},clip{};
  SDL_GetRenderLogicalPresentation(r,&lw,&lh,&mode);SDL_GetRenderScale(r,&sx,&sy);SDL_GetRenderViewport(r,&viewport);SDL_GetRenderClipRect(r,&clip);
  const bool custom=SDL_RenderViewportSet(r),clipped=SDL_RenderClipEnabled(r);SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r,&blend);Uint8 red,green,blue,alpha;SDL_GetRenderDrawColor(r,&red,&green,&blue,&alpha);
  SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);SDL_SetRenderViewport(r,nullptr);SDL_SetRenderClipRect(r,nullptr);SDL_SetRenderScale(r,1,1);
  int width=0,height=0;SDL_GetRenderOutputSize(r,&width,&height);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
  auto ring=[&](float x,float y,float radius){SDL_SetRenderDrawColor(r,80,190,230,160);for(int i=0;i<48;i++){const double a=i*6.283185307/48,b=(i+1)*6.283185307/48;SDL_RenderLine(r,x+radius*std::cos(a),y+radius*std::sin(a),x+radius*std::cos(b),y+radius*std::sin(b));}};
  ring(width*.14f,height*.76f,height*.14f);ring(width*.14f+stickX*height*.11f,height*.76f+stickY*height*.11f,height*.04f);
  const float textScale=std::max(1.f,height/480.f);auto label=[&](float x,float y,const char* text){SDL_SetRenderScale(r,textScale,textScale);SDL_SetRenderDrawColor(r,245,230,120,220);SDL_RenderDebugText(r,x/textScale-float(SDL_strlen(text))*4,y/textScale-4,text);SDL_SetRenderScale(r,1,1);};label(width*.14f,height*.76f,"Move");
  for(const auto& b:buttons){ring(width*b.x,height*b.y,height*.075f);label(width*b.x,height*b.y,b.label);}
  SDL_SetRenderLogicalPresentation(r,lw,lh,mode);SDL_SetRenderViewport(r,custom?&viewport:nullptr);SDL_SetRenderClipRect(r,clipped?&clip:nullptr);SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColor(r,red,green,blue,alpha);
 }
};
struct MobileGameplayScope{MobileTouchControls controls;explicit MobileGameplayScope(SDL_Window* w):controls(w){}};
inline void tankticsMobilePaused(bool value){if(auto* p=MobileTouchControls::current)p->pause(value);}
inline bool tankticsPollEvent(SDL_Event* e){while(SDL_PollEvent(e)){if((e->type==SDL_EVENT_KEY_DOWN||e->type==SDL_EVENT_KEY_UP)&&e->key.key==SDLK_AC_BACK)e->key.key=SDLK_ESCAPE;if(auto* p=MobileTouchControls::current)if(p->consume(*e))continue;return true;}return false;}
inline bool tankticsRenderPresent(SDL_Renderer* r){if(auto* p=MobileTouchControls::current)p->draw(r);return SDL_RenderPresent(r);}
#else
inline void tankticsMobileInitialize(){}
inline std::filesystem::path tankticsHome(const char* executable){return std::filesystem::absolute(executable).parent_path().parent_path();}
struct MobileGameplayScope{explicit MobileGameplayScope(SDL_Window*){}};
inline void tankticsMobilePaused(bool){}
inline bool tankticsPollEvent(SDL_Event* e){return SDL_PollEvent(e);}
inline bool tankticsRenderPresent(SDL_Renderer* r){return SDL_RenderPresent(r);}
#endif
