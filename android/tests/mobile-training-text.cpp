#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
uint32_t le32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
#include "../../native-prototype/world-training-text.h"
#include "../../native-prototype/world-gameplay-hud.h"

int main(){try{
 if(!SDL_Init(0))throw std::runtime_error(SDL_GetError());
 int checks=0,changed=0,maxLines=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 const auto assets=std::filesystem::path(SDL_GetBasePath())/"world-assets";
 const auto read=[&](const std::filesystem::path& file){std::ifstream input(file,std::ios::binary);if(!input)throw std::runtime_error("Missing existing text test asset: "+file.string());return std::vector<uint8_t>((std::istreambuf_iterator<char>(input)),{});};
 const auto original=decodeTrainingFont(read(assets/"training1-font.bin")),font=original.enlarged();
 check(original.lineHeight==21&&font.lineHeight==24,"Mobile training grows from21to24 without changing original font");
 // Execute the same production opening edit against the complete original trigger cache.
 struct OpeningCommand{int opcode=0;bool inverted=false;std::vector<int> args;};
 struct OpeningRecord{int mode=1;std::vector<OpeningCommand> conditions,yes,no;};
 struct OpeningProgram{std::vector<OpeningRecord> records;std::vector<std::string> text;} opening;
 const auto triggerBytes=read(assets/"training1-triggers.bin");size_t triggerAt=16;
 const auto word=[&](){check(triggerAt+4<=triggerBytes.size(),"Opening cache read stays bounded");const int v=int32_t(le32(triggerBytes.data()+triggerAt));triggerAt+=4;return v;};
 for(int index=0;index<356;++index){OpeningRecord r;r.mode=word();for(auto* list:{&r.conditions,&r.yes,&r.no}){int count=word();for(int c=0;c<count;++c){OpeningCommand command;command.opcode=word();command.inverted=word()!=0;int n=word();while(n--)command.args.push_back(word());list->push_back(command);}}opening.records.push_back(r);}
 for(int index=0;index<66;++index){int n=word();check(n>=0&&triggerAt+size_t(n)<=triggerBytes.size(),"Opening original message remains bounded");opening.text.emplace_back(reinterpret_cast<const char*>(triggerBytes.data()+triggerAt),n);triggerAt+=n;}
 check(triggerAt==triggerBytes.size(),"Complete original opening cache consumed");const auto originalOpening=opening;
 mobileTraining1Opening(opening);
 check(opening.text[66].empty()&&opening.text[67]=="Move your crane by dragging your finger anywhere in the play area.","New movement message is separate and preserves original unresolved final message");
 for(int index=60;index<356;++index){const auto& a=originalOpening.records[index];const auto& b=opening.records[index];check(a.mode==b.mode,"Later lesson modes unchanged");for(auto pair:{std::make_pair(&a.conditions,&b.conditions),std::make_pair(&a.yes,&b.yes),std::make_pair(&a.no,&b.no)}){check(pair.first->size()==pair.second->size(),"Later lesson command counts unchanged");for(size_t c=0;c<pair.first->size();++c){const auto& x=pair.first->at(c);const auto& y=pair.second->at(c);check(x.opcode==y.opcode&&x.inverted==y.inverted&&x.args==y.args,"Later objectives, failures and lesson events unchanged");}}}
 for(int message:{6,64,67}){const auto value=trainingControlText(opening.text[message],false,true);check(value.find('\n')==std::string::npos,"Radar, movement and Magnet are separate dialogue screens");for(int width:{640,854,1040}){const auto lines=font.layout(value,width,480,170);check(!lines.empty()&&lines.back().y+font.lineHeight<=250,"Every separate opening screen fits enlarged mobile font");}}
 std::ofstream openingJson(std::filesystem::path(SDL_GetBasePath())/"mobile-training-opening-program.json");openingJson<<"{\"records\":[";
 for(size_t index=0;index<opening.records.size();++index){if(index)openingJson<<',';const auto& r=opening.records[index];openingJson<<"{\"mode\":"<<r.mode;int branch=0;for(const auto* list:{&r.conditions,&r.yes,&r.no}){openingJson<<",\""<<(branch==0?"conditions":branch==1?"yes":"no")<<"\":[";++branch;for(size_t c=0;c<list->size();++c){if(c)openingJson<<',';const auto& command=list->at(c);openingJson<<"{\"opcode\":"<<command.opcode<<",\"inverted\":"<<(command.inverted?"true":"false")<<",\"args\":[";for(size_t a=0;a<command.args.size();++a){if(a)openingJson<<',';openingJson<<"{\"value\":"<<command.args[a]<<'}';}openingJson<<"]}";}openingJson<<']';}openingJson<<'}';}openingJson<<"]}";openingJson.close();
 for(int course=1;course<=8;course++){
  const auto bytes=read(assets/("training"+std::to_string(course)+"-mission-text.bin"));check(bytes.size()>=20&&!std::memcmp(bytes.data(),"TNMT",4),"Actual original training text cache");size_t at=20;
  for(uint32_t id=0;id<le32(bytes.data()+12);id++){
   check(at+4<=bytes.size(),"Text length stays in original cache");const auto length=le32(bytes.data()+at);at+=4;check(at+length<=bytes.size(),"Original message span stays bounded");
   const std::string text(reinterpret_cast<const char*>(bytes.data()+at),length);at+=length;
   const auto mobile=trainingControlText(text,false,true);changed+=mobile!=text;
   check(trainingControlText(text,false)==text,"Keyboard original wording remains exact");
   check(mobile.find("mouse")==std::string::npos&&mobile.find("click")==std::string::npos&&mobile.find(" key")==std::string::npos,"All eight mobile training courses omit desktop mouse/key commands");
   for(int width:{640,854,1040}){
    const auto lines=font.layout(mobile,width,480,170);if(width==640)maxLines=std::max(maxLines,int(lines.size()));
    for(const auto& line:lines)check(line.x==170&&line.width<=width-180,"Enlarged instructions wrap inside actual sidebar aperture");
    if(mobile!=text)check(lines.empty()||lines.back().y+font.lineHeight<=250,"Every rewritten touch instruction fits the original message region");
   }
   if(course==1&&id==9)check(mobile=="Move your crane above your tank, then tap the play area to select it.","Mobile tank selection no longer repeats the earlier dragging instruction");
   if(course==1&&id==64)check(mobile=="To pick up an object, move your crane over it, then tap the Magnet button.","Magnet instruction is one separate message with approved wording");
   if(course==1&&id==6)check(mobile==text,"Radar sentence keeps its actual message identity");
   if(course==1&&id==51)check(mobile.find("Place two fingers")!=std::string::npos&&mobile.find("Lift both fingers")!=std::string::npos&&mobile.find("at the crane")!=std::string::npos&&mobile.find("turn force attack")==std::string::npos,"Force-attack lesson teaches momentary preview/release at the crane without a toggle");
   if(course==3&&id==11)check(mobile.find("supply panel")!=std::string::npos,"Health/line lesson names the real Tab touch target");
  }
  check(at==bytes.size(),"All actual course messages were audited");
 }
 check(changed==10,"Ten original control messages receive touch wording; order is owned by mission events");
 TrainingNarration narration;const std::string magnet="Use the magnet to pick up objects, toggle the magnet on and off by clicking the right mouse button.";
 int sounds=0;narration.typing=[&](){++sounds;};narration.sync(64,1,magnet);narration.step();const auto shown=narration.shown;const auto life=narration.lifetime;
 narration.refreshControls(false,true);check(narration.text.find("Magnet button")!=std::string::npos&&narration.shown==shown&&narration.lifetime==life&&sounds==1,"Touch hot-swap changes presentation only");
 narration.refreshControls(true,false);check(narration.text.find("Square")!=std::string::npos&&narration.shown==shown,"Physical controller restores its actual button wording");
 narration.refreshControls(false,false);check(narration.text==magnet&&narration.shown==shown,"Physical keyboard/mouse restores unchanged original wording");
 narration.refreshControls(false,true);narration.finish();check(narration.visible()==narration.text.size(),"Longer mobile wording completes on original reveal clock");
 for(int i=0;i<201;i++)narration.step();narration.refreshControls(false,false);check(narration.text.empty(),"Input switch cannot resurrect expired dialogue");
 const auto hudOriginal=decodeGameplayHud(read(assets/"gameplay-hud-font.bin")),hud=hudOriginal.enlarged();
 const auto verifyScale=[&](const auto& before,const auto& after,const auto& source,const auto& scaled){for(size_t i=0;i<before.size();i++){
  const auto& a=before[i];const auto& b=after[i];check(b.width==(a.width*8+3)/7&&b.height==(a.height*8+3)/7,"Mission text and readouts retain their existing eight-sevenths enlarged dimensions");
  for(int y=0;y<b.height;y++)for(int x=0;x<b.width;x++)check(scaled[b.offset+size_t(y)*b.width+x]==source[a.offset+size_t(y*a.height/b.height)*a.width+x*a.width/b.width],"Nearest-neighbour indexed scaling retains exact ink and transparent zero");
 }};
 verifyScale(original.glyphs,font.glyphs,original.pixels,font.pixels);verifyScale(original.cursorGlyphs,font.cursorGlyphs,original.cursorPixels,font.cursorPixels);verifyScale(hudOriginal.glyphs,hud.glyphs,hudOriginal.pixels,hud.pixels);
 std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i)*0x010101u;
 constexpr int width=1040,height=480,pitch=1045;constexpr uint32_t sentinel=0x12345678u;std::vector<uint32_t> pixels(size_t(pitch)*height,sentinel);
 hud.draw(12345,12345678,palette,pixels.data(),pitch*4,width,height,true);hud.text("TANK (YOURS)",180,410,palette,pixels.data(),pitch*4,width,height);
 for(int y=0;y<height;y++)for(int x=width;x<pitch;x++)check(pixels[size_t(y)*pitch+x]==sentinel,"Enlarged readouts preserve actual padded row boundaries");
 for(const auto& glyph:hud.glyphs)check(440+glyph.height<=472&&410+glyph.height<=440,"Timer/score fit frame and object name clears the timer row");
 const auto terrain=read(assets/"training1.bin");check(terrain.size()>=792,"Actual training world palette is available");const size_t paletteAt=terrain[4]==2?24:16;
 for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(terrain[paletteAt+i*3])<<16|uint32_t(terrain[paletteAt+i*3+1])<<8|terrain[paletteAt+i*3+2];
 std::fill(pixels.begin(),pixels.end(),0xff044165u);font.draw(trainingControlText(magnet,false,true),palette,pixels.data(),pitch*4,width,height,std::string::npos,170);hud.draw(12345,12345678,palette,pixels.data(),pitch*4,width,height,true);hud.text("TANK (YOURS)",180,410,palette,pixels.data(),pitch*4,width,height);
 auto* image=SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_ARGB8888,pixels.data(),pitch*4);check(image&&SDL_SaveBMP(image,(std::filesystem::path(SDL_GetBasePath())/"mobile-training-readability.bmp").string().c_str()),"Actual enlarged indexed training/HUD rendering captured for visual check");SDL_DestroySurface(image);
 std::cout<<checks<<" mobile instruction/font checks passed; ten mobile messages, eight courses, max640-width lines="<<maxLines<<"\n";
 SDL_Quit();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
