#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
// Original bank/sample requests, independent of playback and simulation RNG.
struct WorldSoundEvent {
 int bank,sample;double x,y,z;int level=127;
 //408900/408980 use62b92c;408a30 uses62b990. These select
 //strength-dependent volume/pitch, not a different playback channel.
 uint8_t sheepMix=0;
};
using WorldSoundSink=std::function<void(const WorldSoundEvent&)>;
inline void worldSound(const WorldSoundSink& sink,int bank,int sample,double x,double y,double z,int level=127){
 if(sink)sink({bank,sample,x,y,z,level});
}
inline void sheepContactSound(const WorldSoundSink& sink,int sample,double x,double y,double z,int strength,bool carried=false){
 if(sink)sink({4,sample,x,y,z,strength,uint8_t(carried?2:1)});
}
struct WorldSoundSpatial {int volume=0,pan=64,distance=0;};
inline WorldSoundSpatial worldSoundSpatial(const WorldSoundEvent& event,double listenerX,double listenerZ){
 if(!std::isfinite(event.x)||!std::isfinite(event.z)||!std::isfinite(listenerX)||!std::isfinite(listenerZ)||std::abs(event.x)>1024||std::abs(event.z)>1024||std::abs(listenerX)>1024||std::abs(listenerZ)>1024||event.sample==100)return {};
 const int dx=int(event.x*65536)-int(listenerX*65536),dz=int(event.z*65536)-int(listenerZ*65536),distance=std::abs(dx)+std::abs(dz);
 if(distance>=0x1fffff)return {0,64,distance};
 int volume=std::min(127,(0x1fffff-distance)>>14);
 //406b20 and bank1's406b77 share406b80's integer wingbeat gain.
 if((event.bank==0&&event.sample==7)||(event.bank==1&&event.sample==5))volume>>=3;
 else if(event.bank==0&&event.sample==19){volume>>=3;if(volume>10)volume-=(volume-10)>>2;}
 else if(event.bank==4){if(event.sample==18||event.sample==21||event.sample==27||event.sample==64)volume>>=1;
  else if(event.sample==20||(event.sample==46&&event.sheepMix==3))volume>>=2;
  else if(event.sample==19||(event.sample>=22&&event.sample<=26))volume=std::clamp(volume+std::clamp(event.level,0,128)-127,0,127);
  else if(event.sample==37||event.sample==38||event.sample==40||event.sample==41){if(event.sheepMix==1){if(event.level<30)return {0,64,distance};volume=std::clamp(volume+std::clamp(event.level,0,255)-127,30,127);}else if(event.sheepMix==2)volume=std::clamp(volume+std::clamp(event.level,0,255)-127,35,120);else volume=std::min(volume,110);}}
 const int pan=std::min(127,(std::clamp(dx-dz,-0x1fffff,0x1fffff)+0x1fffff)/0x8102);
 return {volume,pan,distance};
}
struct WorldSoundPitch {
 uint32_t seed=1;bool positive=false;
 uint32_t random(){seed=seed*0x343fdu+0x269ec3u;return (seed>>16)&0x7fff;}
 int rate(const WorldSoundEvent& event,int base){
  if(event.bank==4&&(event.sample==18||event.sample==27||event.sample==28))return base;
  const uint32_t draw=random();const int span=base>>5,jitter=span?int(draw)%span:0;const int delta=positive?jitter:-jitter;positive=!positive;
  const int impact=event.bank==4&&(event.sample==19||(event.sample>=22&&event.sample<=26))?std::clamp(event.level,0,128)*4:0;
  int sheep=0;if(event.bank==4&&(event.sample==37||event.sample==38||event.sample==40||event.sample==41)){if(event.sheepMix==1)sheep=-std::clamp(event.level,0,255)*8;else if(event.sheepMix==2)sheep=int(random())%2670;}
  return std::max(1000,base+delta-impact+sheep);
 }
};
//406320 advances once per simulation update, before actor audio requests.
//406ca2 shares one4:46 throttle across all sheep.4243b0/408ab0 use
//the factory position cached by407070, not the saved listener.
//408900/408a30 quarter-volume contacts bypass this throttle.
struct WorldSoundPolicy {
 struct Voice {WorldSoundSpatial mix;int rate=0;};
 WorldSoundPitch pitch;int footfallAge=0;int16_t footfallDelay=0;uint8_t breathCount=0;
 void step(){footfallAge=std::min(110,footfallAge+1);footfallDelay=int16_t(uint16_t(uint16_t(footfallDelay)-1));breathCount=0;}
 Voice request(WorldSoundEvent event,double x,double z,int base){
  auto mix=worldSoundSpatial(event,x,z);if(mix.distance>=0x1fffff||!std::isfinite(event.x)||!std::isfinite(event.z)||!std::isfinite(x)||!std::isfinite(z)||std::abs(event.x)>1024||std::abs(event.z)>1024||std::abs(x)>1024||std::abs(z)>1024||event.sample==100)return {};
  int rate=pitch.rate(event,base);
  if(event.bank==4){if(event.sample==46&&event.sheepMix!=3){const int age=footfallAge;footfallAge=0;if(age<mix.volume)mix.volume-=age;mix.volume>>=3;rate-=age*8;if(footfallDelay>0)return {};footfallDelay=4;}
   else if(event.sample==42||event.sample==43){breathCount=uint8_t(breathCount+1);if(breathCount>4)return {};mix.volume>>=1;}
   else if(event.sample==47){if(pitch.random()%3)return {};mix.volume>>=2;}}
  return {mix,std::max(1000,rate)};
 }
};
