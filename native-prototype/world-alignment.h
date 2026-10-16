#pragma once
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <cstdint>
// FUN_0049b0f0 / FUN_0049b150: sample the world-axis footprint, retain yaw.
// atan bytes are resource 1:0 [0x5200,0x5300), loaded at original VA 0x61c000.
struct TerrainAlignment {int pitch=0,roll=0,height=0;};

inline int terrainAlignmentAngle(int rise,int run,const std::array<uint16_t,128>& atan){
 if(!run)return 0;
 // Original float32 ratio -> fixed -> float32 * 127 -> truncating table index.
 const float ratio=float(float(rise)/float(run))*65536.0f;
 if(ratio>=65536.0f)return int(atan.at(127));
 if(ratio<=-65536.0f)return -int(atan.at(127));
 const int fixed=int(std::trunc(ratio));
 const int scaled=int(std::trunc(float(fixed)*127.0f));
 const int index=std::min(127,int(std::abs(int64_t(scaled))/65536));
 // The bound is defensive for synthetic cliffs; ordinary original slopes use 0..127.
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
 // The original helper receives transformed world-axis bounds. This adapter
 // derives their yaw extent; pitch/roll collision-bound propagation is separate.
 const double angle=(piece.turn*256+piece.spinYaw)*3.14159265358979323846/2048.0,cs=std::cos(angle),sn=std::sin(angle);
 std::array<int,6> bounds=localBounds;
 bounds[0]=bounds[4]=INT_MAX;bounds[1]=bounds[5]=INT_MIN;
 for(int ix:{0,1})for(int iz:{4,5}){
  const int x=int(std::trunc(localBounds[ix]*cs+localBounds[iz]*sn));
  const int z=int(std::trunc(localBounds[iz]*cs-localBounds[ix]*sn));
  bounds[0]=std::min(bounds[0],x);bounds[1]=std::max(bounds[1],x);
  bounds[4]=std::min(bounds[4],z);bounds[5]=std::max(bounds[5],z);
 }
 return terrainAlignmentFootprint([&](double x,double z){return world.height(x,z);},
  int(std::trunc((piece.x+piece.offsetX)*65536)),int(std::trunc((piece.z+piece.offsetZ)*65536)),bounds,atan);
}
