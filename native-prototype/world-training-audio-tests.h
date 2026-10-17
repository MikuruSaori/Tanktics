#pragma once
inline void trainingTypingAudioTests(TrainingTypingAudio& typing){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};
 typing.reset();const auto first=typing.next();check(first.sample==93&&first.rate==21467&&first.volume==89,"Typing policy uses original three RNG draws in sample/rate/gain order");
 const auto second=typing.next();check(second.sample==94&&second.rate==21169&&second.volume==104,"Typing policy preserves original subsequent RNG state");
 typing.reset();int variants=0;for(int i=0;i<1000;i++){const auto request=typing.next();check((request.sample==93||request.sample==94)&&request.rate>=21000&&request.rate<=21999&&request.volume>=80&&request.volume<=104,"Typing sound parameters remain within recovered ranges");variants|=request.sample==93?1:2;}check(variants==3,"Typing policy selects both original clips");
 typing.reset();check(typing.seed==1&&!typing.requests&&!typing.last.sample,"Typing reset clears independent audio state");const auto again=typing.next();check(again.sample==first.sample&&again.rate==first.rate&&again.volume==first.volume,"Typing reset restores deterministic replay");typing.reset();std::cout<<checks<<" training typing sound policy checks passed\n";
}
inline void trainingTypingAudioPlaybackTests(TrainingTypingAudio& typing){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& audio=typing.audio;
 check(audio.ready()&&audio.loaded(4,93)&&audio.loaded(4,94),"Both original typing clips are loaded on an audio device");const int volume=audio.volume();audio.reset();audio.setVolume(75);typing.reset();
 for(int sample:{93,94}){check(typing.tick()&&typing.last.sample==sample&&audio.responsePlaying()&&audio.responseQueued()>0,"Typing tick submits recovered original clip to dedicated channel");const Uint64 deadline=SDL_GetTicks()+2000;while(audio.responsePlaying()&&SDL_GetTicks()<deadline)SDL_Delay(10);check(!audio.responsePlaying(),"Typing one-shot drains on actual audio device");}
 check(audio.activeLoops()==0&&audio.activeVoices()==0,"Typing leaves persistent engines and transient action slots untouched");
 check(typing.tick(),"Typing starts before master mute");audio.setVolume(0);check(typing.tick()&&audio.volume()==0&&audio.responsePlaying(),"Muted typing retains existing response-channel timing with zero gain");audio.setVolume(75);
 check(typing.tick(),"Typing restarts after unmute");const auto count=typing.requests;typing.reset();check(typing.requests==0&&count==5&&audio.responsePlaying(),"Resetting typing policy does not stop a current response");
 audio.reset();audio.setVolume(volume);typing.reset();std::cout<<checks<<" integrated training typing sound playback checks passed\n";
}
