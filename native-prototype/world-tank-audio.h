#pragma once
// Recovered tank responses / engine sample rules; portable drive-force adapter.
// Direct translation of 408060's asymmetric approach; its second force parameter is unused.
inline int tankEngineRate(int force,int previous){
 int64_t n=force;if(n<0)n=-n;if(n<100)n+=20;int target=(n%250)*400+(n?5500:0);
 if(previous<4000){if(previous<target)target=std::min(target,previous+6000);else target=std::max(target,previous-70);}
 else if(previous<target)target=std::min(target,previous+5050);else target=std::max(target,previous-2500);
 return std::min(target,28400);
}
struct TankEngineSound {bool ready=false,audible=false;int radar=-1,bank=0,sample=-1,tail=0,pitch=1500,rate=0,volume=0,pan=64,distance=0;ContactVector position;};
// Original persistent device identity is the global actor slot; generation guards reuse.
struct DeviceAmbientSource {int slot=-1;uint64_t generation=0;int nativeClass=0,era=0,state=0,speed=0;ContactVector position;int effectKind=-1,radius=0;};
struct TankResponse {int unit,event,rank=0;};
struct TankAudio {
 TankDrive& drive;WorldAudio& audio;std::vector<TankEngineSound> engines;TankEngineSound magnet;std::array<int,8> channels{{-1,-1,-1,-1,-1,-1,-1,-1}};std::vector<TankResponse> responses;
 //407070 appends transient slot IDs at512 after the native actor table.
 static constexpr int PersistentSources=512+912;
 std::function<std::vector<DeviceAmbientSource>()> deviceSources;std::vector<TankEngineSound> devices=std::vector<TankEngineSound>(PersistentSources);std::vector<uint64_t> deviceGenerations=std::vector<uint64_t>(PersistentSources);
 int groupResponseCooldown=0;std::function<int(int,int)> rank;
 //4065a0 initializes pitch step from response67 sample rate /24.
 static int responseRate(int base,int rank){return base-(base/24)*std::clamp(rank,0,5);}
 static float responseGain(int rank){return (std::clamp(rank,0,5)+20)*4/127.0f;}
 //407070 uses the global track variant, independently of tank ownership.
 static std::pair<int,int> movementSample(int variant){if(variant>=0&&variant<=3)return {0,variant+12};if(variant>=4&&variant<=8)return {1,variant+9};if(variant>=9&&variant<=14)return {2,variant+2};if(variant>=15&&variant<=20)return {3,variant+1};if(variant>=21&&variant<=24)return {4,variant+38};return {-1,-1};}
 TankAudio(TankDrive& d,WorldAudio& a):drive(d),audio(a),engines(d.c.stacks.size()){}
 void reset(){groupResponseCooldown=0;engines.assign(drive.c.stacks.size(),{});magnet={};devices.assign(PersistentSources,{});deviceGenerations.assign(PersistentSources,0);channels.fill(-1);responses.clear();audio.reset();}
 void stop(int group){for(size_t key=0;key<channels.size();key++)if(channels[key]==group){audio.stopLoop(int(key));channels[key]=-1;}}
 bool request(int group,int event,int level=-1){
  if(group<0||group>=int(drive.c.stacks.size())||(event!=0&&event!=1&&event!=3&&event!=4&&event!=8&&event!=10))return false;
  if(event==4){if(groupResponseCooldown)return false;groupResponseCooldown=15;}
  // Removal invalidates queued commands/readiness for that assembly.
  if(event==8)responses.erase(std::remove_if(responses.begin(),responses.end(),[&](const auto& r){return r.unit==group;}),responses.end());
  if(std::any_of(responses.begin(),responses.end(),[&](const auto& r){return r.unit==group&&r.event==event;}))return false;
  auto at=std::find_if(responses.begin(),responses.end(),[&](const auto& r){return event<r.event;});responses.insert(at,{group,event,event==10?0:std::clamp(level>=0?level:rank?rank(group,event):0,0,5)});if(responses.size()>5)responses.pop_back();return true;
 }
 //407070 class3/subtype1: active electromagnet, independent of whether a
 // load has latched. Shares the original eight persistent sources with tanks.
 void stepMagnet(double listenerX,double listenerZ){
  const auto& crane=drive.crane;if(!crane.magnetControl||!crane.magnetArmed){stop(-2);magnet={};return;}
  const auto spatial=worldSoundSpatial({4,54,crane.x,crane.y,crane.z},listenerX,listenerZ);int volume=spatial.volume>>1;if(volume>=16)volume-=15;
  const auto* clip=audio.clip(4,54);const int base=clip?clip->rate:11025;const bool continuing=magnet.audible&&volume>0;const int difference=magnet.distance-spatial.distance,doppler=continuing?(difference<0?-((-difference)>>9):difference>>9):0,target=std::clamp(base+doppler,1000,48000);
  magnet.bank=4;magnet.sample=54;magnet.position={crane.x,crane.y,crane.z};magnet.rate=continuing?magnet.rate+std::clamp(target-magnet.rate,-200,200):target;magnet.volume=continuing?magnet.volume+std::clamp(volume-magnet.volume,-5,5):volume;magnet.pan=continuing?magnet.pan+std::clamp(spatial.pan-magnet.pan,-5,5):spatial.pan;magnet.distance=spatial.distance;magnet.audible=volume>0;if(!magnet.audible)stop(-2);
 }
 //407070 class13/17/26/30; no random draw or player-control eligibility.
 static std::pair<int,int> deviceSample(const DeviceAmbientSource& d){
  if(d.effectKind>=0)return d.effectKind==1?std::make_pair(4,55):std::make_pair(-1,-1);
  if(d.nativeClass==26)return d.radius>0&&d.radius<0xb0000?std::make_pair(4,63):std::make_pair(-1,-1);
  if(d.nativeClass==13){static const int samples[]={16,20,17,22};if(d.era>=0&&d.era<4)return {d.era,samples[d.era]};}
  int bank=-1,base=0;if(d.nativeClass==17){if(d.era==0){bank=4;base=56;}else if(d.era==1){bank=1;base=10;}else if(d.era==2){bank=2;base=8;}else if(d.era==3||d.era==4){bank=3;base=12;}}
  else if(d.nativeClass==30){if(d.era==1){bank=1;base=10;}else if(d.era==2){bank=2;base=8;}else if(d.era==3){bank=3;base=12;}else if(d.era==4){bank=4;base=56;}}
  return bank<0?std::make_pair(-1,-1):std::make_pair(bank,base+((~d.state&1)?2:0));
 }
 void stepDevices(double listenerX,double listenerZ){
  std::array<bool,PersistentSources> seen{};
  if(deviceSources)for(const auto& d:deviceSources()){
   if(d.slot<0||d.slot>=PersistentSources||!d.generation||seen[d.slot]||((d.slot<512)!=(d.effectKind<0)))continue;seen[d.slot]=true;auto& e=devices[d.slot];const auto sample=deviceSample(d);const int id=-3-d.slot;
   if(deviceGenerations[d.slot]!=d.generation||e.bank!=sample.first||e.sample!=sample.second){stop(id);e={};deviceGenerations[d.slot]=d.generation;}
   if(sample.first<0){stop(id);e={};continue;}
   const auto spatial=worldSoundSpatial({sample.first,sample.second,d.position.x,d.position.y,d.position.z},listenerX,listenerZ);int volume=spatial.volume;
   if(d.effectKind==1){}else if(d.nativeClass==26)volume>>=3;else if(d.nativeClass==13)volume=d.era==1?volume>>3:d.era==3?volume>>2:volume/10;else if(d.nativeClass==17)volume>>=d.era==1?3:4;else volume=volume*6/10;
   const auto* clip=audio.clip(sample.first,sample.second);int target=clip?clip->rate:11025;if(d.nativeClass==13)target=d.speed>7?target*2:target+d.speed*1000;else if(d.nativeClass==17)target+=2500;else if(d.nativeClass==26)target+=1100-100*(d.radius>>16);
   const bool continuing=e.audible&&volume>0;const int difference=e.distance-spatial.distance;target+=continuing?(difference<0?-((-difference)>>9):difference>>9):0;target=std::clamp(target,1000,48000);
   e.bank=sample.first;e.sample=sample.second;e.position=d.position;e.rate=continuing?e.rate+std::clamp(target-e.rate,-200,200):target;e.volume=continuing?e.volume+std::clamp(volume-e.volume,-5,5):volume;e.pan=continuing?e.pan+std::clamp(spatial.pan-e.pan,-5,5):spatial.pan;e.distance=spatial.distance;e.audible=volume>0;if(!e.audible)stop(id);
  }
  for(int slot=0;slot<PersistentSources;slot++)if(!seen[slot]){if(devices[slot].audible)stop(-3-slot);devices[slot]={};deviceGenerations[slot]=0;}
 }
 void step(double listenerX,double listenerZ){
  if(groupResponseCooldown)--groupResponseCooldown;stepMagnet(listenerX,listenerZ);stepDevices(listenerX,listenerZ);
  engines.resize(drive.c.stacks.size());if(!drive.enabled){for(size_t group=0;group<engines.size();group++){stop(int(group));engines[group]={};}responses.clear();audio.stopResponse();return;}
  for(int group=0;group<int(engines.size());group++){
   auto& e=engines[group];const auto stats=drive.actorEligible?drive.actorStats(group):drive.stats(group);int radar=-1;
   if(drive.c.stacks[group].size()>1)for(int id:drive.c.stacks[group])if(drive.c.pieces[id].active&&drive.c.pieces[id].kind==3&&drive.c.pieces[id].variant==0&&id!=drive.crane.held)radar=id;
   if(radar!=e.radar){if(e.radar>=0)request(group,8);if(radar>=0)request(group,10);stop(group);e={};e.radar=radar;}
   e.ready=stats.active;
   if(!stats.active){stop(group);e={};e.radar=radar;continue;}
   // Floating boats use wrapper velocity, not the grounded driven[] path.
   const auto& order=drive.orders[group];const bool floating=drive.physics.motionRootFlags&&(drive.data.tracks[drive.c.pieces[stats.tracks].variant].flags&3)==3&&drive.physics.states[group].submerged;
   const bool propulsion=drive.physics.driven[group]||(floating&&order.commanded&&(order.velocity.x!=0||order.velocity.z!=0));
   const bool running=order.next<order.route.size()&&(order.actor||drive.controls())&&propulsion;
   const int variant=drive.c.pieces[stats.tracks].variant;e.position=drive.physics.position(stats.tracks);const auto clip=movementSample(variant);e.bank=clip.first;e.sample=clip.second;
   if(e.tail){e.tail--;e.pitch=std::max(1500,e.pitch-800);}
   if(running){
    // The portable driver has no original +b7 force accumulator. Estimate its
    // capped force from the speed error; keep the original rate policy intact.
    const double desired=drive.maxSpeed(group,e.position.x,e.position.z),actual=std::hypot(drive.physics.states[group].velocity.x,drive.physics.states[group].velocity.z);
    const double error=desired-actual,change=std::min(.125,std::abs(error));int force=int(std::trunc(drive.physics.mass(group)*change*change/2));if(error<0)force=-force;
    e.tail=15;e.pitch=tankEngineRate(force,e.pitch);
   }
   if(e.sample<0||(!running&&!e.tail)||e.pitch<=1500){stop(group);e.audible=false;e.rate=e.volume=0;continue;}
   auto spatial=worldSoundSpatial({e.bank,e.sample,e.position.x,e.position.y,e.position.z},listenerX,listenerZ);
   int volume=spatial.volume-(spatial.volume>>3);if(volume>30)volume-=(volume-20)>>1;
   const bool continuing=e.audible&&volume>0;const int difference=e.distance-spatial.distance,doppler=continuing?(difference<0?-((-difference)>>9):difference>>9):0,target=std::clamp(e.pitch+doppler,1000,48000);
   e.rate=continuing?e.rate+std::clamp(target-e.rate,-200,200):target;e.volume=continuing?e.volume+std::clamp(volume-e.volume,-5,5):volume;e.pan=continuing?e.pan+std::clamp(spatial.pan-e.pan,-5,5):spatial.pan;e.distance=spatial.distance;e.audible=volume>0;
   if(!e.audible){e.rate=e.volume=0;stop(group);}
  }
 }
 void pump(bool paused=false){
  if(paused){for(size_t key=0;key<channels.size();key++)audio.stopLoop(int(key));channels.fill(-1);return;}
  if(!audio.ready()){responses.clear();return;}
  std::vector<int> requests;for(int group=0;group<int(engines.size());group++)if(engines[group].audible)requests.push_back(group);if(magnet.audible)requests.push_back(-2);for(int slot=0;slot<PersistentSources;slot++)if(devices[slot].audible)requests.push_back(-3-slot);
  auto source=[&](int id)->const TankEngineSound&{return id==-2?magnet:id<=-3?devices[-3-id]:engines[id];};std::stable_sort(requests.begin(),requests.end(),[&](int a,int b){return source(a).distance<source(b).distance;});if(requests.size()>channels.size())requests.resize(channels.size());
  for(size_t key=0;key<channels.size();key++)if(channels[key]!=-1&&std::find(requests.begin(),requests.end(),channels[key])==requests.end()){audio.stopLoop(int(key));channels[key]=-1;}
  for(int id:requests){const auto& e=source(id);auto key=std::find(channels.begin(),channels.end(),id);if(key==channels.end())key=std::find(channels.begin(),channels.end(),-1);if(key==channels.end())continue;*key=id;audio.setLoop(int(key-channels.begin()),e.bank,e.sample,e.volume/127.0f,e.pan,e.rate,e.distance);}
  audio.pumpLoops();
  if(!audio.volume()){responses.clear();audio.stopResponse();return;}
  if(!audio.responsePlaying()&&!responses.empty()){const auto request=responses.front();responses.erase(responses.begin());const auto* base=audio.clip(4,67);audio.playResponse(4,67+request.event,responseGain(request.rank),responseRate(base?base->rate:11025,request.rank));}
 }
};
