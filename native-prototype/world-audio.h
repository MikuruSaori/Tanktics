#pragma once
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
class WorldAudio {
 struct Voice {SDL_AudioStream* stream=nullptr;Uint64 ends=0,serial=0;float gain=1;int distance=0;};
 WorldAudioData data;SDL_AudioDeviceID device=0;std::array<Voice,7> voices{};int fxVolume=75;Uint64 nextSerial=1;bool audioInitialized=false;
 void warning(const char* action)const{std::cerr<<"World audio "<<action<<": "<<SDL_GetError()<<'\n';}
public:
 WorldAudio()=default;WorldAudio(const WorldAudio&)=delete;WorldAudio& operator=(const WorldAudio&)=delete;~WorldAudio(){close();}
 static float gainFor(int percent){return float(std::clamp(percent,0,100)*127/100)/127.0f;}
 static int settingsVolume(const std::string& filename){std::ifstream f(filename);std::string line;int value=75;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.rfind("FXVOL=",0)!=0)continue;try{size_t used=0;const auto text=line.substr(6);int n=std::stoi(text,&used);if(used==text.size()&&n>=0&&n<=100)value=n;}catch(...) {}}return value;}
 bool open(WorldAudioData cache,const std::string& settings=""){close();data=std::move(cache);fxVolume=settingsVolume(settings.empty()?std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"../native-settings.ini":settings);if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){warning("disabled");return false;}audioInitialized=true;SDL_AudioSpec output{SDL_AUDIO_S16LE,2,22050};device=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&output);if(!device){warning("disabled");close();return false;}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,22050};std::array<SDL_AudioStream*,7> streams{};for(size_t i=0;i<voices.size();i++){voices[i].stream=SDL_CreateAudioStream(&input,&output);if(!voices[i].stream){warning("stream creation failed");close();return false;}streams[i]=voices[i].stream;}if(!SDL_BindAudioStreams(device,streams.data(),int(streams.size()))||!SDL_ResumeAudioDevice(device)){warning("device setup failed");close();return false;}return true;
 }
 bool openCache(const std::string& settings="",const std::string& filename=""){try{return open(loadWorldAudio(filename),settings);}catch(const std::exception& e){close();std::cerr<<"World audio disabled: "<<e.what()<<'\n';return false;}}
 bool open(){return openCache();}
 void reset(){for(auto& voice:voices){if(voice.stream)SDL_ClearAudioStream(voice.stream);voice.ends=voice.serial=0;}nextSerial=1;}
 void close(){for(auto& voice:voices){if(voice.stream)SDL_DestroyAudioStream(voice.stream);voice={};}if(device)SDL_CloseAudioDevice(device);device=0;nextSerial=1;if(audioInitialized)SDL_QuitSubSystem(SDL_INIT_AUDIO);audioInitialized=false;}
 bool ready()const{return device!=0;}bool loaded(int bank,int id)const{return data.find(bank,id)!=nullptr;}size_t clipCount()const{return data.clips.size();}int volume()const{return fxVolume;}
 const WorldAudioClip* clip(int bank,int id)const{return data.find(bank,id);}Uint64 duration(int bank,int id)const{const auto* c=clip(bank,id);return c?Uint64(c->pcm.size())*1000/(2*c->rate):0;}float gain()const{return gainFor(fxVolume);}
 bool setVolume(int percent){fxVolume=std::clamp(percent,0,100);bool ok=true;for(auto& voice:voices)if(voice.stream&&!SDL_SetAudioStreamGain(voice.stream,gainFor(fxVolume)*voice.gain))ok=false;return ok;}
 int queued()const{int total=0;for(const auto& v:voices)if(v.stream)total+=std::max(0,SDL_GetAudioStreamQueued(v.stream));return total;}
 int available()const{int total=0;for(const auto& v:voices)if(v.stream)total+=std::max(0,SDL_GetAudioStreamAvailable(v.stream));return total;}
 int playing()const{int n=0;for(const auto& v:voices)if(v.stream&&(SDL_GetTicks()<v.ends||SDL_GetAudioStreamQueued(v.stream)>0||SDL_GetAudioStreamAvailable(v.stream)>0))n++;return n;}
 int activeVoices()const{return playing();}int pendingBytes()const{return queued();}
 bool play(int bank,int id,float gain=1.0f,int pan=64,int rateOverride=0,int distance=0){const auto* clip=data.find(bank,id);const int rate=rateOverride?rateOverride:(clip?clip->rate:0);if(!device||!clip||!std::isfinite(gain)||gain<0||gain>1||pan<0||pan>127||rate<1000||rate>48000||distance<0)return false;Voice* selected=nullptr;const Uint64 now=SDL_GetTicks();for(auto& v:voices)if(now>=v.ends&&SDL_GetAudioStreamQueued(v.stream)<=0&&SDL_GetAudioStreamAvailable(v.stream)<=0){selected=&v;break;}
  // 0x406e15: seven voices, first idle; otherwise replace the farthest only
  // when this request is at least as near. SDL/clock idle status approximates
  // the original Miles playing-state query; equal-distance replacement stays.
  if(!selected){selected=&*std::max_element(voices.begin(),voices.end(),[](const Voice& a,const Voice& b){return a.distance<b.distance;});if(distance>selected->distance)return false;}
  // Original data remains mono. This portable stereo pan law approximates
  // Miles pan64=center; it does not assert matching Miles channel gain curves.
  const float left=std::min(1.0f,float(127-pan)/63.0f),right=std::min(1.0f,float(pan)/64.0f);std::vector<uint8_t> stereo(clip->pcm.size()*2);for(size_t i=0;i<clip->pcm.size()/2;i++){const int sample=int16_t(uint16_t(clip->pcm[i*2])|(uint16_t(clip->pcm[i*2+1])<<8));const int16_t l=int16_t(std::trunc(sample*left)),r=int16_t(std::trunc(sample*right));stereo[i*4]=uint8_t(l);stereo[i*4+1]=uint8_t(uint16_t(l)>>8);stereo[i*4+2]=uint8_t(r);stereo[i*4+3]=uint8_t(uint16_t(r)>>8);}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,rate};auto* stream=selected->stream;if(!SDL_ClearAudioStream(stream)||!SDL_SetAudioStreamFormat(stream,&input,nullptr)||!SDL_SetAudioStreamGain(stream,gainFor(fxVolume)*gain)||!SDL_PutAudioStreamData(stream,stereo.data(),int(stereo.size()))||!SDL_FlushAudioStream(stream)){warning("playback failed");return false;}selected->ends=now+Uint64(clip->pcm.size())*1000/(2*rate);selected->serial=nextSerial++;selected->gain=gain;selected->distance=distance;return true;
 }
};
