#pragma once
#include "platform-mobile.h"
#include "mobile-touch-gesture.h"
#include "menu-list-scroll.h"
#include <array>
#include <map>
#include <stdexcept>
#include <fstream>
#include <memory>
#include <vector>
SDL_Texture* tankticsCreateCoopPingIcon(SDL_Renderer* renderer);
struct MobileTouchControls {
 unsigned hapticCount=0;bool paletteOpen=false;int paletteEra=-1;SDL_Renderer* paletteRenderer=nullptr;
 std::function<bool()> attackSelection;bool attackAvailable=false;
 std::function<bool()> groupSelectionAvailable;std::function<void(int,double,double)> groupSelectionEvent;
 void refreshGroupSelection(){const bool enabled=groupSelectionAvailable&&groupSelectionAvailable()&&!paused&&!editing;if(!enabled&&gesture.boxing)gesture.cancelChord();gesture.boxSelection=enabled;}
 unsigned impactHapticCount=0;int impactPending=0,impactLastStrength=0;double impactLast=-1;
 struct DamagePoint{double x=0,y=0,z=0;int damage=0;};std::array<DamagePoint,64> damagePoints{};size_t damagePointCount=0;std::array<double,5> damageView{};
 void projectileDamageAt(int damage,double x,double y,double z){if(damage<=0||paused||editing||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))return;for(size_t i=0;i<damagePointCount;i++)if(damagePoints[i].x==x&&damagePoints[i].y==y&&damagePoints[i].z==z){damagePoints[i].damage=std::max(damagePoints[i].damage,damage);return;}if(damagePointCount<damagePoints.size())damagePoints[damagePointCount++]={x,y,z,damage};else{auto weakest=std::min_element(damagePoints.begin(),damagePoints.end(),[](const auto& a,const auto& b){return a.damage<b.damage;});if(weakest->damage<damage)*weakest={x,y,z,damage};}}
 bool weaponInDamageView(const DamagePoint& point)const{const auto& f=damageView;if(!(f[2]>f[0]&&f[3]>f[1]))return false;const double x=(point.x-point.z)*24+f[4],y=(point.x+point.z)*12+234-point.y*(6*7.9289566e-05*65536);return std::isfinite(x)&&std::isfinite(y)&&x>=f[0]&&x<f[2]&&y>=f[1]&&y<f[3];}
 void projectileDamage(int damage,bool weaponVisible){if(damage<=0||!weaponVisible||paused||editing)return;const int strength=std::clamp(64+int(std::sqrt(double(std::min(damage,1024)))*4),64,192);impactPending=std::max(impactPending,strength);}
 bool pumpImpact(double time){if(paused||editing){impactPending=0;damagePointCount=0;return false;}for(size_t i=0;i<damagePointCount;i++)projectileDamage(damagePoints[i].damage,weaponInDamageView(damagePoints[i]));damagePointCount=0;if(!impactPending||(impactLast>=0&&time-impactLast<.06))return false;const int strength=impactPending;impactPending=0;impactLast=time;tankticsMobileImpactHaptic(strength);return true;}
 struct SwatchArt{int era=-1,w=0,h=0;std::vector<uint8_t> pixels;SDL_Texture* texture=nullptr;};std::array<SwatchArt,6> swatchArt;
 std::array<uint8_t,768> paletteRgb{};bool paletteRgbLoaded=false;
 std::array<uint32_t,256> swatchPalette{};
 std::vector<uint8_t> fontGlyphs,fontPixels;std::map<std::string,SDL_Texture*> labelArt;bool fontTried=false;
 SDL_Event* translatedEvent=nullptr;
 SDL_Event translatedClickRelease{};
 bool translateCoopClick=false,immediateMovement=false;
 bool touchInstructions=true;
#ifdef __ANDROID__
 unsigned touchTimingCount=0;double touchTimingTotal=0,touchTimingMax=0;
#endif
 SDL_Window* window;SDL_Joystick* joystick=nullptr;SDL_JoystickID id=0;bool magnetActive=false,paused=false,controllerMode=false,cameraOwned=false,shiftHeld=false,attackHeld=false,flying=false,magnetOnArrival=false,steering=false,stopPending=false,groupPending=false;double goalX=0,goalZ=0,flightStarted=0,flightSampleX=0,flightSampleZ=0;bool flightSample=false;int settledTicks=0;SDL_Keymod attackBefore=SDL_KMOD_NONE;
 struct Finger{int role;float x,y;bool moved=false;float currentX=0,currentY=0,pinchX=0,pinchY=0;double down=0;bool holdFired=false;};std::map<SDL_FingerID,Finger> fingers;
 bool scopedShift=false,scopedAttack=false;SDL_Keymod shiftBefore=SDL_KMOD_NONE,attackEventBefore=SDL_KMOD_NONE;
 std::array<SDL_FRect,6> swatches{};SDL_FRect mapRect{},supplyRect{};bool mapPending=false;double mapX=0,mapY=0;MobileTouchGesture gesture;bool zoomEnabled=false,pinchCandidate=false,pinchBlocked=false,pinchStartedWithDrag=false;double pinchDistance=0,pinchStartDistance=0;double anchorClock=0,panX=0,panY=0,worldLeft=168,worldRight=1032,worldTop=8,worldBottom=472;
 static constexpr double defaultTouchGain=2.625,minTouchGain=defaultTouchGain*.25,maxTouchGain=defaultTouchGain*2,touchGainStep=defaultTouchGain*.05;double touchGain=defaultTouchGain;float stickX=0,stickY=0;
 bool helpOpen=false;MenuListScroll helpScroll{MobileGestureGuide::top,MobileGestureGuide::bottom,MobileGestureGuide::row};std::function<void(int)> controlsSound;int controlsFocus=0;bool controlsPressed=false,controlsNavigation=false;bool editing=false,arranging=false,fullSizeControls=false;int editIndex=-1,editAction=-1;SDL_FingerID editFinger=-1;float editOffsetX=0,editOffsetY=0;SDL_Texture* preview=nullptr;SDL_Renderer* previewRenderer=nullptr;SDL_Texture* magnetIcon=nullptr;SDL_Renderer* magnetRenderer=nullptr;std::filesystem::path iconRoot=std::filesystem::current_path().parent_path()/"assets";std::filesystem::path layoutPath;std::array<std::array<float,2>,8> positions{};
 struct Button{float x,y;int code;const char* label;};
 // Slots1,2,3 and5 are reserved for loading old layouts, never drawn or hit-tested.
 inline static constexpr Button buttons[]={
  {.96f,.94f,0,"Pause"}, {-148.329f,.658236f,1,""}, {-80.447f,.516815f,2,"Assign"}, {-120.088f,.57565f,3,""}, {-55.6f,.71f,4,"Magnet"}, {.94f,.83f,5,""}, {.865f,.71f,6,""}, {.865f,.898f,7,""}
 };
 inline static MobileTouchControls* current=nullptr;
 explicit MobileTouchControls(SDL_Window* w):window(w){
  SDL_VirtualJoystickDesc desc{};SDL_INIT_INTERFACE(&desc);desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;desc.name="Tanktics Touch Controls";
  id=SDL_AttachVirtualJoystick(&desc);if(!id||(joystick=SDL_OpenJoystick(id))==nullptr)throw std::runtime_error(SDL_GetError());current=this;
  gesture.emit=[this](auto a){if(a.kind==MobileTouchGesture::Motion){stopPending=false;immediateMovement=true;int w=0,h=0;SDL_GetWindowSize(window,&w,&h);const auto mapped=touchDisplacement(a.x,a.y);motion(mapped[0]*h/480,mapped[1]*h/480);}else if(a.kind>=MobileTouchGesture::BoxBegin&&a.kind<=MobileTouchGesture::BoxCancel){int w=0,h=0;SDL_GetWindowSize(window,&w,&h);if(a.kind==MobileTouchGesture::BoxBegin)tankticsMobileHaptic();if(a.kind==MobileTouchGesture::BoxMove){stopPending=false;immediateMovement=true;const auto mapped=touchDisplacement(a.x-gesture.x,a.y-gesture.y);motion(mapped[0]*h/480,mapped[1]*h/480);}if(groupSelectionEvent)groupSelectionEvent(int(a.kind)-int(MobileTouchGesture::BoxBegin),a.x*h/480.0,a.y*h/480.0);}else if(a.kind==MobileTouchGesture::Command||a.kind==MobileTouchGesture::MultiClick)click(SDL_BUTTON_LEFT,-1,-1,a.kind==MobileTouchGesture::MultiClick,false,a.kind!=MobileTouchGesture::MultiClick||gesture.boxSelection);else if(a.kind==MobileTouchGesture::AttackPreview)beginAttackPreview();else if(a.kind==MobileTouchGesture::AttackCancel)endAttackPreview();else if(a.kind==MobileTouchGesture::AttackCommand){refreshAttackSelection();if(attackHeld&&attackAvailable)click(SDL_BUTTON_LEFT,-1,-1,false,true);endAttackPreview();}};defaults();
#ifdef __ANDROID__
  layoutPath=std::filesystem::current_path().parent_path()/"touch-layout.ini";loadLayout();
#endif
  reset();
 }
 ~MobileTouchControls(){reset();for(auto& label:labelArt)SDL_DestroyTexture(label.second);for(auto& art:swatchArt)SDL_DestroyTexture(art.texture);SDL_DestroyTexture(preview);SDL_DestroyTexture(magnetIcon);current=nullptr;if(joystick)SDL_CloseJoystick(joystick);if(id)SDL_DetachVirtualJoystick(id);}
 static double now(){return SDL_GetTicksNS()/1e9;}
 void refreshAttackSelection(){attackAvailable=attackSelection&&attackSelection();if(!attackAvailable){endAttackPreview();gesture.cancelAttack();}}
 void beginAttackPreview(){refreshAttackSelection();if(!attackAvailable||attackHeld)return;attackBefore=SDL_GetModState();attackHeld=true;SDL_SetModState(SDL_Keymod(attackBefore|SDL_KMOD_CTRL));}
 void endAttackPreview(){if(!attackHeld)return;attackHeld=false;SDL_SetModState(SDL_Keymod((SDL_GetModState()&~SDL_KMOD_CTRL)|(attackBefore&SDL_KMOD_CTRL)));}
 void finishEvent(){if(scopedShift){SDL_SetModState(SDL_Keymod((SDL_GetModState()&~SDL_KMOD_SHIFT)|(shiftBefore&SDL_KMOD_SHIFT)));scopedShift=false;}if(scopedAttack){SDL_SetModState(SDL_Keymod((SDL_GetModState()&~SDL_KMOD_CTRL)|(attackEventBefore&SDL_KMOD_CTRL)));scopedAttack=false;}}
 // SDL mouse events have no modifier snapshot. Apply Shift only while the
 // ordinary host consumes this tagged event, restoring it at the next poll.
 void eventModifiers(SDL_Event& e){if(e.type!=SDL_EVENT_MOUSE_BUTTON_DOWN&&e.type!=SDL_EVENT_MOUSE_BUTTON_UP)return;if(e.button.which==0xfffffffcu){shiftBefore=SDL_GetModState();SDL_SetModState(SDL_Keymod(shiftBefore|SDL_KMOD_SHIFT));scopedShift=true;e.button.which=0xfffffffdu;}else if(e.button.which==0xfffffffbu){attackEventBefore=SDL_GetModState();SDL_SetModState(SDL_Keymod(attackEventBefore|SDL_KMOD_CTRL));scopedAttack=true;e.button.which=0xfffffffdu;}}

 void reset(){helpOpen=false;helpScroll.cancel();helpScroll.offset=0;damagePointCount=0;damageView={};impactPending=0;impactLast=-1;paletteOpen=false;finishEvent();immediateMovement=false;controlsPressed=false;endAttackPreview();shiftHeld=false;fingers.clear();gesture.reset();pinchCandidate=pinchBlocked=false;pinchDistance=pinchStartDistance=0;stickX=stickY=0;editIndex=editAction=-1;editFinger=-1;flying=steering=magnetOnArrival=flightSample=groupPending=cameraOwned=false;settledTicks=0;stopPending=false;mapPending=false;anchorClock=panX=panY=0;
  translatedClickRelease={};
  SDL_FilterEvents([](void* context,SDL_Event* e){const auto* self=static_cast<MobileTouchControls*>(context);return !((e->type==SDL_EVENT_MOUSE_MOTION&&e->motion.which==0xfffffffdu&&e->motion.windowID==SDL_GetWindowID(self->window))||((e->type==SDL_EVENT_MOUSE_BUTTON_DOWN||e->type==SDL_EVENT_MOUSE_BUTTON_UP)&&(e->button.which==0xfffffffdu||e->button.which==0xfffffffcu||e->button.which==0xfffffffbu)&&e->button.windowID==SDL_GetWindowID(self->window))||((e->type==SDL_EVENT_KEY_DOWN||e->type==SDL_EVENT_KEY_UP)&&e->key.which==0xfffffffdu&&e->key.windowID==SDL_GetWindowID(self->window)));},this);
  if(!joystick)return;for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++)SDL_SetJoystickVirtualButton(joystick,i,false);for(int i=0;i<SDL_GAMEPAD_AXIS_COUNT;i++)SDL_SetJoystickVirtualAxis(joystick,i,i>=SDL_GAMEPAD_AXIS_LEFT_TRIGGER?-32768:0);SDL_UpdateJoysticks();
 }
 void controller(bool value){if(value==controllerMode)return;reset();controllerMode=value;SDL_Log("Mobile input mode: %s",value?"PC controller":"touch");}
 void pause(bool value){if(value!=paused){paused=value;if(!value)editing=false;reset();}}
 void motion(double dx,double dy){if(!dx&&!dy)return;SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(window);e.motion.which=0xfffffffdu;e.motion.x=e.motion.y=-1;e.motion.xrel=float(dx);e.motion.yrel=float(dy);if(translatedEvent)*translatedEvent=e;else SDL_PushEvent(&e);}
 int worldFingerCount()const{int count=0;for(const auto& entry:fingers)if(entry.second.role<0)++count;return count;}
 double worldPinchDistance()const{const Finger* first=nullptr;for(const auto& entry:fingers)if(entry.second.role<0){if(first)return std::hypot(double(entry.second.currentX-first->currentX),double(entry.second.currentY-first->currentY));first=&entry.second;}return 0;}
 // A second contact never replaces the original drag owner. Only deliberate
 // distance changes with Zoom enabled temporarily suppress crane movement.
 void syncPrimary(int height){auto primary=fingers.find(gesture.primary);if(primary!=fingers.end()&&height>0){gesture.x=primary->second.currentX*480.0/height;gesture.y=primary->second.currentY*480.0/height;}}
 void preparePinch(){pinchCandidate=zoomEnabled&&gesture.primary!=-1&&worldFingerCount()==2;pinchBlocked=false;pinchStartedWithDrag=gesture.dragged;pinchDistance=pinchStartDistance=pinchCandidate?worldPinchDistance():0;for(auto& entry:fingers)if(entry.second.role<0){entry.second.pinchX=entry.second.currentX;entry.second.pinchY=entry.second.currentY;}}
 void setZoomEnabled(bool value){if(value==zoomEnabled)return;zoomEnabled=value;int width=0,height=0;SDL_GetWindowSize(window,&width,&height);if(pinchBlocked)syncPrimary(height);preparePinch();}
 void pinchWheel(double ratio){if(!std::isfinite(ratio)||ratio<=0||ratio==1)return;SDL_Event e{};e.type=SDL_EVENT_MOUSE_WHEEL;e.wheel.windowID=SDL_GetWindowID(window);e.wheel.which=0xfffffffdu;e.wheel.y=float(5*std::log2(ratio));e.wheel.direction=SDL_MOUSEWHEEL_NORMAL;if(translatedEvent)*translatedEvent=e;else SDL_PushEvent(&e);}
 void pressKey(SDL_Keycode key){for(auto type:{SDL_EVENT_KEY_DOWN,SDL_EVENT_KEY_UP}){SDL_Event e{};e.type=type;e.key.windowID=SDL_GetWindowID(window);e.key.which=0xfffffffdu;e.key.key=key;e.key.down=type==SDL_EVENT_KEY_DOWN;SDL_PushEvent(&e);}}
 void click(Uint8 button,float x=-1,float y=-1,bool additive=false,bool forced=false,bool feedback=true){
  if(feedback)tankticsMobileHaptic();
  SDL_Event down{};
  down.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
  down.button.windowID=SDL_GetWindowID(window);
  down.button.which=forced?0xfffffffbu:additive?0xfffffffcu:0xfffffffdu;
  down.button.button=button;
  down.button.down=true;
  down.button.x=x;
  down.button.y=y;
  SDL_Event up=down;
  up.type=SDL_EVENT_MOUSE_BUTTON_UP;
  up.button.down=false;
  // Keep guest clicks between their preceding and following touch deltas.
  // Pushing the click onto SDL's queue would let later motion overtake it.
  if(translateCoopClick&&translatedEvent&&!translatedEvent->type&&!translatedClickRelease.type){
   *translatedEvent=down;
   translatedClickRelease=up;
  }else{
   SDL_PushEvent(&down);
   SDL_PushEvent(&up);
  }
 }
 bool takeTranslatedClickRelease(SDL_Event& event){
  if(!translatedClickRelease.type)return false;
  event=translatedClickRelease;
  translatedClickRelease={};
  return true;
 }
 static constexpr int PingButton=7;
 bool buttonEnabled(size_t i)const{return i!=1&&i!=2&&i!=3&&i!=5&&(i!=PingButton||editing||coopPing);}
 static bool inside(SDL_FRect r,float x,float y){return r.w>0&&r.h>0&&x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;}
 float buttonX(const Button& b,int width,int height)const{const auto i=size_t(&b-buttons);const float x=positions[i][0];const double left=editing?168:worldLeft;return x<0?float((left-x)*height/480):x*width;}
 static constexpr float buttonRadius(size_t i){return i==0?.04f:i==4||i==6?.105f:i==PingButton?.05535f:i==5?.075f:.065f;}
 bool coopPing=false;
 bool pingContains(float x,float y,int width,int height)const{
  return coopPing&&!controllerMode&&buttonContains(PingButton,x,y,width,height);
 }
 std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> pingIcon{nullptr,SDL_DestroyTexture};
 SDL_Renderer* pingIconRenderer=nullptr;
 void drawPingIcon(SDL_Renderer* renderer,float x,float y,float radius){
  if(renderer!=pingIconRenderer){pingIcon.reset();pingIconRenderer=renderer;}
  if(!pingIcon)pingIcon.reset(tankticsCreateCoopPingIcon(renderer));
  float width=0,height=0;
  if(!pingIcon||!SDL_GetTextureSize(pingIcon.get(),&width,&height))return;
  const float scale=radius*1.40f/std::max(width,height);
  const SDL_FRect bounds{x-width*scale/2,y-height*scale/2,width*scale,height*scale};
  SDL_RenderTexture(renderer,pingIcon.get(),nullptr,&bounds);
 }
 float buttonY(size_t i,int height)const{return (editing&&arranging&&i==0?std::min(positions[i][1],.88f):positions[i][1])*height;}
 bool buttonContains(int i,float x,float y,int width,int height)const{if(!buttonEnabled(size_t(i)))return false;const auto& b=buttons[i];const float bx=buttonX(b,width,height),by=buttonY(size_t(i),height);return std::hypot(x-bx,y-by)<height*buttonRadius(size_t(i));}
 void button(int index,bool activate){if(!activate||!buttonEnabled(size_t(index)))return;const int code=buttons[index].code;

  if(code==4)click(SDL_BUTTON_RIGHT);
  else if(code==2)groupPending=true;
  else if(code==0){tankticsMobileHaptic();pressKey(SDLK_P);}
 }


 std::array<double,2> touchDisplacement(double x,double y)const{return {x*touchGain,y*touchGain};}
 void stopStick(){stickX=stickY=0;if(!joystick)return;SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,0);SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTY,0);SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,false);SDL_UpdateJoysticks();}
 void updateStick(float x,float y,int w,int h){immediateMovement=true;flying=steering=magnetOnArrival=cameraOwned=false;stopPending=false;const float radius=h*.105f;float nx=(x-buttonX(buttons[6],w,h))/radius,ny=(y-buttonY(6,h))/radius;const float length=std::hypot(nx,ny);if(length<.12f){stopStick();return;}if(length>1){nx/=length;ny/=length;}stickX=nx;stickY=ny;SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,Sint16(std::lround(nx*32767)));SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTY,Sint16(std::lround(ny*32767)));SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,true);SDL_UpdateJoysticks();}

 void alignPauseEdges(){int width=0,height=0;SDL_GetWindowSize(window,&width,&height);if(width>0&&height>0)positions[0][1]=std::clamp(1.f-(1.f-positions[0][0])*width/height,buttonRadius(0),1.f-buttonRadius(0));} void defaults(){for(size_t i=0;i<std::size(buttons);i++)positions[i]={buttons[i].x,buttons[i].y};alignPauseEdges();}
 void alignRadials(){
  int w=0,h=0;SDL_GetWindowSize(window,&w,&h);if(w<=0||h<=0)return;
  const float mx=buttonX(buttons[4],w,h),my=buttonY(4,h),radius=h*.20f,edge=h*buttonRadius(1),left=float(worldLeft*h/480),bottom=h*.93f;
  for(int vertical:{-1,1})for(int horizontal:{1,-1}){const float ax=mx+horizontal*radius*.965925826f,ay=my+vertical*radius*.258819045f,bx=mx+horizontal*radius*.258819045f,by=my+vertical*radius*.965925826f;
   if(std::min(ax,bx)-edge<left||std::max(ax,bx)+edge>w||std::min(ay,by)-edge<0||std::max(ay,by)+edge>bottom)continue;
   positions[1]={float(positions[4][0]<0?-(ax*480/h-worldLeft):ax/w),ay/h};positions[2]={float(positions[4][0]<0?-(bx*480/h-worldLeft):bx/w),by/h};return;
  }
 }
 bool loadLayout(){
  if(layoutPath.empty())return false;std::ifstream file(layoutPath);std::string magic;int version=0;if(!(file>>magic>>version)||magic!="TANKTICS_TOUCH_LAYOUT"||version<1||version>8)return false;
  double gain=defaultTouchGain;if(version>=3){std::string key;if(!(file>>key>>gain)||key!="sensitivity"||!std::isfinite(gain)||gain<(version<7?.375:minTouchGain)||gain>(version<7?3.:maxTouchGain))return false;}
  auto next=positions;std::array<bool,std::size(buttons)> found{};const size_t count=version==1?6:version<8?7:next.size();
  if(version<8)next[PingButton]={buttons[PingButton].x,buttons[PingButton].y};
  for(size_t n=0;n<count;n++){int i;float x,y;if(!(file>>i>>x>>y)||i<0||i>=int(count)||found[i]||!std::isfinite(x)||!std::isfinite(y)||y<0||y>1||(x<0&&!(version>=4&&i>=1&&i<=4&&x>=-640)&&x!=buttons[i].x&&!(i>=1&&i<=4&&(x==-50.4f||x==-55.6f||x==-146.8f))&&!(version==1&&((i==2&&x==-215)||(i>=1&&i<=4&&x==-64))))||x>1)return false;found[i]=true;next[i]={x,y};}
  positions=next;touchGain=std::clamp(gain,minTouchGain,maxTouchGain);if(version<4)alignRadials();if(version<5)positions[0]={buttons[0].x,buttons[0].y};if(version<6)alignPauseEdges();if(version<8)saveLayout();return true;
 }
 bool saveLayout()const{if(layoutPath.empty())return false;const auto temporary=layoutPath.string()+".tmp";{std::ofstream f(temporary);if(!f)return false;f.precision(9);f<<"TANKTICS_TOUCH_LAYOUT 8\nsensitivity "<<touchGain<<'\n';for(size_t i=0;i<positions.size();i++)f<<i<<' '<<positions[i][0]<<' '<<positions[i][1]<<'\n';if(!f)return false;}std::error_code error;std::filesystem::rename(temporary,layoutPath,error);if(error){error.clear();std::filesystem::copy_file(temporary,layoutPath,std::filesystem::copy_options::overwrite_existing,error);if(!error){std::error_code cleanup;std::filesystem::remove(temporary,cleanup);}}if(error)SDL_Log("Mobile touch layout save failed: %s",error.message().c_str());return !error;}
 void layoutEditor(bool value,bool fullSize=false){if(editing==value)return;if(!value)saveLayout();reset();editing=value;fullSizeControls=fullSize;arranging=false;controlsFocus=1;controlsNavigation=controllerMode;}
 void openHelp(){reset();helpOpen=true;controlsFocus=5;}
 void editorDone(){if(helpOpen){helpOpen=false;helpScroll.cancel();controlsPressed=false;controlsFocus=5;return;}if(arranging){saveLayout();reset();arranging=false;return;}layoutEditor(false);for(auto type:{SDL_EVENT_KEY_DOWN,SDL_EVENT_KEY_UP}){SDL_Event e{};e.type=type;e.key.windowID=SDL_GetWindowID(window);e.key.key=SDLK_ESCAPE;e.key.down=type==SDL_EVENT_KEY_DOWN;SDL_PushEvent(&e);}}
 static int toolbar(float x,float y,int w,int h){if(y<h*.93f)return -1;if(x>w*.86f)return 0;if(x>w*.65f&&x<w*.84f)return 1;return -1;}

 SDL_FPoint controlsPoint(float x,float y,int w,int h)const{const SDL_FPoint p{x*480.f/h-(w*480.f/h-640)/2,y*480.f/h};return p;}
 int controlsHit(float x,float y,int w,int h)const{const auto p=controlsPoint(x,y,w,h);const SDL_FRect close=fullSizeControls?SDL_FRect{520,205,40,40}:SDL_FRect{500,208,36,36};if(p.x>=close.x&&p.x<=close.x+close.w&&p.y>=close.y&&p.y<=close.y+close.h)return 0;if(helpOpen)return -1;if(p.y>=341&&p.y<=375){if(p.x>=102&&p.x<=136)return 4;if(p.x>=430&&p.x<=464)return 5;}if(p.x>=142&&p.x<430&&p.y>=332&&p.y<=385)return 2;if(p.y>=222&&p.y<=278){if(p.x>=140&&p.x<=335)return 3;if(p.x>=345&&p.x<=485)return 6;}return -1;}
 bool helpTouch(const SDL_Event& e,int w,int h,float x,float y){
  const auto p=controlsPoint(x,y,w,h);const auto id=e.tfinger.fingerID;
  if(e.type==SDL_EVENT_FINGER_DOWN&&editFinger==-1){editFinger=id;controlsNavigation=false;editAction=controlsHit(x,y,w,h);if(editAction==0){if(controlsSound)controlsSound(0);}else if(p.x>=100&&p.x<540&&helpScroll.contains(p.y)){editAction=7;helpScroll.begin(p.y);}}
  if(id!=editFinger)return true;
  if(e.type==SDL_EVENT_FINGER_MOTION&&editAction==7)helpScroll.motion(p.y,int(MobileGestureGuide::lines.size()));
  if(e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED){const int action=editAction;editFinger=-1;editAction=-1;helpScroll.finish();if(action==0){if(controlsSound)controlsSound(1);if(e.type==SDL_EVENT_FINGER_UP&&controlsHit(x,y,w,h)==0){tankticsMobileHaptic();editorDone();}}}return true;
 }
 void sensitivityAt(float x,int w,int h){const double px=controlsPoint(x,0,w,h).x;const double t=std::clamp((px-165)/236.,0.,1.);touchGain=std::clamp(std::round((minTouchGain+t*(maxTouchGain-minTouchGain))/touchGainStep)*touchGainStep,minTouchGain,maxTouchGain);}
 bool controlsTouch(const SDL_Event& e,int w,int h,float x,float y){const auto id=e.tfinger.fingerID;if(e.type==SDL_EVENT_FINGER_DOWN&&editFinger==-1){editFinger=id;controlsNavigation=false;editAction=controlsHit(x,y,w,h);if(controlsSound&&(editAction==0||editAction==3||editAction==4||editAction==5||editAction==6))controlsSound(0);if(editAction==2||editAction==4||editAction==5)controlsFocus=0;else if(editAction==3)controlsFocus=1;else if(editAction==6)controlsFocus=5;if(editAction==2)sensitivityAt(x,w,h);}if(id!=editFinger)return true;if(e.type==SDL_EVENT_FINGER_MOTION&&editAction==2)sensitivityAt(x,w,h);if(e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED){const int action=editAction;editFinger=-1;editAction=-1;if(controlsSound&&(action==0||action==3||action==4||action==5||action==6))controlsSound(1);if(e.type==SDL_EVENT_FINGER_UP){if(action==2)saveLayout();else if(action>=0&&controlsHit(x,y,w,h)==action){tankticsMobileHaptic();if(action==0)editorDone();else if(action==6)openHelp();else if(action==3){reset();arranging=true;}else if(action==4||action==5){touchGain=std::clamp(touchGain+(action==4?-touchGainStep:touchGainStep),minTouchGain,maxTouchGain);saveLayout();}}}}return true;}
 bool editorTouch(const SDL_Event& e){int w=0,h=0;SDL_GetWindowSize(window,&w,&h);const auto& f=e.tfinger;const float x=f.x*w,y=f.y*h;if(!std::isfinite(x)||!std::isfinite(y)||w<=0||h<=0)return true;if(helpOpen)return helpTouch(e,w,h,x,y);if(!arranging)return controlsTouch(e,w,h,x,y);
  if(e.type==SDL_EVENT_FINGER_DOWN&&editFinger==-1){editFinger=f.fingerID;editAction=toolbar(x,y,w,h);editIndex=-1;if(editAction<0)for(int i=int(std::size(buttons))-1;i>=0;i--)if(buttonContains(i,x,y,w,h)){editIndex=i;editOffsetX=x-buttonX(buttons[i],w,h);editOffsetY=y-buttonY(i,h);break;}}
  if(f.fingerID!=editFinger)return true;
  if(e.type==SDL_EVENT_FINGER_MOTION&&editIndex>=0){const float radius=h*(buttonRadius(size_t(editIndex))),left=float(168*h/480)+radius+h*.01f,right=w-radius-h*.01f;const float top=h*(buttonRadius(size_t(editIndex))),bottom=h*(editIndex==PingButton?.90f:editIndex==0?.88f:editIndex==6?.78f:.84f);const float px=std::clamp(x-editOffsetX,std::min(left,right),right),py=std::clamp(y-editOffsetY,top,bottom);positions[editIndex]={px/w,py/h};}
  if(e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED){const int action=editAction;editFinger=-1;editIndex=editAction=-1;if(e.type==SDL_EVENT_FINGER_UP&&action>=0&&toolbar(x,y,w,h)==action){tankticsMobileHaptic();if(action==0)editorDone();else defaults();}}
  return true;
 }

 void loadMagnetIcon(SDL_Renderer* r){if(magnetRenderer==r)return;SDL_DestroyTexture(magnetIcon);magnetIcon=nullptr;magnetRenderer=r;std::ifstream colors(iconRoot/"palette.rgb",std::ios::binary),image(iconRoot/"cursor_0.idx",std::ios::binary);std::array<unsigned char,768> palette{};std::array<unsigned char,1296> pixels{};if(!colors.read(reinterpret_cast<char*>(palette.data()),palette.size())||!image.read(reinterpret_cast<char*>(pixels.data()),pixels.size())){SDL_Log("Mobile magnet button artwork unavailable");return;}auto* surface=SDL_CreateSurface(36,36,SDL_PIXELFORMAT_RGBA32);if(!surface)return;for(int y=0;y<36;y++)for(int x=0;x<36;x++){const auto index=pixels[y*36+x];auto* out=static_cast<unsigned char*>(surface->pixels)+y*surface->pitch+x*4;out[0]=palette[index*3];out[1]=palette[index*3+1];out[2]=palette[index*3+2];const int arrowEdge[]={-1,9,8,8,9,11,10,8,7,6,6,5,4};out[3]=index&&!(y<13&&x<=arrowEdge[y])?255:0;}magnetIcon=SDL_CreateTextureFromSurface(r,surface);SDL_DestroySurface(surface);if(magnetIcon){SDL_SetTextureBlendMode(magnetIcon,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(magnetIcon,SDL_SCALEMODE_NEAREST);}}
 void drawEditor(SDL_Renderer* r,int width,int height){
  if(previewRenderer!=r){SDL_DestroyTexture(preview);preview=nullptr;previewRenderer=r;auto* image=SDL_LoadBMP("controls-preview.bmp");if(image){preview=SDL_CreateTextureFromSurface(r,image);SDL_DestroySurface(image);if(preview)SDL_SetTextureScaleMode(preview,SDL_SCALEMODE_NEAREST);}if(!preview)SDL_Log("Controls spawn preview unavailable: %s",SDL_GetError());}
  if(preview)SDL_RenderTexture(r,preview,nullptr,nullptr);else{SDL_SetRenderDrawColor(r,0,55,80,255);SDL_RenderClear(r);}
 }
 void drawEditorFooter(SDL_Renderer* r,int width,int height,float scale){
  SDL_SetRenderDrawColor(r,0,14,28,225);SDL_FRect footer{0,height*.93f,float(width),height*.07f};SDL_RenderFillRect(r,&footer);SDL_SetRenderScale(r,scale,scale);SDL_SetRenderDrawColor(r,245,230,120,255);SDL_RenderDebugText(r,(168*height/480+16)/scale,height*.952f/scale,"CONTROLS: DRAG BUTTONS");SDL_RenderDebugText(r,width*.68f/scale,height*.952f/scale,"RESET LAYOUT");SDL_RenderDebugText(r,width*.90f/scale,height*.952f/scale,"DONE");SDL_SetRenderScale(r,1,1);
 }


 bool controlsKey(const SDL_Event& e){if(!editing)return false;SDL_Keycode key=SDLK_UNKNOWN;bool down=false,up=false;if(e.type==SDL_EVENT_KEY_DOWN||e.type==SDL_EVENT_KEY_UP){key=e.key.key;down=e.type==SDL_EVENT_KEY_DOWN;up=!down;}else if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||e.type==SDL_EVENT_GAMEPAD_BUTTON_UP){down=e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN;up=!down;switch(e.gbutton.button){case SDL_GAMEPAD_BUTTON_DPAD_UP:key=SDLK_UP;break;case SDL_GAMEPAD_BUTTON_DPAD_DOWN:key=SDLK_DOWN;break;case SDL_GAMEPAD_BUTTON_DPAD_LEFT:key=SDLK_LEFT;break;case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:key=SDLK_RIGHT;break;case SDL_GAMEPAD_BUTTON_SOUTH:key=SDLK_RETURN;break;case SDL_GAMEPAD_BUTTON_EAST:key=SDLK_ESCAPE;break;default:return false;}}else return false;
 if(key==SDLK_ESCAPE){if(down)editorDone();return true;}if(helpOpen){if(key==SDLK_UP||key==SDLK_DOWN){if(down)helpScroll.move(key==SDLK_UP?-MobileGestureGuide::row:MobileGestureGuide::row,int(MobileGestureGuide::lines.size()));return true;}if(key==SDLK_RETURN||key==SDLK_SPACE){if(down){controlsPressed=true;if(controlsSound)controlsSound(0);}else if(up&&controlsPressed){controlsPressed=false;if(controlsSound)controlsSound(1);editorDone();}return true;}return true;}if(arranging)return false;if(key==SDLK_UP||key==SDLK_DOWN){if(down){controlsNavigation=true;const int order[]{1,0,2};int index=0;while(index<2&&order[index]!=(controlsFocus==5?1:controlsFocus))++index;controlsFocus=order[(index+(key==SDLK_UP?2:1))%3];}return true;}if(key==SDLK_LEFT||key==SDLK_RIGHT){if(down){controlsNavigation=true;if(controlsFocus==1||controlsFocus==5){controlsFocus=key==SDLK_RIGHT?5:1;return true;}controlsFocus=0;touchGain=std::clamp(touchGain+(key==SDLK_LEFT?-touchGainStep:touchGainStep),minTouchGain,maxTouchGain);saveLayout();}return true;}if(key==SDLK_RETURN||key==SDLK_SPACE){controlsNavigation=true;if(down){controlsPressed=true;if(controlsSound&&controlsFocus)controlsSound(0);}else if(up&&controlsPressed){controlsPressed=false;if(controlsSound&&controlsFocus)controlsSound(1);if(controlsFocus==5)openHelp();else if(controlsFocus==1){reset();arranging=true;}else if(controlsFocus==2)editorDone();}return true;}return false;
 }
 // Deliver converted movement within the current SDL polling batch. Re-queuing
 // it would place it behind SDL's end-of-batch sentinel and add a full frame.
 bool minimapHold(Finger& finger,double time){if(finger.role!=200||finger.holdFired||finger.moved||time-finger.down<.25||!inside(mapRect,finger.currentX,finger.currentY))return false;finger.holdFired=true;pressKey(SDLK_BACKSPACE);return true;}
 bool advanceHolds(double time){if(paused||editing)return false;for(auto& entry:fingers){auto& f=entry.second;if(paletteOpen&&f.role>=500&&f.role<506&&!f.moved&&!f.holdFired&&time-f.down>=.40){f.holdFired=true;groupKey(f.role-500,true);closePalette();return true;}}const bool wasHeld=gesture.held;refreshGroupSelection();gesture.advance(time);bool emitted=!wasHeld&&gesture.held;for(auto& entry:fingers)emitted=minimapHold(entry.second,time)||emitted;return emitted;}
 bool consumeAndTranslate(const SDL_Event& e,SDL_Event& output,bool finishCoopSwipe=false){
  struct Reset{MobileTouchControls& self;~Reset(){self.translatedEvent=nullptr;self.translateCoopClick=false;}} resetTranslation{*this};
  translatedEvent=&output;
  translateCoopClick=finishCoopSwipe;
  const bool consumed=consume(e,finishCoopSwipe);
  if(output.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
   output.common.timestamp=e.common.timestamp;
   translatedClickRelease.common.timestamp=e.common.timestamp;
  }
  if(output.type==SDL_EVENT_MOUSE_MOTION||output.type==SDL_EVENT_MOUSE_WHEEL){output.common.timestamp=e.common.timestamp;
#ifdef __ANDROID__
   const auto clock=SDL_GetTicksNS();if(e.common.timestamp&&clock>=e.common.timestamp){const double age=(clock-e.common.timestamp)/1e6;touchTimingTotal+=age;touchTimingMax=std::max(touchTimingMax,age);if(++touchTimingCount==120){SDL_Log("TouchTiming native queue: samples=%u average=%.2fms max=%.2fms",touchTimingCount,touchTimingTotal/touchTimingCount,touchTimingMax);touchTimingCount=0;touchTimingTotal=touchTimingMax=0;}}
#endif
  }
  return consumed;
 }
 bool consume(const SDL_Event& e,bool finishCoopSwipe=false){
  // Generated virtual mouse/keyboard/gamepad events must not hide touch instructions.
  if(e.type==SDL_EVENT_FINGER_DOWN)touchInstructions=true;
  else if((e.type==SDL_EVENT_KEY_DOWN&&e.key.which!=0xfffffffdu)||
          (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.which!=0xfffffffdu&&e.button.which!=SDL_TOUCH_MOUSEID)||
          (e.type==SDL_EVENT_MOUSE_MOTION&&(e.motion.xrel||e.motion.yrel)&&e.motion.which!=0xfffffffdu&&e.motion.which!=SDL_TOUCH_MOUSEID)||
          (e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e.gbutton.which!=id)||
          (e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&e.gaxis.which!=id&&std::abs(int(e.gaxis.value))>1966))touchInstructions=false;
  if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST||e.type==SDL_EVENT_WILL_ENTER_BACKGROUND){reset();return false;}
  if((e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&e.gaxis.which!=id&&std::abs(int(e.gaxis.value))>1966)||(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e.gbutton.which!=id)||(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_Q)){flying=steering=magnetOnArrival=cameraOwned=false;stopPending=false;}
  if((e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&e.gaxis.which!=id&&std::abs(int(e.gaxis.value))>1966)||(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e.gbutton.which!=id)||(e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which!=0xfffffffdu&&e.motion.which!=SDL_TOUCH_MOUSEID))immediateMovement=false;
  if(editing&&helpOpen&&e.type==SDL_EVENT_MOUSE_WHEEL){helpScroll.move(-e.wheel.y*MobileGestureGuide::row,int(MobileGestureGuide::lines.size()));return true;}if(controlsKey(e))return true;
  if(editing){if((e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which==SDL_TOUCH_MOUSEID)||((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which==SDL_TOUCH_MOUSEID))return true;if(e.type>=SDL_EVENT_FINGER_DOWN&&e.type<=SDL_EVENT_FINGER_CANCELED)return editorTouch(e);}
  if(paused)return false;
  if(e.type==SDL_EVENT_PINCH_BEGIN||e.type==SDL_EVENT_PINCH_UPDATE||e.type==SDL_EVENT_PINCH_END)return true;
  if((e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which==SDL_TOUCH_MOUSEID)||((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which==SDL_TOUCH_MOUSEID))return true;
  if(e.type!=SDL_EVENT_FINGER_DOWN&&e.type!=SDL_EVENT_FINGER_MOTION&&e.type!=SDL_EVENT_FINGER_UP&&e.type!=SDL_EVENT_FINGER_CANCELED)return false;
  const auto& t=e.tfinger;if(!std::isfinite(t.x)||!std::isfinite(t.y))return true;int width=0,height=0;SDL_GetWindowSize(window,&width,&height);if(width<=0||height<=0)return true;
  const float x=t.x*width,y=t.y*height;const double time=e.common.timestamp?e.common.timestamp/1e9:now();
  if(paletteOpen)return paletteTouch(e,x,y,width,height,time);
  if(e.type==SDL_EVENT_FINGER_DOWN){int role=-1;
   if(pingContains(x,y,width,height)){
    fingers[t.fingerID]={PingButton,x,y,false,x,y};
    return true;
   }
   if(!controllerMode)for(int i=int(std::size(buttons))-1;i>=0;i--)if(buttonContains(i,x,y,width,height)){role=i;break;}
   if(role<0&&inside(mapRect,x,y))role=200;
   if(role<0&&inside(supplyRect,x,y))role=201;
   if(role<0&&inside(groupOpener(height),x,y))role=100;
   if(role<0&&(x<worldLeft*height/480||x>=worldRight*height/480||y<worldTop*height/480||y>=worldBottom*height/480))role=300;
   if(role!=300){flying=steering=magnetOnArrival=cameraOwned=false;}

   if(role>=0&&gesture.primary!=-1)gesture.cancelChord();
   fingers[t.fingerID]={role,x,y,false,x,y};fingers[t.fingerID].down=time;
   if(role<0){if(pinchBlocked)syncPrimary(height);preparePinch();}
   if(role==4){bool held=false;for(const auto& other:fingers)if(other.first!=t.fingerID&&other.second.role==4)held=true;if(!held)button(4,true);}
  }
  auto f=fingers.find(t.fingerID);if(f==fingers.end())return true;auto& finger=f->second;
  if(std::hypot(x-finger.x,y-finger.y)>=height*.0125f)finger.moved=true;
  const bool release=e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED;
  if(finger.role==PingButton){
   if(release){
    if(e.type==SDL_EVENT_FINGER_UP&&!finger.moved&&pingContains(x,y,width,height)){
     tankticsMobileHaptic();
     pressKey(SDLK_Z);
    }
    fingers.erase(f);
   }
   return true;
  }
  finger.currentX=x;finger.currentY=y;
  if(finishCoopSwipe&&e.type==SDL_EVENT_FINGER_UP&&finger.role<0&&!pinchBlocked&&
     t.fingerID==gesture.primary&&!gesture.multiple&&!gesture.held&&!gesture.boxGesture){
   const double px=x*480.0/height,py=y*480.0/height;
   // Android can deliver the final pointer position with the release alone.
   if(px!=gesture.x||py!=gesture.y)gesture.input(SDL_EVENT_FINGER_MOTION,t.fingerID,px,py,time);
  }
  // Rebase the retained finger after a pinch so its next movement has no jump.
  if(finger.role<0&&release){const bool wasPinch=pinchBlocked,endedDrag=t.fingerID==gesture.primary&&gesture.dragged;refreshGroupSelection();gesture.input(e.type,t.fingerID,x*480.0/height,y*480.0/height,time);if(endedDrag&&!flying&&!stickX&&!stickY){steering=magnetOnArrival=cameraOwned=false;stopPending=true;}fingers.erase(f);if(wasPinch)syncPrimary(height);preparePinch();return true;}
  if(finger.role<0&&pinchCandidate&&zoomEnabled&&e.type==SDL_EVENT_FINGER_MOTION){
   const double distance=worldPinchDistance(),minimum=height*.025;
   if(!pinchBlocked){bool intentional=false;for(const auto& entry:fingers)if(entry.second.role<0&&(!pinchStartedWithDrag||entry.first!=gesture.primary)&&std::hypot(entry.second.currentX-entry.second.pinchX,entry.second.currentY-entry.second.pinchY)>=height*.0125)intentional=true;if(intentional&&distance>=minimum&&pinchStartDistance>=minimum&&std::abs(distance-pinchStartDistance)>=minimum){pinchBlocked=true;gesture.cancelChord();gesture.dragged=true;pinchWheel(distance/pinchStartDistance);pinchDistance=distance;}}
   else{if(distance>=minimum&&pinchDistance>=minimum)pinchWheel(distance/pinchDistance);pinchDistance=distance;}
   if(pinchBlocked){syncPrimary(height);return true;}
  }

  if(finger.role==6){if(release)stopStick();else updateStick(x,y,width,height);}
  else if(finger.role<0){gesture.input(e.type,t.fingerID,x*480.0/height,y*480.0/height,time);if(worldFingerCount()!=int(fingers.size()))gesture.cancelChord();}
  else if(release&&finger.role<100&&finger.role!=4){bool another=false;for(const auto& other:fingers)if(other.first!=t.fingerID&&other.second.role==finger.role)another=true;if(!another&&e.type==SDL_EVENT_FINGER_UP&&!finger.moved&&buttonContains(finger.role,x,y,width,height))button(finger.role,true);}
  else if(release&&e.type==SDL_EVENT_FINGER_UP&&!finger.moved&&finger.role==100&&inside(groupOpener(height),x,y)){fingers.erase(f);openPalette();return true;}
  else if(release&&e.type==SDL_EVENT_FINGER_UP&&!finger.moved&&(finger.role==200||finger.role==201)&&inside(finger.role==200?mapRect:supplyRect,x,y)){if(finger.role==200){minimapHold(finger,time);if(!finger.holdFired)pressKey(SDLK_Q);}else pressKey(SDLK_TAB);}
  if(release)fingers.erase(f);return true;
 }
 // World targets feed the existing fixed-clock carrier command backend, never actor teleportation.
 void flyTo(double x,double z,bool magnet=false){if(!std::isfinite(x)||!std::isfinite(z))return;const bool starting=!flying;gesture.reset();flying=steering=true;stopPending=false;magnetOnArrival=magnet;cameraOwned=false;goalX=x;goalZ=z;flightSample=false;settledTicks=0;flightStarted=now();if(starting)SDL_Log("Mobile flight requested %.3f %.3f magnet=%d",x,z,magnet);}
 bool groundTouch(double&,double&)const{return false;}
 void dragTarget(double x,double z){if(controllerMode)return;if(!std::isfinite(x)||!std::isfinite(z))return;steering=true;stopPending=false;goalX=x;goalZ=z;}
 bool steer(double x,double z,double& h,double& v,bool& magnet,bool otherMovementQueued=false){
  h=v=0;magnet=false;const bool touchDragActive=gesture.primary!=-1&&gesture.dragged;if(paused||(controllerMode&&!flying&&!stopPending&&!touchDragActive))return false;
  if(stopPending){if(otherMovementQueued)return false;stopPending=false;return true;}
  if(!steering)return touchDragActive&&!otherMovementQueued;const double dx=goalX-x,dz=goalZ-z;const double distance=std::hypot(dx,dz),arrivalTolerance=flying&&magnetOnArrival?1./16:.20;
  if(flying&&now()-flightStarted>20){SDL_Log("Mobile flight blocked/timed out %.3f %.3f",x,z);flying=steering=magnetOnArrival=false;return true;}
  // A fast pass through the target is not arrival: first stop, then allow
  // two stationary fixed updates so the displayed crane/load can settle too.
  const bool stationary=flightSample&&std::hypot(x-flightSampleX,z-flightSampleZ)<1./64;
  flightSampleX=x;flightSampleZ=z;flightSample=true;
  if(flying&&magnetOnArrival){if(distance<arrivalTolerance){settledTicks=stationary?settledTicks+1:0;if(settledTicks<2)return true;}else settledTicks=0;}
  if(distance<arrivalTolerance){if(flying){SDL_Log("Mobile flight arrived %.3f %.3f settled=%d",x,z,settledTicks);magnet=magnetOnArrival;flying=magnetOnArrival=false;}steering=false;cameraOwned=false;return true;}
  // Original V max is20: ground magnet zip uses40; minimap catch-up uses80.
  h=(dx-dz)*8;v=(dx+dz)*8;const double cap=flying?(magnetOnArrival?40:80):20,magnitude=std::hypot(h,v);if(magnitude>cap){h*=cap/magnitude;v*=cap/magnitude;}return true;
 }
 bool anchor(double,double,double left,double top,double right,double bottom,double& dx,double& dy){worldLeft=left;worldRight=right;worldTop=top;worldBottom=bottom;dx=dy=panX=panY=0;return false;}
 bool buttonHighlighted(size_t index)const{if(index==4)return magnetActive;bool held=index==1?attackHeld:index==3?shiftHeld:false;for(const auto& finger:fingers)held|=finger.second.role==int(index);return held;}
 SDL_FRect swatchStrip()const{SDL_FRect r{};for(const auto& s:swatches)if(s.w>0&&s.h>0){if(!r.w)r=s;else{const float right=std::max(r.x+r.w,s.x+s.w),bottom=std::max(r.y+r.h,s.y+s.h);r.x=std::min(r.x,s.x);r.y=std::min(r.y,s.y);r.w=right-r.x;r.h=bottom-r.y;}}return r;}
 SDL_FRect groupOpener(int height)const{const auto strip=swatchStrip();if(strip.w<=0)return {};const float top=mapRect.y+mapRect.h,bottom=supplyRect.y;if(mapRect.w>0&&supplyRect.w>0&&bottom>top)return {0,top,float(worldLeft*height/480),bottom-top};return strip;}
 SDL_FRect paletteRect(int w,int h)const{const float scale=h/480.f,width=std::min(344.f*scale,w-16.f),height=248.f*scale;return {std::clamp(swatchStrip().x+swatchStrip().w+10*scale,8.f,std::max(8.f,w-width-8)),std::clamp(swatchStrip().y-48*scale,8.f,std::max(8.f,h-height-8)),width,height};}
 SDL_FRect paletteTile(int i,int w,int h)const{const auto r=paletteRect(w,h);const float s=h/480.f,pad=12*s,gap=8*s,cw=(r.w-2*pad-2*gap)/3;return {r.x+pad+(i%3)*(cw+gap),r.y+42*s+(i/3)*78*s,cw,70*s};}
 void closePalette(){paletteOpen=false;for(auto& entry:fingers)entry.second.role=300;}
 void openPalette(){gesture.reset();stopStick();pinchCandidate=pinchBlocked=false;for(auto& entry:fingers)entry.second.role=300;paletteOpen=swatchStrip().w>0;}
 void groupKey(int group,bool assign){if(group<0||group>=6)return;if(controlsSound)controlsSound(0);tankticsMobileHaptic();for(auto type:{SDL_EVENT_KEY_DOWN,SDL_EVENT_KEY_UP}){SDL_Event e{};e.type=type;e.key.windowID=SDL_GetWindowID(window);e.key.which=0xfffffffdu;e.key.key=SDL_Keycode(SDLK_1+group);e.key.scancode=SDL_Scancode(SDL_SCANCODE_1+group);e.key.mod=assign?SDL_KMOD_SHIFT:SDL_KMOD_NONE;e.key.down=type==SDL_EVENT_KEY_DOWN;SDL_PushEvent(&e);}}
 bool paletteTouch(const SDL_Event& e,float x,float y,int w,int h,double time){const auto id=e.tfinger.fingerID;
  if(e.type==SDL_EVENT_FINGER_DOWN){int role=300;bool occupied=false;for(const auto& entry:fingers)occupied|=entry.second.role>=500&&entry.second.role<506;if(!occupied)for(int i=0;i<6;i++)if(inside(paletteTile(i,w,h),x,y)){role=500+i;break;}fingers[id]={role,x,y,false,x,y};fingers[id].down=time;if(!inside(paletteRect(w,h),x,y))closePalette();return true;}
  auto found=fingers.find(id);if(found==fingers.end())return true;auto& f=found->second;f.currentX=x;f.currentY=y;if(std::hypot(x-f.x,y-f.y)>=h*.0125f)f.moved=true;const int group=f.role-500;const bool valid=group>=0&&group<6&&!f.moved&&inside(paletteTile(std::clamp(group,0,5),w,h),x,y);
  if(e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED){if(e.type==SDL_EVENT_FINGER_UP&&valid&&!f.holdFired){groupKey(group,time-f.down>=.40);closePalette();}fingers.erase(id);}return true;
 }
 void swatchArtwork(int era,int i,int w,int h,const uint8_t* pixels){if(i<0||i>=6||w<1||h<1||w>256||h>256||!pixels)return;auto& a=swatchArt[i];if(a.era==era&&a.w==w&&a.h==h)return;SDL_DestroyTexture(a.texture);a.texture=nullptr;a.era=era;a.w=w;a.h=h;a.pixels.assign(pixels,pixels+size_t(w)*h);if(paletteEra!=era){paletteEra=era;closePalette();}}
 void paletteLabel(SDL_Renderer* r,const char* text,SDL_FRect target){
  if(!fontTried){fontTried=true;for(auto pair:{std::pair<const char*,std::vector<uint8_t>*>{"newhead-glyphs.bin",&fontGlyphs},{"newhead-pixels.idx",&fontPixels}}){std::ifstream f(iconRoot/pair.first,std::ios::binary);pair.second->assign(std::istreambuf_iterator<char>(f),{});}}
  auto& texture=labelArt[text];if(!texture&&paletteRgbLoaded&&fontGlyphs.size()==2048&&!fontPixels.empty()){
   auto u16=[&](size_t o){return unsigned(fontGlyphs[o])|(unsigned(fontGlyphs[o+1])<<8);};auto u32=[&](size_t o){return u16(o)|(u16(o+2)<<16);};unsigned width=0,height=0;bool valid=true;
   for(const auto* c=text;*c;c++){size_t d=static_cast<unsigned char>(*c)*8;auto w=u16(d),h=u16(d+2),o=u32(d+4);valid&=w<=256&&h<=256&&uint64_t(o)+uint64_t(w)*h<=fontPixels.size();width+=w+1;height=std::max(height,h);}valid&=width>0&&width<4096&&height>0;
   if(valid){auto* s=SDL_CreateSurface(int(width),int(height),SDL_PIXELFORMAT_RGBA32);if(s){SDL_ClearSurface(s,0,0,0,0);unsigned dx=0;for(const auto* c=text;*c;c++){size_t d=static_cast<unsigned char>(*c)*8;auto w=u16(d),h=u16(d+2),o=u32(d+4);for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){auto index=fontPixels[o+y*w+x];auto* p=static_cast<uint8_t*>(s->pixels)+y*s->pitch+(dx+x)*4;p[0]=paletteRgb[index*3];p[1]=paletteRgb[index*3+1];p[2]=paletteRgb[index*3+2];p[3]=index?255:0;}dx+=w+1;}texture=SDL_CreateTextureFromSurface(r,s);SDL_DestroySurface(s);if(texture){SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);}}}
  }
  if(texture){float w=0,h=0;SDL_GetTextureSize(texture,&w,&h);const float scale=std::min(target.w/w,target.h/h);SDL_FRect dest{target.x+(target.w-w*scale)/2,target.y+(target.h-h*scale)/2,w*scale,h*scale};SDL_RenderTexture(r,texture,nullptr,&dest);}else{SDL_SetRenderDrawColor(r,252,240,0,255);SDL_RenderDebugText(r,target.x,target.y,text);}
 }
 void paletteBox(SDL_Renderer* r,SDL_FRect box,bool held,float scale){SDL_Vertex vertices[25]{};int indices[72]{};SDL_FPoint outline[25];const float radius=8*scale;const SDL_FColor color{0,(held?95.f:53.f)/255,(held?137.f:83.f)/255,1};vertices[0]={{box.x+box.w/2,box.y+box.h/2},color,{0,0}};for(int corner=0;corner<4;corner++)for(int step=0;step<6;step++){const int i=corner*6+step;const float cx=corner==0||corner==3?box.x+radius:box.x+box.w-radius,cy=corner<2?box.y+radius:box.y+box.h-radius;const double angle=3.141592653589793+(corner+step/5.0)*1.5707963267948966;outline[i]={cx+radius*float(std::cos(angle)),cy+radius*float(std::sin(angle))};vertices[i+1]={outline[i],color,{0,0}};indices[i*3]=0;indices[i*3+1]=i+1;indices[i*3+2]=(i+1)%24+1;}outline[24]=outline[0];SDL_RenderGeometry(r,nullptr,vertices,25,indices,72);SDL_SetRenderDrawColor(r,held?252:220,held?240:0,0,255);SDL_RenderLines(r,outline,25);}
 void drawPalette(SDL_Renderer* r,int w,int h){if(!paletteOpen)return;const auto panel=paletteRect(w,h);const float scale=h/480.f;SDL_SetRenderDrawColor(r,0,30,46,255);SDL_FRect shadow{panel.x+4*scale,panel.y+4*scale,panel.w,panel.h};SDL_RenderFillRect(r,&shadow);SDL_SetRenderDrawColor(r,4,65,101,255);SDL_RenderFillRect(r,&panel);SDL_SetRenderDrawColor(r,0,162,205,255);SDL_RenderRect(r,&panel);
  if(!paletteRgbLoaded){std::ifstream f(iconRoot/"palette.rgb",std::ios::binary);paletteRgbLoaded=bool(f.read(reinterpret_cast<char*>(paletteRgb.data()),paletteRgb.size()));}if(paletteRenderer!=r){for(auto& a:swatchArt){SDL_DestroyTexture(a.texture);a.texture=nullptr;}for(auto& label:labelArt)SDL_DestroyTexture(label.second);labelArt.clear();paletteRenderer=r;}
  paletteLabel(r,"GROUPS",{panel.x+12*scale,panel.y+12*scale,100*scale,21*scale});
  const char* names[]={"CYAN","WHITE","YELLOW","RED","PINK","GREEN"};for(int i=0;i<6;i++){auto box=paletteTile(i,w,h);bool held=false;for(const auto& entry:fingers)held|=entry.second.role==500+i&&!entry.second.moved;paletteBox(r,box,held,scale);auto& a=swatchArt[i];if(!a.texture&&paletteRgbLoaded&&!a.pixels.empty()){auto* s=SDL_CreateSurface(a.w,a.h,SDL_PIXELFORMAT_RGBA32);if(s){for(int y=0;y<a.h;y++)for(int x=0;x<a.w;x++){auto index=a.pixels[y*a.w+x];auto* p=static_cast<uint8_t*>(s->pixels)+y*s->pitch+x*4;const auto color=swatchPalette[index];p[0]=uint8_t(color>>16);p[1]=uint8_t(color>>8);p[2]=uint8_t(color);p[3]=index?255:0;}a.texture=SDL_CreateTextureFromSurface(r,s);SDL_DestroySurface(s);if(a.texture){SDL_SetTextureBlendMode(a.texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(a.texture,SDL_SCALEMODE_NEAREST);}}}if(a.texture){const float zoom=std::min((box.w-16*scale)/a.w,40*scale/a.h);SDL_FRect dest{box.x+(box.w-a.w*zoom)/2,box.y+5*scale,a.w*zoom,a.h*zoom};SDL_RenderTexture(r,a.texture,nullptr,&dest);}paletteLabel(r,names[i],{box.x+4*scale,box.y+box.h-21*scale,box.w-8*scale,14*scale});}
  paletteLabel(r,"HOLD TO ASSIGN SELECTED",{panel.x+12*scale,panel.y+208*scale,panel.w-24*scale,13*scale});paletteLabel(r,"TANKS TO GROUP",{panel.x+12*scale,panel.y+226*scale,panel.w-24*scale,13*scale});
 }
 void drawHoldCue(SDL_Renderer* r,int height){
  const double time=now();for(const auto& entry:fingers){const auto& finger=entry.second;double progress=-1;
   if((finger.role==200||finger.role>=500&&finger.role<506)&&!finger.moved)progress=(time-finger.down)/.40;
   if(progress<.30)continue;progress=std::clamp(progress,0.,1.);SDL_FPoint arc[65];const int steps=std::max(1,int(progress*64));const float radius=height*.022f;
   for(int i=0;i<=steps;i++){const double angle=-1.5707963267948966+i*6.283185307179586/64;arc[i]={finger.currentX+radius*float(std::cos(angle)),finger.currentY+radius*float(std::sin(angle))};}SDL_SetRenderDrawColor(r,252,240,0,240);SDL_RenderLines(r,arc,steps+1);
  }
 }
 void draw(SDL_Renderer* r){
  if(paused&&!editing)return;if(editing&&!arranging)return;int lw=0,lh=0;SDL_RendererLogicalPresentation mode;float sx=1,sy=1;SDL_Rect viewport{},clip{};
  SDL_GetRenderLogicalPresentation(r,&lw,&lh,&mode);SDL_GetRenderScale(r,&sx,&sy);SDL_GetRenderViewport(r,&viewport);SDL_GetRenderClipRect(r,&clip);const bool custom=SDL_RenderViewportSet(r),clipped=SDL_RenderClipEnabled(r);SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r,&blend);Uint8 red,green,blue,alpha;SDL_GetRenderDrawColor(r,&red,&green,&blue,&alpha);
  SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);SDL_SetRenderViewport(r,nullptr);SDL_SetRenderClipRect(r,nullptr);SDL_SetRenderScale(r,1,1);int width=0,height=0;SDL_GetRenderOutputSize(r,&width,&height);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
  const float scale=std::max(1.5f,height/480.f*1.5f);
  if(editing)drawEditor(r,width,height);if((!controllerMode||editing)&&(!editing||arranging))loadMagnetIcon(r);
  for(size_t index=0;(!controllerMode||editing)&&(!editing||arranging)&&index<std::size(buttons);index++){if(!buttonEnabled(index))continue;const auto& b=buttons[index];const float x=buttonX(b,width,height),y=buttonY(index,height),radius=height*buttonRadius(index);const bool held=buttonHighlighted(index);SDL_SetRenderDrawColor(r,0,held?110:66,held?155:104,held?245:175);{SDL_Vertex vertices[65]{};int indices[192]{};SDL_FPoint outline[65]{};const SDL_FColor fill{0.f,(held?110.f:66.f)/255,(held?155.f:104.f)/255,(held?245.f:175.f)/255};vertices[0]={{x,y},fill,{0,0}};for(int i=0;i<64;i++){const double angle=i*6.283185307/64;outline[i]={x+radius*float(std::cos(angle)),y+radius*float(std::sin(angle))};vertices[i+1]={outline[i],fill,{0,0}};indices[i*3]=0;indices[i*3+1]=i+1;indices[i*3+2]=(i+1)%64+1;}outline[64]=outline[0];SDL_RenderGeometry(r,nullptr,vertices,65,indices,192);SDL_SetRenderDrawColor(r,held?252:40,held?240:180,held?0:230,255);SDL_RenderLines(r,outline,65);if(index==0){SDL_SetRenderDrawColor(r,252,240,0,255);const SDL_FRect bars[]={{x-radius*.38f,y-radius*.48f,radius*.23f,radius*.96f},{x+radius*.15f,y-radius*.48f,radius*.23f,radius*.96f}};SDL_RenderFillRects(r,bars,2);}if(held){const float inset=std::max(1.f,height*.0025f);for(int i=0;i<65;i++){const double angle=(i%64)*6.283185307/64;outline[i]={x+(radius-inset)*float(std::cos(angle)),y+(radius-inset)*float(std::sin(angle))};}SDL_RenderLines(r,outline,65);}if(b.code==6){const float kx=x+stickX*radius*.60f,ky=y+stickY*radius*.60f;const SDL_FColor knob{0.f,.48f,.68f,1.f};vertices[0]={{kx,ky},knob,{0,0}};for(int j=0;j<64;j++){const double angle=j*6.283185307/64;vertices[j+1]={{kx+radius*.32f*float(std::cos(angle)),ky+radius*.32f*float(std::sin(angle))},knob,{0,0}};}SDL_RenderGeometry(r,nullptr,vertices,65,indices,192);}}const float textScale=(index>=1&&index<=3)?scale*.78f:scale;SDL_SetRenderScale(r,textScale,textScale);SDL_SetRenderDrawColor(r,252,240,0,255);if(b.code==4&&magnetIcon){SDL_SetRenderScale(r,1,1);SDL_FRect icon{x-radius*.75f,y-radius*.75f,radius*1.5f,radius*1.5f};SDL_RenderTexture(r,magnetIcon,nullptr,&icon);}else if(b.code==PingButton){SDL_SetRenderScale(r,1,1);drawPingIcon(r,x,y,radius);}else if(b.code==6||b.code==0){}else SDL_RenderDebugText(r,x/textScale-float(SDL_strlen(b.label))*4,y/textScale-4,b.label);SDL_SetRenderScale(r,1,1);}

  if(!editing){drawHoldCue(r,height);drawPalette(r,width,height);}else drawEditorFooter(r,width,height,scale);
  SDL_SetRenderLogicalPresentation(r,lw,lh,mode);SDL_SetRenderViewport(r,custom?&viewport:nullptr);SDL_SetRenderClipRect(r,clipped?&clip:nullptr);SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColor(r,red,green,blue,alpha);
 }
};
