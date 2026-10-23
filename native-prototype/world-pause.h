#pragma once
#include "world-pause-art.h"
// User-requested native pause navigation. P retains the recovered pause key;
// Esc and this panel are an intentional modernization, shared by both loops.
struct GameplayPausePanel {
 std::function<void(int)> sound{};bool pressed=false;
 void feedback(int event){if(sound)sound(event);}
 enum Action {None,Toggle,MainMenu,ToggleSmoothMotion,ToggleWidescreen,Toggle1610,ToggleFullscreen};int selected=0;mutable std::unique_ptr<GameplayPauseArt> art;Uint64 animationStarted=0;bool resetClock=false;double activeSeconds=0;
 Action activate(int index){return index==0?toggle():index==1?MainMenu:index==2?ToggleSmoothMotion:index==3?ToggleWidescreen:index==4?Toggle1610:ToggleFullscreen;}
 Action toggle(){resetClock=true;return Toggle;}
 double elapsed(double dt,bool paused){if(resetClock){resetClock=false;return 0;}if(paused)return 0;activeSeconds+=dt;return dt;}
 Uint64 milliseconds()const{return Uint64(activeSeconds*1000); }
 static SDL_FRect button(int index){auto row=GameplayPauseArt::option(index);row.x+=(W-640)/2;return row;}
 static bool contains(SDL_FRect r,float x,float y){return x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;}
 void opened(){selected=0;animationStarted=SDL_GetTicks();}
 Action handle(SDL_Renderer* renderer,const SDL_Event& event,bool paused){
  if(event.type==SDL_EVENT_MOUSE_BUTTON_UP&&event.button.button==SDL_BUTTON_LEFT&&pressed){pressed=false;feedback(1);}
  if(event.type==SDL_EVENT_KEY_DOWN){if(event.key.repeat)return None;const auto k=event.key.key;if(k==SDLK_P||k==SDLK_ESCAPE){feedback(1);return toggle();}if(!paused)return None;if(k==SDLK_UP||k==SDLK_DOWN||k==SDLK_TAB){selected=(selected+(k==SDLK_UP?5:1))%6;feedback(3);return None;}if(k==SDLK_RETURN||k==SDLK_KP_ENTER||k==SDLK_SPACE){feedback(1);return activate(selected);}}
  if(!paused||!renderer||(event.type!=SDL_EVENT_MOUSE_MOTION&&event.type!=SDL_EVENT_MOUSE_BUTTON_DOWN))return None;SDL_Event logical=event;if(!SDL_ConvertEventToRenderCoordinates(renderer,&logical))return None;const float x=logical.type==SDL_EVENT_MOUSE_MOTION?logical.motion.x:logical.button.x,y=logical.type==SDL_EVENT_MOUSE_MOTION?logical.motion.y:logical.button.y;for(int i=0;i<6;i++)if(contains(button(i),x,y)){if(selected!=i){selected=i;feedback(3);}if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT){pressed=true;feedback(0);return activate(i);}}return None;
 }
 void draw(SDL_Renderer* renderer,bool smoothMotion=true,bool widescreen=false,bool ten=false,bool full=false)const{
  SDL_BlendMode old;SDL_GetRenderDrawBlendMode(renderer,&old);SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawColor(renderer,0,0,0,168);SDL_FRect shade{0,0,float(W),float(H)};SDL_RenderFillRect(renderer,&shade);if(!art)art=std::make_unique<GameplayPauseArt>(renderer);art->draw(int((SDL_GetTicks()-animationStarted)/75%10),selected,smoothMotion,widescreen,ten,full);SDL_SetRenderDrawBlendMode(renderer,old);
 }
};
void gameplayPausePanelTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};GameplayPausePanel panel;std::vector<int> sounds;panel.sound=[&](int event){sounds.push_back(event);};SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;
 for(bool paused:{false,true})for(auto key:{SDLK_P,SDLK_ESCAPE}){e.key.key=key;e.key.repeat=false;check(panel.handle(nullptr,e,paused)==GameplayPausePanel::Toggle,"P/Esc toggle in both states");e.key.repeat=true;check(panel.handle(nullptr,e,paused)==GameplayPausePanel::None,"Held pause keys do not repeat");}
 e.key.repeat=false;e.key.key=SDLK_RETURN;check(panel.handle(nullptr,e,false)==GameplayPausePanel::None,"Unpaused Enter remains dialogue skip");panel.opened();for(int i=0;i<6;i++){e.key.key=SDLK_RETURN;const auto action=panel.handle(nullptr,e,true);check(action==(i==0?GameplayPausePanel::Toggle:i==1?GameplayPausePanel::MainMenu:i==2?GameplayPausePanel::ToggleSmoothMotion:i==3?GameplayPausePanel::ToggleWidescreen:i==4?GameplayPausePanel::Toggle1610:GameplayPausePanel::ToggleFullscreen),"Keyboard reaches each primary action and independent display setting");e.key.key=SDLK_TAB;panel.handle(nullptr,e,true);}check(panel.selected==0,"Tab wraps all six actions");e.key.key=SDLK_UP;panel.handle(nullptr,e,true);check(panel.selected==5,"Up wraps to borderless fullscreen");e.key.key=SDLK_ESCAPE;check(panel.handle(nullptr,e,true)==GameplayPausePanel::Toggle,"Esc resumes from every selection");check(std::count(sounds.begin(),sounds.end(),3)==7&&std::count(sounds.begin(),sounds.end(),1)==11,"Original menu hover/click events are shared with keyboard pause controls");
 const auto r=GameplayPausePanel::button(0);check(GameplayPausePanel::contains(r,r.x,r.y)&&!GameplayPausePanel::contains(r,r.x+r.w,r.y+r.h),"Hitboxes include start and exclude end");panel.toggle();check(panel.elapsed(.1,false)==0&&panel.milliseconds()==0,"Pause transition discards wall time");check(panel.elapsed(.049,false)==.049&&panel.milliseconds()==49,"Active clock advances");check(panel.elapsed(30,true)==0&&panel.milliseconds()==49,"Pause freezes presentation clock");std::cout<<checks<<" shared P/Esc pause-panel input checks passed\n";
}

void gameplayPausePointerTests(SDL_Window* window,SDL_Renderer* renderer){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};GameplayPausePanel panel;for(int i=0;i<6;i++){SDL_Event e{};e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.windowID=SDL_GetWindowID(window);e.button.button=SDL_BUTTON_LEFT;const auto r=GameplayPausePanel::button(i);check(SDL_RenderCoordinatesToWindow(renderer,r.x+r.w/2,r.y+r.h/2,&e.button.x,&e.button.y),"Project shared pause buttons through actual window/logical presentation");check(panel.handle(renderer,e,true)==(i==0?GameplayPausePanel::Toggle:i==1?GameplayPausePanel::MainMenu:i==2?GameplayPausePanel::ToggleSmoothMotion:i==3?GameplayPausePanel::ToggleWidescreen:i==4?GameplayPausePanel::Toggle1610:GameplayPausePanel::ToggleFullscreen),"Resized-window pause button clicks select the intended action");check(panel.handle(renderer,e,false)==GameplayPausePanel::None,"Pause button coordinates cannot consume normal gameplay clicks");}std::cout<<checks<<" native shared pause-button transform checks passed\n";}
