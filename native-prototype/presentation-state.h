#pragma once
#include <SDL3/SDL.h>
#include <functional>
// Intentional presentation modernization; simulation and hit geometry are unchanged.
inline bool tankticsEnhancedGraphics=true;
inline std::function<void()> tankticsPresentationChanged;
inline bool tankticsPresentationEvent(const SDL_Event& event){
 if((event.type!=SDL_EVENT_KEY_DOWN&&event.type!=SDL_EVENT_KEY_UP)||(event.key.key!=SDLK_0&&event.key.key!=SDLK_KP_0))return false;
 if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){tankticsEnhancedGraphics=!tankticsEnhancedGraphics;if(tankticsPresentationChanged)tankticsPresentationChanged();}
 return true;
}
