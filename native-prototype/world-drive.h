#pragma once
#include <unordered_map>
#include <memory>
#include "world-native-number.h"
//4b23c0 full native desired-speed arithmetic, with separate4227b0
//float argument spills.4b25d0 load is distinct from capacity/demand/mass.
struct NativeTankDesiredSpeed {
 static int32_t motorLoad(uint8_t variant){if(variant<12){static constexpr int32_t values[]{0xe000,0x183fa,0x1c000};return values[variant%3];}return variant<14?0x15ba5:0;}
 static bool value(uint8_t selector,int32_t speed,int32_t performance,int32_t surface,int32_t motorWeight,int weapons,uint8_t capacity,int32_t& out){if(selector>5)return false;static constexpr int32_t throttle[]{0,0x4000,0x6666,0x8000,0xc000,0x10000};const auto product=[](int32_t a,int32_t b){return nativeFloatCallInteger(static_cast<long double>(a)*b/65536.0L);};const int32_t base=product(throttle[selector],speed),conditioned=product(performance,base),ground=product(conditioned,surface);const int32_t denominator=int32_t(uint32_t(motorWeight)+(uint32_t(weapons)+2u)*65536u),numerator=int32_t(uint32_t(capacity)<<17);const int32_t ratio=nativeFloatCallInteger(static_cast<long double>(numerator)/denominator*65536.0L);const int32_t scale=int32_t(nativeIntegerSquareRoot(uint32_t(ratio))<<8);out=product(scale,ground);return true;}
};
// Original part statistics and steering; bounded navigation/contact adapter.
struct DriveTrack {uint32_t flags;int speed;std::array<int,5> surfaces;};
struct DriveData {std::array<DriveTrack,25> tracks;std::array<uint8_t,14> engines;std::array<uint8_t,80> weapons;};
DriveData decodeDrive(const std::vector<uint8_t>& b){
 if(b.size()!=1114||std::memcmp(b.data(),"TNDV",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=25||le32(b.data()+12)!=14||le32(b.data()+16)!=80)throw std::runtime_error("Invalid driving cache");
 DriveData d{};for(int i=0;i<25;i++){auto p=b.data()+20+i*40;auto& t=d.tracks[i];t.flags=le32(p);t.speed=int32_t(le32(p+4));if(t.flags>3||t.speed<=0||t.speed>65536)throw std::runtime_error("Invalid track speed");for(int j=0;j<5;j++){t.surfaces[j]=int32_t(le32(p+8+j*4));if(t.surfaces[j]<0||t.surfaces[j]>2*65536)throw std::runtime_error("Invalid track surface speed");}}
 std::copy_n(b.data()+1020,14,d.engines.begin());std::copy_n(b.data()+1034,80,d.weapons.begin());return d;
}
DriveData loadDrive(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-drive.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing driving cache; run build-world.ps1");return decodeDrive(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
//41ec20 loads14 complete104-byte ENGINFO records (24:0). Keep unused
//record/tail bytes verbatim; only motor variants0..11 have exhaust dispatch.
struct NativeEngineInfo {
 struct Record {std::array<uint8_t,104> raw{};uint8_t count()const{return raw[96];}uint8_t power()const{return raw[100];}};
 std::array<Record,14> records;
 bool emitter(unsigned variant,unsigned index,std::array<int32_t,6>& out)const{if(variant>=12||index>=4||index>=records[variant].count())return false;std::array<int32_t,6> value{};for(int i=0;i<6;i++)value[i]=int32_t(le32(records[variant].raw.data()+index*24+i*4));out=value;return true;}
};
//441520: integer FILD products spill at each4227b0 call. The X/Z
//intermediates spill again before matrix products; the calculated Y socket
//terms are discarded by the original. Velocity alone shifts right by2.
struct NativeEngineEmission {std::array<int32_t,3> position{},velocity{};};
struct NativeEngineEmitterTransform {
 static int32_t add(int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));}
 static int32_t quarter(int32_t value){return value>=0?value/4:-int32_t((-int64_t(value)+3)/4);}
 static int32_t product(int32_t a,int32_t b){return nativeFloatCallInteger(static_cast<long double>(a)*b/65536.0L);}
 static NativeEngineEmission apply(const std::array<int32_t,6>& socket,const std::array<int32_t,6>& nominal,const std::array<int32_t,12>& matrix){
  const int32_t depth=nominal[4]<0?int32_t(0u-uint32_t(nominal[4])):nominal[4];NativeEngineEmission result;
  for(int group=0;group<2;group++){int32_t x=product(nominal[1],socket[group*3]),z=product(depth,socket[group*3+2]);(void)product(nominal[3],socket[group*3+1]);if(group){x=quarter(x);z=quarter(z);}const float fx=float(x),fz=float(z);auto& out=group?result.velocity:result.position;for(int row=0;row<3;row++){const int32_t alongZ=nativeFloatCallInteger(static_cast<long double>(matrix[row*4+2])*fz/65536.0L),alongX=nativeFloatCallInteger(static_cast<long double>(matrix[row*4])*fx/65536.0L);out[row]=add(alongZ,alongX);if(!group)out[row]=add(out[row],matrix[row*4+3]);}}
  return result;
 }
};
NativeEngineInfo decodeNativeEngineInfo(const std::vector<uint8_t>& bytes){if(bytes.size()!=1472||std::memcmp(bytes.data(),"TNEI",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=14||le32(bytes.data()+12)!=104)throw std::runtime_error("Invalid native engine-info cache");NativeEngineInfo info;for(size_t variant=0;variant<14;variant++){auto& row=info.records[variant];std::copy_n(bytes.data()+16+variant*104,104,row.raw.begin());if(variant<12&&row.count()>4)throw std::runtime_error("Unsupported native engine emitter count");}return info;}
const NativeEngineInfo& sharedNativeEngineInfo(){static const NativeEngineInfo info=[](){std::ifstream stream(std::string(SDL_GetBasePath())+"world-assets/native-engine-info.bin",std::ios::binary);if(!stream)throw std::runtime_error("Missing native engine-info cache; run build-world.ps1");return decodeNativeEngineInfo(std::vector<uint8_t>((std::istreambuf_iterator<char>(stream)),{}));}();return info;}
#include "world-native-navigation.h"
#include "world-tank-groups.h"
struct DriveStats {int tracks=-1,radar=-1,power=0,load=0,weapons=0;int32_t motorWeight=0;double engineWeight=0;bool ready=false,active=false;};
// Native attack goals supply squared 16.16 limits (4b1250). This is a
// portable search adapter; ordinary point destinations retain their old path.
struct DriveGoalRegion {
 bool enabled=false;int minimumSquared=0,maximumSquared=0;
 bool valid()const{return minimumSquared>=0&&maximumSquared>=minimumSquared;}
 bool contains(double dx,double dz)const{
  if(!std::isfinite(dx)||!std::isfinite(dz)||std::abs(dx)>=32768||std::abs(dz)>=32768)return false;
  auto square=[](double v){const float fixed=float(std::nearbyint(v*65536.0));return double(std::nearbyint(fixed*fixed*float(1.0/65536)));};
  const double distance=square(dx)+square(dz);return distance>=minimumSquared&&distance<=maximumSquared;
 }
 double heuristic(double dx,double dz)const{const double distance=std::hypot(dx,dz),inner=std::sqrt(minimumSquared/65536.0),outer=std::sqrt(maximumSquared/65536.0);return std::max(0.0,std::max(inner-distance,distance-outer)-1.0/128);}
};
enum class DrivePathResult {None,Pending,Moving,Reached,Failed};
struct DriveOrder {DriveGoalRegion region;DrivePathResult result=DrivePathResult::None;std::vector<std::array<double,2>> route;size_t next=0;double x=0,z=0,speed=0,arrivalRadius=0;int blocked=0;bool escape=false,reverse=false,waiting=false,nativePath=false;int escapeYaw=0,replans=0;uint64_t blockedScene=0,searchSerial=0,routeVersion=0;int stalled=0;bool commanded=false,actor=false;ContactVector from{},velocity{};std::vector<int> members;};
DriveStats tankComposition(const Components& c,const DriveData& data,int group,int held=-1){
  DriveStats s;if(group<0||group>=int(c.stacks.size())||c.stacks[group].empty())return s;
  for(int id:c.stacks[group]){const auto& p=c.pieces[id];if(!p.active||id==held)return s;if(p.kind==0&&id==c.stacks[group].front())s.tracks=id;if(p.kind==3)s.radar=id;
   if(p.kind==1){s.power+=data.engines.at(p.variant);s.motorWeight=int32_t(uint32_t(s.motorWeight)+uint32_t(NativeTankDesiredSpeed::motorLoad(uint8_t(p.variant))));s.engineWeight=s.motorWeight/65536.0;}
   if(p.kind==2){s.load+=data.weapons.at(p.variant);s.weapons++;}}
  s.ready=s.radar>=0&&s.power>0&&s.power>=s.load;s.active=s.tracks>=0&&s.ready;return s;
 }
DriveStats tankStats(const Components& c,const DriveData& data,int group,int held=-1){auto s=tankComposition(c,data,group,held);s.ready=s.ready&&c.pieces[s.radar].variant==0;s.active=s.active&&s.ready;return s;}
struct TankDrive {
 // A route search observes one immutable scene. Index that scene once instead
 // of rebuilding every collider and tank composition at every material sample.
 struct Query {double x,z;bool room;bool operator==(const Query& q)const{return x==q.x&&z==q.z&&room==q.room;}};
 struct QueryHash {size_t operator()(const Query& q)const{return std::hash<double>{}(q.x)^(std::hash<double>{}(q.z)<<1)^size_t(q.room);}};
 struct PlanningScene {
  int group=-1,n=0,yaw=0,contactObstacle=-1,owner=-1,movementClass=-1;bool groundTracks=true;std::vector<uint8_t> liquidMasks;DriveStats stats;std::array<double,5> speeds{};ContactWorld terrain;ContactVector origin;double rootBottom=0;
  struct Member{ContactBox box;double radius=0,treeRadius=0;};std::vector<Member> members;std::vector<int> ids;
  struct Item{ContactBox box;bool tree=false;ContactVector origin;double top=0;bool dynamic=false;};std::vector<Item> items;std::vector<std::vector<int>> cells;std::vector<int> landUnsafe;
  mutable std::unordered_map<Query,bool,QueryHash> poses,land,dynamicFailures;bool recordDynamicFailures=false;
 };
 const PlanningScene* planning=nullptr;uint64_t nextRouteVersion=0;
 // Collection adapters identify one live approach target per tank; physical contacts remain solid.
 std::function<int(int)> contactObstacle,contactBody;
 //Native global path queries use4a27f0(...,0)/class-D; local collision stays separate.
 std::function<bool(int,const ContactObstacle&)> plannerBlocksObstacle;
 std::function<bool(int,int)> plannerBlocksBody;
 // One user gesture owns one acknowledgement even when member routes finish on different ticks.
 struct OrderAcknowledgement {bool emitted=false,collecting=false;};
 std::shared_ptr<OrderAcknowledgement> selectionAcknowledgement;
 void acknowledgeOrder(int group,const std::shared_ptr<OrderAcknowledgement>& gesture){if(!response||(gesture&&(gesture->emitted||gesture->collecting)))return;if(gesture)gesture->emitted=true;response(group,3);}
 std::function<void(int,bool)> orderAccepted;std::function<bool(int)> orderSuspension;
 //4b3580 observes the original pre-turn heading and applied wrapper pose.
 std::function<void(int,int,int)> steeringEffect;
 TankControlGroups controlGroups;std::function<uint64_t(int)> controlIdentity;
 //Selection notifications borrow the canonical ordered selection; UI and audio remain independent.
 std::function<void(int,bool)> selectionEvent;std::function<void()> groupAssignmentEvent;std::function<void(int,int)> response;std::function<bool(int)> eligible,actorEligible;ContactPhysics& physics;Crane& crane;Components& c;DriveData data;std::vector<DriveOrder> orders;int selected=-1;std::vector<std::array<int,2>> selectionSet;bool enabled=false;std::string status="Assemble tracks, engine and radar to activate a tank";
 TankDrive(ContactPhysics& p,Crane& k,DriveData d):physics(p),crane(k),c(p.c),data(std::move(d)),orders(c.pieces.size()){controlGroups.resolve=[this](int group){TankControlGroups::Identity out;if(group<0||group>=int(c.stacks.size())||c.stacks[group].size()<2)return out;const auto stats=tankComposition(c,data,group);if(stats.radar<0||!c.pieces[stats.radar].active)return out;out.actor=controlIdentity?controlIdentity(group):uint64_t(c.stacks[group].front())+1;out.radar=stats.radar;out.owner=c.pieces[stats.radar].variant;out.radarEpoch=c.pieces[stats.radar].radarGroupEpoch;return out;};}
 bool groupAction(TankGroupInput input){if(input.action==TankGroupInput::None||!enabled||!controls())return false;pruneSelection();const auto members=selectedGroups();if(input.action==TankGroupInput::Assign){const int focus=selected;if(!controlGroups.addToGroup(input.group,members))return false;if(!members.empty()){if(groupAssignmentEvent)groupAssignmentEvent();if(response)response(members.back(),4);}if(!groupAction({TankGroupInput::Recall,input.group}))return false;if(std::find_if(selectionSet.begin(),selectionSet.end(),[&](const auto& member){return member[0]==focus;})!=selectionSet.end())selected=focus;status="Tank group assigned and selected";return true;}if(input.action==TankGroupInput::Ungroup){controlGroups.ungroup(members);if(selectionEvent)for(int group:members)selectionEvent(group,false);selectionSet.clear();selected=-1;status="Tanks removed from groups";return true;}if(input.group<0||input.group>=6)return false;const auto recalled=controlGroups.recall(input.group);if(selectionEvent)for(int group:members)selectionEvent(group,false);selectionSet.clear();selected=-1;for(int group:recalled){const auto stats=physicalStats(group);selectionSet.push_back({group,stats.radar});selected=group;if(selectionEvent)selectionEvent(group,true);}status=recalled.empty()?"Tank group is empty":"Tank group selected";return true;}
 int selectionStyle(int group,int rank=0)const{return TankControlGroups::markerStyle(rank,controlGroups.group(group));}
 int contactGoal(int group)const{const int id=contactObstacle?contactObstacle(group):-1;return id>=0&&id<int(physics.world.obstacles.size())&&id<int(physics.obstacleAlive.size())&&physics.obstacleAlive[id]&&(id>=int(physics.protectedObstacles.size())||!physics.protectedObstacles[id])?id:-1;}
 int contactBodyGoal(int group)const{const int id=contactBody?contactBody(group):-1;return id>=0&&id<int(c.pieces.size())&&physics.collidable(id)?id:-1;}
 bool approachTarget(int group,const ContactObstacle* obstacle)const{const int id=contactGoal(group);return id>=0&&obstacle==&physics.world.obstacles[id];}
 DriveStats physicalStats(int group)const{return planning&&planning->group==group?planning->stats:tankComposition(c,data,group,crane.held);}
 DriveStats stats(int group)const{auto s=physicalStats(group);s.ready=s.ready&&(eligible?eligible(group):c.pieces[s.radar].variant==0);s.active=s.active&&s.ready;return s;}
 DriveStats actorStats(int group)const{auto s=physicalStats(group);s.ready=s.ready&&(actorEligible?actorEligible(group):eligible?eligible(group):c.pieces[s.radar].variant==0);s.active=s.active&&s.ready;return s;}
 DriveStats orderStats(int group)const{return group>=0&&group<int(orders.size())&&orders[group].actor?actorStats(group):stats(group);}
 //4b1760/4b3100: temporary command-bit2 recovery suspends work, not its path.
 bool orderSuspended(int group)const{return orderSuspension&&orderSuspension(group)&&physicalStats(group).active;}
 void reset(){if(selectionEvent)for(int group:selectedGroups())selectionEvent(group,false);controlGroups.reset();searches.clear();orders.assign(c.stacks.size(),{});selected=-1;selectionSet.clear();physics.driven.assign(c.stacks.size(),0);physics.driveVelocity.assign(c.stacks.size(),{});status="Assemble tracks, engine and radar to activate a tank";}
 void revalidate(){pruneSelection();for(size_t group=0;group<orders.size();group++){if(orderSuspended(int(group))){orders[group].members=c.stacks[group];continue;}const bool ready=orderStats(int(group)).active;if(!ready){orders[group]={};physics.driven[group]=0;physics.driveVelocity[group]={};if(!selectionMember(int(group))&&selected==int(group)){selected=-1;if(selectionEvent)selectionEvent(int(group),false);}}else orders[group].members=c.stacks[group];}}
 bool controls()const{return !crane.tutorial||crane.training.control;}
 bool select(int id){if(!enabled||!controls()||id<0||id>=int(c.pieces.size())||!c.pieces[id].active)return false;int g=c.pieces[id].group;if(!stats(g).ready){status="This assembly needs engine power and radar";return false;}const bool changed=selected!=g;if(selectionEvent)for(int old:selectedGroups())selectionEvent(old,false);selected=g;selectionSet={{{g,stats(g).radar}}};if(selectionEvent)selectionEvent(g,true);if(changed&&response)response(g,0);status=stats(selected).active?"Tank selected - left-click terrain to move":"Turret selected - choose an attack target";return true;}
 // One UI region becomes the existing ordered selection, with the same native
 // radar identity, marker publication and response ownership as group recall.
 bool selectRegion(const std::vector<int>& groups){if(!enabled||!controls())return false;std::vector<std::array<int,2>> next;for(int group:groups){if(group<0||group>=int(c.stacks.size()))continue;const auto member=stats(group);if(!member.ready||!selectionMember(group)||std::any_of(next.begin(),next.end(),[&](const auto& e){return e[0]==group;}))continue;next.push_back({group,member.radar});}if(next.empty())return false;if(selectionEvent)for(int group:selectedGroups())selectionEvent(group,false);selectionSet=std::move(next);selected=selectionSet.empty()?-1:selectionSet.back()[0];if(selectionEvent)for(const auto& e:selectionSet)selectionEvent(e[0],true);if(selected>=0&&response)response(selected,0);status=selected>=0?"Tank group selected":"No friendly tanks in selection";return selected>=0;}
 //41a3c0/41a560 keep ordered membership; radar identity prevents stale group reuse.
 bool selectionMember(int group)const{const auto identity=controlGroups.resolve(group);return identity.actor&&identity.radar>=0&&identity.owner==controlGroups.localOwner;}
 std::vector<int> selectedGroups()const{std::vector<int> out;for(const auto& entry:selectionSet)if(selectionMember(entry[0])&&physicalStats(entry[0]).radar==entry[1])out.push_back(entry[0]);if(selectionSet.empty()&&selected>=0&&selectionMember(selected))out.push_back(selected);return out;}
 void pruneSelection(){controlGroups.prune();if(selectionSet.empty())return;selectionSet.erase(std::remove_if(selectionSet.begin(),selectionSet.end(),[&](const auto& e){const auto s=physicalStats(e[0]);const bool removed=!selectionMember(e[0])||s.radar!=e[1];if(removed&&selectionEvent)selectionEvent(e[0],false);return removed;}),selectionSet.end());if(std::none_of(selectionSet.begin(),selectionSet.end(),[&](const auto& e){return e[0]==selected;}))selected=selectionSet.empty()?-1:selectionSet.back()[0];}
 bool selectClick(int id,bool shift){if(!enabled||!controls()||id<0||id>=int(c.pieces.size())||!c.pieces[id].active)return false;const int group=c.pieces[id].group;const auto s=stats(group);if(!s.ready)return false;pruneSelection();const bool member=std::any_of(selectionSet.begin(),selectionSet.end(),[&](const auto& e){return e[0]==group;})||(selectionSet.empty()&&selected==group);if(!shift){if(selectionEvent)for(int old:selectedGroups())if(old!=group)selectionEvent(old,false);selectionSet.clear();}else if(selectionSet.empty()&&selected>=0&&stats(selected).ready)selectionSet.push_back({selected,stats(selected).radar});if(member){selectionSet.erase(std::remove_if(selectionSet.begin(),selectionSet.end(),[&](const auto& e){return e[0]==group;}),selectionSet.end());selected=selectionSet.empty()?-1:selectionSet.back()[0];if(selectionEvent)selectionEvent(group,false);if(response)response(group,9);status="Tank deselected";}else{selectionSet.push_back({group,s.radar});selected=group;if(selectionEvent)selectionEvent(group,true);if(response)response(group,0);status=stats(selected).active?"Tank selected - left-click terrain to move":"Turret selected - choose an attack target";}return true;}
 static double selectionRadius(size_t count){return count==1?0:double(362*(count<10?1024:count<26?1536:2048))/65536;}
 //43f0b0: complete read-only admission first, then radius and packet dispatch.
 //The first selected actor remains the response anchor even if it cannot move.
 bool commandSelection(const std::function<bool(int,double)>& command,bool admissionResponse=false,const std::function<bool(int)>& admit={}){pruneSelection();const auto groups=selectedGroups();std::vector<int> admitted;for(int group:groups)if(stats(group).active&&(!admit||admit(group)))admitted.push_back(group);const int focus=selected;auto gesture=std::make_shared<OrderAcknowledgement>();gesture->collecting=admissionResponse;struct Scope{TankDrive& drive;int focus;std::shared_ptr<OrderAcknowledgement> previous,gesture;~Scope(){gesture->collecting=false;drive.selected=focus;drive.selectionAcknowledgement=std::move(previous);}} scope{*this,focus,selectionAcknowledgement,gesture};selectionAcknowledgement=gesture;const double radius=selectionRadius(admitted.size());bool applied=false;for(int group:admitted){selected=group;applied=command(group,radius)||applied;}if(admissionResponse&&applied&&!groups.empty()){gesture->collecting=false;acknowledgeOrder(groups.front(),gesture);gesture->emitted=true;}return applied;}
 bool inArrivalArea(int group,double x,double z,double radius,DriveGoalRegion region={})const{if(group<0||group>=int(c.stacks.size())||c.stacks[group].empty())return false;const auto p=physics.position(c.stacks[group].front());return region.enabled?region.valid()&&region.contains(p.x-x,p.z-z)&&freeAt(group,p.x,p.z):radius>0&&std::hypot(p.x-x,p.z-z)<=radius;}
 // A rejected replacement may leave an older physical route running; its
 // eventual arrival must not overwrite the latest request failure.
 void arrived(int group,double x,double z,double radius,DriveGoalRegion region={}){searches.erase(group);auto& o=orders[group];const bool actor=o.actor;const auto result=o.result==DrivePathResult::Failed?DrivePathResult::Failed:DrivePathResult::Reached;o={};o.actor=actor;o.result=result;o.x=x;o.z=z;o.arrivalRadius=radius;o.region=region;status="Destination area reached";}
 // Source4b23c0 full throttle. Readiness and geometry belong to the existing host.
 double compositionSpeed(const DriveStats& stats,int material)const{if(!stats.active||material<0||material>=5)return 0;const auto& part=c.pieces[stats.tracks];const auto& track=data.tracks.at(part.variant);int32_t value=0;if(!NativeTankDesiredSpeed::value(5,track.speed,part.performance,track.surfaces[material],stats.motorWeight,stats.weapons,uint8_t(stats.power),value))throw std::runtime_error("Unresolved native full-throttle speed");return value/65536.0;}
 double maxSpeed(int group,double x,double z)const{
  int material=terrain(group).material(x,z);if(material<0||material>=5)return 0;if(planning&&planning->group==group)return planning->speeds[material];const auto s=orderStats(group);if(!s.active)return 0;
  // 4b23c0 at full throttle; 4b2570/25d0 count weapon and engine load.
  return compositionSpeed(s,material);
 }
 struct Steering {int target=0,yaw=0,error=0,turn=0;bool original=false;};
 Steering waypointSteering(int yaw,ContactVector origin,const std::array<double,2>& point,bool escaping=false,int escapeYaw=0)const{
  Steering out;out.target=escaping?escapeYaw:int(std::lround(std::atan2(point[0]-origin.x,point[1]-origin.z)*2048/3.14159265358979323846))&4095;
  const std::array<int32_t,3> own{{int32_t(std::trunc(origin.x*65536)),0,int32_t(std::trunc(origin.z*65536))}},target{{int32_t(std::trunc(point[0]*65536)),0,int32_t(std::trunc(point[1]*65536))}};const int32_t distance=NativeTankSteering::distance(own,target);
  //Source4b2320 advances at half a unit. The portable planner retains its
  //existing closer corner approach/backout until original routing is connected.
  if(!escaping&&distance>0x8000){int16_t direction;if(!c.meshes||!NativeTankSteering::heading(target,own,distance,*c.meshes,direction))throw std::runtime_error("Unresolved original tank waypoint heading");out.target=direction;out.yaw=NativeTankSteering::turn(uint16_t(yaw),uint16_t(direction)).yaw&4095;out.turn=((out.yaw-yaw+6144)&4095)-2048;out.original=true;}else{out.turn=std::clamp(((out.target-yaw+6144)&4095)-2048,-341,341);out.yaw=(yaw+out.turn)&4095;}out.error=((out.target-yaw+6144)&4095)-2048;return out;
 }
 static double coordinate(double v){const double base=std::floor(v);return base+ContactPhysics::quant(v-base);}
 int heading(int group)const{const auto& p=c.pieces[c.stacks[group].front()];return (p.yaw+p.turn*256+p.spinYaw)&4095;}
 const ContactWorld& terrain(int group)const{return planning&&planning->group==group?planning->terrain:physics.world;}
 static bool knownLiquid(const std::vector<uint8_t>& masks,int region,int owner){return region>=0&&region<int(masks.size())&&owner>=0&&owner<4&&(masks[region]&(1u<<owner));}
 bool quicksandPassable(int group,double x,double z)const{if(planning&&planning->group==group)return !planning->groundTracks||!knownLiquid(planning->liquidMasks,planning->terrain.liquidRegion(x,z),planning->owner);const auto stats=orderStats(group);if(stats.tracks<0||stats.radar<0)return false;return !(data.tracks[c.pieces[stats.tracks].variant].flags&1)||!physics.liquidKnowledge.known(physics.world.liquidRegion(x,z),c.pieces[stats.radar].variant);}
 bool landAt(int group,double x,double z)const{
  if(x<1||z<1||x>=c.dimension-2||z>=c.dimension-2||maxSpeed(group,x,z)<=0)return false;
  const auto& world=terrain(group);const auto& cell=world.cells.at(world.cell(x,z));
  if(cell.type==7||!cell.water)return true;if(cell.type==6)return quicksandPassable(group,x,z);
  //4a2030 blocks the entire liquid-tagged navigation cell, including its dry bank.
  // Native movement classes distinguish boats/hovercraft and hazard types.
  // Use the same liquid-cell exclusion as native coarse destination admission.
  const auto stats=orderStats(group);const int movement=planning&&planning->group==group?planning->movementClass:stats.tracks<0?-1:NativeNavigationPolicy::movementClass(c.pieces[stats.tracks].variant);
  return movement>=0&&cell.type>=0&&cell.type<7&&NativeNavigationPolicy::liquids[movement][cell.type]==1;
 }
 // A summed-area table proves entire dry rectangles passable. Uncertain cells
 // (including partially submerged terrain) retain the exact material sampler.
 bool provenLand(int group,double ax,double az,double bx,double bz,bool room)const{
  if(!planning||planning->group!=group||planning->landUnsafe.empty()||!std::isfinite(ax)||!std::isfinite(az)||!std::isfinite(bx)||!std::isfinite(bz))return false;
  const double margin=(room?1.0/32:0)+1.0/65536;
  const double lowX=std::min(ax,bx)-margin,lowZ=std::min(az,bz)-margin,highX=std::max(ax,bx)+margin,highZ=std::max(az,bz)+margin;
  if(!std::isfinite(lowX)||!std::isfinite(lowZ)||!std::isfinite(highX)||!std::isfinite(highZ)||lowX<1||lowZ<1||highX>=c.dimension-2||highZ>=c.dimension-2)return false;
  const int x0=int(std::floor(lowX)),z0=int(std::floor(lowZ)),x1=int(std::floor(highX))+1,z1=int(std::floor(highZ))+1,stride=planning->n+1;const auto& sum=planning->landUnsafe;
  return sum[x1*stride+z1]-sum[x0*stride+z1]-sum[x1*stride+z0]+sum[x0*stride+z0]==0;
 }
 bool landRoomAt(int group,double x,double z)const{
  if(provenLand(group,x,z,x,z,true))return true;
  if(!planning||planning->group!=group)return landRoomUncached(group,x,z);const Query key{x,z,true};const auto it=planning->land.find(key);if(it!=planning->land.end())return it->second;const bool result=landRoomUncached(group,x,z);if(planning->land.size()<262144)planning->land.emplace(key,result);return result;
 }
 bool landRoomUncached(int group,double x,double z)const{
  // A one-material-sample guard keeps ideal route corners away from terrain
  // boundaries that discrete heading and fixed-point propulsion cannot follow.
  for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++)if(!landAt(group,x+dx/32.0,z+dz/32.0))return false;return true;
 }
 // Visit every crossed 1/32 terrain-material square, including arbitrarily
 // short corner intervals. Geometry sampling must not skip forbidden sectors.
 bool landSegment(int group,double ax,double az,double bx,double bz,bool room=false)const{
  if(provenLand(group,ax,az,bx,bz,room))return true;
  auto clear=[&](double x,double z){return room?landRoomAt(group,x,z):landAt(group,x,z);};
  if(!clear(ax,az)||!clear(bx,bz)||!clear(coordinate(bx),coordinate(bz)))return false;
  const double dx=bx-ax,dz=bz-az;std::vector<double> cuts{0,1};
  auto boundaries=[&](double a,double b){if(a==b)return;for(int i=int(std::floor(std::min(a,b)*32))+1;i<=int(std::floor(std::max(a,b)*32));i++){const double t=(i/32.0-a)/(b-a);if(t>0&&t<1)cuts.push_back(t);}};
  boundaries(ax,bx);boundaries(az,bz);std::sort(cuts.begin(),cuts.end());
  for(size_t i=1;i<cuts.size();i++){const double t=(cuts[i-1]+cuts[i])*.5,edge=cuts[i];if(!clear(ax+dx*t,az+dz*t)||!clear(ax+dx*edge,az+dz*edge)||!clear(coordinate(ax+dx*edge),coordinate(az+dz*edge)))return false;}
  return true;
 }
 bool clearAt(int group,double x,double z,bool room)const{
  if(!planning||planning->group!=group)return clearAtUncached(group,x,z,room);const Query key{x,z,room};const auto it=planning->poses.find(key);if(it!=planning->poses.end())return it->second;const bool result=clearAtUncached(group,x,z,room);if(planning->poses.size()<262144)planning->poses.emplace(key,result);return result;
 }
 bool clearAtUncached(int group,double x,double z,bool room)const{
  if(!(room?landRoomAt(group,x,z):landAt(group,x,z)))return false;
  if(planning&&planning->group==group){
   const auto origin=planning->origin;const ContactVector delta{x-origin.x,planning->terrain.height(x,z)/65536.0-planning->rootBottom-origin.y,z-origin.z};
   const int xx=int(std::floor(x)),zz=int(std::floor(z));if(xx<0||zz<0||xx>=planning->n||zz>=planning->n)return false;
   const auto& candidates=planning->cells[xx*planning->n+zz];
   auto blocked=[&](bool dynamic){if(dynamic&&planning->recordDynamicFailures)planning->dynamicFailures.emplace(Query{x,z,room},true);return false;};
   for(const auto& member:planning->members){auto body=member.box;body.center=body.center+delta;const double radius=member.radius;
    for(int index:candidates){const auto& item=planning->items[index];const auto& other=item.box;if(item.tree){if(body.center.y-body.half.y>=item.top)continue;if(room){if(std::hypot(x-item.origin.x,z-item.origin.z)<1+std::hypot(body.center.x-x,body.center.z-z)+.14)return false;}else{const double dx=body.center.x-item.origin.x,dz=body.center.z-item.origin.z;if(dx*dx+dz*dz<member.treeRadius*member.treeRadius&&std::abs(dx)<body.half.x+1&&std::abs(dz)<body.half.z+1)return false;}continue;}
     if(!room){if(contactOverlap(body,other))return blocked(item.dynamic);continue;}if(std::abs(body.center.y-other.center.y)>=body.half.y+other.half.y)continue;const auto d=ContactVector{x,body.center.y,z}-other.center;const double dx=std::max(0.0,std::abs(d.dot(other.axisX))-other.half.x),dz=std::max(0.0,std::abs(d.dot(other.axisZ))-other.half.z);if(dx*dx+dz*dz<radius*radius)return blocked(item.dynamic);
    }
   }return true;
  }
  const int root=c.stacks[group].front();const auto origin=physics.position(root);const double h=physics.world.height(x,z)/65536.0;const ContactVector delta{x-origin.x,h-physics.world.parts[root].bounds[2]/65536.0-origin.y,z-origin.z};if(!room&&physics.treeContact(group,delta))return false;
  const auto obstacles=physics.collisionObstacles(group);
  for(int id:c.stacks[group]){const auto body=physics.box(id,delta);const double radius=std::hypot(std::max(std::abs(physics.world.parts[id].bounds[0]),std::abs(physics.world.parts[id].bounds[1])),std::max(std::abs(physics.world.parts[id].bounds[4]),std::abs(physics.world.parts[id].bounds[5])))/65536.0+std::hypot(physics.position(id).x-origin.x,physics.position(id).z-origin.z)+.14;
   auto overlaps=[&](const ContactBox& other){if(!room)return contactOverlap(body,other);if(std::abs(body.center.y-other.center.y)>=body.half.y+other.half.y)return false;const auto d=ContactVector{x,body.center.y,z}-other.center;const double dx=std::max(0.0,std::abs(d.dot(other.axisX))-other.half.x),dz=std::max(0.0,std::abs(d.dot(other.axisZ))-other.half.z);return dx*dx+dz*dz<radius*radius;};
   if(room){const double centerOffset=std::hypot(body.center.x-x,body.center.z-z),treeRadius=1+centerOffset+.14;for(size_t i=0;i<physics.world.obstacles.size();i++){const auto& o=physics.world.obstacles[i];if(o.kind==4&&physics.obstacleAlive[i]&&body.center.y-body.half.y<(o.position[1]+o.bounds[3])/65536.0&&std::hypot(x-o.position[0]/65536.0,z-o.position[2]/65536.0)<treeRadius)return false;}}
   for(const auto* obstacle:obstacles)if(!approachTarget(group,obstacle)&&overlaps(physics.box(*obstacle)))return false;
   for(size_t other=0;other<c.stacks.size();other++){if(int(other)==group)continue;for(int b:c.stacks[other])if(c.pieces[b].active&&physics.collidable(b)&&b!=crane.held&&b!=contactBodyGoal(group)&&overlaps(physics.box(b)))return false;}
  }return true;
 }
 bool freeAt(int group,double x,double z)const{return clearAt(group,x,z,false);}
 bool segment(int group,double ax,double az,double bx,double bz,bool room=false)const{
  if(!landSegment(group,ax,az,bx,bz,room))return false;const int n=std::max(1,int(std::ceil(std::hypot(bx-ax,bz-az)*4)));
  for(int i=0;i<=n;i++)if(!clearAt(group,ax+(bx-ax)*i/n,az+(bz-az)*i/n,room))return false;
  return clearAt(group,coordinate(bx),coordinate(bz),room);
 }
 // Native coarse D admission may omit a factory or loose resource which
 // still blocks local physical movement. A blocked route must detour using
 // those live colliders rather than rebuilding the same coarse-only route.
 PlanningScene planningScene(int group,bool localClearance=false)const{
  PlanningScene out;out.group=group;out.contactObstacle=contactGoal(group);out.n=c.dimension;out.stats=orderStats(group);out.movementClass=out.stats.tracks<0?-1:NativeNavigationPolicy::movementClass(c.pieces[out.stats.tracks].variant);out.owner=out.stats.radar>=0?c.pieces[out.stats.radar].variant:-1;out.groundTracks=out.stats.tracks<0||(data.tracks[c.pieces[out.stats.tracks].variant].flags&1);out.liquidMasks=physics.liquidKnowledge.masks;if(out.stats.active)for(size_t material=0;material<out.speeds.size();material++)out.speeds[material]=compositionSpeed(out.stats,int(material));out.cells.resize(out.n*out.n);const auto origin=physics.position(c.stacks[group].front());double reach=2;
  out.origin=origin;out.yaw=heading(group);out.ids=c.stacks[group];out.rootBottom=physics.world.parts[c.stacks[group].front()].bounds[2]/65536.0;out.terrain.dimension=out.n;out.terrain.cells=physics.world.cells;out.terrain.samples=physics.world.samples;out.terrain.liquidRegions=physics.world.liquidRegions;out.terrain.liquidRegionCount=physics.world.liquidRegionCount;
  for(int id:c.stacks[group]){const auto b=physics.box(id);const auto& bounds=physics.world.parts[id].bounds;const double radius=std::hypot(std::max(std::abs(bounds[0]),std::abs(bounds[1])),std::max(std::abs(bounds[4]),std::abs(bounds[5])))/65536.0+std::hypot(physics.position(id).x-origin.x,physics.position(id).z-origin.z)+.14,treeRadius=physics.owned(group)?1.0:std::sqrt(b.half.dot(b.half))+.5;out.members.push_back({b,radius,treeRadius});reach=std::max(reach,std::hypot(b.center.x-origin.x,b.center.z-origin.z)+std::max(std::hypot(b.half.x,b.half.z)+2,treeRadius));}
  auto add=[&](PlanningScene::Item item){const int index=int(out.items.size());out.items.push_back(item);const auto center=item.tree?item.origin:item.box.center;const double radius=reach+std::hypot(item.box.half.x,item.box.half.z);const int lowX=std::max(0,int(std::floor(center.x-radius))),highX=std::min(out.n-1,int(std::floor(center.x+radius))),lowZ=std::max(0,int(std::floor(center.z-radius))),highZ=std::min(out.n-1,int(std::floor(center.z+radius)));for(int xx=lowX;xx<=highX;xx++)for(int zz=lowZ;zz<=highZ;zz++)out.cells[xx*out.n+zz].push_back(index);};
  // Local recovery observes the current turning envelope plus one propulsion step.
  // D-nonblocking objects elsewhere must not become global C-style barriers.
  const double step=out.stats.active?std::max(0.0,maxSpeed(group,origin.x,origin.z)):0;
  auto localBlocker=[&](const ContactBox& other){for(const auto& member:out.members){if(std::abs(member.box.center.y-other.center.y)>=member.box.half.y+other.half.y)continue;const auto delta=ContactVector{origin.x,member.box.center.y,origin.z}-other.center;const double dx=std::max(0.0,std::abs(delta.dot(other.axisX))-other.half.x),dz=std::max(0.0,std::abs(delta.dot(other.axisZ))-other.half.z),radius=member.radius+step;if(dx*dx+dz*dz<radius*radius)return true;}return false;};
  for(const auto* obstacle:physics.collisionObstacles(group))if((out.contactObstacle<0||obstacle!=&physics.world.obstacles[out.contactObstacle])&&((localClearance&&localBlocker(physics.box(*obstacle)))||!plannerBlocksObstacle||plannerBlocksObstacle(group,*obstacle)))add({physics.box(*obstacle),false,{},0});
  for(size_t other=0;other<c.stacks.size();other++)if(int(other)!=group)for(int id:c.stacks[other])if(physics.collidable(id)&&id!=crane.held&&id!=contactBodyGoal(group)&&((localClearance&&localBlocker(physics.box(id)))||!plannerBlocksBody||plannerBlocksBody(group,id)))add({physics.box(id),false,{},0,true});
  for(size_t i=0;i<physics.world.obstacles.size();i++){const auto& o=physics.world.obstacles[i];if(o.kind==4&&physics.obstacleAlive[i])add({physics.box(o),true,{o.position[0]/65536.0,o.position[1]/65536.0,o.position[2]/65536.0},(o.position[1]+o.bounds[3])/65536.0});}
  const int stride=out.n+1;out.landUnsafe.assign(stride*stride,0);
  for(int x=0;x<out.n;x++)for(int z=0;z<out.n;z++){const auto& cell=physics.world.cells.at(x*out.n+z);bool safe=cell.type==6&&cell.water?(!out.groundTracks||!knownLiquid(out.liquidMasks,out.terrain.liquidRegion(x,z),out.owner)):cell.type==7||!cell.water;for(int material:cell.material)safe=safe&&material>=0&&material<int(out.speeds.size())&&out.speeds[material]>0;out.landUnsafe[(x+1)*stride+z+1]=int(!safe)+out.landUnsafe[x*stride+z+1]+out.landUnsafe[(x+1)*stride+z]-out.landUnsafe[x*stride+z];}
  return out;
 }
 // Resumable equivalent of the retained synchronous search. A work unit is
 // one bounded search transition; callers also impose a soft elapsed-time cap.
 struct Search {
  enum Phase{Validate,Start,Escape,Direct,Seed,Expand,Trace,Smooth,Ready,Failed};Phase phase=Validate;
  PlanningScene scene;DriveGoalRegion region;double x,z,sx,sz,directX,directZ;bool escape=false,reverse=false;int escapeStep=1,escapeSign=1,seedX=0,seedZ=0,seedMinZ=0,seedMaxX=0,seedMaxZ=0,goal=-1,trace=-1;
  std::vector<double> cost;std::vector<int> parent;std::vector<int8_t> clear;using Node=std::pair<double,int>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>> queue;
  std::vector<std::array<double,2>> route,smooth;size_t smoothI=0,smoothJ=0;double smoothX=0,smoothZ=0;size_t work=0;
  Search(PlanningScene snapshot,double targetX,double targetZ,DriveGoalRegion goalRegion={}):scene(std::move(snapshot)),region(goalRegion),x(targetX),z(targetZ),sx(scene.origin.x),sz(scene.origin.z),directX(x),directZ(z){scene.poses.clear();scene.dynamicFailures.clear();scene.recordDynamicFailures=true;}
  double heuristic(double xx,double zz)const{return region.enabled?region.heuristic(x-xx,z-zz):std::hypot(x-xx,z-zz);}
  void directGoal(){if(!region.enabled)return;const double dx=sx-x,dz=sz-z,distance=std::hypot(dx,dz);const double inner=std::sqrt(region.minimumSquared/65536.0),outer=std::sqrt(region.maximumSquared/65536.0),margin=std::min(1.0/64,(outer-inner)/2),radius=distance<inner?inner+margin:outer-margin;directX=x+(distance?dx/distance:1)*radius;directZ=z+(distance?dz/distance:0)*radius;}
  bool pending()const{return phase!=Ready&&phase!=Failed;}
  bool open(TankDrive& d,int xx,int zz){const int n=scene.n;if(xx<1||zz<1||xx>=n-2||zz>=n-2)return false;const int id=xx*n+zz;if(clear[id]<0)clear[id]=d.clearAt(scene.group,xx,zz,true);return clear[id]!=0;}
  void finish(){if(escape)route.insert(route.begin(),{sx,sz});phase=Ready;}
  void advance(TankDrive& d,size_t units,double milliseconds=0){
   struct Scope{const PlanningScene*& slot;const PlanningScene* old;~Scope(){slot=old;}} scope{d.planning,d.planning};d.planning=&scene;const auto begin=SDL_GetPerformanceCounter();const auto ticks=milliseconds>0?Uint64(milliseconds*SDL_GetPerformanceFrequency()/1000):0;
   for(size_t unit=0;unit<units&&pending();unit++){if(unit&&ticks&&SDL_GetPerformanceCounter()-begin>=ticks)break;work++;const int group=scene.group,n=scene.n;
    if(phase==Validate){if(!std::isfinite(x)||!std::isfinite(z)||(region.enabled?(!region.valid()||x<0||z<0||x>=n||z>=n):(!d.freeAt(group,x,z)||!d.landAt(group,coordinate(x),coordinate(z))))){phase=Failed;continue;}phase=Start;continue;}
    if(phase==Start){if(region.enabled&&region.contains(sx-x,sz-z)&&d.freeAt(group,sx,sz)){finish();continue;}directGoal();const int bearing=int(std::lround(std::atan2(directX-sx,directZ-sz)*2048/3.14159265358979323846))&4095;const bool straight=std::abs(((bearing-scene.yaw+6144)&4095)-2048)<=1&&(!region.enabled||region.contains(directX-x,directZ-z))&&d.segment(group,sx,sz,directX,directZ);if(straight){route.push_back({directX,directZ});finish();continue;}if(!region.enabled&&!d.clearAt(group,x,z,true)){phase=Failed;continue;}if(d.clearAt(group,sx,sz,true)){phase=Direct;continue;}if(!d.freeAt(group,sx,sz)){phase=Failed;continue;}phase=Escape;continue;}
    if(phase==Escape){const double angle=scene.yaw*3.14159265358979323846/2048;const double xx=coordinate(scene.origin.x+std::sin(angle)*escapeStep*.125*escapeSign),zz=coordinate(scene.origin.z+std::cos(angle)*escapeStep*.125*escapeSign);if(d.clearAt(group,xx,zz,true)&&d.segment(group,scene.origin.x,scene.origin.z,xx,zz)){sx=xx;sz=zz;reverse=escapeSign<0;escape=true;phase=Direct;continue;}if(escapeSign==1)escapeSign=-1;else{escapeSign=1;if(++escapeStep>64)phase=Failed;}continue;}
    if(phase==Direct){directGoal();if((!region.enabled||region.contains(directX-x,directZ-z))&&d.segment(group,sx,sz,directX,directZ,true)){route.push_back({directX,directZ});finish();continue;}cost.assign(n*n,1e20);parent.assign(n*n,-2);clear.assign(n*n,-1);seedX=int(std::floor(sx))-1;seedZ=seedMinZ=int(std::floor(sz))-1;seedMaxX=int(std::ceil(sx))+1;seedMaxZ=int(std::ceil(sz))+1;phase=Seed;continue;}
    if(phase==Seed){const int xx=seedX,zz=seedZ;if(open(d,xx,zz)&&d.segment(group,sx,sz,xx,zz,true)){const int at=xx*n+zz;cost[at]=std::hypot(xx-sx,zz-sz);parent[at]=-1;queue.push({cost[at]+heuristic(xx,zz),at});}if(++seedZ>seedMaxZ){seedZ=seedMinZ;if(++seedX>seedMaxX)phase=Expand;}continue;}
    if(phase==Expand){if(queue.empty()){phase=Failed;continue;}const auto entry=queue.top();queue.pop();const int at=entry.second,ax=at/n,az=at%n;if(entry.first>cost[at]+heuristic(ax,az)+.0001)continue;
     if(region.enabled?region.contains(ax-x,az-z):(std::abs(ax-x)<=1.5&&std::abs(az-z)<=1.5&&d.segment(group,ax,az,x,z,true))){goal=trace=at;phase=Trace;continue;}
     for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){if((!dx&&!dz)||!open(d,ax+dx,az+dz)||(dx&&dz&&(!open(d,ax+dx,az)||!open(d,ax,az+dz))))continue;const int next=(ax+dx)*n+az+dz;const double trial=cost[at]+std::hypot(dx,dz);if(trial>=cost[next]||!d.segment(group,ax,az,ax+dx,az+dz,true))continue;cost[next]=trial;parent[next]=at;queue.push({trial+heuristic(ax+dx,az+dz),next});}continue;}
    if(phase==Trace){if(trace>=0){route.push_back({double(trace/n),double(trace%n)});trace=parent[trace];continue;}std::reverse(route.begin(),route.end());if(!region.enabled)route.push_back({x,z});smoothX=sx;smoothZ=sz;smoothI=0;smoothJ=route.size()-1;phase=Smooth;continue;}
    if(phase==Smooth){if(smoothJ>smoothI&&!d.segment(group,smoothX,smoothZ,route[smoothJ][0],route[smoothJ][1],true)){smoothJ--;continue;}smooth.push_back(route[smoothJ]);smoothX=route[smoothJ][0];smoothZ=route[smoothJ][1];smoothI=smoothJ+1;if(smoothI==route.size()){route=std::move(smooth);finish();continue;}smoothJ=route.size()-1;}
   }
  }
  bool apply(DriveOrder& o)const{if(phase!=Ready)return false;o.region=region;o.route=route;o.next=0;o.x=x;o.z=z;o.blocked=0;o.escape=escape;o.reverse=reverse;o.escapeYaw=scene.yaw;o.waiting=false;o.commanded=false;o.stalled=0;o.members=scene.ids;o.result=route.empty()?DrivePathResult::Reached:DrivePathResult::Moving;return true;}
 };
 struct PendingSearch{std::unique_ptr<Search> search;uint64_t key=0,serial=0;bool recovery=false;int attempts=0,restarts=0;double radius=0;std::shared_ptr<OrderAcknowledgement> acknowledgement;uint64_t structuralKey=0;std::unique_ptr<PlanningScene> validation;size_t validated=0;std::vector<Query> failedChecks;};
 std::unordered_map<int,PendingSearch> searches;bool deferredRoutes=false;int lastSearch=-1;uint64_t searchSerial=0;
 bool queueSearch(int group,double x,double z,bool recovery=false,int attempts=0,double radius=0,DriveGoalRegion region={}){
  if(group<0||group>=int(c.stacks.size())||c.stacks[group].empty()||!orderStats(group).active)return false;
  auto search=std::make_unique<Search>(planningScene(group,recovery),x,z,region);search->advance(*this,1);if(search->phase==Search::Failed)return false;
  if(++searchSerial==0)++searchSerial;searches[group]={std::move(search),sceneKey(group),searchSerial,recovery,attempts,0,radius,selectionAcknowledgement,sceneKey(group,false),nullptr,0,{}};auto& o=orders[group];o.searchSerial=searchSerial;o.result=DrivePathResult::Pending;o.speed=0;o.commanded=false;status="Finding route";return true;
 }
 size_t advancePlanning(size_t units=256,double milliseconds=3){
  if(!enabled)return 0;const auto begin=SDL_GetPerformanceCounter();const auto ticks=milliseconds>0?Uint64(milliseconds*SDL_GetPerformanceFrequency()/1000):0;size_t used=0;
  while(used<units&&!searches.empty()){if(used&&ticks&&SDL_GetPerformanceCounter()-begin>=ticks)break;auto it=searches.end(),first=searches.end();for(auto candidate=searches.begin();candidate!=searches.end();++candidate){if(orderSuspended(candidate->first)||(!controls()&&!orders[candidate->first].actor))continue;if(first==searches.end()||candidate->first<first->first)first=candidate;if(candidate->first>lastSearch&&(it==searches.end()||candidate->first<it->first))it=candidate;}if(it==searches.end())it=first;if(it==searches.end())break;used++;const int group=lastSearch=it->first;auto& job=it->second;auto& o=orders[group];
   if(o.searchSerial!=job.serial||!orderStats(group).active||c.stacks[group]!=job.search->scene.ids){if(o.searchSerial==job.serial)o.searchSerial=0;searches.erase(it);continue;}
   job.search->advance(*this,1);if(job.search->pending())continue;
   const auto key=sceneKey(group),structuralKey=sceneKey(group,false);
   auto restart=[&](){const double x=job.search->x,z=job.search->z;const auto region=job.search->region;job.search=std::make_unique<Search>(planningScene(group,job.recovery),x,z,region);job.key=key;job.structuralKey=structuralKey;job.validation.reset();job.validated=0;job.failedChecks.clear();job.restarts++;};
   // Remote moving actors must not starve a multi-tick search. Structural
   // changes still restart it; changed dynamic bodies validate the candidate
   // against a fresh snapshot, one segment per scheduler work unit. The drive
   // step continues checking live collision before every physical movement.
   if(structuralKey!=job.structuralKey){restart();continue;}
   // A failed snapshot remains a failed search if every dynamic rejection
   // still rejects in the refreshed snapshot. Added blockers cannot create a
   // route. Recheck only these witnesses, one per scheduler work unit.
   if(key!=job.key&&!job.validation){if(job.search->phase!=Search::Failed||!job.search->scene.dynamicFailures.empty()){job.validation=std::make_unique<PlanningScene>(planningScene(group,job.recovery));if(job.search->phase==Search::Failed){for(const auto& entry:job.search->scene.dynamicFailures)job.failedChecks.push_back(entry.first);std::sort(job.failedChecks.begin(),job.failedChecks.end(),[](const Query& a,const Query& b){return a.x!=b.x?a.x<b.x:a.z!=b.z?a.z<b.z:a.room<b.room;});}}}
   if(job.search->phase==Search::Failed&&job.validation&&job.validated<job.failedChecks.size()){
    const auto query=job.failedChecks[job.validated];bool blocked=false;{struct Scope{const PlanningScene*& slot;const PlanningScene* old;~Scope(){slot=old;}} scope{planning,planning};planning=job.validation.get();blocked=!clearAt(group,query.x,query.z,query.room);}
    if(!blocked){restart();continue;}if(++job.validated<job.failedChecks.size())continue;
   }
   else if(job.validation&&job.validated<job.search->route.size()){
    const auto a=job.validated?job.search->route[job.validated-1]:std::array<double,2>{job.validation->origin.x,job.validation->origin.z};const auto b=job.search->route[job.validated];
    bool clear=false;{struct Scope{const PlanningScene*& slot;const PlanningScene* old;~Scope(){slot=old;}} scope{planning,planning};planning=job.validation.get();clear=segment(group,a[0],a[1],b[0],b[1]);}
    if(!clear){restart();continue;}if(++job.validated<job.search->route.size())continue;
   }
   bool success=job.search->apply(o);if(success){o.arrivalRadius=job.radius;o.routeVersion=++nextRouteVersion;}else if(inArrivalArea(group,job.search->x,job.search->z,job.radius,job.search->region)){const double x=job.search->x,z=job.search->z;const bool actor=o.actor;o={};o.actor=actor;o.x=x;o.z=z;o.arrivalRadius=job.radius;o.region=job.search->region;o.result=DrivePathResult::Reached;success=true;}if(!success)o.result=DrivePathResult::Failed;o.searchSerial=0;if(job.recovery){o.replans=job.attempts;o.blockedScene=key;if(!success){o.waiting=true;o.route.clear();o.next=0;o.result=DrivePathResult::Failed;}status=success?"Route replanned":"Route blocked - waiting for clearance or a new destination";}else{if(success){o.replans=0;if(!o.actor)acknowledgeOrder(group,job.acknowledgement);}status=success?"Moving to destination":"Destination blocked or no land route - previous order retained";}searches.erase(it);
  }return used;
 }
 bool plan(int group,double x,double z,DriveGoalRegion region={},bool localClearance=false){
  if(group<0||group>=int(c.stacks.size())||c.stacks[group].empty())return false;if(region.enabled){Search search(planningScene(group,localClearance),x,z,region);while(search.pending())search.advance(*this,4096);const bool applied=search.apply(orders[group]);if(applied)orders[group].routeVersion=++nextRouteVersion;return applied;}auto scene=planningScene(group,localClearance);struct Scope{const PlanningScene*& slot;const PlanningScene* old;~Scope(){slot=old;}} scope{planning,planning};planning=&scene;return planUncached(group,x,z);
 }
 bool planUncached(int group,double x,double z){
  if(!std::isfinite(x)||!std::isfinite(z)||!freeAt(group,x,z)||!landAt(group,coordinate(x),coordinate(z)))return false;
  const auto origin=physics.position(c.stacks[group].front());auto& o=orders[group];double sx=origin.x,sz=origin.z;bool escape=false,reverse=false;const int yaw=heading(group);
  const int bearing=int(std::lround(std::atan2(x-sx,z-sz)*2048/3.14159265358979323846))&4095;const bool straight=std::abs(((bearing-yaw+6144)&4095)-2048)<=1&&segment(group,sx,sz,x,z);
  // A heading-aligned direct passage needs no turning disc. Preserve narrow
  // straight corridors; detours still reserve space for subsequent rotation.
  if(!straight&&!clearAt(group,x,z,true))return false;
  if(!straight&&!clearAt(group,sx,sz,true)){
   // A near-wall pose can be clear in its current orientation but lack room to
   // turn. Connect to turn-safe space by a checked straight forward/backout leg.
   if(!freeAt(group,sx,sz))return false;const double angle=yaw*3.14159265358979323846/2048,dx=std::sin(angle),dz=std::cos(angle);bool found=false;
   for(int step=1;step<=64&&!found;step++)for(int sign:{1,-1}){const double xx=coordinate(origin.x+dx*step*.125*sign),zz=coordinate(origin.z+dz*step*.125*sign);if(clearAt(group,xx,zz,true)&&segment(group,origin.x,origin.z,xx,zz)){sx=xx;sz=zz;reverse=sign<0;found=escape=true;break;}}
   if(!found)return false;
  }
  std::vector<std::array<double,2>> route;
  if(straight||segment(group,sx,sz,x,z,true))route.push_back({x,z});
  else{
   const int n=c.dimension,count=n*n;std::vector<double> cost(count,1e20);std::vector<int> parent(count,-2);std::vector<int8_t> clear(count,-1);
   auto open=[&](int xx,int zz){if(xx<1||zz<1||xx>=n-2||zz>=n-2)return false;int id=xx*n+zz;if(clear[id]<0)clear[id]=clearAt(group,xx,zz,true);return clear[id]!=0;};
   using Node=std::pair<double,int>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>> queue;
   // Connect the continuous pose to reachable nearby grid nodes. Rounding the
   // start to one cell can place the search across an impassable snow sector.
   for(int xx=int(std::floor(sx))-1;xx<=int(std::ceil(sx))+1;xx++)for(int zz=int(std::floor(sz))-1;zz<=int(std::ceil(sz))+1;zz++)if(open(xx,zz)&&segment(group,sx,sz,xx,zz,true)){const int at=xx*n+zz;cost[at]=std::hypot(xx-sx,zz-sz);parent[at]=-1;queue.push({cost[at]+std::hypot(x-xx,z-zz),at});}
   int goal=-1;while(!queue.empty()){const auto entry=queue.top();queue.pop();const int at=entry.second,ax=at/n,az=at%n;if(entry.first>cost[at]+std::hypot(x-ax,z-az)+.0001)continue;
    if(std::abs(ax-x)<=1.5&&std::abs(az-z)<=1.5&&segment(group,ax,az,x,z,true)){goal=at;break;}
    for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){if((!dx&&!dz)||!open(ax+dx,az+dz)||(dx&&dz&&(!open(ax+dx,az)||!open(ax,az+dz))))continue;const int next=(ax+dx)*n+az+dz;const double trial=cost[at]+std::hypot(dx,dz);if(trial>=cost[next]||!segment(group,ax,az,ax+dx,az+dz,true))continue;cost[next]=trial;parent[next]=at;queue.push({trial+std::hypot(x-ax-dx,z-az-dz),next});}}
   if(goal<0)return false;for(int at=goal;at>=0;at=parent[at])route.push_back({double(at/n),double(at%n)});std::reverse(route.begin(),route.end());route.push_back({x,z});
   std::vector<std::array<double,2>> smooth;double ax=sx,az=sz;for(size_t i=0;i<route.size();){size_t j=route.size()-1;while(j>i&&!segment(group,ax,az,route[j][0],route[j][1],true))j--;smooth.push_back(route[j]);ax=route[j][0];az=route[j][1];i=j+1;}route=std::move(smooth);
  }
  if(escape)route.insert(route.begin(),{sx,sz});o.region={};o.route=std::move(route);o.routeVersion=++nextRouteVersion;o.next=0;o.x=x;o.z=z;o.blocked=0;o.escape=escape;o.reverse=reverse;o.escapeYaw=yaw;o.waiting=false;o.commanded=false;o.stalled=0;o.members=c.stacks[group];o.result=DrivePathResult::Moving;return true;
 }
 uint64_t sceneKey(int group,bool includeOtherBodies=true)const{
  uint64_t key=1469598103934665603ull;auto add=[&](int64_t n){key=(key^uint64_t(n))*1099511628211ull;};add(contactGoal(group));add(contactBodyGoal(group));add(physics.liquidKnowledge.revision);const auto composition=orderStats(group);if(composition.radar>=0)add(c.pieces[composition.radar].variant);const auto pos=physics.position(c.stacks[group].front());add(std::llround(pos.x*65536));add(std::llround(pos.z*65536));add(std::llround(pos.y*65536));add(heading(group));
  for(const auto& cell:physics.world.cells){add(cell.base);add(cell.shape);for(int material:cell.material)add(material);add(cell.water);add(cell.type);}
  for(int sample:physics.world.samples)add(sample);const auto s=orderStats(group);add(s.active);add(s.power);add(s.load);add(s.weapons);add(std::llround(s.engineWeight*65536));if(s.tracks>=0){const auto& track=data.tracks.at(c.pieces[s.tracks].variant);add(track.speed);for(int speed:track.surfaces)add(speed);}
  for(size_t i=0;i<physics.world.obstacles.size();i++){const auto& o=physics.world.obstacles[i];add(physics.obstacleAlive[i]);add(physics.solid(o));for(int v:o.position)add(v);for(int v:o.bounds)add(v);add(o.yaw);}
  add(crane.held);for(auto flag:physics.protectedParts)add(flag);for(bool flag:physics.protectedObstacles)add(flag);for(const auto& shell:physics.protectionShells){add(shell.kind);add(shell.gate);add(shell.flags);for(int v:shell.position)add(v);for(int v:shell.bounds)add(v);add(shell.yaw);}
  for(size_t id=0;id<c.pieces.size();id++){const auto& p=c.pieces[id];if(!p.active||physics.protectedParts[id]||int(id)==crane.held||(!includeOtherBodies&&p.group!=group))continue;add(id);add(physics.collidable(int(id)));add(p.group);const auto v=physics.position(int(id));add(std::llround(v.x*65536));add(std::llround(v.y*65536));add(std::llround(v.z*65536));add(p.yaw+p.turn*256+p.spinYaw);for(int bound:physics.world.parts[id].bounds)add(bound);}
  return key;
 }
 void recover(int group){auto& o=orders[group];o.speed=0;o.commanded=false;if(o.nativePath){++o.blocked;return;}if(++o.blocked<10)return;if(inArrivalArea(group,o.x,o.z,o.arrivalRadius,o.region)){const double x=o.x,z=o.z,r=o.arrivalRadius;const auto region=o.region;arrived(group,x,z,r,region);return;}const auto key=sceneKey(group);if(key==o.blockedScene&&o.replans){o.waiting=true;o.route.clear();o.next=0;o.result=DrivePathResult::Failed;status="Route blocked - waiting for clearance or a new destination";return;}const double x=o.x,z=o.z;const int attempts=o.replans+1;if(deferredRoutes&&queueSearch(group,x,z,true,attempts,o.arrivalRadius,o.region))return;if(!deferredRoutes&&plan(group,x,z,o.region,true)){o.replans=attempts;o.blockedScene=key;status="Route replanned";return;}o.replans=attempts;o.blockedScene=key;o.waiting=true;o.route.clear();o.next=0;o.result=DrivePathResult::Failed;status="Route blocked - waiting for clearance or a new destination";}
 bool admitOrder(int group,bool actor){if(orderAccepted)orderAccepted(group,actor);return true;}
 //4b1e00: radius is blocked-waypoint completion tolerance, not a stand-off goal.
 bool requestDestination(int group,double x,double z,double radius,bool actor,DriveGoalRegion region={},bool notify=true){if(!enabled||group<0||!(actor?actorStats(group):stats(group)).active||!std::isfinite(x)||!std::isfinite(z))return false;const bool previous=orders[group].actor;orders[group].actor=actor;auto accepted=[&](){return notify?admitOrder(group,actor):true;};if(deferredRoutes){if(queueSearch(group,x,z,false,0,radius,region))return accepted();}else if(plan(group,x,z,region)){orders[group].arrivalRadius=radius;orders[group].replans=0;if(!actor)acknowledgeOrder(group,selectionAcknowledgement);status="Moving to destination";return accepted();}if(inArrivalArea(group,x,z,radius,region)){orders[group].result=DrivePathResult::Moving;arrived(group,x,z,radius,region);return accepted();}orders[group].actor=previous;status="Destination blocked or no land route - previous order retained";return false;}
 bool destination(double x,double z,double radius=0){return controls()&&selected>=0&&stats(selected).active&&requestDestination(selected,x,z,radius,false);}
 bool destinationFor(int group,double x,double z,double radius=0){return actorEligible&&actorEligible(group)&&requestDestination(group,x,z,radius,true);}
 // Attack-controller route maintenance must not emit a new native move order.
 bool destinationRegionFor(int group,double x,double z,DriveGoalRegion region){return region.enabled&&actorEligible&&actorEligible(group)&&requestDestination(group,x,z,0,true,region,false);}
 bool destinationSelected(double x,double z){return commandSelection([&](int,double radius){return destination(x,z,radius);});}

 bool terrain(double px,double py,double& x,double& z)const{
  if(!std::isfinite(px)||!std::isfinite(py))return false;const double scale=6*7.9289566e-05*65536,difference=(px-((c.dimension-1)*24+48))/24;double best=1e20;
  // Intersect the screen ray with the retained terrain, checking reprojection.
  for(int sample=-1024;sample<=1024;sample++){double height=sample/32.0,sum=(py-234+height*scale)/12,xx=(sum+difference)/2,zz=(sum-difference)/2;if(xx<0||zz<0||xx>=c.dimension-1||zz>=c.dimension-1)continue;double sy=(xx+zz)*12+234-physics.world.height(xx,zz)/65536.0*scale,error=std::abs(sy-py);if(error<=best){best=error;x=xx;z=zz;}}
  return best<=1.0;
 }
 bool click(double px,double py){if(!enabled||!controls())return false;int id=crane.pick(px,py);if(id>=0){if(stats(c.pieces[id].group).ready)return select(id);status="Loose parts are handled with right-click";return false;}double x=0,z=0;return terrain(px,py,x,z)&&destination(x,z);}
 // Route production can run at the original per-actor boundary. The whole-frame
 // adapter retains the same ordering for callers that have not adopted it.
 std::vector<uint8_t> beginStep(){
  c.stepTrackAnimations();pruneSelection();const auto previously=physics.driven;
  physics.driven.assign(c.stacks.size(),0);physics.driveVelocity.assign(c.stacks.size(),{});return previously;
 }
 void stepGroup(size_t g,bool previouslyDriven,bool produceMotion=true){
  if(!enabled||g>=c.stacks.size())return;auto s=orderStats(int(g));auto& o=orders[g];if(orderSuspended(int(g))){o.speed=0;o.commanded=false;return;}if(!s.active){if(previouslyDriven&&!c.stacks[g].empty()){auto& v=physics.states[g].velocity;v.x=v.z=0;}o={};if(s.ready&&s.radar>=0){auto& radar=c.pieces[s.radar];if(!c.externalComponentState)radar.localYaw=(radar.localYaw+(s.power-s.load>=4?0x177:0x38))&4095;}if(selected==int(g)&&!selectionMember(int(g))){selected=-1;if(selectionEvent)selectionEvent(int(g),false);status="Tank inactive - reassemble before selecting";}return;}
   // Original wrapper readiness owns propulsion for local and actor orders alike.
   if(!physics.integrates(int(g))||(actorEligible&&!actorEligible(int(g))))return;
   if(o.members.empty()&&selected<0)status="Tank active - left-click to select";o.members=c.stacks[g];auto& radar=c.pieces[s.radar];if(!c.externalComponentState)radar.localYaw=(radar.localYaw+(s.power-s.load>=4?0x177:0x38))&4095;const auto pos=physics.position(s.tracks);const ContactVector previousMotion=o.commanded?pos-o.from:ContactVector{};auto& state=physics.states[g];
   const bool hovering=physics.rootVerticalPrepared&&physics.rootVerticalPrepared(int(g))&&!(data.tracks[c.pieces[s.tracks].variant].flags&1u);
   const bool floating=hovering||(physics.motionRootFlags&&(data.tracks[c.pieces[s.tracks].variant].flags&3)==3&&state.submerged);
   if(produceMotion&&!floating&&pos.y+physics.world.parts[s.tracks].bounds[2]/65536.0>physics.world.height(pos.x,pos.z)/65536.0+.25){o.speed=0;o.commanded=false;return;}
   if(produceMotion){physics.driven[g]=!floating;if(floating){state.velocity.x=state.velocity.z=0;}else state.grounded=true;state.moving=true;}
   if(o.searchSerial){o.speed=0;o.commanded=false;return;}
   if(o.commanded){const auto moved=pos-o.from;if(moved.dot(o.velocity)<=o.velocity.dot(o.velocity)*.2)o.stalled++;else o.stalled=0;o.commanded=false;if(o.stalled>=10){o.blocked=9;recover(int(g));return;}}
   if(o.waiting){recover(int(g));return;}
   if(!o.nativePath&&o.region.enabled&&!o.route.empty()&&inArrivalArea(int(g),o.x,o.z,0,o.region)){arrived(int(g),o.x,o.z,0,o.region);return;}
   if(o.next>=o.route.size()){o.speed=0;return;}
   if(!controls()&&!o.actor){o.speed=0;return;}
   auto point=o.route[o.next];double dx=point[0]-pos.x,dz=point[1]-pos.z,distance=std::hypot(dx,dz);
   if(!o.nativePath&&distance<=(o.escape&&o.next==0?.02:.125)&&(!o.region.enabled||o.next+1<o.route.size()||inArrivalArea(int(g),o.x,o.z,0,o.region))){
    // A blocked shortcut cannot retire the still-reachable current waypoint.
    // At a material corner the final fixed-point step can open the next leg.
    if(o.next+1<o.route.size()&&!segment(int(g),pos.x,pos.z,o.route[o.next+1][0],o.route[o.next+1][1],true)){if(distance==0){recover(int(g));return;}}
    else{o.next++;if(o.next>=o.route.size()){o.speed=0;if(o.result==DrivePathResult::Moving)o.result=DrivePathResult::Reached;if(selected==int(g))status="Destination reached";return;}point=o.route[o.next];dx=point[0]-pos.x;dz=point[1]-pos.z;distance=std::hypot(dx,dz);}
   }
   if(!produceMotion){o.from=pos;return;}
   auto& root=c.pieces[s.tracks];int yaw=(root.yaw+root.turn*256+root.spinYaw)&4095;const bool escaping=o.escape&&o.next==0;const auto steering=waypointSteering(yaw,pos,point,escaping,o.escapeYaw);const int error=steering.error,turn=steering.turn,nextYaw=steering.yaw;if(steering.original&&steeringEffect)steeringEffect(int(g),yaw,steering.target);std::vector<int> saved;for(int id:c.stacks[g])saved.push_back(c.pieces[id].spinYaw);bool turnClear=true;
   //4b3580 commits native yaw through485510 before the physical contact phase.
   //Keep portable route preview separate; native turns resolve actual overlaps in physics.
   if(o.nativePath){for(int id:c.stacks[g])c.pieces[id].spinYaw=(nextYaw-c.pieces[id].yaw-c.pieces[id].turn*256)&4095;}
   else{const int samples=std::max(1,(std::abs(turn)+63)/64);for(int sample=0;sample<=samples;sample++){const int at=(yaw+turn*sample/samples)&4095;for(int id:c.stacks[g])c.pieces[id].spinYaw=(at-c.pieces[id].yaw-c.pieces[id].turn*256)&4095;if(!freeAt(int(g),pos.x,pos.z)){turnClear=false;break;}}}
   if(!turnClear){for(size_t i=0;i<c.stacks[g].size();i++)c.pieces[c.stacks[g][i]].spinYaw=saved[i];recover(int(g));return;}
   //4b31a0/4b3520/4b3580 retain tracked propulsion during the native yaw step.
   //Only the unresolved close-waypoint/escape adapter retains its turn gate.
   double speed=std::min(maxSpeed(int(g),pos.x,pos.z),distance);o.speed=std::min(speed,o.speed+.125);if(!steering.original&&std::abs(error)>341&&!floating&&!o.nativePath)o.speed=0;
   double angle=nextYaw*3.14159265358979323846/2048;const double sign=escaping&&o.reverse?-1:1;ContactVector v{std::sin(angle)*o.speed*sign,0,std::cos(angle)*o.speed*sign};
   //Native routes use original node admission; their committed motion resolves
   //contacts in physics, including escape from original embedded placements.
   if(!o.nativePath&&!segment(int(g),pos.x,pos.z,pos.x+v.x,pos.z+v.z)){recover(int(g));return;}
   o.blocked=0;physics.driveVelocity[g]=v;if(floating){state.velocity.x=v.x;state.velocity.z=v.z;}o.from=pos;o.velocity=v;o.commanded=v.length()>0;
   //The routed owner can move while contact/liquid damping clears passive velocity.
   //Use actual completed body movement, retaining the source forward/stopped test.
   const double forward=previousMotion.x*std::sin(angle)+previousMotion.z*std::cos(angle);c.trackMotion(s.tracks,int(std::trunc(forward*65536)),!o.commanded);
 }
 void step(){
  const auto previously=beginStep();if(!enabled)return;
  for(size_t g=0;g<c.stacks.size();g++)stepGroup(g,g<previously.size()&&previously[g]);
 }
 std::array<double,2> screen(double x,double z)const{return {(x-z)*24+(c.dimension-1)*24+48,(x+z)*12+234-physics.world.height(x,z)/65536.0*(6*7.9289566e-05*65536)};}

};
bool driveMouseEvent(TankDrive& drive,const SDL_Event& event,double cameraX,double cameraY,int messageTop,float mouseX,float mouseY,int viewLeft=0,int viewTop=102,int viewRight=W){
 // craneMouseEvent already converted this event into logical coordinates.
 return event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT&&mouseX>=viewLeft&&mouseX<viewRight&&mouseY>=viewTop&&mouseY<messageTop&&drive.click(mouseX+cameraX,mouseY+cameraY);
}

void applyTankGroupColors(TankDrive& drive,const std::function<int(int)>& ownerColor={},const std::function<void(int,int)>& publish={}){
 const auto& art=tankGroupArtwork();auto& c=drive.c;for(size_t id=0;id<c.pieces.size();id++){auto& part=c.pieces[id];if(!part.active||part.kind!=3||part.model<0||part.model>=int(art.prefixes.size()))continue;int color=0;const auto& members=c.stacks.at(part.group);if(members.size()>1){const int owner=part.variant;if(owner==drive.controlGroups.localOwner)color=art.colors[drive.controlGroups.group(part.group)];else if(ownerColor)color=ownerColor(owner);else if(owner>=0&&owner<int(art.owners.size()))color=art.owners[owner];}part.instanceColorFaces=art.prefixes[part.model];part.instanceColor=color;if(publish)publish(int(id),color);}
}
