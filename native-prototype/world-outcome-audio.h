#pragma once
#include "platform-mobile.h"
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
//408af0/43e6e0: one age-specific digital stream on first terminal transition.
struct OutcomeAudio {
 SDL_AudioStream* stream=nullptr;bool initialized=false;int bytes=0,rate=0,channels=0;Uint64 started=0,duration=0;
 OutcomeAudio()=default;OutcomeAudio(const OutcomeAudio&)=delete;OutcomeAudio& operator=(const OutcomeAudio&)=delete;
 ~OutcomeAudio(){close();}
 void close(){if(stream)SDL_DestroyAudioStream(stream);stream=nullptr;if(initialized)SDL_QuitSubSystem(SDL_INIT_AUDIO);initialized=false;bytes=rate=channels=0;started=duration=0;}
 bool finished()const{return !stream||(started&&SDL_GetTicks()-started>=duration&&SDL_GetAudioStreamQueued(stream)==0);}
 static std::string filename(int age,bool won){static const char* ages[]={"stn","med","mod","fut"};return std::string(ages[age>=0&&age<4?age:0])+(won?"win.wav":"lose.wav");}
 // SDL Android relative names resolve from internal storage/APK, not game CWD.
 static std::string assetPath(int age,bool won,const std::filesystem::path& base=SDL_GetBasePath()){return std::filesystem::absolute(base/"world-assets"/"outcomes"/filename(age,won)).string();}
 bool play(int age,bool won,int percent){close();SDL_AudioSpec spec{};Uint8* pcm=nullptr;Uint32 length=0;const auto path=assetPath(age,won);if(!SDL_LoadWAV(path.c_str(),&spec,&pcm,&length)){std::cerr<<"Outcome audio unavailable: "<<SDL_GetError()<<'\n';return false;}const bool valid=spec.format==SDL_AUDIO_S16LE&&spec.channels>=1&&spec.channels<=2&&spec.freq>=4000&&spec.freq<=48000&&length&&length%(2*spec.channels)==0;if(!valid){SDL_free(pcm);return false;}bytes=int(length);rate=spec.freq;channels=spec.channels;if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){SDL_free(pcm);return false;}initialized=true;stream=tankticsOpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);const float gain=float(std::clamp(percent,0,100)*127/100)/127.0f;const bool ok=stream&&SDL_SetAudioStreamGain(stream,gain)&&SDL_PutAudioStreamData(stream,pcm,int(length))&&SDL_FlushAudioStream(stream)&&SDL_ResumeAudioStreamDevice(stream);SDL_free(pcm);if(!ok){std::cerr<<"Outcome audio unavailable: "<<SDL_GetError()<<'\n';close();}else{started=SDL_GetTicks();duration=(Uint64(length)*1000+Uint64(spec.freq*spec.channels*2)-1)/Uint64(spec.freq*spec.channels*2);}return ok;}
};
