#pragma once
// Recovered coarse destination admission (43f2c0,4a2030..4a30c0,4a5010).
// The coarse grid remains separate from portable routing/physical contact.
// Its recovered liquid permissions are also shared by the bounded route planner.
// Actor classification/reservations must be supplied by the native actor bridge;
// portable collider kinds are not native actor classes.
struct NativeNavigationPolicy {
 inline static constexpr std::array<uint8_t,25> movementClasses{{0,1,3,4,0,1,2,3,4,0,1,2,3,4,5,0,1,2,3,4,5,0,3,4,5}};
 inline static constexpr std::array<std::array<uint8_t,7>,6> liquids{{
  {{0,0,1,1,1,0,2}},{{0,0,1,1,1,0,2}},{{0,0,1,1,1,0,2}},
  {{0,0,1,1,1,0,2}},{{0,1,1,1,1,1,2}},{{1,1,1,1,1,1,1}}
 }};
 std::array<std::array<bool,5>,6> terrainBlocked{};
 explicit NativeNavigationPolicy(const DriveData& drive){
  // 4a5010 initializes this table from variants9..14, not zeroed executable BSS.
  for(int c=0;c<6;c++)for(int material=0;material<5;material++)terrainBlocked[c][material]=drive.tracks[9+c].surfaces[material]==0;
 }
 static int movementClass(int trackVariant){return trackVariant>=0&&trackVariant<int(movementClasses.size())?movementClasses[trackVariant]:-1;}
 enum class Request {Current,Alternate};
 static uint32_t requestMask(int trackVariant,int owner,Request request=Request::Current){
  const int c=movementClass(trackVariant);if(c<0)return 0x4000;
  uint32_t mask=0x4000u|((0x41u)<<c);
  if(owner==0){if(c!=5)mask|=0x1000;mask|=request==Request::Current?0x05000000u:0x0a000000u;}
  else if(owner==1){if(c!=5)mask|=0x2000;mask|=request==Request::Current?0x50000000u:0xa0000000u;}
  return mask;
 }
 uint32_t terrainMask(int material)const{
  if(material<0||material>=5)throw std::runtime_error("Invalid native navigation material");
  uint32_t mask=0;for(int c=0;c<6;c++)if(terrainBlocked[c][material])mask|=1u<<c;return mask;
 }
 static uint32_t overlayLiquid(uint32_t mask,int signedHeight,int liquidType,uint8_t knownOwners){
  if(!signedHeight)return mask; // cell+7 is signed height; region+41 supplies type.
  if(liquidType<0||liquidType>=7)throw std::runtime_error("Invalid native navigation liquid");
  mask&=~0x3000u;
  for(int c=0;c<6;c++){
   const int policy=liquids[c][liquidType];
   if(policy==0)mask|=0x40u<<c;
   else if(policy==2){if(knownOwners&1)mask|=0x1000;if(knownOwners&2)mask|=0x2000;}
  }
  return mask;
 }
 // 4890d0 returns a byte: transmitter class17 has weight3; other classes1.
 static uint8_t attachmentWeight(int nativeActorClass){return nativeActorClass==17?3:1;}
 static uint32_t actorMask(bool owner0C,bool owner0D,bool owner1C,bool owner1D,uint8_t weight,Request phase){
  uint32_t mask=(uint32_t(weight)&15u)<<16;
  if(phase==Request::Current){if(owner0C)mask|=0x01000000;if(owner0D)mask|=0x02000000;if(owner1C)mask|=0x10000000;if(owner1D)mask|=0x20000000;}
  else{if(owner0C)mask|=0x04000000;if(owner0D)mask|=0x08000000;if(owner1C)mask|=0x40000000;if(owner1D)mask|=0x80000000;}
  return mask;
 }
};
// Native actor+1e9 class, actor flags, spatial flags+1e1 and private state.
// Supply these from constructor/runtime evidence, never portable provenance kinds.
struct NativeNavigationActor {
 int nativeClass=-1;uint32_t flags=0,privateWord=0;uint16_t spatialFlags=1;
 uint8_t privateOwner=4;bool parented=false,hasGraphic=false,graphicEnabled=true;
 std::array<int,4> playerControl{{-1,-1,-1,-1}};
 bool enemyControl(int owner)const{return owner>=0&&owner<4&&playerControl[owner]==2;}
 //4a2d00: only modes50/51 participate; owner4 is deliberately neutral.
 bool privateOwnership(int owner)const{return privateWord==51||(privateWord==50&&privateOwner!=4&&privateOwner==owner);}
 bool blocksC(int owner)const{
  switch(nativeClass){case 0:return true;case 1:return privateOwnership(owner);case 9:return true;case 10:case 11:return false;case 22:return (privateWord&16)!=0;default:return !(flags&0x80000000u)||enemyControl(owner);}
 }
 bool blocksD(int owner)const{
  switch(nativeClass){case 0:case 2:case 10:case 11:case 13:case 16:case 20:case 22:return false;case 1:return privateOwnership(owner);case 9:return uint8_t(privateWord)!=0;default:return !(flags&0x80000000u)||enemyControl(owner);}
 }
 uint32_t mask()const{
  if(parented||!(flags&4u)||(hasGraphic&&!graphicEnabled)||!(spatialFlags&3))return 0;
  //4a22d0 chooses bit2 before bit1. These are distinct spatial modes,
  // not a render interpolation phase or the private actor provenance kind.
  const auto phase=(spatialFlags&2)?NativeNavigationPolicy::Request::Current:NativeNavigationPolicy::Request::Alternate;
  const bool c0=blocksC(0),c1=blocksC(1);
  const uint8_t weight=(flags&0x80000000u)?NativeNavigationPolicy::attachmentWeight(nativeClass):0;
  return NativeNavigationPolicy::actorMask(c0,blocksD(0),c1,blocksD(1),weight,phase);
 }
};
struct NativeNavigationGrid {
 int width,height;
 // Native mask grid is Z-major, reservation-owner grid X-major, both stride128.
 std::vector<uint32_t> masks;
 std::vector<int8_t> reservations;
 explicit NativeNavigationGrid(int w,int h):width(w),height(h),masks(128*128),reservations(128*128,-1){
  if(w<1||h<1||w>128||h>128)throw std::runtime_error("Invalid native navigation dimensions");
 }
 bool contains(int x,int z)const{return x>=0&&z>=0&&x<width&&z<height;}
 uint32_t& mask(int x,int z){if(!contains(x,z))throw std::runtime_error("Native navigation mask out of bounds");return masks[z*128+x];}
 uint32_t mask(int x,int z)const{if(!contains(x,z))throw std::runtime_error("Native navigation mask out of bounds");return masks[z*128+x];}
 int reservation(int x,int z)const{if(!contains(x,z))throw std::runtime_error("Native reservation out of bounds");return reservations[x*128+z];}
 bool reserve(int x,int z,int tankSlot){
  if(!contains(x,z)||tankSlot<0||tankSlot>127)throw std::runtime_error("Invalid native tank reservation");
  auto& cell=reservations[x*128+z];if(cell!=-1)return false;cell=int8_t(tankSlot);return true;
 }
 void release(int x,int z){if(!contains(x,z))throw std::runtime_error("Native reservation out of bounds");reservations[x*128+z]=-1;}
 void clearReservations(){std::fill(reservations.begin(),reservations.end(),int8_t(-1));}
 //485920 claims the waypoint cell and its negative-X/Z neighbours. The
 //native caller4b22c0 clears its previous record through14e0 before claiming.
 int reserveTankCells(int x,int z,int privateTankIndex){
  if(!contains(x,z)||privateTankIndex<0||privateTankIndex>=96)throw std::runtime_error("Invalid native tank waypoint reservation");
  int claimed=0;if(x&&z)claimed+=reserve(x-1,z-1,privateTankIndex);if(z)claimed+=reserve(x,z-1,privateTankIndex);if(x)claimed+=reserve(x-1,z,privateTankIndex);claimed+=reserve(x,z,privateTankIndex);return claimed;
 }
 //4859f0/485a90 clear unconditionally; adding an owner test changes the rule.
 void releaseTankCells(int x,int z){if(x==-1||z==-1)return;if(!contains(x,z))throw std::runtime_error("Invalid native tank reservation release");if(x&&z)release(x-1,z-1);if(z)release(x,z-1);if(x)release(x-1,z);release(x,z);}
 void scenery(int x,int z,bool occupied){if(occupied)mask(x,z)|=0x4000;else mask(x,z)&=~0x4000u;}
 //4a26b0 samples terrain at integer cell corners, then4a2030 overlays
 //signed liquid height/group knowledge and4a2790 adds active grid scenery.
 //Contact cells are X-major/dimension-stride; navigation is Z-major/128.
 //Build on demand until the complete actor/waypoint bridge can admit commands.
 //Refreshing the lower word must not erase actor stamps or reservations.
 template<class SceneryRange> void refreshGround(const ContactWorld& world,const NativeNavigationPolicy& policy,const LiquidRegionKnowledge& knowledge,const SceneryRange& sceneryRows){
  if(world.dimension!=width||world.dimension!=height||world.cells.size()!=size_t(width)*height||world.liquidRegions.size()!=world.cells.size()||knowledge.masks.size()!=size_t(world.liquidRegionCount))throw std::runtime_error("Mixed native navigation ground inputs");
  std::vector<uint32_t> ground(128*128);
  for(int x=0;x<width;x++)for(int z=0;z<height;z++){
   const auto& cell=world.cells[x*height+z];const int region=world.liquidRegion(x,z);
   if(region>=int(knowledge.masks.size()))throw std::runtime_error("Invalid native navigation liquid group");
   const uint8_t known=region<0?0:knowledge.masks[region];
   ground[z*128+x]=NativeNavigationPolicy::overlayLiquid(policy.terrainMask(world.material(x,z)),cell.water,cell.type,known);
  }
  for(const auto& row:sceneryRows)if(row.active()){
   if(!contains(row.x,row.z))throw std::runtime_error("Invalid native navigation scenery cell");
   ground[row.z*128+row.x]|=0x4000;
  }
  for(int z=0;z<height;z++)for(int x=0;x<width;x++){const size_t at=z*128+x;masks[at]=(masks[at]&0xffff0000u)|ground[at];}
 }
 void clearActors(){for(int z=0;z<height;z++)for(int x=0;x<width;x++)mask(x,z)&=0xffffu;}
 void stampActor(int minimumX,int maximumX,int minimumZ,int maximumZ,uint32_t actorMask){
  if(actorMask&0xffffu)throw std::runtime_error("Native actor mask overlaps terrain");
  for(int z=std::max(0,minimumZ);z<=std::min(height-1,maximumZ);z++)for(int x=std::max(0,minimumX);x<=std::min(width-1,maximumX);x++)mask(x,z)|=actorMask;
 }
 //4a2390/4a24f0 truncate signed fixed-point world bounds toward zero.
 //49c2e0 uses fixed half-unit X/Z bounds for a normal tank wrapper.
 inline static constexpr std::array<int32_t,4> tankWrapperBounds{{-32768,32768,-32768,32768}};
 static std::array<int,4> actorRectangle(int32_t x,int32_t z,const std::array<int32_t,4>& bounds){return {int((int64_t(x)+bounds[0])/65536),int((int64_t(x)+bounds[1])/65536),int((int64_t(z)+bounds[2])/65536),int((int64_t(z)+bounds[3])/65536)};}
 void stampActorFixed(const NativeNavigationActor& actor,int32_t x,int32_t z,const std::array<int32_t,4>& bounds){const auto bits=actor.mask();if(!bits)return;const auto r=actorRectangle(x,z,bounds);stampActor(r[0],r[1],r[2],r[3],bits);}
 enum class Admission {Accepted,OutOfBounds,NoTracks,Blocked,Reserved,Capacity};
 Admission admit(int x,int z,int trackVariant,int owner,int tankSlot,uint8_t attachedWeight,bool enemyControl,NativeNavigationPolicy::Request request=NativeNavigationPolicy::Request::Current)const{
  if(!contains(x,z))return Admission::OutOfBounds;
  if(NativeNavigationPolicy::movementClass(trackVariant)<0)return Admission::NoTracks;
  const uint32_t cell=mask(x,z);
  if(cell&NativeNavigationPolicy::requestMask(trackVariant,owner,request))return Admission::Blocked;
  const int reserved=reservation(x,z);if(reserved!=-1&&reserved!=tankSlot)return Admission::Reserved;
  const int weight=(cell>>16)&15;
  if(weight&&(enemyControl||int(attachedWeight)+weight>3))return Admission::Capacity;
  return Admission::Accepted;
 }
};
//485110 truncates signed fixed-point bounds before arithmetic-shifting the
//integer coordinates by one. 4badc0 queries the resulting 64x64 root buckets.
struct NativeMissionSpatialBounds {
 static std::array<int,4> rectangle(int32_t x,int32_t z,const std::array<int32_t,4>& bounds){
  auto result=NativeNavigationGrid::actorRectangle(x,z,bounds);
  for(auto& n:result)n=n>=0?n/2:-int((int64_t(-n)+1)/2);
  return result;
 }
 static bool contains(int32_t x,int32_t z,const std::array<int32_t,4>& bounds,int bucket){
  if(bucket<0||bucket>=4096)return false;
  const auto r=rectangle(x,z,bounds);const int bx=bucket&63,bz=bucket>>6;
  return r[1]-r[0]<2&&r[3]-r[2]<2&&bx>=r[0]&&bx<=r[1]&&bz>=r[2]&&bz<=r[3];
 }
};
//4bc120/4bc1f0: inclusive rectangle overlap uses the named actor itself,
//applied XZ and original190/194/1a0/1a4 words. Preserve subtraction verbatim.
struct NativeMissionRectangle {
 static bool contains(int32_t x,int32_t z,const std::array<int32_t,6>& nominal,int x0,int z0,int x1,int z1){const auto fixed=[](int v){return int32_t(uint32_t(v)<<16);};const auto add=[](int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));};const auto sub=[](int32_t a,int32_t b){return int32_t(uint32_t(a)-uint32_t(b));};return fixed(x0)<=add(x,nominal[1])&&fixed(x1)>=sub(x,nominal[0])&&fixed(z0)<=add(z,nominal[5])&&fixed(z1)>=sub(z,nominal[4]);}
};
//4bc240: the applied named actor origin, with percent-unit radius. The Z
//difference spills to float before its square; X remains a signed integer.
struct NativeMissionProximity {
 static bool contains(int32_t x,int32_t z,int targetX,int targetZ,int percent){
  const auto fixed=[](int v){return int32_t(uint32_t(v)<<16);};const int32_t radius=nativeFloatCallInteger(static_cast<long double>(fixed(percent))*0.0099945068359375L);const int32_t limit=nativeFloatCallInteger(static_cast<long double>(radius)*radius/65536.0L);const int32_t dx=int32_t(uint32_t(x)-uint32_t(fixed(targetX))),dz=int32_t(uint32_t(z)-uint32_t(fixed(targetZ)));const float spilledZ=float(dz);const int32_t squareX=nativeFloatCallInteger(static_cast<long double>(dx)*dx/65536.0L),squareZ=nativeFloatCallInteger(static_cast<long double>(spilledZ)*spilledZ/65536.0L);return int32_t(uint32_t(squareX)+uint32_t(squareZ))<=limit;
 }
};
//4a3970/4a3110: local movement examines the new edge of a two-by-two
//waypoint footprint. The result contains BLOCKED cells, not free candidates.
struct NativeLocalWaypoint {
 struct Result {std::array<std::array<int,2>,5> blocked{};uint8_t count=0;bool clear()const{return !count;}};
 template<class Random> static int bearing(int x,int z,int targetX,int targetZ,Random random){
  if(x<0||z<0||targetX<0||targetZ<0||x>127||z>127||targetX>127||targetZ>127)throw std::runtime_error("Unsupported native waypoint bearing coordinates");
  const int dx=(targetX>x)-(targetX<x),dz=(targetZ>z)-(targetZ<z);
  static constexpr int directions[3][3]={{7,0,1},{6,-1,2},{5,4,3}};
  const int direction=directions[dz+1][dx+1];return direction<0?int(random()&7):direction;
 }
 template<class Blocked> static Result scan(int x,int z,int direction,int width,int height,Blocked blocked){
  if(width<1||height<1||width>128||height>128||x<0||z<0||x>=width||z>=height||direction<0||direction>7)throw std::runtime_error("Invalid native local waypoint query");
  Result out;bool admitted=false;
  switch(direction){
  case 0:admitted=x>0&&z>=2;break;
  case 1:admitted=x>0&&x<width-2&&z>=2;break;
  case 2:admitted=x<width-2&&z>0;break;
  case 3:admitted=x>0&&x<width-2&&z>0&&z<height-2;break;
  case 4:admitted=x>0&&z<height-2;break;
  case 5:admitted=x>=2&&z>0&&z<height-2;break;
  case 6:admitted=x>=2&&z>0;break;
  case 7:admitted=x>=2&&z>=2;break;
  }
  //The native guard returns zero witnesses without querying a clipped edge.
  if(!admitted)return out;
  static constexpr int count[8]={2,5,2,5,2,5,2,5};
  static constexpr int offsets[8][5][2]={
   {{-1,-2},{0,-2}},{{-1,-2},{0,-2},{1,-2},{1,-1},{1,0}},
   {{1,-1},{1,0}},{{1,-1},{1,0},{1,1},{0,1},{-1,1}},
   {{-1,1},{0,1}},{{-2,-1},{-2,0},{-2,1},{-1,1},{0,1}},
   {{-2,-1},{-2,0}},{{-2,0},{-2,-1},{-2,-2},{-1,-2},{0,-2}}
  };
  for(int i=0;i<count[direction];i++){const int xx=x+offsets[direction][i][0],zz=z+offsets[direction][i][1];if(blocked(xx,zz))out.blocked[out.count++]={{xx,zz}};}
  return out;
 }
};
//4a2950/4a29a0/4a3ca0: retain blocked witnesses across local replans.
//The 65th append resets the active prefix; this is not an LRU or dedup set.
struct NativePathAvoidance {
 std::array<std::array<uint8_t,2>,64> cells{};uint8_t count=0;
 void request(bool fresh){if(fresh)count=0;}
 void append(int x,int z){if(x<0||z<0||x>127||z>127)throw std::runtime_error("Invalid native path avoidance cell");if(count>=64)count=0;cells[count++]={{uint8_t(x),uint8_t(z)}};}
 void append(const NativeLocalWaypoint::Result& result){for(int i=0;i<result.count;i++)append(result.blocked[i][0],result.blocked[i][1]);}
 void apply(std::vector<int16_t>& costs)const{if(costs.size()!=128*128)throw std::runtime_error("Mixed native path cost grid");for(int i=0;i<count;i++)costs[cells[i][1]*128+cells[i][0]]=-2;}
};
#include "world-native-path.h"
inline void nativeLocalWaypointTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 int draws=0;auto random=[&](){++draws;return 0x33u;};
 const std::array<std::array<int,2>,8> goals{{{{20,29}},{{21,29}},{{21,30}},{{21,31}},{{20,31}},{{19,31}},{{19,30}},{{19,29}}}};
 for(int direction=0;direction<8;direction++)check(NativeLocalWaypoint::bearing(20,30,goals[direction][0],goals[direction][1],random)==direction,"Native local bearing preserves original compass table");
 check(!draws&&NativeLocalWaypoint::bearing(20,30,21,120,random)==3&&!draws,"Unequal native waypoint bearings use coordinate signs without angle quantization or RNG");
 check(NativeLocalWaypoint::bearing(20,30,20,30,random)==3&&draws==1,"Equal native waypoints consume exactly one original random draw and mask seven");
 std::vector<std::array<int,2>> visited;
 auto edge=NativeLocalWaypoint::scan(20,30,1,127,127,[&](int x,int z){visited.push_back({{x,z}});return z==28&&x!=20;});
 check(visited==std::vector<std::array<int,2>>{{{19,28}},{{20,28}},{{21,28}},{{21,29}},{{21,30}}},"Northeast local query retains the five original leading-edge calls in order");
 check(!edge.clear()&&edge.count==2&&edge.blocked[0]==std::array<int,2>{{19,28}}&&edge.blocked[1]==std::array<int,2>{{21,28}},"Local witness output retains only blocked cells in original order");
 for(int direction=0;direction<8;direction++){
  int calls=0;auto clear=NativeLocalWaypoint::scan(20,30,direction,127,127,[&](int,int){++calls;return false;});
  check(clear.clear()&&calls==(direction&1?5:2),"Every native compass edge visits its complete two/five-cell footprint when clear");
  auto blocked=NativeLocalWaypoint::scan(20,30,direction,127,127,[](int,int){return true;});
  check(!blocked.clear()&&blocked.count==(direction&1?5:2),"Every blocked edge retains all original witnesses without early exit");
 }
 int calls=0;auto query=[&](int,int){++calls;return true;};
 check(NativeLocalWaypoint::scan(5,5,2,7,11,query).clear()&&!calls,"East boundary uses width minus two and does not query outside a rectangular map");
 check(NativeLocalWaypoint::scan(3,9,4,7,11,query).clear()&&!calls,"South boundary uses independent height minus two");
 check(NativeLocalWaypoint::scan(1,5,6,7,11,query).clear()&&!calls,"West boundary rejects the two-cell leading edge before querying");
 check(NativeLocalWaypoint::scan(3,1,0,7,11,query).clear()&&!calls,"North boundary preserves the original no-witness guard");
 check(NativeLocalWaypoint::scan(4,5,2,7,11,query).count==2&&calls==2,"Last legal east edge remains admitted at the exact boundary");
 NativeNavigationGrid grid(32,32);grid.mask(21,19)=0x10000000u;grid.reserve(21,20,2);
 auto local=[&](int x,int z){return grid.admit(x,z,0,1,1,0,true)!=NativeNavigationGrid::Admission::Accepted;};
 edge=NativeLocalWaypoint::scan(20,20,2,32,32,local);check(edge.count==2&&edge.blocked[0]==std::array<int,2>{{21,19}}&&edge.blocked[1]==std::array<int,2>{{21,20}},"Actual local C mask and another private tank reservation both become ordered witnesses");
 grid.release(21,20);check(NativeLocalWaypoint::scan(20,20,2,32,32,local).count==1,"Releasing a waypoint reservation removes only its corresponding local witness");
 auto global=[&](int x,int z){return grid.admit(x,z,0,1,1,0,true,NativeNavigationPolicy::Request::Alternate)!=NativeNavigationGrid::Admission::Accepted;};
 check(NativeLocalWaypoint::scan(20,20,2,32,32,global).clear(),"The same factory cell remains clear under the distinct original global D query");
 grid.mask(21,19)=0;grid.mask(21,20)=0x10000u;check(NativeLocalWaypoint::scan(20,20,2,32,32,local).count==1,"Original enemy pickup-capacity refusal also enters local avoidance");
 NativePathAvoidance avoidance;avoidance.append(edge);avoidance.append(21,19);check(avoidance.count==3&&avoidance.cells[0]==avoidance.cells[2],"Native avoidance preserves repeated witnesses instead of deduplicating them");
 avoidance.request(false);check(avoidance.count==3,"Local replan retains its blocked-cell prefix");avoidance.request(true);check(!avoidance.count,"A fresh original request explicitly clears its avoidance prefix");
 for(int i=0;i<64;i++)avoidance.append(i,7);check(avoidance.count==64,"Native avoidance admits all64 stored cells");avoidance.append(5,9);check(avoidance.count==1&&avoidance.cells[0]==std::array<uint8_t,2>{{5,9}},"The65th witness resets the active prefix to the newly appended cell");
 std::vector<int16_t> costs(128*128,-1);avoidance.apply(costs);check(costs[9*128+5]==-2&&costs[7*128]==-1&&costs[5*128+9]==-1,"Global cost application stamps only the retained prefix in native Z-major order");
 std::cout<<checks<<" native local waypoint edge, witness and avoidance checks passed\n";
}
inline void nativeNavigationTests(const DriveData& drive){
 nativeGridPathTests();
 nativeLocalWaypointTests();
 using P=NativeNavigationPolicy;using A=NativeNavigationGrid::Admission;
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 P policy(drive);
 // Independent class outcomes from4a2c50/4a2d50 with zero private state.
 const std::array<int,32> cLocal{{1,0,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1}};
 const std::array<int,32> dLocal{{0,0,0,1,1,1,1,1,1,0,0,0,1,0,1,1,0,1,1,1,0,1,0,1,1,1,1,1,1,1,1,1}};
 for(int nativeClass=0;nativeClass<32;nativeClass++)for(bool weighted:{false,true}){
  NativeNavigationActor actor;actor.nativeClass=nativeClass;actor.flags=4u|(weighted?0x80000000u:0);actor.playerControl={0,2,-1,-1};
  const bool specialC=nativeClass==0||nativeClass==1||nativeClass==9||nativeClass==10||nativeClass==11||nativeClass==22;
  const bool specialD=nativeClass==0||nativeClass==1||nativeClass==2||nativeClass==9||nativeClass==10||nativeClass==11||nativeClass==13||nativeClass==16||nativeClass==20||nativeClass==22;
  check(actor.blocksC(0)==bool(cLocal[nativeClass]&&(!weighted||specialC))&&actor.blocksD(0)==bool(dLocal[nativeClass]&&(!weighted||specialD)),"Original native class switches distinguish local collision categories and weighted pickup permissions");
  check(actor.blocksC(1)==bool(cLocal[nativeClass])&&actor.blocksD(1)==bool(dLocal[nativeClass]),"Original enemy control2 sees weighted actors through both native class predicates");
 }
 NativeNavigationActor actor;actor.flags=4;actor.nativeClass=1;
 for(int mode:{0,49,50,51,52})for(int owner=0;owner<5;owner++){actor.privateWord=mode;actor.privateOwner=uint8_t(owner);for(int viewer=0;viewer<2;viewer++)check(actor.blocksC(viewer)==(mode==51||(mode==50&&owner==viewer))&&actor.blocksD(viewer)==actor.blocksC(viewer),"Native class1 private modes50/51 preserve owner-specific and neutral admission");}
 actor.nativeClass=9;for(int mode:{0,1,256,257}){actor.privateWord=mode;check(actor.blocksC(0)&&actor.blocksD(0)==bool(mode&255),"Native class9 reads its private low byte and has distinct C/D predicates");}
 actor.nativeClass=22;for(int mode:{0,1,16,17,256}){actor.privateWord=mode;check(actor.blocksC(0)==bool(mode&16)&&!actor.blocksD(0),"Native class22 tests private bit16 only for C occupancy");}
 actor.nativeClass=0;actor.privateWord=0;actor.spatialFlags=1;check(actor.mask()==0x44000000u,"Default native spatial mode stamps alternate owner C bits without invented attachment weight");actor.spatialFlags=2;check(actor.mask()==0x11000000u,"Native spatial bit2 selects current owner C occupancy");actor.spatialFlags=3;check(actor.mask()==0x11000000u,"Native spatial bit2 takes precedence when both modes are set");actor.spatialFlags=4;check(actor.mask()==0,"Actors without either native spatial bit do not stamp occupancy");actor.spatialFlags=1;actor.flags=0;check(actor.mask()==0,"Actor navigation requires original actor flag4");actor.flags=4;actor.parented=true;check(actor.mask()==0,"Parented component actors do not stamp a separate occupancy rectangle");actor.parented=false;actor.hasGraphic=true;actor.graphicEnabled=false;check(actor.mask()==0,"Disabled original graphic nodes exclude their actor from occupancy");actor.hasGraphic=false;check(actor.mask()==0x44000000u,"Actors with no graphic node can still occupy native navigation cells");actor.nativeClass=17;actor.flags=0x80000004u;actor.playerControl={0,0,-1,-1};check(actor.mask()==0x30000u,"Weighted native transmitter contributes weight3 without blocking local pickup masks");actor.nativeClass=5;check(actor.mask()==0x10000u,"Other weighted native actors contribute weight1");actor.playerControl[1]=2;check(actor.mask()==0xc0010000u,"Enemy-only weighted actor bits retain the alternate spatial layout");

 // Independent recovered results for the five terrain materials and seven liquids.
 const std::array<uint32_t,5> land{{1,0,0,0,19}};
 const std::array<uint32_t,7> wet{{0x7c0,0x3c0,0,0,0,0x3c0,0}};
 for(int material=0;material<5;material++)check(policy.terrainMask(material)==land[material],"Native terrain table comes from the six original representative track records");
 for(int material=0;material<5;material++)for(int type=0;type<7;type++)for(int known=0;known<4;known++){
  const uint32_t knowledge=type==6?uint32_t(known)<<12:0;
  const uint32_t expected=land[material]|wet[type]|knowledge;
  check(P::overlayLiquid(land[material],7,type,known)==expected&&P::overlayLiquid(land[material],-7,type,known)==expected,"Liquid admission combines terrain, liquid and owner knowledge identically on interior and outline cells");
 }
 check(P::overlayLiquid(0x3000,0,-1,0)==0x3000,"Zero liquid height leaves the cell mask untouched without reading type");
 check(P::overlayLiquid(0xffff3000u,1,3,0)==0xffff0000u,"Liquid overlay preserves unrelated bits and clears prior owner knowledge");
 const std::array<uint32_t,6> classMasks{{0x41,0x82,0x104,0x208,0x410,0x820}};
 for(int variant=0;variant<25;variant++)for(int owner=0;owner<5;owner++)for(auto phase:{P::Request::Current,P::Request::Alternate}){
  const int c=P::movementClass(variant);uint32_t expected=0x4000|classMasks[c];
  if(owner==0){expected|=phase==P::Request::Current?0x05000000:0x0a000000;if(c!=5)expected|=0x1000;}
  if(owner==1){expected|=phase==P::Request::Current?0x50000000:0xa0000000;if(c!=5)expected|=0x2000;}
  check(P::requestMask(variant,owner,phase)==expected,"Movement request preserves native class and owner phase permissions");
 }
 NativeNavigationGrid grid(7,11);grid.mask(2,9)=0x4000;
 check(grid.masks[9*128+2]==0x4000&&grid.mask(6,10)==0&&grid.mask(2,3)==0,"Navigation masks retain native Z-major stride on a rectangular map");
 check(grid.admit(2,9,0,0,2,0,false)==A::Blocked&&grid.admit(9,2,0,0,2,0,false)==A::OutOfBounds,"Admission refuses scenery and checks map bounds before indexing");
 check(grid.admit(3,2,-1,0,2,0,false)==A::NoTracks,"Treadless turret cannot receive terrain movement orders");
 check(grid.reserve(3,2,127)&&!grid.reserve(3,2,4)&&grid.reservations[3*128+2]==127&&grid.reservation(2,3)==-1,"Tank reservation is signed-byte X-major and first claim wins");
 check(grid.admit(3,2,0,0,127,0,false)==A::Accepted&&grid.admit(3,2,0,0,4,0,false)==A::Reserved,"Only the reserving native private tank slot can reuse its destination");
 grid.release(3,2);check(grid.admit(3,2,0,0,4,0,false)==A::Accepted,"Native single-cell reservation release restores admission");
 grid.reserve(1,1,0);grid.clearReservations();check(grid.reservation(1,1)==-1&&grid.reservation(3,2)==-1,"Native reservation reset fills the complete grid with minus one");
 for(int weight=0;weight<16;weight++)for(int attached=0;attached<5;attached++)for(bool enemy:{false,true}){
  grid.mask(3,2)=uint32_t(weight)<<16;const bool accepted=!weight||(!enemy&&weight+attached<=3);
  check((grid.admit(3,2,0,0,4,uint8_t(attached),enemy)==A::Accepted)==accepted,"Attachment capacity and enemy-control occupancy rules preserve zero-weight early admission");
 }
 check(P::attachmentWeight(17)==3&&P::attachmentWeight(9)==1&&P::attachmentWeight(0)==1,"Native attachment weight distinguishes a captured transmitter");
 for(auto phase:{P::Request::Current,P::Request::Alternate})for(int flags=0;flags<16;flags++){
  const auto actor=P::actorMask(flags&1,flags&2,flags&4,flags&8,1,phase);
  const uint32_t expected=0x10000u|((flags&1)?0x01000000u:0)|((flags&2)?0x02000000u:0)|((flags&4)?0x10000000u:0)|((flags&8)?0x20000000u:0);
  check(actor==(phase==P::Request::Current?expected:((expected&0xff000000u)<<2)|0x10000u),"Actor stamp owner permission bits use distinct current and alternate phases");
 }
 grid.mask(3,2)=0;grid.stampActor(3,4,2,3,P::actorMask(true,false,false,true,1,P::Request::Current));grid.stampActor(3,3,2,2,P::actorMask(false,true,true,false,1,P::Request::Alternate));
 check(((grid.mask(3,2)>>16)&15)==1&&grid.mask(4,3)==0x21010000u&&grid.mask(4,4)==0,"Native actor rectangles are inclusive and combine weight nibbles with bitwise OR");
 grid.scenery(3,2,true);grid.clearActors();check(grid.mask(3,2)==0x4000&&grid.mask(4,3)==0&&grid.mask(2,9)==0x4000,"Per-update actor clearing preserves the lower terrain/liquid/scenery word");
 grid.scenery(2,9,false);check(grid.mask(2,9)==0,"Removing a grid scenery actor clears its native static bit");
 for(int known=0;known<4;known++){
  grid.mask(3,2)=P::overlayLiquid(0,4,6,uint8_t(known));
  for(int owner=0;owner<2;owner++){check((grid.admit(3,2,0,owner,1,0,false)==A::Accepted)==!(known&(1<<owner)),"Quicksand discovery affects the observing owner only");check(grid.admit(3,2,14,owner,1,0,false)==A::Accepted,"Movement class5 ignores native ground-liquid knowledge bits");}
 }

 grid.clearReservations();check(grid.reserveTankCells(4,6,95)==4&&grid.reservation(3,5)==95&&grid.reservation(4,6)==95&&grid.reservation(2,5)==-1,"Native waypoint reservation claims exactly its inclusive negative-neighbour2x2 cells with a private tank index");check(grid.reserveTankCells(4,6,2)==0&&grid.reservation(4,6)==95,"A later reservation cannot overwrite any existing first claimant");grid.releaseTankCells(4,6);check(grid.reservation(3,5)==-1&&grid.reservation(4,6)==-1,"Native clear releases all four remembered waypoint cells");check(grid.reserveTankCells(0,0,0)==1&&grid.reserveTankCells(0,1,1)==1&&grid.reservation(0,0)==0&&grid.reservation(0,1)==1,"Axis-edge reservation skips negative neighbours and preserves prior claims");grid.releaseTankCells(-1,1);check(grid.reservation(0,1)==1,"Missing coordinate sentinel suppresses native reservation release");grid.releaseTankCells(0,1);check(grid.reservation(0,0)==-1&&grid.reservation(0,1)==-1,"Recovered reservation release is unconditional even when individual cells came from another first claimant");bool invalid=false;try{grid.reserveTankCells(1,1,96);}catch(const std::exception&){invalid=true;}check(invalid&&grid.reservation(1,1)==-1,"Private waypoint API rejects global actor IDs outside native96 before modifying cells");
 std::cout<<checks<<" original navigation masks, liquid knowledge, reservations and destination admission checks passed\n";
}
