#pragma once
#include <deque>
// Recovered fixed-point forces and contact outcomes; broad-phase geometry is portable.
struct ContactCell {int base,shape;std::array<int,4> material;int water,type;};
//446840/446890: four owner bits belong to each original liquid group,
// independently of material. Revision/callback are portable cache invalidation.
struct LiquidRegionKnowledge {
 std::vector<uint8_t> masks;uint64_t revision=0;std::function<void()> routesChanged;
 explicit LiquidRegionKnowledge(int count=0){reset(count);}
 void reset(int count){if(count<0||count>255)throw std::runtime_error("Invalid liquid knowledge group count");masks.assign(size_t(count),0);revision=0;}
 bool known(int group,int owner)const{return group>=0&&group<int(masks.size())&&owner>=0&&owner<4&&(masks[group]&(1u<<owner));}
 bool observe(int group,int owner){if(group<0||group>=int(masks.size())||owner<0||owner>=4||known(group,owner))return false;masks[group]|=uint8_t(1u<<owner);++revision;if(routesChanged)routesChanged();return true;}
};
struct ContactPart {uint32_t flags;int mass;std::array<int,6> bounds;};
//49e2c0/49e410. Shared by ordinary loose-body queries and the native contact
//reader: cell clipping is part of the query, not an inflated tree radius.
struct NativeSceneryPointQuery {
 using Point=std::array<int32_t,3>;using Bounds=std::array<int32_t,6>;
 static int32_t add(int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));}
 static int32_t squared(int32_t coordinate,bool spillInput=false){const long double value=spillInput?static_cast<long double>(float(coordinate)):static_cast<long double>(coordinate);const float scaled=float(value*value/65536.0L);const long double rounded=std::nearbyint(static_cast<long double>(scaled));return !std::isfinite(scaled)||rounded<INT32_MIN||rounded>INT32_MAX?INT32_MIN:int32_t(rounded);}
 static std::array<int,4> window(const Bounds& world,int width,int depth){return {std::max(int(world[0]/65536),0),std::min(int(world[1]/65536),width-1),std::max(int(world[4]/65536),0),std::min(int(world[5]/65536),depth-1)};}
 static bool overlap(int cls,const Point& center,int32_t radius,int32_t bottom,int x,int z,int32_t top){const int32_t dx=add(add(center[0],-x*65536),-32768),dz=add(add(center[2],-z*65536),-32768);const int32_t distance=add(squared(dx),squared(dz,true)),threshold=cls==2?65536:squared(add(radius,32768));return distance<threshold&&bottom<top;}
};
struct ContactSceneryProfile {int nativeClass=-1;int32_t radius=0;std::array<int32_t,6> bounds{};};
// protectedPiece is runtime child identity; gate remains a gate/mission reference.
struct ContactObstacle {int kind,gate;std::array<int,3> position;int yaw;std::array<int,6> bounds;uint32_t flags;int mass;int protectedPiece=-1,nativeClass=-1;};
struct ContactWorld {
 int levelIndex=24,missingObstacles=0,unverifiedActivation=0;bool simulationReady=true;
 // Entity index, parent entity, owner, serialized state, source offset, model.
 std::vector<std::array<int,6>> sourceParts;
 std::vector<std::array<int,4>> sourceObstacles;
 std::vector<uint32_t> runtimePartFlags;
 int liquidRegionCount=0;std::vector<uint8_t> liquidRegions;
 int liquidRegion(double x,double z)const{return liquidRegions.empty()||!std::isfinite(x)||!std::isfinite(z)||x<0||z<0||x>=dimension||z>=dimension?-1:liquidRegions.at(cell(x,z))==255?-1:int(liquidRegions.at(cell(x,z)));}
 int dimension=0;std::vector<ContactCell> cells;std::vector<int> samples;std::vector<ContactPart> parts;std::vector<ContactObstacle> obstacles;std::array<int,14> surfaces{};std::array<int,188> slopes{};int slopeK=0;
 int cell(double x,double z)const{return std::clamp(int(x),0,dimension-1)*dimension+std::clamp(int(z),0,dimension-1);}
 int sector(int x,int z)const{if(x==z)return x+z>30?1:3;if(x==31-z)return x<=z?2:0;return x>z?(x+z<31?0:1):(x+z<31?3:2);}
 int height(double x,double z)const{x=std::clamp(x,0.0,double(dimension)-0.0001);z=std::clamp(z,0.0,double(dimension)-0.0001);const auto& c=cells.at(cell(x,z));int fx=std::clamp(int((x-int(x))*32),0,31),fz=std::clamp(int((z-int(z))*32),0,31);return c.base*0x3144+samples.at(c.shape*1024+fx*32+fz);}
 int slope(double x,double z)const{int fx=std::clamp(int((x-std::floor(x))*32),0,31),fz=std::clamp(int((z-std::floor(z))*32),0,31);return slopes.at(cells.at(cell(x,z)).shape*4+sector(fx,fz));}
 int material(double x,double z)const{int fx=std::clamp(int((x-std::floor(x))*32),0,31),fz=std::clamp(int((z-std::floor(z))*32),0,31);return cells.at(cell(x,z)).material[sector(fx,fz)];}
};
ContactWorld decodeContact(const std::vector<uint8_t>& b,int expectedLevel=-1,int expectedDimension=-1){
 if(b.size()<32||b.size()>4*1024*1024||std::memcmp(b.data(),"TNCT",4))throw std::runtime_error("Invalid contact cache header");
 const uint32_t version=le32(b.data()+4),dim=le32(b.data()+8),parts=le32(b.data()+12),obstacles=le32(b.data()+16);
 if((version<2||version>7)||(version>=3&&b.size()<48)||dim<2||dim>127||parts>2048||obstacles>4096||le32(b.data()+20)!=47*1024||le32(b.data()+24)!=dim*dim||le32(b.data()+28)!=189)throw std::runtime_error("Invalid contact cache counts");
 const int level=expectedLevel<0?(version==2?24:0):expectedLevel,dimension=expectedDimension<0?(version==2?63:127):expectedDimension;if(level<0||level>=40||dimension<2||dimension>127)throw std::runtime_error("Invalid requested contact identity");
 ContactWorld out;size_t p=version>=3?48:32;
 if(version==2){if(level!=24||dimension!=63||dim!=63||parts!=7||obstacles!=227)throw std::runtime_error("Invalid Training contact identity");}
 else{out.levelIndex=int(le32(b.data()+32));out.missingObstacles=int(le32(b.data()+36));out.unverifiedActivation=int(le32(b.data()+40));
  // v3 is the explicitly incomplete Stone Age preparation format. Enabling
  // simulation requires a reviewed successor, not clearing coverage counters.
  if(out.levelIndex!=level||dim!=uint32_t(dimension)||out.missingObstacles<(version>=5?0:1)||out.missingObstacles>4096||le32(b.data()+44)!=parts||(version==3?(out.unverifiedActivation!=int(parts)||obstacles):(out.unverifiedActivation!=0||!obstacles)))throw std::runtime_error("Invalid level contact identity/coverage");out.simulationReady=false;}
 if(b.size()!=p+size_t(dim)*dim*32+47*1024*4+size_t(parts)*32+size_t(obstacles)*56+56+189*4+(version>=3?size_t(parts)*24:0)+(version>=4?size_t(obstacles)*16:0)+(version>=5?size_t(parts)*4:0)+(version>=7?4+size_t(dim)*dim:0))throw std::runtime_error("Invalid contact cache length");
 out.dimension=int(dim);auto read=[&](){int v=int32_t(le32(b.data()+p));p+=4;return v;};
 for(uint32_t i=0;i<dim*dim;i++){ContactCell c{};c.base=read();c.shape=read();for(auto& m:c.material){m=read();if(m<0||m>6)throw std::runtime_error("Invalid contact material");}c.water=read();c.type=read();if(c.base<0||c.base>31||c.shape<0||c.shape>=47||c.water<0||c.water>31*0x3144||(version==2?(c.type!=1&&c.type!=7):(c.type<0||c.type>7)))throw std::runtime_error("Invalid contact cell");out.cells.push_back(c);}
 for(int i=0;i<47*1024;i++){int v=read();if(std::abs(int64_t(v))>3*0x3144)throw std::runtime_error("Invalid contact height");out.samples.push_back(v);}
 for(uint32_t i=0;i<parts;i++){ContactPart part{};part.flags=uint32_t(read());part.mass=read();for(auto& v:part.bounds){v=read();if(std::abs(int64_t(v))>8*65536)throw std::runtime_error("Invalid contact part bound");}if(part.mass<=0||part.mass>100*65536)throw std::runtime_error("Invalid contact mass");for(int a=0;a<6;a+=2)if(part.bounds[a]>part.bounds[a+1])throw std::runtime_error("Invalid contact part span");out.parts.push_back(part);}
 for(uint32_t i=0;i<obstacles;i++){ContactObstacle o{};o.kind=read();o.gate=read();for(auto& v:o.position){v=read();if(v< -8*65536||v>128*65536)throw std::runtime_error("Invalid obstacle position");}o.yaw=read();for(auto& v:o.bounds){v=read();if(std::abs(int64_t(v))>32*65536)throw std::runtime_error("Invalid obstacle bound");}o.flags=uint32_t(read());o.mass=read();if(o.kind<0||o.kind>(version>=5?9:version==4?5:4)||o.gate< -1||o.gate>1||(o.kind==2)!=(o.gate>=0)||o.yaw<0||o.yaw>=4096||o.mass<=0)throw std::runtime_error("Invalid obstacle metadata");for(int a=0;a<6;a+=2)if(o.bounds[a]>o.bounds[a+1])throw std::runtime_error("Invalid obstacle span");out.obstacles.push_back(o);}
 for(auto& v:out.surfaces){v=read();if(v<0||v>65536)throw std::runtime_error("Invalid surface coefficient");}for(auto& id:out.slopes){id=read();if(id<0||id>8)throw std::runtime_error("Invalid contact slope");}out.slopeK=read();if(out.slopeK<=0||out.slopeK>65536)throw std::runtime_error("Invalid slope constant");
 if(version>=3)for(uint32_t i=0;i<parts;i++){std::array<int,6> s;for(auto& v:s)v=read();if(s[0]<0||s[0]>=2048||(i&&s[0]<=out.sourceParts.back()[0])||s[1]<-1||s[1]>=s[0]||s[2]<-1||s[2]>5||s[3]<0||s[3]>255||s[4]<0||s[5]<0||s[5]>=982)throw std::runtime_error("Invalid contact source binding");out.sourceParts.push_back(s);}
 if(version>=4)for(uint32_t i=0;i<obstacles;i++){
  std::array<int,4> s;for(auto& v:s)v=read();const int type=s[0];
  const bool source=type==1||type==3,raw=type==2;
  if(type<0||type>(version>=5?3:1)||s[1]<0||(source?s[1]>=2048:!raw&&s[1]>2048)||(type==0?s[2]!=-1:raw?(s[2]!=0x436f60&&s[2]!=0x437180&&s[2]!=0x437230):s[2]<0)||s[3]<0||s[3]>=982||(type==0)!=(out.obstacles[i].kind==4))throw std::runtime_error("Invalid obstacle source binding");
  if(std::any_of(out.sourceObstacles.begin(),out.sourceObstacles.end(),[&](const auto& old){return old[0]==type&&old[1]==s[1]&&(version<5||old[3]==s[3]);}))throw std::runtime_error("Duplicate obstacle source binding");out.sourceObstacles.push_back(s);
 }
 if(version>=5)for(uint32_t i=0;i<parts;i++)out.runtimePartFlags.push_back(uint32_t(read()));
 if(version>=7){out.liquidRegionCount=read();if(out.liquidRegionCount<0||out.liquidRegionCount>255)throw std::runtime_error("Invalid original liquid group count");for(size_t q=0;q<size_t(dim)*dim;q++){const int region=b.at(p++);if((region!=255&&region>=out.liquidRegionCount)||((out.cells[q].type==7)!=(region==255)))throw std::runtime_error("Invalid original liquid group cell");out.liquidRegions.push_back(uint8_t(region));}}

 return out;
}
ContactWorld loadContact(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-contact.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing contact cache; run build-world.ps1");return decodeContact(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
#include "world-alignment.h"
struct ContactVector {double x=0,y=0,z=0;ContactVector operator+(ContactVector b)const{return{x+b.x,y+b.y,z+b.z};}ContactVector operator-(ContactVector b)const{return{x-b.x,y-b.y,z-b.z};}ContactVector operator*(double n)const{return{x*n,y*n,z*n};}double dot(ContactVector b)const{return x*b.x+y*b.y+z*b.z;}double length()const{return std::sqrt(dot(*this));}ContactVector unit()const{double n=length();return n?*this*(1/n):ContactVector{0,1,0};}};
int contactMul(int a,int b){return int(std::trunc(float(float(a)*float(b))*1.52587890625e-5f));}
std::array<int,2> contactImpulse(int m1,int v1,int m2,int v2,int restitution){int p1=contactMul(v1,m1),p2=contactMul(v2,m2);int center=int(std::trunc(float(float(p1+p2)/float(m1+m2))*65536.0f));center=contactMul(center,restitution+65536);return {center-contactMul(v1,restitution),center-contactMul(v2,restitution)};}
struct ContactBox {ContactVector center,half,axisX,axisZ;};
ContactBox contactBounds(ContactVector position,const std::array<int,6>& bounds,int yaw){yaw&=4095;const double angle=yaw*3.14159265358979323846/2048;const std::array<double,4> cardinal{{0,1,0,-1}};const double cs=(yaw&1023)?std::cos(angle):cardinal[((yaw>>10)+1)&3],sn=(yaw&1023)?std::sin(angle):cardinal[yaw>>10];ContactVector ax{cs,0,-sn},az{sn,0,cs};return {position+ax*((bounds[0]+bounds[1])/131072.0)+ContactVector{0,(bounds[2]+bounds[3])/131072.0,0}+az*((bounds[4]+bounds[5])/131072.0),{(bounds[1]-bounds[0])/131072.0,(bounds[3]-bounds[2])/131072.0,(bounds[5]-bounds[4])/131072.0},ax,az};}
bool contactOverlap(const ContactBox& a,const ContactBox& b){const auto d=b.center-a.center;if(std::abs(d.y)>=a.half.y+b.half.y)return false;for(auto axis:{a.axisX,a.axisZ,b.axisX,b.axisZ}){double extent=a.half.x*std::abs(a.axisX.dot(axis))+a.half.z*std::abs(a.axisZ.dot(axis))+b.half.x*std::abs(b.axisX.dot(axis))+b.half.z*std::abs(b.axisZ.dot(axis));if(std::abs(d.dot(axis))>=extent)return false;}return true;}
struct ContactSeparation {ContactVector normal;double distance;};
ContactSeparation contactSeparation(const ContactBox& a,const ContactBox& b){
 const auto delta=b.center-a.center;ContactSeparation out{{0,delta.y>0?-1.0:1.0,0},a.half.y+b.half.y-std::abs(delta.y)};
 for(auto axis:{a.axisX,a.axisZ,b.axisX,b.axisZ}){const double extent=a.half.x*std::abs(a.axisX.dot(axis))+a.half.z*std::abs(a.axisZ.dot(axis))+b.half.x*std::abs(b.axisX.dot(axis))+b.half.z*std::abs(b.axisZ.dot(axis)),projection=delta.dot(axis),depth=extent-std::abs(projection);if(depth<out.distance)out={axis*(projection>0?-1.0:1.0),depth};}
 out.distance+=1.0/65536;return out;
}
struct ContactState {uint8_t liquidMaterial=7;ContactVector velocity;bool moving=false,submerged=false,grounded=false,treeSliding=false;ContactVector treeExit;bool attracted=false;};
// A carried child still supplies contact geometry/type, but 496130 walks its
// parent chain before reading response mass, composed position and velocity.
struct ContactParentBody {int group=-1,mass=0;ContactVector position;ContactVector* velocity=nullptr;bool* contacted=nullptr;};
// Only recovered motion bits become known. Source snapshots do not serialize
// entity18e, so an unexplained resting/visual pose cannot initialize this bit.
struct ContactMotionMode {
 uint16_t bits=0,known=0;
 void request(uint32_t flags,bool free){if(free&&!(flags&0x100000)){bits|=1;known|=1;}else if(!(flags&0x80000)){bits&=uint16_t(~1);known|=1;}}
 //49dad0: takeoff uses applied Y; settling uses logical Y. Every request
 //forces pose400, even when484fa0 prevents the requested mode change.
 enum Refresh {NoRequest,RequestFree,RequestGround};
 Refresh refresh(uint32_t& flags,int32_t logicalY,int32_t appliedY,int32_t minimumY,int32_t terrain,int32_t velocityY){
  const auto add=[](int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));};
  const auto neg=[](int32_t v){return int32_t(0u-uint32_t(v));};
  Refresh event=NoRequest;
  if(!isFree()){const int32_t distance=add(add(appliedY,minimumY),neg(terrain));if(velocityY>8192||distance>8192)event=RequestFree;}
  else if(!(flags&0x80000u)){const int32_t speed=velocityY<0?neg(velocityY):velocityY;const int32_t distance=add(add(logicalY,neg(terrain)),minimumY);const int32_t gap=distance<0?neg(distance):distance;if(speed<8192&&gap<8192)event=RequestGround;}
  if(event!=NoRequest){request(flags,event==RequestFree);flags|=0x400u;}return event;
 }
 bool isFree()const{return (bits&1)!=0;}
 bool freeKnown()const{return (known&1)!=0;}
};
// Continuous translational SAT against the portable oriented boxes. Open
// intervals preserve existing non-penetrating edge contact and tangential travel.
struct ContactSweep {bool hit=false,initial=false;double fraction=1;ContactVector normal;int group=-1,targetMass=0;const ContactObstacle* obstacle=nullptr;bool turnOnly=false;int piece=-1;bool mapBoundary=false,pointQuery=false,nativePair=false;int queryPiece=-1;};
struct ContactSweepWindow {
 double enter=-std::numeric_limits<double>::infinity(),exit=std::numeric_limits<double>::infinity();ContactVector normal;
 bool slab(double distance,double speed,double extent,ContactVector axis){
  if(std::abs(speed)<1e-12)return std::abs(distance)<extent;
  double near=(distance-extent)/speed,far=(distance+extent)/speed;if(near>far)std::swap(near,far);
  if(near>enter){enter=near;normal=axis*(speed>0?-1.0:1.0);}exit=std::min(exit,far);return enter<exit;
 }
 ContactSweep result()const{if(enter>=exit||exit<=0||enter>=1)return {};return {true,enter<0,std::max(0.0,enter),normal};}
};
ContactSweep contactSweep(const ContactBox& body,ContactVector delta,const ContactBox& obstacle,bool recoverInitial=false){
 ContactSweepWindow window;const auto d=obstacle.center-body.center;
 if(!window.slab(d.y,delta.y,body.half.y+obstacle.half.y,{0,1,0}))return {};
 for(auto axis:{body.axisX,body.axisZ,obstacle.axisX,obstacle.axisZ}){const double extent=body.half.x*std::abs(body.axisX.dot(axis))+body.half.z*std::abs(body.axisZ.dot(axis))+obstacle.half.x*std::abs(obstacle.axisX.dot(axis))+obstacle.half.z*std::abs(obstacle.axisZ.dot(axis));if(!window.slab(d.dot(axis),delta.dot(axis),extent,axis))return {};}
 auto hit=window.result();if(hit.initial){hit.normal=contactSeparation(body,obstacle).normal;
  // Portable recovery, opt-in and translation only: the minimum separating
  // axis must strictly reduce existing penetration throughout the segment.
  // Each other collider is still queried independently, including new hits.
  if(recoverInitial&&delta.dot(hit.normal)>1e-12)return {};
 }return hit;
}
struct ContactPhysics {
 LiquidRegionKnowledge liquidKnowledge;
 // A partial level can advance supported actors while retaining the other
 // source assemblies as anchored collision participants. Training advances all.
 std::function<bool(int)> integrateGroup;
 bool componentAttraction=false;
 // Promotion runs before integration takes references into body storage.
 // Typed outcomes may queue singleton retirement, never resize that storage.
 std::function<bool(const ContactObstacle&)> activateObstacle;
 std::function<bool(int,int)> contactOutcome;
 // Observation at the actual impulse leaf; never consumes collision response.
 std::function<void(int,int)> bodyImpact;std::function<void(int,const ContactObstacle&)> gridContact;std::function<bool(int,const ContactObstacle&,ContactVector)> sceneryResponse;
 //49d1a0 dispatches class-specific landing audio before generic material audio.
 std::function<bool(int,double)> landingSound;
 std::function<void(int)> bodyPoseChanged;
 //49c440 publishes only a moved member, after its single settling update.
 std::function<void(int,int32_t)> memberPose;
 // External cargo parenting removes body collision without granting protection.
 std::function<bool(int)> bodyCollision;
 bool collidable(int id)const{return c.pieces[id].active&&!protectedParts[id]&&(!bodyCollision||bodyCollision(id));}
 // A typed scene outcome consumes only the actual actor/first solid hit.
 // Callbacks may queue removal, but must not resize body or obstacle storage.
 std::function<bool(int,const ContactSweep&,ContactVector)> sceneContactOutcome;
 // Optional constructor-leaf refinement; preserves unrelated scene contacts.
 std::function<void(int,std::vector<const ContactObstacle*>&)> sceneContactLeaves;
 std::function<void(std::vector<const ContactObstacle*>&)> projectileLeaves;
 // Stationary source parents retain child colliders but own impulse response.
 std::function<const ContactObstacle*(int)> anchoredParent;
 bool resourceDynamics=false;std::vector<int> removals;std::function<int(int)> bodyRetirementUID;
 enum class BodyRetirementResult {Unhandled,Handled,Unresolved};
 std::function<BodyRetirementResult(int,bool)> bodyRetirement;
 std::function<bool(int)> bodyRetirementMark;
 //A source-less external root is admitted by its real actor owner; portable
 //resource/body events still require a nonnegative source identity.
 struct ExternalRetirement {int uid=-1,body=-1,source=-1;};
 std::function<std::vector<ExternalRetirement>(int)> pendingExternalRetirements;
 std::function<void(const ExternalRetirement&)> retireExternal;std::function<void()> externalRetirementsComplete;
 //48c390 publishes a result for every raw UID, including live/empty gaps.
 std::function<void(int,uint8_t)> cleanupResult;uint64_t lifecycleRevision=0;ContactParentBody parentBody;
 std::function<uint32_t(int)> motionRootFlags;std::function<bool(int)> motionRootCompound;std::vector<ContactMotionMode> leafMotion,wrapperMotion;
 std::function<bool(int,ContactVector&)> rootForceOverride;
 std::function<bool(int)> rootVerticalPrepared;
 std::function<bool(int,uint32_t&)> sourceRootForceFlags;
 std::function<void(int)> rootModeInvalidated;
 mutable int nativeSlopeKey=INT32_MIN;mutable std::array<std::array<int32_t,3>,9> nativeSlopeVectors{},nativeSlopeForces{};
 std::function<bool(int)> preserveRootRotation;
 std::function<void(int,int32_t,int32_t,int32_t)> terrainContact;
 std::function<bool(int,ContactVector&)> terrainResponse;
 std::function<bool(int,int,ContactVector)> bodyContactAdmission;
 std::function<bool(int,int,ContactVector,ContactSweep&)> pointGroupContact;
 //A complete source pair owns its backout and response, without consuming it.
 std::function<bool(int,int)> pointPairResponse;
 //Only a complete original independent-root profile opts into49e2c0.
 std::function<bool(int,ContactSceneryProfile&)> sceneryProfile;
 std::function<void(int,int,int32_t)> liquidTransition;
 //A native liquid phase may own feedback while this body remains the motion owner.
 std::function<bool(int)> sourceLiquidContactOwner;
 std::function<void(int)> afterRootContact;
 std::function<void(int,bool)> rootContactVisit;
 using PhysicalRootVisitor=std::function<void(size_t)>;
 std::function<void(const PhysicalRootVisitor&)> sourceRootTraversal;
 //49a360 advances a source root once before49c670's destination contacts.
 //Hosts opt in for roots using the recovered destination pair response.
 std::function<bool(int)> rootPointStep;
 std::function<bool(int,int32_t&)> nativeRootTerrainMinimum;
 ContactMotionMode motion(int id)const{return leafMotion.at(id);}
 bool compoundRoot(int group)const{return motionRootCompound?motionRootCompound(group):c.stacks[group].size()>1;}
 ContactMotionMode& rootMotion(int group){return compoundRoot(group)?wrapperMotion.at(group):leafMotion.at(c.stacks[group].front());}
 ContactMotionMode rootMotion(int group)const{return compoundRoot(group)?wrapperMotion.at(group):leafMotion.at(c.stacks[group].front());}
 void requestRootMotion(int group,bool free){if(motionRootFlags&&!c.stacks[group].empty())rootMotion(group).request(motionRootFlags(group),free);}
 void updateRootMotion(int group){
  if(!motionRootFlags||c.stacks[group].empty())return;auto& mode=rootMotion(group);const int id=c.stacks[group].front();const auto pos=position(id);
  const int32_t y=int32_t(std::llround(pos.y*65536)),minimum=world.parts[id].bounds[2],terrain=world.height(pos.x,pos.z),velocity=int32_t(std::trunc(states[group].velocity.y*65536));uint32_t flags=motionRootFlags(group);
  //Unresolved constructor initialization remains an explicit portable adapter.
  //This sample has identical logical/applied unparented Y until pose migration.
  if(!mode.freeKnown()){if(std::abs(states[group].velocity.y)<.125&&std::abs(pos.y+minimum/65536.0-terrain/65536.0)<.125)mode.request(flags,false);return;}
  if(mode.refresh(flags,y,y,minimum,terrain,velocity)!=ContactMotionMode::NoRequest&&rootModeInvalidated)rootModeInvalidated(group);
 }
 void initializeMotion(){leafMotion.assign(c.pieces.size(),{});wrapperMotion.assign(c.stacks.size(),{});if(!motionRootFlags)return;for(size_t id=0;id<c.pieces.size();id++)if(compoundRoot(c.pieces[id].group))leafMotion[id].request(world.parts[id].flags,false);for(size_t g=0;g<c.stacks.size();g++)updateRootMotion(int(g));}
 bool parented(int group)const{return group>=0&&group==parentBody.group&&parentBody.mass>0&&parentBody.velocity;}
 int responseMass(int group)const{if(parented(group))return parentBody.mass;if(anchoredParent)if(const auto* p=anchoredParent(group))return p->mass;return mass(group);}
 ContactVector responsePosition(int group)const{if(parented(group))return parentBody.position;if(anchoredParent)if(const auto* p=anchoredParent(group))return {p->position[0]/65536.0,p->position[1]/65536.0,p->position[2]/65536.0};return position(c.stacks[group].front());}
 ContactVector responseVelocity(int group)const{if(parented(group))return *parentBody.velocity;if(anchoredParent&&anchoredParent(group))return {};return states[group].velocity;}
 bool activateContact(const ContactSweep& hit){return hit.hit&&hit.obstacle&&activateObstacle&&activateObstacle(*hit.obstacle);}
 //49f470: immersed wrappers lose their first tracks; independent unparented
 // leaves retire without health damage or a combat explosion.
 bool quicksandContact(int id,bool wrapper,int owner,bool parented=false){if(id<0||id>=int(c.pieces.size())||!c.pieces[id].active||protectedParts[id]||(world.parts[id].flags&0x10000000u))return false;const auto point=position(id);if(point.x<0||point.z<0||point.x>=world.dimension||point.z>=world.dimension)return false;const auto& cell=world.cells[world.cell(point.x,point.z)];if(cell.type!=6||!cell.water||int64_t(std::llround(point.y*65536))+world.parts[id].bounds[2]>=cell.water)return false;
  if(wrapper){liquidKnowledge.observe(world.liquidRegion(point.x,point.z),owner);return c.pieces[id].entityType==0&&c.pieces[id].kind==0&&retireDamagedMember(id);}return !parented&&c.stacks[c.pieces[id].group].size()==1&&retireSingleton(id);
 }
 //480190 marks actor flag0x10 unconditionally; scripted removal bypasses damage
 // protection, while both routes share the existing deferred body cleanup.
 bool queueBodyRetirement(int id,bool scripted){if(id<0||id>=int(c.pieces.size())||!c.pieces[id].active||(protectedParts[id]&1)||(!scripted&&protectedParts[id]))return false;if(bodyRetirementMark&&!bodyRetirementMark(id))return false;protectedParts[id]|=1;removals.push_back(id);return true;}
 bool retireSingleton(int id){return id>=0&&id<int(c.pieces.size())&&c.pieces[id].active&&c.stacks[c.pieces[id].group].size()==1&&queueBodyRetirement(id,false);}
 bool retireDamagedMember(int id){return queueBodyRetirement(id,false);}
 bool retireScriptedMember(int id){return queueBodyRetirement(id,true);}
 // 49c440: top-down vertical member motion continues inside a surviving tank.
 // These local velocities are distinct from the wrapper's world velocity.
 //4227b0 accepts a spilled float and FISTP rounds nearest/even; integer
 //FILD operands stay exact until that call boundary. Invalid yields80000000.
 static int stackInteger(long double value){return nativeFloatCallInteger(value);}
 static int stackDamping(int velocity){return stackInteger(static_cast<long double>(velocity)*.9750061f);}
 static void stackExchange(int massA,int& a,int massB,int& b){
  const int momentumA=stackInteger(static_cast<long double>(a)*massA/65536.0L),momentumB=stackInteger(static_cast<long double>(b)*massB/65536.0L);const int total=int32_t(uint32_t(massA)+uint32_t(massB)),momentum=int32_t(uint32_t(momentumA)+uint32_t(momentumB));const int average=total?stackInteger(static_cast<long double>(momentum)/total*65536.0L):INT32_MIN,shared=stackInteger(static_cast<long double>(average)*1.5L);a=int32_t(uint32_t(shared)-uint32_t(stackInteger(static_cast<long double>(a)*.5L)));b=int32_t(uint32_t(shared)-uint32_t(stackInteger(static_cast<long double>(b)*.5L)));
 }
 bool stackUnsettled(int group)const{const auto& members=c.stacks[group];for(size_t i=1;i<members.size();i++){const auto& part=c.pieces[members[i]];const auto& below=c.pieces[members[i-1]];if(part.stackVelocity||std::lround(part.stackOffsetY*65536)+part.minY!=std::lround(below.stackOffsetY*65536)+below.maxY)return true;}return false;}
 //49c440 invokes484fd0 only when the integrated local velocity was nonzero,
 //including a collision that subsequently clamps that velocity to zero. A native
 //pose caller owns translation composition; compatibility callers retain theirs.
 //The native physical actor clock has already admitted this root. Portable
 //movement eligibility belongs only to the compatibility wrapper below.
 void settleActiveGroupMembers(size_t group,const std::function<void(int,int32_t)>& localPose={}){if(group>=c.stacks.size())return;const auto& members=c.stacks[group];if(members.size()<2)return;const int root=members.front();c.pieces[root].stackVelocity=0;
   for(int i=int(members.size())-1;i>0;i--){const int id=members[i],lower=members[i-1];auto& part=c.pieces[id];auto& below=c.pieces[lower];int offset=int(std::lround(part.stackOffsetY*65536));const int floor=int(std::lround(below.stackOffsetY*65536))+below.maxY;auto& velocity=part.stackVelocity;velocity=stackDamping(velocity);if(offset+part.minY!=floor)velocity-=8192;offset+=velocity;const bool moved=velocity!=0;
    if(velocity<0&&offset+part.minY<floor){offset=floor-part.minY;if(i<2)velocity=(-velocity)>>2;else stackExchange(world.parts[id].mass,velocity,world.parts[lower].mass,below.stackVelocity);if(velocity>0&&velocity<8192)velocity=0;}
    else if(velocity>0&&i+1<int(members.size())){auto& above=c.pieces[members[i+1]];const int ceiling=int(std::lround(above.stackOffsetY*65536))+above.minY;if(offset+part.maxY>ceiling){offset=ceiling-part.maxY;stackExchange(world.parts[id].mass,velocity,world.parts[members[i+1]].mass,above.stackVelocity);}}
    part.stackOffsetY=offset/65536.0;if(!moved)continue;if(localPose){localPose(id,offset);continue;}if(memberPose)memberPose(id,offset);const auto& base=c.pieces[root];const auto local=transformPartVector(0,part.stackOffsetY,0,base.pitch,base.turn*256+base.spinYaw,base.roll);const auto point=position(root)+ContactVector{local[0],local[1],local[2]};part.x=int(std::floor(point.x));part.z=int(std::floor(point.z));part.offsetX=quant(point.x-part.x);part.offsetZ=quant(point.z-part.z);part.y=quant(point.y);
   }

 }
 void settleGroupMembers(size_t group,int held=-1,const std::function<void(int,int32_t)>& localPose={}){if(group>=c.stacks.size()||c.stacks[group].size()<2||!integrates(int(group))||(held>=0&&c.pieces[held].group==int(group)))return;settleActiveGroupMembers(group,localPose);}
 void settleMembers(int held=-1){for(size_t group=0;group<c.stacks.size();group++)settleGroupMembers(group,held);}
 void flushRemovals(){
  if(cleanupResult&&!bodyRetirementUID)throw std::runtime_error("Missing source cleanup UID reader");
  int nextResultUID=0;const auto clearResultGap=[&](int end){if(cleanupResult)while(nextResultUID<end)cleanupResult(nextResultUID++,0);};
  const auto external=pendingExternalRetirements?pendingExternalRetirements(-1):std::vector<ExternalRetirement>{};
  if(removals.empty()&&external.empty()){clearResultGap(512);if(externalRetirementsComplete)externalRetirementsComplete();return;}
  //48c390 walks ascending raw actor UIDs across storage owners. Admit the
  //whole batch before releasing a body, static resource or private owner.
  if(!external.empty()&&(!bodyRetirementUID||!retireExternal||!externalRetirementsComplete))throw std::runtime_error("Missing external retirement owner");
  struct Entry {int uid,body,source;bool external=false,merged=false;};std::vector<Entry> plan;
  for(int body:removals){const int uid=bodyRetirementUID?bodyRetirementUID(body):-1;if(bodyRetirementUID&&(uid<0||uid>=512))throw std::runtime_error("Unknown deferred body retirement UID");plan.push_back({uid,body,-1,false,false});}
  for(const auto& e:external){if(e.uid<0||e.uid>=512||e.source< -1||(e.source<0&&e.body!=-1)||e.body< -1||(e.body>=0&&bodyRetirementUID(e.body)!=e.uid))throw std::runtime_error("Unknown external retirement UID");plan.push_back({e.uid,e.body,e.source,true,false});}
  if(bodyRetirementUID){std::stable_sort(plan.begin(),plan.end(),[](const auto& a,const auto& b){return a.uid<b.uid;});std::vector<Entry> unique;for(const auto& e:plan){if(!unique.empty()&&unique.back().uid==e.uid){auto& previous=unique.back();if(previous.body<0||previous.body!=e.body||previous.external==e.external||previous.merged)throw std::runtime_error("Aliased deferred retirement UID");previous.merged=true;previous.source=e.source;}else unique.push_back(e);}plan=std::move(unique);}
  for(const auto& entry:plan)if(entry.body>=0&&bodyRetirement&&bodyRetirement(entry.body,true)==BodyRetirementResult::Unresolved)throw std::runtime_error("Unresolved native body retirement admission");
  std::vector<int> groups;
  std::vector<int> consumed;
  for(size_t visit=0;visit<plan.size();visit++){const auto e=plan[visit];clearResultGap(e.uid);if(e.body<0)retireExternal({e.uid,e.body,e.source});else{const int id=e.body,group=c.pieces[id].group;if(std::find(groups.begin(),groups.end(),group)==groups.end())groups.push_back(group);const auto result=bodyRetirement?bodyRetirement(id,false):BodyRetirementResult::Unhandled;if(result==BodyRetirementResult::Unresolved)throw std::runtime_error("Native body retirement lost actual cleanup ownership");if(result==BodyRetirementResult::Unhandled)c.remove(id);else if(c.pieces[id].active)throw std::runtime_error("Native body retirement did not consume admitted body");consumed.push_back(id);}
   if(cleanupResult){cleanupResult(e.uid,1);nextResultUID=e.uid+1;}
   //48c390 rereads later UIDs after a wrapper destructor marks children.
   //Earlier UIDs retain their mark for the next pass; never discard them.
   if(bodyRetirementUID)for(int body:removals){if(std::find(consumed.begin(),consumed.end(),body)!=consumed.end()||std::any_of(plan.begin(),plan.end(),[&](const auto& entry){return entry.body==body;}))continue;const int uid=bodyRetirementUID(body);if(uid<0||uid>=512)throw std::runtime_error("Unknown newly marked retirement UID");if(uid<=e.uid)continue;if(std::any_of(plan.begin(),plan.end(),[&](const auto& entry){return entry.uid==uid;}))throw std::runtime_error("Aliased newly marked retirement UID");plan.push_back({uid,body,-1,false,false});std::stable_sort(plan.begin()+visit+1,plan.end(),[](const auto& a,const auto& b){return a.uid<b.uid;});}
   //48c390 rereads later global slots after each destructor/area response.
   //Earlier newly marked actors remain pending for the next shared pass.
   if(pendingExternalRetirements)for(const auto& next:pendingExternalRetirements(e.uid)){if(next.uid<=e.uid||next.uid>=512||next.source< -1||(next.source<0&&next.body!=-1)||next.body< -1||(next.body>=0&&bodyRetirementUID(next.body)!=next.uid))throw std::runtime_error("Unknown newly marked external retirement UID");auto found=std::find_if(plan.begin()+visit+1,plan.end(),[&](const auto& item){return item.uid==next.uid;});if(found!=plan.end()){if(found->external){if(found->body!=next.body||found->source!=next.source)throw std::runtime_error("Aliased live external retirement UID");}else{if(found->body<0||found->body!=next.body||(found->merged&&found->source!=next.source))throw std::runtime_error("Aliased newly marked external retirement UID");found->merged=true;found->source=next.source;}}else{plan.push_back({next.uid,next.body,next.source,true,false});std::stable_sort(plan.begin()+visit+1,plan.end(),[](const auto& a,const auto& b){return a.uid<b.uid;});}}
  }
  clearResultGap(512);
  for(int group:groups){auto& members=c.stacks[group];states[group]={};driven[group]=0;driveVelocity[group]={};if(members.empty())continue;
   // 48a350 retains a wrapper while any adjacent tracks/engine or
   // engine/weapon pair remains;48a410 releases the others independently.
   bool valid=false;for(size_t i=1;i<members.size();i++){const int a=c.pieces[members[i-1]].kind,b=c.pieces[members[i]].kind;valid|=(a==0&&b==1)||(a==1&&b==2);}
   const double baseOffset=c.pieces[members.front()].stackOffsetY;
   if(valid){for(int id:members){c.pieces[id].stackOffsetY-=baseOffset;c.pieces[id].airborne=true;}states[group].moving=true;requestRootMotion(group,true);}
   else{const auto detached=members;members.clear();for(int id:detached){auto& part=c.pieces[id];part.group=c.homeGroup(id);part.clearGraphicFeedback();part.stackOffsetY=0;part.airborne=true;c.stacks[part.group]={id};states[part.group]={};states[part.group].moving=true;driven[part.group]=0;driveVelocity[part.group]={};requestRootMotion(part.group,true);}if(c.groupChanged)c.groupChanged(group,-1);}
  }removals.erase(std::remove_if(removals.begin(),removals.end(),[&](int body){return std::find(consumed.begin(),consumed.end(),body)!=consumed.end();}),removals.end());if(externalRetirementsComplete)externalRetirementsComplete();lifecycleRevision++;
 }
 bool integrates(int group)const{return !integrateGroup||integrateGroup(group);}
 std::vector<ContactObstacle> protectionShells;std::vector<uint8_t> protectedParts;std::vector<bool> protectedObstacles;std::vector<uint8_t> obstacleAlive;
 //Canonical angular dispatch can use the existing body pose without a second motion owner.
 std::function<bool(int,ContactVector,bool,int)> angularUpdate;
 std::function<bool(int,int)> assemblySoundAllowed;std::function<int(int,int)> nativeAssemblyContact;WorldSoundSink sound;const std::array<uint16_t,128>* alignmentAtan=nullptr;ContactWorld world;Components& c;TrainingSession& training;Interactions& interactions;std::deque<ContactState> states;std::vector<uint8_t> driven;std::vector<ContactVector> driveVelocity;std::vector<uint8_t> angularVisible;uint32_t randomState=0;bool tutorial=false;int contacts=0,entries=0,exits=0;std::string status="Contact physics ready";
 ContactPhysics(ContactWorld w,Components& components,TrainingSession& session,Interactions& i):world(std::move(w)),c(components),training(session),interactions(i){liquidKnowledge.reset(world.liquidRegionCount);if(!world.simulationReady)throw std::runtime_error("Level contact coverage/activation incomplete; simulation disabled");if(world.parts.size()!=c.pieces.size())throw std::runtime_error("Contact/component count mismatch");reset();}
 void reset(){removals.clear();protectionShells.clear();protectedParts.assign(c.pieces.size(),0);protectedObstacles.clear();obstacleAlive.assign(world.obstacles.size(),1);states.assign(c.stacks.size(),{});driven.assign(c.stacks.size(),0);driveVelocity.assign(c.stacks.size(),{});angularVisible.assign(c.pieces.size(),1);randomState=0;contacts=entries=exits=0;status="Contact physics reset";initializeMotion();}
 //Part rows and independent group motion rows have separate lifetimes.
 void syncGroupStorage(){states.resize(c.stacks.size());driven.resize(c.stacks.size());driveVelocity.resize(c.stacks.size());wrapperMotion.resize(c.stacks.size());}
 void appendBody(ContactPart body){
  if(world.parts.size()+1!=c.pieces.size()||leafMotion.size()!=world.parts.size())throw std::runtime_error("Invalid runtime contact registration order");
  world.parts.push_back(body);protectedParts.push_back(0);angularVisible.push_back(1);leafMotion.emplace_back();syncGroupStorage();updateRootMotion(c.pieces.back().group);
 }
 int random(){randomState=randomState*0x41c64e6bu+0x3039;return int(randomState>>16)&0x7fff;}
 static double quant(double v){return std::trunc(float(v*65536))/65536.0;}
 ContactVector position(int id)const{const auto& p=c.pieces.at(id);return {p.x+p.offsetX,p.y,p.z+p.offsetZ};}
 // 41fc20: x/y temporarily rounded to float, extended sum, fixed-point
 // scale, integer square root, then <<8. Guard unsupported overflow.
 static int componentDistance(ContactVector delta){
  const int64_t x=std::llround(delta.x*65536),y=std::llround(delta.y*65536),z=std::llround(delta.z*65536);
  const long double squared=(x*static_cast<long double>(float(x))+y*static_cast<long double>(float(y))+z*static_cast<long double>(z))/65536;
  if(squared>=std::numeric_limits<int>::max())return std::numeric_limits<int>::max();
  return int(std::sqrt(static_cast<double>(int(squared))))*256;
 }
 int attractComponent(int id,int held=-1){
  const auto& p=c.pieces.at(id);const int group=p.group;auto& state=states[group];state.attracted=false;
  if(!componentAttraction||id==held||!p.active||p.entityType!=0||c.stacks[group].size()!=1||!p.airborne||!state.moving||state.grounded||(p.state&8)||protectedParts[id]||!integrates(group))return -1;
  const auto origin=position(id);const double bottom=origin.y+world.parts[id].bounds[2]/65536.0;int best=0x7fff0000,target=-1;ContactVector velocity;
  // Stable registry order resolves distance ties; the original uses spatial
  // bucket/list order. No unrelated entity adapter is made active here.
  for(size_t other=0;other<c.stacks.size();other++){
   const int top=c.attractionTarget(id,int(other));if(top<0||protectedParts[top]||protectedParts[c.stacks[other].front()]||(held>=0&&c.pieces[held].group==int(other)))continue;
   const auto lower=position(top);const double height=lower.y+world.parts[top].bounds[3]/65536.0;if(height>bottom)continue;
   ContactVector delta{lower.x-origin.x,0,lower.z-origin.z};const int limit=(delta.x>0&&delta.z>0)||(delta.x<0&&delta.z<0)?3*65536:2*65536;
   if(componentDistance(delta)>=limit)continue;delta.y=height-bottom;const int distance=componentDistance(delta);if(distance>=best)continue;
   best=distance;target=top;auto half=[](double n){return int64_t(std::llround(n*65536))/2/65536.0;};velocity={half(delta.x),half(delta.y),half(delta.z)};
  }
  if(target>=0){state.velocity=velocity;state.attracted=true;}return target;
 }
 void translate(int group,ContactVector delta){for(int id:c.stacks.at(group)){auto& p=c.pieces[id];auto n=position(id)+delta;p.x=int(std::floor(n.x));p.z=int(std::floor(n.z));p.offsetX=quant(n.x-p.x);p.offsetZ=quant(n.z-p.z);p.y=quant(n.y);}if(bodyPoseChanged)for(int id:c.stacks.at(group))bodyPoseChanged(id);}
 ContactBox box(int id,ContactVector delta={})const{const auto& p=c.pieces.at(id);return contactBounds(position(id)+delta,world.parts.at(id).bounds,p.yaw+p.turn*256+p.spinYaw);}
 ContactBox box(const ContactObstacle& o)const{return contactBounds({o.position[0]/65536.0,o.position[1]/65536.0,o.position[2]/65536.0},o.bounds,o.yaw);}
 bool solid(const ContactObstacle& o)const{return o.kind==2?interactions.gates.at(o.gate).solid:(o.flags&4)!=0;}
 // Protected children lose solidity; their separate wrappers own collision.
 std::vector<const ContactObstacle*> collisionObstacles(int group)const{
  std::vector<const ContactObstacle*> out;out.reserve(32+protectionShells.size());
  for(size_t i=0;i<world.obstacles.size();i++){const auto& o=world.obstacles[i];if(o.kind==4||(i<obstacleAlive.size()&&!obstacleAlive[i])||!solid(o)||(i<protectedObstacles.size()&&protectedObstacles[i]))continue;out.push_back(&o);}
  for(const auto& o:protectionShells){if(!solid(o))continue;if(group>=0&&o.kind==4&&o.protectedPiece>=0&&o.protectedPiece<int(c.pieces.size())&&std::find(c.stacks.at(group).begin(),c.stacks.at(group).end(),o.protectedPiece)!=c.stacks.at(group).end())continue;out.push_back(&o);}
  if(sceneContactLeaves)sceneContactLeaves(group,out);return out;
 }
 // Portable scene sweep for a compound body not stored as tank pieces.
 // worldSweep adds terrain and boundaries. Complete loose-root profiles
 // use49e2c0 below; other scenery retains its existing conservative adapter.
 using SweepAdmission=std::function<bool(int,const ContactObstacle*)>;
 using ObstacleAdmission=std::function<bool(const ContactObstacle*)>;
 bool sourceSceneryContact(int group,ContactVector offset,ContactSweep& result,const SweepAdmission& admit={})const{
  ContactSceneryProfile profile;if(!sceneryProfile||group<0||group>=int(c.stacks.size())||c.stacks[group].size()!=1||!sceneryProfile(group,profile))return false;
  const int id=c.stacks[group].front();const auto point=position(id)+offset;const NativeSceneryPointQuery::Point center{int32_t(std::llround(point.x*65536)),int32_t(std::llround(point.y*65536)),int32_t(std::llround(point.z*65536))};NativeSceneryPointQuery::Bounds worldBounds;
  for(int axis=0;axis<3;axis++)for(int end=0;end<2;end++)worldBounds[axis*2+end]=NativeSceneryPointQuery::add(center[axis],profile.bounds[axis*2+end]);
  const auto cells=NativeSceneryPointQuery::window(worldBounds,world.dimension,world.dimension);int first=INT_MAX;result={};
  for(size_t i=0;i<world.obstacles.size();i++){const auto& o=world.obstacles[i];if(o.kind!=4||i>=obstacleAlive.size()||!obstacleAlive[i]||(admit&&!admit(-1,&o)))continue;
   const int x=o.position[0]/65536,z=o.position[2]/65536;if(x<cells[0]||x>cells[1]||z<cells[2]||z>cells[3])continue;
   const int key=x*world.dimension+z;if(key>=first||!NativeSceneryPointQuery::overlap(profile.nativeClass,center,profile.radius,worldBounds[2],x,z,NativeSceneryPointQuery::add(o.position[1],o.bounds[3])))continue;
   first=key;result.hit=true;result.fraction=1;result.normal=ContactVector{point.x-o.position[0]/65536.0,0,point.z-o.position[2]/65536.0}.unit();result.obstacle=&o;result.targetMass=o.mass;
  }
  return true;
 }
 std::function<bool(int,const ContactObstacle&,ContactVector,ContactSweep&)> pointObstacleContact;
 ContactSweep sceneSweep(const ContactBox& body,ContactVector delta,int excludedGroup=-1,bool recoverInitial=false,bool projectile=false,const SweepAdmission& admit={},const ObstacleAdmission& obstacleAdmit={})const{
  ContactSweep result;auto consider=[&](ContactSweep hit){if(hit.hit&&(!result.hit||hit.fraction<result.fraction))result=hit;};
  auto obstacles=collisionObstacles(excludedGroup);if(projectile&&projectileLeaves)projectileLeaves(obstacles);
  for(const auto* obstacle:obstacles){if((admit&&!admit(-1,obstacle))||(obstacleAdmit&&!obstacleAdmit(obstacle)))continue;if(!projectile&&!admit&&pointObstacleContact&&excludedGroup>=0&&excludedGroup<int(c.stacks.size())&&!c.stacks[excludedGroup].empty()){ContactSweep point;const auto offset=body.center-box(c.stacks[excludedGroup].front()).center+delta;if(pointObstacleContact(excludedGroup,*obstacle,offset,point)){consider(point);continue;}}auto hit=contactSweep(body,delta,box(*obstacle),recoverInitial);hit.targetMass=obstacle->mass;hit.obstacle=obstacle;consider(hit);}
  for(size_t group=0;group<c.stacks.size();group++){if(int(group)==excludedGroup)continue;if(!admit&&pointGroupContact&&excludedGroup>=0&&excludedGroup<int(c.stacks.size())&&!c.stacks[excludedGroup].empty()){ContactSweep point;const auto offset=body.center-box(c.stacks[excludedGroup].front()).center+delta;if(pointGroupContact(excludedGroup,int(group),offset,point)){consider(point);continue;}}for(int id:c.stacks[group])if(collidable(id)&&(!admit||admit(id,nullptr))){auto hit=contactSweep(body,delta,box(id),recoverInitial);if(hit.hit&&bodyContactAdmission){ContactVector offset=delta*hit.fraction;if(excludedGroup>=0&&excludedGroup<int(c.stacks.size())&&!c.stacks[excludedGroup].empty())offset=offset+body.center-box(c.stacks[excludedGroup].front()).center;if(!bodyContactAdmission(excludedGroup,id,offset))continue;}hit.group=int(group);hit.piece=id;hit.targetMass=responseMass(int(group));consider(hit);}}
  //49e2c0 is a destination-point query. Keep unrelated swept solids above,
  //but do not replace its original loose-body envelope with a box diagonal.
  if(!projectile&&excludedGroup>=0&&excludedGroup<int(c.stacks.size())&&c.stacks[excludedGroup].size()==1){ContactSweep grid;const auto offset=body.center-box(c.stacks[excludedGroup].front()).center+delta;if(sourceSceneryContact(excludedGroup,offset,grid,admit)){consider(grid);return result;}}
  const double radius=std::sqrt(body.half.dot(body.half))+.5,extentX=std::abs(body.axisX.x)*body.half.x+std::abs(body.axisZ.x)*body.half.z,extentZ=std::abs(body.axisX.z)*body.half.x+std::abs(body.axisZ.z)*body.half.z;
  for(size_t i=0;i<world.obstacles.size();i++){
   const auto& o=world.obstacles[i];if(o.kind!=4||!obstacleAlive[i]||(admit&&!admit(-1,&o)))continue;
   const double dx=body.center.x-o.position[0]/65536.0,dz=body.center.z-o.position[2]/65536.0,top=(o.position[1]+o.bounds[3])/65536.0,bottom=body.center.y-body.half.y;
   ContactSweepWindow window;if(!window.slab(-dx,delta.x,extentX+1,{1,0,0})||!window.slab(-dz,delta.z,extentZ+1,{0,0,1}))continue;
   if(std::abs(delta.y)<1e-12){if(bottom>=top)continue;}else if(delta.y>0)window.exit=std::min(window.exit,(top-bottom)/delta.y);else{const double near=(top-bottom)/delta.y;if(near>window.enter){window.enter=near;window.normal={0,1,0};}}
   const double speed=delta.x*delta.x+delta.z*delta.z,dot=dx*delta.x+dz*delta.z,offset=dx*dx+dz*dz-radius*radius;
   if(speed<1e-24){if(offset>=0)continue;}else{const double discriminant=dot*dot-speed*offset;if(discriminant<=0)continue;const double near=(-dot-std::sqrt(discriminant))/speed,far=(-dot+std::sqrt(discriminant))/speed;if(near>window.enter){window.enter=near;window.normal=ContactVector{dx+delta.x*near,0,dz+delta.z*near}.unit();}window.exit=std::min(window.exit,far);}
   auto hit=window.result();if(hit.initial){hit.normal=ContactVector{dx,0,dz}.unit();
    if(recoverInitial){
     const double radial=std::hypot(dx,dz);double depth=radius-radial;ContactVector normal=radial>1e-12?hit.normal:ContactVector{};
     for(const auto& separation:{ContactSeparation{{dx>0?1.0:-1.0,0,0},extentX+1-std::abs(dx)},ContactSeparation{{0,0,dz>0?1.0:-1.0},extentZ+1-std::abs(dz)},ContactSeparation{{0,1,0},top-bottom}})if(separation.distance<depth){depth=separation.distance;normal=separation.normal;}
     // At the circle's center there is no established outward radial axis.
     if(delta.dot(normal)>1e-12)continue;
    }
   }hit.targetMass=o.mass;hit.obstacle=&o;consider(hit);
  }
  return result;
 }
 bool sceneClear(const ContactBox& body,int excludedGroup=-1)const{return !sceneSweep(body,{},excludedGroup).hit;}
 // Source height() is piecewise constant on 1/32-unit sample columns. Sweep
 // those columns exactly, pruning entire tiles below the swept body's bottom.
 // This is the portable height field, not a recovered original triangle solver.
 ContactSweep worldSweep(const ContactBox& body,ContactVector delta,int excludedGroup=-1,bool recoverInitial=false,bool projectile=false,bool groundFollowing=false,const SweepAdmission& admit={},bool includeMapBounds=true,const ObstacleAdmission& obstacleAdmit={},bool mapOnly=false)const{
  auto result=mapOnly?ContactSweep{}:sceneSweep(body,delta,excludedGroup,recoverInitial,projectile,admit,obstacleAdmit);auto consider=[&](ContactSweep hit){if(hit.hit&&(!result.hit||hit.fraction<result.fraction))result=hit;};
  const double ex=std::abs(body.axisX.x)*body.half.x+std::abs(body.axisZ.x)*body.half.z,ez=std::abs(body.axisX.z)*body.half.x+std::abs(body.axisZ.z)*body.half.z;
  // Existing boundary overlap permits tangent/falling motion during recovery.
  // Blocking zero normal speed traps a rotated load outside a corner forever.
  // Movement that worsens any boundary penetration still refuses at fraction0.
  if(includeMapBounds)for(auto boundary:{std::array<double,4>{body.center.x-ex,delta.x,1,0},{world.dimension-1-body.center.x-ex,-delta.x,-1,0},{body.center.z-ez,delta.z,0,1},{world.dimension-1-body.center.z-ez,-delta.z,0,-1}}){const double distance=boundary[0],speed=boundary[1];if(distance<0){if(!recoverInitial||speed<0){ContactSweep hit{true,true,0,{boundary[2],0,boundary[3]}};hit.mapBoundary=true;consider(hit);}}else if(speed<0&&distance+speed<0){ContactSweep hit{true,false,distance/-speed,{boundary[2],0,boundary[3]}};hit.mapBoundary=true;consider(hit);}}
  if(mapOnly||groundFollowing)return result; //49af60 supplies terrain height; scene/bounds remain swept.
  //49d9b0 samples class20 and migrated boulders at the applied destination.
  //49c670 visits pair/scenery before strict terrain penetration; a swept
  //floor fraction0 must not cancel their full lateral root integration.
  //Terrain sample-column sides must not become walls or consume restitution.
  if(!projectile&&excludedGroup>=0&&excludedGroup<int(c.stacks.size())&&c.stacks[excludedGroup].size()==1&&!parented(excludedGroup)){const int id=c.stacks[excludedGroup].front();const bool nativeBoulder=rootPointStep&&rootPointStep(excludedGroup)&&c.pieces[id].entityType==9&&c.pieces[id].variant==0;if(c.pieces[id].entityType==20||nativeBoulder){const auto point=position(id)+(body.center-box(id).center)+delta;const bool terrainEnabled=!nativeBoulder||!motionRootFlags||(motionRootFlags(excludedGroup)&2u);if(terrainEnabled&&point.y+world.parts[id].bounds[2]/65536.0<world.height(point.x,point.z)/65536.0)consider(ContactSweep{true,false,1,{0,1,0}});return result;}}
  //49d9b0/49d1a0 observes independent components and ordinary class9
  //boulder/sheep terrain at actor X/Z plus nominal lower Y.
  //A footprint sweep can perch a tumbling body above its ground-mode sample
  //forever. Keep full scene/boundary geometry; sweep the native terrain point,
  //including prospective query poses. Class2 uses its own saved common
  //minimum from the live wrapper, not its rotated tread envelope. Other
  //resource classes stay separate.
  ContactBox terrainBody=body;if(!projectile&&excludedGroup>=0&&excludedGroup<int(c.stacks.size())&&!c.stacks[excludedGroup].empty()&&!parented(excludedGroup)){const int id=c.stacks[excludedGroup].front();const auto& part=c.pieces[id];int32_t minimum=world.parts[id].bounds[2];const bool independent=c.stacks[excludedGroup].size()==1;const bool nativeTank=!independent&&nativeRootTerrainMinimum&&nativeRootTerrainMinimum(excludedGroup,minimum);if(nativeTank||(independent&&(part.entityType==0||(part.entityType==9&&(part.variant==0||part.variant==4))))){const auto offset=body.center-box(id).center;const auto point=position(id)+offset;terrainBody={{point.x,point.y+minimum/65536.0,point.z},{0,0,0},{1,0,0},{0,0,1}};}}
  const double terrainX=std::abs(terrainBody.axisX.x)*terrainBody.half.x+std::abs(terrainBody.axisZ.x)*terrainBody.half.z,terrainZ=std::abs(terrainBody.axisX.z)*terrainBody.half.x+std::abs(terrainBody.axisZ.z)*terrainBody.half.z;
  const double minX=std::min(terrainBody.center.x,terrainBody.center.x+delta.x)-terrainX,maxX=std::max(terrainBody.center.x,terrainBody.center.x+delta.x)+terrainX,minZ=std::min(terrainBody.center.z,terrainBody.center.z+delta.z)-terrainZ,maxZ=std::max(terrainBody.center.z,terrainBody.center.z+delta.z)+terrainZ;
  const double bottom=std::min(terrainBody.center.y,terrainBody.center.y+delta.y)-terrainBody.half.y;
  std::array<int,47> maxima;maxima.fill(std::numeric_limits<int>::min());
  for(int x=std::max(0,int(std::floor(minX)));x<=std::min(world.dimension-2,int(std::floor(maxX)));x++)for(int z=std::max(0,int(std::floor(minZ)));z<=std::min(world.dimension-2,int(std::floor(maxZ)));z++){
   const auto& cell=world.cells.at(x*world.dimension+z);auto& maximum=maxima.at(cell.shape);if(maximum==std::numeric_limits<int>::min()){const auto first=world.samples.begin()+cell.shape*1024;maximum=*std::max_element(first,first+1024);}
   if((cell.base*0x3144+maximum)/65536.0<=bottom)continue;
   const int firstX=std::max(0,int(std::floor((minX-x)*32))),lastX=std::min(31,int(std::floor((maxX-x)*32))),firstZ=std::max(0,int(std::floor((minZ-z)*32))),lastZ=std::min(31,int(std::floor((maxZ-z)*32)));
   for(int sx=firstX;sx<=lastX;sx++)for(int sz=firstZ;sz<=lastZ;sz++){
    const double height=(cell.base*0x3144+world.samples.at(cell.shape*1024+sx*32+sz))/65536.0;if(height<=bottom)continue;
    const ContactBox column{{x+(sx+.5)/32.0,(height-32768)/2,z+(sz+.5)/32.0},{1/64.0,(height+32768)/2,1/64.0},{1,0,0},{0,0,1}};
    // A sample column's narrow sides are not independent terrain walls.
    // Upward travel strictly reduces roof penetration in an existing column;
    // columns first entered later in the segment still perform the full sweep.
    if(recoverInitial&&delta.y>1e-12&&contactOverlap(terrainBody,column))continue;
    consider(contactSweep(terrainBody,delta,column,recoverInitial));
   }
  }
  return result;
 }
 int mass(int group)const{int n=0;for(int id:c.stacks[group])n+=world.parts[id].mass;return n;}
 bool owned(int group)const{return c.stacks[group].size()>1&&std::any_of(c.stacks[group].begin(),c.stacks[group].end(),[&](int id){return c.pieces[id].kind==3;});}
 void launch(int id,ContactVector velocity={}){int group=c.pieces.at(id).group;states[group].velocity=velocity;states[group].moving=true;states[group].grounded=false;states[group].treeSliding=false;requestRootMotion(group,true);for(int member:c.stacks[group])c.pieces[member].airborne=true;}
 void forget(int id){states.at(c.pieces.at(id).group)={};}
 bool moving(int id)const{return c.pieces.at(id).active&&states.at(c.pieces.at(id).group).moving;}
 int submergedCount()const{int n=0;for(size_t i=0;i<states.size();i++)if(!c.stacks[i].empty()&&states[i].submerged)n++;return n;}
 //46a600/40be50/40bb30: default acid3 is blended; other liquids clip
 // immersed polygon models at the unanimated world surface. Sprites have
 // their separate native path and are deliberately excluded here.
 double modelClipPlane(int id)const{const double none=-std::numeric_limits<double>::infinity();if(id<0||id>=int(c.pieces.size())||id>=int(world.parts.size()))return none;const auto& body=c.pieces[id];if(!body.active||body.entityType==20||body.group<0||body.group>=int(states.size())||!states[body.group].submerged)return none;const auto p=position(id);const auto& cell=world.cells.at(world.cell(p.x,p.z));if(cell.type<0||cell.type>6||cell.type==3||!cell.water)return none;return cell.water/65536.0-p.y;}
 //49a3c0 wakes buoyancy during forces;49dad0 resolves free/ground state before
 //49dcf0 refreshes immersion. Post-contact immersion must not undo that landing.
 void water(int group,bool wakeBuoyancy=true){if(c.stacks[group].empty())return;int id=c.stacks[group].front();auto p=position(id);auto& state=states[group];const auto& cell=world.cells.at(world.cell(p.x,p.z));bool sub=cell.water!=0&&cell.type!=7&&p.y+world.parts[id].bounds[2]/65536.0<cell.water/65536.0;const bool nativeLiquid=sourceLiquidContactOwner&&sourceLiquidContactOwner(group);if(sub&&!state.submerged){if(!nativeLiquid)worldSound(sound,4,cell.type==1?21:cell.type==0||cell.type==3?20:19,p.x,p.y,p.z);entries++;status="Entered water - loose parts remain recoverable";}if(!sub&&state.submerged){exits++;status="Left water";}const bool changed=sub!=state.submerged;if(sub)state.liquidMaterial=uint8_t(cell.type);state.submerged=sub;if(changed&&!nativeLiquid&&liquidTransition)liquidTransition(group,state.liquidMaterial,cell.water);if(wakeBuoyancy&&sub&&liquidLift(group)>0){state.moving=true;state.grounded=false;requestRootMotion(group,true);for(int member:c.stacks[group])c.pieces[member].airborne=true;}}
 void impactSound(int group,double speed,double threshold,int target=-1){if(c.stacks[group].size()!=1||speed<=threshold||speed<7500/65536.0)return;const int root=c.stacks[group].front(),leaf=target>=0?target:root;const auto& part=c.pieces.at(leaf);const auto p=position(root);if(part.entityType<2)worldSound(sound,4,26,p.x,p.y,p.z,80);else if(part.entityType==9){if(part.variant==4)sheepContactSound(sound,38,p.x,p.y,p.z,80);else worldSound(sound,4,25,p.x,p.y,p.z,80);}}
 //49ee20: seven liquid resistances, independent from ground materials.
 static int liquidResistance(int type){return type==0||type==2||type==5?0x3333:0x1999;}
 int liquidLift(int group)const{if(group<0||group>=int(c.stacks.size())||c.stacks[group].empty())return 0;const int id=c.stacks[group].front();const uint32_t flags=motionRootFlags?motionRootFlags(group):world.parts[id].flags;if(!(flags&0x4000000u)||!states[group].submerged)return 0;const auto p=position(id);const auto& cell=world.cells.at(world.cell(p.x,p.z));if(cell.type==7)return 0;const int64_t depth=std::abs(int64_t(cell.water))-int64_t(std::trunc(p.y*65536))-world.parts[id].bounds[2];return depth>0?int(depth>>2):0;}
 // Generic native leaf policy (49a3c0/49af60). Wrappers retain their separate
 // adapter until their class2 terrain/force path is reconstructed.
 uint32_t leafForceFlags(int group)const{uint32_t flags=0;if(sourceRootForceFlags&&sourceRootForceFlags(group,flags))return flags;return motionRootFlags&&c.stacks[group].size()==1?motionRootFlags(group):0x40008000u;}
 bool rootSleeps(int group)const{return (leafForceFlags(group)&0x40000000u)!=0;}
 ContactVector rootDownhill(int group,ContactVector at)const{if(leafForceFlags(group)&0x200100u)return {};const auto force=nativeDownhillForce(at.x,at.z);return {force[0]/65536.0,force[1]/65536.0,force[2]/65536.0};}
 bool pointGrounded(int group)const{return motionRootFlags&&c.stacks[group].size()==1&&states[group].grounded&&rootMotion(group).freeKnown()&&!rootMotion(group).isFree();}
 ContactVector groundMovement(int group,ContactVector delta)const{const int root=c.stacks[group].front();const auto at=position(root);const double x=quant(at.x+delta.x),z=quant(at.z+delta.z);return {x-at.x,(world.height(x,z)-world.parts[root].bounds[2])/65536.0-at.y,z-at.z};}
 void finishPointGround(int group){auto& state=states[group];state.grounded=true;updateRootMotion(group);state.grounded=!rootMotion(group).isFree();for(int id:c.stacks[group])c.pieces[id].airborne=!state.grounded;if(state.grounded&&state.velocity.length()==0)state.moving=false;}
 //Migrated controller vertical motion is already damped and accelerated.
 //Keep the legacy horizontal adapter until its own source controller migrates.
 ContactVector rootForces(int group,ContactVector velocity,bool submerged,bool gravity=true,int material=-1,bool snap=true)const{if(rootForceOverride&&rootForceOverride(group,velocity))return velocity;const auto point=position(c.stacks[group].front());const int type=world.cells.at(world.cell(point.x,point.z)).type;const bool prepared=rootVerticalPrepared&&rootVerticalPrepared(group);auto result=forces(velocity,submerged,gravity&&!prepared,material,snap,type,liquidLift(group),leafForceFlags(group));if(prepared)result.y=velocity.y+liquidLift(group)/65536.0;return result;}
 //41fbb0 stages only the scalar through float, then rounds the final float
 //via4227b0. Keep its conversion boundaries separate from other contact/momentum helpers.
 static int forceProduct(int value,int scalar){return int(std::nearbyint(float(double(value)*double(float(scalar))/65536.0)));}
 //41fc20 uses x87 x*float(x)+y*float(y)+z*z, truncates scaled sum to
 //the low32-bit word, then42a730 integer square root and<<8.
 static int forceLength(ContactVector velocity){const int x=int(std::trunc(velocity.x*65536)),y=int(std::trunc(velocity.y*65536)),z=int(std::trunc(velocity.z*65536));const double sum=double(x)*double(float(x))+double(y)*double(float(y))+double(z)*double(z);const uint32_t squared=uint32_t(uint64_t(std::trunc(sum/65536.0)));return int(std::sqrt(double(squared)))*256;}
 //41fdb0/41fc70 use the native quantized length and float denominator.
 static int normalizeFixed(const std::array<int32_t,3>& vector,std::array<int32_t,3>& unit){
  const int length=forceLength({vector[0]/65536.0,vector[1]/65536.0,vector[2]/65536.0});unit=vector;
  if(length)for(int axis=0;axis<3;axis++)unit[axis]=nativeFloatCallInteger(static_cast<long double>(vector[axis])/float(length)*65536.0L);
  return length;
 }
 //49f550 initializes a constant lookup for K; this is not an actor pose cache.
 void initializeNativeSlopeForces()const{
  if(nativeSlopeKey==world.slopeK)return;const int k=world.slopeK,negative=int32_t(0u-uint32_t(k)),doubleNegative=int32_t(0u-uint32_t(k)*2u);
  const std::array<std::array<int32_t,3>,9> raw{{{0,0,0},{65536,doubleNegative,65536},{65536,doubleNegative,-65536},{-65536,doubleNegative,-65536},{-65536,doubleNegative,65536},{65536,negative,0},{0,negative,-65536},{-65536,negative,0},{0,negative,65536}}};
  for(size_t id=0;id<raw.size();id++){normalizeFixed(raw[id],nativeSlopeVectors[id]);for(int axis=0;axis<3;axis++)nativeSlopeForces[id][axis]=forceProduct(nativeSlopeVectors[id][axis],8192);}nativeSlopeKey=k;
 }
 std::array<int32_t,3> nativeDownhillForce(double x,double z)const{initializeNativeSlopeForces();return nativeSlopeForces.at(world.slope(x,z));}
 ContactVector forces(ContactVector v,bool submerged,bool gravity=true,int material=-1,bool snap=true,int liquidType=1,int upward=0,uint32_t flags=0x40008000u)const{
  if(gravity&&!(flags&0x200000u))v.y-=.125;
  if(flags&0x8000u){const int vx=int(std::trunc(v.x*65536)),vy=int(std::trunc(v.y*65536)),vz=int(std::trunc(v.z*65536));int resistance=material>=0&&(flags&0x100u)?world.surfaces.at(material*2):submerged?liquidResistance(liquidType):material>=0?world.surfaces.at(material*2):0x666;if(!(flags&0x100u))resistance=forceProduct(resistance,int(std::sqrt(double(forceLength(v))))*256);const int factor=65536-resistance;v={forceProduct(vx,factor)/65536.0,forceProduct(vy,factor)/65536.0,forceProduct(vz,factor)/65536.0};}
  v.y+=upward/65536.0;if(snap&&(flags&0x40000000u)){const int length=forceLength(v);if(length&&length<6553)v={};}return v;
 }
 void impulseBody(int bodyMass,ContactVector& velocity,int b,ContactVector normal,int targetMass){if(parented(b))targetMass=parentBody.mass;else if(b>=0&&!integrates(b)){b=-1;targetMass=int(std::min<int64_t>(int64_t(targetMass)*256,std::numeric_limits<int>::max()-bodyMass));}normal=normal.unit();ContactVector other=b>=0?responseVelocity(b):ContactVector{};auto result=contactImpulse(bodyMass,int(std::trunc(velocity.dot(normal)*65536)),targetMass,int(std::trunc(other.dot(normal)*65536)),53083);velocity=velocity+normal*(result[0]/65536.0-velocity.dot(normal));if(parented(b)){*parentBody.velocity=other+normal*(result[1]/65536.0-other.dot(normal));if(parentBody.contacted)*parentBody.contacted=true;}else if(b>=0){states[b].velocity=other+normal*(result[1]/65536.0-other.dot(normal));states[b].moving=true;requestRootMotion(b,true);for(int id:c.stacks[b])c.pieces[id].airborne=true;}}
 ContactVector bodyResponseNormal(int a,int b,ContactVector normal)const{if(b>=0&&(c.pieces[c.stacks[a].front()].entityType==9||c.pieces[c.stacks[b].front()].entityType==9)){const auto delta=responsePosition(a)-responsePosition(b);if(delta.length()>1.0/65536)return delta.unit();}return normal;}
 void impulse(int a,int b,ContactVector normal,int targetMass){if(parented(b)&&c.stacks[a].size()>1){carrierTankImpulse(a,parentBody.mass,*parentBody.velocity,parentBody.position);if(parentBody.contacted)*parentBody.contacted=true;return;}if(parented(a)&&b>=0&&c.stacks[b].size()>1){carrierTankImpulse(b,parentBody.mass,*parentBody.velocity,parentBody.position);if(parentBody.contacted)*parentBody.contacted=true;return;}auto& velocity=parented(a)?*parentBody.velocity:states[a].velocity;impulseBody(responseMass(a),velocity,b,bodyResponseNormal(a,b,normal),targetMass);if(!parented(a))requestRootMotion(a,true);if(parented(a)&&parentBody.contacted)*parentBody.contacted=true;}
 void repelVelocity(ContactVector& v,ContactVector toward){v.y+=0x1999/65536.0;toward.y=0;double length=toward.length();if(length){v.x+=quant(toward.x/length*(0x1999/65536.0));v.z+=quant(toward.z/length*(0x1999/65536.0));}else{v.x+=(random()%0x3333-0x1999)/65536.0;v.z+=(random()%0x3333-0x1999)/65536.0;}}
 void repel(int group,ContactVector toward){repelVelocity(states[group].velocity,toward);}
 //496bf0 class9 versus14/17/21/24/26/30-33: impulse then496920.
 //The portable scheduling flag must retain the new velocity; do not sleep it
 //as a resting prop support. Carried bodies follow their root actor dispatch.
 static bool resourceRepelledByClass(int cls){switch(cls){case 14:case 17:case 21:case 24:case 26:case 30:case 31:case 32:case 33:return true;default:return false;}}
 bool resourceSceneResponse(int group,const ContactObstacle& obstacle){if(!resourceRepelledByClass(obstacle.nativeClass)||parented(group)||c.stacks[group].empty()||c.pieces[c.stacks[group].front()].entityType!=9)return false;const auto point=ContactVector{obstacle.position[0]/65536.0,obstacle.position[1]/65536.0,obstacle.position[2]/65536.0};repel(group,position(c.stacks[group].front())-point);states[group].moving=true;return true;}

 // 49d100 aligns the tank/carrier normal horizontally, then restores every
 // tank velocity word. Only the carrier retains impulse and496920 repulsion.
 void carrierTankImpulse(int tank,int carrierMass,ContactVector& velocity,ContactVector carrierPosition){const auto away=carrierPosition-responsePosition(tank);auto normal=away;normal.y=0;if(normal.length()>1.0/65536){normal=normal.unit();const auto other=responseVelocity(tank);const auto result=contactImpulse(responseMass(tank),int(std::trunc(other.dot(normal)*65536)),carrierMass,int(std::trunc(velocity.dot(normal)*65536)),53083);velocity=velocity+normal*(result[1]/65536.0-velocity.dot(normal));}repelVelocity(velocity,away);requestRootMotion(tank,true);}
 bool attach(int upper,int lowerGroup,ContactVector movement={}){
  auto& p=c.pieces[upper];if(c.stacks[p.group].size()!=1||c.stacks[lowerGroup].empty())return false;
  const int top=c.stacks[lowerGroup].back();auto a=box(upper),b=box(top);
  // Portable contact correction: a falling part can pass the target center
  // before the first overlapping sample. Retain its entry from above instead
  // of treating that sample as an underside hit. The caller still requires
  // actual box overlap; dimensions and assembly compatibility are unchanged.
  bool enteredFromAbove=false;
  const double previousBottom=a.center.y-movement.y-a.half.y,targetTop=b.center.y+b.half.y;
  if(movement.y<0&&previousBottom>=targetTop){
   const double fraction=(previousBottom-targetTop)/-movement.y;
   if(fraction<=1){auto entry=a;entry.center=a.center-movement*(1-fraction);entry.center.y=targetTop+a.half.y-1.0/65536;enteredFromAbove=contactOverlap(entry,b);}
  }
  if(a.center.y<=b.center.y&&!enteredFromAbove)return false;
  if(nativeAssemblyContact){const int result=nativeAssemblyContact(upper,lowerGroup);if(result<0)throw std::runtime_error("Original component assembly lost native admission");status=result?"Original component contact assembled tank":"Original component contact refused assembly";return result!=0;}
  //4897e0 transfers rounded mass-weighted world momentum into the compound.
  int oldGroup=p.group;const int upperMass=mass(oldGroup),lowerMass=mass(lowerGroup);const auto upperVelocity=states[oldGroup].velocity,lowerVelocity=states[lowerGroup].velocity;auto momentum=[&](double upper,double lower){const auto rounded=[](double value){return int32_t(std::nearbyint(float(value)));};const int a=rounded(double(float(upperMass))*double(float(std::trunc(upper*65536)))/65536.0),b=rounded(double(float(lowerMass))*double(float(std::trunc(lower*65536)))/65536.0);return upperMass+lowerMass>0?rounded(double(float(a+b))/double(float(upperMass+lowerMass))*65536.0)/65536.0:0.0;};const ContactVector joinedVelocity{momentum(upperVelocity.x,lowerVelocity.x),momentum(upperVelocity.y,lowerVelocity.y),momentum(upperVelocity.z,lowerVelocity.z)};bool airborne=p.airborne;p.airborne=false;bool ok=tutorial?training.stackContact(upper,lowerGroup):c.stack(upper,lowerGroup,true);if(!ok)p.airborne=airborne;else{states[oldGroup]={};states[lowerGroup].velocity=joinedVelocity;states[lowerGroup].moving=true;for(int id:c.stacks[lowerGroup]){c.pieces[id].airborne=false;if(motionRootFlags)leafMotion[id].request(world.parts[id].flags,false);}if(c.stacks[lowerGroup].size()==2){wrapperMotion[lowerGroup]={};requestRootMotion(lowerGroup,true);}updateRootMotion(lowerGroup);auto point=position(upper);if(!assemblySoundAllowed||assemblySoundAllowed(lowerGroup,upper))worldSound(sound,4,27,point.x,point.y,point.z);status="Compatible contact assembled tank";}return ok;
 }
 bool treeContact(int group,ContactVector delta={},ContactVector* normal=nullptr,const ContactObstacle** hit=nullptr,int* leaf=nullptr)const{ContactSweep source;if(sourceSceneryContact(group,delta,source)){if(source.hit){if(normal)*normal=source.normal;if(hit)*hit=source.obstacle;if(leaf)*leaf=c.stacks[group].front();}return source.hit;}for(size_t i=0;i<world.obstacles.size();i++){const auto& o=world.obstacles[i];if(o.kind!=4||!obstacleAlive[i])continue;for(int id:c.stacks[group]){auto b=box(id,delta);double radius=owned(group)?1.0:std::sqrt(b.half.dot(b.half))+0.5;double dx=b.center.x-o.position[0]/65536.0,dz=b.center.z-o.position[2]/65536.0;if(dx*dx+dz*dz<radius*radius&&b.center.y-b.half.y<(o.position[1]+o.bounds[3])/65536.0&&std::abs(dx)<b.half.x+1&&std::abs(dz)<b.half.z+1){if(normal)*normal=ContactVector{dx,0,dz}.unit();if(hit)*hit=&o;if(leaf)*leaf=id;return true;}}}return false;}
 bool solidFree(int group,ContactVector delta={})const{
  for(const auto* item:collisionObstacles(group)){const auto& obstacle=*item;for(int id:c.stacks[group])if(contactOverlap(box(id,delta),box(obstacle)))return false;}
  for(size_t other=0;other<c.stacks.size();other++){if(int(other)==group||c.stacks[other].empty()||c.pieces[c.stacks[other].front()].airborne)continue;for(int a:c.stacks[group])for(int b:c.stacks[other])if(collidable(b)&&contactOverlap(box(a,delta),box(b)))return false;}
  return true;
 }
 // Temporary canopy geometry: choose a nearby clear landing direction, including dense groves.
 ContactVector treeExit(int group)const{
  const int id=c.stacks[group].front();const auto origin=position(id);const auto body=box(id);
  for(int ring=1;ring<=48;ring++)for(int direction=0;direction<32;direction++){
   const double angle=direction*3.14159265358979323846/16,radius=ring*0.25;
   ContactVector delta{std::cos(angle)*radius,0,std::sin(angle)*radius};const double x=origin.x+delta.x,z=origin.z+delta.z;
   delta.y=world.height(x,z)/65536.0-(body.center.y-body.half.y);const auto candidate=box(id,delta);
   const double hx=std::abs(candidate.axisX.x)*candidate.half.x+std::abs(candidate.axisZ.x)*candidate.half.z,hz=std::abs(candidate.axisX.z)*candidate.half.x+std::abs(candidate.axisZ.z)*candidate.half.z;
   if(candidate.center.x-hx<0||candidate.center.z-hz<0||candidate.center.x+hx>=world.dimension-1||candidate.center.z+hz>=world.dimension-1)continue;
   if(treeContact(group,delta)||!solidFree(group,delta))continue;
   bool routeFree=true;const int samples=std::max(1,int(std::ceil(radius/0.14)));
   for(int step=1;step<=samples;step++){double fraction=step/double(samples);if(!solidFree(group,{delta.x*fraction,0,delta.z*fraction})){routeFree=false;break;}}
   if(routeFree)return origin+delta;
  }
  return {world.dimension/2.0,origin.y,world.dimension/2.0};
 }
 double canopyTop(int group)const{
  double top=-1e9;for(const auto& tree:world.obstacles){if(tree.kind!=4)continue;for(int id:c.stacks[group]){
   auto b=box(id);double radius=std::sqrt(b.half.dot(b.half))+0.5,dx=b.center.x-tree.position[0]/65536.0,dz=b.center.z-tree.position[2]/65536.0;
   if(dx*dx+dz*dz<radius*radius&&std::abs(dx)<b.half.x+1&&std::abs(dz)<b.half.z+1)top=std::max(top,(tree.position[1]+tree.bounds[3])/65536.0);
  }}return top;
 }
 // Geometry direction adapter. Forces use the separately recovered native lookup.
 ContactVector downhill(double x,double z)const{
  const double k=world.slopeK/65536.0;const std::array<ContactVector,9> directions{{{0,0,0},{1,-2*k,1},{1,-2*k,-1},{-1,-2*k,-1},{-1,-2*k,1},{1,-k,0},{0,-k,-1},{-1,-k,0},{0,-k,1}}};
  const int id=world.slope(x,z);if(!id)return {};auto d=directions.at(id).unit();return {quant(d.x),quant(d.y),quant(d.z)};
 }
 // Adapter correction: preserve continuous slope force below the original speed snap.
 // Do not sleep on an open bank. A valley crease or map edge can oppose the local force.
 bool openDownhill(double x,double z)const{const auto d=downhill(x,z);if(!d.length())return false;const double nx=x+d.x*.14,nz=z+d.z*.14;if(nx<0||nz<0||nx>=world.dimension-1||nz>=world.dimension-1)return false;return world.height(nx,nz)<world.height(x,z);}
 bool freeDownhill(int group)const{const auto pos=position(c.stacks[group].front());if(!openDownhill(pos.x,pos.z))return false;auto delta=downhill(pos.x,pos.z)*.14;delta.y=(world.height(pos.x+delta.x,pos.z+delta.z)-world.height(pos.x,pos.z))/65536.0;return !treeContact(group,delta)&&solidFree(group,delta);}
 // Portable crease support: opposing banks can contact the footprint together.
 // This bounded sampling replaces the missing original multi-contact geometry;
 // the damping coefficient remains the recovered surface restitution. The
 // 0.14 support span and 0.25 low-speed gate are adapter bounds, not recovered.
 ContactVector creaseAxis(double x,double z)const{
  auto axis=downhill(x,z);axis.y=0;if(!axis.length())return {};axis=axis.unit();
  const double ax=x-axis.x*.14,az=z-axis.z*.14,bx=x+axis.x*.14,bz=z+axis.z*.14;
  if(ax<0||az<0||bx<0||bz<0||ax>=world.dimension-1||az>=world.dimension-1||bx>=world.dimension-1||bz>=world.dimension-1)return {};
  const int h=world.height(x,z);if(world.height(ax,az)<h||world.height(bx,bz)<h)return {};
  auto a=downhill(ax,az),b=downhill(bx,bz);a.y=b.y=0;
  if(!a.length()||!b.length()||a.unit().dot(b.unit())>-.5)return {};
  return (a-b).unit();
 }
 ContactVector groundNormal(double x,double z)const{const auto d=downhill(x,z);if(!d.length())return {0,1,0};return (ContactVector{0,d.dot(d),0}-d*d.y).unit();}
 void landingAudio(int group,double speed){
  if(c.stacks[group].size()!=1)return;const int id=c.stacks[group].front();if(landingSound&&landingSound(id,speed))return;
  const auto p=position(id);const int material=world.material(p.x,p.z);const std::array<int,5> samples{{24,23,22,26,25}};if(material>=0&&material<5)worldSound(sound,4,samples[material],p.x,p.y,p.z,std::min(128,int(speed*128)));
 }
 //True means the original terrain callback completed this root contact visit.
 bool ground(int group,bool observeLanding=true){
  int id=c.stacks[group].front();auto p=position(id);auto& state=states[group];double bottom=p.y+world.parts[id].bounds[2]/65536.0,h=world.height(p.x,p.z)/65536.0;updateRootMotion(group);
  if(bottom>h+0.25){state.grounded=false;return false;}
  if(bottom>h&&!state.grounded)return false;
  // Observe strict penetration before the portable ground response clamps it.
  if(bottom<h&&terrainContact)terrainContact(group,int32_t(std::trunc(p.y*65536)),world.parts[id].bounds[2],world.height(p.x,p.z));
  if(observeLanding&&!state.grounded&&state.velocity.y<0&&bottom<h)landingAudio(group,std::abs(state.velocity.y));
  if(bottom<h&&terrainResponse&&terrainResponse(id,state.velocity)){finishPointGround(group);status="Original terrain contact";return true;}
  translate(group,{0,h-bottom,0});auto normal=groundNormal(p.x,p.z);double component=state.velocity.dot(normal),restitution=world.surfaces.at(world.material(p.x,p.z)*2+1)/65536.0;
  if(component<0)state.velocity=state.velocity-normal*((1+restitution)*component);
  const double rebound=state.velocity.dot(normal);state.grounded=rebound<0.125;
  if(state.grounded)state.velocity=state.velocity-normal*rebound;
  if(state.grounded){auto crease=creaseAxis(p.x,p.z);if(crease.length()){crease=(crease-normal*crease.dot(normal)).unit();const double speed=state.velocity.dot(crease);if(std::abs(speed)<.25)state.velocity=state.velocity-crease*((1-restitution)*speed);}}
  if(rootSleeps(group)&&state.velocity.length()<6553/65536.0&&!freeDownhill(group)){state.velocity={};state.moving=false;state.grounded=true;for(int member:c.stacks[group])c.pieces[member].airborne=false;}
  updateRootMotion(group);status="Terrain contact";return false;
 }
 void align(int group){
  //49a3c0 wakes immersed boats before49c130/49c150 keep their pose level.
  //The portable contact grounded flag must not reintroduce a terrain tilt.
  if(states[group].submerged&&preserveRootRotation&&preserveRootRotation(group))return;
  if(!alignmentAtan||c.stacks[group].empty()||(motionRootFlags&&c.stacks[group].size()==1&&!(motionRootFlags(group)&0x800u)))return;const int root=c.stacks[group].front();auto& base=c.pieces[root];auto pos=position(root);
  if(std::abs(pos.y+world.parts[root].bounds[2]/65536.0-world.height(pos.x,pos.z)/65536.0)>0.25)return;
  const auto orientation=terrainAlignment(world,base,world.parts[root].bounds,*alignmentAtan);pos.y=orientation.height/65536.0;
  for(int id:c.stacks[group]){auto& member=c.pieces[id];member.pitch=orientation.pitch;member.roll=orientation.roll;member.spinYaw=(base.yaw+base.spinYaw-member.yaw)&4095;auto offset=transformPartVector(0,member.stackOffsetY,0,member.pitch,base.turn*256+base.spinYaw,member.roll);auto target=ContactVector{pos.x+offset[0],pos.y+offset[1],pos.z+offset[2]};member.x=int(std::floor(target.x));member.z=int(std::floor(target.z));member.offsetX=quant(target.x-member.x);member.offsetZ=quant(target.z-member.z);member.y=quant(target.y);}
 }
 //49a3c0 permits grounded rolling when800 is clear (488d40 boulders).
 //Visibility and the actual free/ground mode remain independent gates.
 void angular(int group,ContactVector velocity,bool active=true){
  if(preserveRootRotation&&preserveRootRotation(group))return;
  if(!c.meshes||c.stacks[group].empty())return;const int id=c.stacks[group].front();auto& root=c.pieces[id];
  //49a3c0 gates rolling on the physical ROOT actor, never its tread child.
  const uint32_t flags=motionRootFlags?motionRootFlags(group):world.parts[id].flags;
  if(!partAngularEligible(flags,active,angularVisible[id]))return;
  int radius=0;for(int value:world.parts[id].bounds)radius=std::max(radius,std::abs(value));
  if(angularUpdate&&angularUpdate(id,velocity,active,radius))return;
  const auto angles=updatePartAngular(*c.meshes,root.pitch,(root.yaw+root.turn*256+root.spinYaw+root.localYaw)&4095,root.roll,int(quant(velocity.x)*65536),int(quant(velocity.z)*65536),radius);
  for(int member:c.stacks[group]){auto& part=c.pieces[member];part.localYaw=0;part.pitch=angles.pitch;part.roll=angles.roll;part.spinYaw=(angles.yaw-part.yaw-part.turn*256)&4095;}
 }
 // Capture alignment must be clear of the same colliders used by free parts,
 // including moving parts (solidFree intentionally omits those for support).
 bool captureClear(int id)const{
  const int group=c.pieces.at(id).group;const auto pos=position(id);const auto b=box(id);
  if(pos.x<0||pos.z<0||pos.x>=world.dimension-1||pos.z>=world.dimension-1||b.center.y-b.half.y<world.height(pos.x,pos.z)/65536.0-1.0/65536||treeContact(group))return false;
  for(const auto* obstacle:collisionObstacles(group))if(contactOverlap(b,box(*obstacle)))return false;
  for(size_t other=0;other<c.stacks.size();other++)if(int(other)!=group)for(int part:c.stacks[other])if(collidable(part)&&contactOverlap(b,box(part)))return false;
  return true;
 }
 //Phase APIs retain the existing portable solver order in step(). Native
 //actor-order migration can drive individual roots without duplicating it.
 //The parent alias is scoped even when an activation/capture callback throws.
 struct PhysicalParentScope {
  ContactPhysics& physics;ContactParentBody saved;
  PhysicalParentScope(ContactPhysics& p,ContactParentBody parent):physics(p),saved(p.parentBody){physics.parentBody=parent;}
  ~PhysicalParentScope(){physics.parentBody=saved;}
  PhysicalParentScope(const PhysicalParentScope&)=delete;PhysicalParentScope& operator=(const PhysicalParentScope&)=delete;
 };
 void preparePhysicalStep(int held=-1,int seeking=-1,ContactVector seekVelocity={}){
  if(activateObstacle){
   // Query the next real segment before taking state/part references. Retry
   // only when its first static hit becomes a body; intervening solids win.
   for(size_t group=0;group<states.size();group++){
    if(c.stacks[group].empty()||!integrates(int(group)))continue;const int id=c.stacks[group].front();if(protectedParts[id]||(held>=0&&c.pieces[held].group==int(group)&&id!=seeking)||(!states[group].moving&&id!=seeking&&!driven[group]))continue;
    auto velocity=id==seeking?seekVelocity:driven[group]&&states[group].grounded?driveVelocity[group]:states[group].velocity;
    if(id!=seeking&&!(driven[group]&&states[group].grounded)){const auto pos=position(id);if(states[group].grounded)velocity=velocity+rootDownhill(int(group),pos);velocity=rootForces(int(group),velocity,states[group].submerged,!states[group].grounded,states[group].grounded?world.material(pos.x,pos.z):-1,!(states[group].grounded&&world.slope(pos.x,pos.z)));}
    for(size_t tries=0;tries<world.obstacles.size();tries++){const bool following=id!=seeking&&pointGrounded(int(group));const auto hit=worldSweep(box(id),following?groundMovement(int(group),velocity):velocity,int(group),true,false,following);if(!activateContact(hit))break;}
   }
  }
  // Original protected children are parented to a stationary wrapper and do
  // not run independent terrain alignment or free-body integration.
  for(size_t group=0;group<c.stacks.size();group++)if(!c.stacks[group].empty()&&protectedParts[c.stacks[group].front()]){states[group]={};driven[group]=false;}

 }
 void stepPhysicalGroup(size_t group,int held=-1,int seeking=-1,ContactVector seekVelocity={},const std::function<bool(int)>& capture={}){
  if(group>=states.size()||group>=c.stacks.size())return;
  //An outer-loop continue becomes completion of this one requested root.
  bool visited=false;
  do{if(c.stacks[group].empty()){states[group]={};continue;}auto& state=states[group];int id=c.stacks[group].front();const bool isSeeking=id==seeking;if(!integrates(int(group))||protectedParts[id]||(held>=0&&c.pieces[held].group==int(group)&&!isSeeking))continue;visited=true;if(rootContactVisit)rootContactVisit(int(group),true);water(int(group));const bool sourcePointStep=rootPointStep&&rootPointStep(int(group));if(isSeeking){state.velocity=seekVelocity;state.moving=true;state.grounded=false;state.treeSliding=false;if(sourcePointStep)state.velocity=rootForces(int(group),state.velocity,state.submerged,true,-1,true);angular(int(group),state.velocity);}if(driven[group]&&state.grounded){state.velocity=driveVelocity[group];state.moving=true;}if(!state.moving){if(c.pieces[id].entityType==0)align(int(group));continue;}// Controlled approaches and free resources share bounded contact substeps.
   const bool following=!isSeeking&&pointGrounded(int(group));const bool sweptBody=(state.attracted||(resourceDynamics&&c.pieces[id].entityType!=0))&&!isSeeking;state.attracted=false;
   if(sweptBody){const auto pos=position(id);if(state.grounded)state.velocity=state.velocity+rootDownhill(int(group),pos);state.velocity=rootForces(int(group),state.velocity,state.submerged,!state.grounded,state.grounded?world.material(pos.x,pos.z):-1,!(state.grounded&&world.slope(pos.x,pos.z)));angular(int(group),state.velocity,!state.grounded);}
   //477d50 writes velocity before49a3c0 forces/angular and49ae00's single
   //integration. Preserve that full order for lifted source-owned boulders.
   const int steps=!sourcePointStep&&(isSeeking||sweptBody)?std::max(1,int(std::ceil((isSeeking?seekVelocity:state.velocity).length()*32))):1;const auto motionStart=position(id);
   for(int substep=0;substep<steps;substep++){auto old=position(id);if(!isSeeking&&!sweptBody&&!(driven[group]&&state.grounded)){if(state.grounded)state.velocity=state.velocity+rootDownhill(int(group),old);state.velocity=rootForces(int(group),state.velocity,state.submerged,!state.grounded,state.grounded?world.material(old.x,old.z):-1,!(state.grounded&&world.slope(old.x,old.z)));angular(int(group),state.velocity,!state.grounded);}auto movement=isSeeking?motionStart+(sourcePointStep?state.velocity:seekVelocity)*((substep+1)/double(steps))-position(id):state.velocity*(sweptBody?1.0/steps:1.0);if(following)movement=groundMovement(int(group),movement);
   if(sweptBody){
    // Controlled approach and resource motion cannot cross a collider. Reuse
    // continuous world queries, including thin solids between sample poses.
    const auto hit=worldSweep(box(id),movement,int(group),true,false,following);
    if(hit.hit&&!(c.pieces[id].entityType==9&&hit.obstacle&&hit.obstacle->kind==4&&hit.obstacle->nativeClass!=26)){
     if(hit.obstacle&&!parented(int(group))&&sceneContactOutcome&&sceneContactOutcome(id,hit,movement)){contacts++;break;}
     //A native destination-point query is resolved at that actual pose,
     //before its admitted consuming response observes or copies the actor.
     if(hit.pointQuery){translate(int(group),movement*hit.fraction);if(hit.piece<0||(hit.nativePair?(!pointPairResponse||!pointPairResponse(hit.queryPiece>=0?hit.queryPiece:id,hit.piece)):(!contactOutcome||!contactOutcome(id,hit.piece))))throw std::runtime_error("Admitted source point contact lost response");contacts++;if(hit.nativePair&&!c.stacks[group].empty()){ground(int(group));water(int(group),false);}break;}
     if(hit.piece>=0&&!parented(int(group))&&!parented(hit.group)&&contactOutcome&&contactOutcome(id,hit.piece)){contacts++;break;}
     const bool heldContact=held>=0&&hit.group==c.pieces[held].group;
     if(!hit.initial&&hit.group>=0&&!heldContact){const int top=c.stacks[hit.group].back();const auto entry=contactSweep(box(id),movement,box(top));
      if(entry.hit&&!entry.initial&&std::abs(entry.fraction-hit.fraction)<1e-9){translate(int(group),movement*hit.fraction);if(attach(id,hit.group,position(id)-old))break;translate(int(group),old-position(id));}
     }
     // A free resource can start slightly inside its neighbor after contact.
     // A zero-fraction swept hit alone never removes that penetration and
     // can jam both actors against a seeking magnet indefinitely. Recover
     // along the minimum separating axis only when the entire correction
     // is clear of every other body, scene solid, terrain and map edge.
     if(hit.initial&&hit.piece>=0){const auto separation=contactSeparation(box(id),box(hit.piece));const auto correction=separation.normal*(separation.distance+3.0/65536);if(!worldSweep(box(id),correction,int(group),true).hit)translate(int(group),correction);}
     const double skin=hit.group<0&&!hit.obstacle&&hit.normal.y>0.5?0:3.0/65536/std::max(movement.length(),1.0/65536);translate(int(group),movement*std::max(0.0,hit.fraction-skin));contacts++;
     // Continuous terrain contact stops exactly on the surface and removes
     // inward velocity below. Observe its original incoming landing speed now,
     // before ground() can lose both penetration and downward velocity.
     const bool terrainLanding=hit.group<0&&!hit.obstacle&&hit.normal.y>0.5&&!state.grounded&&state.velocity.y<0;
     if(terrainLanding)landingAudio(int(group),std::abs(state.velocity.y));
     if(hit.obstacle&&hit.obstacle->kind==4&&hit.obstacle->nativeClass!=26&&gridContact)gridContact(id,*hit.obstacle);
     const bool sourceTerrain=!hit.mapBoundary&&!hit.obstacle&&hit.group<0&&hit.normal.y>0&&terrainResponse&&terrainResponse(id,state.velocity);
     if(!sourceTerrain&&(state.velocity-(parented(hit.group)?responseVelocity(hit.group):ContactVector{})).dot(hit.normal)<0){if(hit.piece>=0){if(bodyImpact)bodyImpact(id,hit.piece);impactSound(int(group),std::max(0.0,-(state.velocity-responseVelocity(hit.group)).dot(hit.normal)),1.0,hit.piece);}const int target=heldContact&&!parented(hit.group)?-1:hit.group;if(hit.targetMass>0)impulse(int(group),target,hit.normal,target>=0?responseMass(target):int(std::min<int64_t>(int64_t(hit.targetMass)*256,std::numeric_limits<int>::max()-mass(int(group)))));else state.velocity=state.velocity-hit.normal*state.velocity.dot(hit.normal);}
     if(hit.obstacle)resourceSceneResponse(int(group),*hit.obstacle);
     if(c.pieces[id].entityType==9&&!hit.initial&&!sourceTerrain){
      // The old first-hit adapter discarded tangential response each tick,
      // turning offset boulder contacts into permanent box-top supports.
      // Spend remaining time only on a checked, non-inward response segment.
      const auto slideVelocity=state.velocity-hit.normal*std::min(0.0,state.velocity.dot(hit.normal));const auto slide=slideVelocity*((steps-substep-hit.fraction)/steps);
      const auto next=worldSweep(box(id),slide,int(group),true);const double f=next.hit?std::max(0.0,next.fraction-3.0/65536/std::max(slide.length(),1.0/65536)):1;translate(int(group),slide*f);
     }
     if(sourceTerrain)finishPointGround(int(group));else ground(int(group),!terrainLanding);water(int(group),false);status=c.pieces[id].entityType==9?"Resource contact":"Component attraction contact";break;
    }
   }
   translate(int(group),movement);bool collided=false,joined=false,seekEscape=false;
   for(size_t other=0;other<c.stacks.size()&&!collided;other++){if(other==group||c.stacks[other].empty()||(held>=0&&c.pieces[held].group==int(other)&&!parented(int(other))))continue;ContactSweep sourcePair;if(pointGroupContact&&pointGroupContact(int(group),int(other),{},sourcePair)&&sourcePair.nativePair){if(sourcePair.hit){if(sourcePair.piece<0||!pointPairResponse||!pointPairResponse(sourcePair.queryPiece>=0?sourcePair.queryPiece:id,sourcePair.piece))throw std::runtime_error("Admitted source body pair lost response");contacts++;collided=seekEscape=true;}continue;}for(int a:c.stacks[group]){for(int b:c.stacks[other])if(collidable(b)&&contactOverlap(box(a),box(b))&&(!bodyContactAdmission||bodyContactAdmission(int(group),b,{}))){contacts++;if(!parented(int(group))&&!parented(int(other))&&contactOutcome&&contactOutcome(a,b)){joined=collided=true;break;}if(!isSeeking&&!parented(int(other))&&attach(a,int(other),position(id)-old)){joined=true;collided=true;break;}const auto separation=contactSeparation(box(a),box(b));if(bodyImpact)bodyImpact(a,b);impactSound(int(group),std::max(0.0,-(state.velocity-responseVelocity(int(other))).dot(separation.normal)),1.0,b);translate(int(group),separation.normal*separation.distance);impulse(int(group),int(other),separation.normal,responseMass(int(other)));const bool resourcePair=!parented(int(group))&&!parented(int(other))&&c.pieces[id].entityType==9&&c.pieces[c.stacks[other].front()].entityType==9;/*496bf0 class9 pairs use generic impulse only, without496920.*/if(!resourcePair&&!(parented(int(other))&&c.stacks[group].size()>1))repel(int(group),position(id)-responsePosition(int(other)));collided=true;status="Incompatible contact - impulse and separation";break;}if(collided)break;}}
   if(joined)break;
   if(!collided)for(int iteration=0;iteration<8;iteration++){
    bool overlap=false;for(const auto* item:collisionObstacles(int(group))){const auto& o=*item;ContactSweep source;if(pointObstacleContact&&pointObstacleContact(int(group),o,{},source)){if(source.hit){if(!sceneContactOutcome||!sceneContactOutcome(id,source,{}))throw std::runtime_error("Admitted source obstacle point contact lost response");contacts++;joined=overlap=true;}if(joined)break;continue;}for(int a:c.stacks[group]){if(!contactOverlap(box(a),box(o)))continue;
     ContactSweep hit;hit.hit=hit.initial=true;hit.fraction=0;hit.obstacle=&o;
     if(!parented(int(group))&&sceneContactOutcome&&sceneContactOutcome(a,hit,{})){contacts++;joined=overlap=true;break;}
     contacts++;overlap=collided=true;const auto separation=contactSeparation(box(a),box(o));impactSound(int(group),std::max(0.0,-state.velocity.dot(separation.normal)),1.0);translate(int(group),separation.normal*separation.distance);
     if(state.velocity.dot(separation.normal)<0)impulse(int(group),-1,separation.normal,int(std::min<int64_t>(int64_t(o.mass)*256,std::numeric_limits<int>::max()-mass(int(group)))));
     const bool repelled=resourceSceneResponse(int(group),o);
     if(iteration==0&&o.kind==2&&(interactions.gates[o.gate].flags&8))translate(int(group),{0,0,-0x4ccc/65536.0});
     if(!repelled&&separation.normal.y>0.5&&state.velocity.length()<0.125){state.velocity={};state.moving=false;for(int member:c.stacks[group])c.pieces[member].airborne=false;}
     status=o.kind==2?"Closed gate contact":"Anchored prop contact";
    }if(joined)break;}if(joined||!overlap)break;
   }
   if(joined)break;
   ContactVector treeNormal;const ContactObstacle* tree=nullptr;int treeBody=-1;
   if(!collided&&treeContact(int(group),{},&treeNormal,&tree,&treeBody)){
    const bool sourceResponse=!isSeeking&&sceneryResponse&&sceneryResponse(treeBody,*tree,old);if(gridContact)gridContact(treeBody,*tree);contacts++;
    if(sourceResponse){collided=true;state.treeSliding=false;}else{impactSound(int(group),state.velocity.length(),.5);translate(int(group),old-position(id));
    if(isSeeking){
     // A tree-overlapping pickup may escape upward/outward, but a free
     // approach cannot enter the canopy. Reuse the existing tree query;
     // do not apply the canopy-exit teleport to magnet attraction.
     const bool escaping=treeContact(int(group))&&(movement.dot(treeNormal)>0||(movement.y>0&&std::hypot(movement.x,movement.z)<1.0/65536));
     if(escaping){translate(int(group),movement);seekEscape=true;}
    }else if(!owned(int(group))){
     const double top=(tree->position[1]+tree->bounds[3])/65536.0,bottom=box(id).center.y-box(id).half.y;
     const double horizontal=std::hypot(state.velocity.x,state.velocity.z);
     // User-observed original outcome: loose parts slide off trees. Geometry/speed remain approximate.
     if(state.treeSliding||bottom>=top-0.001||(horizontal<0.001&&state.velocity.y<0)){
      if(!state.treeSliding||std::hypot(state.treeExit.x-old.x,state.treeExit.z-old.z)<0.2)state.treeExit=treeExit(int(group));
      state.treeSliding=true;const auto direction=ContactVector{state.treeExit.x-old.x,0,state.treeExit.z-old.z}.unit();
      translate(int(group),{direction.x*0.14,canopyTop(int(group))-bottom,direction.z*0.14});state.velocity=direction*0.14;state.grounded=false;
     }else{
      auto body=box(id);double dx=body.center.x-tree->position[0]/65536.0,dz=body.center.z-tree->position[2]/65536.0,distance=std::hypot(dx,dz);
      treeNormal=distance>0.0001?ContactVector{dx/distance,0,dz/distance}:ContactVector{1,0,0};double radius=std::sqrt(body.half.dot(body.half))+0.5;
      translate(int(group),treeNormal*std::max(0.0,radius-distance+1.0/65536));state.velocity=(state.velocity-treeNormal*(2*state.velocity.dot(treeNormal)))*0.5;if(state.grounded&&rootSleeps(int(group))&&state.velocity.length()<6553/65536.0&&!freeDownhill(int(group))){state.velocity={};state.moving=false;for(int member:c.stacks[group])c.pieces[member].airborne=false;}
     }
    }
    }
    status="Grid scenery contact";
   }else state.treeSliding=false;
   auto now=position(id);const auto b=box(id);double minX=b.center.x-b.half.x,maxX=b.center.x+b.half.x,minZ=b.center.z-b.half.z,maxZ=b.center.z+b.half.z;double dx=minX<0?-minX:maxX>=world.dimension-1?world.dimension-1-maxX:0,dz=minZ<0?-minZ:maxZ>=world.dimension-1?world.dimension-1-maxZ:0;if(dx||dz){/*49d690 clamps only breached axes; a map correction is not an obstructed seeking segment.*/translate(int(group),{dx,0,dz});if(dx)state.velocity.x=0;if(dz)state.velocity.z=0;}(void)now;
   if(isSeeking){const auto pos=position(id);const double bottom=pos.y+world.parts[id].bounds[2]/65536.0;const double oldDepth=world.height(old.x,old.z)/65536.0-(old.y+world.parts[id].bounds[2]/65536.0);if(world.height(pos.x,pos.z)/65536.0-bottom>std::max(0.0,oldDepth)+1.0/65536){translate(int(group),old-pos);contacts++;collided=true;status="Seeking terrain contact";}}
   //An original strict-penetration response finishes this root contact visit,
   //just like the swept response above; do not integrate its rebound again.
   else{if(following&&!collided)finishPointGround(int(group));else if(ground(int(group))){if(state.grounded)align(int(group));water(int(group),false);break;}if(state.grounded)align(int(group));}water(int(group),false);
   // Contact response may separate a part across a neighboring thin collider.
   // Keep the last swept pose for seeking instead of accepting that jump.
   if(isSeeking&&collided){if(!seekEscape)translate(int(group),old-position(id));break;}
   // Capture sees a resolved, swept seeking pose, never a jump through an
   // intervening obstacle. Existing callers supply no capture participant.
   if(isSeeking&&capture&&capture(id))break;
   }
  }while(false);
  if(visited&&afterRootContact)afterRootContact(int(group));if(visited&&rootContactVisit)rootContactVisit(int(group),false);
 }
 bool deferredRetirement=false;
 struct DeferredRetirementScope {ContactPhysics& physics;bool previous;explicit DeferredRetirementScope(ContactPhysics& owner):physics(owner),previous(owner.deferredRetirement){physics.deferredRetirement=true;}~DeferredRetirementScope(){physics.deferredRetirement=previous;}DeferredRetirementScope(const DeferredRetirementScope&)=delete;DeferredRetirementScope& operator=(const DeferredRetirementScope&)=delete;};
 void finishPhysicalStep(){if(!deferredRetirement)flushRemovals();}
 void step(int held=-1,int seeking=-1,ContactVector seekVelocity={},const std::function<bool(int)>& capture={},ContactParentBody parent={}){
  PhysicalParentScope parentScope(*this,parent);settleMembers(held);preparePhysicalStep(held,seeking,seekVelocity);
  if(sourceRootTraversal){for(size_t group=0;group<states.size();group++)if(group<c.stacks.size()&&c.stacks[group].empty())states[group]={};sourceRootTraversal([&](size_t group){stepPhysicalGroup(group,held,seeking,seekVelocity,capture);});}
  else for(size_t group=0;group<states.size();group++)stepPhysicalGroup(group,held,seeking,seekVelocity,capture);
  finishPhysicalStep();
 }
 bool move(int selected,int dx,int dz){if(!c.pieces.at(selected).active||c.pieces[selected].airborne)return false;int group=c.pieces[selected].group;auto p=position(c.stacks[group].front());double newY=world.height(p.x+dx,p.z+dz)/65536.0-world.parts[c.stacks[group].front()].bounds[2]/65536.0;ContactVector delta{double(dx),newY-p.y,double(dz)};for(int sample=1;sample<=16;sample++){auto part=delta*(sample/16.0);for(size_t other=0;other<c.stacks.size();other++){if(int(other)==group)continue;for(int a:c.stacks[group])for(int b:c.stacks[other])if(collidable(b)&&contactOverlap(box(a,part),box(b))){status="Movement blocked by tank component";return false;}}for(const auto* item:collisionObstacles(int(group))){const auto& o=*item;for(int id:c.stacks[group])if(contactOverlap(box(id,part),box(o))){status="Movement blocked by scene prop";return false;}}if(treeContact(group,part)){status="Movement blocked by grid scenery";return false;}}if(p.x+dx<0||p.z+dz<0||p.x+dx>=world.dimension-1||p.z+dz>=world.dimension-1)return false;translate(group,delta);align(group);water(group);return true;}
};
