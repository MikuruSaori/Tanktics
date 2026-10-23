#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <functional>
#include <algorithm>
#include <cmath>
#include <stdexcept>

// Image filtering is a presentation-only modernization; source pixels stay intact.
struct GameplayImage {
 static void apply(SDL_Texture* texture,bool smooth){SDL_ScaleMode current;const auto desired=smooth?SDL_SCALEMODE_LINEAR:SDL_SCALEMODE_NEAREST;if(!SDL_GetTextureScaleMode(texture,&current)||(current!=desired&&!SDL_SetTextureScaleMode(texture,desired)))throw std::runtime_error(SDL_GetError());}
};

// Window dimensions follow the chosen gameplay aspect; rendering keeps its
// original pixel proportions, including the640x480 frontend in fullscreen.
struct GameplayWindow {
 inline static SDL_WindowID owner=0;inline static int windowedHeight=0;
 static bool fullscreenKey(const SDL_Event& e){return e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&(e.key.key==SDLK_F11||((e.key.key==SDLK_RETURN||e.key.key==SDLK_KP_ENTER)&&(e.key.mod&SDL_KMOD_ALT)));}
 static void fit(SDL_Window* window,bool wide,bool ten=false,int restoredHeight=0){
  if(!window)return;const float ratio=wide?(ten?16.0f/10:16.0f/9):4.0f/3;
  int width=0,height=0;if(!SDL_GetWindowSize(window,&width,&height))throw std::runtime_error(SDL_GetError());if(restoredHeight>0)height=restoredHeight;
  if(!SDL_SetWindowAspectRatio(window,ratio,ratio))throw std::runtime_error(SDL_GetError());
  if(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)return;
  SDL_Rect usable{};if(SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window),&usable))height=std::min({height,std::max(1,usable.h-64),std::max(1,int((usable.w-64)/ratio))});
  width=int(std::lround(height*ratio));if(!SDL_SetWindowSize(window,width,height)||!SDL_SyncWindow(window))throw std::runtime_error(SDL_GetError());owner=SDL_GetWindowID(window);windowedHeight=height;
 }
 static void apply(SDL_Window* window,bool fullscreen,bool wide,bool ten=false){
  const bool wasFullscreen=(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0;const auto id=SDL_GetWindowID(window);int restore=wasFullscreen&&!fullscreen&&owner==id?windowedHeight:0;if(!wasFullscreen&&fullscreen){int width=0;owner=id;if(!SDL_GetWindowSize(window,&width,&windowedHeight))throw std::runtime_error(SDL_GetError());}
  if(!SDL_SetWindowFullscreen(window,fullscreen)||!SDL_SyncWindow(window))throw std::runtime_error(SDL_GetError());fit(window,wide,ten,restore);
 }
};

// The frontend owns SDL/window/renderer; each visit owns fresh Training state.
struct TrainingSceneHost {
 SDL_Window* window=nullptr;
 SDL_Renderer* renderer=nullptr;
 int fxVolume=75;
 bool verifyOpening=false,quitRequested=false,flamethrowerDemo=false;
 int winner=-1;
 std::string error;
 bool smoothImage=false;
 std::function<void(bool)> smoothImageChanged{};
 void toggleSmoothImage(){smoothImage=!smoothImage;if(smoothImageChanged)smoothImageChanged(smoothImage);}
 bool smoothMotion=true;
 std::function<void(bool)> smoothMotionChanged{};
 void toggleSmoothMotion(){smoothMotion=!smoothMotion;if(smoothMotionChanged)smoothMotionChanged(smoothMotion);}
 bool widescreen=false,wide1610=false;
 std::function<void(bool,bool)> widescreenChanged{};
 void toggleWidescreen(bool ten=false){const bool enabled=!(widescreen&&wide1610==ten);widescreen=enabled;wide1610=enabled&&ten;if(widescreenChanged)widescreenChanged(widescreen,wide1610);}
 std::function<void(int)> pauseSound{};
 bool fullscreen=true;
 std::function<void(bool)> fullscreenChanged{};
 void toggleFullscreen(){fullscreen=!fullscreen;GameplayWindow::apply(window,fullscreen,widescreen,wide1610);if(fullscreenChanged)fullscreenChanged(fullscreen);}
 bool displayEvent(const SDL_Event& event){if(!GameplayWindow::fullscreenKey(event))return false;toggleFullscreen();return true;}
};
int playTrainingScene(TrainingSceneHost& host);
int playLevelPreview(TrainingSceneHost& host,const std::string& level,bool test=false);
int trainingSceneSelfTest(bool seekingOnly=false);
int trainingSceneCombatTest();

inline bool trainingInspectionKey(SDL_Keycode key,SDL_Keymod mod){
 switch(key){case SDLK_F1:case SDLK_G:case SDLK_R:case SDLK_T:case SDLK_P:case SDLK_E:case SDLK_F:case SDLK_U:case SDLK_N:case SDLK_I:case SDLK_B:return true;default:break;}
 return (mod&SDL_KMOD_SHIFT)&&(key==SDLK_LEFT||key==SDLK_RIGHT||key==SDLK_UP||key==SDLK_DOWN);
}
