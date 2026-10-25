#pragma once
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
 static std::string clockText(uint32_t ticks){const uint32_t seconds=ticks/20;auto two=[](uint32_t n){return (n<10?std::string("0"):std::string{})+std::to_string(n);};return two(seconds/3600)+":"+two(seconds/60%60)+":"+two(seconds%60);}
 void text(const std::string& label,int left,int top,const std::vector<uint32_t>& palette,void* target,int pitch,int width,int height)const{
  if(palette.size()!=256||!target||width<1||height<1||pitch<width*4)throw std::runtime_error("Invalid HUD render target");
  for(unsigned char c:label){const auto& g=glyphs[c];for(int y=0;y<g.height;y++){const int dy=top+y;if(dy<0||dy>=height)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(dy)*pitch);for(int x=0;x<g.width;x++){const int dx=left+x;const auto index=pixels[g.offset+size_t(y)*g.width+x];if(index&&dx>=0&&dx<width)row[dx]=palette[index];}}left+=g.width;}
 }
 void draw(uint32_t ticks,uint32_t score,const std::vector<uint32_t>& palette,void* target,int pitch,int width,int height)const{text(clockText(ticks),180,440,palette,target,pitch,width,height);text(std::to_string(score),400,440,palette,target,pitch,width,height);}
};
GameplayHud decodeGameplayHud(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=63979||std::memcmp(bytes.data(),"TNGH",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=256||le32(bytes.data()+12)!=24||le32(bytes.data()+16)!=61911)throw std::runtime_error("Invalid original HUD font cache");GameplayHud out;out.pixels.assign(bytes.begin()+2068,bytes.end());for(size_t i=0;i<256;i++){const auto* p=bytes.data()+20+i*8;const int w=int(p[0])|(int(p[1])<<8),h=int(p[2])|(int(p[3])<<8);const uint32_t at=le32(p+4);if(w<1||w>23||h<1||h>24||at>out.pixels.size()||size_t(w)*h>out.pixels.size()-at)throw std::runtime_error("Invalid original HUD glyph bounds");out.glyphs[i]={w,h,at};}return out;
}
GameplayHud loadGameplayHud(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/gameplay-hud-font.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original HUD font; prepare-training-font.cjs");return decodeGameplayHud(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
void gameplayHudTests(const GameplayHud& hud,const std::vector<uint32_t>& palette){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};for(const auto& item:std::vector<std::pair<uint32_t,std::string>>{{0,"00:00:00"},{19,"00:00:00"},{20,"00:00:01"},{1199,"00:00:59"},{1200,"00:01:00"},{71999,"00:59:59"},{72000,"01:00:00"}})check(GameplayHud::clockText(item.first)==item.second,"HUD uses recovered twenty-visit mission time and hour/minute rollover");
 NativeMissionScore score;score.attachedDeath(0,0,5);score.attachedDeath(-1,0,5);check(score.value==0,"Friendly and unowned attached deaths do not award score");score.attachedDeath(1,0,5);check(score.value==3000,"Enemy attached component awards500 times victim rank plus one");check(NativeMissionScore::award(13,255)==uint16_t(255000)&&NativeMissionScore::award(9,1)==100&&NativeMissionScore::award(12,1)==0,"Native class awards retain low16 result and reject unsupported classes");score.value=0xffffffffu;score.add(9,1);check(score.value==99,"Original score accumulates with32-bit wrap");
 for(int width:{640,768}){const uint32_t sentinel=0x12345678;std::vector<uint32_t> image(size_t(width)*480,sentinel);hud.draw(1200,0,palette,image.data(),width*4,width,480);const auto& g=hud.glyphs['0'];int ink=0;for(int y=0;y<g.height;y++)for(int x=0;x<g.width;x++){const int index=hud.pixels[g.offset+y*g.width+x];check(image[(440+y)*width+400+x]==(index?palette[index]:sentinel),"Score zero retains original font4 indexed colors, shape and transparent pixels");ink+=index!=0;}check(ink>0,"Original score glyph has visible artwork");check(image[439*width+400]==sentinel&&image[464*width+400]==sentinel&&image[440*width+399]==sentinel&&image[440*width+width-1]==sentinel,"HUD preserves neighboring scene and widescreen margins");}
 std::cout<<checks<<" original HUD clock, score arithmetic and font4 pixel checks passed\n";
}
