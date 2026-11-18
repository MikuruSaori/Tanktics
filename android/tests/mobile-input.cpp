#define TANKTICS_MOBILE_INPUT_TEST
#include "../../native-prototype/platform-mobile.h"
#include <iostream>
int main(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 try{
 SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");check(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD),"SDL initializes");SDL_Window* window;SDL_Renderer* renderer;
 check(SDL_CreateWindowAndRenderer("Mobile input checks",960,480,SDL_WINDOW_HIDDEN,&window,&renderer),"Create real SDL renderer");
 {
 MobileTouchControls touch(window);check(SDL_IsGamepad(touch.id),"Virtual touch device is a mapped SDL gamepad");
 auto finger=[&](SDL_EventType type,SDL_FingerID id,float x,float y){SDL_Event e{};e.type=type;e.tfinger.fingerID=id;e.tfinger.x=x;e.tfinger.y=y;check(touch.consume(e),"Touch is owned by gameplay overlay");SDL_UpdateJoysticks();};
 finger(SDL_EVENT_FINGER_DOWN,1,.14f,.76f);check(SDL_GetJoystickAxis(touch.joystick,SDL_GAMEPAD_AXIS_LEFTX)==0,"Stick center is stationary");
 finger(SDL_EVENT_FINGER_MOTION,1,.28f,.76f);check(SDL_GetJoystickAxis(touch.joystick,SDL_GAMEPAD_AXIS_LEFTX)==32767,"Horizontal stick saturates at full axis");
 finger(SDL_EVENT_FINGER_MOTION,1,.28f,1.f);const double x=SDL_GetJoystickAxis(touch.joystick,0)/32767.,y=SDL_GetJoystickAxis(touch.joystick,1)/32767.;check(x*x+y*y<=1.001&&x>0&&y>0,"Diagonal movement has a circular unit limit");
 finger(SDL_EVENT_FINGER_DOWN,2,.88f,.67f);check(SDL_GetJoystickButton(touch.joystick,SDL_GAMEPAD_BUTTON_SOUTH),"Command can be held while moving");
 finger(SDL_EVENT_FINGER_DOWN,3,.74f,.84f);check(SDL_GetJoystickButton(touch.joystick,SDL_GAMEPAD_BUTTON_WEST),"Magnet can be held independently");
 finger(SDL_EVENT_FINGER_UP,2,.88f,.67f);check(!SDL_GetJoystickButton(touch.joystick,SDL_GAMEPAD_BUTTON_SOUTH)&&SDL_GetJoystickButton(touch.joystick,SDL_GAMEPAD_BUTTON_WEST),"Releasing command keeps magnet held");
 finger(SDL_EVENT_FINGER_CANCELED,1,0,0);check(SDL_GetJoystickAxis(touch.joystick,0)==0&&SDL_GetJoystickAxis(touch.joystick,1)==0,"Canceled stick cannot remain moving");
 touch.pause(true);SDL_UpdateJoysticks();check(!SDL_GetJoystickButton(touch.joystick,SDL_GAMEPAD_BUTTON_WEST),"Pause releases all controls");
 SDL_Event e{};e.type=SDL_EVENT_FINGER_DOWN;check(!touch.consume(e),"Paused touches reach normal pause-menu mouse input");touch.pause(false);
 for(const auto& b:MobileTouchControls::buttons){finger(SDL_EVENT_FINGER_DOWN,20,b.x,b.y);check(SDL_GetJoystickButton(touch.joystick,b.button),"Each touch button maps to its real gamepad button");finger(SDL_EVENT_FINGER_UP,20,b.x,b.y);check(!SDL_GetJoystickButton(touch.joystick,b.button),"Each touch button releases");}
 finger(SDL_EVENT_FINGER_DOWN,4,.14f,.9f);e.type=SDL_EVENT_WINDOW_FOCUS_LOST;touch.consume(e);SDL_UpdateJoysticks();check(SDL_GetJoystickAxis(touch.joystick,1)==0,"Focus loss clears motion");
 SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX);SDL_SetRenderDrawColor(renderer,1,2,3,4);touch.draw(renderer);int lw,lh;SDL_RendererLogicalPresentation mode;SDL_GetRenderLogicalPresentation(renderer,&lw,&lh,&mode);check(lw==640&&lh==480&&mode==SDL_LOGICAL_PRESENTATION_LETTERBOX,"Overlay restores logical game rendering");Uint8 r,g,b,a;SDL_GetRenderDrawColor(renderer,&r,&g,&b,&a);check(r==1&&g==2&&b==3&&a==4,"Overlay restores renderer draw color");
 }
 check(MobileTouchControls::current==nullptr,"Scene teardown clears touch owner");SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();std::cout<<checks<<" real SDL mobile-input checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}
}
