#ifndef TANKTICS_MOBILE_INPUT_TEST
#define TANKTICS_MOBILE_INPUT_TEST
#endif
#include "../../native-prototype/world-outcome-audio.h"
#include <cmath>
#include <stdexcept>

int main(){try{
 int checks=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 const bool before=(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)!=0;
 check(SDL_InitSubSystem(SDL_INIT_AUDIO),"Actual SDL audio frontend owner opens");
 for(int age=0;age<4;age++)for(bool won:{false,true}){
  const auto path=OutcomeAudio::assetPath(age,won),androidEmptyBase=OutcomeAudio::assetPath(age,won,{});
  check(std::filesystem::path(path).is_absolute()&&std::filesystem::path(androidEmptyBase).is_absolute(),"Outcome passes absolute filesystem names even with Android empty base path");
  check(std::filesystem::equivalent(path,androidEmptyBase),"Default and empty-base resolution select the same real runtime WAV");
  SDL_AudioSpec spec{};Uint8* pcm=nullptr;Uint32 length=0;
  check(SDL_LoadWAV(androidEmptyBase.c_str(),&spec,&pcm,&length),"All eight actual staged outcome WAVs decode from the corrected Android path");
  check(spec.format==SDL_AUDIO_S16LE&&spec.freq==22050&&spec.channels==2&&length>100000,"Original stereo PCM descriptor and full payload retained");
  bool audible=false;for(Uint32 n=0;n<length;n++)audible|=pcm[n]!=0;SDL_free(pcm);check(audible,"Every original win/loss PCM payload contains nonzero samples");
  OutcomeAudio audio;check(audio.play(age,won,50),"Normal OutcomeAudio owner opens and resumes its actual SDL stream");
  check(SDL_PauseAudioStreamDevice(audio.stream),"Playback can be inspected without draining its source");
  check(audio.bytes==int(length)&&audio.rate==22050&&audio.channels==2,"Normal playback consumes the complete original track");
  check(SDL_GetAudioStreamQueued(audio.stream)>0||SDL_GetAudioStreamAvailable(audio.stream)>0,"Decoded outcome samples reach the live SDL stream");
  check(std::abs(SDL_GetAudioStreamGain(audio.stream)-(63.f/127.f))<.00001f,"Original digital volume curve retains the requested fifty percent setting");
  check(SDL_GetAudioDeviceGain(SDL_GetAudioStreamDevice(audio.stream))==.5f,"Mobile outcome playback retains the approved master volume cap");
  check(audio.duration>1000&&!audio.finished(),"Outcome dismissal remains blocked while the real music is queued");
  audio.close();check(!audio.stream&&!audio.initialized&&!audio.bytes&&audio.finished(),"Leaving outcome releases its own stream and completion gate cleanly");
  check((SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)!=0,"Outcome teardown preserves the pre-existing frontend audio owner");
 }
 {OutcomeAudio audio;check(audio.play(0,true,0),"Actual Stone Age victory starts for natural completion check");const auto deadline=SDL_GetTicks()+audio.duration+2000;while(!audio.finished()&&SDL_GetTicks()<deadline){SDL_PumpEvents();SDL_Delay(10);}check(audio.finished(),"Actual victory stream drains naturally and unlocks dismissal after its full clip");check(SDL_GetAudioStreamQueued(audio.stream)==0,"Natural completion consumes all queued victory samples");}
 SDL_QuitSubSystem(SDL_INIT_AUDIO);check(((SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)!=0)==before,"All eight playback cycles balance their SDL audio references");
 std::cout<<checks<<" mobile outcome path/actual WAV/playback/gain/lifetime checks passed for all eight tracks\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
