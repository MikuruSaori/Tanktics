#pragma once
#include "world-native-number.h"
#include <queue>
//4a29a0/4a2b40: descriptor storage survives its allocator slot's reuse.
//Resetting a request does not memset flags or squared arrival bounds.
struct NativePathDescriptor {
 using Cell=std::array<uint8_t,2>;
 uint8_t flags=0,queued=0;Cell start{},goal{};int32_t x=0,z=0,minimumSquared=0,maximumSquared=0;
 uint16_t field9b=0;NativePathAvoidance avoidance;std::vector<Cell> nodes;
 static uint8_t coordinate(int32_t fixed){return uint8_t(fixed/65536);}
 static uint8_t startCoordinate(int32_t fixed){return coordinate(int32_t(uint32_t(fixed)+0x8000u));}
 void reset(bool fresh){start=goal={};x=z=0;queued=0;nodes.clear();field9b=0;avoidance.request(fresh);}
 void request(int32_t rootX,int32_t rootZ,int32_t targetX,int32_t targetZ,bool fresh){
  queued=1;flags=fresh?0x21:1;start={{startCoordinate(rootX),startCoordinate(rootZ)}};goal={{coordinate(targetX),coordinate(targetZ)}};x=targetX;z=targetZ;nodes.clear();field9b=0;
 }
 //4b13c0 clears solving/completed/path-ready flags without discarding
 //the saved destination or avoidance witnesses needed by4b2160 retries.
 void cancel(){flags&=0xf1;}
};
//4b4880 copies packet6b to private7f and clears7d.4b1e00 only
//grows7d on a blocked waypoint within7f;42a730(0x20000) is sqrt, not RNG.
struct NativeWaypointArrival {
 int16_t current=0,maximum=0;
 void reset(uint16_t packetRadius){current=0;maximum=int16_t(packetRadius);}
 static bool within(const std::array<int32_t,2>& position,const std::array<int32_t,2>& target,int16_t radius){
  auto square=[](int32_t n){const float value=float(n);return nativeFloatCallInteger(static_cast<long double>(value)*value/65536.0L);};
  const int32_t dx=int32_t(uint32_t(position[0])-uint32_t(target[0])),dz=int32_t(uint32_t(position[1])-uint32_t(target[1]));const int32_t distance=int32_t(uint32_t(square(dx))+uint32_t(square(dz)));return distance<=square(int32_t(radius)*256);
 }
 bool blocked(const std::array<int32_t,2>& position,const std::array<int32_t,2>& target){if(within(position,target,maximum))current=int16_t(std::min(int(maximum),int(current)+int(nativeIntegerSquareRoot(0x20000))));return within(position,target,current);}
};
//4a3a70..4a4a90: original integer grid flood and cost-gradient trace.
//This owns path nodes only; wrapper scheduling and physical steering are adapters.
struct NativeGridPath {
 using Point=std::array<int,2>;
 enum class Status {Ready,NoRoute,EndpointsBlocked,FrontierCapacity,PathCapacity,TraceFailed};
 struct Result {Status status=Status::NoRoute;Point start{},goal{};std::vector<Point> nodes;int layers=0;bool ready()const{return status==Status::Ready;}};
 int width,height;std::vector<int16_t> costs;
 inline static constexpr Point steps[8]={{0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1}};
 //4a50b0 initializes BSS5b0eb8. Both flood and trace read each row backwards.
 inline static constexpr int order[8][8]={
  {5,3,4,6,2,7,1,0},{5,6,4,7,3,0,2,1},{7,5,6,0,4,1,3,2},{7,0,6,1,5,2,4,3},
  {1,7,0,2,6,3,5,4},{1,2,0,3,7,4,6,5},{3,1,2,4,0,5,7,6},{3,4,2,5,1,6,0,7}
 };
 NativeGridPath(int w,int h):width(w),height(h),costs(128*128,-2){if(w<3||h<3||w>128||h>128)throw std::runtime_error("Unsupported native path dimensions");}
 int16_t& cost(Point at){return costs.at(at[1]*128+at[0]);}
 int16_t cost(Point at)const{return costs.at(at[1]*128+at[0]);}
 bool quadBlocked(Point at)const{return cost(at)==-2||cost({{at[0]-1,at[1]}})==-2||cost({{at[0],at[1]-1}})==-2||cost({{at[0]-1,at[1]-1}})==-2;}
 bool relocate(Point& at)const{const auto original=at;for(int x=original[0];x<=std::min(width-1,original[0]+1);x++)for(int z=original[1];z<=std::min(height-1,original[1]+1);z++)if(!quadBlocked({{x,z}})){at={{x,z}};return true;}return false;}
 bool edgeInside(Point at,int direction,bool tracing=false)const{
  const auto step=steps[direction];const int margin=tracing?1:2;
  return (step[0]<0?at[0]>1:step[0]>0?at[0]<width-margin:at[0]>0)&&(step[1]<0?at[1]>1:step[1]>0?at[1]<height-margin:at[1]>0);
 }
 bool traceClear(Point at,int direction)const{
  //4a44b0 uses these predecessor tests, not the flood's leading-edge scan.
  static constexpr int count[8]={1,4,1,4,1,4,1,5};
  static constexpr int offsets[8][5][2]={
   {{-1,-1}},{{-1,-2},{0,-2},{1,-2},{1,0}},{{1,-1}},{{1,-1},{1,0},{0,1},{-1,1}},
   {{-1,1}},{{-2,-1},{-2,0},{-2,1},{0,1}},{{-1,-1}},{{-2,0},{-2,-1},{-2,-2},{-1,-2},{0,-2}}
  };
  for(int i=0;i<count[direction];i++)if(cost({{at[0]+offsets[direction][i][0],at[1]+offsets[direction][i][1]}})==-2)return false;return true;
 }
 template<class Random> Result solve(const NativeNavigationGrid& grid,Point start,Point target,int track,int owner,int privateIndex,uint8_t attached,bool enemy,int32_t minimumSquared,int32_t maximumSquared,const NativePathAvoidance& avoidance,Random random,bool shortest=false){
  //Reviewed path coordinates are inside the native map. Negative-neighbour
  //reads from a zero start are not modeled by inventing executable BSS padding.
  if(grid.width!=width||grid.height!=height||start[0]<1||start[1]<1||start[0]>=width||start[1]>=height||target[0]<0||target[1]<0||target[0]>=width||target[1]>=height||privateIndex<0||privateIndex>=96||minimumSquared<0||maximumSquared<0)throw std::runtime_error("Unsupported native path request");
  Result out;out.start=start;out.goal=target;std::fill(costs.begin(),costs.end(),int16_t(-2));
  for(int z=0;z<height;z++)for(int x=0;x<width;x++)cost({{x,z}})=grid.admit(x,z,track,owner,privateIndex,attached,enemy,NativeNavigationPolicy::Request::Alternate)==NativeNavigationGrid::Admission::Accepted?-1:-2;
  avoidance.apply(costs);
  const bool startClear=!quadBlocked(out.start)||relocate(out.start);
  out.goal[0]=std::max(1,out.goal[0]);out.goal[1]=std::max(1,out.goal[1]);
  const bool goalClear=!quadBlocked(out.goal)||relocate(out.goal);
  if(!(startClear||goalClear)){out.status=Status::EndpointsBlocked;return out;}
  //4a4c90 clears the initial footprint except original scenery, then always
  //opens the goal cell. Seeding below overwrites even a blocked start cell.
  for(int dx=-1;dx<=0;dx++)for(int dz=-1;dz<=0;dz++){const Point at{{out.start[0]+dx,out.start[1]+dz}};if(!(grid.mask(at[0],at[1])&0x4000u))cost(at)=-1;}
  cost(out.goal)=-1;cost(out.start)=0;
  auto accepts=[&](Point at){const int64_t dx=out.goal[0]-at[0],dz=out.goal[1]-at[1],squared=(dx*dx+dz*dz)*65536;return squared>=minimumSquared&&squared<=maximumSquared;};
  if(shortest){
   // Smart Tanks modernization: minimize actual horizontal travel, rather than
   // counting a diagonal as the same distance as a cardinal step. Keep the
   // original footprint, terrain knowledge, cargo and arrival-region rules.
   using Entry=std::pair<double,int>;std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> frontier;
   std::vector<double> distances(128*128,std::numeric_limits<double>::infinity());std::vector<int> previous(128*128,-1);
   const auto key=[](Point p){return p[1]*128+p[0];};const int origin=key(out.start);distances[origin]=0;frontier.push({0,origin});int finish=-1;
   while(!frontier.empty()){
    const auto entry=frontier.top();frontier.pop();if(entry.first!=distances[entry.second])continue;const Point at{{entry.second%128,entry.second/128}};++out.layers;
    if(accepts(at)){finish=entry.second;out.goal=at;break;}
    for(int direction=0;direction<8;direction++){
     if(!edgeInside(at,direction))continue;const Point next{{at[0]+steps[direction][0],at[1]+steps[direction][1]}};if(cost(next)==-2)continue;
     if(!NativeLocalWaypoint::scan(at[0],at[1],direction,width,height,[&](int x,int z){return cost({{x,z}})==-2;}).clear())continue;
     const int id=key(next);const double distance=entry.first+(direction%2?std::sqrt(2.0):1.0);if(distance+1e-9>=distances[id])continue;
     distances[id]=distance;previous[id]=entry.second;frontier.push({distance,id});
    }
   }
   if(finish<0)return out;
   for(int at=finish;;at=previous[at]){if(out.nodes.size()>=512){out.status=Status::PathCapacity;return out;}out.nodes.push_back({{at%128,at/128}});if(at==origin)break;if(previous[at]<0){out.status=Status::TraceFailed;return out;}}
   std::reverse(out.nodes.begin(),out.nodes.end());out.status=Status::Ready;return out;
  }
  std::vector<Point> current{out.start},next;current.reserve(511);next.reserve(511);bool found=false;
  while(!current.empty()&&!found){next.clear();++out.layers;
   for(const auto at:current){if(accepts(at)){out.goal=at;found=true;break;}
    const int bearing=NativeLocalWaypoint::bearing(at[0],at[1],out.goal[0],out.goal[1],random);
    for(int i=7;i>=0;i--){const int direction=order[bearing][i];if(!edgeInside(at,direction))continue;const Point point{{at[0]+steps[direction][0],at[1]+steps[direction][1]}};if(cost(point)!=-1)continue;
     if(!NativeLocalWaypoint::scan(at[0],at[1],direction,width,height,[&](int x,int z){return cost({{x,z}})==-2;}).clear())continue;
     if(next.size()>=511){out.status=Status::FrontierCapacity;return out;}next.push_back(point);cost(point)=int16_t(cost(at)+1);
     if(accepts(point)){out.goal=point;found=true;break;}
    }if(found)break;
   }current.swap(next); //4a3dc0 flips layers even after finding the goal.
  }
  if(!found)return out;
  Point at=out.goal;out.nodes.push_back(at);
  while(at!=out.start){const int bearing=NativeLocalWaypoint::bearing(at[0],at[1],out.start[0],out.start[1],random);bool moved=false;
   for(int i=7;i>=0;i--){const int direction=order[bearing][i];if(!edgeInside(at,direction,true))continue;const Point point{{at[0]+steps[direction][0],at[1]+steps[direction][1]}};const uint16_t value=uint16_t(cost(point)),previous=uint16_t(cost(at));if(value==0xfffe||!(value<previous||(!value&&!previous))||!traceClear(at,direction))continue;at=point;moved=true;break;}
   if(!moved){out.status=Status::TraceFailed;return out;}if(out.nodes.size()>=512){out.status=Status::PathCapacity;return out;}out.nodes.push_back(at);
  }
  std::reverse(out.nodes.begin(),out.nodes.end());out.status=Status::Ready;return out;
 }
};
//4a3a70 resets request storage before restoring its fixed-point inputs and
//publishing the resulting byte path. The scheduler owns completion flags.
template<class Random> NativeGridPath::Result nativeSolveDescriptor(NativePathDescriptor& descriptor,NativeGridPath& solver,const NativeNavigationGrid& grid,int track,int owner,int privateIndex,uint8_t attached,bool enemy,bool fresh,Random random,bool shortest=false){
 const auto start=descriptor.start;const int32_t x=descriptor.x,z=descriptor.z;
 descriptor.reset(fresh);descriptor.start=start;descriptor.x=x;descriptor.z=z;descriptor.goal={{NativePathDescriptor::coordinate(x),NativePathDescriptor::coordinate(z)}};
 auto result=solver.solve(grid,{{start[0],start[1]}},{{descriptor.goal[0],descriptor.goal[1]}},track,owner,privateIndex,attached,enemy,descriptor.minimumSquared,descriptor.maximumSquared,descriptor.avoidance,random,shortest);
 descriptor.start={{uint8_t(result.start[0]),uint8_t(result.start[1])}};descriptor.goal={{uint8_t(result.goal[0]),uint8_t(result.goal[1])}};
 for(const auto point:result.nodes)descriptor.nodes.push_back({{uint8_t(point[0]),uint8_t(point[1])}});
 return result;
}
//4a4dc0/4a4e40: one synchronous solve per admitted descriptor, default one
//per update. Registry ownership and occupancy refresh remain with the host.
struct NativePathScheduler {
 static constexpr int Capacity=96;
 uint8_t cursor=0,budget=1,attempts=0;
 template<class Prepare,class Lookup,class Solve> int step(Prepare prepare,Lookup lookup,Solve solve){
  prepare();attempts=0; //4a22d0 runs even with a zero path-work budget.
  for(int visits=0;visits<Capacity&&attempts<budget;visits++){
   const int index=cursor;auto* flags=lookup(index);
   if(flags&&!(*flags&0x10)){
    if(*flags&1)*flags=uint8_t((*flags&0xfe)|8);
    if(*flags&8){const bool success=solve(index,(*flags>>5)&1);*flags=success?uint8_t(6):uint8_t((*flags&0xf7)|2);++attempts;}
   }
   cursor=uint8_t(cursor<95?cursor+1:0);
  }
  return attempts;
 }
};
inline void nativePathDescriptorTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};NativePathDescriptor d;
 check(!d.flags&&!d.queued&&d.nodes.empty()&&!d.minimumSquared&&!d.maximumSquared,"New scene descriptor storage starts with original zeroed BSS fields");
 d.flags=0xa6;d.minimumSquared=65536;d.maximumSquared=9*65536;d.avoidance.append(6,7);d.nodes={{{3,4}},{{4,5}}};d.field9b=9;d.queued=1;d.x=2;d.z=3;d.start={{2,3}};d.goal={{4,5}};
 d.reset(false);check(d.flags==0xa6&&d.minimumSquared==65536&&d.maximumSquared==9*65536&&d.avoidance.count==1&&!d.queued&&!d.field9b&&d.nodes.empty()&&d.start==NativePathDescriptor::Cell{}&&d.goal==NativePathDescriptor::Cell{}&&!d.x&&!d.z,"Mode0 descriptor reset preserves flags, range and blocked witnesses while clearing request coordinates and path counts");
 d.reset(true);check(!d.avoidance.count&&d.flags==0xa6&&d.minimumSquared==65536&&d.maximumSquared==9*65536,"Fresh descriptor allocation/solve clears avoidance without inventing a blanket flag/range reset");
 d.avoidance.append(8,9);d.request(3*65536+32767,4*65536+32768,10*65536+1234,11*65536+65535,true);
 check(d.flags==0x21&&d.queued==1&&d.start==NativePathDescriptor::Cell{{3,5}}&&d.goal==NativePathDescriptor::Cell{{10,11}}&&d.x==10*65536+1234&&d.z==11*65536+65535,"Native submission half-rounds start coordinates and separately truncates destination bytes while retaining fixed-point destination");
 check(d.avoidance.count==1,"Submission defers fresh avoidance clearing until the synchronous solver reset");
 d.cancel();check(d.flags==0x21&&d.x==10*65536+1234&&d.avoidance.count==1,"Cancel mask preserves flag1 and mode32 without discarding the saved destination or witnesses");
 d.flags=0xff;d.cancel();check(d.flags==0xf1,"Native cancellation clears only descriptor bits2/4/8");
 d.request(3*65536,4*65536,7*65536,8*65536,false);check(d.flags==1&&d.queued==1&&d.avoidance.count==1&&d.minimumSquared==65536,"Local retry mode0 queues a fresh solve while preserving avoidance and squared range");
 check(NativePathDescriptor::startCoordinate(-49152)==0&&NativePathDescriptor::startCoordinate(-98304)==255&&NativePathDescriptor::coordinate(-65535)==0&&NativePathDescriptor::coordinate(-65536)==255,"Signed native integer division truncates toward zero before byte narrowing");
 check(NativePathDescriptor::startCoordinate(INT32_MAX)==1&&NativePathDescriptor::coordinate(256*65536)==0,"Native start rounding wraps the signed32 addition and coordinates narrow to the descriptor byte");
 std::cout<<checks<<" native path descriptor request/reset checks passed\n";
}
inline void nativePathSchedulerTests(){
 nativePathDescriptorTests();
 int checks=0,preparations=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 NativePathScheduler schedule;std::array<uint8_t,96> flags{};std::array<bool,96> live{};std::vector<int> visits,solves,modes;
 auto prepare=[&](){++preparations;};auto lookup=[&](int index)->uint8_t*{visits.push_back(index);return live[index]?&flags[index]:nullptr;};
 auto success=[&](int index,int mode){solves.push_back(index);modes.push_back(mode);return true;};
 check(schedule.cursor==0&&schedule.budget==1&&!schedule.attempts,"Native scheduler starts at slot0 with one complete solve per update");
 schedule.budget=0;schedule.attempts=7;check(schedule.step(prepare,lookup,success)==0&&preparations==1&&visits.empty()&&schedule.cursor==0,"Zero solve budget still refreshes native occupancy without scanning descriptors");
 schedule.budget=1;check(schedule.step(prepare,lookup,success)==0&&visits.size()==96&&visits.front()==0&&visits.back()==95&&schedule.cursor==0,"An empty registry scans exactly96 entries without consuming path work");
 visits.clear();live[2]=live[4]=live[7]=true;flags[2]=0x11;flags[4]=6;flags[7]=0x21;
 auto inspect=[&](int index,int mode){check(index==7&&flags[index]==0x28&&mode==1,"Pending bit1 becomes bit8 before solve and forwards original bit5 mode");return success(index,mode);};
 check(schedule.step(prepare,lookup,inspect)==1&&visits.size()==8&&schedule.cursor==8&&flags[7]==6,"A successful solve consumes one budget unit and resets the full descriptor flag byte to6");
 check(flags[2]==0x11&&flags[4]==6&&solves==std::vector<int>{7},"Disabled and completed descriptors retain flags and do not consume solve budget");
 visits.clear();solves.clear();modes.clear();live[95]=true;flags[95]=8;check(schedule.step(prepare,lookup,success)==1&&solves==std::vector<int>{95}&&schedule.cursor==0,"Round-robin scan resumes at the next slot and wraps after95");
 flags[7]=0xa9;auto fail=[&](int index,int mode){solves.push_back(index);check(index==7&&mode==1&&flags[index]==0xa8,"Failure fixture receives the original non-disabled descriptor state");return false;};
 visits.clear();solves.clear();check(schedule.step(prepare,lookup,fail)==1&&flags[7]==0xa2&&schedule.cursor==8,"Failed solves consume equal budget, clear bit8 and set bit2 while preserving other flags");
 visits.clear();solves.clear();schedule.budget=2;live[10]=live[12]=live[14]=true;flags[10]=flags[12]=flags[14]=1;
 check(schedule.step(prepare,lookup,success)==2&&solves==std::vector<int>({10,12})&&schedule.cursor==13&&flags[14]==1,"A larger original budget counts attempts rather than descriptor visits and leaves later work pending");
 visits.clear();solves.clear();check(schedule.step(prepare,lookup,success)==1&&solves==std::vector<int>{14}&&visits.size()==96&&schedule.cursor==13,"Sparse remaining work scans at most one full registry rotation without repeating completed work");
 flags.fill(1);live.fill(true);schedule.cursor=94;schedule.budget=255;visits.clear();solves.clear();
 check(schedule.step(prepare,lookup,success)==96&&visits.size()==96&&solves.size()==96&&solves[0]==94&&solves[1]==95&&solves[2]==0&&schedule.cursor==94,"Even a255-work budget visits each of the96 native descriptors only once per update");
 //Actual recovered flood is synchronous: the next descriptor waits until the
 //next update after this complete route has been traced, not a portable node budget.
 flags.fill(0);live.fill(false);visits.clear();solves.clear();schedule={};live[0]=live[1]=true;flags[0]=flags[1]=1;
 NativeNavigationGrid grid(14,14);NativeGridPath path(14,14);NativePathAvoidance avoidance;std::array<NativeGridPath::Result,2> results;
 auto flood=[&](int index,int mode){check(mode==0,"Normal queued descriptors pass mode0 to original path solve");solves.push_back(index);results[index]=path.solve(grid,{{3,3}},{{8,8}},0,0,index,0,false,0,0,avoidance,[](){return 0u;});return results[index].ready();};
 check(schedule.step(prepare,lookup,flood)==1&&flags[0]==6&&flags[1]==1&&results[0].nodes.size()==6&&results[1].nodes.empty(),"Default budget completes one real cost-gradient route and defers the next tank");
 check(schedule.step(prepare,lookup,flood)==1&&flags[1]==6&&results[1].nodes==results[0].nodes&&solves==std::vector<int>({0,1}),"Next update completes the next tank's original route in registry order");
 flags[0]=1;schedule.cursor=0;for(int z=0;z<14;z++)grid.mask(6,z)=0x4000;
 check(schedule.step(prepare,lookup,flood)==1&&flags[0]==2&&results[0].status==NativeGridPath::Status::NoRoute,"A genuine failed flood publishes original completion-without-valid-path flags2");
 std::cout<<checks<<" original native path descriptor scheduling and flood integration checks passed\n";
}
inline void nativeGridPathTests(){
 using P=NativeGridPath::Point;using S=NativeGridPath::Status;
 int checks=0,draws=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto random=[&](){++draws;return 0u;};NativePathAvoidance avoidance;
 NativeNavigationGrid grid(14,14);NativeGridPath path(14,14);
 auto solve=[&](P start,P goal,int minimum=0,int maximum=0){return path.solve(grid,start,goal,0,0,0,0,false,minimum,maximum,avoidance,random);};
 auto result=solve({{3,3}},{{8,8}});check(result.ready()&&result.nodes==std::vector<P>{{{3,3}},{{4,4}},{{5,5}},{{6,6}},{{7,7}},{{8,8}}},"Original open diagonal flood traces adjacent nodes in source-to-goal order");check(path.cost({{8,8}})==5&&!draws,"Native diagonal edges cost one and unequal bearings consume no RNG");
 result=solve({{3,5}},{{8,5}});check(result.ready()&&result.nodes==std::vector<P>{{{3,5}},{{4,5}},{{5,5}},{{6,5}},{{7,5}},{{8,5}}},"Original compass priority and cost gradient preserve a straight cardinal route");
 result=solve({{3,5}},{{10,5}},0,4*65536);check(result.ready()&&result.goal==P{{8,5}}&&result.nodes.back()==result.goal,"Inclusive original squared annulus updates the descriptor to its first reached grid point");
 result=solve({{6,6}},{{6,6}},4*65536,9*65536);check(result.ready()&&result.goal==P{{6,4}}&&result.nodes==std::vector<P>{{{6,6}},{{6,5}},{{6,4}}}&&draws==1,"Minimum-range retreat uses one equal-position RNG draw and original direction priority");
  result=solve({{3,3}},{{8,8}},9*65536,4*65536);check(result.status==S::NoRoute&&result.nodes.empty()&&draws==2,"An empty native annulus exhausts the flood and retains the equal-goal RNG visit instead of rejecting or widening the range");
 avoidance.append(5,5);result=solve({{3,3}},{{8,8}});check(result.ready()&&path.cost({{5,5}})==-2&&std::find(result.nodes.begin(),result.nodes.end(),P{{5,5}})==result.nodes.end(),"Retained local witnesses become forbidden native global flood cells");avoidance.request(true);
 for(int z=0;z<=8;z++)grid.mask(6,z)=0x4000;result=solve({{3,5}},{{10,5}});bool detour=result.ready();int farthest=0;for(size_t i=0;i<result.nodes.size();i++){const auto point=result.nodes[i];farthest=std::max(farthest,point[1]);detour&=!(grid.mask(point[0],point[1])&0x4000);if(i){const auto previous=result.nodes[i-1];detour&=std::max(std::abs(point[0]-previous[0]),std::abs(point[1]-previous[1]))==1;}}check(detour&&farthest>=10,"Original two-by-two flood finds an adjacent-node detour around a scenery wall without corner cutting");
 for(int z=0;z<14;z++)grid.mask(6,z)=0x4000;result=solve({{3,5}},{{10,5}});check(result.status==S::NoRoute&&result.nodes.empty(),"A complete scenery barrier terminates the native flood without a fabricated route");
 std::fill(grid.masks.begin(),grid.masks.end(),0);grid.mask(2,2)=0x4000;result=solve({{3,3}},{{8,8}});check(result.ready()&&result.start==P{{3,4}},"Blocked original start relocation searches positive Z before positive X");
 std::fill(grid.masks.begin(),grid.masks.end(),0);grid.mask(7,7)=0x4000;result=solve({{3,3}},{{8,8}});check(result.ready()&&result.goal==P{{8,9}},"Original goal relocation preserves the asymmetric positive-neighbour order");
 std::fill(grid.masks.begin(),grid.masks.end(),0);for(int x=7;x<=10;x++)for(int z=7;z<=10;z++)grid.mask(x,z)=0x4000;result=solve({{3,3}},{{8,8}});check(result.status==S::NoRoute&&path.cost({{8,8}})==-1,"One clear endpoint admits a search and forcibly opens the goal cell even when its surrounding scenery blocks arrival");
 std::fill(grid.masks.begin(),grid.masks.end(),0x4000);result=solve({{3,3}},{{8,8}});check(result.status==S::EndpointsBlocked,"Only failure of both original endpoint-clearance results rejects initialization");
 std::fill(grid.masks.begin(),grid.masks.end(),0);grid.mask(3,3)=0x4000;result=solve({{3,3}},{{8,8}});check(result.ready()&&result.start==P{{3,3}}&&path.cost({{3,3}})==0&&grid.mask(3,3)==0x4000,"Native seeding permits leaving an unresolved blocked start without altering the source obstacle grid");
 result=solve({{3,3}},{{0,0}});check(result.ready()&&result.goal==P{{1,1}},"Original goal zero coordinates normalize to one before clearance");
 NativeNavigationGrid maze(128,128);std::fill(maze.masks.begin(),maze.masks.end(),0x4000);
 for(int row=0;row<6;row++){const int base=2+row*4;for(int x=2;x<=123;x++)for(int z=base;z<=base+1;z++)maze.mask(x,z)=0;if(row<5){const int x=(row&1)?2:122;for(int xx=x;xx<=x+1;xx++)for(int z=base+2;z<=base+5;z++)maze.mask(xx,z)=0;}}
 NativeGridPath longPath(128,128);const auto limited=longPath.solve(maze,{{3,3}},{{3,23}},0,0,0,0,false,0,0,avoidance,random);check(limited.status==S::PathCapacity&&limited.nodes.size()==512,"A real long serpentine corridor respects the original512-node descriptor limit");
 std::cout<<checks<<" original native grid flood, annulus, trace and capacity checks passed\n";
 nativePathSchedulerTests();
}
