#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include "../native-prototype/world-mesh-workers.h"
int W=1040,H=480;
static uint32_t le32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
#include "../native-prototype/world-water.h"
// Original serial waterFrame remains an independent publication/order oracle.
void waterFrameReference(const Water& w,const std::vector<uint32_t>& palette,int cameraX,int cameraY,int tick,void* pixels,int pitch,const std::function<std::array<int,2>(int)>* poolStyle=nullptr,const std::function<void(int)>* observe=nullptr,uint8_t* indexed=nullptr,int indexedPitch=0,const std::array<int,4>* clip=nullptr,std::vector<uint8_t>* emission=nullptr){
 if(emission&&(!indexed||emission->size()!=size_t(indexedPitch)*H))throw std::runtime_error("Invalid weather liquid emission surface");
 if((indexed&&indexedPitch<W)||(!indexed&&!pixels)||palette.size()!=256||(!w.blend.empty()&&w.blend.size()!=65536))throw std::runtime_error("Invalid water raster destination");
 const int shapes[][4]={{0,0,0,0},{3,0,2,0},{1,2,0,0},{0,1,3,0},{2,3,1,0},{0,1,2,3}};
 std::unordered_map<uint32_t,uint8_t> indices;if(!indexed&&!w.blend.empty()){if(w.blend.size()!=65536)throw std::runtime_error("Invalid water blend table");for(size_t i=0;i<palette.size();i++)indices.emplace(palette[i],uint8_t(i));}
 // Reject only polygons whose entire possible animated footprint is outside
 // the current raster. Include every profile and round outward, including the
 // negative arithmetic shift in waterWave. Visible pixels and pool observation
 // retain the same triangle path; offscreen waves need no trigonometry.
 int waveBound=0;for(const auto& profile:w.profiles)waveBound=std::max(waveBound,int(std::ceil((std::abs(profile[6])+std::abs(profile[7]))*.5))+1);
 for(const auto& p:w.polygons){const auto style=poolStyle?(*poolStyle)(p.group):std::array<int,2>{-1,-1};const int cx=(p.x-p.y)*24+(w.dimension-1)*24+48,cy=(p.x+p.y+1)*12+(31-p.height)*6+48;if(cx+24<cameraX||cx-24>cameraX+W||cy+12+waveBound<cameraY||cy-12-waveBound>cameraY+H)continue;if(clip&&(cx+24<cameraX+(*clip)[0]||cx-24>cameraX+(*clip)[2]||cy+12+waveBound<cameraY+(*clip)[1]||cy-12-waveBound>cameraY+(*clip)[3]))continue;const auto v=waterVertices(w,p,tick,style[0],style[1]);const int* s=shapes[p.shape];bool visible=waterTriangle(w,palette,v[s[0]],v[s[1]],v[s[2]],cameraX,cameraY,pixels,pitch,w.blend.empty()||indexed?nullptr:&indices,indexed,indexedPitch,clip,emission);if(p.shape==5)visible=waterTriangle(w,palette,v[0],v[2],v[3],cameraX,cameraY,pixels,pitch,w.blend.empty()||indexed?nullptr:&indices,indexed,indexedPitch,clip,emission)||visible;if(visible&&observe)(*observe)(p.group);}
}
int main(int argc,char**argv){try{
 if(argc!=2)throw std::runtime_error("Supply original stoneage1-water-layers.bin from your game data");std::ifstream input(argv[1],std::ios::binary);std::vector<uint8_t>bytes((std::istreambuf_iterator<char>(input)),{});if(bytes.size()<12||std::memcmp(bytes.data(),"TNWL",4)||le32(bytes.data()+4)!=2)throw std::runtime_error("Original liquid data missing");std::vector<Water>layers;size_t at=12;for(uint32_t i=0;i<le32(bytes.data()+8);i++){if(at+8>bytes.size())throw std::runtime_error("Truncated layer");const auto length=le32(bytes.data()+at+4);at+=8;if(at+length>bytes.size())throw std::runtime_error("Layer length");layers.push_back(decodeWater(std::vector<uint8_t>(bytes.begin()+at,bytes.begin()+at+length),32768,32768));at+=length;}if(at!=bytes.size())throw std::runtime_error("Trailing layer bytes");
 std::vector<uint32_t>palette;for(int i=0;i<256;i++)palette.push_back(0xff000000u|uint32_t(i)*0x010101u);tanktics::MeshRasterWorkers workers;int batches=0;const WaterRasterExecutor execute=[&](size_t count,const std::function<void(size_t)>& action){batches++;workers.run(count,action);};const auto caller=std::this_thread::get_id();size_t checks=0;double serial=0,parallel=0;
 for(const auto&w:layers){std::cout<<"material="<<w.type<<" polygons="<<w.polygons.size()<<" pools="<<w.focus.size()<<"\n";
  for(bool wide:{false,true}){W=wide?1904:1040;H=wide?944:480;std::vector<uint8_t>base(size_t(W)*H),a,b,ea,eb;for(size_t i=0;i<base.size();i++)base[i]=uint8_t(i*131+17);
   for(size_t pool=0;pool<w.focus.size();pool++)for(int tick:{0,21,101})for(int profile:{0,3,11}){
    const int x=w.focus[pool][0]-W/2,y=w.focus[pool][1]-H/2;std::vector<int>oa,ob;size_t sa=0,sb=0;
    const std::function<std::array<int,2>(int)>styleA=[&](int group){if(std::this_thread::get_id()!=caller)throw std::runtime_error("Style off caller");sa++;return std::array<int,2>{profile,15};};const std::function<std::array<int,2>(int)>styleB=[&](int group){if(std::this_thread::get_id()!=caller)throw std::runtime_error("Style off caller");sb++;return std::array<int,2>{profile,15};};
    const std::function<void(int)>observeA=[&](int group){if(std::this_thread::get_id()!=caller)throw std::runtime_error("Observation off caller");oa.push_back(group);},observeB=[&](int group){if(std::this_thread::get_id()!=caller)throw std::runtime_error("Observation off caller");ob.push_back(group);};
    const std::array<int,4>clip{3,2,W-7,H-5};const auto*bounds=tick==21?&clip:nullptr;a=b=base;ea=eb=base;
    waterFrameReference(w,palette,x,y,tick,nullptr,0,&styleA,&observeA,a.data(),W,bounds,&ea);waterFrame(w,palette,x,y,tick,nullptr,0,&styleB,&observeB,b.data(),W,bounds,&eb,&execute);if(a!=b||ea!=eb||oa!=ob||sa!=sb)throw std::runtime_error("Actual liquid pixels/emission/observation order/style calls changed");checks++;
   }
  }
  // Paired timing on a genuine pool, with original triangle UVs and blend table.
  W=1040;H=480;const auto point=w.focus.front();std::vector<uint8_t> pixels(size_t(W)*H,17);const std::function<std::array<int,2>(int)>style=[](int){return std::array<int,2>{0,15};};
  for(bool fast:{false,true,true,false}){auto start=std::chrono::steady_clock::now();for(int frame=0;frame<60;frame++){if(fast)waterFrame(w,palette,point[0]-W/2,point[1]-H/2,frame,nullptr,0,&style,nullptr,pixels.data(),W,nullptr,nullptr,&execute);else waterFrameReference(w,palette,point[0]-W/2,point[1]-H/2,frame,nullptr,0,&style,nullptr,pixels.data(),W);}const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();(fast?parallel:serial)+=ms;std::cout<<"material="<<w.type<<" "<<(fast?"parallel":"serial")<<" ms="<<ms<<"\n";}
 }
 if(!batches)throw std::runtime_error("No actual parallel liquid batch executed");std::cout<<checks<<" actual pool frames pixel/emission/style/observation-order parity; worker batches="<<batches<<" serial_ms="<<serial<<" parallel_ms="<<parallel<<"\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}}