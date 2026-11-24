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
   if(course==1&&id==64)check(mobile=="Then drop this radar on top of the other two parts to bring your creation to life.","Actual opening magnet-tip slot now displays radar construction before mobile movement instructions");
   if(course==1&&id==6)check(mobile=="Move your crane by dragging your finger anywhere in the play area.\nTo pick up an object, move your crane over it, then tap the Magnet button.","Following original radar slot displays approved movement then Magnet wording before build wait");
   if(course==1&&id==51)check(mobile.find("Place two fingers")!=std::string::npos&&mobile.find("Lift both fingers")!=std::string::npos&&mobile.find("at the crane")!=std::string::npos&&mobile.find("turn force attack")==std::string::npos,"Force-attack lesson teaches momentary preview/release at the crane without a toggle");
   if(course==3&&id==11)check(mobile.find("supply panel")!=std::string::npos,"Health/line lesson names the real Tab touch target");
  }
  check(at==bytes.size(),"All actual course messages were audited");
 }
 check(changed==11,"Eleven original messages receive mobile wording including approved opening reorder");
 TrainingNarration narration;const std::string magnet="Use the magnet to pick up objects, toggle the magnet on and off by clicking the right mouse button.";
 int sounds=0;narration.typing=[&](){++sounds;};narration.sync(64,1,magnet);narration.step();const auto shown=narration.shown;const auto life=narration.lifetime;
 narration.refreshControls(false,true);check(narration.text=="Then drop this radar on top of the other two parts to bring your creation to life."&&narration.shown==shown&&narration.lifetime==life&&sounds==1,"Touch hot-swap changes presentation only");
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
 std::cout<<checks<<" mobile instruction/font checks passed; eleven mobile messages, eight courses, max640-width lines="<<maxLines<<"\n";
 SDL_Quit();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
