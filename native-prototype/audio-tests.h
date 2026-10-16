#pragma once
#include "menu-audio.h"
#include <stdexcept>
inline int audioTests(const std::filesystem::path&home){int checks=0;auto check=[&](bool b,const char*why){if(!b)throw std::runtime_error(why);checks++;};
 check(SDL_Init(SDL_INIT_AUDIO),SDL_GetError());
 std::cout<<"SDL audio driver: "<<SDL_GetCurrentAudioDriver()<<'\n';
 SDL_AudioSpec spec{};std::vector<Uint8>b;
 check(!MenuAudio::load(home/"assets/audio/does-not-exist.wav",spec,b),"Missing-file check");
 check(!MenuAudio::load(home/"tests/invalid-wave.txt",spec,b),"Malformed WAV rejection");
 for(int id=0;id<7;id++){
  check(MenuAudio::load(home/("assets/audio/menu_"+std::to_string(id)+".wav"),spec,b),"Original WAV load");
  SDL_AudioStream*s=SDL_CreateAudioStream(&spec,&spec);check(s!=nullptr,SDL_GetError());
  check(SDL_PutAudioStreamData(s,b.data(),int(b.size()))&&SDL_FlushAudioStream(s),SDL_GetError());
  std::vector<Uint8>roundtrip(b.size());int n=SDL_GetAudioStreamData(s,roundtrip.data(),int(roundtrip.size()));
  check(n==int(b.size())&&b==roundtrip,"PCM stream roundtrip mismatch");SDL_DestroyAudioStream(s);
 }
 MenuSoundPolicy p;for(int i=0;i<50;i++)check(p.select(3,false,[](){return 0u;})==3,"Initial 50 hovers");
 int calls=0;check(p.select(3,false,[&calls](){return calls++==0?0u:2u;})==6,"Rare hover selection");
 check(p.select(0,true,[](){return 0u;})==-1,"Special sound must block press");
 check(p.select(1,true,[](){return 0u;})==-1,"Special sound must block release");
 check(p.select(0,false,[](){return 0u;})==0,"Resume after special finishes");
 MenuAudio audio;check(audio.open(home/"assets/audio"),"Open actual SDL playback device");
 check(audio.setVolume(0)&&audio.gain()==0.0f,"Actual SDL mute gain");
 check(audio.setVolume(100)&&audio.gain()==MenuAudio::gainFor(100),"Actual SDL maximum gain");
 check(audio.setVolume(75)&&audio.gain()==MenuAudio::gainFor(75),"Restore original SDL gain");
 check(!audio.playClip(-1)&&!audio.playClip(7),"Invalid sound ID rejection");
 for(int id=0;id<7;id++){check(audio.loaded(id),"Missing authentic sound");check(audio.playClip(id),"Submit sound to actual device");SDL_Delay(Uint32(audio.duration(id)+250));check(audio.queued()==0&&audio.available()==0,"Device did not drain sample");std::cout<<"Original sample "<<id<<" submitted and drained\n";}
 check(audio.playClip(6)&&audio.playClip(3),"Shared voice interruption");SDL_Delay(300);check(audio.queued()==0&&audio.available()==0,"Interrupted sound must not remain queued");audio.close();
 MenuAudio missing;check(missing.open(home/"tests/missing-audio"),"Open device for graceful missing-files test");check(!missing.loaded(0)&&!missing.playClip(0),"Missing-file playback must be silent and return false");missing.close();
 SDL_Quit();std::cout<<checks<<" audio checks passed\n";return 0;
}
