#pragma once
#include <cmath>
#include <cstdint>
// Vertical portion of native boat controller4b38b0. Native425bb0 runs actor
// forces before generic wrapper buoyancy49a3c0, as does the source frame.
//4b3520 resets idle tracked-tank velocity
// before gravity is added. Horizontal propulsion remains the portable adapter.
struct NativeBoatMotion {
 static int32_t vertical(int32_t velocity,bool free,bool submerged,int resistance,bool idle){
  const int drag=submerged?resistance:free?0x666:0;
  //4227b0 uses FISTP under native nearest rounding, unlike448a80 truncation.
  if(drag)velocity=int32_t(std::nearbyint(float(double(velocity)*double(65536-drag)/65536.0)));
  if(idle)velocity=0;
  if(free)velocity-=8192;
  return !free&&idle?0:velocity;
 }
};
