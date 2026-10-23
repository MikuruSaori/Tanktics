#pragma once
// Recovered coarse destination admission (43f2c0,4a2030..4a30c0,4a5010).
// This policy is separate from the portable route planner and physical contact.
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
 void scenery(int x,int z,bool occupied){if(occupied)mask(x,z)|=0x4000;else mask(x,z)&=~0x4000u;}
 void clearActors(){for(int z=0;z<height;z++)for(int x=0;x<width;x++)mask(x,z)&=0xffffu;}
 void stampActor(int minimumX,int maximumX,int minimumZ,int maximumZ,uint32_t actorMask){
  if(actorMask&0xffffu)throw std::runtime_error("Native actor mask overlaps terrain");
  for(int z=std::max(0,minimumZ);z<=std::min(height-1,maximumZ);z++)for(int x=std::max(0,minimumX);x<=std::min(width-1,maximumX);x++)mask(x,z)|=actorMask;
 }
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
inline void nativeNavigationTests(const DriveData& drive){
 using P=NativeNavigationPolicy;using A=NativeNavigationGrid::Admission;
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 P policy(drive);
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
 std::cout<<checks<<" original navigation masks, liquid knowledge, reservations and destination admission checks passed\n";
}
