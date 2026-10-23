#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <functional>

// The frontend owns SDL/window/renderer; each visit owns fresh Training state.
struct TrainingSceneHost {
 SDL_Window* window=nullptr;
 SDL_Renderer* renderer=nullptr;
 int fxVolume=75;
 bool verifyOpening=false,quitRequested=false,flamethrowerDemo=false;
 int winner=-1;
 std::string error;
 bool smoothMotion=true;
 std::function<void(bool)> smoothMotionChanged{};
 void toggleSmoothMotion(){smoothMotion=!smoothMotion;if(smoothMotionChanged)smoothMotionChanged(smoothMotion);}
 bool widescreen=false;
 std::function<void(bool)> widescreenChanged{};
 void toggleWidescreen(){widescreen=!widescreen;if(widescreenChanged)widescreenChanged(widescreen);}
};
int playTrainingScene(TrainingSceneHost& host);
int playLevelPreview(TrainingSceneHost& host,const std::string& level,bool test=false);
int trainingSceneSelfTest(bool seekingOnly=false);
int trainingSceneCombatTest();

inline bool trainingInspectionKey(SDL_Keycode key,SDL_Keymod mod){
 switch(key){case SDLK_F1:case SDLK_G:case SDLK_R:case SDLK_T:case SDLK_P:case SDLK_Q:case SDLK_E:case SDLK_F:case SDLK_U:case SDLK_N:case SDLK_I:case SDLK_B:return true;default:break;}
 return (mod&SDL_KMOD_SHIFT)&&(key==SDLK_LEFT||key==SDLK_RIGHT||key==SDLK_UP||key==SDLK_DOWN);
}
