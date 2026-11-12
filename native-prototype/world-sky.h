#pragma once
#include <array>
#include <string>

// Optional presentation layer. Coverage comes from terrain writes, never color keys.
struct WorldSky {
 struct Profile {const char* name;bool night;uint32_t seed;std::array<int,3> upper,lower;};
 static const std::array<Profile,24>& profiles(){static const std::array<Profile,24> all{{
  {"Clear Morning",false,101,{68,148,208},{145,201,228}},
  {"Warm Clouds",false,102,{90,156,202},{205,210,183}},
  {"Rose Dawn",false,103,{112,116,175},{227,171,166}},
  {"Rain Front",false,104,{57,83,112},{148,166,180}},
  {"Golden Haze",false,105,{113,145,167},{225,192,137}},
  {"Ember Sunset",false,106,{101,77,139},{231,137,91}},
  {"Cold Dawn",false,201,{64,111,161},{174,201,216}},
  {"Silver Overcast",false,202,{88,113,136},{189,203,207}},
  {"Blue Twilight",false,203,{42,67,114},{134,127,171}},
  {"Violet Stars",true,204,{24,24,52},{40,40,72}},
  {"Autumn Light",false,205,{90,114,151},{222,167,117}},
  {"Gathering Storm",false,206,{40,65,94},{127,145,167}},
  {"Pale Horizon",false,301,{88,148,180},{193,203,193}},
  {"Amber Atmosphere",false,302,{116,116,127},{218,172,105}},
  {"Steel Clouds",false,303,{70,101,127},{158,181,188}},
  {"Smoky Dusk",false,304,{62,65,91},{162,122,116}},
  {"Copper Sunset",false,305,{111,79,117},{221,129,85}},
  {"Night Shift",true,306,{0,8,60},{28,24,56}},
  {"Ice Blue",false,401,{54,139,180},{155,214,219}},
  {"Teal Nebula",true,402,{0,20,48},{4,48,76}},
  {"Violet Nebula",true,403,{24,24,52},{48,40,80}},
  {"Starry Night",true,404,{0,8,60},{0,20,92}},
  {"Blue Galaxy",true,405,{0,12,76},{8,40,100}},
  {"Crimson Cosmos",true,406,{28,24,56},{68,40,72}}
 }};return all;}
 static const Profile& profile(int level){static const Profile reference{"Original Cloud Trial",false,0,{78,153,207},{123,188,231}};return level>=0&&level<24?profiles()[level]:reference;}
 static int levelIndex(const std::string& name){if(name=="stoneage1-content")return 0;static const char* eras[]={"stoneage","medieval","industrial","future"};for(int era=0;era<4;era++)for(int mission=0;mission<6;mission++)if(name==std::string(eras[era])+std::to_string(mission+1))return era*6+mission;return -1;}
 static uint32_t fingerprint(const uint8_t* pixels,size_t count){uint32_t hash=2166136261u;for(size_t i=0;i<count;i++)hash=(hash^pixels[i])*16777619u;return hash;}
 static std::vector<uint8_t> coverage(const std::vector<uint8_t>& bytes,int width,int height,uint32_t terrainHash){
  const size_t count=size_t(width)*height;if(bytes.size()!=20+(count+7)/8||std::memcmp(bytes.data(),"TNSK",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=uint32_t(width)||le32(bytes.data()+12)!=uint32_t(height)||le32(bytes.data()+16)!=terrainHash)throw std::runtime_error("Sky coverage does not match terrain");
  std::vector<uint8_t> out(count);for(size_t i=0;i<count;i++)out[i]=(bytes[20+i/8]>>(i%8))&1;return out;
 }
 static double noise(double x,double y,int periodX,int periodY,uint32_t seed=0){
  const int ix=int(std::floor(x)),iy=int(std::floor(y));double fx=x-ix,fy=y-iy;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);
  const auto value=[&](int a,int b){uint32_t n=uint32_t((a%periodX+periodX)%periodX)*374761393u+uint32_t((b%periodY+periodY)%periodY)*668265263u+0x125fe31u+seed*2654435761u;n=(n^(n>>13))*1274126177u;return double(n^(n>>16))/4294967295.0;};
  return (value(ix,iy)*(1-fx)+value(ix+1,iy)*fx)*(1-fy)+(value(ix,iy+1)*(1-fx)+value(ix+1,iy+1)*fx)*fy;
 }
 static const std::vector<uint32_t>& texture(int level=-1){static std::array<std::vector<uint32_t>,25> cache;auto& out=cache[level>=0&&level<24?level:24];if(!out.empty())return out;const auto& p=profile(level);out.resize(512*512);for(int y=0;y<512;y++)for(int x=0;x<512;x++){
   const double u=x/512.0,v=y/512.0;const double n=.57*noise(u*4,v*12,4,12,p.seed)+.28*noise(u*8,v*24,8,24,p.seed)+.15*noise(u*16,v*48,16,48,p.seed);
   const double cloud=std::clamp((n-.47)/.29,0.0,1.0),a=cloud*cloud*(3-2*cloud)*.88;
   const double haze=p.night?.16+.72*std::pow(n,2):.5-.5*std::cos(v*6.283185307179586);std::array<int,3> rgb{};for(int c=0;c<3;c++){const double base=p.upper[c]+(p.lower[c]-p.upper[c])*haze;rgb[c]=int(p.night?base:base*(1-a)+(c==0?237+13*cloud:c==1?246+7*cloud:255)*a);}out[y*512+x]=0xff000000u|(rgb[0]<<16)|(rgb[1]<<8)|rgb[2];
  }
  if(p.night){uint32_t seed=p.seed;const auto random=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};const auto glow=[&](int x,int y,double alpha,const std::array<int,3>& color){auto& dst=out[(y&511)*512+(x&511)];std::array<int,3> rgb{};for(int c=0;c<3;c++)rgb[c]=int(((dst>>((2-c)*8))&255)*(1-alpha)+color[c]*alpha);dst=0xff000000u|(rgb[0]<<16)|(rgb[1]<<8)|rgb[2];};for(int i=0;i<340;i++){const int x=int(random()%512),y=int(random()%512);const double light=.35+double(random()%66)/100;const std::array<int,3> color=i%4==0?std::array<int,3>{255,236,202}:std::array<int,3>{215,234,255};glow(x,y,light,color);if(i%13==0)for(int d:{-1,1}){glow(x+d,y,.14,color);glow(x,y+d,.14,color);}if(i%61==0)for(int d:{-2,2}){glow(x+d,y,.08,color);glow(x,y+d,.08,color);}}}
  return out;}
 static const std::vector<uint32_t>& indexedTexture(const std::vector<uint32_t>& palette,int level=-1){
  static std::vector<uint32_t> previous,result;static int previousLevel=-2;if(previous==palette&&previousLevel==level&&!result.empty())return result;if(palette.size()!=256)throw std::runtime_error("Sky requires original terrain palette");
  std::vector<uint32_t> lookup(32768);for(int i=0;i<32768;i++){const int r=((i>>10)&31)*255/31,g=((i>>5)&31)*255/31,b=(i&31)*255/31;int distance=INT_MAX;uint32_t best=0;for(auto color:palette){const int dr=r-int((color>>16)&255),dg=g-int((color>>8)&255),db=b-int(color&255),d=dr*dr+dg*dg+db*db;if(d<distance){distance=d;best=color;}}lookup[i]=best;}
  const auto& source=texture(level);result.resize(512*512);for(size_t i=0;i<result.size();i++){const auto color=source[i];result[i]=lookup[((color>>19)&31)*1024+((color>>11)&31)*32+((color>>3)&31)];}previous=palette;previousLevel=level;return result;
 }
 static std::array<double,2> craneMotion(double x,double z){return {(x-z)*24,(x+z)*12};}
 static uint32_t pixel(int x,int y,double motionX,double motionY,const std::vector<uint32_t>* colors=nullptr){const int sx=int(std::floor((x+motionX*.08)/4))&511,sy=int(std::floor((y+motionY*.04)/4))&511;return (colors?*colors:texture())[sy*512+sx];}
};
