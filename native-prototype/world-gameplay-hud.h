#pragma once
#include "mission-results.h"
// Original font4, mission-clock/20 HH:MM:SS and score. No wall-clock timer.
struct NativeMissionScore {
 uint32_t value=0;
 static uint16_t award(int nativeClass,uint8_t multiplier){const uint32_t unit=nativeClass==0?500:nativeClass==2||nativeClass==9||nativeClass==11?100:nativeClass==13?1000:0;return uint16_t(unit*multiplier);}
 void add(int nativeClass,uint8_t multiplier){value+=award(nativeClass,multiplier);}
 void attachedDeath(int owner,int local,uint8_t rank){if(owner>=0&&owner!=local)add(0,uint8_t(rank+1));}
};
struct GameplayHud {
 struct Glyph {int width=0,height=0;uint32_t offset=0;};
 std::array<Glyph,256> glyphs{};std::vector<uint8_t> pixels;
 uint16_t textWidth(const std::string& label)const{uint16_t width=0;for(unsigned char c:label)width=uint16_t(width+glyphs[c].width);return width;}
 static std::string clockText(uint32_t ticks){const uint32_t seconds=ticks/20;auto two=[](uint32_t n){return (n<10?std::string("0"):std::string{})+std::to_string(n);};return two(seconds/3600)+":"+two(seconds/60%60)+":"+two(seconds%60);}
 void text(const std::string& label,int left,int top,const std::vector<uint32_t>& palette,void* target,int pitch,int width,int height,std::vector<uint8_t>* uiCoverage=nullptr)const{
  if(uiCoverage&&uiCoverage->size()!=size_t(width)*height)throw std::runtime_error("Invalid text UI coverage surface");
  if(palette.size()!=256||!target||width<1||height<1||pitch<width*4)throw std::runtime_error("Invalid HUD render target");
  for(unsigned char c:label){const auto& g=glyphs[c];for(int y=0;y<g.height;y++){const int dy=top+y;if(dy<0||dy>=height)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(dy)*pitch);for(int x=0;x<g.width;x++){const int dx=left+x;const auto index=pixels[g.offset+size_t(y)*g.width+x];if(index&&dx>=0&&dx<width){row[dx]=palette[index];if(uiCoverage)(*uiCoverage)[size_t(dy)*width+dx]=2;}}}left+=g.width;}
 }
 //Requested modernization: preserve the12-pixel inset from the world aperture.
 static int left(bool sidebarVisible){return sidebarVisible?180:20;}
#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
 void mouseConnectionPrompt(const char* player,int left,const std::vector<uint32_t>& palette,void* target,int pitch,int right,int height)const{
  if(!*player)return;
  text(player,left,350,palette,target,pitch,right,height);
  text("CLICK MOUSE",left,376,palette,target,pitch,right,height);
 }
#endif
 void draw(uint32_t ticks,uint32_t score,const std::vector<uint32_t>& palette,void* target,int pitch,int width,int height,bool sidebarVisible=true)const{const int x=left(sidebarVisible);text(clockText(ticks),x,440,palette,target,pitch,width,height);text(std::to_string(score),x+220,440,palette,target,pitch,width,height);}
};
GameplayHud decodeGameplayHud(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=63979||std::memcmp(bytes.data(),"TNGH",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=256||le32(bytes.data()+12)!=24||le32(bytes.data()+16)!=61911)throw std::runtime_error("Invalid original HUD font cache");GameplayHud out;out.pixels.assign(bytes.begin()+2068,bytes.end());for(size_t i=0;i<256;i++){const auto* p=bytes.data()+20+i*8;const int w=int(p[0])|(int(p[1])<<8),h=int(p[2])|(int(p[3])<<8);const uint32_t at=le32(p+4);if(w<1||w>23||h<1||h>24||at>out.pixels.size()||size_t(w)*h>out.pixels.size()-at)throw std::runtime_error("Invalid original HUD glyph bounds");out.glyphs[i]={w,h,at};}return out;
}
GameplayHud loadGameplayHud(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/gameplay-hud-font.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original HUD font; prepare-training-font.cjs");return decodeGameplayHud(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
//427350/427270: original indexed sheets, nine cropped frames per style.
struct NativeScoreSprites {
 struct Style {int width=0,height=0;uint32_t offset=0;};
 std::array<Style,3> styles{};std::vector<uint8_t> pixels;
 static NativeScoreSprites decode(const std::vector<uint8_t>& bytes){
  if(bytes.size()!=129064||std::memcmp(bytes.data(),"TNSP",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=3||le32(bytes.data()+12)!=9)throw std::runtime_error("Invalid original score sprite cache");
  NativeScoreSprites out;size_t at=40;for(int style=0;style<3;style++){const auto* p=bytes.data()+16+style*8;const int side=(style+1)*32,w=int(p[0])+(int(p[1])<<8),h=int(p[2])+(int(p[3])<<8);if(w!=side||h!=side||le32(p+4)!=at)throw std::runtime_error("Mixed original score sprite bounds");out.styles[style]={w,h,uint32_t(at-40)};at+=size_t(w)*h*9;}if(at!=bytes.size())throw std::runtime_error("Invalid original score sprite payload");out.pixels.assign(bytes.begin()+40,bytes.end());return out;
 }
};
const NativeScoreSprites& sharedNativeScoreSprites(){static const auto sprites=[](){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/gameplay-score-sprites.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original score sprites; prepare-training-font.cjs");return NativeScoreSprites::decode(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}();return sprites;}
//427e00/427ee0/427f10: ascending99-slot pool. These are not world actors.
struct NativeScoreAwards {
 struct Slot {bool active=false;uint8_t style=0,frame=0,delay=0;int32_t x=0,z=0;std::string label;};
 std::array<Slot,99> slots{};
 static int styleForClass(int nativeClass){return nativeClass==0||nativeClass==13?2:nativeClass==2?1:nativeClass==9||nativeClass==11?0:-1;}
 bool create(int nativeClass,uint16_t amount,const std::array<int32_t,3>& position){const int style=styleForClass(nativeClass);if(style<0)return false;for(auto& slot:slots)if(!slot.active){slot={true,uint8_t(style),0,0,position[0],position[2],std::to_string(amount)};return true;}return false;}
 void step(){for(auto& slot:slots)if(slot.active){if(slot.delay)--slot.delay;else if(slot.frame+1<9)++slot.frame;else slot.active=false;}}
 size_t active()const{return size_t(std::count_if(slots.begin(),slots.end(),[](const auto& slot){return slot.active;}));}
 using Project=std::function<bool(int,int,std::array<int,2>&)>;
 void draw(const NativeScoreSprites& sprites,const GameplayHud& font,const Project& project,bool sidebar,const std::vector<uint32_t>& palette,void* target,int pitch,int width,int height,std::vector<uint8_t>* uiCoverage=nullptr)const{
  if(uiCoverage&&uiCoverage->size()!=size_t(width)*height)throw std::runtime_error("Invalid score UI coverage surface");
  if(!project||palette.size()!=256||!target||width<1||height<1||pitch<width*4)throw std::runtime_error("Invalid score award render owner");
  for(const auto& slot:slots)if(slot.active){std::array<int,2> point;if(!project(slot.x/65536,slot.z/65536,point))continue;const auto& style=sprites.styles.at(slot.style);const int left=point[0],top=point[1];if(left<(sidebar?160:8)||top<8||left+style.width>=width-1||top+style.height>=height-1)continue;const size_t at=style.offset+size_t(slot.frame)*style.width*style.height;
   for(int y=0;y<style.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(top+y)*pitch);for(int x=0;x<style.width;x++){const auto index=sprites.pixels.at(at+size_t(y)*style.width+x);if(index){row[left+x]=palette[index];if(uiCoverage)(*uiCoverage)[size_t(top+y)*width+left+x]=2;}}}
   font.text(slot.label,left+style.width/2-int(font.textWidth(slot.label)/2),top+style.height/2,palette,target,pitch,width,height,uiCoverage);
  }
 }
};
void nativeScoreAwardTests(const GameplayHud& font,const std::vector<uint32_t>& palette){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const auto& art=sharedNativeScoreSprites();NativeScoreAwards awards;
 check(awards.create(0,1500,{98304,999,-98304})&&awards.slots[0].style==2&&awards.slots[0].label=="1500"&&awards.slots[0].x==98304&&awards.slots[0].z==-98304,"Original component score stores actual XZ, ignores Y and selects large style");
 check(awards.create(2,100,{})&&awards.slots[1].style==1&&awards.create(9,100,{})&&awards.slots[2].style==0&&awards.create(11,100,{})&&awards.slots[3].style==0&&awards.create(13,1000,{})&&awards.slots[4].style==2&&!awards.create(12,0,{}),"Original score class dispatch selects large, medium and small artwork without unsupported births");
 for(int frame=1;frame<9;frame++){awards.step();check(awards.active()==5&&awards.slots[0].frame==frame,"Original live visit advances each score exactly once through frames1..8");}awards.step();check(awards.active()==0,"Ninth original score visit releases all completed images");
 for(int i=0;i<99;i++)check(awards.create(9,uint16_t(i),{}),"Original ascending score pool accepts99 simultaneous awards");check(!awards.create(9,999,{}),"Full score pool silently refuses an extra visual");awards.slots[7].active=false;check(awards.create(13,65535,{1,2,3})&&awards.slots[7].label=="65535"&&awards.slots[7].frame==0&&awards.slots[7].delay==0,"Reused original lowest free slot resets label, frame and delay");
 awards={};awards.create(0,500,{98304,12345,-98304});awards.step();constexpr uint32_t sentinel=0x12345678;
 for(int width:{640,768,854}){const int pitch=(width+5)*4,height=480,left=width-130,top=120;std::vector<uint32_t> image(size_t(width+5)*height,sentinel);bool coordinates=false;const NativeScoreAwards::Project project=[&](int x,int z,std::array<int,2>& point){coordinates=x==1&&z==-1;point={left,top};return true;};awards.draw(art,font,project,true,palette,image.data(),pitch,width,height);check(coordinates,"Score terrain lookup truncates signed fixed XZ toward zero");const auto& style=art.styles[2];const auto at=style.offset+size_t(awards.slots[0].frame)*style.width*style.height;int ink=0;for(int y=0;y<style.height/2;y++)for(int x=0;x<style.width;x++){const auto color=art.pixels[at+size_t(y)*style.width+x];check(image[size_t(top+y)*(width+5)+left+x]==(color?palette[color]:sentinel),"Original score sprite preserves archive indexed pixels and transparent zero before text");ink+=color!=0;}check(ink>0,"Original score burst has visible pixels, including past the old640 boundary");const auto painted=image;awards.draw(art,font,project,true,palette,image.data(),pitch,width,height);check(image==painted&&awards.slots[0].frame==1,"Repeated display painting cannot advance or accumulate score frames");check(image[size_t(top)*(width+5)+width]==sentinel&&image[size_t(top-1)*(width+5)+left]==sentinel,"Score rendering respects padded pitch and neighboring scene pixels");
  std::fill(image.begin(),image.end(),sentinel);awards.draw(art,font,[&](int,int,std::array<int,2>& point){point={width-97,top};return true;},true,palette,image.data(),pitch,width,height);check(std::all_of(image.begin(),image.end(),[&](uint32_t p){return p==sentinel;}),"Original whole-score right bound rejects equality at view endpoint");
 }
 std::cout<<checks<<" original score artwork, pool, clock, transparency and widescreen checks passed\n";
}
void gameplayHudTests(const GameplayHud& hud,const std::vector<uint32_t>& palette){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};for(const auto& item:std::vector<std::pair<uint32_t,std::string>>{{0,"00:00:00"},{19,"00:00:00"},{20,"00:00:01"},{1199,"00:00:59"},{1200,"00:01:00"},{71999,"00:59:59"},{72000,"01:00:00"}})check(GameplayHud::clockText(item.first)==item.second,"HUD uses recovered twenty-visit mission time and hour/minute rollover");
 NativeMissionScore score;score.attachedDeath(0,0,5);score.attachedDeath(-1,0,5);check(score.value==0,"Friendly and unowned attached deaths do not award score");score.attachedDeath(1,0,5);check(score.value==3000,"Enemy attached component awards500 times victim rank plus one");check(NativeMissionScore::award(13,255)==uint16_t(255000)&&NativeMissionScore::award(9,1)==100&&NativeMissionScore::award(12,1)==0,"Native class awards retain low16 result and reject unsupported classes");score.value=0xffffffffu;score.add(9,1);check(score.value==99,"Original score accumulates with32-bit wrap");
 for(int width:{640,768}){const uint32_t sentinel=0x12345678;std::vector<uint32_t> image(size_t(width)*480,sentinel);hud.draw(1200,0,palette,image.data(),width*4,width,480);const auto& g=hud.glyphs['0'];int ink=0;for(int y=0;y<g.height;y++)for(int x=0;x<g.width;x++){const int index=hud.pixels[g.offset+y*g.width+x];check(image[(440+y)*width+400+x]==(index?palette[index]:sentinel),"Score zero retains original font4 indexed colors, shape and transparent pixels");ink+=index!=0;}check(ink>0,"Original score glyph has visible artwork");check(image[439*width+400]==sentinel&&image[464*width+400]==sentinel&&image[440*width+399]==sentinel&&image[440*width+width-1]==sentinel,"HUD preserves neighboring scene and widescreen margins");}
 std::cout<<checks<<" original HUD clock, score arithmetic and font4 pixel checks passed\n";
}
