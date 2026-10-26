#pragma once
#include <array>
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

//4b3db0: a tank without tracks retains all three velocity components.
//Ground acceleration comes from49ed60's initialized nine-vector table.
struct NativeTurretMotion {
 using Vector=std::array<int32_t,3>;
 template<class Scale> static Vector step(Vector velocity,bool free,bool submerged,int groundResistance,int liquidResistance,const Vector& groundForce,Scale scale){
  const int resistance=submerged?liquidResistance:free?0x666:groundResistance;
  for(auto& value:velocity)value=scale(value,int32_t(65536u-uint32_t(resistance)));
  if(free)velocity[1]=int32_t(uint32_t(velocity[1])-8192u);
  else for(int axis=0;axis<3;axis++)velocity[axis]=int32_t(uint32_t(velocity[axis])+uint32_t(groundForce[axis]));
  return velocity;
 }
};
