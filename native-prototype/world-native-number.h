#pragma once
#include <climits>
#include <array>
#include <cmath>
#include <cstdint>
#include <cfenv>
// Original 4227b0: float call spill, then x87 FISTP under nearest-even mode.
// Invalid conversions return the x87 indefinite integer rather than a C++ cast.
inline int nativeRoundedFloatInteger(float spilled){if(!std::isfinite(spilled))return INT32_MIN;
 // The spilled value is already float: rounding it to an integer cannot
 // require more precision. Keep the positive limit exclusive because
 // INT32_MAX itself is not representable as float.
 const float rounded=std::nearbyint(spilled);
 return rounded< -2147483648.0f||rounded>=2147483648.0f?INT32_MIN:int32_t(rounded);
}

inline int nativeFloatCallInteger(long double value){return nativeRoundedFloatInteger(float(value));}

// A zero term is exact; multiplying by the fixed-point identity preserves
// integers in float's exact range under every rounding mode. Keep the native
// float spill/conversion for all remaining operands, including large values.
inline int nativeFloatFixedProduct(int32_t a,int32_t b){
 if(!a||!b)return 0;
 constexpr int32_t exact=16777216;
 if(a==65536&&b>=-exact&&b<=exact)return b;
 if(b==65536&&a>=-exact&&a<=exact)return a;
 // ARM software extended-to-float conversion retains its own rounding
 // behavior outside nearest mode. Preserve that path exactly.
#if defined(__aarch64__)
 if(std::fegetround()!=FE_TONEAREST)return nativeFloatCallInteger(static_cast<long double>(a)*b/65536.0L);
 // Signed int32 products fit int64 exactly. Power-of-two scaling cannot
 // double-round here: all nonzero products remain normal finite floats.
 return nativeRoundedFloatInteger(float(int64_t(a)*b)*0x1p-16f);
#else
 // The desktop benchmark did not justify replacing its hardware expression.
 return nativeFloatCallInteger(static_cast<long double>(a)*b/65536.0L);
#endif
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
