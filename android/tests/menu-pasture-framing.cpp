#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
int W=640,H=480;
uint32_t le32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
#include "../../native-prototype/world-water.h"
#include "../../native-prototype/menu-pasture-framing.h"
std::vector<uint8_t> read(const std::string& p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("Missing actual pasture fixture: "+p);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){try{if(argc!=2)throw std::runtime_error("Pass actual installed world-assets folder");const std::string root=argv[1];const auto data=read(root+"/training2.bin"),layers=read(root+"/training2-water-layers.bin");if(data.size()<24||layers.size()<12)throw std::runtime_error("Truncated actual pasture fixtures");const int w=le32(data.data()+8),h=le32(data.data()+12),at=le32(data.data()+4)==2?24:16;std::vector<uint32_t> palette(256),pixels(size_t(w)*h);for(int i=0;i<256;i++)palette[i]=0xff000000u|(uint32_t(data[at+i*3])<<16)|(uint32_t(data[at+i*3+1])<<8)|data[at+i*3+2];for(size_t i=0;i<pixels.size();i++)pixels[i]=palette[data[at+768+i]];std::vector<Water> waters;size_t p=12;for(uint32_t i=0;i<le32(layers.data()+8);i++){const size_t length=le32(layers.data()+p+4);waters.push_back(decodeWater({layers.begin()+p+8,layers.begin()+p+8+length},w,h));p+=8+length;}int checks=0;for(int width:{854,1040,1100}){const auto view=chooseMenuPastureFraming(pixels,w,h,palette,waters,width);if(view.waterSamples<5||view.grassSamples<1||W!=640||H!=480)throw std::runtime_error("Native pool/grass or render-state preservation failed");checks+=3;for(int tick:{0,7,23,200}){W=width;H=480;std::vector<uint32_t> frame(size_t(width)*480);for(int y=0;y<480;y++)std::copy_n(pixels.begin()+size_t(view.y+y)*w+view.x,width,frame.begin()+size_t(y)*width);for(const auto& water:waters)if(water.type==1)waterFrame(water,palette,view.x,view.y,tick,frame.data(),width*4);const int side=(width-640)/2;for(int y=0;y<480;y++)for(int x=0;x<width;x++)if((x<side||x>=width-side)&&(frame[size_t(y)*width+x]&0xffffffu)==0)throw std::runtime_error("Animated native water exposed a black margin pixel");W=640;H=480;++checks;}std::cout<<"Actual native pasture width="<<width<<" camera="<<view.x<<","<<view.y<<" grass="<<view.grassSamples<<" water="<<view.waterSamples<<"; full visible margins verified without black pixels\n";}std::cout<<checks<<" actual terrain/water framing and viewport checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
