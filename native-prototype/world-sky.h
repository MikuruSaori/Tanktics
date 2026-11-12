#pragma once
#include <array>

// Optional presentation layer. Coverage comes from terrain writes, never color keys.
struct WorldSky {
 static uint32_t fingerprint(const uint8_t* pixels,size_t count){uint32_t hash=2166136261u;for(size_t i=0;i<count;i++)hash=(hash^pixels[i])*16777619u;return hash;}
 static std::vector<uint8_t> coverage(const std::vector<uint8_t>& bytes,int width,int height,uint32_t terrainHash){
  const size_t count=size_t(width)*height;if(bytes.size()!=20+(count+7)/8||std::memcmp(bytes.data(),"TNSK",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=uint32_t(width)||le32(bytes.data()+12)!=uint32_t(height)||le32(bytes.data()+16)!=terrainHash)throw std::runtime_error("Sky coverage does not match terrain");
  std::vector<uint8_t> out(count);for(size_t i=0;i<count;i++)out[i]=(bytes[20+i/8]>>(i%8))&1;return out;
 }
 static double noise(double x,double y,int periodX,int periodY){
  const int ix=int(std::floor(x)),iy=int(std::floor(y));double fx=x-ix,fy=y-iy;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);
  const auto value=[&](int a,int b){uint32_t n=uint32_t((a%periodX+periodX)%periodX)*374761393u+uint32_t((b%periodY+periodY)%periodY)*668265263u+0x125fe31u;n=(n^(n>>13))*1274126177u;return double(n^(n>>16))/4294967295.0;};
  return (value(ix,iy)*(1-fx)+value(ix+1,iy)*fx)*(1-fy)+(value(ix,iy+1)*(1-fx)+value(ix+1,iy+1)*fx)*fy;
 }
 static const std::vector<uint32_t>& texture(){static const auto pixels=[](){std::vector<uint32_t> out(512*512);for(int y=0;y<512;y++)for(int x=0;x<512;x++){
   const double u=x/512.0,v=y/512.0;const double n=.57*noise(u*4,v*12,4,12)+.28*noise(u*8,v*24,8,24)+.15*noise(u*16,v*48,16,48);
   const double cloud=std::clamp((n-.47)/.29,0.0,1.0),a=cloud*cloud*(3-2*cloud)*.88;
   // A high, hazy sky suits the game's downward-looking isometric camera.
   const double haze=.5-.5*std::cos(v*6.283185307179586);const int r=int((78+45*haze)*(1-a)+(237+13*cloud)*a),g=int((153+35*haze)*(1-a)+(246+7*cloud)*a),b=int((207+24*haze)*(1-a)+255*a);out[y*512+x]=0xff000000u|(r<<16)|(g<<8)|b;
  }return out;}();return pixels;}
 static const std::vector<uint32_t>& indexedTexture(const std::vector<uint32_t>& palette){
  static std::vector<uint32_t> previous,result;if(previous==palette&&!result.empty())return result;if(palette.size()!=256)throw std::runtime_error("Sky requires original terrain palette");
  std::vector<uint32_t> lookup(32768);for(int i=0;i<32768;i++){const int r=((i>>10)&31)*255/31,g=((i>>5)&31)*255/31,b=(i&31)*255/31;int distance=INT_MAX;uint32_t best=0;for(auto color:palette){const int dr=r-int((color>>16)&255),dg=g-int((color>>8)&255),db=b-int(color&255),d=dr*dr+dg*dg+db*db;if(d<distance){distance=d;best=color;}}lookup[i]=best;}
  result.resize(512*512);for(size_t i=0;i<result.size();i++){const auto color=texture()[i];result[i]=lookup[((color>>19)&31)*1024+((color>>11)&31)*32+((color>>3)&31)];}previous=palette;return result;
 }
 static std::array<double,2> craneMotion(double x,double z){return {(x-z)*24,(x+z)*12};}
 static uint32_t pixel(int x,int y,double motionX,double motionY,const std::vector<uint32_t>* colors=nullptr){const int sx=int(std::floor((x+motionX*.08)/4))&511,sy=int(std::floor((y+motionY*.04)/4))&511;return (colors?*colors:texture())[sy*512+sx];}
};
