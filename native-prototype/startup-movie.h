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
enum class StartupResult {Finished,Skipped,Quit};
inline StartupResult playStartupMovie(SDL_Window*,SDL_Renderer* renderer,const std::filesystem::path& path,int volume,const std::function<bool(const SDL_Event&)>& displayEvent={},StartupGamepads* owner=nullptr){
 StartupMovie movie;if(!movie.open(path)){std::cerr<<"Startup clip unavailable: "<<path.filename().string()<<'\n';return StartupResult::Finished;}
 StartupGamepads localGamepads(!owner);auto& gamepads=owner?*owner:localGamepads;
 struct Playback {SDL_Texture* texture=nullptr;SDL_AudioStream* stream=nullptr;bool audio=false;~Playback(){if(stream)SDL_DestroyAudioStream(stream);if(audio)SDL_QuitSubSystem(SDL_INIT_AUDIO);if(texture)SDL_DestroyTexture(texture);}} playback;
 playback.texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB24,SDL_TEXTUREACCESS_STREAMING,int(movie.width),int(movie.height));if(!playback.texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureScaleMode(playback.texture,SDL_SCALEMODE_NEAREST);
 auto pcm=movie.audio();if(SDL_InitSubSystem(SDL_INIT_AUDIO)){playback.audio=true;SDL_AudioSpec spec{SDL_AUDIO_S16LE,2,22050};playback.stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);if(playback.stream){if(!SDL_SetAudioStreamGain(playback.stream,float(std::clamp(volume,0,100)*127/100)/127.0f)||!SDL_PutAudioStreamData(playback.stream,pcm.data(),int(pcm.size()))||!SDL_FlushAudioStream(playback.stream)||!SDL_ResumeAudioStreamDevice(playback.stream))throw std::runtime_error(SDL_GetError());}}
 const auto started=SDL_GetTicks();uint32_t previous=UINT32_MAX;std::vector<uint8_t> pixels;while(SDL_GetTicks()-started<movie.duration()){SDL_Event event{};while(SDL_PollEvent(&event)){if(event.type==SDL_EVENT_GAMEPAD_ADDED||event.type==SDL_EVENT_GAMEPAD_REMOVED)gamepads.scan();if(displayEvent&&displayEvent(event))continue;if(event.type==SDL_EVENT_QUIT)return StartupResult::Quit;if(startupSkip(event))return StartupResult::Skipped;}const auto frame=movie.frameAt(SDL_GetTicks()-started);if(frame!=previous){movie.read(frame,pixels);if(!SDL_UpdateTexture(playback.texture,nullptr,pixels.data(),int(movie.width*3)))throw std::runtime_error(SDL_GetError());previous=frame;}SDL_SetRenderDrawColor(renderer,0,0,0,255);if(!SDL_RenderClear(renderer)||!SDL_RenderTexture(renderer,playback.texture,nullptr,nullptr)||!SDL_RenderPresent(renderer))throw std::runtime_error(SDL_GetError());SDL_Delay(4);}return StartupResult::Finished;
}
inline StartupResult playStartup(SDL_Window* window,SDL_Renderer* renderer,const std::filesystem::path& home,int volume,const std::function<bool(const SDL_Event&)>& displayEvent={}){StartupGamepads gamepads;for(const char* clip:{"inter","dmaman","intro"}){const auto result=playStartupMovie(window,renderer,home/"bin/world-assets/startup"/(std::string(clip)+".bin"),volume,displayEvent,&gamepads);if(result!=StartupResult::Finished)return result;}return StartupResult::Finished;}
