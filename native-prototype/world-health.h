#pragma once
// Recovered model health/armor and seven-channel damage arithmetic.
using HealthFactorMatrix=std::array<std::array<int,7>,7>;
constexpr HealthFactorMatrix HealthFactors={{{{65536,65536,65536,65536,65536,65536,0}},{{98304,49152,32768,81920,65536,65536,0}},{{32768,81920,98304,49152,65536,65536,0}},{{32768,49152,98304,81920,65536,65536,0}},{{98304,81920,32768,49152,65536,65536,0}},{{32768,32768,32768,32768,32768,32768,0}},{{0,0,0,0,0,0,65536}}}};
struct ModelHealth {int maximum=0,armor=0,kind=0;};
//41ec80 initializes one writable matrix per game. Health copies retain that
//owner so existing and subsequently constructed actors observe48cae0 together.
struct HealthData {std::array<ModelHealth,982> models;std::shared_ptr<HealthFactorMatrix> factors=std::make_shared<HealthFactorMatrix>(HealthFactors);};
//482bc0/491890: damage strength refreshes a private timer; actor phase sets shade before decrement.
struct DamageFlash {uint8_t remaining=0,shade=0;uint64_t revision=0;void hit(int damage){const int signedDamage=healthShortValue(damage);const int n=signedDamage?std::min(31,(signedDamage>>5)+1):0;if(n>0){remaining=uint8_t(n);if(!++revision)++revision;}}static int16_t healthShortValue(int n){const uint16_t v=uint16_t(n);return v<32768?int16_t(v):int16_t(int(v)-65536);}void step(){if(remaining){shade=remaining;if(!--remaining)shade=0;}}int row()const{return remaining?1+std::min(31,16+int(shade)):0;}};
//476520 bank writes and482bc0 damage requests share one graphic mode byte.
//A later timed/recovery write supersedes an earlier hit, including before draw.
struct ActorGraphicFeedback {
 bool visible=true;
 uint8_t mode=0,shade=0;uint64_t damageRevision=0,modeRevision=0,shadeRevision=0;std::weak_ptr<void> nativeOwner;
 int current(const DamageFlash& flash)const{return flash.revision!=damageRevision?(flash.remaining?6:0):mode;}
 //Port write stamps distinguish a source write from an imported node value.
 void write(int value,const DamageFlash& flash){mode=uint8_t(value)&7;damageRevision=flash.revision;if(!++modeRevision)++modeRevision;}
 void setShade(uint8_t value){shade=value;if(!++shadeRevision)++shadeRevision;}
 void observe(const DamageFlash& flash){if(flash.revision!=damageRevision)write(flash.remaining?6:0,flash);}
};
std::vector<uint8_t> decodeDamageShade(const std::vector<uint8_t>& b){if(b.size()!=8208||std::memcmp(b.data(),"TNHF",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=6||le32(b.data()+12)!=8192)throw std::runtime_error("Invalid original damage shade");return {b.begin()+16,b.end()};}
const std::vector<uint8_t>& damageShade(){static const auto shade=[](){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-damage-shade.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original damage shade; run prepare-health.cjs");return decodeDamageShade(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}();return shade;}
struct PartHealth {int value=0,maximum=0,armor=0,kind=0,temporary=0;bool known=false;DamageFlash flash{};std::shared_ptr<HealthFactorMatrix> factors;};
//482f70 /442a60: signed-short armor replaces its previous value; time does
//not consume it. Damage owns subtraction; the component visit clears state2.
struct NativeTemporaryArmor {
 static constexpr int ShieldAmount=1024;
 static void grant(PartHealth& health,int& state,int amount){state|=2;health.temporary=DamageFlash::healthShortValue(amount);}
 static bool clearExpired(PartHealth& health,int& state){if(!(state&2)||DamageFlash::healthShortValue(health.temporary)>0)return false;state&=~2;return true;}
};
//442b00: component-private08 reload,09 delay and0a signed health step.
//Known bits are port admission metadata, not additional original state.
struct NativeComponentRepairState {uint8_t period=0,delay=0;int16_t amount=0;uint8_t known=0;};
//442ed0: one authoritative decision for native and ordinary component visits.
//A stale non-null raw parent suppresses the whole visit; an owned wrapper
//writes visible before pausing the timer. Reaching zero is not expiry yet.
struct NativeComponentForeignExpiry {
 struct Plan {int visibility=-1;int16_t ticks=0;bool writeTimer=false,expires=false;};
 static Plan prepare(int ticks,bool hasParent,bool validParent,bool ownedTank){
  Plan out;out.ticks=DamageFlash::healthShortValue(ticks);
  if(hasParent&&!validParent)return out;
  if(hasParent)out.visibility=1;
  if(ownedTank)return out;
  const uint16_t before=uint16_t(ticks),next=uint16_t(before-1);
  if(!before){out.expires=true;return out;}
  out.writeTimer=true;out.ticks=DamageFlash::healthShortValue(next);
  if(next<200)out.visibility=(next&(next>99?2u:1u))?1:0;
  return out;
 }
 //443010 copies the current model/world matrix, then postmultiplies this
 //complete affine increment; the local upward translation is significant.
 static constexpr std::array<int32_t,12> increment(){return {0xb333,0,0,0,0,0x18000,0,0x12666,0,0,0xb333,0};}
 static constexpr uint16_t life=5;
 //487b90/487d30/487e90/487ff0 constructors call487cf0. The normal
 //playable host has a real active player, so its source+5 era is known.
 static constexpr int initialTicks=600;
 static bool enabledAtConstruction(int era,int playerEra,bool playerKnown=true){return !playerKnown||era!=playerEra;}
};
//482ee0/491810: main actor800000, distinct from private tank move flags.
//New requests replace the signed-short duration; expiry is after decrement.
struct ActorRecovery {
 int16_t remaining=0;bool active=false,highlight=false;
 bool request(uint32_t flags,int ticks){if(flags&0x400000u)return false;remaining=int16_t(uint16_t(ticks));active=highlight=true;return true;}
 void step(){if(!active)return;remaining=int16_t(uint16_t(uint16_t(remaining)-1));if(remaining<=0){remaining=0;active=highlight=false;}else if(remaining<25)highlight=(remaining&1)!=0;}
 uint32_t flags(uint32_t original)const{return original|(active?0x800000u:0);}
 int row()const{return highlight?17:0;} //Legacy uniform-row adapter; native graphics use mode1 and independent shade.
};
struct HealthTotals {int current=0,maximum=0,members=0;bool known=true;void include(const PartHealth& part){members++;known&=part.known;if(part.known){current+=part.value;maximum+=part.maximum;}}};
using DamagePacket=std::array<int16_t,7>;
// 49ee20 material table; 49dcf0 refreshes exposure and491d10 applies damage.
// Semantic names remain outside this numeric original-material policy.
struct LiquidDamageRule {uint8_t flags,channel;int16_t amount;};
constexpr LiquidDamageRule LiquidDamageRules[7]={{1,2,20},{0,0,0},{2,0,0},{3,1,10},{2,0,0},{0,0,0},{1,0,0}};
struct LiquidExposure {
 uint8_t material=7,remaining=0;bool active=false,immersed=false;
 // The original strict lower-bound test is per actor, including stack members.
 static bool belowSurface(int32_t y,int32_t lower,int32_t surface){return surface!=0&&int64_t(y)+lower<surface;}
 void contact(uint8_t type,bool sheep=false){if(type>=7)throw std::runtime_error("Invalid original liquid exposure material");material=type;remaining=sheep?64:16;active=immersed=true;}
 void leave(){immersed=false;}
 bool clearsIgnition()const{return active&&remaining&&material!=0&&material!=7;}
 bool step(DamagePacket& packet){
  packet={};if(!active)return false;if(!remaining){active=false;return false;}
  const auto& rule=LiquidDamageRules[material];const bool damaging=(rule.flags&1)&&rule.amount!=0;
  if(damaging)packet[rule.channel]=rule.amount;if(!immersed)--remaining;return damaging;
 }
};
// 482dc0/4918f0: a contacted body stores its own delayed status pulses.
// The projectile's allocation-time factor is reduced to a byte intensity
// when the status begins; subsequent pulses do not follow the emitter.
struct IgnitionStatus {
 uint8_t remaining=0,period=0,delay=0,intensity=0;bool lit=false;
 bool active()const{return lit;}
 bool start(uint8_t count,uint8_t interval,uint8_t amount){if(active())return false;lit=true;remaining=count;period=delay=interval;intensity=amount;return true;}
 //4918f0 dispatches damage BEFORE re-reading count/period and ending the flag.
 //Native callers enter by main10000;482d70 leaves the private bytes intact.
 template<class Damage,class End> void stepPulse(Damage damage,End end){if(delay){--delay;return;}DamagePacket packet{};packet[2]=intensity;damage(packet);if(remaining>1){delay=period;--remaining;}else end();}
 bool step(DamagePacket& packet){if(!active())return false;bool pulse=false;stepPulse([&](DamagePacket& value){packet=value;pulse=true;},[&](){*this={};});return pulse;}
};
HealthData decodeHealth(const std::vector<uint8_t>& b){
 if(b.size()!=12+982*12||std::memcmp(b.data(),"TNHD",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=982)throw std::runtime_error("Invalid shared health data");HealthData data;
 for(size_t i=0;i<data.models.size();i++){const auto p=b.data()+12+i*12;auto& m=data.models[i];m={int32_t(le32(p)),int32_t(le32(p+4)),int32_t(le32(p+8))};if(m.maximum<=0||m.maximum>32767||m.armor<0||m.armor>65536||m.kind<0||m.kind>6)throw std::runtime_error("Invalid model health/armor");}return data;
}
HealthData loadHealth(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-health.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing shared health data; run prepare-health.cjs");return decodeHealth(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
PartHealth initializeHealth(const HealthData& data,int model){const auto& m=data.models.at(model);PartHealth health{m.maximum,m.maximum,m.armor,m.kind,0,true};health.factors=data.factors;return health;}
// 487b90/487d30/487e90/488090 halve initial component health across eras
// when437920's alternate-mode byte is zero. Model maximum stays unchanged.
PartHealth initializeComponentHealth(const HealthData& data,int model,int componentEra,int playerEra,bool alternateMode){if(componentEra<0||componentEra>5||playerEra<0||playerEra>4)throw std::runtime_error("Invalid component health era");auto h=initializeHealth(data,model);if(!alternateMode&&componentEra!=playerEra)h.value>>=1;return h;}
int16_t healthShort(int64_t n){const auto v=uint16_t(uint64_t(n)&65535);return v<32768?int16_t(v):int16_t(int(v)-65536);}
int applyHealthDamage(PartHealth& health,uint32_t flags,bool temporary,DamagePacket& packet){
 if(!health.known||(flags&0x40000))return 0;
 if(flags&0x800000){packet[0]=healthShort(int(packet[0])*4);packet[1]=healthShort(int(packet[1])*2);}
 if(temporary){int sum=0;for(auto value:packet)sum+=value;health.temporary=healthShort(health.temporary-healthShort(sum));return 0;}
 int total=0;for(int channel=0;channel<7;channel++){
  const auto& factors=health.factors?*health.factors:HealthFactors;const int factor=std::max(0,factors[health.kind][channel]-health.armor);
  const float scaled=float(float(int(packet[channel])*65536)*float(factor))*float(1.0/65536);
  // Current source values fit the original signed conversion. Refuse a
  // future unsupported packet instead of invoking a native conversion UB.
  if(!std::isfinite(scaled)||double(scaled)<INT32_MIN||double(scaled)>=2147483648.0)throw std::runtime_error("Unsupported original damage arithmetic");
  const int damage=int(scaled)/65536;const int16_t signedDamage=healthShort(damage);if(signedDamage>0){health.value=healthShort(health.value-signedDamage);total+=damage;}
 }health.flash.hit(total);return total;
}

// 482540 shares minimum child health across factory and receiver compounds.
struct CompoundHealth {
 struct DamageResult {bool accepted=false,crossedZero=false,negative=false;int damage=0;};
 std::array<PartHealth,3> children{};int wrapper=0;
 void initialize(const HealthData& data,const std::array<int,3>& models){for(size_t i=0;i<children.size();i++)children[i]=initializeHealth(data,models[i]);wrapper=children[0].value;}
 bool known()const{return std::all_of(children.begin(),children.end(),[](const auto& h){return h.known;});}
 // 482540 dispatches14/15/16 through common damage, then copies the minimum
 // current health to all three children. Wrapper/death side effects are separate.
 DamageResult damage(int child,uint32_t flags,DamagePacket& packet,const std::function<void()>& negative={}){
  if(child<0||child>2||!known()||(flags&0x40000))return {};
  auto next=*this;auto nextPacket=packet;const int before=children[child].value;const int amount=applyHealthDamage(next.children[child],flags,false,nextPacket);const int after=next.children[child].value;
  // 482540 invokes481b60 after the selected child changes, before sibling
  // health synchronization. Conversion validation still precedes mutation.
  *this=next;packet=nextPacket;if(after<0&&negative)negative();const int minimum=std::min({children[0].value,children[1].value,children[2].value});for(auto& member:children)member.value=minimum;
  return {true,before>0&&after<1,after<0,amount};
 }
};
