#pragma once
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <cstdint>
// FUN_0049b0f0 / FUN_0049b150: sample the world-axis footprint, retain yaw.
// atan bytes are resource 1:0 [0x5200,0x5300), loaded at original VA 0x61c000.
struct TerrainAlignment {int pitch=0,roll=0,height=0;};

// Original 4227b0: float call spill, then x87 FISTP under nearest-even mode.
// Invalid conversions return the x87 indefinite integer rather than a C++ cast.
inline int nativeFloatCallInteger(long double value){
 const float spilled=float(value);if(!std::isfinite(spilled))return INT32_MIN;
 const long double rounded=std::nearbyint(static_cast<long double>(spilled));
 return rounded<INT32_MIN||rounded>INT32_MAX?INT32_MIN:int32_t(rounded);
}
inline int terrainAlignmentAngle(int rise,int run,const std::array<uint16_t,128>& atan){
 if(!run)return 0;
 const int fixed=nativeFloatCallInteger(static_cast<long double>(rise)/run*65536.0L);
 const int scaled=nativeFloatCallInteger(static_cast<long double>(std::abs(int64_t(fixed)))*127.0L);
 // Retain the portable guard for synthetic cliffs; original out-of-table reads
 // are unresolved. Ordinary original slopes use indices 0..127.
 const int index=std::min(127,int(std::abs(int64_t(scaled))/65536));
 return fixed<0?-int(atan.at(index)):int(atan.at(index));
}

//49b150 receives absolute footprint edges, while its center sample uses
//the root's previously applied world XZ, not the newly changed logical XZ.
template<class Height>
inline TerrainAlignment terrainAlignmentWorldFootprint(Height height,const std::array<int32_t,3>& applied,const std::array<int32_t,6>& footprint,const std::array<uint16_t,128>& atan){
 auto sub=[](int32_t a,int32_t b){return int32_t(uint32_t(a)-uint32_t(b));};
 const int center=height(applied[0],applied[2]);
 const int left=height(footprint[0],applied[2]),right=height(footprint[1],applied[2]);
 const int nearZ=height(applied[0],footprint[4]),farZ=height(applied[0],footprint[5]);
 return {terrainAlignmentAngle(sub(farZ,nearZ),sub(footprint[4],footprint[5]),atan),
         terrainAlignmentAngle(sub(right,left),sub(footprint[1],footprint[0]),atan),sub(center,footprint[2])};
}
template<class Height>
inline TerrainAlignment terrainAlignmentFootprint(Height height,int x,int z,const std::array<int,6>& bounds,const std::array<uint16_t,128>& atan){
 auto footprint=bounds;for(int i:{0,1})footprint[i]=int32_t(uint32_t(x)+uint32_t(bounds[i]));for(int i:{4,5})footprint[i]=int32_t(uint32_t(z)+uint32_t(bounds[i]));
 return terrainAlignmentWorldFootprint([&](int32_t sx,int32_t sz){return height(sx/65536.0,sz/65536.0);},{x,0,z},footprint,atan);
}

//49c000 selects terrain preparation before49bf00 commits a tank root pose.
//This backend deliberately takes cached/applied coordinates explicitly.
struct NativeTankTerrainPreparation {
 enum Mode {Keep,Ground,Airborne,FloatLevel};
 static Mode select(uint8_t state,bool hasTracks,uint32_t tracks){
  if(!(state&1))return Ground;if(!hasTracks)return Keep;
  if(!(tracks&1))return Airborne;return (tracks&2)&&(state&2)?FloatLevel:Keep;
 }
 static int32_t add(int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));}
 static int32_t neg(int32_t v){return int32_t(0u-uint32_t(v));}
 static int32_t sar(int32_t v,int shift){return v>=0?v/(int64_t(1)<<shift):-int32_t((-int64_t(v)+(int64_t(1)<<shift)-1)/(int64_t(1)<<shift));}
 static int32_t velocityDegrees(int32_t velocity){const int32_t scaled=int32_t(uint32_t(velocity)<<4);return scaled<0?neg(sar(neg(scaled),16)):sar(scaled,16);}
 static int degrees(int16_t angle){int value=(((uint16_t(angle)&4095)*360)+180)/4096;return value>180?value-360:value;}
 static int16_t ease(int32_t sum){const int32_t product=int32_t(uint32_t(sar(sum,1))<<12);return int16_t(uint16_t((product/360)&4095)-(sum<0?1:0));}
 static void airborne(std::array<int16_t,3>& angles,const std::array<int32_t,3>& velocity){
  angles[0]=ease(add(degrees(angles[0]),neg(velocityDegrees(velocity[2]))));
  angles[2]=ease(add(degrees(angles[2]),velocityDegrees(velocity[0])));
 }
 static std::array<int32_t,6> footprint(const std::array<int32_t,3>& logical,const std::array<int32_t,6>* memberBounds=nullptr,const std::array<int32_t,3>* memberApplied=nullptr,int32_t memberLocalY=0){
  if(!memberBounds||!memberApplied)return {add(logical[0],-65536),add(logical[0],65536),-65536,0,add(logical[2],-65536),add(logical[2],65536)};
  auto out=*memberBounds;for(int i:{0,1})out[i]=add(out[i],(*memberApplied)[0]);for(int i:{4,5})out[i]=add(out[i],(*memberApplied)[2]);out[2]=add(out[2],memberLocalY);return out;
 }
 template<class Height> static void apply(Mode mode,std::array<int32_t,3>& logical,std::array<int16_t,3>& angles,const std::array<int32_t,3>& velocity,const std::array<int32_t,3>& applied,const std::array<int32_t,6>& edges,Height height,const std::array<uint16_t,128>& atan){
  if(mode==Ground){const auto result=terrainAlignmentWorldFootprint(height,applied,edges,atan);logical[1]=result.height;angles[0]=int16_t(result.pitch);angles[2]=int16_t(result.roll);}
  else if(mode==Airborne)airborne(angles,velocity);else if(mode==FloatLevel)angles[0]=angles[2]=0;
 }
};

inline TerrainAlignment terrainAlignment(const ContactWorld& world,const TankPiece& piece,const std::array<int,6>& localBounds,const std::array<uint16_t,128>& atan){
 // 49b0f0 uses cached axis-aligned extents directly; it does not add a
 // second yaw expansion. Native pose/contact phase timing is bound separately.
 return terrainAlignmentFootprint([&](double x,double z){return world.height(x,z);},
  int(std::trunc((piece.x+piece.offsetX)*65536)),int(std::trunc((piece.z+piece.offsetZ)*65536)),localBounds,atan);
}
