#pragma once
#include "world-actor-ledger.h"
#include "world-native-navigation.h"
//485920/4859f0 remembered coordinates belong to the native private96 tank
//entry. A failed first-claim attempt still remembers its waypoint; release
//clears that rectangle unconditionally. Generations guard portable slot reuse.
struct NativeTankReservations {
 struct Record {WorldActorLedger::Handle actor;int x=-1,z=-1;uint64_t route=0;size_t waypoint=0;};
 WorldActorLedger& actors;NativeNavigationGrid grid;std::array<Record,96> records{};
 NativeTankReservations(WorldActorLedger& ledger,int dimension):actors(ledger),grid(dimension,dimension){
  if(actors.nativeTankRetiring)throw std::runtime_error("Native reservation retirement already bound");
  actors.nativeTankRetiring=[this](auto h){release(h);};
 }
 NativeTankReservations(const NativeTankReservations&)=delete;
 NativeTankReservations& operator=(const NativeTankReservations&)=delete;
 ~NativeTankReservations(){actors.nativeTankRetiring={};}
 const Record* remembered(WorldActorLedger::Handle actor)const{const int index=actors.nativeTankIndex(actor);if(index<0)return nullptr;const auto& row=records[index];return row.actor.slot==actor.slot&&row.actor.generation==actor.generation&&row.x>=0&&row.z>=0?&row:nullptr;}
 bool release(WorldActorLedger::Handle actor){const int index=actors.nativeTankIndex(actor);if(index<0||!remembered(actor))return false;const auto& row=records[index];grid.releaseTankCells(row.x,row.z);records[index]={};return true;}
 int claim(WorldActorLedger::Handle actor,int x,int z,uint64_t route=0,size_t waypoint=0){
  const int index=actors.nativeTankIndex(actor);if(index<0)return -1;if(!grid.contains(x,z))throw std::runtime_error("Invalid native waypoint claim");
  release(actor);const int claimed=grid.reserveTankCells(x,z,index);records[index]={actor,x,z,route,waypoint};return claimed;
 }
 bool follow(WorldActorLedger::Handle actor,uint64_t route,size_t waypoint,int x,int z){
  if(!route||actors.nativeTankIndex(actor)<0)return false;const auto* row=remembered(actor);
  if(row&&row->route==route&&row->waypoint==waypoint&&row->x==x&&row->z==z)return false;
  return claim(actor,x,z,route,waypoint)>=0;
 }
 //Occupancy refresh replaces masks only. Reservations survive all terrain,
 //liquid, scenery and actor rebuilding until their own native lifecycle ends.
 void replaceMasks(const NativeNavigationGrid& occupancy){if(occupancy.width!=grid.width||occupancy.height!=grid.height||occupancy.masks.size()!=grid.masks.size())throw std::runtime_error("Mixed native reservation occupancy");grid.masks=occupancy.masks;}
};
inline void nativeTankReservationOwnerTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger ledger;NativeTankReservations reservations(ledger,127);
 for(int i=0;i<200;i++)ledger.allocate();const auto a=ledger.allocate({},2),b=ledger.allocate({},2);const int first=ledger.nativeTankIndex(a),second=ledger.nativeTankIndex(b);
 check(first==0&&second==1&&reservations.claim(a,10,20)==4&&reservations.grid.reservation(10,20)==0,"Live claims use private tank IDs independently of global actor slots200+");
 check(reservations.claim(b,10,20)==0&&reservations.remembered(b)->x==10,"A fully occupied native rectangle still records the attempted waypoint");
 check(reservations.release(b)&&reservations.grid.reservation(10,20)==-1&&reservations.remembered(a),"Native release clears another tank's cells without rewriting its remembered coordinates");
 check(reservations.follow(a,11,0,10,20)&&reservations.grid.reservation(10,20)==first,"A new route activation claims the waypoint again");
 reservations.claim(b,10,20);reservations.release(b);check(!reservations.follow(a,11,0,10,20)&&reservations.grid.reservation(10,20)==-1,"Repeated actor visits do not repair claims cleared by another native release");
 check(reservations.follow(a,12,0,10,20)&&reservations.follow(a,12,1,11,21)&&reservations.grid.reservation(9,19)==-1&&reservations.grid.reservation(11,21)==first,"Replacement route revisions and advancing waypoints clear their previous rectangle before claiming");
 NativeNavigationGrid occupancy(127,127);occupancy.mask(11,21)=0x55124004;const auto claims=reservations.grid.reservations;reservations.replaceMasks(occupancy);check(reservations.grid.mask(11,21)==0x55124004&&reservations.grid.reservations==claims,"Actual occupancy replacement preserves the independent private reservation grid");
 bool refused=false;try{reservations.claim(a,127,20);}catch(const std::exception&){refused=true;}check(refused&&reservations.grid.reservations==claims&&reservations.remembered(a)->x==11,"Invalid new coordinates refuse before clearing an existing waypoint");
 auto malformed=std::vector<ActorStartupEvent>{{99,{}}};refused=false;try{ledger.initialize(malformed);}catch(const std::exception&){refused=true;}check(refused&&ledger.valid(a)&&reservations.grid.reservations==claims,"Failed startup replay cannot fire callbacks copied into its validation candidate");
 ledger.release(a);check(!reservations.remembered(a)&&reservations.grid.reservation(11,21)==-1,"Native tank retirement clears its remembered cells before private-ID release");const auto replacement=ledger.allocate({},2);check(replacement.slot==a.slot&&!reservations.release(a)&&reservations.claim(replacement,30,40)==4,"A stale global generation cannot release a replacement actor's waypoint");
 check(ledger.nativePathIndex(replacement)==0&&ledger.nativeTankIndex(replacement)==2&&reservations.grid.reservation(30,40)==2,"Waypoint reservations use private tank2 independently of its reused path descriptor0");
 ledger.bindNativeMetadata(replacement,9);check(reservations.grid.reservation(30,40)==-1,"Changing native class releases private reservations through the same retirement boundary");reservations.claim(b,50,60);ledger.reset();check(reservations.grid.reservation(50,60)==-1&&std::all_of(reservations.records.begin(),reservations.records.end(),[](const auto& row){return row.x==-1&&row.z==-1;}),"Scene reset clears every remembered waypoint before invalidating actor generations");
 const auto live=ledger.allocate({},2);reservations.claim(live,70,80);ledger.initialize({});check(!ledger.valid(live)&&reservations.grid.reservation(70,80)==-1&&bool(ledger.nativeTankRetiring),"Successful scene replay clears old claims and retains the live reservation callback");
 std::cout<<checks<<" native private tank reservation ownership and retirement checks passed\n";
}
