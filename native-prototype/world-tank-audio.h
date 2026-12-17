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
struct DeviceAmbientSource {int slot=-1;uint64_t generation=0;int nativeClass=0,era=0,state=0,speed=0;ContactVector position;int effectKind=-1,radius=0;
 //407070 class11 reads the active rig's previous applied X/Z for pitch.
 ContactVector referencePosition{};bool referenceKnown=false,parented=true,acid=false;
};
struct CoopRadarResponse {int player=-1;ContactVector position{};};
struct TankResponse {int unit,event,rank=0;CoopRadarResponse radar{};};
//408550/4086b0 share the existing response storage and SDL channel.
//unit is a normalized original actor-table address in native mode, not a
//generation-filtered live query: the drain does not dereference queued actors.
struct NativeTankResponsePolicy {
 struct Playback {int unit,event,parameter,rate;uint8_t volume;CoopRadarResponse radar{};int sample()const{return event+0x43;}};
 enum Result {Filtered,Suppressed,Dropped,Queued,Immediate};
 std::vector<TankResponse>& queue;uint8_t& groupCooldown;int32_t& damageCountdown;int baseRate=0;
 NativeTankResponsePolicy(std::vector<TankResponse>& q,uint8_t& cooldown,int32_t& damage):queue(q),groupCooldown(cooldown),damageCountdown(damage){}
 void initialize(int rate){baseRate=rate;damageCountdown=4;queue.clear();} //4065a0 does not reset62bc3c.
 static int rate(int base,int parameter){return int32_t(uint32_t(base)-uint32_t(parameter)*uint32_t(base/24));}
 static uint8_t volume(int parameter){return uint8_t((uint32_t(parameter)+20u)*4u);}
 Playback packet(const TankResponse& request,int pitchParameter)const{return {request.unit,request.event,request.rank,rate(baseRate,pitchParameter),volume(request.rank),request.radar};}
 //Both pruning helpers scan only slots0..3 and advance after shifting, so
 //adjacent matching entries can be skipped. Preserve that source order.
 void prune(int unit,bool includeSix){for(size_t i=0;i<4;i++)if(i<queue.size()&&queue[i].unit==unit&&(queue[i].event==7||(includeSix&&queue[i].event==6)))queue.erase(queue.begin()+int(i));}
 bool damageAdmitted(){damageCountdown=int32_t(uint32_t(damageCountdown)-1u);if(damageCountdown)return false;damageCountdown=10;return true;}
 template<class Play,class Started> Result request(int unit,int event,int parameter,int owner,int localOwner,bool busy,Play play,Started started,CoopRadarResponse radar={}){
  const int pitchParameter=parameter;if(owner!=localOwner&&event!=5&&event!=8)return Filtered;
  if(event==4){if(groupCooldown)return Suppressed;groupCooldown=15;}
  if(event==5)prune(unit,true);else if(event==7){if(!damageAdmitted())return Suppressed;prune(unit,false);}else if(event==6)prune(unit,false);else if(event==10)parameter=0;
  TankResponse incoming{unit,event,parameter,radar};
  if(!busy){play(packet(incoming,pitchParameter));if(event==1)started(unit);return Immediate;}
  bool inserted=false;for(size_t i=0;i<5;i++){
   if(i>=queue.size()){if(incoming.event<11){queue.push_back(incoming);inserted=true;}return inserted?Queued:Dropped;}
   auto& existing=queue[i];if(incoming.event<existing.event){std::swap(incoming,existing);inserted=true;}else if(existing.unit==incoming.unit&&existing.event==incoming.event)return inserted?Queued:Suppressed;
  }return inserted?Queued:Dropped;
 }
 template<class Play> bool step(bool busy,Play play){
  if(groupCooldown)--groupCooldown;if(busy||queue.empty()||queue.front().event>=11)return false;
  if(queue.front().event==7&&!damageAdmitted())return false;const auto request=queue.front();play(packet(request,request.rank));
  if(queue.front().event==5){prune(queue.front().unit,true);if(!queue.empty())prune(queue.front().unit,false);}else if(queue.front().event==6||queue.front().event==7)prune(queue.front().unit,false);
  //4086b0 shifts only command/parameter words, not the actor word. A head7
  //removed by pruning can therefore consume the following command as well.
  if(!queue.empty()){for(size_t i=0;i+1<queue.size();i++){queue[i].event=queue[i+1].event;queue[i].rank=queue[i+1].rank;queue[i].radar=queue[i+1].radar;}queue.pop_back();}return true;
 }
};
struct TankAudio {
 TankDrive& drive;WorldAudio& audio;std::vector<TankEngineSound> engines;TankEngineSound magnet,partnerMagnet;std::array<int,8> channels{{-1,-1,-1,-1,-1,-1,-1,-1}};std::vector<TankResponse> responses;
 //407070 appends transient slot IDs at512 after the native actor table.
 static constexpr int PersistentSources=512+912,PartnerMagnetSource=-3-PersistentSources;
 std::vector<DeviceAmbientSource> ambientSources;
 std::optional<WorldSoundListener> secondListener;
 std::function<std::vector<DeviceAmbientSource>()> deviceSources;std::vector<TankEngineSound> devices=std::vector<TankEngineSound>(PersistentSources);std::vector<uint64_t> deviceGenerations=std::vector<uint64_t>(PersistentSources);
 std::array<bool,512> acidActors{};std::array<bool,PersistentSources> acidFallback{};std::array<int,PersistentSources> deviceClasses{};bool acidMagnet=false;
 uint8_t groupResponseCooldown=0;int32_t damageResponseCountdown=4;std::function<int(int,int)> rank;
 std::shared_ptr<void> responseLifetime=std::make_shared<int>(0);
 bool nativeResponseMode=false;std::function<int(int)> responseIdentity,responseOwner;std::function<void(int)> immediateAttackResponse;
 NativeTankResponsePolicy nativeResponses{responses,groupResponseCooldown,damageResponseCountdown};
 std::function<bool(int,int)> responseAudible; // Optional spectator gate, keyed by native actor UID and response event.
 std::function<void(const NativeTankResponsePolicy::Playback&)> responsePlayed;
 std::function<CoopRadarResponse(int)> radarResponse;
 //4065a0 initializes pitch step from response67 sample rate /24.
 static int responseRate(int base,int rank){return base-(base/24)*std::clamp(rank,0,5);}
 static float responseGain(int rank){return (std::clamp(rank,0,5)+20)*4/127.0f;}
 //407070 uses the global track variant, independently of tank ownership.
 static std::pair<int,int> movementSample(int variant){if(variant>=0&&variant<=3)return {0,variant+12};if(variant>=4&&variant<=8)return {1,variant+9};if(variant>=9&&variant<=14)return {2,variant+2};if(variant>=15&&variant<=20)return {3,variant+1};if(variant>=21&&variant<=24)return {4,variant+38};return {-1,-1};}
 //4065a0 initializes62bab0 to2;407070 advances only the detached class37 loop.
 WorldSoundPitch* presentationRandom=nullptr;uint32_t rocketPhase=2;
 TankAudio(TankDrive& d,WorldAudio& a,WorldSoundPitch* random=nullptr):drive(d),audio(a),engines(d.c.stacks.size()),presentationRandom(random){}
 TankAudio(const TankAudio&)=delete;TankAudio& operator=(const TankAudio&)=delete;
 void reset(){acidActors.fill(false);acidFallback.fill(false);deviceClasses.fill(0);acidMagnet=false;rocketPhase=2;if(nativeResponseMode)nativeResponses.initialize(nativeResponses.baseRate);else{groupResponseCooldown=0;damageResponseCountdown=4;}engines.assign(drive.c.stacks.size(),{});magnet={};partnerMagnet={};devices.assign(PersistentSources,{});deviceGenerations.assign(PersistentSources,0);channels.fill(-1);responses.clear();audio.reset();}
 void stop(int group){for(size_t key=0;key<channels.size();key++)if(channels[key]==group){audio.stopLoop(int(key));channels[key]=-1;}}
 //Explicit source profile; legacy Training/inspection keeps its accepted
 //event adapter until the native frame owns response production and ticking.
 bool enableNativeResponses(){if(!audio.prepareCache())return false;const auto* base=audio.clip(4,67);if(!base||!responseIdentity||!responseOwner||!immediateAttackResponse)return false;nativeResponses.initialize(base->rate);nativeResponseMode=true;return true;}
 void playNativeResponse(const NativeTankResponsePolicy::Playback& event){
  if(responseAudible&&!responseAudible(event.unit,event.event))return;
  if(responsePlayed)responsePlayed(event);
  if(event.radar.player==1)return; // Guest crane edits use the positional voice on the host.
  audio.playResponse(4,event.sample(),std::min(127,int(event.volume))/127.0f,event.rate);
 }
 bool requestNative(int group,int event,int parameter){if(!nativeResponseMode||group<0||group>=int(drive.c.stacks.size())||event<0||event>10||parameter<0||parameter>5)return false;const int unit=responseIdentity(group),owner=responseOwner(group);if(unit<0||unit>=512||owner<0||owner>255)return false;nativeResponses.request(unit,event,parameter,owner,drive.controlGroups.localOwner,audio.responsePlaying(),[&](const auto& packet){playNativeResponse(packet);},immediateAttackResponse,radarResponse?radarResponse(event):CoopRadarResponse{});return true;}
 void stepNativeResponses(){if(nativeResponseMode)nativeResponses.step(audio.responsePlaying(),[&](const auto& packet){playNativeResponse(packet);});}
 bool request(int group,int event,int level=-1){
  if(nativeResponseMode)return requestNative(group,event,level>=0?level:rank?rank(group,event):0);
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
  const auto& crane=drive.crane;
  mixMagnet(crane.magnetControl&&crane.magnetArmed,{crane.x,crane.y,crane.z},listenerX,listenerZ);
 }
 void mixMagnet(bool armed,ContactVector position,double listenerX,double listenerZ,bool partner=false){
  const int id=partner?PartnerMagnetSource:-2;
  auto& voice=partner?partnerMagnet:magnet;
  if(!armed){stop(id);voice={};return;}
  const WorldSoundEvent event{4,54,position.x,position.y,position.z};const auto [x,z]=worldSoundListener(event,{listenerX,listenerZ},secondListener);
  const auto spatial=worldSoundSpatial(event,x,z);int volume=((!partner&&acidMagnet)?spatial.volume>>4:spatial.volume)>>1;if(volume>=16)volume-=15;
  const auto* clip=audio.clip(4,54);const int base=clip?clip->rate:11025;const bool continuing=voice.audible&&volume>0;const int difference=voice.distance-spatial.distance,doppler=continuing?(difference<0?-((-difference)>>9):difference>>9):0,target=std::clamp(base+doppler,1000,48000);
  voice.bank=4;voice.sample=54;voice.position=position;voice.rate=continuing?voice.rate+std::clamp(target-voice.rate,-200,200):target;voice.volume=continuing?voice.volume+std::clamp(volume-voice.volume,-5,5):volume;voice.pan=continuing?voice.pan+std::clamp(spatial.pan-voice.pan,-5,5):spatial.pan;voice.distance=spatial.distance;voice.audible=volume>0;if(!voice.audible)stop(id);
 }
 //407070 persistent devices; class37 is the sustained boss rocket, not a one-shot.
 static std::pair<int,int> deviceSample(const DeviceAmbientSource& d){
  const auto fallback=[&](){return d.acid?std::make_pair(4,20):std::make_pair(-1,-1);};
  if(d.effectKind>=0)return d.effectKind==1?std::make_pair(4,55):fallback();
  //407070 class1: projectile-owned flight streams, never idle gun audio.
  if(d.nativeClass==1){if(d.era==37)return {3,15};if(d.era==57)return {4,(d.state&0x20)?52:51};if(d.era==58)return {4,53};return fallback();}
  if(d.nativeClass==37)return !d.parented&&!(d.state&0xe0)?std::make_pair(4,95):fallback();
  if(d.nativeClass==11){if(d.state||!d.referenceKnown)return fallback();if(d.era==2)return {2,3};if(d.era==3)return {3,7};return fallback();}
  if(d.nativeClass==26)return d.radius>0&&d.radius<0xb0000?std::make_pair(4,63):fallback();
  if(d.nativeClass==13){static const int samples[]={16,20,17,22};if(d.era>=0&&d.era<4)return {d.era,samples[d.era]};}
  int bank=-1,base=0;if(d.nativeClass==17){if(d.era==0){bank=4;base=56;}else if(d.era==1){bank=1;base=10;}else if(d.era==2){bank=2;base=8;}else if(d.era==3||d.era==4){bank=3;base=12;}}
  else if(d.nativeClass==30){if(d.era==1){bank=1;base=10;}else if(d.era==2){bank=2;base=8;}else if(d.era==3){bank=3;base=12;}else if(d.era==4){bank=4;base=56;}}
  return bank<0?fallback():std::make_pair(bank,base+((~d.state&1)?2:0));
 }
 void stepDevices(double listenerX,double listenerZ){
  std::array<bool,PersistentSources> seen{};acidActors.fill(false);acidFallback.fill(false);deviceClasses.fill(0);acidMagnet=false;
  ambientSources=deviceSources?deviceSources():std::vector<DeviceAmbientSource>{};
  std::stable_sort(ambientSources.begin(),ambientSources.end(),[](const auto& a,const auto& b){return a.slot<b.slot;});
  for(const auto& d:ambientSources){
   if(d.slot<0||d.slot>=PersistentSources||!d.generation||seen[d.slot]||((d.slot<512)!=(d.effectKind<0)))continue;seen[d.slot]=true;if(d.slot<512)acidActors[d.slot]=d.acid;if(d.nativeClass==3&&d.acid)acidMagnet=true;deviceClasses[d.slot]=d.nativeClass;auto& e=devices[d.slot];const auto sample=deviceSample(d);const int id=-3-d.slot;
   if(deviceGenerations[d.slot]!=d.generation||e.bank!=sample.first||e.sample!=sample.second){stop(id);e={};deviceGenerations[d.slot]=d.generation;}
   if(sample.first<0){stop(id);e={};continue;}
   const bool fallback=d.acid&&sample==std::make_pair(4,20);acidFallback[d.slot]=fallback;
   const WorldSoundEvent event{fallback?0:sample.first,fallback?0:sample.second,d.position.x,d.position.y,d.position.z};
   const auto [x,z]=worldSoundListener(event,{listenerX,listenerZ},secondListener);
   const auto spatial=worldSoundSpatial(event,x,z);int volume=spatial.volume,acidRate=0;
   if(d.acid){if(!presentationRandom||!audio.nativeSoundState().accepts(20)){stop(id);e={};continue;}volume>>=4;if(spatial.distance<WorldSoundView::limit()){const auto* clip=audio.clip(4,20);if(!clip){stop(id);e={};continue;}acidRate=presentationRandom->rate({4,20,d.position.x,d.position.y,d.position.z},clip->rate);}}
   if(d.nativeClass==37){
    if(!presentationRandom||!audio.nativeSoundState().accepts(95)){stop(id);e={};continue;}
    int rate=std::max(15000,int((rocketPhase+0x385)*10));++rocketPhase;
    rate+=presentationRandom->random()%rocketPhase;volume=100-std::min(rocketPhase,48u)-presentationRandom->random()%std::min(rocketPhase,20u);
    e.bank=4;e.sample=95;e.position=d.position;e.rate=rate;e.volume=volume;e.pan=spatial.pan;e.distance=0;e.audible=volume>0;continue;
   }
   const int referenceDistance=d.nativeClass==11&&d.effectKind<0?worldSoundSpatial({sample.first,sample.second,d.referencePosition.x,d.referencePosition.y,d.referencePosition.z},x,z).distance:0;
   if(d.effectKind==1||d.nativeClass==1||fallback){}else if(d.nativeClass==11){volume=d.era==2?volume*6/12:volume*4/10;if(!referenceDistance)volume=d.era==2?volume*8/12:volume*2/10;}else if(d.nativeClass==26)volume>>=3;else if(d.nativeClass==13)volume=d.era==1?volume>>3:d.era==3?volume>>2:volume/10;else if(d.nativeClass==17)volume>>=d.era==1?3:4;else volume=volume*6/10;
   const auto* clip=audio.clip(sample.first,sample.second);int target=fallback?acidRate:clip?clip->rate:11025;if(d.nativeClass==11&&d.effectKind<0)target+=d.era==2?std::min(referenceDistance>>6,1800):std::min(referenceDistance>>7,1000);else if(d.nativeClass==13)target=d.speed>7?target*2:target+d.speed*1000;else if(d.nativeClass==17)target+=2500;else if(d.nativeClass==26)target+=1100-100*(d.radius>>16);
   const bool continuing=e.audible&&volume>0;const int difference=e.distance-spatial.distance;target+=continuing?(difference<0?-((-difference)>>9):difference>>9):0;target=std::clamp(target,1000,48000);
   e.bank=sample.first;e.sample=sample.second;e.position=d.position;e.rate=continuing?e.rate+std::clamp(target-e.rate,-200,200):target;e.volume=continuing?e.volume+std::clamp(volume-e.volume,-5,5):volume;e.pan=continuing?e.pan+std::clamp(spatial.pan-e.pan,-5,5):spatial.pan;e.distance=spatial.distance;e.audible=volume>0;if(!e.audible)stop(id);
  }
  for(int slot=0;slot<PersistentSources;slot++)if(!seen[slot]){if(devices[slot].audible)stop(-3-slot);devices[slot]={};deviceGenerations[slot]=0;}
 }
 void step(double listenerX,double listenerZ,const Crane* partner=nullptr){
  if(nativeResponseMode)stepNativeResponses();else if(groupResponseCooldown)--groupResponseCooldown;stepDevices(listenerX,listenerZ);stepMagnet(listenerX,listenerZ);
  mixMagnet(partner&&partner->magnetEnabled(),partner?ContactVector{partner->x,partner->y,partner->z}:ContactVector{},listenerX,listenerZ,true);
  engines.resize(drive.c.stacks.size());if(!drive.enabled){for(size_t group=0;group<engines.size();group++){stop(int(group));engines[group]={};}if(!nativeResponseMode){responses.clear();audio.stopResponse();}return;}
  for(int group=0;group<int(engines.size());group++){
   auto& e=engines[group];const auto stats=drive.actorEligible?drive.actorStats(group):drive.stats(group);int radar=-1;
   if(drive.c.stacks[group].size()>1)for(int id:drive.c.stacks[group])if(drive.c.pieces[id].active&&drive.c.pieces[id].kind==3&&drive.c.pieces[id].variant==0&&id!=drive.crane.held)radar=id;
   if(radar!=e.radar){if(!nativeResponseMode){if(e.radar>=0)request(group,8);if(radar>=0)request(group,10);}stop(group);e={};e.radar=radar;}
   e.ready=stats.active;
   if(!stats.active){stop(group);e={};e.radar=radar;continue;}
   // Floating boats use wrapper velocity, not the grounded driven[] path.
   const auto& order=drive.orders[group];
   // driven[] also marks grounded support during route search/recovery.
   // Only a submitted horizontal drive command represents powered treads.
   const bool propulsion=order.commanded&&(order.velocity.x!=0||order.velocity.z!=0);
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
   mixEngine(group,responseIdentity?responseIdentity(group):-1,listenerX,listenerZ);
  }
 }
 void mixEngine(int group,int actor,double listenerX,double listenerZ){
  auto& e=engines[group];
  const WorldSoundEvent event{e.bank,e.sample,e.position.x,e.position.y,e.position.z};const auto [x,z]=worldSoundListener(event,{listenerX,listenerZ},secondListener);
  const auto spatial=worldSoundSpatial(event,x,z);
  const int gain=actor>=0&&actor<512&&acidActors[actor]?spatial.volume>>4:spatial.volume;
  int volume=gain-(gain>>3);
  if(volume>30)volume-=(volume-20)>>1;
  const bool continuing=e.audible&&volume>0;
  const int difference=e.distance-spatial.distance;
  const int doppler=continuing?(difference<0?-((-difference)>>9):difference>>9):0;
  const int target=std::clamp(e.pitch+doppler,1000,48000);
  e.rate=continuing?e.rate+std::clamp(target-e.rate,-200,200):target;
  e.volume=continuing?e.volume+std::clamp(volume-e.volume,-5,5):volume;
  e.pan=continuing?e.pan+std::clamp(spatial.pan-e.pan,-5,5):spatial.pan;
  e.distance=spatial.distance;e.audible=volume>0;
  if(!e.audible){e.rate=e.volume=0;stop(group);}
 }
 void pump(bool paused=false){
  if(paused){for(size_t key=0;key<channels.size();key++)audio.stopLoop(int(key));channels.fill(-1);return;}
  if(!audio.ready()){if(!nativeResponseMode)responses.clear();return;}
  std::vector<int> requests;for(int group=0;group<int(engines.size());group++)if(engines[group].audible)requests.push_back(group);if(magnet.audible)requests.push_back(-2);if(partnerMagnet.audible)requests.push_back(PartnerMagnetSource);for(int slot=0;slot<PersistentSources;slot++)if(devices[slot].audible){bool overridden=false;if(acidFallback[slot]){if(deviceClasses[slot]==3)overridden=magnet.audible;else if(deviceClasses[slot]==2&&responseIdentity)for(int group=0;group<int(engines.size());group++)if(engines[group].audible&&responseIdentity(group)==slot){overridden=true;break;}}if(!overridden)requests.push_back(-3-slot);}
  auto source=[&](int id)->const TankEngineSound&{return id==PartnerMagnetSource?partnerMagnet:id==-2?magnet:id<=-3?devices[-3-id]:engines[id];};std::stable_sort(requests.begin(),requests.end(),[&](int a,int b){return source(a).distance<source(b).distance;});if(requests.size()>channels.size())requests.resize(channels.size());
  for(size_t key=0;key<channels.size();key++)if(channels[key]!=-1&&std::find(requests.begin(),requests.end(),channels[key])==requests.end()){audio.stopLoop(int(key));channels[key]=-1;}
  for(int id:requests){const auto& e=source(id);auto key=std::find(channels.begin(),channels.end(),id);if(key==channels.end())key=std::find(channels.begin(),channels.end(),-1);if(key==channels.end())continue;*key=id;audio.setLoop(int(key-channels.begin()),e.bank,e.sample,e.volume/127.0f,e.pan,e.rate,e.distance);}
  audio.pumpLoops();
  if(nativeResponseMode)return;
  if(!audio.volume()){responses.clear();audio.stopResponse();return;}
  if(!audio.responsePlaying()&&!responses.empty()){const auto request=responses.front();responses.erase(responses.begin());const auto* base=audio.clip(4,67);audio.playResponse(4,67+request.event,responseGain(request.rank),responseRate(base?base->rate:11025,request.rank));}
 }
};
