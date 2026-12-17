#include "mobile-touch-controls.h"
#ifdef __ANDROID__
#include <unistd.h>
#include <jni.h>
void tankticsMobileCoopSession(bool active){
 auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
 if(!env)return;
 if(env->PushLocalFrame(4)<0){if(env->ExceptionCheck())env->ExceptionClear();return;}
 auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
 auto type=activity?env->GetObjectClass(activity):nullptr;
 auto method=type?env->GetMethodID(type,"tankticsCoopSession","(Z)V"):nullptr;
 if(method)env->CallVoidMethod(activity,method,jboolean(active));
 if(env->ExceptionCheck())env->ExceptionClear();
 env->PopLocalFrame(nullptr);
}
#endif
void tankticsMobileHaptic(){
 if(auto* c=MobileTouchControls::current)c->impactLast=MobileTouchControls::now();
#ifdef TANKTICS_MOBILE_INPUT_TEST
 if(auto* c=MobileTouchControls::current)++c->hapticCount;
#endif
#ifdef __ANDROID__
 auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());if(!env)return;if(env->PushLocalFrame(4)<0){if(env->ExceptionCheck())env->ExceptionClear();return;}
 auto activity=static_cast<jobject>(SDL_GetAndroidActivity());auto type=activity?env->GetObjectClass(activity):nullptr;
 auto method=type?env->GetMethodID(type,"tankticsHaptic","()V"):nullptr;if(method)env->CallVoidMethod(activity,method);
 if(env->ExceptionCheck())env->ExceptionClear();env->PopLocalFrame(nullptr);
#endif
}
void tankticsMobileImpactHaptic(int strength){
#ifdef TANKTICS_MOBILE_INPUT_TEST
 if(auto* c=MobileTouchControls::current){++c->impactHapticCount;c->impactLastStrength=strength;}
#endif
#ifdef __ANDROID__
 auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());if(!env)return;if(env->PushLocalFrame(4)<0){if(env->ExceptionCheck())env->ExceptionClear();return;}
 auto activity=static_cast<jobject>(SDL_GetAndroidActivity());auto type=activity?env->GetObjectClass(activity):nullptr;auto method=type?env->GetMethodID(type,"tankticsImpactHaptic","(I)V"):nullptr;if(method)env->CallVoidMethod(activity,method,jint(std::clamp(strength,1,255)));if(env->ExceptionCheck())env->ExceptionClear();env->PopLocalFrame(nullptr);
#endif
}
void tankticsMobileProjectileDamageAt(int damage,double x,double y,double z){if(auto* c=MobileTouchControls::current)c->projectileDamageAt(damage,x,y,z);}
void tankticsMobileRockDestroyedAt(double x,double y,double z){if(auto* c=MobileTouchControls::current)c->projectileDamageAt(512,x,y,z);}
void tankticsMobileDamageView(double left,double top,double right,double bottom,double offset){if(auto* c=MobileTouchControls::current)c->damageView={left,top,right,bottom,offset};}
void tankticsMobileSwatchArtwork(int era,int i,int w,int h,const uint8_t* pixels){if(auto* c=MobileTouchControls::current)c->swatchArtwork(era,i,w,h,pixels);}
void tankticsMobileSwatchPalette(const uint32_t* palette){if(auto* c=MobileTouchControls::current)if(palette){bool changed=false;for(int i=0;i<256;i++)if(c->swatchPalette[i]!=palette[i]){changed=true;break;}if(changed){std::copy(palette,palette+256,c->swatchPalette.begin());for(auto& art:c->swatchArt){SDL_DestroyTexture(art.texture);art.texture=nullptr;}}}}
void tankticsMobileInitialize(){
#ifdef __ANDROID__
 const char* storage=SDL_GetAndroidInternalStoragePath();if(!storage)throw std::runtime_error("Android private storage unavailable");const auto directory=std::filesystem::path(storage)/"runtime/native-prototype/bin";if(chdir(directory.c_str())!=0)throw std::runtime_error("Android game data not prepared");SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON,"1");
#endif
}
std::filesystem::path tankticsHome(const char* executable){
#ifdef __ANDROID__
 return std::filesystem::current_path().parent_path();
#else
 return std::filesystem::absolute(executable).parent_path().parent_path();
#endif
}
int tankticsMobileViewportWidth(){int width=0,height=0;const auto* mode=SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());if(mode){width=std::max(mode->w,mode->h);height=std::min(mode->w,mode->h);}return height>0?std::clamp(int(std::lround(480.0*width/height/2))*2,640,1440):1040;}
namespace {
SDL_JoystickID physicalController=0;
// Xreal One Pro exposes display controls as an Android joystick, not a gamepad.
// Confirmed on the connected device (3318:0436); keep its HID out of game input.
bool displayAccessory(SDL_JoystickID id){return SDL_GetJoystickVendorForID(id)==0x3318&&SDL_GetJoystickProductForID(id)==0x0436;}
bool touchController(SDL_JoystickID id){if(auto* c=MobileTouchControls::current)if(id==c->id)return true;const char* name=SDL_GetJoystickNameForID(id);return name&&SDL_strcmp(name,"Tanktics Touch Controls")==0;}
void refreshControllerMode(){int count=0;auto* ids=SDL_GetGamepads(&count);SDL_JoystickID preferred=0;for(int i=0;i<count;i++)if(!touchController(ids[i])&&!displayAccessory(ids[i])){if(!preferred)preferred=ids[i];if(ids[i]==physicalController){preferred=physicalController;break;}}SDL_free(ids);physicalController=preferred;if(auto* c=MobileTouchControls::current)c->controller(preferred!=0);}
}
bool tankticsMobileControllerMode(){return physicalController!=0;}
bool tankticsMobileTouchInstructions(){const auto* c=MobileTouchControls::current;return c&&c->touchInstructions&&!c->controllerMode;}
// User restored original interpolation for all mobile movement.
bool tankticsMobileImmediateMovement(){return false;}
void tankticsMobileZoomEnabled(bool value){if(auto* c=MobileTouchControls::current)c->setZoomEnabled(value);}
SDL_Gamepad* tankticsMobileSelectGamepad(SDL_Gamepad* current){
 refreshControllerMode();const auto previous=current&&SDL_GamepadConnected(current)?SDL_GetGamepadID(current):0;
 if(previous&&!displayAccessory(previous)&&(!physicalController||previous==physicalController))return current;
 if(current)SDL_CloseGamepad(current);
 if(physicalController)if(auto* preferred=SDL_OpenGamepad(physicalController))return preferred;
 int count=0;auto* ids=SDL_GetGamepads(&count);SDL_Gamepad* fallback=nullptr;for(int i=0;i<count&&!fallback;i++)if(!displayAccessory(ids[i]))fallback=SDL_OpenGamepad(ids[i]);SDL_free(ids);return fallback;
}
MobileGameplayScope::MobileGameplayScope(SDL_Window* window):controls(new MobileTouchControls(window)){refreshControllerMode();}
MobileGameplayScope::~MobileGameplayScope(){delete static_cast<MobileTouchControls*>(controls);}
void tankticsMobileMagnetState(bool active){if(auto* c=MobileTouchControls::current)c->magnetActive=active;}
void tankticsMobilePaused(bool value){if(auto* c=MobileTouchControls::current)c->pause(value);}
void tankticsMobileCoopPing(bool value){if(auto* c=MobileTouchControls::current)c->coopPing=value;}
bool tankticsMobileAttackPreview(){const auto* c=MobileTouchControls::current;return c&&c->attackHeld;}
bool tankticsMobilePanActive(){auto* c=MobileTouchControls::current;return c&&!c->paused&&((c->gesture.primary!=-1&&c->gesture.dragged)||c->stickX||c->stickY);}
bool tankticsMobileAutoFlight(){auto* c=MobileTouchControls::current;return c&&c->flying;}
bool tankticsMobileAnchoring(){auto* c=MobileTouchControls::current;return c&&!c->paused&&c->cameraOwned;}
bool tankticsMobileControlsActive(){auto* c=MobileTouchControls::current;return c&&c->editing;}
bool tankticsMobileControlsArranging(){auto* c=MobileTouchControls::current;return c&&c->arranging;}
bool tankticsMobileControlsHelp(){auto* c=MobileTouchControls::current;return c&&c->helpOpen;}
float tankticsMobileControlsHelpScroll(){auto* c=MobileTouchControls::current;return c?c->helpScroll.offset:0;}
int tankticsMobileSensitivityPercent(){auto* c=MobileTouchControls::current;return c?int(std::lround(c->touchGain/c->defaultTouchGain*100)):100;}
int tankticsMobileControlsSelection(){auto* c=MobileTouchControls::current;return !c?-1:c->controlsNavigation?c->controlsFocus:c->editAction==2?0:c->editAction==3?1:c->editAction==0?2:c->editAction==4?3:c->editAction==5?4:c->editAction==6?5:-1;}
bool tankticsMobileControlsPressed(){auto* c=MobileTouchControls::current;return c&&(c->editFinger!=-1||c->controlsPressed);}
void tankticsMobileControlsSound(const std::function<void(int)>& sound){if(auto* c=MobileTouchControls::current)c->controlsSound=sound;}
void tankticsMobileAttackSelection(const std::function<bool()>& selected){if(auto* c=MobileTouchControls::current){c->attackSelection=selected;c->refreshAttackSelection();}}
void tankticsMobileGroupSelection(const std::function<bool()>& available,const std::function<void(int,double,double)>& event){if(auto* c=MobileTouchControls::current){c->gesture.cancelBox();c->groupSelectionAvailable=available;c->groupSelectionEvent=event;c->refreshGroupSelection();}}
void tankticsMobileLayoutEditor(bool value,bool fullSize){if(auto* c=MobileTouchControls::current)c->layoutEditor(value,fullSize);}
bool tankticsMobileGroupAssignment(){auto* c=MobileTouchControls::current;if(!c||c->paused||!c->groupPending)return false;c->groupPending=false;return true;}
bool tankticsMobileAnchor(double x,double y,double left,double top,double right,double bottom,double& dx,double& dy){auto* c=MobileTouchControls::current;return c&&c->anchor(x,y,left,top,right,bottom,dx,dy);}
void tankticsMobileSwatch(int i,float x,float y,float w,float h){if(auto* c=MobileTouchControls::current)if(i>=0&&i<6){c->swatches[i]={x,y,w,h};if(i==5&&c->swatchStrip().w<=0)c->closePalette();}}
bool tankticsMobileAdditiveEvent(){const auto* c=MobileTouchControls::current;return c&&c->scopedShift;}
bool tankticsPollEvent(SDL_Event* e,bool finishCoopSwipe){
 if(auto* c=MobileTouchControls::current){
  c->finishEvent();
  c->refreshAttackSelection();
  if(c->takeTranslatedClickRelease(*e)&&finishCoopSwipe){c->eventModifiers(*e);return true;}
 }
 refreshControllerMode();
 for(;;){while(SDL_PollEvent(e)){if(e->type==SDL_EVENT_GAMEPAD_ADDED||e->type==SDL_EVENT_GAMEPAD_REMOVED)refreshControllerMode();if((e->type==SDL_EVENT_KEY_DOWN||e->type==SDL_EVENT_KEY_UP)&&e->key.key==SDLK_AC_BACK)e->key.key=SDLK_ESCAPE;
  if(auto* c=MobileTouchControls::current){SDL_Event translated{};if(c->consumeAndTranslate(*e,translated,finishCoopSwipe)){if(translated.type){*e=translated;c->eventModifiers(*e);return true;}continue;}c->eventModifiers(*e);}return true;
 }
 // Drain queued movement/cancellation before recognizing a stationary hold.
 if(auto* c=MobileTouchControls::current){if(c->advanceHolds(MobileTouchControls::now()))continue;}return false;}
}
// Hidden user-requested FPS diagnostic, toggled from the pause-menu margins.
namespace {
struct MobileLiveFps {
 std::array<Uint64,240> frames{};int count=0;Uint64 refreshed=0;double fps=0;SDL_Renderer* owner=nullptr;
 void presented(SDL_Renderer* renderer,Uint64 now){
  if(owner!=renderer||(count&&(now<=frames[count-1]||now-frames[count-1]>=2000000000ull))){count=0;refreshed=0;fps=0;owner=renderer;}
  int keep=0;for(int i=0;i<count;i++)if(now-frames[i]<=1000000000ull)frames[keep++]=frames[i];count=keep;
  if(count==int(frames.size())){std::move(frames.begin()+1,frames.end(),frames.begin());--count;}frames[count++]=now;
  if(count>1&&(!refreshed||now-refreshed>=250000000ull)){fps=(count-1)*1000000000.0/double(now-frames[0]);refreshed=now;}
 }
 void draw(SDL_Renderer* r)const{
  int lw=0,lh=0;SDL_RendererLogicalPresentation mode;float sx=1,sy=1;SDL_Rect viewport{},clip{};SDL_BlendMode blend;Uint8 red,green,blue,alpha;
  SDL_GetRenderLogicalPresentation(r,&lw,&lh,&mode);SDL_GetRenderScale(r,&sx,&sy);SDL_GetRenderViewport(r,&viewport);SDL_GetRenderClipRect(r,&clip);const bool custom=SDL_RenderViewportSet(r),clipped=SDL_RenderClipEnabled(r);SDL_GetRenderDrawBlendMode(r,&blend);SDL_GetRenderDrawColor(r,&red,&green,&blue,&alpha);
  SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);SDL_SetRenderViewport(r,nullptr);SDL_SetRenderClipRect(r,nullptr);SDL_SetRenderScale(r,1,1);int width=0,height=0;SDL_GetRenderOutputSize(r,&width,&height);
  const float scale=std::max(1.f,height/480.f*1.5f),margin=8*scale;char label[32];if(count>1)SDL_snprintf(label,sizeof(label),"%.1f FPS",fps);else SDL_strlcpy(label,"-- FPS",sizeof(label));const float tw=SDL_strlen(label)*8*scale;
  SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(r,0,0,0,190);const SDL_FRect panel{width-margin-tw-8*scale,margin,tw+8*scale,16*scale};SDL_RenderFillRect(r,&panel);SDL_SetRenderScale(r,scale,scale);SDL_SetRenderDrawColor(r,252,240,0,255);SDL_RenderDebugText(r,(panel.x+4*scale)/scale,(panel.y+4*scale)/scale,label);
  SDL_SetRenderLogicalPresentation(r,lw,lh,mode);SDL_SetRenderViewport(r,custom?&viewport:nullptr);SDL_SetRenderClipRect(r,clipped?&clip:nullptr);SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColor(r,red,green,blue,alpha);
 }
};
MobileLiveFps mobileLiveFps;
}
bool tankticsRenderPresent(SDL_Renderer* r){if(auto* c=MobileTouchControls::current){c->refreshAttackSelection();c->draw(r);c->pumpImpact(MobileTouchControls::now());}if(tankticsMobileFpsVisible)mobileLiveFps.draw(r);const bool ok=tanktics::present60(r);if(ok&&tankticsMobileFpsVisible)mobileLiveFps.presented(r,SDL_GetTicksNS());else if(!tankticsMobileFpsVisible){mobileLiveFps.count=0;mobileLiveFps.refreshed=0;}return ok;}

void tankticsMobileSupplyRect(float x,float y,float w,float h){if(auto* c=MobileTouchControls::current)c->supplyRect={x,y,w,h};}
void tankticsMobileMapRect(float x,float y,float w,float h){if(auto* c=MobileTouchControls::current)c->mapRect={x,y,w,h};}
bool tankticsMobileMapTap(double& x,double& y){auto* c=MobileTouchControls::current;if(!c||!c->mapPending)return false;c->mapPending=false;x=c->mapX;y=c->mapY;return true;}

void tankticsMobileFlyTo(double x,double z,bool magnet){if(auto* c=MobileTouchControls::current)c->flyTo(x,z,magnet);}
bool tankticsMobileGroundTouch(double& x,double& y){auto* c=MobileTouchControls::current;return c&&c->groundTouch(x,y);}
void tankticsMobileDragTarget(double x,double z){if(auto* c=MobileTouchControls::current)c->dragTarget(x,z);}
std::array<double,2> tankticsMobileFlightStick(){
 const auto* controls=MobileTouchControls::current;
 if(!controls||controls->paused||controls->controllerMode)return {};
 return {controls->stickX,controls->stickY};
}
bool tankticsMobileSteer(double x,double z,double& h,double& v,bool& magnet,bool otherMovementQueued){auto* c=MobileTouchControls::current;return c&&c->steer(x,z,h,v,magnet,otherMovementQueued);}
