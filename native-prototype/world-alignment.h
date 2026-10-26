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

template<class Height>
inline TerrainAlignment terrainAlignmentFootprint(Height height,int x,int z,const std::array<int,6>& bounds,const std::array<uint16_t,128>& atan){
 auto sample=[&](int sx,int sz){return height(sx/65536.0,sz/65536.0);};
 const int center=sample(x,z);
 const int left=sample(x+bounds[0],z),right=sample(x+bounds[1],z);
 const int nearZ=sample(x,z+bounds[4]),farZ=sample(x,z+bounds[5]);
 return {terrainAlignmentAngle(farZ-nearZ,bounds[4]-bounds[5],atan),
         terrainAlignmentAngle(right-left,bounds[1]-bounds[0],atan),center-bounds[2]};
}

inline TerrainAlignment terrainAlignment(const ContactWorld& world,const TankPiece& piece,const std::array<int,6>& localBounds,const std::array<uint16_t,128>& atan){
 // 49b0f0 uses cached axis-aligned extents directly; it does not add a
 // second yaw expansion. Native pose/contact phase timing is bound separately.
 return terrainAlignmentFootprint([&](double x,double z){return world.height(x,z);},
  int(std::trunc((piece.x+piece.offsetX)*65536)),int(std::trunc((piece.z+piece.offsetZ)*65536)),localBounds,atan);
}
