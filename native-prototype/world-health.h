#pragma once
// Recovered model health/armor and seven-channel damage arithmetic.
struct ModelHealth {int maximum=0,armor=0,kind=0;};
struct HealthData {std::array<ModelHealth,982> models;};
struct PartHealth {int value=0,maximum=0,armor=0,kind=0,temporary=0;bool known=false;};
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
 uint8_t remaining=0,period=0,delay=0,intensity=0;
 bool active()const{return remaining!=0;}
 bool start(uint8_t count,uint8_t interval,uint8_t amount){if(active()||!count||!interval)return false;remaining=count;period=delay=interval;intensity=amount;return true;}
 bool step(DamagePacket& packet){if(!active())return false;if(delay){--delay;return false;}packet={};packet[2]=intensity;if(remaining>1){--remaining;delay=period;}else *this={};return true;}
};
HealthData decodeHealth(const std::vector<uint8_t>& b){
 if(b.size()!=12+982*12||std::memcmp(b.data(),"TNHD",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=982)throw std::runtime_error("Invalid shared health data");HealthData data;
 for(size_t i=0;i<data.models.size();i++){const auto p=b.data()+12+i*12;auto& m=data.models[i];m={int32_t(le32(p)),int32_t(le32(p+4)),int32_t(le32(p+8))};if(m.maximum<=0||m.maximum>32767||m.armor<0||m.armor>65536||m.kind<0||m.kind>6)throw std::runtime_error("Invalid model health/armor");}return data;
}
HealthData loadHealth(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-health.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing shared health data; run prepare-health.cjs");return decodeHealth(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
PartHealth initializeHealth(const HealthData& data,int model){const auto& m=data.models.at(model);return {m.maximum,m.maximum,m.armor,m.kind,0,true};}
// 487b90/487d30/487e90/488090 halve initial component health across eras
// when437920's alternate-mode byte is zero. Model maximum stays unchanged.
PartHealth initializeComponentHealth(const HealthData& data,int model,int componentEra,int playerEra,bool alternateMode){if(componentEra<0||componentEra>5||playerEra<0||playerEra>4)throw std::runtime_error("Invalid component health era");auto h=initializeHealth(data,model);if(!alternateMode&&componentEra!=playerEra)h.value>>=1;return h;}
int16_t healthShort(int64_t n){const auto v=uint16_t(uint64_t(n)&65535);return v<32768?int16_t(v):int16_t(int(v)-65536);}
// 41ec80 initializes these fixed-point class/channel multipliers.
constexpr int HealthFactors[7][7]={{65536,65536,65536,65536,65536,65536,0},{98304,49152,32768,81920,65536,65536,0},{32768,81920,98304,49152,65536,65536,0},{32768,49152,98304,81920,65536,65536,0},{98304,81920,32768,49152,65536,65536,0},{32768,32768,32768,32768,32768,32768,0},{0,0,0,0,0,0,65536}};
int applyHealthDamage(PartHealth& health,uint32_t flags,bool temporary,DamagePacket& packet){
 if(!health.known||(flags&0x40000))return 0;
 if(flags&0x800000){packet[0]=healthShort(int(packet[0])*4);packet[1]=healthShort(int(packet[1])*2);}
 if(temporary){int sum=0;for(auto value:packet)sum+=value;health.temporary=healthShort(health.temporary-healthShort(sum));return 0;}
 int total=0;for(int channel=0;channel<7;channel++){
  const int factor=std::max(0,HealthFactors[health.kind][channel]-health.armor);
  const float scaled=float(float(int(packet[channel])*65536)*float(factor))*float(1.0/65536);
  // Current source values fit the original signed conversion. Refuse a
  // future unsupported packet instead of invoking a native conversion UB.
  if(!std::isfinite(scaled)||double(scaled)<INT32_MIN||double(scaled)>=2147483648.0)throw std::runtime_error("Unsupported original damage arithmetic");
  const int damage=int(scaled)/65536;const int16_t signedDamage=healthShort(damage);if(signedDamage>0){health.value=healthShort(health.value-signedDamage);total+=damage;}
 }return total;
}
