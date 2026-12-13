#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "media-backend.h"
#include "platform-android-media.h"
#ifdef __ANDROID__
#include "platform-mobile.h"
#endif
// Native446932..44694e startup order: Interplay, DMA, game intro.
// Generated RGB24/PCM cache keeps playback independent of Windows Indeo codecs.
struct StartupMovie {
 std::ifstream file;uint32_t width=0,height=0,numerator=0,denominator=0,frames=0,rate=0,channels=0,audioBytes=0,frameBytes=0;
 static uint32_t word(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
 bool open(const std::filesystem::path& path){file.open(path,std::ios::binary);if(!file)return false;std::array<uint8_t,64> header{};if(!file.read(reinterpret_cast<char*>(header.data()),header.size())||std::memcmp(header.data(),"TNMV",4)||word(header.data()+4)!=1)throw std::runtime_error("Invalid startup movie cache");width=word(header.data()+8);height=word(header.data()+12);numerator=word(header.data()+16);denominator=word(header.data()+20);frames=word(header.data()+24);rate=word(header.data()+28);channels=word(header.data()+32);audioBytes=word(header.data()+36);frameBytes=word(header.data()+40);if(!width||width>640||!height||height>480||!numerator||numerator>120||!denominator||denominator>1000||!frames||frames>15000||rate!=22050||channels!=2||!audioBytes||audioBytes>64*1024*1024||audioBytes%4||frameBytes!=width*height*3)throw std::runtime_error("Invalid startup movie dimensions or streams");for(int p=44;p<64;p+=4)if(word(header.data()+p))throw std::runtime_error("Unsupported startup movie flags");file.seekg(0,std::ios::end);const uint64_t expected=64+uint64_t(frameBytes)*frames+audioBytes;if(expected>1024*1024*1024||uint64_t(file.tellg())!=expected)throw std::runtime_error("Truncated startup movie cache");return true;}
 uint64_t duration()const{return uint64_t(frames)*denominator*1000/numerator;}
 uint32_t frameAt(uint64_t milliseconds)const{return uint32_t(std::min<uint64_t>(frames-1,milliseconds*numerator/(uint64_t(denominator)*1000)));}
 void read(uint32_t frame,std::vector<uint8_t>& pixels){if(frame>=frames)throw std::runtime_error("Invalid startup frame");pixels.resize(frameBytes);file.seekg(64+uint64_t(frame)*frameBytes);if(!file.read(reinterpret_cast<char*>(pixels.data()),pixels.size()))throw std::runtime_error("Unreadable startup movie frame");}
 std::vector<uint8_t> audio(){std::vector<uint8_t> pcm(audioBytes);file.seekg(64+uint64_t(frames)*frameBytes);if(!file.read(reinterpret_cast<char*>(pcm.data()),pcm.size()))throw std::runtime_error("Unreadable startup movie audio");return pcm;}
};
inline bool startupSkipKey(SDL_Keycode key){
 if((key>=SDLK_A&&key<=SDLK_Z)||(key>=SDLK_0&&key<=SDLK_9)||(key>=SDLK_KP_1&&key<=SDLK_KP_0))return true;
 switch(key){case SDLK_SPACE:case SDLK_RETURN:case SDLK_KP_ENTER:case SDLK_ESCAPE:case SDLK_BACKSPACE:case SDLK_TAB:case SDLK_UP:case SDLK_DOWN:case SDLK_LEFT:case SDLK_RIGHT:return true;default:return false;}
}
inline bool startupSkip(const SDL_Event& event){return (event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat&&startupSkipKey(event.key.key))||event.type==SDL_EVENT_MOUSE_BUTTON_DOWN||event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN;}
// SDL emits mapped gamepad input only while a device is open. Movie playback
// precedes the menu's controller owner, so keep all available devices open here.
struct StartupGamepads {
 std::vector<SDL_Gamepad*> pads;
 explicit StartupGamepads(bool open=true){if(open)scan();}
 ~StartupGamepads(){for(auto* pad:pads)SDL_CloseGamepad(pad);}
 void scan(){for(auto it=pads.begin();it!=pads.end();)if(!SDL_GamepadConnected(*it)){SDL_CloseGamepad(*it);it=pads.erase(it);}else ++it;int count=0;auto* ids=SDL_GetGamepads(&count);for(int i=0;i<count;i++){bool open=false;for(auto* pad:pads)if(SDL_GetGamepadID(pad)==ids[i]){open=true;break;}if(!open)if(auto* pad=SDL_OpenGamepad(ids[i]))pads.push_back(pad);}SDL_free(ids);}
};
enum class StartupResult {Finished,Skipped,Quit,Unavailable};
inline StartupResult playStartupMovie(SDL_Window*,SDL_Renderer* renderer,const std::filesystem::path& path,int volume,const std::function<bool(const SDL_Event&)>& displayEvent={},StartupGamepads* owner=nullptr){
 StartupMovie movie;if(!movie.open(path)){std::cerr<<"Startup clip unavailable: "<<path.filename().string()<<'\n';return StartupResult::Finished;}
 StartupGamepads localGamepads(!owner);auto& gamepads=owner?*owner:localGamepads;
 struct Playback {SDL_Texture* texture=nullptr;SDL_AudioStream* stream=nullptr;bool audio=false;~Playback(){if(stream)SDL_DestroyAudioStream(stream);if(audio)SDL_QuitSubSystem(SDL_INIT_AUDIO);if(texture)SDL_DestroyTexture(texture);}} playback;
 playback.texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB24,SDL_TEXTUREACCESS_STREAMING,int(movie.width),int(movie.height));if(!playback.texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureScaleMode(playback.texture,SDL_SCALEMODE_NEAREST);
 auto pcm=movie.audio();if(SDL_InitSubSystem(SDL_INIT_AUDIO)){playback.audio=true;SDL_AudioSpec spec{SDL_AUDIO_S16LE,2,22050};playback.stream=tankticsOpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);if(playback.stream){if(!SDL_SetAudioStreamGain(playback.stream,float(std::clamp(volume,0,100)*127/100)/127.0f)||!SDL_PutAudioStreamData(playback.stream,pcm.data(),int(pcm.size()))||!SDL_FlushAudioStream(playback.stream)||!SDL_ResumeAudioStreamDevice(playback.stream))throw std::runtime_error(SDL_GetError());}}
 const auto started=SDL_GetTicks();uint32_t previous=UINT32_MAX;std::vector<uint8_t> pixels;while(SDL_GetTicks()-started<movie.duration()){SDL_Event event{};while(SDL_PollEvent(&event)){if(event.type==SDL_EVENT_GAMEPAD_ADDED||event.type==SDL_EVENT_GAMEPAD_REMOVED)gamepads.scan();if(displayEvent&&displayEvent(event))continue;if(event.type==SDL_EVENT_QUIT)return StartupResult::Quit;if(startupSkip(event))return StartupResult::Skipped;}const auto frame=movie.frameAt(SDL_GetTicks()-started);if(frame!=previous){movie.read(frame,pixels);if(!SDL_UpdateTexture(playback.texture,nullptr,pixels.data(),int(movie.width*3)))throw std::runtime_error(SDL_GetError());previous=frame;}SDL_SetRenderDrawColor(renderer,0,0,0,255);if(!SDL_RenderClear(renderer)||!SDL_RenderTexture(renderer,playback.texture,nullptr,nullptr)||!tanktics::present60(renderer))throw std::runtime_error(SDL_GetError());SDL_Delay(4);}return StartupResult::Finished;
}
//40c1c0 native slots. Slot5 end.avi is absent from the supplied files.
//Slot8 retains the supplied promotional clip; normal playable exit does not call it.
inline const char* mediaMovieName(int id){static const char* clips[]={nullptr,"intro","dragon","heli","saucer","end","dmaman","inter","exit"};return id>=1&&id<=8?clips[id]:nullptr;}
inline std::filesystem::path enhancedMoviePath(const std::filesystem::path& home,int id){const auto* name=mediaMovieName(id);if(!name)throw std::runtime_error("Unavailable original movie slot");return home.parent_path()/"game/media-enhanced/real-esrgan-1280x960"/(std::string(name)+".mp4");}
// Interplay's supplied clip has17 black source rows at each edge of its240px
// canvas. Trim those only for this requested fullscreen opening presentation.
inline SDL_FRect openingMovieSource(int width,int height,int outputWidth,int outputHeight){
 const float border=height*(17.0f/240.0f);SDL_FRect source{0,border,float(width),height-2*border};
 const float aspect=float(outputWidth)/outputHeight;
 if(source.w/source.h>aspect){const float w=source.h*aspect;source.x+=(source.w-w)/2;source.w=w;}
 else{const float h=source.w/aspect;source.y+=(source.h-h)/2;source.h=h;}return source;
}
struct OpeningMoviePresentation {
 SDL_Renderer* renderer;bool enabled;int width=0,height=0;SDL_RendererLogicalPresentation mode=SDL_LOGICAL_PRESENTATION_DISABLED;SDL_Rect viewport{},clip{};bool customViewport=false,clipped=false;float scaleX=1,scaleY=1;
 OpeningMoviePresentation(SDL_Renderer* r,bool fill):renderer(r),enabled(fill){if(!enabled)return;
  if(!SDL_GetRenderLogicalPresentation(r,&width,&height,&mode)||!SDL_GetRenderViewport(r,&viewport)||!SDL_GetRenderClipRect(r,&clip)||!SDL_GetRenderScale(r,&scaleX,&scaleY))throw std::runtime_error(SDL_GetError());customViewport=SDL_RenderViewportSet(r);clipped=SDL_RenderClipEnabled(r);
  if(!SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED)||!SDL_SetRenderViewport(r,nullptr)||!SDL_SetRenderClipRect(r,nullptr)||!SDL_SetRenderScale(r,1,1))throw std::runtime_error(SDL_GetError());
 }
 ~OpeningMoviePresentation(){if(enabled){SDL_SetRenderLogicalPresentation(renderer,width,height,mode);SDL_SetRenderViewport(renderer,customViewport?&viewport:nullptr);SDL_SetRenderClipRect(renderer,clipped?&clip:nullptr);SDL_SetRenderScale(renderer,scaleX,scaleY);}}
 bool draw(SDL_Texture* texture,int w,int h){if(!enabled)return SDL_RenderTexture(renderer,texture,nullptr,nullptr);int ow=0,oh=0;if(!SDL_GetCurrentRenderOutputSize(renderer,&ow,&oh)||ow<=0||oh<=0)return false;const auto source=openingMovieSource(w,h,ow,oh);return SDL_RenderTexture(renderer,texture,&source,nullptr);}
};
#if defined(_WIN32)
inline StartupResult playEnhancedMovie(SDL_Window*,SDL_Renderer* renderer,const std::filesystem::path& path,int volume,const std::function<bool(const SDL_Event&)>& displayEvent={},StartupGamepads* owner=nullptr,bool fillOpening=false,const std::function<void()>& backgroundTick={}){
 OpeningMoviePresentation presentation(renderer,fillOpening);
 EnhancedMovie movie(path);auto pcm=movie.audio(path);StartupGamepads local(!owner);auto& pads=owner?*owner:local;
 struct Playback {SDL_Texture* texture=nullptr;SDL_AudioStream* stream=nullptr;bool audio=false;~Playback(){if(stream)SDL_DestroyAudioStream(stream);if(audio)SDL_QuitSubSystem(SDL_INIT_AUDIO);if(texture)SDL_DestroyTexture(texture);}} playback;
 playback.texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STREAMING,int(movie.width),int(movie.height));if(!playback.texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureScaleMode(playback.texture,SDL_SCALEMODE_LINEAR);
 if(!movie.next())throw std::runtime_error("Enhanced movie has no video frames");
 if(SDL_InitSubSystem(SDL_INIT_AUDIO)){playback.audio=true;SDL_AudioSpec spec{SDL_AUDIO_S16LE,int(movie.audioChannels),int(movie.audioRate)};playback.stream=tankticsOpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);if(playback.stream&&(!SDL_SetAudioStreamGain(playback.stream,float(std::clamp(volume,0,100)*127/100)/127.0f)||!SDL_PutAudioStreamData(playback.stream,pcm.data(),int(pcm.size()))||!SDL_FlushAudioStream(playback.stream)||!SDL_ResumeAudioStreamDevice(playback.stream)))throw std::runtime_error(SDL_GetError());}
 const Uint64 started=SDL_GetTicksNS();bool pending=true,displayed=false;
 const auto duration=std::max<Uint64>(Uint64(movie.duration)*100,Uint64(pcm.size())*1000000000/(2*movie.audioChannels*movie.audioRate));
 while(SDL_GetTicksNS()-started<duration){SDL_Event event{};while(SDL_PollEvent(&event)){if(event.type==SDL_EVENT_GAMEPAD_ADDED||event.type==SDL_EVENT_GAMEPAD_REMOVED)pads.scan();if(displayEvent&&displayEvent(event))continue;if(event.type==SDL_EVENT_QUIT)return StartupResult::Quit;if(startupSkip(event))return StartupResult::Skipped;}
  const auto elapsed=SDL_GetTicksNS()-started;while(pending&&Uint64(std::max<LONGLONG>(0,movie.timestamp))*100<=elapsed){if(!SDL_UpdateTexture(playback.texture,nullptr,movie.pixels.data(),int(movie.width*4)))throw std::runtime_error(SDL_GetError());displayed=true;pending=movie.next();}
  SDL_SetRenderDrawColor(renderer,0,0,0,255);if(!SDL_RenderClear(renderer)||(displayed&&!presentation.draw(playback.texture,int(movie.width),int(movie.height)))||!tanktics::present60(renderer))throw std::runtime_error(SDL_GetError());if(backgroundTick)backgroundTick();SDL_Delay(4);
 }return StartupResult::Finished;
}
#else
inline StartupResult playEnhancedMovie(SDL_Window*,SDL_Renderer*,const std::filesystem::path& path,int volume,const std::function<bool(const SDL_Event&)>& eventHandler={},StartupGamepads* owner=nullptr,bool fill=false,const std::function<void()>& backgroundTick={}){
#ifdef __ANDROID__
 try {
  if(!std::filesystem::is_regular_file(path)){SDL_Log("Android movie unavailable: %s",path.filename().string().c_str());return StartupResult::Unavailable;}
  StartupGamepads local(!owner);auto& pads=owner?*owner:local;const int request=tankticsAndroidMovieBegin(path,volume,fill);
  struct Cleanup {int id;~Cleanup(){tankticsAndroidMovieEnd(id);}} cleanup{request};
  Uint64 loadingSince=SDL_GetTicks();
  for(;;){SDL_Event e{};while(tankticsPollEvent(&e)){if(e.type==SDL_EVENT_GAMEPAD_ADDED||e.type==SDL_EVENT_GAMEPAD_REMOVED)pads.scan();if(e.type==SDL_EVENT_DID_ENTER_FOREGROUND||e.type==SDL_EVENT_WILL_ENTER_BACKGROUND||e.type==SDL_EVENT_WINDOW_FOCUS_GAINED)loadingSince=SDL_GetTicks();if(eventHandler&&eventHandler(e))continue;if(e.type==SDL_EVENT_QUIT)return StartupResult::Quit;if(startupSkip(e))return StartupResult::Skipped;}
   const int state=tankticsAndroidMovieStatus(request);if(state==2)return StartupResult::Finished;if(state==3)return StartupResult::Skipped;if(state==5)return StartupResult::Quit;
   if(state<0){SDL_Log("Android movie failed: %s",tankticsAndroidMovieError(request).c_str());return StartupResult::Unavailable;}
   if(state!=0)loadingSince=SDL_GetTicks();else if(SDL_GetTicks()-loadingSince>30000){SDL_Log("Android movie preparation timed out: %s",path.filename().string().c_str());return StartupResult::Unavailable;}
   if(state!=4&&backgroundTick)backgroundTick();SDL_Delay(state==4?50:8);
  }
 }catch(const std::exception& error){SDL_Log("Android movie failed: %s",error.what());return StartupResult::Unavailable;}
#else
 return StartupResult::Unavailable;
#endif
}
#endif
inline StartupResult playMediaMovie(SDL_Window* window,SDL_Renderer* renderer,const std::filesystem::path& home,int id,int volume,const std::function<bool(const SDL_Event&)>& event={}){const auto path=enhancedMoviePath(home,id);if(!std::filesystem::is_regular_file(path)){std::cerr<<"Movie unavailable: "<<path.filename().string()<<'\n';return StartupResult::Finished;}return playEnhancedMovie(window,renderer,path,volume,event);}
inline StartupResult playStartup(SDL_Window* window,SDL_Renderer* renderer,const std::filesystem::path& home,int volume,const std::function<bool(const SDL_Event&)>& displayEvent={},const std::function<void()>& backgroundTick={}){StartupGamepads gamepads;for(int id:{7,6,1}){const auto result=playEnhancedMovie(window,renderer,enhancedMoviePath(home,id),volume,displayEvent,&gamepads,id==7,backgroundTick);if(result!=StartupResult::Finished&&result!=StartupResult::Unavailable)return result;}return StartupResult::Finished;}
