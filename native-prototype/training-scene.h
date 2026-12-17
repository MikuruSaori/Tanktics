#pragma once
#include <SDL3/SDL.h>
#include "frame-presentation.h"
#include "modernization-settings.h"
#include "world-weather.h"
#include "mouse-sensitivity-art.h"
#include "controller-feedback.h"
#include "mission-results.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <functional>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <iostream>
#include <memory>
#include <array>

// Intentional menu modernization: a read-only spectator of ordinary campaign simulation.
struct MenuLevelBackdrop {
 struct State;struct Preload;
 std::unique_ptr<State> state,prepared;
 std::unique_ptr<Preload> preload;
 uint32_t seed=0;int nextEra=-1,sequenceNext=-1;bool unavailable=false;
 int takeEra();
 MenuLevelBackdrop();~MenuLevelBackdrop();
 void prepare(SDL_Renderer*);
 bool draw(SDL_Renderer*,int effectsVolume,bool thunderstorms=false);
 void suspend();
};

// Shared between the frontend and both gameplay scenes for the optional
// controller trial's software mouse cursor visibility.
// PC-only preference; Android retains its independent touch sensitivity.
inline int tankticsMouseSensitivityPercent=150;
inline bool tankticsControllerLastInput=false;
// Hardware VSync preference only. Shared present60 owns the60FPS submission cap.
struct GameplayFramePacing {
 SDL_Renderer* renderer=nullptr;int previousVsync=0;
 static int syncInterval(float refresh){if(!std::isfinite(refresh)||refresh<=0)return 0;const int interval=std::clamp(int(std::lround(refresh/60)),1,4);return std::abs(refresh-60*interval)<.6f?interval:0;}
 explicit GameplayFramePacing(bool active=true,SDL_Renderer* r=nullptr){if(!active||!r||!SDL_GetRenderVSync(r,&previousVsync))return;const auto* mode=SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(SDL_GetRenderWindow(r)));const int interval=mode?syncInterval(mode->refresh_rate):0;if(interval&&SDL_SetRenderVSync(r,interval)){renderer=r;}}
 ~GameplayFramePacing(){if(renderer)SDL_SetRenderVSync(renderer,previousVsync);}
 GameplayFramePacing(const GameplayFramePacing&)=delete;GameplayFramePacing& operator=(const GameplayFramePacing&)=delete;
 static void tests(){for(const auto test:{std::pair<float,int>{59.94f,1},{60,1},{120,2},{144,0},{0,0},{240,4}})if(syncInterval(test.first)!=test.second)throw std::runtime_error("Display sync interval must match60Hz or use the submission cap");std::cout<<"6 refresh interval checks passed\n";}
};
inline void tankticsObserveInputDevice(const SDL_Event& event){if(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||event.type==SDL_EVENT_GAMEPAD_BUTTON_UP||event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN||event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION||event.type==SDL_EVENT_GAMEPAD_TOUCHPAD_UP||(event.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&std::abs(int(event.gaxis.value))>4800))tankticsControllerLastInput=true;else if(event.type==SDL_EVENT_KEY_DOWN||event.type==SDL_EVENT_KEY_UP||(event.type==SDL_EVENT_MOUSE_MOTION&&(event.motion.xrel||event.motion.yrel))||event.type==SDL_EVENT_MOUSE_BUTTON_DOWN||event.type==SDL_EVENT_MOUSE_BUTTON_UP||event.type==SDL_EVENT_MOUSE_WHEEL)tankticsControllerLastInput=false;ControllerFeedback::observe(event,tankticsControllerLastInput);}
inline void tankticsInputModeTests(){const bool saved=tankticsControllerLastInput;SDL_Event e{};e.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;tankticsObserveInputDevice(e);if(!tankticsControllerLastInput)throw std::runtime_error("Controller button must hide software mouse cursor");e.type=SDL_EVENT_MOUSE_MOTION;tankticsObserveInputDevice(e);if(!tankticsControllerLastInput)throw std::runtime_error("Zero mouse motion cannot override controller input");e.motion.xrel=1;tankticsObserveInputDevice(e);if(tankticsControllerLastInput)throw std::runtime_error("Real mouse movement must restore software cursor");e.type=SDL_EVENT_GAMEPAD_AXIS_MOTION;e.gaxis.value=16000;tankticsObserveInputDevice(e);if(!tankticsControllerLastInput)throw std::runtime_error("Controller stick must hide software cursor");e.type=SDL_EVENT_KEY_DOWN;tankticsObserveInputDevice(e);if(tankticsControllerLastInput)throw std::runtime_error("Keyboard input must restore software cursor");tankticsControllerLastInput=saved;std::cout<<"5 DualSense input-mode cursor checks passed\n";}

// Window dimensions follow the chosen gameplay aspect; rendering keeps its
// original pixel proportions, including the640x480 frontend in fullscreen.
struct GameplayWindow {
 inline static SDL_WindowID owner=0;inline static int windowedHeight=0;
 static bool fullscreenKey(const SDL_Event& e){return e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&(e.key.key==SDLK_F11||((e.key.key==SDLK_RETURN||e.key.key==SDLK_KP_ENTER)&&(e.key.mod&SDL_KMOD_ALT)));}
 static void fit(SDL_Window* window,bool wide,int format=0,int restoredHeight=0){
#ifndef __ANDROID__
  if(!window)return;const float ratio=wide?(format==2?21.0f/9:format==1?16.0f/10:16.0f/9):4.0f/3;
  int width=0,height=0;if(!SDL_GetWindowSize(window,&width,&height))throw std::runtime_error(SDL_GetError());if(restoredHeight>0)height=restoredHeight;
  if(!SDL_SetWindowAspectRatio(window,ratio,ratio))throw std::runtime_error(SDL_GetError());
  if(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)return;
  SDL_Rect usable{};if(SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window),&usable))height=std::min({height,std::max(1,usable.h-64),std::max(1,int((usable.w-64)/ratio))});
  width=int(std::lround(height*ratio));if(!SDL_SetWindowSize(window,width,height)||!SDL_SyncWindow(window))throw std::runtime_error(SDL_GetError());owner=SDL_GetWindowID(window);windowedHeight=height;
#endif
 }
 static void apply(SDL_Window* window,bool fullscreen,bool wide,int format=0){
  const bool wasFullscreen=(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0;const auto id=SDL_GetWindowID(window);int restore=wasFullscreen&&!fullscreen&&owner==id?windowedHeight:0;if(!wasFullscreen&&fullscreen){int width=0;owner=id;if(!SDL_GetWindowSize(window,&width,&windowedHeight))throw std::runtime_error(SDL_GetError());}
  if(!SDL_SetWindowFullscreen(window,fullscreen)||!SDL_SyncWindow(window))throw std::runtime_error(SDL_GetError());fit(window,wide,format,restore);
 }
};

class CoopLanSession;

struct TrainingSceneHost;
#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
struct LocalCoopView {
 virtual ~LocalCoopView()=default;
 virtual bool event(SDL_Event& input,TrainingSceneHost& host,bool paused,bool allowed,bool confirm)=0;
 virtual void update(TrainingSceneHost& host,double dt,bool allowed)=0;
 virtual bool draw(TrainingSceneHost& host,int width,int height,SDL_Texture* primary,bool split)=0;
 virtual std::string hoverName()const=0;
 virtual const char* mousePrompt()const=0;
};
#endif

struct CoopCampaignHostRequest {
 uint16_t port=0;
 uint64_t epoch=0;
 std::array<uint8_t,32> content{};
 uint32_t bindAddress=0; // ENet host order, zero listens on the local interfaces.
 std::shared_ptr<CoopLanSession> established;
 std::string lobbyName;
#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
 std::shared_ptr<CoopLanSession> localGuest;
 SDL_JoystickID primaryPad=0,secondaryPad=0;
#endif
 bool dualMouse=false;
 std::function<void()> loadingFrame;
};

struct CoopCampaignGuestRequest {
 std::string address;
 uint16_t port=0;
 std::array<uint8_t,32> content{};
 std::shared_ptr<CoopLanSession> established;
 std::function<void()> loadingFrame;
};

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
 std::function<void(int)> mouseSensitivityChanged{};
 void setMouseSensitivity(int value){tankticsMouseSensitivityPercent=MouseSensitivityArt::normalize(value);if(mouseSensitivityChanged)mouseSensitivityChanged(tankticsMouseSensitivityPercent);}
 ModernizationSettings modernizations;
 std::function<void(const ModernizationSettings&)> modernizationsChanged{};
 void changedModernizations(){smoothMotion=modernizations.activeSmoothMotion();if(modernizationsChanged)modernizationsChanged(modernizations);}
 void toggleSmoothMotion(){modernizations.smoothMotion=!modernizations.smoothMotion;changedModernizations();if(smoothMotionChanged)smoothMotionChanged(smoothMotion);}
 void toggleHighlight(){modernizations.highlight=!modernizations.highlight;changedModernizations();}
 void toggleSkyboxes(){modernizations.skyboxes=!modernizations.skyboxes;changedModernizations();}
 void toggleTankPartPushing(){modernizations.tankPartPushing=!modernizations.tankPartPushing;changedModernizations();}
 void toggleGroupSelection(){modernizations.groupSelection=!modernizations.groupSelection;changedModernizations();}
 void toggleThunderstorms(){modernizations.thunderstorms=!modernizations.thunderstorms;changedModernizations();}
 void toggleMenuBackdrop(){modernizations.menuBackdrop=!modernizations.menuBackdrop;changedModernizations();}
 void toggleSmartTanks(){modernizations.smartTanks=!modernizations.smartTanks;changedModernizations();}
 void toggleZoom(){modernizations.zoom=!modernizations.zoom;changedModernizations();}
 bool widescreen=false;int wideFormat=0;
 std::function<void(bool,int)> widescreenChanged{};
 void toggleWidescreen(int format=0){const bool enabled=!(widescreen&&wideFormat==format);widescreen=enabled;wideFormat=enabled?format:0;if(widescreenChanged)widescreenChanged(widescreen,wideFormat);}
 void selectClassicAspect(){widescreen=false;wideFormat=0;if(widescreenChanged)widescreenChanged(false,0);}
 std::function<void(int)> pauseSound{};
 std::function<void(float)> weatherAmbienceGain{};
 std::function<void()> mediaTick{},outcomeStarted{};int movie=-1;
 bool fullscreen=true;bool retryRequested=false;
 bool toolboxCheck=false,iceBlasterCheck=false,bossFightSetup=false;
 bool tough=false; // Original campaign profile664040, captured at scene entry.
 NativeMissionResults results{};bool resultsReady=false;
 std::optional<CoopCampaignHostRequest> coopHost;
 bool coopConnectionLost=false;
 std::function<void(bool)> fullscreenChanged{};
 void toggleFullscreen(){fullscreen=!fullscreen;GameplayWindow::apply(window,fullscreen,widescreen,wideFormat);if(fullscreenChanged)fullscreenChanged(fullscreen);}
 bool displayEvent(const SDL_Event& event){tanktics::desktopFpsKey(event,window);if(!GameplayWindow::fullscreenKey(event))return false;toggleFullscreen();return true;}
};
#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
bool prepareLocalCoop(CoopCampaignHostRequest& request,int level,std::string& error,bool preferMouse=false);
#endif
int playCoopGuest(TrainingSceneHost& host,const CoopCampaignGuestRequest& request);
int playTrainingScene(TrainingSceneHost& host);
int playLevelPreview(TrainingSceneHost& host,const std::string& level,bool test=false);
int trainingSceneSelfTest(bool seekingOnly=false);
int trainingSceneCombatTest();
int trainingSceneTankAudioTest();
int trainingSceneBoatNavigationTest();
int trainingSceneCommandQueueTest();
int trainingSceneCannonLaunchTest();
int trainingSceneFactoryFeedbackTest();
int trainingSceneWeapon9Test();
int trainingSceneDifficultyTest();
int trainingSceneDeploymentTargetTest();
int trainingSceneTankResponseTest();
int trainingSceneCannonApproachTest();
int trainingSceneCannonFactoryTest();
int trainingScenePowerupTest();
int trainingSceneCargoTest();
int trainingSceneSceneryTest();
int trainingSceneBoulderSlopeTest();
int trainingSceneMotorStartTest();
int trainingSceneShieldTest();
int trainingSceneCommonCleanupTest();
int trainingSceneTraining4CourseTest();
int trainingSceneTraining5CourseTest();
int trainingSceneTraining5CatapultTest();
int trainingSceneTraining6CourseTest();
int trainingSceneTraining7CourseTest();
int trainingSceneTraining8CourseTest();
int trainingSceneAmbientProfileTest();
int trainingSceneMudGraphicTest();
int trainingSceneRetirementTest();
int trainingSceneTraining4PickupTest();
int trainingSceneStoneAge2CourseTest();
int trainingSceneStoneAge3MissionTest();
int trainingSceneWeapon18Test();

inline bool trainingInspectionKey(SDL_Keycode key,SDL_Keymod mod){
 switch(key){case SDLK_F1:case SDLK_G:case SDLK_R:case SDLK_T:case SDLK_P:case SDLK_E:case SDLK_F:case SDLK_U:case SDLK_N:case SDLK_I:case SDLK_B:return true;default:break;}
 return (mod&SDL_KMOD_SHIFT)&&(key==SDLK_LEFT||key==SDLK_RIGHT||key==SDLK_UP||key==SDLK_DOWN);
}

int trainingSceneForeignExpiryTest();

int trainingScenePowerupDeliveryTest();

int trainingScenePowerupContactTest();

int trainingSceneStoneAge5MissionTest();
int trainingSceneStoneAge6MissionTest();
int trainingSceneStoneAge5OutcomeTest();
int trainingSceneStoneAge5PairedCombatTest();

int trainingSceneStoneAge4CombatTest();
int trainingSceneMedieval1StartupTest(TrainingSceneHost* capturedVictory=nullptr);
