#pragma once
#include "platform-mobile.h"
#include <SDL3/SDL.h>
#include <array>
#include <algorithm>
#include <filesystem>
#include <functional>
#include <iostream>
#include <vector>
#include <cstdint>

// 0x4061f0: first 50 hover requests use 3, then rand()%75 can pick 4..6.
struct MenuSoundPolicy {
 int initialHovers=50; bool special=false;
 int select(int event,bool playing,const std::function<unsigned()>&random){
  if(special){if(playing)return -1;special=false;}
  if(event==3){if(initialHovers){--initialHovers;return 3;}if(random()%75==0){special=true;return int(random()%3)+4;}}
  return event;
 }
};
class MenuAudio {
 struct Clip { SDL_AudioSpec spec{};std::vector<Uint8> bytes; };
 std::array<Clip,7> clips;SDL_AudioStream*stream=nullptr;Uint64 ends=0;MenuSoundPolicy policy;uint32_t seed=1;int fxVolume=75;bool audioInitialized=false,pendingClickUp=false;int lastClip=-1;
 unsigned random(){seed=seed*0x343fdu+0x269ec3u;return (seed>>16)&0x7fff;}
public:
 MenuAudio()=default;MenuAudio(const MenuAudio&)=delete;MenuAudio&operator=(const MenuAudio&)=delete;
 ~MenuAudio(){close();}
 static bool load(const std::filesystem::path&p,SDL_AudioSpec&spec,std::vector<Uint8>&bytes){Uint8*buf=nullptr;Uint32 n=0;if(!SDL_LoadWAV(p.string().c_str(),&spec,&buf,&n))return false;bool ok=spec.format==SDL_AUDIO_S16LE&&spec.channels==1&&spec.freq>=4000&&spec.freq<=48000&&n>0&&n%2==0;if(ok)bytes.assign(buf,buf+n);SDL_free(buf);return ok;}
 bool open(const std::filesystem::path&p){close();seed=uint32_t(SDL_GetTicks());policy={};for(int i=0;i<7;i++){clips[i]={};if(!load(p/("menu_"+std::to_string(i)+".wav"),clips[i].spec,clips[i].bytes))std::cerr<<"Audio unavailable: menu_"<<i<<".wav: "<<SDL_GetError()<<'\n';}
  if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){std::cerr<<"Audio disabled: "<<SDL_GetError()<<'\n';return false;}
  audioInitialized=true;SDL_AudioSpec spec{SDL_AUDIO_S16LE,1,22050};stream=tankticsOpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);if(!stream){std::cerr<<"Audio disabled: "<<SDL_GetError()<<'\n';return false;}
  // Sample volume 100/127; original tank.ini FXVOL=75 -> master floor(75*127/100)=95.
  if(!setVolume(fxVolume)||!SDL_ResumeAudioStreamDevice(stream)){std::cerr<<"Audio disabled: "<<SDL_GetError()<<'\n';close();return false;}return true;
 }
 bool setVolume(int percent){fxVolume=std::clamp(percent,0,100);return !stream||SDL_SetAudioStreamGain(stream,gainFor(fxVolume));}
 static float gainFor(int percent){return (100.0f/127.0f)*(float(std::clamp(percent,0,100)*127/100)/127.0f);}
 float gain()const{return stream?SDL_GetAudioStreamGain(stream):gainFor(fxVolume);}
 void stop(){if(stream)SDL_ClearAudioStream(stream);ends=0;policy={};pendingClickUp=false;lastClip=-1;}
 void close(){if(stream)SDL_DestroyAudioStream(stream);stream=nullptr;ends=0;pendingClickUp=false;lastClip=-1;if(audioInitialized)SDL_QuitSubSystem(SDL_INIT_AUDIO);audioInitialized=false;}
 bool ready()const{return stream!=nullptr;}
 bool loaded(int id)const{return id>=0&&id<7&&!clips[id].bytes.empty();}
 bool busy()const{return stream&&SDL_GetTicks()<ends;}
 int queued()const{return stream?SDL_GetAudioStreamQueued(stream):0;}
 int available()const{return stream?SDL_GetAudioStreamAvailable(stream):0;}
 bool playClip(int id){if(!stream||!loaded(id))return false;auto&c=clips[id];
  if(!SDL_ClearAudioStream(stream)||!SDL_SetAudioStreamFormat(stream,&c.spec,nullptr)||!SDL_PutAudioStreamData(stream,c.bytes.data(),int(c.bytes.size()))||!SDL_FlushAudioStream(stream)){std::cerr<<"Audio playback failed: "<<SDL_GetError()<<'\n';return false;}
  ends=SDL_GetTicks()+Uint64(c.bytes.size())*1000/(2*c.spec.freq);lastClip=id;return true;
 }
 void event(int id){int selected=policy.select(id,busy(),[this](){return random();});if(selected<0)return;if(selected==1&&lastClip==0&&busy()){pendingClickUp=true;return;}pendingClickUp=false;playClip(selected);}
 void pump(){if(pendingClickUp&&!busy()){pendingClickUp=false;playClip(1);}}
 Uint64 duration(int id)const{return loaded(id)?Uint64(clips[id].bytes.size())*1000/(2*clips[id].spec.freq):0;}
};
