#pragma once
// Vertical portion of the native boat controller4b38b0. Generic wrapper
// physics49a3c0 supplies buoyancy first; controller gravity follows later in
// global actor order.4b3520 resets the entire velocity for idle tracked tanks
// before gravity is added. Horizontal propulsion remains the portable adapter.
struct NativeBoatMotion {
 static int32_t vertical(int32_t velocity,bool free,bool submerged,int resistance,bool idle){
  const int drag=submerged?resistance:free?0x666:0;
  if(drag)velocity=int32_t(float(velocity)*float(65536-drag)*(1.0f/65536));
  if(idle)velocity=0;
  if(free)velocity-=8192;
  return !free&&idle?0:velocity;
 }
};
