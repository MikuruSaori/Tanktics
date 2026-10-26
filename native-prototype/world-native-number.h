#pragma once
#include <climits>
#include <cmath>
#include <cstdint>
// Original 4227b0: float call spill, then x87 FISTP under nearest-even mode.
// Invalid conversions return the x87 indefinite integer rather than a C++ cast.
inline int nativeFloatCallInteger(long double value){
 const float spilled=float(value);if(!std::isfinite(spilled))return INT32_MIN;
 const long double rounded=std::nearbyint(static_cast<long double>(spilled));
 return rounded<INT32_MIN||rounded>INT32_MAX?INT32_MIN:int32_t(rounded);
}
