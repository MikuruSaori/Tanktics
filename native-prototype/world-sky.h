#pragma once
#include <array>
#include <string>

// Optional presentation layer. Coverage comes from terrain writes, never color keys.
struct WorldSky {
 enum class Mood {Day,Evening,Night,Storm};
 static constexpr int stormLevel=100,dayStormLevel=101;
 struct Profile {const char* name;Mood mood;uint32_t seed;std::array<int,3> upper,lower;std::array<int,3> cloudTint{237,246,255};bool night()const{return mood==Mood::Night;}};
 static const std::array<Profile,24>& profiles(){static const std::array<Profile,24> all{{
  {"Clear Morning",Mood::Day,101,{68,148,208},{145,201,228}},
  {"Rose Dusk",Mood::Evening,102,{112,116,175},{227,171,166},{255,208,198}},
  {"Ancient Stars",Mood::Night,103,{0,8,60},{0,20,92}},
  {"Rain Front",Mood::Day,104,{57,83,112},{148,166,180}},
  {"Violet Starlight",Mood::Night,105,{24,24,52},{40,40,72}},
  {"Ember Sunset",Mood::Evening,106,{101,77,139},{231,137,91},{255,190,128}},
  {"Winter Stars",Mood::Night,201,{0,12,76},{8,40,100}},
  {"Silver Overcast",Mood::Day,202,{88,113,136},{189,203,207}},
  {"Blue Twilight",Mood::Evening,203,{42,67,114},{134,127,171},{208,192,240}},
  {"Violet Stars",Mood::Night,204,{24,24,52},{40,40,72}},
  {"Autumn Light",Mood::Day,205,{90,114,151},{222,167,117}},
  {"Amber Afterglow",Mood::Evening,206,{88,79,117},{222,153,91},{255,201,151}},
  {"Pale Horizon",Mood::Day,301,{88,148,180},{193,203,193}},
  {"Midnight Industry",Mood::Night,302,{0,8,60},{28,24,56}},
  {"Steel Twilight",Mood::Evening,303,{70,76,127},{180,129,156},{227,208,240}},
  {"Steel Clouds",Mood::Day,304,{70,101,127},{158,181,188}},
  {"Copper Sunset",Mood::Evening,305,{111,79,117},{221,129,85},{255,178,116}},
  {"Night Shift",Mood::Night,306,{0,8,60},{28,24,56}},
  {"Ice Blue",Mood::Day,401,{54,139,180},{155,214,219}},
  {"Teal Nebula",Mood::Night,402,{0,20,48},{4,48,76}},
  {"Violet Afterglow",Mood::Evening,403,{78,57,130},{178,118,177},{233,190,230}},
  {"Starry Night",Mood::Night,404,{0,8,60},{0,20,92}},
  {"Electric Dawn",Mood::Day,405,{66,114,181},{151,202,224}},
  {"Final Inferno",Mood::Evening,406,{130,20,12},{248,76,12},{255,112,24}}
 }};return all;}
 static const Profile& profile(int level){static const Profile reference{"Original Cloud Trial",Mood::Day,0,{78,153,207},{123,188,231}},storm{"Thunderstorm",Mood::Storm,9301,{20,27,39},{62,73,88},{92,103,116}};static const Profile dayStorm{"Daytime Rain",Mood::Storm,9301,{20,44,82},{46,70,104},{108,127,148}};return level==dayStormLevel?dayStorm:level==stormLevel?storm:level>=0&&level<24?profiles()[level]:reference;}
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
 static std::array<std::vector<uint32_t>,27>& cloudBases(){static std::array<std::vector<uint32_t>,27> cache;return cache;}
 static std::array<std::vector<uint8_t>,27>& starMasks(){static std::array<std::vector<uint8_t>,27> cache;return cache;}
 static int textureSlot(int level){return level==dayStormLevel?26:level==stormLevel?25:level>=0&&level<24?level:24;}
 static const std::vector<uint32_t>& texture(int level=-1){static std::array<std::vector<uint32_t>,27> cache;auto& out=cache[textureSlot(level)];if(!out.empty())return out;const auto& p=profile(level);const bool storm=p.mood==Mood::Storm;out.resize(512*512);for(int y=0;y<512;y++)for(int x=0;x<512;x++){
   const double u=x/512.0,v=y/512.0;const double n=.57*noise(u*4,v*12,4,12,p.seed)+.28*noise(u*8,v*24,8,24,p.seed)+.15*noise(u*16,v*48,16,48,p.seed);
   const double cloud=std::clamp((n-(level==dayStormLevel?.16:storm?.28:.47))/(level==dayStormLevel?.44:storm?.42:.29),0.0,1.0),a=cloud*cloud*(3-2*cloud)*(storm?.94:.88);
   const double haze=p.night()?.16+.72*std::pow(n,2):.5-.5*std::cos(v*6.283185307179586);std::array<int,3> rgb{};for(int c=0;c<3;c++){const double base=p.upper[c]+(p.lower[c]-p.upper[c])*haze;rgb[c]=int(p.night()?base:base*(1-a)+std::min(255.0,p.cloudTint[c]+(storm?0:c==0?13:c==1?7:0)*cloud)*a);}out[y*512+x]=0xff000000u|(rgb[0]<<16)|(rgb[1]<<8)|rgb[2];
  }
  if(p.night())cloudBases()[textureSlot(level)]=out;
  if(p.night()){uint32_t seed=p.seed;const auto random=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};const auto glow=[&](int x,int y,double alpha,const std::array<int,3>& color){auto& dst=out[(y&511)*512+(x&511)];std::array<int,3> rgb{};for(int c=0;c<3;c++)rgb[c]=int(((dst>>((2-c)*8))&255)*(1-alpha)+color[c]*alpha);dst=0xff000000u|(rgb[0]<<16)|(rgb[1]<<8)|rgb[2];};for(int i=0;i<340;i++){const int x=int(random()%512),y=int(random()%512);const double light=.35+double(random()%66)/100;const std::array<int,3> color=i%4==0?std::array<int,3>{255,236,202}:std::array<int,3>{215,234,255};glow(x,y,light,color);if(i%13==0)for(int d:{-1,1}){glow(x+d,y,.14,color);glow(x,y+d,.14,color);}if(i%61==0)for(int d:{-2,2}){glow(x+d,y,.08,color);glow(x,y+d,.08,color);}}}
  if(p.night()){auto& mask=starMasks()[textureSlot(level)];mask.resize(out.size());const auto& base=cloudBases()[textureSlot(level)];for(size_t i=0;i<out.size();i++)mask[i]=out[i]!=base[i];}
  return out;}
 static const std::vector<uint32_t>& cloudTexture(int level){const auto& full=texture(level);return profile(level).night()?cloudBases()[textureSlot(level)]:full;}
 static const std::vector<uint8_t>& starMask(int level){(void)texture(level);return starMasks()[textureSlot(level)];}
 static double nightCloudOpacity(int x,int y){const auto& p=profile(stormLevel);const double u=x/512.,v=y/512.,n=.57*noise(u*4,v*12,4,12,p.seed)+.28*noise(u*8,v*24,8,24,p.seed)+.15*noise(u*16,v*48,16,48,p.seed),cloud=std::clamp((n-.28)/.42,0.,1.);return cloud*cloud*(3-2*cloud)*.94;}
 static const std::vector<uint32_t>& nightStormTexture(int level){if(!profile(level).night())return texture(stormLevel);static std::array<std::vector<uint32_t>,24> cache;auto& out=cache.at(level);if(!out.empty())return out;out=texture(stormLevel);const auto& original=texture(level);const auto& mask=starMask(level);for(size_t i=0;i<out.size();i++)if(mask[i]){const double visible=std::clamp((.18-nightCloudOpacity(int(i%512),int(i/512)))/.18,0.,1.)*.85;if(visible<=0)continue;uint32_t color=0xff000000u;for(int shift:{0,8,16})color|=uint32_t(((out[i]>>shift)&255)*(1-visible)+std::max((out[i]>>shift)&255,(original[i]>>shift)&255)*visible)<<shift;out[i]=color;}return out;}
 static const std::vector<uint8_t>& indexedTextureIndices(const std::vector<uint32_t>& palette,int level=-1){
  static std::vector<uint32_t> previous;static std::vector<uint8_t> result;static int previousLevel=-2;if(previous==palette&&previousLevel==level&&!result.empty())return result;if(palette.size()!=256)throw std::runtime_error("Sky requires original terrain palette");
  std::vector<uint8_t> lookup(32768);for(int i=0;i<32768;i++){const int r=((i>>10)&31)*255/31,g=((i>>5)&31)*255/31,b=(i&31)*255/31;int distance=INT_MAX;uint8_t best=0;for(int slot=0;slot<256;++slot){const auto color=palette[slot];const int dr=r-int((color>>16)&255),dg=g-int((color>>8)&255),db=b-int(color&255),d=dr*dr+dg*dg+db*db;if(d<distance){distance=d;best=uint8_t(slot);}}lookup[i]=best;}
  const auto& source=texture(level);result.resize(512*512);for(size_t i=0;i<result.size();i++){const auto color=source[i];result[i]=lookup[((color>>19)&31)*1024+((color>>11)&31)*32+((color>>3)&31)];}previous=palette;previousLevel=level;return result;
 }
 static const std::vector<uint32_t>& indexedTexture(const std::vector<uint32_t>& palette,int level=-1){static std::vector<uint32_t> previous,result;static int previousLevel=-2;if(previous==palette&&previousLevel==level&&!result.empty())return result;const auto& indices=indexedTextureIndices(palette,level);result.resize(indices.size());for(size_t i=0;i<indices.size();++i)result[i]=palette[indices[i]];previous=palette;previousLevel=level;return result;}

 // Storm clouds need continuous neutral tones: nearest palette colors otherwise
 // form hard blue/gray contour bands. Dither at display-pixel scale, not4px texels.
 struct StormTone{uint8_t low=0,high=0,blend=0;};
 static const std::vector<StormTone>& stormTones(const std::vector<uint32_t>& palette,int level=-1){
  static std::vector<uint32_t> previous;static std::vector<StormTone> result;static int previousLevel=-2;if(previous==palette&&previousLevel==level&&!result.empty())return result;
  std::vector<std::pair<int,int>> gray;for(int i=0;i<int(palette.size());i++){const auto c=palette[i];const int r=(c>>16)&255,g=(c>>8)&255,b=c&255;if(std::max({r,g,b})-std::min({r,g,b})<=12)gray.push_back({(r+g+b)/3,i});}if(gray.size()<2)for(int i=0;i<int(palette.size());i++){const auto c=palette[i];gray.push_back({int((((c>>16)&255)*54+((c>>8)&255)*183+(c&255)*19)/256),i});}std::sort(gray.begin(),gray.end());if(gray.empty())throw std::runtime_error("Storm sky requires palette colors");
  std::array<StormTone,256> ramp{};for(int value=0;value<256;value++){auto upper=std::lower_bound(gray.begin(),gray.end(),std::pair<int,int>{value,-1});if(upper==gray.end())upper=std::prev(gray.end());auto lower=upper;if(lower!=gray.begin()&&lower->first>value)--lower;const int span=upper->first-lower->first;const double weight=span?std::clamp(double(value-lower->first)/span,0.,1.):0;ramp[value]={uint8_t(lower->second),uint8_t(upper->second),uint8_t(std::lround(weight*255))};}
  const auto& source=nightStormTexture(level);result.resize(source.size());for(size_t i=0;i<source.size();i++){const auto c=source[i];const int luminance=(((c>>16)&255)*54+((c>>8)&255)*183+(c&255)*19)/256;result[i]=ramp[luminance];}previous=palette;previousLevel=level;return result;
 }
 // Soft colored clouds use the same native-palette pixel blending as storm tones.
 static const std::vector<StormTone>& softCloudLookup(const std::vector<uint32_t>& palette){
  static std::vector<uint32_t> previous;static std::vector<StormTone> lut;if(previous==palette&&!lut.empty())return lut;lut.resize(32768);
  for(int n=0;n<32768;n++){const double rgb[]{double((n>>10&31)*255/31),double((n>>5&31)*255/31),double((n&31)*255/31)};std::array<std::pair<double,int>,8> nearest;nearest.fill({1e30,0});for(int c=0;c<256;c++){double d=0;for(int k=0;k<3;k++){const double e=rgb[k]-double(palette[c]>>((2-k)*8)&255);d+=e*e;}if(d<nearest.back().first){nearest.back()={d,c};std::sort(nearest.begin(),nearest.end());}}double best=nearest[0].first;auto& out=lut[n];out={uint8_t(nearest[0].second),uint8_t(nearest[0].second),0};for(auto aa:nearest)for(auto bb:nearest){double dot=0,len=0;for(int k=0;k<3;k++){const double a=palette[aa.second]>>((2-k)*8)&255,v=double(palette[bb.second]>>((2-k)*8)&255)-a;dot+=(rgb[k]-a)*v;len+=v*v;}const double t=len?std::clamp(dot/len,0.,1.):0;double d=0;for(int k=0;k<3;k++){const double a=palette[aa.second]>>((2-k)*8)&255,z=palette[bb.second]>>((2-k)*8)&255,e=rgb[k]-(a*(1-t)+z*t);d+=e*e;}if(d<best){best=d;out={uint8_t(aa.second),uint8_t(bb.second),uint8_t(std::lround(t*255))};}}}previous=palette;return lut;
 }
 struct CloudAxis {int low=0,high=0,phase=0;double fraction=0;};
 static CloudAxis cloudAxis(int pixel,double motion,double rate){const double shifted=pixel+motion*rate,sample=shifted/4.;const int first=int(std::floor(sample));return {first&511,(first+1)&511,int(std::floor(shifted)),sample-first};}
 static uint8_t softCloudIndex(const CloudAxis& x,const CloudAxis& y,const std::vector<uint32_t>& source,const std::vector<StormTone>& lut){
  const uint32_t a=source[y.low*512+x.low],b=source[y.low*512+x.high],c=source[y.high*512+x.low],d=source[y.high*512+x.high];int rgb[3]{};for(int k=0;k<3;k++){const int shift=(2-k)*8;const double top=(a>>shift&255)*(1-x.fraction)+(b>>shift&255)*x.fraction,bot=(c>>shift&255)*(1-x.fraction)+(d>>shift&255)*x.fraction;rgb[k]=int(top*(1-y.fraction)+bot*y.fraction);}return stormIndex(lut[(rgb[0]>>3)*1024+(rgb[1]>>3)*32+(rgb[2]>>3)],x.phase,y.phase);
 }
 static uint8_t softCloudIndex(int px,int py,double mx,double my,const std::vector<uint32_t>& source,const std::vector<StormTone>& lut){return softCloudIndex(cloudAxis(px,mx,.08),cloudAxis(py,my,.04),source,lut);}
 static int ditherThreshold(int x,int y){static constexpr uint8_t order[64]={0,32,8,40,2,34,10,42,48,16,56,24,50,18,58,26,12,44,4,36,14,46,6,38,60,28,52,20,62,30,54,22,3,35,11,43,1,33,9,41,51,19,59,27,49,17,57,25,15,47,7,39,13,45,5,37,63,31,55,23,61,29,53,21};return order[(y&7)*8+(x&7)]*4+2;}
 static uint8_t stormIndex(const StormTone& tone,int x,int y){return tone.blend>ditherThreshold(x,y)?tone.high:tone.low;}
 // Limited native palettes must not introduce a new hue during a neutral fade.
 static bool neutralFadeColor(uint32_t color,int r,int g,int b){const int c[]{int((color>>16)&255),int((color>>8)&255),int(color&255)},t[]{r,g,b};const int chroma=std::max({c[0],c[1],c[2]})-std::min({c[0],c[1],c[2]}),targetChroma=std::max({r,g,b})-std::min({r,g,b});if(chroma<=12)return true;if(targetChroma<=12)return false;for(int i=0;i<3;i++)for(int j=0;j<3;j++)if(t[i]>t[j]+4&&c[i]<c[j]-2)return false;const double x=r-g,y=g-b,a=c[0]-c[1],z=c[1]-c[2],dot=x*a+y*z;if(dot<=0||dot*dot<.97*.97*(x*x+y*y)*(a*a+z*z))return false;return chroma*std::max({r,g,b})<=(targetChroma+6)*std::max({c[0],c[1],c[2]});}
 // A shared whole-sky blend step; never a spatial dissolve of source pixels.
 static const std::vector<uint8_t>& stormBlendTable(const std::vector<uint32_t>& palette,double blend){
  static std::vector<uint32_t> previous;static std::array<std::vector<uint8_t>,25> cache;static std::vector<uint8_t> lookup;
  if(previous!=palette){previous=palette;for(auto& table:cache)table.clear();lookup.resize(32768);for(int i=0;i<32768;i++){const int r=((i>>10)&31)*255/31,g=((i>>5)&31)*255/31,b=(i&31)*255/31;int best=INT_MAX;for(int slot=0;slot<256;slot++){const auto c=palette[slot];if(!neutralFadeColor(c,r,g,b))continue;const int dr=r-int((c>>16)&255),dg=g-int((c>>8)&255),db=b-int(c&255),d=dr*dr+dg*dg+db*db;if(d<best){best=d;lookup[i]=uint8_t(slot);}}}}
  const int step=int(std::lround(std::clamp(blend,0.,1.)*24));auto& out=cache[step];if(!out.empty())return out;out.resize(65536);for(int a=0;a<256;a++)for(int b=0;b<256;b++){if(step==0){out[a*256+b]=uint8_t(a);continue;}if(step==24){out[a*256+b]=uint8_t(b);continue;}const auto x=palette[a],y=palette[b];const int r=(((x>>16)&255)*(24-step)+((y>>16)&255)*step)/24,g=(((x>>8)&255)*(24-step)+((y>>8)&255)*step)/24,z=((x&255)*(24-step)+(y&255)*step)/24;out[a*256+b]=lookup[(r>>3)*1024+(g>>3)*32+(z>>3)];}return out;
 }

 struct Pan {
  bool valid=false;double lastX=0,lastY=0,x=0,y=0;
  void anchor(double cx,double cy){lastX=cx;lastY=cy;valid=true;}
  void observe(double cx,double cy){if(valid){x+=cx-lastX;y+=cy-lastY;}anchor(cx,cy);}
  void rebase(double dx,double dy){if(valid){lastX+=dx;lastY+=dy;}}
 };
 struct View {
  int left=0,top=0,width=1,height=1,sourceWidth=1,sourceHeight=1;double motionX=0,motionY=0;bool storm=false;double stormBlend=1;
  static int displayAxis(int sample,int origin,int output,int source){if(output<1||source<1)throw std::runtime_error("Invalid sky viewport");const int n=(sample-origin)*output;return origin+(n>=0?(n+source-1)/source:-((-n)/source));}
  int displayX(int x)const{return displayAxis(x,left,width,sourceWidth);}
  int displayY(int y)const{return displayAxis(y,top,height,sourceHeight);}
 };
 static size_t texel(int x,int y,double motionX,double motionY,bool fixed){if(fixed)motionX=motionY=0;const int sx=int(std::floor((x+motionX*.08)/4))&511,sy=int(std::floor((y+motionY*.04)/4))&511;return size_t(sy)*512+sx;}
 static uint32_t pixel(int x,int y,double motionX,double motionY,const std::vector<uint32_t>* colors=nullptr,bool fixed=false){return (colors?*colors:texture())[texel(x,y,motionX,motionY,fixed)];}
 static uint8_t sampleIndex(int x,int y,const View& view,const std::vector<uint8_t>& colors,bool fixed){return colors[texel(view.displayX(x),view.displayY(y),view.motionX,view.motionY,fixed)];}
 static uint32_t sample(int x,int y,const View& view,const std::vector<uint32_t>& colors,bool fixed){return pixel(view.displayX(x),view.displayY(y),view.motionX,view.motionY,&colors,fixed);}
};
