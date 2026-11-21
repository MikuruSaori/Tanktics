#pragma once
#include "platform-mobile.h"
#ifdef __ANDROID__
#include "mobile-outcome-touch.h"
#endif
//417a10: original strings1/2/font5; host supplies its current visible world aperture.
//408af0/43e6e0: one age-specific digital stream on first terminal transition.
struct OutcomeAudio {
 SDL_AudioStream* stream=nullptr;bool initialized=false;int bytes=0,rate=0,channels=0;Uint64 started=0,duration=0;
 OutcomeAudio()=default;OutcomeAudio(const OutcomeAudio&)=delete;OutcomeAudio& operator=(const OutcomeAudio&)=delete;
 ~OutcomeAudio(){close();}
 void close(){if(stream)SDL_DestroyAudioStream(stream);stream=nullptr;if(initialized)SDL_QuitSubSystem(SDL_INIT_AUDIO);initialized=false;bytes=rate=channels=0;started=duration=0;}
 bool finished()const{return !stream||(started&&SDL_GetTicks()-started>=duration&&SDL_GetAudioStreamQueued(stream)==0);}
 static std::string filename(int age,bool won){static const char* ages[]={"stn","med","mod","fut"};return std::string(ages[age>=0&&age<4?age:0])+(won?"win.wav":"lose.wav");}
 bool play(int age,bool won,int percent){close();SDL_AudioSpec spec{};Uint8* pcm=nullptr;Uint32 length=0;const auto path=std::string(SDL_GetBasePath())+"world-assets/outcomes/"+filename(age,won);if(!SDL_LoadWAV(path.c_str(),&spec,&pcm,&length)){std::cerr<<"Outcome audio unavailable: "<<SDL_GetError()<<'\n';return false;}const bool valid=spec.format==SDL_AUDIO_S16LE&&spec.channels>=1&&spec.channels<=2&&spec.freq>=4000&&spec.freq<=48000&&length&&length%(2*spec.channels)==0;if(!valid){SDL_free(pcm);return false;}bytes=int(length);rate=spec.freq;channels=spec.channels;if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){SDL_free(pcm);return false;}initialized=true;stream=tankticsOpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);const float gain=float(std::clamp(percent,0,100)*127/100)/127.0f;const bool ok=stream&&SDL_SetAudioStreamGain(stream,gain)&&SDL_PutAudioStreamData(stream,pcm,int(length))&&SDL_FlushAudioStream(stream)&&SDL_ResumeAudioStreamDevice(stream);SDL_free(pcm);if(!ok){std::cerr<<"Outcome audio unavailable: "<<SDL_GetError()<<'\n';close();}else{started=SDL_GetTicks();duration=(Uint64(length)*1000+Uint64(spec.freq*spec.channels*2)-1)/Uint64(spec.freq*spec.channels*2);}return ok;}
};
Scenery loadOutcomeArtwork(){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-outcomes.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing original outcome artwork; run prepare-outcomes.cjs");const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});if(bytes.size()!=29098||std::memcmp(bytes.data(),"TNSC",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=2||le32(bytes.data()+12))throw std::runtime_error("Invalid original outcome artwork");Scenery art;size_t expected=0;for(int i=0;i<2;i++){const auto* record=bytes.data()+16+i*16;const auto width=le32(record),height=le32(record+4),offset=le32(record+8),length=le32(record+12);if(width!=uint32_t(i?298:283)||height!=50||offset!=expected||length!=width*height||length>bytes.size()-48-expected)throw std::runtime_error("Invalid original outcome sprite span");art.sprites.push_back({int(width),int(height),std::vector<uint8_t>(bytes.begin()+48+offset,bytes.begin()+48+offset+length)});expected+=length;}if(expected!=bytes.size()-48)throw std::runtime_error("Trailing outcome artwork");if(art.sprites.size()!=2||!art.instances.empty()||art.sprites[0].width!=283||art.sprites[1].width!=298||art.sprites[0].height!=50||art.sprites[1].height!=50)throw std::runtime_error("Mixed original outcome artwork");return art;}
bool outcomeDismissInput(const SDL_Event& event){
 if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat)return event.key.key==SDLK_RETURN||event.key.key==SDLK_KP_ENTER||event.key.key==SDLK_ESCAPE||event.key.key==SDLK_SPACE;
 if(event.type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN)return false;
 const auto button=event.gbutton.button;return button==SDL_GAMEPAD_BUTTON_SOUTH||button==SDL_GAMEPAD_BUTTON_EAST||button==SDL_GAMEPAD_BUTTON_WEST||button==SDL_GAMEPAD_BUTTON_NORTH||button==SDL_GAMEPAD_BUTTON_START;
}
void outcomeDismissInputTests(){
 SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.key=SDLK_SPACE;
 if(!outcomeDismissInput(event))throw std::runtime_error("Space dismisses win and loss screens after audio");
 event.key.key=SDLK_RETURN;if(!outcomeDismissInput(event))throw std::runtime_error("Enter still dismisses an outcome");
 event.key.repeat=true;if(outcomeDismissInput(event))throw std::runtime_error("Held keys cannot instantly dismiss an outcome");
 event={};event.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;
 for(auto button:{SDL_GAMEPAD_BUTTON_SOUTH,SDL_GAMEPAD_BUTTON_EAST,SDL_GAMEPAD_BUTTON_WEST,SDL_GAMEPAD_BUTTON_NORTH,SDL_GAMEPAD_BUTTON_START}){event.gbutton.button=button;if(!outcomeDismissInput(event))throw std::runtime_error("Face and Options buttons dismiss win and loss screens after audio");}
 event.gbutton.button=SDL_GAMEPAD_BUTTON_DPAD_UP;if(outcomeDismissInput(event))throw std::runtime_error("Direction input cannot dismiss an outcome");
}
struct GameplayOutcome {
 enum Action {None,Retry,Leave};
 int winner=-1;std::unique_ptr<Scenery> artwork;OutcomeAudio music;Uint64 begunAt=0;bool retryPrompt=false;
#ifdef __ANDROID__
 mutable MobileOutcomeTouch touch;
#endif
 //447080 waits100 native visits before replacing a loss with4472e0's prompt.
 void advance(Uint64 now,int localOwner=0){if(winner>=0&&winner!=localOwner&&now>=begunAt&&now-begunAt>=100*49)retryPrompt=true;}
 static const char* retryText(bool controller){return controller?"Play Again? X/O":"Play Again? Y/N";}
 Action handle(const SDL_Event& event,bool audioFinished,int localOwner=0,SDL_Renderer* renderer=nullptr){
  if(winner<0)return None;
#ifdef __ANDROID__
  const auto tapped=touch.handle(event,audioFinished,retryPrompt,winner==localOwner,renderer);if(tapped==MobileOutcomeTouch::Retry)return Retry;if(tapped==MobileOutcomeTouch::Leave)return Leave;if(tapped==MobileOutcomeTouch::Prompt){retryPrompt=true;return None;}
#else
  (void)renderer;
#endif
  if(!audioFinished)return None;
  if(winner==localOwner)return outcomeDismissInput(event)?Leave:None;
  if(!retryPrompt){if(outcomeDismissInput(event))retryPrompt=true;return None;}
  if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){if(event.key.key==SDLK_Y)return Retry;if(event.key.key==SDLK_N)return Leave;}
  if(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){if(event.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH)return Retry;if(event.gbutton.button==SDL_GAMEPAD_BUTTON_EAST)return Leave;}
  return None;
 }
 static SDL_Rect presentationViewport(int width,int height,SDL_Rect view){if(!view.w&&!view.h)view={0,0,width,height};if(view.x<0||view.y<0||view.w<1||view.h<1||view.x>width-view.w||view.y>height-view.h)throw std::runtime_error("Invalid outcome world aperture");return view;}
 void drawRetry(const GameplayHud& font,const std::vector<uint32_t>& palette,void* pixels,int pitch,int width,int height,bool controller,SDL_Rect viewport={0,0,0,0})const{
  const std::string text=
#ifdef __ANDROID__
 "Play Again?";
#else
 retryText(controller);
#endif
 int span=0,fontHeight=0;for(const auto& glyph:font.glyphs)fontHeight=std::max(fontHeight,glyph.height);for(unsigned char c:text)span+=font.glyphs[c].width;
  const auto view=presentationViewport(width,height,viewport);font.text(text,view.x+((view.w-span)>>1),view.y+((view.h-fontHeight)>>1)
#ifdef __ANDROID__
 -32
#endif
 ,palette,pixels,pitch,width,height);
#ifdef __ANDROID__
 touch.viewport=view;touch.buttonHeight=std::max(42,fontHeight+12);touch.draw(font,palette,pixels,pitch,width,height);
#endif
 }
 bool begin(int result,int age,int localOwner,int volume,bool sound=true){if(result<0||winner>=0)return false;winner=result;begunAt=SDL_GetTicks();artwork=std::make_unique<Scenery>(loadOutcomeArtwork());if(sound)music.play(age,result==localOwner,volume);return true;}
 void draw(const std::vector<uint32_t>& palette,void* pixels,int pitch,int localOwner=0,int width=640,int height=480,const GameplayHud* retryFont=nullptr,SDL_Rect viewport={0,0,0,0})const{if(winner<0||!artwork)return;if(palette.size()!=256||!pixels||width<1||height<1||pitch<width*4)throw std::runtime_error("Invalid outcome render target");const auto view=presentationViewport(width,height,viewport);
#ifdef __ANDROID__
 touch.viewport=view;
#endif
 if(retryPrompt&&winner!=localOwner&&retryFont){drawRetry(*retryFont,palette,pixels,pitch,width,height,tankticsControllerLastInput,view);return;}const auto& sprite=artwork->sprites[winner==localOwner?0:1];const int left=view.x+view.w/2-sprite.width/2,top=view.y+view.h/2-sprite.height/2;for(int y=0;y<sprite.height;y++){const int dy=top+y;if(dy<view.y||dy>=view.y+view.h)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(dy)*pitch);for(int x=0;x<sprite.width;x++){const int dx=left+x,index=sprite.pixels[size_t(y)*sprite.width+x];if(index&&dx>=view.x&&dx<view.x+view.w)row[dx]=palette[index];}}}
};
void gameplayRetryTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const bool previous=tankticsControllerLastInput;const auto font=loadGameplayHud();SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.key=SDLK_Y;
 GameplayOutcome loss;loss.begin(1,0,0,0,false);check(loss.handle(event,true)==GameplayOutcome::None,"Y before the native retry phase cannot restart the mission");loss.advance(loss.begunAt+4899);check(!loss.retryPrompt,"Retry retains original100-visit delay");loss.advance(loss.begunAt+4900);check(loss.retryPrompt,"Hundredth native visit reveals original loss retry prompt");check(loss.handle(event,false)==GameplayOutcome::None,"Retry cannot bypass unfinished loss audio");event.key.repeat=true;check(loss.handle(event,true)==GameplayOutcome::None,"Held Y cannot answer a newly opened prompt");event.key.repeat=false;check(loss.handle(event,true)==GameplayOutcome::Retry,"Fresh Y requests complete scene reconstruction");event.key.key=SDLK_N;check(loss.handle(event,true)==GameplayOutcome::Leave,"Fresh N requests mission selection");
 GameplayOutcome skipped;skipped.begin(1,0,0,0,false);for(auto key:{SDLK_SPACE,SDLK_RETURN,SDLK_ESCAPE}){event.key.key=key;check(skipped.handle(event,false)==GameplayOutcome::None&&!skipped.retryPrompt,"Outcome dismissal cannot bypass audio gate");}event.key.key=SDLK_SPACE;check(skipped.handle(event,true)==GameplayOutcome::None&&skipped.retryPrompt,"Space advances loss to retry without choosing an answer");check(skipped.handle(event,true)==GameplayOutcome::None,"Space cannot accidentally answer the retry prompt");
 event={};event.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;event.gbutton.button=SDL_GAMEPAD_BUTTON_SOUTH;check(loss.handle(event,true)==GameplayOutcome::Retry,"Cross answers retry Yes");check(loss.handle(event,false)==GameplayOutcome::None,"Controller Yes obeys audio gate");event.gbutton.button=SDL_GAMEPAD_BUTTON_EAST;check(loss.handle(event,true)==GameplayOutcome::Leave,"Circle answers retry No");event.gbutton.button=SDL_GAMEPAD_BUTTON_START;check(loss.handle(event,true)==GameplayOutcome::None,"Options cannot accidentally answer X/O prompt");
 GameplayOutcome win;win.begin(0,0,0,0,false);win.advance(win.begunAt+10000);check(!win.retryPrompt&&win.handle(event,true)==GameplayOutcome::Leave&&win.handle(event,false)==GameplayOutcome::None,"Victory keeps existing audio-gated dismissal and never asks retry");
 std::vector<uint32_t> palette(256);for(int n=0;n<256;n++)palette[n]=0xff000000u|uint32_t(n)*0x010101;
 for(bool controller:{false,true})for(int width:{640,768}){tankticsControllerLastInput=controller;const int stride=width+5;constexpr uint32_t sentinel=0x12345678;std::vector<uint32_t> actual(size_t(stride)*480,sentinel),expected=actual;const std::string label=GameplayOutcome::retryText(controller);int span=0,height=0;for(unsigned char c:label)span+=font.glyphs[c].width;for(const auto& glyph:font.glyphs)height=std::max(height,glyph.height);int left=(width-span)>>1;const int top=(480-height)>>1;size_t ink=0;for(unsigned char c:label){const auto& glyph=font.glyphs[c];for(int y=0;y<glyph.height;y++)for(int x=0;x<glyph.width;x++){const auto color=font.pixels[glyph.offset+size_t(y)*glyph.width+x];if(color){expected[size_t(top+y)*stride+left+x]=palette[color];++ink;}}left+=glyph.width;}loss.draw(palette,actual.data(),stride*4,0,width,480,&font);check(ink>100&&actual==expected,"Retry uses exact original font4 pixels and center in classic/widescreen with transparent margins");}
 event={};event.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;tankticsObserveInputDevice(event);check(tankticsControllerLastInput&&std::string(GameplayOutcome::retryText(tankticsControllerLastInput))=="Play Again? X/O","Controller input hot-swaps retry button wording");event.type=SDL_EVENT_KEY_DOWN;tankticsObserveInputDevice(event);check(!tankticsControllerLastInput&&std::string(GameplayOutcome::retryText(tankticsControllerLastInput))=="Play Again? Y/N","Keyboard restores source retry wording");tankticsControllerLastInput=previous;
 std::cout<<checks<<" original retry delay, audio admission, answer and font4 presentation checks passed\n";
}

void gameplayOutcomeTests(){gameplayRetryTests();int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};GameplayOutcome outcome;check(!outcome.begin(-1,0,0,75,false)&&!outcome.artwork,"Active gameplay cannot start outcome artwork or music");check(outcome.begin(0,0,0,75,false)&&outcome.winner==0&&outcome.artwork,"Local victory starts original outcome exactly once");check(!outcome.begin(1,0,0,75,false)&&outcome.winner==0,"Subsequent render updates cannot replace/restart an established outcome");std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i)*0x010101;constexpr uint32_t sentinel=0xffab12fe;for(int result:{0,1})for(int width:{640,768}){GameplayOutcome state;state.begin(result,0,0,75,false);const int stride=width+4;std::vector<uint32_t> actual(stride*480,sentinel),expected=actual;state.draw(palette,actual.data(),stride*4,0,width);const auto& sprite=state.artwork->sprites[result];size_t changed=0;for(int y=0;y<sprite.height;y++)for(int x=0;x<sprite.width;x++){const auto index=sprite.pixels[y*sprite.width+x];if(index){expected[(240-sprite.height/2+y)*stride+width/2-sprite.width/2+x]=palette[index];++changed;}}check(changed>1000&&actual==expected,"Native outcome pixels center in classic/widescreen while preserving transparent scenery and padded pitch");}for(int result:{0,1})for(const auto size:std::array<std::array<int,2>,5>{{{{640,480}},{{768,480}},{{854,480}},{{960,600}},{{1280,720}}}})for(bool sidebar:{false,true}){const int width=size[0],height=size[1],stride=width+4;const SDL_Rect view{sidebar?168:8,8,width-(sidebar?168:8)-8,height-16};GameplayOutcome state;state.begin(result,0,0,75,false);std::vector<uint32_t> actual(stride*height,sentinel),expected=actual;state.draw(palette,actual.data(),stride*4,0,width,height,nullptr,view);const auto& art=state.artwork->sprites[result];const int left=view.x+view.w/2-art.width/2,top=view.y+view.h/2-art.height/2;for(int y=0;y<art.height;++y)for(int x=0;x<art.width;++x){const auto c=art.pixels[y*art.width+x];if(c)expected[(top+y)*stride+left+x]=palette[c];}check(actual==expected,"Win/loss artwork centers in the visible world aperture in every aspect ratio with sidebar shown or hidden");}{const auto font=loadGameplayHud();const bool prior=tankticsControllerLastInput;for(bool controller:{false,true})for(bool sidebar:{false,true}){tankticsControllerLastInput=controller;constexpr int width=854,height=480,stride=858;const SDL_Rect view{sidebar?168:8,8,width-(sidebar?168:8)-8,height-16};GameplayOutcome state;state.begin(1,0,0,75,false);state.retryPrompt=true;std::vector<uint32_t> actual(stride*height,sentinel),expected=actual;state.draw(palette,actual.data(),stride*4,0,width,height,&font,view);const std::string text=GameplayOutcome::retryText(controller);int span=0,fontHeight=0;for(const auto& glyph:font.glyphs)fontHeight=std::max(fontHeight,glyph.height);for(unsigned char c:text)span+=font.glyphs[c].width;font.text(text,view.x+((view.w-span)>>1),view.y+((view.h-fontHeight)>>1),palette,expected.data(),stride*4,width,height);check(actual==expected,"Retry prompt shares the visible world center for keyboard/controller and sidebar modes");}tankticsControllerLastInput=prior;}for(int age=0;age<4;age++)check(OutcomeAudio::filename(age,true)!=OutcomeAudio::filename(age,false),"Each age has distinct original win and loss streams");check(OutcomeAudio::filename(4,true)=="stnwin.wav"&&OutcomeAudio::filename(-1,false)=="stnlose.wav","Original unknown age defaults to Stone Age outcome audio");std::cout<<checks<<" original mission outcome artwork and transition checks passed\n";}

void gameplayOutcomeAudioTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const bool before=(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)!=0;for(int age=0;age<4;age++)for(bool won:{false,true}){OutcomeAudio audio;check(audio.play(age,won,0),"Original age-specific outcome WAV opens and queues on actual SDL playback device");check(audio.stream&&audio.bytes>100000&&audio.rate==22050&&audio.channels==2&&SDL_GetAudioStreamGain(audio.stream)==0,"Outcome retains original stereo PCM rate and obeys zero digital master volume");check(SDL_GetAudioStreamQueued(audio.stream)>0||SDL_GetAudioStreamAvailable(audio.stream)>0,"Outcome PCM reaches its live stream");audio.close();check(!audio.stream&&!audio.initialized&&!audio.bytes,"Leaving outcome destroys its stream and releases only its own audio reference");}check(((SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)!=0)==before,"Outcome teardown preserves prior frontend/gameplay audio subsystem ownership");std::cout<<checks<<" original outcome stream playback and cleanup checks passed\n";}
