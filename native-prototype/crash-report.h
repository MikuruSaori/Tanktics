#pragma once
#include <SDL3/SDL.h>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <chrono>
#include <exception>
#include <functional>
#include <iomanip>
#include <deque>

// Diagnostic-only local outbox. The tracker imports completed reports; gameplay
// never waits for a server or sends data over the network.
struct GameplayCrashReport {
 std::filesystem::path directory;std::string level,snapshot;std::deque<std::string> inputs;
 explicit GameplayCrashReport(std::filesystem::path root,std::string scene):directory(std::move(root)/"crash-reports"),level(std::move(scene)){}
 void observe(const SDL_Event& event){std::ostringstream out;out<<SDL_GetTicks()<<" type="<<event.type;switch(event.type){case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:out<<" key="<<event.key.key<<" mods="<<event.key.mod;break;case SDL_EVENT_MOUSE_BUTTON_DOWN:case SDL_EVENT_MOUSE_BUTTON_UP:out<<" button="<<unsigned(event.button.button)<<" at="<<event.button.x<<","<<event.button.y;break;case SDL_EVENT_GAMEPAD_BUTTON_DOWN:case SDL_EVENT_GAMEPAD_BUTTON_UP:out<<" button="<<unsigned(event.gbutton.button);break;case SDL_EVENT_GAMEPAD_AXIS_MOTION:out<<" axis="<<unsigned(event.gaxis.axis)<<" value="<<event.gaxis.value;break;default:return;}if(inputs.size()==64)inputs.pop_front();inputs.push_back(out.str());}
 static std::string json(const std::string& value){std::ostringstream out;out<<'"';for(unsigned char c:value){switch(c){case '"':out<<"\\\"";break;case '\\':out<<"\\\\";break;case '\n':out<<"\\n";break;case '\r':out<<"\\r";break;case '\t':out<<"\\t";break;default:if(c<32)out<<"\\u00"<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(c)<<std::dec;else out<<char(c);}}out<<'"';return out.str();}
 std::string inputHistory()const{std::string result="\nRecent input events (oldest first):\n";for(const auto& event:inputs)result+=event+"\n";return result;}
 std::string save(const std::string& error)noexcept{try{
  namespace fs=std::filesystem;fs::create_directories(directory);const auto now=std::chrono::system_clock::now();const auto milliseconds=std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();const std::string id=std::to_string(milliseconds)+"-"+std::to_string(SDL_GetPerformanceCounter());const auto target=directory/(id+".json"),temp=directory/(id+".tmp");const auto exe=fs::path(SDL_GetBasePath())/"tanktics-world.exe";
  std::error_code ec;const auto size=fs::file_size(exe,ec);const auto stamp=fs::last_write_time(exe,ec).time_since_epoch().count();std::ofstream out(temp,std::ios::binary|std::ios::trunc);out<<"{\n\"schema\":1,\n\"id\":"<<json(id)<<",\n\"timestampMs\":"<<milliseconds<<",\n\"level\":"<<json(level)<<",\n\"error\":"<<json(error)<<",\n\"build\":"<<json(std::string(__DATE__)+" "+__TIME__)<<",\n\"executableBytes\":"<<(ec?0:size)<<",\n\"executableStamp\":"<<json(std::to_string(static_cast<long long>(stamp)))<<",\n\"diagnostics\":"<<json(snapshot+inputHistory())<<"\n}\n";out.close();if(!out)throw std::runtime_error("Crash report write failed");fs::rename(temp,target);return target.string();
 }catch(...){return {};}}
};
struct GameplayCrashSnapshot {
 GameplayCrashReport& report;std::function<std::string()> capture;int exceptions=std::uncaught_exceptions();
 ~GameplayCrashSnapshot()noexcept{if(std::uncaught_exceptions()>exceptions)try{report.snapshot=capture();}catch(...){report.snapshot+="\nDiagnostic snapshot incomplete.\n";}}
};
