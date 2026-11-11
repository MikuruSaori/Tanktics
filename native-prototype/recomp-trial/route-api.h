#pragma once
#include <cstddef>
#include <cstdint>
namespace recomp_trial {
// The host owns occupancy and admission. The generated kernel owns flood,
// endpoint relocation, tracing and RNG progression for this query.
struct RouteQuery {
 const uint32_t* masks=nullptr;
 uint8_t admitted[128*128]{};
 uint32_t dimension=0,seed=0;
 uint8_t start[2]{},goal[2]{},avoidCount=0,avoid[64][2]{};
 int32_t minimumSquared=0,maximumSquared=0;
};
enum class RouteStatus {Ready,NoRoute,EndpointsBlocked,FrontierCapacity,PathCapacity,TraceFailed};
struct RouteResult {
 RouteStatus status=RouteStatus::NoRoute;
 uint32_t seed=0;uint16_t count=0;
 uint8_t start[2]{},goal[2]{},nodes[512][2]{};
};
// false is a bridge/runtime error, never a substituted NoRoute result.
bool solveRoute(const RouteQuery&,RouteResult&,const char* originalImage,char* error,size_t errorSize);
uint64_t routeQueryCount();
}
