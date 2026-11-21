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
#include <unordered_set>
#include <array>

// Keep the original error text/fingerprint; attach the precise failed check
// separately, including column for compact source lines with several SDL calls.
struct GameplayNativeCheckError:std::runtime_error {
 std::string site;
 GameplayNativeCheckError(const char* text,const char* file,int line,int column,const char* function):std::runtime_error(text),site(std::string(file)+":"+std::to_string(line)+":"+std::to_string(column)+" "+function){}
};
inline void gameplayRequire(bool ok,const char* text,const char* file=__builtin_FILE(),int line=__builtin_LINE(),int column=__builtin_COLUMN(),const char* function=__builtin_FUNCTION()){
 if(!ok)throw GameplayNativeCheckError(text,file,line,column,function);
}
inline std::string gameplayNativeCheckSite()noexcept{try{if(const auto error=std::current_exception())std::rethrow_exception(error);}catch(const GameplayNativeCheckError& error){try{return error.site;}catch(...){}}catch(...){}return {};}

// Diagnostic-only local outbox. The tracker imports completed reports; gameplay
// never waits for a server or sends data over the network.
struct GameplayCrashReport {
 inline static std::filesystem::path executable;
 std::filesystem::path directory;std::string level,snapshot;std::deque<std::string> inputs,breadcrumbs;
 explicit GameplayCrashReport(std::filesystem::path root,std::string scene):directory(std::move(root)/"crash-reports"),level(std::move(scene)){}
 void observe(const SDL_Event& event){std::ostringstream out;out<<SDL_GetTicks()<<" type="<<event.type;switch(event.type){case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:out<<" key="<<event.key.key<<" mods="<<event.key.mod;break;case SDL_EVENT_MOUSE_BUTTON_DOWN:case SDL_EVENT_MOUSE_BUTTON_UP:out<<" button="<<unsigned(event.button.button)<<" at="<<event.button.x<<","<<event.button.y;break;case SDL_EVENT_GAMEPAD_BUTTON_DOWN:case SDL_EVENT_GAMEPAD_BUTTON_UP:out<<" button="<<unsigned(event.gbutton.button);break;case SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN:case SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION:case SDL_EVENT_GAMEPAD_TOUCHPAD_UP:out<<" touchpad="<<event.gtouchpad.touchpad<<" finger="<<event.gtouchpad.finger<<" at="<<event.gtouchpad.x<<","<<event.gtouchpad.y;break;case SDL_EVENT_GAMEPAD_AXIS_MOTION:out<<" axis="<<unsigned(event.gaxis.axis)<<" value="<<event.gaxis.value;break;default:return;}if(inputs.size()==64)inputs.pop_front();inputs.push_back(out.str());}
 static std::string json(const std::string& value){std::ostringstream out;out<<'"';for(unsigned char c:value){switch(c){case '"':out<<"\\\"";break;case '\\':out<<"\\\\";break;case '\n':out<<"\\n";break;case '\r':out<<"\\r";break;case '\t':out<<"\\t";break;default:if(c<32)out<<"\\u00"<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(c)<<std::dec;else out<<char(c);}}out<<'"';return out.str();}
 std::string inputHistory()const{std::string result="\nRecent play history (oldest first):\n";for(const auto& event:breadcrumbs)result+=event+"\n";result+="\nRecent input events (oldest first):\n";for(const auto& event:inputs)result+=event+"\n";return result;}
 std::string save(const std::string& error,bool cosmetic=false)noexcept{try{
  namespace fs=std::filesystem;fs::create_directories(directory);const auto now=std::chrono::system_clock::now();const auto milliseconds=std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();const std::string id=std::to_string(milliseconds)+"-"+std::to_string(SDL_GetPerformanceCounter());const auto target=directory/(id+".json"),temp=directory/(id+".tmp");const auto exe=executable.empty()?fs::path(SDL_GetBasePath())/"tanktics-world.exe":executable;
  const auto checkSite=gameplayNativeCheckSite();std::error_code ec;const auto size=fs::file_size(exe,ec);const auto stamp=fs::last_write_time(exe,ec).time_since_epoch().count();std::ofstream out(temp,std::ios::binary|std::ios::trunc);out<<"{\n\"schema\":1,\n\"recoveredCosmetic\":"<<(cosmetic?"true":"false")<<",\n\"id\":"<<json(id)<<",\n\"timestampMs\":"<<milliseconds<<",\n\"level\":"<<json(level)<<",\n\"error\":"<<json(error)<<",\n\"nativeCheckSite\":"<<json(checkSite)<<",\n\"build\":"<<json(std::string(__DATE__)+" "+__TIME__)<<",\n\"executableBytes\":"<<(ec?0:size)<<",\n\"executableStamp\":"<<json(std::to_string(static_cast<long long>(stamp)))<<",\n\"diagnostics\":"<<json(std::string("Runtime executable: ")+exe.string()+"\n"+snapshot+inputHistory()+(checkSite.empty()?"":"\nNative check site: "+checkSite+"\n"))<<"\n}\n";out.close();if(!out)throw std::runtime_error("Crash report write failed");fs::rename(temp,target);return target.string();
 }catch(...){return {};}}
};
struct GameplayCrashSnapshot {
 GameplayCrashReport& report;std::function<std::string()> capture;int exceptions=std::uncaught_exceptions();
 ~GameplayCrashSnapshot()noexcept{if(std::uncaught_exceptions()>exceptions)try{report.snapshot=capture();}catch(...){report.snapshot+="\nDiagnostic snapshot incomplete.\n";}}
};

// Only explicit presentation-only leaf guards may call this; never catch a
// simulation exception here. Normal regression fixtures remain strict.
struct GameplayCosmeticReports {
 GameplayCrashReport& report;std::function<std::string()> capture;std::unordered_set<std::string> omitted;GameplayCosmeticReports* previous=nullptr;bool enabled=false;
 inline static thread_local GameplayCosmeticReports* current=nullptr;
 explicit GameplayCosmeticReports(GameplayCrashReport& r,bool enable=true):report(r),previous(current),enabled(enable){if(enabled)current=this;}
 ~GameplayCosmeticReports(){if(enabled)current=previous;}
 GameplayCosmeticReports(const GameplayCosmeticReports&)=delete;
};
inline bool gameplayCosmeticMuted(const std::string& key){const auto* scope=GameplayCosmeticReports::current;return scope&&scope->omitted.count(key);}
inline bool gameplayCosmeticOmission(const std::string& key,const std::string& detail)noexcept{
 auto* scope=GameplayCosmeticReports::current;if(!scope)return false;
 try{if(scope->omitted.count(key)||scope->omitted.size()>=64)return true;scope->omitted.insert(key);const auto previous=scope->report.snapshot;try{if(scope->capture)scope->report.snapshot=scope->capture();}catch(...){scope->report.snapshot="Cosmetic diagnostic snapshot incomplete.";}const auto file=scope->report.save(detail,true);scope->report.snapshot=previous;SDL_Log("Recovered cosmetic omission; game continued: %s; report=%s",detail.c_str(),file.c_str());}catch(...){/* Reporting cannot turn a safe cosmetic omission into a gameplay failure. */}return true;
}

// Bounded, local proactive evidence. Eight session files, at most128 compact
// state/command breadcrumbs each; disk writes no more than once per10 seconds.
struct GameplayPlayHistory {
 GameplayCrashReport& report;std::filesystem::path file;bool enabled=false,finished=false;Uint64 sampled=0,written=0;std::array<int,6> previous{{-999,-999,-999,-999,-999,-999}};std::string previousStatus;long long started=0;
 explicit GameplayPlayHistory(GameplayCrashReport& r,bool enable):report(r){if(!enable)return;try{namespace fs=std::filesystem;const auto folder=report.directory.parent_path()/"play-logs";fs::create_directories(folder);fs::file_time_type oldest=fs::file_time_type::max();for(int slot=0;slot<8;slot++){const auto candidate=folder/("session-"+std::to_string(slot)+".json");if(!fs::exists(candidate)){file=candidate;break;}const auto stamp=fs::last_write_time(candidate);if(stamp<oldest){oldest=stamp;file=candidate;}}started=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();enabled=true;flush("starting");}catch(...){enabled=false;}}
 void flush(const std::string& outcome)noexcept{if(!enabled)return;try{std::ofstream out(file,std::ios::binary|std::ios::trunc);out<<"{\n\"schema\":1,\n\"level\":"<<GameplayCrashReport::json(report.level)<<",\n\"startedMs\":"<<started<<",\n\"build\":"<<GameplayCrashReport::json(std::string(__DATE__)+" "+__TIME__)<<",\n\"outcome\":"<<GameplayCrashReport::json(outcome)<<",\n\"diagnostics\":"<<GameplayCrashReport::json(report.inputHistory())<<"\n}\n";written=SDL_GetTicks();}catch(...){}}
 void sample(const std::array<int,6>& state,int actors,int frame,double x,double z,const std::string& status)noexcept{if(!enabled)return;try{const auto now=SDL_GetTicks();if(state==previous&&status==previousStatus&&now-sampled<1000)return;previous=state;previousStatus=status;sampled=now;std::ostringstream text;text<<now<<" frame="<<frame<<" selected="<<state[0]<<" held="<<state[1]<<" message="<<state[2]<<" control="<<state[3]<<" winner="<<state[4]<<" paused="<<state[5]<<" actors="<<actors<<" pointer="<<std::fixed<<std::setprecision(2)<<x<<","<<z<<" command="<<status.substr(0,160);if(report.breadcrumbs.size()==128)report.breadcrumbs.pop_front();report.breadcrumbs.push_back(text.str());if(now-written>=10000)flush("playing");}catch(...){}}
 void note(const std::string& detail)noexcept{if(!enabled)return;try{if(report.breadcrumbs.size()==128)report.breadcrumbs.pop_front();report.breadcrumbs.push_back(std::to_string(SDL_GetTicks())+" "+detail.substr(0,480));}catch(...){}}
 void finish(const std::string& outcome)noexcept{if(!finished){finished=true;flush(outcome);}}
 ~GameplayPlayHistory(){finish("interrupted");}
};
