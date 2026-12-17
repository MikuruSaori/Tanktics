#pragma once
#include "world-coop-crane-bubble.h"
#include "world-magnet-effects.h"
// 4b8000: resource1:0 stores5120 sine entries followed by four128-entry
// angle tables. Runtime addresses reorder the tables; do not index by address.
struct CarrierInputTables {bool ready=false;std::array<int,5120> sine{};std::array<uint16_t,512> angles{};};
CarrierInputTables decodeCarrierInput(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=16+0x5400||std::memcmp(bytes.data(),"TNCI",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=0x5400||le32(bytes.data()+12))throw std::runtime_error("Invalid carrier input tables");
 CarrierInputTables out;for(int i=0;i<5120;i++){out.sine[i]=int32_t(le32(bytes.data()+16+i*4));if(std::abs(int64_t(out.sine[i]))>65536)throw std::runtime_error("Invalid carrier sine");}
 for(int i=0;i<512;i++){const auto p=bytes.data()+16+0x5000+i*2;out.angles[i]=uint16_t(p[0]|(uint16_t(p[1])<<8));if(out.angles[i]>4095)throw std::runtime_error("Invalid carrier angle");}
 if(out.sine[0]||out.sine[1024]<65000||out.sine[3072]>-65000)throw std::runtime_error("Invalid carrier trig orientation");for(int i=0;i<1024;i++)if(out.sine[i]!=out.sine[i+4096])throw std::runtime_error("Invalid carrier cosine extension");out.ready=true;return out;
}
CarrierInputTables loadCarrierInput(){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-carrier-input.bin",std::ios::binary);return file?decodeCarrierInput(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{})):CarrierInputTables{};}
// 4254c0: normal, C hold-speed and V acceleration modes.
struct CarrierInputFilter {
 // Intentional tuning: V/fast flight maximum is 20% above the original cap.
 static constexpr int fastMaximum=24*65536;
 int speed=0,previousX=0,previousY=0,heading=4096;
 //42d490 polls left before right and up before down;4254c0 forces acceleration.
 static int directionBits(bool left,bool right,bool up,bool down){return (left?1:right?2:0)|(up?4:down?8:0);}
 static int directionAngle(int bits){switch(bits){case 0:return 4096;case 1:return 2048;case 2:return 0;case 4:return 3072;case 5:return 2560;case 6:return 3584;case 8:return 1024;case 9:return 1536;case 10:return 512;default:return -1;}}
 static bool integer(float value,int& out){if(!std::isfinite(value)||value>=2147483648.0f||value< -2147483648.0f)return false;out=int(std::trunc(value));return true;}
 bool step(const CarrierInputTables& tables,int x,int y,int bodyYaw,int& horizontal,int& vertical,int mode=0,int direction=0){
  if(!tables.ready||mode<0||mode>2||directionAngle(direction)<0)return false;if(direction)mode=2;
  // Preserve424870's float products and truncation, but widen its squared
  // intermediates for modern high-sensitivity mouse samples. The old32-bit
  // range rejected a valid signed16 device delta above about1450 counts,
  // dropping that entire movement update. Ordinary native-domain bits match.
  const auto square=[](int value){return int64_t(std::trunc(float(float(value)*float(value))*float(1.0/65536)));};
  const int64_t squared=square(x)+square(y);const double root=std::sqrt(double(squared));if(root>INT32_MAX/256)return false;
  const int magnitude=int(root)*256;int usedSpeed=std::max(magnitude,speed),retained=speed;if(mode==2)usedSpeed=retained=std::min(speed+0x20000,fastMaximum);else if(mode==1)usedSpeed=retained=std::min(usedSpeed,0x140000);int angle=direction?directionAngle(direction):heading;
  if(!x&&!y&&mode!=1){if(angle==4096)angle=(1536-bodyYaw)&4095;}
  else{
   const int64_t sx=int64_t(previousX)+x,sy=int64_t(previousY)+y;if(std::abs(sx)>INT32_MAX||std::abs(sy)>INT32_MAX)return false;
   if(!sx&&!sy)angle=4096;
   else{
    if(!usedSpeed)return false;const bool cosine=std::abs(sx)<std::abs(sy);const int minor=int(cosine?std::abs(sx):std::abs(sy));int fixed=0,scaled=0;
    if(!integer((float(minor)/float(usedSpeed))*65536.0f,fixed)||!integer(float(fixed)*127.0f,scaled))return false;const int index=scaled/65536;
    // The original helper does unchecked runtime table addressing outside
    // this domain. Refuse that unresolved case rather than read unrelated BSS.
    if(index<0||index>=128)return false;angle=tables.angles[(cosine?128:0)+index];if(sx<0)angle=2048-angle;if(sy<0)angle=-angle;angle&=4095;
   }
  }
  int hx=0,vy=0;if(angle!=4096&&usedSpeed){if(!integer(float(float(tables.sine[angle+1024])*float(usedSpeed))*float(1.0/65536),hx)||!integer(float(float(tables.sine[angle])*float(usedSpeed))*float(1.0/65536),vy))return false;}
  int nextSpeed=retained;if(!mode&&!integer(float(speed)*0.59999084f,nextSpeed))return false;
  // 4254c0 decays the retained speed, not the current input magnitude.
  horizontal=hx;vertical=vy;previousX=hx;previousY=vy;heading=angle;speed=nextSpeed;
  if(!mode&&speed<65536){speed=0;heading=4096;previousX=previousY=0;}return true;
 }
};
// Recovered carrier/top-part rules with temporary mouse targeting and simple falling.
struct CraneArt {Scenery scene;int x=0,y=0,minY=0,maxY=0,sprite=0,mass=0;std::array<int,6> bounds{};};
CraneArt decodeCrane(const std::vector<uint8_t>& b,const World& world,int era=0){
 if((era<0||era>3)||b.size()<32||std::memcmp(b.data(),"TNCR",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=b.size()-32||le32(b.data()+28)!=uint32_t(era==3?486:era==2?348:era?200:71))throw std::runtime_error("Invalid crane cache");
 CraneArt out;out.x=int32_t(le32(b.data()+12));out.y=int32_t(le32(b.data()+16));out.minY=int32_t(le32(b.data()+20));out.maxY=int32_t(le32(b.data()+24));
 if(std::abs(int64_t(out.x))>256||std::abs(int64_t(out.y))>256||out.minY>out.maxY||out.minY< -8*65536||out.maxY>8*65536)throw std::runtime_error("Invalid crane bounds");
 out.scene=decodeScenery(std::vector<uint8_t>(b.begin()+32,b.end()),world.w,world.h);if(out.scene.sprites.size()!=1||!out.scene.instances.empty())throw std::runtime_error("Invalid crane artwork");return out;
}
void decodeCarrierContact(const std::vector<uint8_t>& b,CraneArt& out){
 if(b.size()!=40||std::memcmp(b.data(),"TNCC",4)||le32(b.data()+4)!=1||le32(b.data()+36))throw std::runtime_error("Invalid carrier contact cache");
 const int mass=int32_t(le32(b.data()+8));std::array<int,6> bounds;for(int i=0;i<6;i++)bounds[i]=int32_t(le32(b.data()+12+i*4));
 if(mass<=0||mass>100*65536)throw std::runtime_error("Invalid carrier mass");for(int i=0;i<6;i+=2)if(bounds[i]>bounds[i+1]||bounds[i]<-8*65536||bounds[i+1]>8*65536)throw std::runtime_error("Invalid carrier bounds");
 if(bounds[2]!=out.minY||bounds[3]!=out.maxY)throw std::runtime_error("Inconsistent carrier bounds");out.mass=mass;out.bounds=bounds;
}
CraneArt loadCrane(const World& world,int era=0){if(era<0||era>3)throw std::runtime_error("Unreviewed carrier artwork era");const std::string prefix=era==3?"shared-future":era==2?"shared-industrial":era?"shared-medieval":"training1",base=std::string(SDL_GetBasePath())+"world-assets/"+prefix;std::ifstream f(base+"-crane.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing crane cache; run prepare-crane.cjs");auto art=decodeCrane(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world,era);std::ifstream rig(base+"-carrier-contact.bin",std::ios::binary);if(rig)decodeCarrierContact(std::vector<uint8_t>((std::istreambuf_iterator<char>(rig)),{}),art);else if(era)throw std::runtime_error("Missing original era carrier contact metadata");return art;}
struct CraneTarget {int x=0,z=0,part=-1;double worldX=0,worldZ=0,top=0;bool valid=false;};
// Original flying-body command backend (0x4775a0 / 0x477540). Commands are
// signed 16.16 vectors, not cursor destinations. The pointer adapter below
// deliberately does not manufacture physical velocity from mouse displacement.
struct CarrierMotion {
 ContactVector velocity;bool commanded=false,contacted=false,boundaryContact=false;
 bool pending=false;int16_t pendingX=0,pendingZ=0;
 // 492000 stores the most recent type1 packet;491680 consumes the batch
 // before entity updates. Disabled input retains the pending request.
 void queue(int16_t dx,int16_t dz){pendingX=dx;pendingZ=dz;pending=true;}
 // 43b570 initializes descriptor gains8/8. 4254c0 clears six low bits
 // before scaling; negative small deltas intentionally round downward.
 static int32_t relativeAxis(int16_t delta){const int n=int(delta)*8;return (n>=0?n/64:-int((-int64_t(n)+63)/64))*65536;}
 // The producer's filtered view vector is converted to world sum/difference,
 // then418a40 truncates signed packet components toward zero. This does not
 // replace4254c0's separate stateful direction/speed filter with raw deltas.
 bool queueViewVector(int32_t horizontal,int32_t vertical){
  const int64_t sum=int64_t(vertical)+horizontal,difference=int64_t(vertical)-horizontal;
  if(sum<INT32_MIN||sum>INT32_MAX||difference<INT32_MIN||difference>INT32_MAX)return false;
  auto shift=[](int64_t n){return n>=0?n/128:-((-n+127)/128);};const auto dx=shift(sum),dz=shift(difference);
  if(!dx&&!dz)return false;queue(int16_t(uint16_t(dx/256)),int16_t(uint16_t(dz/256)));return true;
 }
 void tick(bool flag20=false,bool disabled=false){if(pending&&!disabled){command(int(pendingX)*256,int(pendingZ)*256,flag20);pending=false;}else stop(flag20);}
 // 48ad10 stages each mass*velocity product through float and integer
 // truncation before dividing by combined mass. A single double average differs.
 static ContactVector captureVelocity(int mass,ContactVector velocity,int loadMass,ContactVector loadVelocity){
  if(mass<=0||loadMass<=0||int64_t(mass)+loadMass>std::numeric_limits<int>::max())throw std::runtime_error("Invalid capture mass");
  auto axis=[&](double a,double b){const auto momentum=[](int m,double v){return std::trunc((float(m)*float(ContactPhysics::quant(v)*65536))*float(1.0/65536));};return double(std::trunc((float(momentum(mass,a)+momentum(loadMass,b))/float(mass+loadMass))*65536.0f))/65536;};
  return {axis(velocity.x,loadVelocity.x),axis(velocity.y,loadVelocity.y),axis(velocity.z,loadVelocity.z)};
 }
 void command(int32_t dx,int32_t dz,bool flag20=false){
  commanded=true;
  auto axis=[&](int32_t input,double previous){
   const int64_t scaled=int64_t(input)*8;
   if(!flag20)return double(scaled)/65536;
   // Match the original single-precision multiply followed by truncation.
   return previous+std::trunc(float(scaled)*float(6553.0/65536))/65536;
  };
  velocity.x=axis(dx,velocity.x);velocity.z=axis(dz,velocity.z);
 }
 void stop(bool flag20=false){if(!flag20)velocity={};}
};
struct Crane {
 CarrierMotion motion;
 int rigMass=0;std::array<int,6> rigBounds{};
 int yaw=0;bool loadFrame=false;PartRotation loadLocalRotation{};double loadLocalY=0;
 bool pendingClick=false;double clickX=0,clickY=0;
 bool magnetControl=false,magnetArmed=false,pendingMagnet=false;MagnetStreaks magnetStreaks;
 uint64_t magnetCueSequence=0;
 std::function<bool(int)> eligible;
 std::function<void(int)> beforeGrab;std::function<bool(int)> tankMember;
 std::function<void(int,bool)> attachmentChanged;
 std::function<void(int)> seekCancelled;
 //-1 retains the existing owner;0 refuses;1 means the registered native event completed.
 std::function<int(int)> captureOwner,releaseOwner,attractionOwner;
 //-1 retains unsupported legacy inspection paths;0/1 are original contact admission.
 std::function<int(int)> nativeCaptureAdmission;
 std::function<void()> magnetToggled; //477750 ->477800 after toggle/release, before new selection.
 std::function<void()> recalled;
 std::function<bool(ContactVector,int,const ContactObstacle*)> sceneObstacleAdmission;std::function<bool(ContactVector,int,int)> bodySweepAdmission;
 Components& c;TrainingSession& training;CraneArt art;WorldSoundSink sound;ContactPhysics* physics=nullptr;bool tutorial=false,visible=false;int held=-1,falling=-1;double velocity=0,x=0,y=0,z=0;ContactVector attachmentPoint;bool attached=false,pointerKnown=false;double pointerX=0,pointerY=0;CraneTarget target;std::string status="Right-click a part to grab; right-click again to drop";
 Crane(Components& components,TrainingSession& session,CraneArt artwork):c(components),training(session),art(std::move(artwork)){restoreRig();}
 void restoreRig(){rigMass=art.mass;rigBounds=art.bounds;loadFrame=false;}
 void captureRig(int id){if(!art.mass)return;const auto& load=physics->world.parts.at(id);if(motion.commanded)motion.velocity=CarrierMotion::captureVelocity(rigMass,motion.velocity,load.mass,physics->states[c.pieces[id].group].velocity);rigMass+=load.mass;for(int axis:{0,4}){rigBounds[axis]=std::min(rigBounds[axis],load.bounds[axis]);rigBounds[axis+1]=std::max(rigBounds[axis+1],load.bounds[axis+1]);}rigBounds[2]+=load.bounds[2]-load.bounds[3];
  if(c.meshes){const auto& part=c.pieces[id];loadLocalRotation=multiplyPartRotation(partRotation(0,-yaw,0),partRotation(part.pitch,part.yaw+part.turn*256+part.spinYaw+part.localYaw,part.roll));loadLocalY=(art.minY-part.maxY)/65536.0;loadFrame=true;}
 }
 ContactBox rigBox(ContactVector delta={},int heading=-1)const{return contactBounds(ContactVector{x,y,z}+delta,rigBounds,heading<0?yaw:heading);}
 bool rigSceneClear(ContactVector delta={},int heading=-1)const{return physics&&art.mass>0&&physics->sceneClear(rigBox(delta,heading),attached?c.pieces[held].group:-1);}
 PartAngularAngles loadAnglesAt(int heading)const{const auto& part=c.pieces[held];return heading==yaw?PartAngularAngles{part.pitch,(part.yaw+part.turn*256+part.spinYaw+part.localYaw)&4095,part.roll}:partRotationAngles(multiplyPartRotation(partRotation(0,heading,0),loadLocalRotation),*c.meshes);}
 ContactSweep physicalSweep(ContactVector destination,int heading,bool recoverInitial=false,bool mapOnly=false)const{
  if(!physics||!art.mass||(attached&&!loadFrame))return {true,true,0,{}};
  for(double value:{destination.x,destination.y,destination.z})if(!std::isfinite(value)||std::abs(value)>32768)return {true,true,0,{}};
  destination={ContactPhysics::quant(destination.x),ContactPhysics::quant(destination.y),ContactPhysics::quant(destination.z)};heading&=4095;const int excluded=attached?c.pieces[held].group:-1;
  if(recoverInitial&&heading!=yaw)return {true,true,0,{}};
  if(heading!=yaw){
   // Circumscribed envelope covers intermediate yaw. A conservative turn
   // rejection is distinct from an actual translational contact.
   const double radius=std::hypot(std::max(std::abs(rigBounds[0]),std::abs(rigBounds[1]))/65536.0,std::max(std::abs(rigBounds[4]),std::abs(rigBounds[5]))/65536.0);
   const ContactBox turn{{x,y+(rigBounds[2]+rigBounds[3])/131072.0,z},{radius,(rigBounds[3]-rigBounds[2])/131072.0,radius},{1,0,0},{0,0,1}};
   auto hit=physics->worldSweep(turn,{},excluded,false,false,mapOnly,{},true,{},mapOnly);if(hit.hit){hit.turnOnly=true;return hit;}
  }
  const ContactPhysics::ObstacleAdmission admit=sceneObstacleAdmission&&attached&&c.pieces[held].entityType==9&&heading==yaw?ContactPhysics::ObstacleAdmission([&](const ContactObstacle* obstacle){return sceneObstacleAdmission(destination,heading,obstacle);}):ContactPhysics::ObstacleAdmission{};
  const ContactPhysics::SweepAdmission bodies=bodySweepAdmission&&held>=0&&!attached?ContactPhysics::SweepAdmission([&](int group,const ContactObstacle*){return group<0||bodySweepAdmission(destination,heading,group);}):ContactPhysics::SweepAdmission{};
  const auto delta=destination-ContactVector{x,y,z};auto hit=physics->worldSweep(rigBox({},heading),delta,excluded,recoverInitial,false,false,bodies,true,admit,mapOnly);
  if(attached){const auto angles=loadAnglesAt(heading);const auto load=contactBounds({x,y+loadLocalY,z},physics->world.parts[held].bounds,angles.yaw);const auto child=physics->worldSweep(load,delta,excluded,recoverInitial,false,false,{},true,admit,mapOnly);if(child.hit&&(!hit.hit||child.fraction<hit.fraction))hit=child;}
  return hit;
 }
 // Backend only: the accepted pointer adapter never enters this path.
 bool tryPhysicalPose(ContactVector destination,int heading,bool recoverInitial=false,bool mapOnly=false){
  sync();if((!motion.commanded&&!mapOnly)||physicalSweep(destination,heading,recoverInitial,mapOnly).hit)return false;
  destination={ContactPhysics::quant(destination.x),ContactPhysics::quant(destination.y),ContactPhysics::quant(destination.z)};heading&=4095;
  const auto loadAngles=attached?loadAnglesAt(heading):PartAngularAngles{};const int previousYaw=yaw;x=destination.x;y=destination.y;z=destination.z;yaw=heading;
  if(attached){auto& part=c.pieces[held];attachmentPoint={x,y+loadLocalY,z};physics->translate(part.group,attachmentPoint-physics->position(held));if(yaw!=previousYaw){part.pitch=loadAngles.pitch;part.roll=loadAngles.roll;part.localYaw=0;part.spinYaw=(loadAngles.yaw-part.yaw-part.turn*256)&4095;}}
  return true;
 }
 // 49c670 clears contact20 before querying, then sets it on collision. The
 // following entity tick uses that result in4775a0/477540. Continuous first
 // contact and the three-unit fixed-point skin are portable safeguards.
 bool preparePhysicalTick(bool disabled=false){
  sync();if(!physics||!art.mass||(attached&&!loadFrame))return false;
  motion.commanded=true;motion.tick(motion.contacted,disabled);motion.contacted=motion.boundaryContact=false;return true;
 }
 bool stepPhysical(int birdYaw,bool disabled=false,bool controlPrepared=false,bool mapOnly=false,const int32_t* sourceHeight=nullptr,const ContactVector* partner=nullptr,ContactVector* forwarded=nullptr){
  if(!controlPrepared){if(!preparePhysicalTick(disabled))return false;}else{sync();if(!physics||!art.mass||(attached&&!loadFrame))return false;}
  motion.velocity.y=0;
  const ContactVector origin{x,y,z};ContactVector destination{x+motion.velocity.x,(sourceHeight?*sourceHeight:physics->world.height(x,z))/65536.0+504480/65536.0,z+motion.velocity.z};
  int heading=(birdYaw+1024)&4095;
  //Requested control modernization: consume the remaining step along map edges.
  //Each leg still sweeps the complete rig/load; object contacts retain their
  //existing response. At most two boundary planes can constrain X/Z movement.
  for(int leg=0;leg<3;leg++){
   const ContactVector start{x,y,z};auto hit=physicalSweep(destination,heading,false,mapOnly);if(hit.turnOnly){heading=yaw;hit=physicalSweep(destination,heading,false,mapOnly);}
   for(size_t tries=0;tries<physics->world.obstacles.size()&&physics->activateContact(hit);tries++)hit=physicalSweep(destination,heading,false,mapOnly);
   if(partner){
    const auto bubble=CoopCraneBubble::sweep(start,destination,*partner);
    if(bubble&&(!hit.hit||bubble->fraction<hit.fraction)){
     const auto delta=destination-start;
     const double fraction=std::max(0.0,bubble->fraction-CoopCraneBubble::PositionEpsilon/delta.length());
     if(fraction>0&&!tryPhysicalPose(start+delta*fraction,heading,false,mapOnly))
      return (ContactVector{x,y,z}-origin).length()>0;
     motion.velocity=CoopCraneBubble::tangent(motion.velocity,bubble->normal);
     if(forwarded)*forwarded=CoopCraneBubble::tangent(*forwarded,bubble->normal);
     auto slide=delta*(1-fraction);
     const double inward=slide.dot(bubble->normal);
     if(inward<0)slide=slide-bubble->normal*inward;
     if(std::hypot(slide.x,slide.z)<CoopCraneBubble::PositionEpsilon)
      return (ContactVector{x,y,z}-origin).length()>0;
     destination=ContactVector{x,y,z}+slide;
     continue;
    }
   }
   if(!hit.hit){const bool moved=tryPhysicalPose(destination,heading,false,mapOnly);return moved||(ContactVector{x,y,z}-origin).length()>0;}
   //Map sliding is a requested modernization: do not feed its projected
   //velocity into next tick's original solid-impact acceleration/rebound.
   //Steady tangent input must retain its commanded speed along the wall.
   if(hit.mapBoundary)motion.boundaryContact=true;else motion.contacted=true;
   physics->contacts++;bool recovering=hit.initial;
   if(recovering){
    //Never rotate an existing overlap; admit only checked separating travel.
    heading=yaw;hit=physicalSweep(destination,heading,true,mapOnly);
    if(!hit.hit){const bool moved=tryPhysicalPose(destination,heading,true,mapOnly);return moved||(ContactVector{x,y,z}-origin).length()>0;}
   }
   const auto delta=destination-start;const double fraction=std::max(0.0,hit.fraction-(delta.length()?3/65536.0/delta.length():0));
   if(fraction>0&&!tryPhysicalPose(start+delta*fraction,heading,recovering,mapOnly))return (ContactVector{x,y,z}-origin).length()>0;
   if(hit.group>=0&&c.stacks[hit.group].size()>1){physics->carrierTankImpulse(hit.group,rigMass,motion.velocity,{x,y,z});return (ContactVector{x,y,z}-origin).length()>0;}
   const auto other=hit.group>=0?physics->states[hit.group].velocity:ContactVector{};
   if((motion.velocity-other).dot(hit.normal)<0){
    if(hit.targetMass>0){const int targetMass=hit.group>=0?hit.targetMass:int(std::min<int64_t>(int64_t(hit.targetMass)*256,std::numeric_limits<int>::max()-rigMass));physics->impulseBody(rigMass,motion.velocity,hit.group,hit.normal,targetMass);}
    else motion.velocity=motion.velocity-hit.normal*motion.velocity.dot(hit.normal);
   }
   if(!hit.mapBoundary)return (ContactVector{x,y,z}-origin).length()>0;
   auto remaining=delta*(1-fraction);const double inward=remaining.dot(hit.normal);if(inward<0)remaining=remaining-hit.normal*inward;
   if(remaining.length()<1.0/65536)return (ContactVector{x,y,z}-origin).length()>0;
   destination=ContactVector{x,y,z}+remaining;
  }
  return (ContactVector{x,y,z}-origin).length()>0;
 }
 void install(Scenery& scene){art.sprite=int(scene.sprites.size());scene.sprites.push_back(art.scene.sprites.at(0));}
 void reset(){if(physics)physics->reset();for(auto& p:c.pieces)if(p.airborne){p.airborne=false;p.offsetX=p.offsetZ=0;p.y=(c.ground.at(p.x*c.dimension+p.z)-p.collisionMinY)/65536.0;}held=falling=-1;attached=false;pointerKnown=pendingClick=magnetControl=magnetArmed=pendingMagnet=false;clickX=clickY=0;attachmentPoint={};motion={};magnetStreaks.clear();yaw=0;restoreRig();velocity=0;visible=false;target={};status="Right-click a part to grab; right-click again to drop";}
 bool allowed(int id,bool includeHeld=false)const{return id>=0&&id<int(c.pieces.size())&&c.pieces[id].active&&(!physics||(id<int(physics->protectedParts.size())&&!physics->protectedParts[id]))&&(includeHeld||id!=held)&&(!eligible||eligible(id))&&(physics||!c.pieces[id].airborne)&&(!tutorial||training.editable(id));}
 bool magnetEnabled()const{return magnetControl?magnetArmed:held>=0;}
 bool queueMagnet(uint64_t cueSequence=0){if(!physics||!art.mass||(tutorial&&!training.control))return false;magnetControl=true;pendingMagnet=true;magnetCueSequence=cueSequence;pendingClick=false;motion.commanded=true;return true;}
 ContactBox magnetBox()const{return contactBounds({x,y,z},art.bounds,(yaw+1024)&4095);}
 std::function<ContactVector()> appliedMagnetAttractionPoint;
 ContactVector magnetSeekPoint()const{
  if(magnetControl&&appliedMagnetAttractionPoint)return appliedMagnetAttractionPoint();
  int radius=0;for(int bound:art.bounds)radius=std::max(radius,std::abs(bound));
  // Composed matrix begins at13a. Offsets13e/14e/15e in477e00
  // select columnY, so the nominal upright magnet attracts downward.
  const auto rotation=partRotation(0,(yaw+1024)&4095,0);return {x-partAngularMul(radius,rotation[0][1])/65536.0,y-partAngularMul(radius,rotation[1][1])/65536.0,z-partAngularMul(radius,rotation[2][1])/65536.0};
 }
 std::function<int()> findMagnetCandidate;
 bool magnetDistance(ContactVector position,int& distance)const{return magnetDistanceFrom({x,y,z},position,distance);}
 static bool magnetDistanceFrom(ContactVector origin,ContactVector position,int& distance){
  if(position.y>=origin.y)return false;const double dx=ContactPhysics::quant(origin.x-position.x)*65536,dz=ContactPhysics::quant(origin.z-position.z)*65536;int xx=0,zz=0;
  if(!CarrierInputFilter::integer(float(float(dx)*float(dx))*float(1.0/65536),xx)||!CarrierInputFilter::integer(float(float(dz)*float(dz))*float(1.0/65536),zz))return false;
  const int64_t squared=int64_t(xx)+zz;if(squared>=262144)return false;distance=int(squared);return true;
 }
 template<class Visitor> void visitMagnetStacks(Visitor visit)const{
  if(!physics)return;
  for(const auto& group:c.stacks){
   if(group.empty())continue;
   const int root=group.front(),top=group.back();
   if(!c.pieces[root].active||!allowed(top)||physics->protectedParts[root])continue;
   visit(root,top,physics->position(root));
  }
 }
 int nearestMagnetPart()const{
  int found=-1,best=262144;
  visitMagnetStacks([&](int root,int,ContactVector point){
   int distance=0;
   if(magnetDistance(point,distance)&&distance<best){best=distance;found=root;}
  });
  return found;
 }
 void forgetMagnetCandidate(int id){if(magnetControl&&id>=0&&size_t(id)<c.pieces.size()&&c.pieces[id].entityType==0)c.pieces[id].state&=~8;}
 int cancelMagnetSeek(){if(held<0||attached)return -1;const int id=held;forgetMagnetCandidate(id);physics->states[c.pieces[id].group].velocity={};physics->launch(id);falling=id;held=-1;restoreRig();return id;}
 std::function<ContactVector()> magnetTogglePoint;
 void prepareMagnet(bool selectTarget=true){
  if(!c.externalComponentState)c.stepComponentState([this](int id){if(physics)physics->attractComponent(id,held);});
  if(!magnetControl||!physics)return;sync();if(tutorial&&!training.control){pendingMagnet=false;return;}
  if(pendingMagnet){pendingMagnet=false;magnetArmed=!magnetArmed;
   if(!magnetArmed){
    if(attached)release(false);
    else if(const int cancelled=cancelMagnetSeek();cancelled>=0&&magnetCueSequence&&seekCancelled)seekCancelled(cancelled);
    status="Magnet switched off";
   }
   if(magnetToggled)magnetToggled();const auto point=magnetTogglePoint?magnetTogglePoint():ContactVector{x,y,z};
   const auto sequence=std::exchange(magnetCueSequence,0);
   if(sound){
    WorldSoundEvent event{4,18,point.x,point.y,point.z};
    if(sequence){event.coopController=1;event.coopInputSequence=sequence;}
    sound(event);
   }
  }
  if(selectTarget)prepareMagnetTarget();
 }
 void prepareMagnetTarget(){
  if(!magnetControl||!physics||!magnetArmed||(tutorial&&!training.control))return;
  if(held>=0&&!attached&&!allowed(held,true)){cancelMagnetSeek();return;}
  if(held<0){const int id=findMagnetCandidate?findMagnetCandidate():nearestMagnetPart();if(id>=0)grab(id,true);}
  if(held>=0&&!attached)attachmentPoint=magnetSeekPoint();
 }
 bool captureMagnet(int id){
  if(!magnetControl||!magnetArmed||attached||id!=held||!allowed(id,true))return false;
  if(captureOwner){const int result=captureOwner(id);if(result>=0){if(result){attachmentPoint=physics->position(id);physics->states[c.pieces[id].group]={};status="Magnet contact captured component";}return result!=0;}}
  const int source=nativeCaptureAdmission?nativeCaptureAdmission(id):-1;if(source==0||(source<0&&(!contactOverlap(physics->box(id),magnetBox())||!physics->captureClear(id))))return false;
  const auto& part=c.pieces[id];const ContactVector destination{x,y+(art.minY-part.maxY)/65536.0,z};const auto delta=destination-physics->position(id);
  //48ad10 parents an overlapping load before the expanded rig owns map bounds.
  //Keep scene/terrain clearance; an independent-load map veto is spurious.
  if(source<0&&physics->worldSweep(physics->box(id),delta,part.group,false,false,false,{},false).hit)return false;
  captureRig(id);physics->translate(part.group,delta);attachmentPoint=physics->position(id);attached=true;physics->states[part.group]={};if(attachmentChanged)attachmentChanged(id,true);status="Magnet contact captured component";return true;
 }
 int pick(double px,double py,int exclude=-1)const{
  int found=-1;double depth=-1e20;
  for(size_t i=0;i<c.pieces.size();i++){const auto& p=c.pieces[i];if(!p.active||int(i)==exclude||int(i)==held||(p.airborne&&!physics))continue;auto pose=c.pose(int(i));const auto& sprite=c.artwork.sprites.at(pose.sprite);int sx=int(std::floor(px))-pose.x,sy=int(std::floor(py))-pose.y;if(sx<0||sy<0||sx>=sprite.width||sy>=sprite.height)continue;size_t q=size_t(sy)*sprite.width+sx;if(sprite.coverage.empty()?!sprite.pixels[q]:!sprite.coverage[q])continue;double d=(p.x+p.offsetX+p.z+p.offsetZ)*156+p.y*128;if(d>=depth){depth=d;found=int(i);}}
  return found;
 }
 CraneTarget locate(double px,double py)const{
  CraneTarget t;int hit=pick(px,py,held);if(hit>=0){const auto& group=c.stacks.at(c.pieces[hit].group);int top=group.back();const auto& p=c.pieces[top];return {p.x,p.z,top,p.x+p.offsetX,p.z+p.offsetZ,p.y+p.maxY/65536.0,true};}
  double distance=1e20;for(int gx=0;gx<c.dimension-1;gx++)for(int gz=0;gz<c.dimension-1;gz++){double ground=physics?std::max(physics->world.height(gx,gz),physics->world.cells.at(gx*c.dimension+gz).water)/65536.0:c.ground.at(gx*c.dimension+gz)/65536.0;double sx=(gx-gz)*24+(c.dimension-1)*24+48,sy=(gx+gz)*12+234-ground*(6*7.9289566e-05*65536);double d=(px-sx)*(px-sx)+(py-sy)*(py-sy);if(d<distance){distance=d;t={gx,gz,-1,double(gx),double(gz),ground,true};}}
  t.valid=distance<=40*40;
  if(t.valid){double difference=(px-((c.dimension-1)*24+48))/24,sum=(py-234+t.top*(6*7.9289566e-05*65536))/12;t.worldX=std::clamp((sum+difference)/2,0.0,double(c.dimension-2));t.worldZ=std::clamp((sum-difference)/2,0.0,double(c.dimension-2));}
  if(t.valid&&physics)t.top=std::max(physics->world.height(t.worldX,t.worldZ),physics->world.cells.at(physics->world.cell(t.worldX,t.worldZ)).water)/65536.0;return t;
 }
 int carriedHealth()const{return attached&&held>=0&&held<int(c.pieces.size())&&c.pieces[held].active&&c.pieces[held].health.known?c.pieces[held].health.value:-1;}
 void sync(){if(held>=0&&!c.pieces[held].active){const int id=held;const bool wasAttached=attached;forgetMagnetCandidate(held);held=-1;attached=false;if(wasAttached&&attachmentChanged)attachmentChanged(id,false);restoreRig();visible=magnetControl;status="Carried part removed";}if(falling>=0&&!c.pieces[falling].active)falling=-1;}
 //477220 changes only the flying root's X/Z. This original return shortcut
 // bypasses travel contacts and preserves height, heading, velocity and load.
 bool returnToFactory(double destinationX,double destinationZ,const std::function<void(ContactVector)>& departure={}){sync();if(!physics||!visible||!std::isfinite(destinationX)||!std::isfinite(destinationZ)||destinationX<0||destinationZ<0||destinationX>=physics->world.dimension||destinationZ>=physics->world.dimension||(attached&&!loadFrame))return false;const ContactVector origin{x,y,z},destination{ContactPhysics::quant(destinationX),y,ContactPhysics::quant(destinationZ)};if(departure)departure(origin);const auto delta=destination-origin;x=destination.x;z=destination.z;if(attached){physics->translate(c.pieces[held].group,delta);attachmentPoint=attachmentPoint+delta;}if(recalled)recalled();pointerKnown=false;status="Returned to Part-o-matic";return true;}
 void pointer(double px,double py){sync();if(tutorial&&!training.control){if(held<0)visible=false;return;}magnetControl=magnetArmed=pendingMagnet=false;if(physics&&held>=0&&pointerKnown&&px==pointerX&&py==pointerY)return;pointerKnown=true;pointerX=px;pointerY=py;target=locate(px,py);visible=target.valid;if(!visible)return;x=target.worldX;z=target.worldZ;
  if(held>=0){auto& p=c.pieces[held];if(physics){attachmentPoint={x,target.top-p.minY/65536.0+3.2,z};if(attached)physics->translate(p.group,attachmentPoint-physics->position(held));y=attachmentPoint.y+p.maxY/65536.0-art.minY/65536.0;}else{p.x=target.x;p.z=target.z;p.offsetX=x-p.x;p.offsetZ=z-p.z;p.y=target.top-p.minY/65536.0+0.8;y=p.y+p.maxY/65536.0-art.minY/65536.0;}}
  else y=target.top-art.minY/65536.0+(physics?3.2:0.1);
 }
 bool grab(int id,bool keepCarrier=false){sync();if(held>=0||(!physics&&falling>=0)){status="Wait for the released part to land";return false;}if(id<0||id>=int(c.pieces.size())||!c.pieces[id].active){status="Point at a tank part";return false;}
  if(keepCarrier&&(!physics||!art.mass))return false;
  if(tutorial&&!training.control){status="Tutorial controls locked - Space skips narration";return false;}
  const auto& group=c.stacks.at(c.pieces[id].group);if(group.empty())return false;id=group.back();if(!allowed(id)){status="This part is unavailable to this carrier";return false;}
  // 0x477980 / 0x4985e0 select and detach the top component, not the whole tank.
  const bool wasStacked=group.size()>1||(tankMember&&tankMember(id));if(beforeGrab)beforeGrab(id);if(!c.detachTop(id))return false;auto& p=c.pieces[id];p.airborne=true;if(wasStacked)p.y+=0.5;
  if(keepCarrier&&p.entityType==0){p.state=wasStacked?p.state|9:(p.state&~1)|8;p.assemblyLockTicks=wasStacked?12:0;}
  held=id;attached=!physics;if(!keepCarrier){x=p.x+p.offsetX;z=p.z+p.offsetZ;}if(physics){physics->forget(id);attachmentPoint=keepCarrier?magnetSeekPoint():physics->position(id)+ContactVector{0,3.2,0};falling=-1;}if(!keepCarrier)y=(physics?attachmentPoint.y:p.y)+p.maxY/65536.0-art.minY/65536.0;visible=true;if(!magnetControl)worldSound(sound,4,18,x,p.y,z);status=attached?"Carrying top part - right-click to release":"Magnet pulling part toward claw";return true;
 }
 bool release(bool requireTarget=true){sync();if(held<0||(requireTarget&&!target.valid))return false;if(tutorial&&!training.control){status="Tutorial controls locked - Space skips narration";return false;}if(releaseOwner){const int id=held,result=releaseOwner(id);if(result>=0){if(result){forgetMagnetCandidate(id);velocity=0;status="Released - falling to terrain or stack";}return result!=0;}}auto& p=c.pieces[held];if(!physics)p.offsetX=p.offsetZ=0;p.y-=0.25;/* A carried part keeps its own velocity; crane travel is a parent transform, not a throw. */if(physics)physics->launch(held,attached?physics->states[p.group].velocity:ContactVector{});if(!magnetControl)worldSound(sound,4,18,p.x+p.offsetX,p.y,p.z+p.offsetZ);falling=held;forgetMagnetCandidate(held);held=-1;attached=false;if(attachmentChanged)attachmentChanged(falling,false);restoreRig();velocity=0;status="Released - falling to terrain or stack";return true;}
 bool click(double px,double py){pointer(px,py);return held>=0?release():grab(pick(px,py));}
 // The source input produces a request; entity mutation happens on the shared
 // clock. Covered-pixel coordinates remain a temporary targeting adapter:
 // original type5 packets carry no part identity and toggle magnet state.
 bool queueClick(double px,double py){if(!std::isfinite(px)||!std::isfinite(py)||(tutorial&&!training.control))return false;pendingClick=true;clickX=px;clickY=py;return true;}
 bool consumeClick(){if(!pendingClick)return false;const double px=clickX,py=clickY;pendingClick=false;return click(px,py);}
 void step(bool magnetPrepared=false,int preparedNativeAttraction=-1,bool nativeRigContacts=false,bool advancePhysics=true){if(!magnetPrepared)magnetStreaks.clear();consumeClick();if(!magnetPrepared)prepareMagnet();sync();if(physics){physics->tutorial=tutorial;int seeking=-1;ContactVector seek;
  if(held>=0&&!attached&&(!tutorial||training.control)){
   const int nativeAttraction=held==preparedNativeAttraction?1:attractionOwner?attractionOwner(held):-1;if(nativeAttraction<0){
   // 0x477d50 attracts a free part at half the remaining distance. Once
   // 0x48ad10 captures it, parenting excludes independent rolling (0x499f80).
   const auto difference=attachmentPoint-physics->position(held);seeking=held;
   auto half=[](double n){return std::floor(ContactPhysics::quant(n)*65536/2)/65536.0;};
   seek={half(difference.x),half(difference.y),half(difference.z)};
   if(magnetControl&&magnetArmed){const auto target=physics->position(held);auto fixed=[](ContactVector p){return MagnetStreaks::Point{int32_t(std::llround(p.x*65536)),int32_t(std::llround(p.y*65536)),int32_t(std::llround(p.z*65536))};};magnetStreaks.emit(fixed(attachmentPoint),fixed(target),[this](){return physics->random();});}
   // Retain the convergence envelope, but resolve the final alignment through
   // contacts too. A part above the magnet's lower plane cannot be captured.
   if(!magnetControl&&difference.length()<=1.0/32)seek=difference.y>=0?difference:ContactVector{};
   }
  }
  // Physical carriers own a captured load's response. Pointer-only Training
  // has no simulated flying root and keeps its accepted contact adapter.
  if(seeking>=0)physics->requestRootMotion(c.pieces[seeking].group,true);
  auto parent=[this,nativeRigContacts](){return !nativeRigContacts&&attached&&loadFrame&&motion.commanded?ContactParentBody{c.pieces[held].group,rigMass,{x,y,z},&motion.velocity,&motion.contacted}:ContactParentBody{};};
  if(advancePhysics){if(magnetControl&&!nativeRigContacts)physics->step(held,seeking,seek,[this,&parent](int id){if(!captureMagnet(id))return false;physics->parentBody=parent();return true;},parent());else physics->step(held,seeking,seek,{},parent());}
  sync();if(seeking>=0&&c.pieces[seeking].active&&!attached){const auto difference=attachmentPoint-physics->position(seeking);
   // The level inspection carrier aligns the part's visual top to the magnet
   // bottom. Exact original magnet collision bounds/0x496750 transforms remain
   // unported; proximity alone must not attach an obstructed or underside part.
   if(!magnetControl&&difference.length()<1.0/65536&&difference.y>=0&&physics->captureClear(seeking)){captureRig(seeking);attached=true;physics->states[c.pieces[seeking].group]={};if(attachmentChanged)attachmentChanged(seeking,true);status="Carrying attached part - right-click to release";}
   else status="Magnet seeking - contact may obstruct pickup";
  }
  if(falling>=0&&!physics->moving(falling)){falling=-1;status=physics->status;}else if(falling>=0)status=physics->status;return;}if(falling<0)return;auto& p=c.pieces[falling];double landing=(c.ground.at(p.x*c.dimension+p.z)-p.collisionMinY)/65536.0;int base=-1;
  for(size_t i=0;i<c.pieces.size();i++){const auto& q=c.pieces[i];if(int(i)==falling||!q.active||q.airborne||q.x!=p.x||q.z!=p.z)continue;double top=q.y+(q.maxY-p.minY)/65536.0;if(top>landing){landing=top;base=int(i);}}
  velocity-=0.035;p.y+=velocity;if(p.y>landing)return;p.y=landing;p.airborne=false;bool attached=false;if(base>=0)attached=tutorial?training.stack(falling,c.pieces[base].group):c.stack(falling,c.pieces[base].group);status=attached?"Part attached to tank":"Part landed";falling=-1;velocity=0;
 }
 std::vector<std::pair<double,SceneryInstance>> instances()const{if(!visible&&held<0)return {};const double scale=6*7.9289566e-05*65536;int px=int(std::lround((x-z)*24+(c.dimension-1)*24+48)),py=int(std::lround((x+z)*12+234-y*scale));return {{(x+z)*156+y*128,{px+art.x,py+art.y,art.sprite}}};}
};
bool craneMouseEvent(Crane& crane,SDL_Renderer* renderer,SDL_Event& event,double cameraX,double cameraY,int messageTop,float& mouseX,float& mouseY,bool& present,int viewLeft=0,int viewTop=-1,int viewRight=W){
 if(event.type!=SDL_EVENT_MOUSE_MOTION&&event.type!=SDL_EVENT_MOUSE_BUTTON_DOWN)return false;
 if(!SDL_ConvertEventToRenderCoordinates(renderer,&event))throw std::runtime_error(SDL_GetError());
 mouseX=event.type==SDL_EVENT_MOUSE_MOTION?event.motion.x:event.button.x;mouseY=event.type==SDL_EVENT_MOUSE_MOTION?event.motion.y:event.button.y;present=true;
 if(viewTop<0)viewTop=crane.physics?102:90;
 if(event.type!=SDL_EVENT_MOUSE_BUTTON_DOWN||event.button.button!=SDL_BUTTON_RIGHT||mouseX<viewLeft||mouseX>=viewRight||mouseY<viewTop||mouseY>=messageTop)return false;
 return crane.click(mouseX+cameraX,mouseY+cameraY);
}
std::array<int,2> cranePixel(const Components& c,int id){const auto pose=c.pose(id);const auto& s=c.artwork.sprites.at(pose.sprite);int best=-1;double score=1e20;for(int y=0;y<s.height;y++)for(int x=0;x<s.width;x++){size_t q=size_t(y)*s.width+x;if(s.coverage.empty()?!s.pixels[q]:!s.coverage[q])continue;double d=(x-s.width/2.0)*(x-s.width/2.0)+(y-s.height/2.0)*(y-s.height/2.0);if(d<score){score=d;best=int(q);}}if(best<0)throw std::runtime_error("Empty component sprite");return {pose.x+best%s.width,pose.y+best/s.width};}
void craneTests(const World& world,Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* label){checks++;if(!ok)throw std::runtime_error(label);};auto& c=crane.c;auto& training=crane.training;auto reset=[&](){training.reset();crane.reset();crane.tutorial=false;};auto clickPart=[&](int id){auto p=cranePixel(c,id);return crane.click(p[0],p[1]);};auto settle=[&](){for(int i=0;i<80&&crane.falling>=0;i++)crane.step();check(crane.falling<0,"Crane release settles in bounded time");};
 reset();check(!crane.grab(-1)&&!crane.grab(7),"Reject invalid crane candidate");
 for(int id=0;id<7;id++){const auto p=cranePixel(c,id);check(crane.pick(p[0],p[1])==id,"Covered-pixel picking identifies each source part");}
 const auto initial=c.pieces[1];check(clickPart(1)&&crane.held==1&&c.pieces[1].airborne,"Mouse pickup attaches engine to carrier");check(!crane.grab(2),"Carrier accepts one part only");check(c.pieces[1].y==initial.y,"Loose pickup preserves world position before carrier motion");check(!c.move(1,1,0),"Legacy move cannot mutate a carried part");
 auto track=cranePixel(c,0);crane.pointer(track[0],track[1]);check(crane.target.part==0&&c.pieces[1].x==3&&c.pieces[1].z==53,"Pointer targets track landing cell");double before=c.pieces[1].y;check(crane.release()&&crane.held<0&&crane.falling==1,"Release clears carrier and enables falling");check(c.pieces[1].y==before-0.25,"Recovered release Y offset");settle();check(c.stacks[0]==std::vector<int>({0,1}),"Dropping engine onto tracks assembles automatically");
 check(clickPart(2),"Radar pickup");auto engine=cranePixel(c,1);crane.pointer(engine[0],engine[1]);check(crane.release(),"Radar drop");settle();check(c.stacks[0]==std::vector<int>({0,1,2}),"Mouse construction creates original initial tank");training.step();check(training.vm.flags[1]&&!training.protectedObjects[10],"Crane-built tank satisfies tutorial construction");
 const double radarBefore=c.pieces[2].y;check(crane.grab(0)&&crane.held==2,"Grabbing tank peels its top radar");check(c.pieces[2].y==radarBefore+0.5,"Recovered top-member lift offset");check(c.stacks[0]==std::vector<int>({0,1})&&c.stacks[2]==std::vector<int>({2}),"Top removal preserves lower assembly");check(training.vm.tankCount(0)==0,"Removing radar relinquishes approximate unit ownership");
 const auto ground=c.focus(4);crane.pointer(ground[0]+160,ground[1]+120);if(!crane.target.valid){auto p=c.focus(0);crane.pointer(p[0]+90,p[1]+30);}check(crane.target.valid,"Terrain drop target");check(crane.release(),"Terrain release");settle();check(c.stacks[2].size()==1&&!c.pieces[2].airborne,"Terrain drop remains loose");
 reset();crane.tutorial=true;training.step();check(!crane.grab(1),"Original tutorial control mask blocks pickup during narration");training.control=true;check(!crane.grab(3)&&!crane.grab(5),"Protected wrapper blocks pickup");training.protectedObjects[3]=false;check(crane.grab(3),"Released wrapper permits pickup");const auto lockedPose=c.pieces[3];training.control=false;auto lockedTarget=cranePixel(c,0);crane.pointer(lockedTarget[0],lockedTarget[1]);check(c.pieces[3].x==lockedPose.x&&c.pieces[3].z==lockedPose.z&&c.pieces[3].y==lockedPose.y,"Tutorial mask also blocks carry motion");training.control=true;c.remove(3);crane.sync();check(crane.held<0&&!c.pieces[3].active,"Script removal invalidates carried reference");
 reset();check(crane.grab(2),"Ground reset fixture");crane.reset();check(!c.pieces[2].airborne&&crane.held<0&&crane.falling<0,"Reset clears carry and fall state");
 reset();check(clickPart(2),"Invalid order fixture");track=cranePixel(c,0);crane.pointer(track[0],track[1]);crane.release();settle();check(c.stacks[0].size()==1&&c.stacks[2].size()==1,"Radar directly on tracks does not attach");
 // Masked black is pickable; uncovered pixels in the same sprite are not.
 reset();auto pose=c.pose(1);auto& sprite=c.artwork.sprites.at(pose.sprite);bool black=false,hole=false;for(size_t i=0;i<sprite.pixels.size();i++){int px=pose.x+int(i%sprite.width),py=pose.y+int(i/sprite.width);if(sprite.coverage[i]&&!sprite.pixels[i]){check(crane.pick(px,py)==1,"Opaque black participates in picking");black=true;break;}}check(black,"Engine includes covered black");for(size_t i=0;i<sprite.coverage.size();i++)if(!sprite.coverage[i]){check(crane.pick(pose.x+int(i%sprite.width),pose.y+int(i/sprite.width))<0,"Transparent sprite hole rejects picking");hole=true;break;}check(hole,"Engine has transparent outside pixels");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-crane.bin",std::ios::binary);std::vector<uint8_t> valid((std::istreambuf_iterator<char>(f)),{});for(int mode=0;mode<6;mode++){auto b=valid;if(mode==0)b.pop_back();if(mode==1)b[4]=3;if(mode==2)b[28]=72;if(mode==3)b[15]=127;if(mode==4)b[23]=127;if(mode==5)b.push_back(0);bool rejected=false;try{decodeCrane(b,world);}catch(const std::exception&){rejected=true;}check(rejected,"Reject malformed crane cache");}
 const auto legacy=decodeCrane(valid,world);check(legacy.mass==0&&legacy.scene.sprites[0].pixels==crane.art.scene.sprites[0].pixels,"Legacy artwork remains byte-compatible; absent companion marks rig physics unavailable");
 std::ifstream rigFile(std::string(SDL_GetBasePath())+"world-assets/training1-carrier-contact.bin",std::ios::binary);std::vector<uint8_t> rigBytes((std::istreambuf_iterator<char>(rigFile)),{});
 for(int field:{0,4,8,12,20,36}){auto bad=rigBytes;for(int byte=0;byte<4;byte++)bad[field+byte]=255;bad[field+3]=127;auto art=legacy;bool rejected=false;try{decodeCarrierContact(bad,art);}catch(const std::exception&){rejected=true;}check(rejected&&art.mass==0,"Reject malformed carrier companion atomically");}
 reset();std::cout<<checks<<" native crane grabbing checks passed\n";
}
void craneInputTests(SDL_Window* window,SDL_Renderer* renderer,Crane& crane){
 int checks=0;auto check=[&](bool ok,const char* message){checks++;if(!ok)throw std::runtime_error(message);};
 for(auto size:{std::array<int,2>{1280,960},{1400,700},{700,1100}}){
  check(SDL_SetWindowSize(window,size[0],size[1]),"Resize crane input test");SDL_SyncWindow(window);SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);tanktics::present60(renderer);
  crane.training.reset();crane.reset();crane.tutorial=false;if(crane.physics){crane.physics->launch(1,{.5,0,0});crane.physics->states[1].grounded=true;crane.step();if(!crane.physics->moving(1))throw std::runtime_error("SDL pickup fixture must still be sliding");}const auto source=cranePixel(crane.c,1);double cameraX=source[0]-320,cameraY=source[1]-240;float mx=-1,my=-1;bool present=false;
  auto button=[&](float logicalX,float logicalY,int which=SDL_BUTTON_RIGHT){SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.windowID=SDL_GetWindowID(window);event.button.button=Uint8(which);check(SDL_RenderCoordinatesToWindow(renderer,logicalX,logicalY,&event.button.x,&event.button.y),"Convert test mouse to resized window");return craneMouseEvent(crane,renderer,event,cameraX,cameraY,430,mx,my,present);};
  check(!button(320,240,SDL_BUTTON_LEFT)&&crane.held<0,"Left-click does not grab parts");check(button(320,240)&&crane.held==1,"Right-click picks engine through actual SDL event conversion");if(crane.physics)for(int tick=0;tick<12;tick++)crane.step();
  check(!button(320,20)&&crane.held==1,"HUD click does not release carried part");check(!button(320,450)&&crane.held==1,"Message click does not release carried part");check(!button(-20,240)&&crane.held==1,"Letterbox click does not release carried part");
  const auto lower=cranePixel(crane.c,0);cameraX=lower[0]-320;cameraY=lower[1]-240;check(button(320,240)&&crane.falling==1&&crane.held<0,"Panned-camera right-click releases over intended track");for(int i=0;i<80;i++)crane.step();check(crane.c.stacks[0]==std::vector<int>({0,1}),"Resized mouse pickup/drop builds correct assembly");
 }
 crane.training.reset();crane.reset();std::cout<<checks<<" native SDL crane input checks passed\n";
}
