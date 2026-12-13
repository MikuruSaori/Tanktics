#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdint>
#include <limits>

namespace tanktics {
// Limit submission starts, including rendering and any previous driver wait.
// A driver accepting VSync does not guarantee the requested refresh divisor.
struct PresentationCap60 {
 static constexpr uint64_t period = 16666667;
 uint64_t previous = 0;
 bool known = false;
 uint64_t readyAt(uint64_t now) const {
  if (!known || now < previous || previous > std::numeric_limits<uint64_t>::max() - period) return now;
  return std::max(now, previous + period);
 }
 void submitted(uint64_t now) { previous = now; known = true; }
};
inline PresentationCap60& presentationCap60() {
 static thread_local PresentationCap60 cap;
 return cap;
}
inline uint64_t& lastPresentationWaitNs() { static thread_local uint64_t elapsed = 0; return elapsed; }
inline void waitForPresentation60() {
 const auto now = SDL_GetTicksNS(), target = presentationCap60().readyAt(now);
 if (target > now) SDL_DelayPrecise(target - now);
 lastPresentationWaitNs() = SDL_GetTicksNS() - now;
}
inline bool present60(SDL_Renderer* renderer) {
 waitForPresentation60();
 presentationCap60().submitted(SDL_GetTicksNS());
 return SDL_RenderPresent(renderer);
}
}
