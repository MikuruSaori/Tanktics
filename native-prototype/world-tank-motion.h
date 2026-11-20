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

//4B31A0/4B10E0/4B37E0/4B33F0: the land-track actor force phase.
//The caller supplies the CURRENT applied forward column after4B3520 steering.
//Generic wrapper buoyancy/contact/pose are later phases, never repeated here.
struct NativeTrackedPropulsion {
 using Vec=std::array<int32_t,3>;
 struct Input {Vec velocity{},forward{0,0,65536};int32_t mass=0,limit=0,desired=0,impulse=0;uint16_t mode=0;int resistance=0;bool idle=false,amphibious=false,hover=false;};
 struct Result {Vec velocity{};int32_t impulse=0,current=0,slope=0;uint8_t trackBits=0;};
 static int32_t add(int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));}
 static int32_t neg(int32_t a){return int32_t(0u-uint32_t(a));}
 static int32_t half(int32_t a){return a>=0?a/2:int32_t(-((-int64_t(a)+1)/2));}
 static int32_t product(int32_t a,int32_t b){return nativeFloatCallInteger(static_cast<long double>(a)*b/65536.0L);}
 static int32_t requested(int32_t mass,int32_t limit,int32_t difference){const auto square=product(difference,difference),weighted=product(mass,square);return std::min(half(weighted),limit);}
 static bool prefix(const Input& input,Vec& out){
  if(input.mass<2||input.resistance<0||input.resistance>65536)return false;auto velocity=input.velocity;const bool free=(input.mode&1u)!=0,wet=(input.mode&2u)!=0;const int drag=wet?input.resistance:free?0x666:0;if(drag)for(auto& v:velocity)v=product(v,65536-drag);if(input.idle)velocity={};out=velocity;return true;
 }
 template<class Angle> static bool plan(const Input& input,const std::array<int,5120>& sine,Angle angle,Result& out){Input next=input;if(!prefix(input,next.velocity))return false;return suffix(next,sine,angle,out);}
 template<class Angle> static bool suffix(const Input& input,const std::array<int,5120>& sine,Angle angle,Result& out){
  if(input.mass<2)return false;Result next;next.velocity=input.velocity;next.impulse=input.impulse;const bool free=(input.mode&1u)!=0;
  //A real tracked actor supplies non-NULL param2 to4B3520; idle clears b7/XYZ.
  if(input.idle){next.velocity={};next.impulse=0;}
  const Vec flat{input.forward[0],0,input.forward[2]},horizontal{next.velocity[0],0,next.velocity[2]};const int facing=angle(flat,horizontal);if(facing<0||facing>4096)return false;
  if(facing!=4096){const auto x=product(next.velocity[0],next.velocity[0]);const long double z=float(next.velocity[2]);const auto zz=nativeFloatCallInteger(z*z/65536.0L);const auto speed=int32_t(nativeIntegerSquareRoot(uint32_t(add(x,zz)))<<8);next.current=facing?product(speed,sine[1024+(facing&4095)]):speed;}
  if(!free&&!input.hover){const int tilt=angle(input.forward,flat);if(tilt<0||tilt>4096)return false;const auto down=product(sine[tilt&4095],-8192);next.slope=input.forward[1]>0?down:neg(down);}
  if(!input.idle){if(next.current<input.desired)next.impulse=requested(input.mass,input.limit,add(input.desired,neg(next.current)));else if(input.desired<next.current)next.impulse=neg(requested(input.mass,input.limit,add(next.current,neg(input.desired))));next.trackBits=next.current>0?0x40:0;}
  //4b38b0 shares3520/10e0/37e0/33f0 with31a0; amphibious acceleration also admits free+wet.
  int32_t acceleration=0;if((!free||input.hover||(input.amphibious&&(input.mode&2u)))&&next.impulse){const auto magnitude=next.impulse<0?neg(next.impulse):next.impulse;const auto ratio=nativeFloatCallInteger(static_cast<long double>(magnitude)/(input.mass>>1)*65536.0L);acceleration=int32_t(nativeIntegerSquareRoot(uint32_t(ratio))<<8);if(next.impulse<0)acceleration=neg(acceleration);}
  const auto speed=add(add(next.current,next.slope),acceleration);next.velocity[0]=product(input.forward[0],speed);next.velocity[2]=product(input.forward[2],speed);if(free||input.hover)next.velocity[1]=add(next.velocity[1],-8192);if(input.idle&&!free&&!input.hover)next.velocity={};out=next;return true;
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
