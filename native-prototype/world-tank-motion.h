#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include "world-native-number.h"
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

// Original4b82d0 heading and4b3580 turning, independent of force/contact owners.
struct NativeTankSteering {
 struct Turn {int difference=0,step=0;uint16_t yaw=0;bool marks=false;};
 static Turn turn(uint16_t current,uint16_t desired){const int before=((current&4095)*360+180)/4096,target=((desired&4095)*360+180)/4096;Turn result;result.difference=target-before;result.marks=std::abs(result.difference)>5;int degrees=result.difference;if(degrees>180)degrees-=360;else if(degrees< -180)degrees+=360;result.step=std::clamp(degrees,-30,30);const int quotient=result.step*4096/360;const uint16_t delta=uint16_t((uint32_t(quotient)&4095u)-(result.step<0?1u:0u));result.yaw=uint16_t(uint32_t(current)+delta);return result;}
 static int32_t distance(const std::array<int32_t,3>& own,const std::array<int32_t,3>& target){const int32_t dx=int32_t(uint32_t(own[0])-uint32_t(target[0])),dz=int32_t(uint32_t(own[2])-uint32_t(target[2]));const int32_t x=nativeFloatCallInteger(static_cast<long double>(dx)*dx/65536.0L),z=nativeFloatCallInteger(static_cast<long double>(float(dz))*float(dz)/65536.0L);return int32_t(nativeIntegerSquareRoot(uint32_t(x)+uint32_t(z))<<8);}
 static bool heading(const std::array<int32_t,3>& target,const std::array<int32_t,3>& own,int32_t distance,const PartMeshes& meshes,int16_t& out){
  //4b8000/432eb0 table chunks:61c100,61c300,61c000,61c200.
  return nativeDirectionAngleLookup(int32_t(uint32_t(target[2])-uint32_t(own[2])),int32_t(uint32_t(target[0])-uint32_t(own[0])),distance,[&](int index,int& value){if(index>=384)return false;const int cache=index<128?index:index<256?index+256:index-128;if(cache>=int(meshes.atan.size()))return false;value=meshes.atan[size_t(cache)];return true;},out);
 }
};
