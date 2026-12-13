#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>
static uint32_t le32(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1])<<8 | uint32_t(p[2])<<16 | uint32_t(p[3])<<24; }
#include "../native-prototype/world-sky.h"
uint8_t softCloudIndexReference(int px,int py,double mx,double my,const std::vector<uint32_t>& source,const std::vector<WorldSky::StormTone>& lut){
  const double sx=(px+mx*.08)/4.,sy=(py+my*.04)/4.;const int ix=int(std::floor(sx)),iy=int(std::floor(sy));const double fx=sx-ix,fy=sy-iy;int rgb[3]{};for(int k=0;k<3;k++){const int shift=(2-k)*8;const double top=(source[(iy&511)*512+(ix&511)]>>shift&255)*(1-fx)+(source[(iy&511)*512+((ix+1)&511)]>>shift&255)*fx,bot=(source[((iy+1)&511)*512+(ix&511)]>>shift&255)*(1-fx)+(source[((iy+1)&511)*512+((ix+1)&511)]>>shift&255)*fx;rgb[k]=int(top*(1-fy)+bot*fy);}return WorldSky::stormIndex(lut[(rgb[0]>>3)*1024+(rgb[1]>>3)*32+(rgb[2]>>3)],int(std::floor(px+mx*.08)),int(std::floor(py+my*.04)));
 }

int main(){try{uint32_t seed=1234567;auto random=[&](){seed=seed*1664525u+1013904223u;return seed;};std::vector<uint32_t> source(512*512);for(auto& c:source)c=random()|0xff000000u;std::vector<WorldSky::StormTone> lut(32768);for(auto& t:lut)t={uint8_t(random()),uint8_t(random()),uint8_t(random())};size_t checks=0;auto compare=[&](int x,int y,double mx,double my){const auto expected=softCloudIndexReference(x,y,mx,my,source,lut);const auto actual=WorldSky::softCloudIndex(WorldSky::cloudAxis(x,mx,.08),WorldSky::cloudAxis(y,my,.04),source,lut);if(actual!=expected)throw std::runtime_error("Cloud sampling changed native palette/dither result");++checks;};for(int x:{-8192,-2049,-2048,-513,-512,-1,0,1,3,4,511,512,2047,2048,8192})for(int y:{-4096,-513,-1,0,1,4,511,512,4096})for(double mx:{-100000.,-12.5,-.125,0.,.125,12.5,std::nextafter(12.5,0.),std::nextafter(12.5,100.)})for(double my:{-1000.,-.25,0.,.25,1000.})compare(x,y,mx,my);for(int n=0;n<600000;n++)compare(int(random()%16385)-8192,int(random()%16385)-8192,double(int32_t(random()))/4096.,double(int32_t(random()))/4096.);std::vector<WorldSky::CloudAxis> xs(1024),ys(512);for(int x=0;x<1024;x++)xs[x]=WorldSky::cloudAxis(x,12345.125,.08);for(int y=0;y<512;y++)ys[y]=WorldSky::cloudAxis(y,-1024.25,.04);for(bool fast:{false,true,true,false}){uint64_t hash=0;const auto start=std::chrono::steady_clock::now();for(int y=0;y<512;y++)for(int x=0;x<1024;x++)hash=hash*131+(fast?WorldSky::softCloudIndex(xs[x],ys[y],source,lut):softCloudIndexReference(x,y,12345.125,-1024.25,source,lut));const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();std::cout<<(fast?"axes":"reference")<<" ms="<<ms<<" hash="<<hash<<"\n";}std::cout<<checks<<" exact fractional negative wrap and palette sampling checks passed\n";return 0;}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}}
