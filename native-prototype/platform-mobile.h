#pragma once
#include <SDL3/SDL.h>
#include "frame-presentation.h"
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <functional>
#include <array>
#include <map>
#include <stdexcept>
// Hidden pause-margin diagnostic chord. A tap completes only after all contacts lift.
struct MobileFpsTap {
 std::map<SDL_FingerID,SDL_FPoint> contacts;int total=0;double started=0;bool invalid=false,chord=false;
 void reset(){contacts.clear();total=0;started=0;invalid=chord=false;}
 bool input(Uint32 type,SDL_FingerID id,float x,float y,double time,bool side){
  if(type==SDL_EVENT_FINGER_DOWN){if(contacts.empty()){reset();started=time;}
   if(contacts.count(id)){invalid=true;return false;}
   ++total;if(total>3||!side||!std::isfinite(x)||!std::isfinite(y))invalid=true;
   contacts.emplace(id,SDL_FPoint{x,y});if(contacts.size()==3)chord=true;return false;}
  const auto found=contacts.find(id);if(found==contacts.end())return false;
  if(!side||!std::isfinite(x)||!std::isfinite(y)||std::hypot(x-found->second.x,y-found->second.y)>12||time<started||time-started>.45||type==SDL_EVENT_FINGER_CANCELED)invalid=true;
  if(type!=SDL_EVENT_FINGER_UP&&type!=SDL_EVENT_FINGER_CANCELED)return false;
  contacts.erase(found);const bool toggle=contacts.empty()&&total==3&&chord&&!invalid;if(contacts.empty())reset();return toggle;
 }
 bool event(SDL_Renderer* renderer,const SDL_Event& event,int width,int height,bool eligible){
  if(!eligible||event.type==SDL_EVENT_WINDOW_FOCUS_LOST||event.type==SDL_EVENT_WILL_ENTER_BACKGROUND){reset();return false;}
  if(!renderer||event.type<SDL_EVENT_FINGER_DOWN||event.type>SDL_EVENT_FINGER_CANCELED)return false;
  auto* window=SDL_GetRenderWindow(renderer);if(!window||event.tfinger.windowID!=SDL_GetWindowID(window))return false;
  auto logical=event;if(!SDL_ConvertEventToRenderCoordinates(renderer,&logical)){reset();return false;}
  const auto& t=logical.tfinger;const float left=(width-640)/2.f+32,right=(width-640)/2.f+608;
  const bool side=t.x>=0&&t.x<width&&t.y>=0&&t.y<height&&(t.x<left||t.x>=right);
  return input(event.type,t.fingerID,t.x,t.y,event.common.timestamp?event.common.timestamp/1e9:SDL_GetTicksNS()/1e9,side);
 }
};
inline bool tankticsMobileFpsVisible=false; // Session-only; always hidden on a fresh launch.
struct MobileGestureGuide {
 static constexpr int top=203,bottom=375,row=26;
 static constexpr bool bullet(size_t i){return i!=5&&i!=7&&i!=9&&i!=14;}
 inline static constexpr std::array<const char*,16> lines{{
  "SWIPE IN PLAY AREA: PRECISE FLIGHT",
  "JOYSTICK: FAST FLIGHT",
  "TAP MAGNET: PICK UP / DROP",
  "TAP PLAY AREA: SELECT / COMMAND",
  "LONG PRESS AND DRAG:",
  "GROUP SELECTION",
  "LONG PRESS ON TANK:",
  "ADD / REMOVE FROM GROUP",
  "TWO FINGER TAP:",
  "FORCE ATTACK ON OBJECT",
  "TAP COLOR PALETTE: OPEN GROUPINGS",
  "TAP MINIMAP: RETURN HOME",
  "HOLD MINIMAP: UNSELECT TANKS",
  "TAP SUPPLY PANEL:",
  "SWITCH HEALTH VIEW",
  "PINCH: CAMERA ZOOM (IF ENABLED)"
 }};
};
inline constexpr bool tankticsMobilePresentationText(){
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
 return true;
#else
 return false;
#endif
}
inline constexpr float tankticsAudioOutputLimit(){
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
 return .5f;
#else
 return 1.f;
#endif
}
inline SDL_AudioDeviceID tankticsOpenAudioDevice(SDL_AudioDeviceID id,const SDL_AudioSpec* spec){
 auto device=SDL_OpenAudioDevice(id,spec);
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
 if(device&&!SDL_SetAudioDeviceGain(device,tankticsAudioOutputLimit())){SDL_CloseAudioDevice(device);return 0;}
#endif
 return device;
}
inline SDL_AudioStream* tankticsOpenAudioDeviceStream(SDL_AudioDeviceID id,const SDL_AudioSpec* spec,SDL_AudioStreamCallback callback,void* userdata){
 auto* stream=SDL_OpenAudioDeviceStream(id,spec,callback,userdata);
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
 if(stream&&!SDL_SetAudioDeviceGain(SDL_GetAudioStreamDevice(stream),tankticsAudioOutputLimit())){SDL_DestroyAudioStream(stream);return nullptr;}
#endif
 return stream;
}
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
void tankticsMobileInitialize();
#ifdef __ANDROID__
void tankticsMobileCoopSession(bool active);
class AndroidCoopLifecycle {
public:
 explicit AndroidCoopLifecycle(std::function<void(bool)> suspend):suspend_(std::move(suspend)){
  if(!suspend_)return;
  if(!SDL_AddEventWatch(watch,this))throw std::runtime_error(SDL_GetError());
  tankticsMobileCoopSession(true);
 }
 ~AndroidCoopLifecycle(){
  if(!suspend_)return;
  SDL_RemoveEventWatch(watch,this);
  tankticsMobileCoopSession(false);
 }
 AndroidCoopLifecycle(const AndroidCoopLifecycle&)=delete;
 AndroidCoopLifecycle& operator=(const AndroidCoopLifecycle&)=delete;
private:
 static bool watch(void* context,SDL_Event* event){
  auto& self=*static_cast<AndroidCoopLifecycle*>(context);
  try{
   if(event->type==SDL_EVENT_WILL_ENTER_BACKGROUND)self.suspend_(true);
   else if(event->type==SDL_EVENT_DID_ENTER_FOREGROUND)self.suspend_(false);
  }catch(const std::exception& error){SDL_Log("Co-op lifecycle: %s",error.what());}
  return true;
 }
 std::function<void(bool)> suspend_;
};
#endif
void tankticsMobileHaptic();
void tankticsMobileImpactHaptic(int);
void tankticsMobileProjectileDamageAt(int,double,double,double);
void tankticsMobileRockDestroyedAt(double,double,double);
void tankticsMobileDamageView(double,double,double,double,double);
void tankticsMobileSwatchArtwork(int,int,int,int,const uint8_t*);
void tankticsMobileSwatchPalette(const uint32_t*);
std::filesystem::path tankticsHome(const char*);
int tankticsMobileViewportWidth();
void tankticsMobilePaused(bool);
void tankticsMobileCoopPing(bool);
bool tankticsMobileAttackPreview();
void tankticsMobileZoomEnabled(bool);
void tankticsMobileMagnetState(bool);
bool tankticsMobileControllerMode();
bool tankticsMobileTouchInstructions();
bool tankticsMobileImmediateMovement();
SDL_Gamepad* tankticsMobileSelectGamepad(SDL_Gamepad*);
bool tankticsMobileAnchoring();
bool tankticsMobilePanActive();
bool tankticsMobileAutoFlight();
bool tankticsMobileGroupAssignment();
void tankticsMobileLayoutEditor(bool,bool=false);
void tankticsMobileControlsSound(const std::function<void(int)>&);
void tankticsMobileAttackSelection(const std::function<bool()>&);
void tankticsMobileGroupSelection(const std::function<bool()>&,const std::function<void(int,double,double)>&);
bool tankticsMobileControlsActive();
bool tankticsMobileControlsArranging();
bool tankticsMobileControlsHelp();
float tankticsMobileControlsHelpScroll();
int tankticsMobileSensitivityPercent();
int tankticsMobileControlsSelection();
bool tankticsMobileControlsPressed();
bool tankticsMobileOpenWelcome(SDL_Window*,SDL_Renderer*,const std::function<void()>&,const std::function<void(int)>&,const std::function<void()>&);
bool tankticsMobileOpenControls(SDL_Window*,SDL_Renderer*,const std::function<void()>&,const std::function<void(int)>&,const std::function<void()>&);
void tankticsMobileMapRect(float,float,float,float);
void tankticsMobileSupplyRect(float,float,float,float);
bool tankticsMobileMapTap(double&,double&);
void tankticsMobileFlyTo(double,double,bool=false);
bool tankticsMobileGroundTouch(double&,double&);
void tankticsMobileDragTarget(double,double);
bool tankticsMobileSteer(double,double,double&,double&,bool&,bool otherMovementQueued=false);
std::array<double,2> tankticsMobileFlightStick();
bool tankticsMobileAnchor(double craneX,double craneY,double left,double top,double right,double bottom,double& dx,double& dy);
void tankticsMobileSwatch(int,float,float,float,float);
bool tankticsMobileAdditiveEvent();
bool tankticsPollEvent(SDL_Event*,bool finishCoopSwipe=false);
bool tankticsRenderPresent(SDL_Renderer*);
struct MobileGameplayScope{void* controls=nullptr;explicit MobileGameplayScope(SDL_Window*);~MobileGameplayScope();MobileGameplayScope(const MobileGameplayScope&)=delete;};
#else
inline void tankticsMobileInitialize(){}
inline void tankticsMobileHaptic(){}
inline void tankticsMobileImpactHaptic(int){}
inline void tankticsMobileProjectileDamageAt(int,double,double,double){}
inline void tankticsMobileRockDestroyedAt(double,double,double){}
inline void tankticsMobileDamageView(double,double,double,double,double){}
inline void tankticsMobileSwatchArtwork(int,int,int,int,const uint8_t*){}
inline void tankticsMobileSwatchPalette(const uint32_t*){}
inline std::filesystem::path tankticsHome(const char* executable){return std::filesystem::absolute(executable).parent_path().parent_path();}
inline int tankticsMobileViewportWidth(){return 1040;}
inline void tankticsMobilePaused(bool){}
inline void tankticsMobileZoomEnabled(bool){}
inline void tankticsMobileMagnetState(bool){}
inline bool tankticsMobileControllerMode(){return false;}
inline bool tankticsMobileTouchInstructions(){return false;}
inline bool tankticsMobileImmediateMovement(){return false;}
inline bool tankticsMobileAnchoring(){return false;}
inline bool tankticsMobileGroupAssignment(){return false;}
inline void tankticsMobileLayoutEditor(bool,bool=false){}
inline void tankticsMobileControlsSound(const std::function<void(int)>&){}
inline void tankticsMobileAttackSelection(const std::function<bool()>&){}
inline bool tankticsMobileControlsActive(){return false;}
inline bool tankticsMobileControlsArranging(){return false;}
inline bool tankticsMobileControlsHelp(){return false;}
inline float tankticsMobileControlsHelpScroll(){return 0;}
inline int tankticsMobileSensitivityPercent(){return 100;}
inline int tankticsMobileControlsSelection(){return -1;}
inline bool tankticsMobileControlsPressed(){return false;}
inline void tankticsMobileMapRect(float,float,float,float){}
inline void tankticsMobileSupplyRect(float,float,float,float){}
inline bool tankticsMobileMapTap(double&,double&){return false;}
inline void tankticsMobileFlyTo(double,double,bool=false){}
inline bool tankticsMobileGroundTouch(double&,double&){return false;}
inline void tankticsMobileDragTarget(double,double){}
inline bool tankticsMobileSteer(double,double,double&,double&,bool&,bool=false){return false;}
inline bool tankticsMobileAnchor(double,double,double,double,double,double,double&,double&){return false;}
inline void tankticsMobileSwatch(int,float,float,float,float){}
inline bool tankticsMobileAdditiveEvent(){return false;}
inline bool tankticsPollEvent(SDL_Event* e){return SDL_PollEvent(e);}
inline bool tankticsRenderPresent(SDL_Renderer* r){return tanktics::present60(r);}
struct MobileGameplayScope{explicit MobileGameplayScope(SDL_Window*){}};
#endif
struct MobileAttackSelectionScope{
 explicit MobileAttackSelectionScope(const std::function<bool()>& selected){tankticsMobileAttackSelection(selected);}
 ~MobileAttackSelectionScope(){tankticsMobileAttackSelection({});}
 MobileAttackSelectionScope(const MobileAttackSelectionScope&)=delete;
};
// The touch Pause key uses the same full-intro skip as Enter while dialogue owns input.
inline void tankticsMobileIntroPause(SDL_Event& event,bool intro){
#if defined(__ANDROID__) || defined(TANKTICS_MOBILE_INPUT_TEST)
 if(intro&&(event.type==SDL_EVENT_KEY_DOWN||event.type==SDL_EVENT_KEY_UP)&&event.key.which==0xfffffffdu&&event.key.key==SDLK_P)event.key.key=SDLK_RETURN;
#else
 (void)event;(void)intro;
#endif
}
// Genuine sidebar artwork provides all hit rectangles; no guessed mobile swatch grid.
template<class Sidebar,class Palette>inline void tankticsMobileSwatches(SDL_Renderer* r,const Sidebar& sidebar,bool visible,const Palette& palette){
#ifdef __ANDROID__
 if(palette.size()==256)tankticsMobileSwatchPalette(palette.data());
 for(int i=0;i<6;i++){const auto& s=sidebar.image(i);float x=0,y=0,x2=0,y2=0;if(visible&&SDL_RenderCoordinatesToWindow(r,float(s.x),float(s.y),&x,&y)&&SDL_RenderCoordinatesToWindow(r,float(s.x+s.width),float(s.y+s.height),&x2,&y2)){tankticsMobileSwatch(i,x,y,x2-x,y2-y);if(s.states.size()>2&&s.states[2].size()==size_t(s.width*s.height))tankticsMobileSwatchArtwork(sidebar.era,i,s.width,s.height,s.states[2].data());}else tankticsMobileSwatch(i,0,0,0,0);}
 const auto& supply=sidebar.image(12);float x=0,y=0,x2=0,y2=0;if(visible&&SDL_RenderCoordinatesToWindow(r,float(supply.x),float(supply.y),&x,&y)&&SDL_RenderCoordinatesToWindow(r,float(supply.x+supply.width),float(supply.y+supply.height),&x2,&y2))tankticsMobileSupplyRect(x,y,x2-x,y2-y);else tankticsMobileSupplyRect(0,0,0,0);
#else
 (void)r;(void)sidebar;(void)visible;(void)palette;
#endif
}

inline void tankticsMobileMinimap(SDL_Renderer* r,bool visible){
#ifdef __ANDROID__
 float x=0,y=0,x2=0,y2=0;if(visible&&SDL_RenderCoordinatesToWindow(r,8,8,&x,&y)&&SDL_RenderCoordinatesToWindow(r,152,152,&x2,&y2))tankticsMobileMapRect(x,y,x2-x,y2-y);else tankticsMobileMapRect(0,0,0,0);
#else
 (void)r;(void)visible;
#endif
}
