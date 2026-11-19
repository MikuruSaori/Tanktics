#pragma once
//477430 dispatches Stoneage4774c0 or Medieval477500. Wing beat is a spatial one-shot on the
// animation transition from pose <=7 to pose >7, not a continuous loop.
struct BirdAudio {
 // Original per-sample gain belongs to worldSoundSpatial, including0:7 /8.
 // Do not add the former uncalibrated portable0.6 multiplier on top.
 static constexpr float mixGain=1.0f;
 BirdMagnet& bird;WorldSoundSink sound;int previous=0;bool known=false;
 explicit BirdAudio(BirdMagnet& b):bird(b){}
 void reset(){previous=0;known=false;}
 void step(){
  if(bird.nativeClassSoundOwned&&!bird.nativeWingClock.nativeOwner.expired()){reset();return;}
  if(!bird.enabled||(!bird.crane.visible&&bird.crane.held<0)){reset();return;}
  const int old=known?previous:0;previous=bird.frame;known=true;
  if(old<=7&&previous>7){if(bird.era==0)worldSound(sound,0,7,bird.crane.x,bird.bodyY(),bird.crane.z);else if(bird.era==1)worldSound(sound,1,5,bird.crane.x,bird.bodyY(),bird.crane.z);}
 }
};
inline void birdAudioTests(BirdAudio& policy){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& bird=policy.bird;auto& c=bird.crane;
 const auto sink=policy.sound;const bool enabled=bird.enabled,visible=c.visible;const int held=c.held,frame=bird.frame;std::vector<WorldSoundEvent> events;
 policy.sound=[&](const auto& e){events.push_back(e);};bird.enabled=c.visible=true;c.held=-1;
 for(int rate=1;rate<=3;rate++){
  policy.reset();events.clear();int old=0,expected=0;
  for(int tick=0;tick<130;tick++){const int next=(old+rate)%13;if(old<=7&&next>7)expected++;bird.frame=next;policy.step();check(int(events.size())==expected,"Original wing sound follows animation threshold at every pose rate");old=next;}
  check(expected==rate*10,"One wing sound per full animation cycle");
 }
 check(!events.empty()&&events.back().bank==0&&events.back().sample==7&&events.back().x==c.x&&events.back().y==bird.bodyY()&&events.back().z==c.z,"Wing sound retains original sample and bird position");
 bird.frame=8;policy.step();auto count=events.size();bird.frame=9;policy.step();check(events.size()==count,"Repeated pose above threshold remains silent");
 bird.enabled=false;bird.frame=8;policy.step();check(!policy.known&&events.size()==count,"Disabled bird clears pose history without sound");
 bird.enabled=true;c.visible=false;policy.step();check(!policy.known&&events.size()==count,"Hidden unloaded bird is silent");
 c.held=1;bird.frame=1;policy.step();bird.frame=8;policy.step();check(events.size()==count+1,"Held load keeps wing sound active even with hidden pointer");
 policy.reset();check(!policy.known&&policy.previous==0,"Reset clears prior animation pose");policy.sound={};bird.frame=8;policy.step();check(policy.known,"Absent audio sink leaves animation policy safe");
 bird.enabled=enabled;c.visible=visible;c.held=held;bird.frame=frame;policy.sound=sink;policy.reset();std::cout<<checks<<" bird sound policy checks passed\n";
}
inline void birdAudioPlaybackTests(BirdAudio& policy,WorldAudio& audio){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};
 check(audio.ready()&&audio.loaded(0,7),"Original wing sound is loaded on an audio device");auto& bird=policy.bird;auto& c=bird.crane;const auto sink=policy.sound;const bool enabled=bird.enabled,visible=c.visible;const int frame=bird.frame,held=c.held;int emitted=0;bool played=false;
 audio.reset();audio.setVolume(75);WorldSoundPitch pitch;policy.sound=[&](const auto& event){emitted++;const auto spatial=worldSoundSpatial(event,c.x,c.z);const auto* clip=audio.clip(event.bank,event.sample);played=clip&&audio.play(event.bank,event.sample,BirdAudio::mixGain*spatial.volume/127.0f,spatial.pan,pitch.rate(event,clip->rate),spatial.distance);};
 bird.enabled=c.visible=true;c.held=-1;policy.reset();bird.frame=7;policy.step();check(emitted==0,"No wing playback before threshold");bird.frame=8;policy.step();check(emitted==1&&played&&audio.playing()>0,"Bird pose crossing submits original wing PCM to real device");
 const Uint64 deadline=SDL_GetTicks()+audio.duration(0,7)+2000;while(audio.playing()&&SDL_GetTicks()<deadline)SDL_Delay(10);check(audio.playing()==0,"Wing one-shot drains without persistent loop");check(audio.activeLoops()==0,"Bird sound leaves tank loop slots free");
 bird.frame=9;policy.step();check(emitted==1,"Continuing wing pose does not resubmit clip");audio.reset();bird.enabled=enabled;c.visible=visible;c.held=held;bird.frame=frame;policy.sound=sink;policy.reset();std::cout<<checks<<" integrated bird sound playback checks passed\n";
}
