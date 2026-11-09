#pragma once
#include <climits>
#include <array>
#include <cmath>
#include <cstdint>
// Original 4227b0: float call spill, then x87 FISTP under nearest-even mode.
// Invalid conversions return the x87 indefinite integer rather than a C++ cast.
inline int nativeFloatCallInteger(long double value){
 const float spilled=float(value);if(!std::isfinite(spilled))return INT32_MIN;
 const long double rounded=std::nearbyint(static_cast<long double>(spilled));
 return rounded<INT32_MIN||rounded>INT32_MAX?INT32_MIN:int32_t(rounded);
}

//41fc70: FILD vector words, a float divisor, then the4227b0 call spill.
inline std::array<int32_t,3> nativeFixedVectorSpacing(const std::array<int32_t,3>& value,int count){std::array<int32_t,3> out;const float divisor=float(int32_t(uint32_t(count)<<16));for(int axis=0;axis<3;axis++)out[axis]=nativeFloatCallInteger(static_cast<long double>(value[axis])/divisor*65536.0L);return out;}

// Original42a730 unsigned integer square root, shared by aim and tank speed.
inline uint32_t nativeIntegerSquareRoot(uint32_t n){uint32_t out=0,bit=0x40000000;for(int i=0;i<16;i++){const uint32_t trial=out+bit;out>>=1;if(trial<=n){n-=trial;out+=bit;}bit>>=2;}return out;}

// Original fixed inverse-angle conversion, shared by pose, aim and steering.
 template<class Lookup> inline bool nativeDirectionAngleLookup(int32_t cosine,int32_t sine,int32_t length,Lookup lookup,int16_t& out){
  if(!length){out=cosine>0&&sine>=0?0:cosine<=0&&sine>0?1024:cosine<0&&sine<=0?2048:3072;return true;}
  const int32_t fixed=nativeFloatCallInteger(static_cast<long double>(sine)/length*65536.0L);if(fixed==INT32_MIN)return false;
  const int32_t scaled=nativeFloatCallInteger(static_cast<long double>(fixed<0?-fixed:fixed)*127.0L);if(scaled<0)return false;const int index=scaled/65536;int result;if(!lookup(index,result))return false;
  if(fixed<0)result=-result;if(cosine<0||(cosine==0&&sine>0))result=2048-result;out=int16_t(result&4095);return true;
 }
