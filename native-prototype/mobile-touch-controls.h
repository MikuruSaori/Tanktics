#pragma once
#include "platform-mobile.h"
#include "mobile-touch-gesture.h"
#include <array>
#include <map>
#include <stdexcept>
#include <fstream>
struct MobileTouchControls {
 SDL_Window* window;SDL_Joystick* joystick=nullptr;SDL_JoystickID id=0;bool paused=false,controllerMode=false,cameraOwned=false,shiftHeld=false,attackHeld=false,flying=false,magnetOnArrival=false,steering=false,stopPending=false,groupPending=false;double goalX=0,goalZ=0,flightStarted=0,flightSampleX=0,flightSampleZ=0;bool flightSample=false;int settledTicks=0;SDL_Keymod inheritedMods=SDL_KMOD_NONE;
 struct Finger{int role;float x,y;bool moved=false;};std::map<SDL_FingerID,Finger> fingers;
 std::array<SDL_FRect,6> swatches{};SDL_FRect mapRect{};bool mapPending=false;double mapX=0,mapY=0;MobileTouchGesture gesture;double anchorClock=0,panX=0,panY=0,worldLeft=168,worldRight=1032,worldTop=8,worldBottom=472;
 static constexpr double touchGain=3.0;double strokeX=0,strokeY=0,mappedX=0,mappedY=0;float stickX=0,stickY=0;
 bool editing=false;int editIndex=-1,editAction=-1;SDL_FingerID editFinger=-1;float editOffsetX=0,editOffsetY=0;SDL_Texture* preview=nullptr;SDL_Renderer* previewRenderer=nullptr;std::filesystem::path layoutPath;std::array<std::array<float,2>,7> positions{};
 struct Button{float x,y;int code;const char* label;};
 inline static constexpr Button buttons[]={
  {.93f,.085f,0,"Pause"}, {-50.4f,.35f,1,"Attack"}, {-50.4f,.15f,2,"Group"}, {-50.4f,.55f,3,"Multi-Click"}, {-50.4f,.75f,4,"Magnet"}, {.93f,.83f,5,"Home"}, {.93f,.50f,6,"V Flight"}
 };
 inline static MobileTouchControls* current=nullptr;
 explicit MobileTouchControls(SDL_Window* w):window(w){
  SDL_VirtualJoystickDesc desc{};SDL_INIT_INTERFACE(&desc);desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;desc.name="Tanktics Touch Controls";
  id=SDL_AttachVirtualJoystick(&desc);if(!id||(joystick=SDL_OpenJoystick(id))==nullptr)throw std::runtime_error(SDL_GetError());current=this;
  gesture.emit=[this](auto a){if(a.kind==MobileTouchGesture::Motion){int w=0,h=0;SDL_GetWindowSize(window,&w,&h);strokeX+=a.x;strokeY+=a.y;const auto mapped=touchDisplacement(strokeX,strokeY);motion((mapped[0]-mappedX)*h/480,(mapped[1]-mappedY)*h/480);mappedX=mapped[0];mappedY=mapped[1];}else if(a.kind==MobileTouchGesture::Command)click(SDL_BUTTON_LEFT);};defaults();
#ifdef __ANDROID__
  layoutPath=std::filesystem::current_path().parent_path()/"touch-layout.ini";loadLayout();
#endif
  reset();
 }
 ~MobileTouchControls(){reset();SDL_DestroyTexture(preview);current=nullptr;if(joystick)SDL_CloseJoystick(joystick);if(id)SDL_DetachVirtualJoystick(id);}
 static double now(){return SDL_GetTicksNS()/1e9;}
 void modifiers(){SDL_SetModState(SDL_Keymod((SDL_GetModState()&~(SDL_KMOD_SHIFT|SDL_KMOD_CTRL))|inheritedMods|(shiftHeld?SDL_KMOD_SHIFT:0)|(attackHeld?SDL_KMOD_CTRL:0)));}
 void reset(){if(shiftHeld||attackHeld){shiftHeld=attackHeld=false;modifiers();}fingers.clear();gesture.reset();strokeX=strokeY=mappedX=mappedY=0;stickX=stickY=0;editIndex=editAction=-1;editFinger=-1;flying=steering=magnetOnArrival=flightSample=groupPending=cameraOwned=false;settledTicks=0;stopPending=false;mapPending=false;anchorClock=panX=panY=0;
  SDL_FilterEvents([](void* context,SDL_Event* e){const auto* self=static_cast<MobileTouchControls*>(context);return !((e->type==SDL_EVENT_MOUSE_MOTION&&e->motion.which==0xfffffffdu&&e->motion.windowID==SDL_GetWindowID(self->window))||((e->type==SDL_EVENT_MOUSE_BUTTON_DOWN||e->type==SDL_EVENT_MOUSE_BUTTON_UP)&&e->button.which==0xfffffffdu&&e->button.windowID==SDL_GetWindowID(self->window)));},this);
  if(!joystick)return;for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++)SDL_SetJoystickVirtualButton(joystick,i,false);for(int i=0;i<SDL_GAMEPAD_AXIS_COUNT;i++)SDL_SetJoystickVirtualAxis(joystick,i,i>=SDL_GAMEPAD_AXIS_LEFT_TRIGGER?-32768:0);SDL_UpdateJoysticks();
 }
 void controller(bool value){if(value==controllerMode)return;reset();controllerMode=value;SDL_Log("Mobile input mode: %s",value?"PC controller":"touch");}
 void pause(bool value){if(value!=paused){paused=value;if(!value)editing=false;reset();}}
 void motion(double dx,double dy){if(!dx&&!dy)return;SDL_Event e{};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.windowID=SDL_GetWindowID(window);e.motion.which=0xfffffffdu;e.motion.x=e.motion.y=-1;e.motion.xrel=float(dx);e.motion.yrel=float(dy);SDL_PushEvent(&e);}
 void click(Uint8 button,float x=-1,float y=-1){for(auto type:{SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}){SDL_Event e{};e.type=type;e.button.windowID=SDL_GetWindowID(window);e.button.which=0xfffffffdu;e.button.button=button;e.button.down=type==SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.x=x;e.button.y=y;SDL_PushEvent(&e);}}
 static bool inside(SDL_FRect r,float x,float y){return r.w>0&&r.h>0&&x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;}
 float buttonX(const Button& b,int width,int height)const{const auto i=size_t(&b-buttons);const float x=positions[i][0];const double left=editing?168:worldLeft;return x<0?float((left-x)*height/480):x*width;}
 float buttonY(size_t i,int height)const{return positions[i][1]*height;}
 bool buttonContains(int i,float x,float y,int width,int height)const{const auto& b=buttons[i];const float bx=buttonX(b,width,height),by=buttonY(size_t(i),height);if(i==0)return std::abs(x-bx)<height*.10f&&std::abs(y-by)<height*.035f;return std::hypot(x-bx,y-by)<height*(i==6?.105f:.09f);}
 void button(int index,bool activate){if(!activate)return;const int code=buttons[index].code;
  if(code==1||code==3){if(!shiftHeld&&!attackHeld)inheritedMods=SDL_Keymod(SDL_GetModState()&(SDL_KMOD_SHIFT|SDL_KMOD_CTRL));if(code==1)attackHeld=!attackHeld;else shiftHeld=!shiftHeld;modifiers();}
  else if(code==4)click(SDL_BUTTON_RIGHT);
  else if(code==2)groupPending=true;
  else if(code==0||code==5){for(auto type:{SDL_EVENT_KEY_DOWN,SDL_EVENT_KEY_UP}){SDL_Event e{};e.type=type;e.key.windowID=SDL_GetWindowID(window);e.key.which=0xfffffffdu;e.key.key=code==5?SDLK_Q:SDLK_P;e.key.down=type==SDL_EVENT_KEY_DOWN;SDL_PushEvent(&e);}}
 }


 static std::array<double,2> touchDisplacement(double x,double y){const double r=std::hypot(x,y);const double t=std::clamp((r-12.)/60.,0.,1.);const double gain=.75+(touchGain-.75)*t*t*(3-2*t);return {x*gain,y*gain};}
 void stopStick(){stickX=stickY=0;if(!joystick)return;SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,0);SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTY,0);SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,false);SDL_UpdateJoysticks();}
 void updateStick(float x,float y,int w,int h){flying=steering=magnetOnArrival=cameraOwned=false;stopPending=false;const float radius=h*.105f;float nx=(x-buttonX(buttons[6],w,h))/radius,ny=(y-buttonY(6,h))/radius;const float length=std::hypot(nx,ny);if(length<.12f){stopStick();return;}if(length>1){nx/=length;ny/=length;}stickX=nx;stickY=ny;SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,Sint16(std::lround(nx*32767)));SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTY,Sint16(std::lround(ny*32767)));SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,true);SDL_UpdateJoysticks();}

 void defaults(){for(size_t i=0;i<std::size(buttons);i++)positions[i]={buttons[i].x,buttons[i].y};}
 bool loadLayout(){if(layoutPath.empty())return false;std::ifstream file(layoutPath);std::string magic;int version=0;if(!(file>>magic>>version)||magic!="TANKTICS_TOUCH_LAYOUT"||(version!=1&&version!=2))return false;auto next=positions;std::array<bool,7> found{};const size_t count=version==1?6:next.size();for(size_t n=0;n<count;n++){int i;float x,y;if(!(file>>i>>x>>y)||i<0||i>=int(count)||found[i]||!std::isfinite(x)||!std::isfinite(y)||y<0||y>1||(x<0&&x!=buttons[i].x&&!(version==1&&((i==2&&x==-215)||(i>=1&&i<=4&&x==-64))))||x>1)return false;found[i]=true;next[i]={x,y};}positions=next;return true;}
 bool saveLayout()const{if(layoutPath.empty())return false;const auto temporary=layoutPath.string()+".tmp";{std::ofstream f(temporary);if(!f)return false;f.precision(9);f<<"TANKTICS_TOUCH_LAYOUT 2\n";for(size_t i=0;i<positions.size();i++)f<<i<<' '<<positions[i][0]<<' '<<positions[i][1]<<'\n';if(!f)return false;}std::error_code error;std::filesystem::rename(temporary,layoutPath,error);if(error){error.clear();std::filesystem::copy_file(temporary,layoutPath,std::filesystem::copy_options::overwrite_existing,error);if(!error){std::error_code cleanup;std::filesystem::remove(temporary,cleanup);}}if(error)SDL_Log("Mobile touch layout save failed: %s",error.message().c_str());return !error;}
 void layoutEditor(bool value){if(editing==value)return;if(!value)saveLayout();reset();editing=value;}
 void editorDone(){layoutEditor(false);for(auto type:{SDL_EVENT_KEY_DOWN,SDL_EVENT_KEY_UP}){SDL_Event e{};e.type=type;e.key.windowID=SDL_GetWindowID(window);e.key.key=SDLK_ESCAPE;e.key.down=type==SDL_EVENT_KEY_DOWN;SDL_PushEvent(&e);}}
 static int toolbar(float x,float y,int w,int h){if(y<h*.93f)return -1;if(x>w*.86f)return 0;if(x>w*.65f&&x<w*.84f)return 1;return -1;}
 bool editorTouch(const SDL_Event& e){int w=0,h=0;SDL_GetWindowSize(window,&w,&h);const auto& f=e.tfinger;const float x=f.x*w,y=f.y*h;if(!std::isfinite(x)||!std::isfinite(y)||w<=0||h<=0)return true;
  if(e.type==SDL_EVENT_FINGER_DOWN&&editFinger==-1){editFinger=f.fingerID;editAction=toolbar(x,y,w,h);editIndex=-1;if(editAction<0)for(int i=int(std::size(buttons))-1;i>=0;i--)if(buttonContains(i,x,y,w,h)){editIndex=i;editOffsetX=x-buttonX(buttons[i],w,h);editOffsetY=y-buttonY(i,h);break;}}
  if(f.fingerID!=editFinger)return true;
  if(e.type==SDL_EVENT_FINGER_MOTION&&editIndex>=0){const float radius=h*(editIndex==0?.10f:editIndex==6?.105f:.09f),left=float(168*h/480)+radius+h*.01f,right=w-radius-h*.01f;const float top=h*(editIndex==0?.035f:editIndex==6?.105f:.09f),bottom=h*(editIndex==0?.895f:editIndex==6?.78f:.84f);const float px=std::clamp(x-editOffsetX,std::min(left,right),right),py=std::clamp(y-editOffsetY,top,bottom);positions[editIndex]={px/w,py/h};}
  if(e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED){const int action=editAction;editFinger=-1;editIndex=editAction=-1;if(e.type==SDL_EVENT_FINGER_UP&&action>=0&&toolbar(x,y,w,h)==action){if(action==0)editorDone();else defaults();}}
  return true;
 }
 void drawEditor(SDL_Renderer* r,int width,int height,float scale){
  if(previewRenderer!=r){SDL_DestroyTexture(preview);preview=nullptr;previewRenderer=r;auto* image=SDL_LoadBMP("controls-preview.bmp");if(image){preview=SDL_CreateTextureFromSurface(r,image);SDL_DestroySurface(image);if(preview)SDL_SetTextureScaleMode(preview,SDL_SCALEMODE_NEAREST);}if(!preview)SDL_Log("Controls spawn preview unavailable: %s",SDL_GetError());}
  if(preview)SDL_RenderTexture(r,preview,nullptr,nullptr);else{SDL_SetRenderDrawColor(r,0,55,80,255);SDL_RenderClear(r);}
  SDL_SetRenderDrawColor(r,0,14,28,225);SDL_FRect footer{0,height*.93f,float(width),height*.07f};SDL_RenderFillRect(r,&footer);SDL_SetRenderScale(r,scale,scale);SDL_SetRenderDrawColor(r,245,230,120,255);SDL_RenderDebugText(r,(168*height/480+16)/scale,height*.952f/scale,"CONTROLS: DRAG BUTTONS");SDL_RenderDebugText(r,width*.68f/scale,height*.952f/scale,"RESET LAYOUT");SDL_RenderDebugText(r,width*.90f/scale,height*.952f/scale,"DONE");SDL_SetRenderScale(r,1,1);
 }

 bool consume(const SDL_Event& e){
  if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST||e.type==SDL_EVENT_WILL_ENTER_BACKGROUND){reset();return false;}
  if((e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&e.gaxis.which!=id&&std::abs(int(e.gaxis.value))>1966)||(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e.gbutton.which!=id)||(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_Q)){flying=steering=magnetOnArrival=cameraOwned=false;stopPending=false;}
  if(editing){if((e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which==SDL_TOUCH_MOUSEID)||((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which==SDL_TOUCH_MOUSEID))return true;if(e.type>=SDL_EVENT_FINGER_DOWN&&e.type<=SDL_EVENT_FINGER_CANCELED)return editorTouch(e);}
  if(paused)return false;
  if((e.type==SDL_EVENT_MOUSE_MOTION&&e.motion.which==SDL_TOUCH_MOUSEID)||((e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP)&&e.button.which==SDL_TOUCH_MOUSEID))return true;
  if(e.type!=SDL_EVENT_FINGER_DOWN&&e.type!=SDL_EVENT_FINGER_MOTION&&e.type!=SDL_EVENT_FINGER_UP&&e.type!=SDL_EVENT_FINGER_CANCELED)return false;
  const auto& t=e.tfinger;if(!std::isfinite(t.x)||!std::isfinite(t.y))return true;int width=0,height=0;SDL_GetWindowSize(window,&width,&height);if(width<=0||height<=0)return true;
  const float x=t.x*width,y=t.y*height;const double time=e.common.timestamp?e.common.timestamp/1e9:now();
  if(e.type==SDL_EVENT_FINGER_DOWN){int role=-1;
   if(!controllerMode)for(int i=int(std::size(buttons))-1;i>=0;i--)if(buttonContains(i,x,y,width,height)){role=i;break;}
   if(role<0&&inside(mapRect,x,y))role=200;
   if(role<0)for(int i=0;i<6;i++)if(inside(swatches[i],x,y)){role=100+i;break;}
   if(role<0&&(x<worldLeft*height/480||x>=worldRight*height/480||y<worldTop*height/480||y>=worldBottom*height/480))role=300;
   if(role==200){stopStick();for(auto& old:fingers)if(old.second.role==6)old.second.role=300;}
   if(role!=200){flying=steering=magnetOnArrival=cameraOwned=false;stopPending=false;}
   if(role<0&&gesture.fingers.empty())strokeX=strokeY=mappedX=mappedY=0;
   if(role>=0&&gesture.primary!=-1)gesture.multiple=true;
   fingers[t.fingerID]={role,x,y,false};
  }
  auto f=fingers.find(t.fingerID);if(f==fingers.end())return true;auto& finger=f->second;
  if(std::hypot(x-finger.x,y-finger.y)>=height*.0125f)finger.moved=true;
  const bool release=e.type==SDL_EVENT_FINGER_UP||e.type==SDL_EVENT_FINGER_CANCELED;
  if(finger.role==6){if(release)stopStick();else updateStick(x,y,width,height);}
  else if(finger.role<0)gesture.input(e.type,t.fingerID,x*480.0/height,y*480.0/height,time);
  else if(release&&finger.role<100){bool another=false;for(const auto& other:fingers)if(other.first!=t.fingerID&&other.second.role==finger.role)another=true;if(!another&&e.type==SDL_EVENT_FINGER_UP&&!finger.moved&&buttonContains(finger.role,x,y,width,height))button(finger.role,true);}
  else if(e.type!=SDL_EVENT_FINGER_CANCELED&&finger.role==200&&inside(mapRect,x,y)){cameraOwned=false;mapPending=true;mapX=8+(x-mapRect.x)*144/mapRect.w;mapY=8+(y-mapRect.y)*144/mapRect.h;}
  else if(release&&e.type==SDL_EVENT_FINGER_UP&&!finger.moved&&finger.role>=100&&finger.role<106&&inside(swatches[finger.role-100],x,y))click(SDL_BUTTON_LEFT,x,y);
  if(release)fingers.erase(f);return true;
 }
 // World targets feed the existing fixed-clock carrier command backend, never actor teleportation.
 void flyTo(double x,double z,bool magnet=false){if(!std::isfinite(x)||!std::isfinite(z))return;const bool starting=!flying;gesture.reset();flying=steering=true;stopPending=false;magnetOnArrival=magnet;cameraOwned=false;goalX=x;goalZ=z;flightSample=false;settledTicks=0;flightStarted=now();if(starting)SDL_Log("Mobile flight requested %.3f %.3f magnet=%d",x,z,magnet);}
 bool groundTouch(double&,double&)const{return false;}
 void dragTarget(double x,double z){if(controllerMode)return;if(!std::isfinite(x)||!std::isfinite(z))return;steering=true;stopPending=false;goalX=x;goalZ=z;}
 bool steer(double x,double z,double& h,double& v,bool& magnet){
  h=v=0;magnet=false;if(paused||(controllerMode&&!flying&&!stopPending))return false;
  if(stopPending){stopPending=false;return true;}
  if(!steering)return false;const double dx=goalX-x,dz=goalZ-z;const double distance=std::hypot(dx,dz),arrivalTolerance=flying&&magnetOnArrival?1./16:.20;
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
 void draw(SDL_Renderer* r){
  if((controllerMode||paused)&&!editing)return;int lw=0,lh=0;SDL_RendererLogicalPresentation mode;float sx=1,sy=1;SDL_Rect viewport{},clip{};
  SDL_GetRenderLogicalPresentation(r,&lw,&lh,&mode);SDL_GetRenderScale(r,&sx,&sy);SDL_GetRenderViewport(r,&viewport);SDL_GetRenderClipRect(r,&clip);const bool custom=SDL_RenderViewportSet(r),clipped=SDL_RenderClipEnabled(r);SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r,&blend);Uint8 red,green,blue,alpha;SDL_GetRenderDrawColor(r,&red,&green,&blue,&alpha);
  SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);SDL_SetRenderViewport(r,nullptr);SDL_SetRenderClipRect(r,nullptr);SDL_SetRenderScale(r,1,1);int width=0,height=0;SDL_GetRenderOutputSize(r,&width,&height);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
  const float scale=std::max(1.5f,height/480.f*1.5f);
  if(editing)drawEditor(r,width,height,scale);
  for(size_t index=0;index<std::size(buttons);index++){const auto& b=buttons[index];const float x=buttonX(b,width,height),y=buttonY(index,height),radius=height*(index==6?.105f:.09f);bool held=b.code==1?attackHeld:b.code==3?shiftHeld:false;for(const auto& finger:fingers)held|=finger.second.role==int(index);SDL_SetRenderDrawColor(r,0,held?89:66,held?130:104,held?245:235);if(index==0){SDL_FRect panel{x-height*.10f,y-height*.035f,height*.20f,height*.07f};SDL_RenderFillRect(r,&panel);SDL_SetRenderDrawColor(r,held?245:40,held?230:180,held?80:230,230);SDL_RenderRect(r,&panel);}else{SDL_Vertex vertices[65]{};int indices[192]{};SDL_FPoint outline[65]{};const SDL_FColor fill{0.f,(held?89.f:66.f)/255,(held?130.f:104.f)/255,(held?245.f:235.f)/255};vertices[0]={{x,y},fill,{0,0}};for(int i=0;i<64;i++){const double angle=i*6.283185307/64;outline[i]={x+radius*float(std::cos(angle)),y+radius*float(std::sin(angle))};vertices[i+1]={outline[i],fill,{0,0}};indices[i*3]=0;indices[i*3+1]=i+1;indices[i*3+2]=(i+1)%64+1;}outline[64]=outline[0];SDL_RenderGeometry(r,nullptr,vertices,65,indices,192);SDL_SetRenderDrawColor(r,held?252:40,held?240:180,held?0:230,255);SDL_RenderLines(r,outline,65);if(b.code==6){const float kx=x+stickX*radius*.60f,ky=y+stickY*radius*.60f;const SDL_FColor knob{0.f,.48f,.68f,1.f};vertices[0]={{kx,ky},knob,{0,0}};for(int j=0;j<64;j++){const double angle=j*6.283185307/64;vertices[j+1]={{kx+radius*.32f*float(std::cos(angle)),ky+radius*.32f*float(std::sin(angle))},knob,{0,0}};}SDL_RenderGeometry(r,nullptr,vertices,65,indices,192);}}SDL_SetRenderScale(r,scale,scale);SDL_SetRenderDrawColor(r,252,240,0,255);if(b.code==6){SDL_RenderDebugText(r,x/scale-32,(y+radius)/scale+2,"V Flight");}else if(b.code==3){SDL_RenderDebugText(r,x/scale-24,y/scale-9,"Multi-");SDL_RenderDebugText(r,x/scale-20,y/scale+1,"Click");}else SDL_RenderDebugText(r,x/scale-float(SDL_strlen(b.label))*4,y/scale-4,b.label);SDL_SetRenderScale(r,1,1);}

  SDL_SetRenderLogicalPresentation(r,lw,lh,mode);SDL_SetRenderViewport(r,custom?&viewport:nullptr);SDL_SetRenderClipRect(r,clipped?&clip:nullptr);SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);SDL_SetRenderDrawColor(r,red,green,blue,alpha);
 }
};
