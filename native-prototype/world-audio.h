#pragma once
#include "platform-mobile.h"
#include "crash-report.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
struct WorldAudioClip {int bank,id,rate;std::vector<uint8_t> pcm;};
struct WorldAudioData {std::vector<WorldAudioClip> clips;const WorldAudioClip* find(int bank,int id)const{for(const auto& c:clips)if(c.bank==bank&&c.id==id)return &c;return nullptr;}};
inline WorldAudioData decodeWorldAudio(const std::vector<uint8_t>& b){
 auto word=[&](size_t p){return uint32_t(b[p])|(uint32_t(b[p+1])<<8)|(uint32_t(b[p+2])<<16)|(uint32_t(b[p+3])<<24);};
 if(b.size()<20||b.size()>8*1024*1024||std::memcmp(b.data(),"TNWA",4)||word(4)!=1||word(8)!=5||word(12)!=182)throw std::runtime_error("Invalid world audio header");const size_t body=20+size_t(word(12))*24;if(body>b.size()||word(16)!=b.size()-body)throw std::runtime_error("Invalid world audio length");
 WorldAudioData out;size_t expected=0;const int counts[5]={20,21,18,24,99};int bank=0,id=0;
 for(size_t i=0;i<182;i++){const size_t p=20+i*24;const uint32_t group=word(p),sample=word(p+4),rate=word(p+8),offset=word(p+12),length=word(p+16);if(group!=uint32_t(bank)||sample!=uint32_t(id)||rate<3000||rate>48000||offset!=expected||!length||(length&1)||length>b.size()-body-expected||word(p+20))throw std::runtime_error("Invalid world audio record");out.clips.push_back({bank,id,int(rate),std::vector<uint8_t>(b.begin()+body+offset,b.begin()+body+offset+length)});expected+=length;if(++id==counts[bank]){bank++;id=0;}}
 if(body+expected!=b.size()||bank!=5)throw std::runtime_error("Trailing world audio data");return out;
}
inline WorldAudioData loadWorldAudio(const std::string& filename=""){const char* base=SDL_GetBasePath();if(filename.empty()&&!base)throw std::runtime_error("Cannot locate world audio cache");std::ifstream f(filename.empty()?std::string(base)+"world-assets/training1-audio.bin":filename,std::ios::binary);if(!f)throw std::runtime_error("Missing world audio cache; run build-world.ps1");return decodeWorldAudio(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
//4063e0/4064a0 own the two digital-backend guards.41f070 owns the
//independent SOUND/SFX and SOUND/CD option bits; FXVOL is not an enable bit.
struct NativeSoundPlaybackState {
 bool digitalReady=false,digitalEnabled=false;uint8_t options=0x43;
 void initialize(bool success){digitalReady=digitalEnabled=success;}
 void close(){digitalReady=digitalEnabled=false;}
 void soundOptions(int sfx,int cd){options=uint8_t((options&0xfcu)|(uint8_t(sfx)&1u)|((uint8_t(cd)&1u)<<1));}
 bool accepts(int sample)const{return digitalReady&&digitalEnabled&&(options&1u)&&sample!=100;}
};
class WorldAudio {
 struct Voice {SDL_AudioStream* stream=nullptr;Uint64 ends=0,serial=0;float gain=1;int distance=0,bank=-1,sample=-1;};
 struct Loop {SDL_AudioStream* stream=nullptr;const WorldAudioClip* clip=nullptr;size_t cursor=0;Uint64 submitted=0;float gain=1;int pan=64,rate=0,distance=0;bool enabled=false;};
 WorldAudioData data;NativeSoundPlaybackState nativePlayback;SDL_AudioDeviceID device=0;std::array<Voice,7> voices{};std::array<Loop,8> loops{};Voice response{};int fxVolume=75;Uint64 nextSerial=1;bool audioInitialized=false;int rockVoiceDiagnostics=0;
 struct StreamLock {SDL_AudioStream* stream;explicit StreamLock(SDL_AudioStream* s):stream(s){if(stream)SDL_LockAudioStream(stream);}~StreamLock(){if(stream)SDL_UnlockAudioStream(stream);}};
 // SDL holds the stream lock while requesting input, independently of render/simulation.
 static bool refillLoop(Loop& loop,int frames){if(!loop.clip||!loop.enabled||loop.gain<=0||frames<=0)return true;const size_t sourceFrames=loop.clip->pcm.size()/2;std::array<uint8_t,4096> stereo{};const float left=std::min(1.0f,float(127-loop.pan)/63.0f),right=std::min(1.0f,float(loop.pan)/64.0f);while(frames>0){const int count=std::min(frames,1024);size_t cursor=loop.cursor;for(int i=0;i<count;i++){const size_t at=cursor*2;const int sample=int16_t(uint16_t(loop.clip->pcm[at])|(uint16_t(loop.clip->pcm[at+1])<<8));const int16_t l=int16_t(std::trunc(sample*left)),r=int16_t(std::trunc(sample*right));stereo[size_t(i)*4]=uint8_t(l);stereo[size_t(i)*4+1]=uint8_t(uint16_t(l)>>8);stereo[size_t(i)*4+2]=uint8_t(r);stereo[size_t(i)*4+3]=uint8_t(uint16_t(r)>>8);cursor=(cursor+1)%sourceFrames;}if(!SDL_PutAudioStreamData(loop.stream,stereo.data(),count*4))return false;loop.cursor=cursor;loop.submitted+=count;frames-=count;}return true;}
 static void SDLCALL loopDemand(void* userdata,SDL_AudioStream*,int additional,int){if(additional>0)refillLoop(*static_cast<Loop*>(userdata),int((int64_t(additional)+3)/4));}
 void warning(const char* action)const{std::cerr<<"World audio "<<action<<": "<<SDL_GetError()<<'\n';}
public:
 WorldAudio()=default;WorldAudio(const WorldAudio&)=delete;WorldAudio& operator=(const WorldAudio&)=delete;~WorldAudio(){close();}
 static float gainFor(int percent){return float(std::clamp(percent,0,100)*127/100)/127.0f;}
 static int settingsVolume(const std::string& filename){std::ifstream f(filename);std::string line;int value=75;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.rfind("FXVOL=",0)!=0)continue;try{size_t used=0;const auto text=line.substr(6);int n=std::stoi(text,&used);if(used==text.size()&&n>=0&&n<=100)value=n;}catch(...) {}}return value;}
 bool open(WorldAudioData cache,const std::string& settings=""){close();data=std::move(cache);fxVolume=settingsVolume(settings.empty()?std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"../native-settings.ini":settings);if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){warning("disabled");return false;}audioInitialized=true;SDL_AudioSpec output{SDL_AUDIO_S16LE,2,22050};device=tankticsOpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&output);if(!device){warning("disabled");close();return false;}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,22050};std::array<SDL_AudioStream*,16> streams{};size_t next=0;for(auto& voice:voices){voice.stream=SDL_CreateAudioStream(&input,&output);if(!voice.stream){warning("stream creation failed");close();return false;}streams[next++]=voice.stream;}for(auto& loop:loops){loop.stream=SDL_CreateAudioStream(&input,&output);if(!loop.stream){warning("loop stream creation failed");close();return false;}if(!SDL_SetAudioStreamGetCallback(loop.stream,loopDemand,&loop)){warning("loop callback failed");close();return false;}streams[next++]=loop.stream;}response.stream=SDL_CreateAudioStream(&input,&output);if(!response.stream){warning("response stream creation failed");close();return false;}streams[next++]=response.stream;if(!SDL_BindAudioStreams(device,streams.data(),int(streams.size()))||!SDL_ResumeAudioDevice(device)){warning("device setup failed");close();return false;}nativePlayback.initialize(true);return true;
 }
 //Native response timing reads the real sample metadata even without a playback device.
 bool prepareCache(){if(!data.clips.empty())return true;try{data=loadWorldAudio();return true;}catch(const std::exception& e){std::cerr<<"World audio cache unavailable: "<<e.what()<<'\n';return false;}}
 bool openCache(const std::string& settings="",const std::string& filename=""){try{return open(loadWorldAudio(filename),settings);}catch(const std::exception& e){close();std::cerr<<"World audio disabled: "<<e.what()<<'\n';return false;}}
 bool open(){return openCache();}
 void reset(){for(auto& voice:voices){if(voice.stream)SDL_ClearAudioStream(voice.stream);voice.ends=voice.serial=0;voice.bank=voice.sample=-1;}for(int key=0;key<int(loops.size());key++)stopLoop(key);stopResponse();nextSerial=1;rockVoiceDiagnostics=0;}
 void close(){nativePlayback.close();for(auto& voice:voices){if(voice.stream)SDL_DestroyAudioStream(voice.stream);voice={};}for(auto& loop:loops){if(loop.stream){SDL_SetAudioStreamGetCallback(loop.stream,nullptr,nullptr);SDL_DestroyAudioStream(loop.stream);}loop={};}if(response.stream)SDL_DestroyAudioStream(response.stream);response={};if(device)SDL_CloseAudioDevice(device);device=0;nextSerial=1;if(audioInitialized)SDL_QuitSubSystem(SDL_INIT_AUDIO);audioInitialized=false;}
 const NativeSoundPlaybackState& nativeSoundState()const{return nativePlayback;}
 //The current frontend exposes volume only and retains native enabled defaults.
 //An original-options adapter can supply the recovered SFX/CD values explicitly.
 void nativeSoundOptions(int sfx,int cd){nativePlayback.soundOptions(sfx,cd);}
 bool ready()const{return device!=0;}bool loaded(int bank,int id)const{return data.find(bank,id)!=nullptr;}size_t clipCount()const{return data.clips.size();}int volume()const{return fxVolume;}
 const WorldAudioClip* clip(int bank,int id)const{return data.find(bank,id);}Uint64 duration(int bank,int id)const{const auto* c=clip(bank,id);return c?Uint64(c->pcm.size())*1000/(2*c->rate):0;}float gain()const{return gainFor(fxVolume);}
 bool setVolume(int percent){fxVolume=std::clamp(percent,0,100);bool ok=true;for(auto& voice:voices)if(voice.stream&&!SDL_SetAudioStreamGain(voice.stream,gainFor(fxVolume)*voice.gain))ok=false;for(auto& loop:loops)if(loop.stream){StreamLock lock(loop.stream);loop.enabled=fxVolume>0;if(!SDL_SetAudioStreamGain(loop.stream,gainFor(fxVolume)*loop.gain))ok=false;if(!fxVolume&&!SDL_ClearAudioStream(loop.stream))ok=false;}if(response.stream&&!SDL_SetAudioStreamGain(response.stream,gainFor(fxVolume)*response.gain))ok=false;return ok;}
 int queued()const{int total=0;for(const auto& v:voices)if(v.stream)total+=std::max(0,SDL_GetAudioStreamQueued(v.stream));return total;}
 int available()const{int total=0;for(const auto& v:voices)if(v.stream)total+=std::max(0,SDL_GetAudioStreamAvailable(v.stream));return total;}
 int playing(int bank=-1,int sample=-1)const{
  int count=0;const auto now=SDL_GetTicks();
  for(const auto& voice:voices)
   if(voice.stream&&(bank<0||voice.bank==bank)&&(sample<0||voice.sample==sample)&&
      (now<voice.ends||SDL_GetAudioStreamQueued(voice.stream)>0||SDL_GetAudioStreamAvailable(voice.stream)>0))++count;
  return count;
 }
 int activeVoices()const{return playing();}int pendingBytes()const{return queued();}
 // 43e000/43e280 use a dedicated fixed-center response channel. Its bounded
 // priority queue belongs to the simulation policy, not this playback backend.
 bool playResponse(int bank,int id,float gain=1.0f,int rateOverride=0){
  const auto* source=data.find(bank,id);const int rate=rateOverride?rateOverride:(source?source->rate:0);if(!device||!response.stream||!source||!std::isfinite(gain)||gain<0||gain>1||rate<1000||rate>48000)return false;
  std::vector<uint8_t> stereo(source->pcm.size()*2);for(size_t i=0;i<source->pcm.size()/2;i++){stereo[i*4]=stereo[i*4+2]=source->pcm[i*2];stereo[i*4+1]=stereo[i*4+3]=source->pcm[i*2+1];}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,rate};if(!SDL_ClearAudioStream(response.stream)||!SDL_SetAudioStreamFormat(response.stream,&input,nullptr)||!SDL_SetAudioStreamGain(response.stream,gainFor(fxVolume)*gain)||!SDL_PutAudioStreamData(response.stream,stereo.data(),int(stereo.size()))||!SDL_FlushAudioStream(response.stream)){warning("response playback failed");stopResponse();return false;}
  response.ends=SDL_GetTicks()+Uint64(source->pcm.size())*1000/(2*rate);response.gain=gain;return true;
 }
 void stopResponse(){if(response.stream)SDL_ClearAudioStream(response.stream);response.ends=response.serial=0;}
 int responseQueued()const{return response.stream?std::max(0,SDL_GetAudioStreamQueued(response.stream))+std::max(0,SDL_GetAudioStreamAvailable(response.stream)):0;}
 bool responsePlaying()const{return response.stream&&(SDL_GetTicks()<response.ends||responseQueued()>0);}
 // Eight original persistent sources are independent of the seven transient voices.
 // SDL queue depth, stereo pan and device timing remain portable approximations.
 bool setLoop(int key,int bank,int id,float gain=1.0f,int pan=64,int rateOverride=0,int distance=0){
  const auto* source=data.find(bank,id);const int rate=rateOverride?rateOverride:(source?source->rate:0);
  if(key<0||key>=int(loops.size())||!device||!source||source->pcm.empty()||(source->pcm.size()&1)||!std::isfinite(gain)||gain<0||gain>1||pan<0||pan>127||rate<1000||rate>48000||distance<0)return false;
  auto& loop=loops[key];StreamLock lock(loop.stream);if(loop.clip!=source){stopLoop(key);SDL_AudioSpec input{SDL_AUDIO_S16LE,2,source->rate};if(!SDL_SetAudioStreamFormat(loop.stream,&input,nullptr)){warning("loop format failed");return false;}loop.clip=source;}
  if(!SDL_SetAudioStreamFrequencyRatio(loop.stream,float(rate)/source->rate)||!SDL_SetAudioStreamGain(loop.stream,gainFor(fxVolume)*gain)){warning("loop update failed");stopLoop(key);return false;}
  loop.enabled=fxVolume>0;loop.gain=gain;loop.pan=pan;loop.rate=rate;loop.distance=distance;if(!gain||!fxVolume)SDL_ClearAudioStream(loop.stream);return true;
 }
 void stopLoop(int key){if(key<0||key>=int(loops.size()))return;auto& loop=loops[key];auto* stream=loop.stream;StreamLock lock(stream);if(stream)SDL_ClearAudioStream(stream);loop={};loop.stream=stream;}
 int activeLoops()const{int count=0;for(const auto& loop:loops){StreamLock lock(loop.stream);if(loop.clip&&loop.enabled&&loop.gain>0)count++;}return count;}
 int loopQueued()const{int total=0;for(const auto& loop:loops)if(loop.stream)total+=std::max(0,SDL_GetAudioStreamQueued(loop.stream))+std::max(0,SDL_GetAudioStreamAvailable(loop.stream));return total;}
 int loopRate(int key)const{if(key<0||key>=int(loops.size()))return 0;const auto& loop=loops[key];StreamLock lock(loop.stream);return loop.rate;}
 size_t loopCursor(int key)const{if(key<0||key>=int(loops.size()))return 0;const auto& loop=loops[key];StreamLock lock(loop.stream);return loop.cursor;}
 Uint64 loopSubmitted(int key)const{if(key<0||key>=int(loops.size()))return 0;const auto& loop=loops[key];StreamLock lock(loop.stream);return loop.submitted;}
 int loopPan(int key)const{if(key<0||key>=int(loops.size()))return 64;const auto& loop=loops[key];StreamLock lock(loop.stream);return loop.pan;}
 float loopGain(int key)const{if(key<0||key>=int(loops.size()))return 0;const auto& loop=loops[key];StreamLock lock(loop.stream);return loop.gain;}
 void pumpLoops(){
  if(!device||!fxVolume)return;for(int key=0;key<int(loops.size());key++){auto& loop=loops[key];StreamLock lock(loop.stream);if(!loop.clip||!loop.enabled||loop.gain<=0)continue;
   // Refill roughly 80ms in at most five 20ms chunks. Never flush a continuous
   // source. Available output is converted to equivalent source-frame bytes.
   const int target=std::max(4,int(std::ceil(loop.rate*.08))*4),frames=std::max(1,int(std::ceil(loop.rate*.02)));
   for(int chunk=0;chunk<5;chunk++){int available=SDL_GetAudioStreamAvailable(loop.stream),queued=SDL_GetAudioStreamQueued(loop.stream);if(queued<0||available<0){warning("loop queue failed");stopLoop(key);break;}const double pending=queued+double(available)*loop.rate/22050.0;if(pending>=target)break;
    if(!refillLoop(loop,frames)){warning("loop playback failed");stopLoop(key);break;}
   }
  }
 }
 bool play(int bank,int id,float gain=1.0f,int pan=64,int rateOverride=0,int distance=0){const auto* clip=data.find(bank,id);if(device&&!clip&&id!=100)gameplayCosmeticOmission("sound-clip-"+std::to_string(bank)+"-"+std::to_string(id),"Missing optional sound clip bank="+std::to_string(bank)+" sample="+std::to_string(id));const int rate=rateOverride?rateOverride:(clip?clip->rate:0);if(!device||!clip||!std::isfinite(gain)||gain<0||gain>1||pan<0||pan>127||rate<1000||rate>48000||distance<0)return false;Voice* selected=nullptr;const Uint64 now=SDL_GetTicks();for(auto& v:voices)if(now>=v.ends&&SDL_GetAudioStreamQueued(v.stream)<=0&&SDL_GetAudioStreamAvailable(v.stream)<=0){selected=&v;break;}
  // 0x406e15: seven voices, first idle; otherwise replace the farthest only
  // when this request is at least as near. SDL/clock idle status approximates
  // the original Miles playing-state query; equal-distance replacement stays.
  if(!selected){selected=&*std::max_element(voices.begin(),voices.end(),[](const Voice& a,const Voice& b){return a.distance<b.distance;});if(distance>selected->distance){if(bank==4&&id==36&&rockVoiceDiagnostics++<16)std::cerr<<"World audio boulder-smash omitted by native seven-voice priority distance="<<distance<<" farthest="<<selected->distance<<'\n';return false;}if(selected->bank==4&&selected->sample==36&&!(bank==4&&id==36)&&rockVoiceDiagnostics++<16){const int remaining=int(std::count_if(voices.begin(),voices.end(),[](const auto& v){return v.bank==4&&v.sample==36;}))-1;std::cerr<<"World audio boulder-smash voice replaced by bank="<<bank<<" sample="<<id<<" remaining-rock-voices="<<remaining<<'\n';}}
  // Original data remains mono. This portable stereo pan law approximates
  // Miles pan64=center; it does not assert matching Miles channel gain curves.
  const float left=std::min(1.0f,float(127-pan)/63.0f),right=std::min(1.0f,float(pan)/64.0f);std::vector<uint8_t> stereo(clip->pcm.size()*2);for(size_t i=0;i<clip->pcm.size()/2;i++){const int sample=int16_t(uint16_t(clip->pcm[i*2])|(uint16_t(clip->pcm[i*2+1])<<8));const int16_t l=int16_t(std::trunc(sample*left)),r=int16_t(std::trunc(sample*right));stereo[i*4]=uint8_t(l);stereo[i*4+1]=uint8_t(uint16_t(l)>>8);stereo[i*4+2]=uint8_t(r);stereo[i*4+3]=uint8_t(uint16_t(r)>>8);}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,rate};auto* stream=selected->stream;if(!SDL_ClearAudioStream(stream)||!SDL_SetAudioStreamFormat(stream,&input,nullptr)||!SDL_SetAudioStreamGain(stream,gainFor(fxVolume)*gain)||!SDL_PutAudioStreamData(stream,stereo.data(),int(stereo.size()))||!SDL_FlushAudioStream(stream)){warning("playback failed");return false;}selected->ends=now+Uint64(clip->pcm.size())*1000/(2*rate);selected->serial=nextSerial++;selected->gain=gain;selected->distance=distance;selected->bank=bank;selected->sample=id;return true;
 }
};
