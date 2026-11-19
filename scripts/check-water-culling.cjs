// Compare the normal liquid rasterizer against a retained Git baseline using
// original local level packages. Assets and generated probes remain excluded.
const fs = require('fs');
const path = require('path');
const cp = require('child_process');
const project = path.resolve(__dirname, '..');
const args = process.argv.slice(2);
function option(name) {
  const i = args.indexOf(name);
  if (i < 0 || !args[i + 1]) throw Error(`Required ${name}`);
  return args[i + 1];
}
const baseline = option('--baseline');
if (!/^[a-f0-9]{8,40}$/.test(baseline)) throw Error('Use an immutable Git commit');
const assets = path.resolve(project, option('--assets'));
const out = path.resolve(project, option('--out'));
const compiler = path.resolve(project, option('--compiler'));
fs.mkdirSync(out, { recursive: true });
const reference = cp.execFileSync('git', ['show', `${baseline}:native-prototype/world-water.h`], { cwd: project });
fs.writeFileSync(path.join(out, 'reference-water.h'), reference);
const include = p => JSON.stringify(p.replaceAll('\\', '/'));
const source = String.raw`
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <vector>
int W=640,H=480;
uint32_t le32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
namespace reference {
#include ${include(path.join(out, 'reference-water.h'))}
}
namespace candidate {
#include ${include(path.join(project, 'native-prototype/world-water.h'))}
}
std::vector<uint8_t> read(const std::filesystem::path& path){std::ifstream f(path,std::ios::binary);if(!f)throw std::runtime_error("Missing fixture: "+path.string());return {(std::istreambuf_iterator<char>(f)),{}};}
int main(int argc,char** argv){try{
 if(argc!=2)throw std::runtime_error("Expected asset directory");const std::filesystem::path assets(argv[1]);
 int cases=0,materials=0;uint64_t pixels=0,visible=0;double oldMs=0,newMs=0;std::array<bool,7> seen{};
 for(const char* name:{"training4","stoneage1-content","stoneage2","stoneage4","medieval1"}){
  const auto terrain=read(assets/(std::string(name)+".bin")),layers=read(assets/(std::string(name)+"-water-layers.bin"));
  const int width=int(le32(terrain.data()+8)),height=int(le32(terrain.data()+12));const size_t pal=le32(terrain.data()+4)==2?24:16;std::vector<uint32_t> palette;
  for(int i=0;i<256;i++){const auto* p=terrain.data()+pal+i*3;palette.push_back(0xff000000u|(uint32_t(p[0])<<16)|(uint32_t(p[1])<<8)|p[2]);}
  size_t offset=12;if(layers.size()<12||std::memcmp(layers.data(),"TNWL",4))throw std::runtime_error("Invalid layers");
  for(uint32_t n=0;n<le32(layers.data()+8);n++){
   const auto length=le32(layers.data()+offset+4);offset+=8;if(length>layers.size()-offset)throw std::runtime_error("Truncated fixture");const std::vector<uint8_t> bytes(layers.begin()+offset,layers.begin()+offset+length);offset+=length;
   const auto a=reference::decodeWater(bytes,width,height);const auto b=candidate::decodeWater(bytes,width,height);seen.at(a.type)=true;materials++;
   for(const auto size:std::array<std::array<int,2>,3>{{{{640,480}},{{768,480}},{{1536,960}}}}){W=size[0];H=size[1];const int stride=W+8,pitch=stride*4;
    for(size_t focus:std::array<size_t,3>{{0,a.focus.size()/2,a.focus.size()-1}})for(int tick:{0,102,708})for(int edge:{0,1}){
     const int x=a.focus[focus][0]-W/2+(edge?W+25:0),y=a.focus[focus][1]-H/2+(edge?H+25:0);
     std::vector<uint32_t> expected(size_t(stride)*H,0xa7a7a7a7),actual=expected;
     for(int row=0;row<H;row++)for(int col=0;col<W;col++){const int tx=std::clamp(x+col,0,width-1),ty=std::clamp(y+row,0,height-1);const auto index=terrain.at(pal+768+size_t(ty)*width+tx);expected[size_t(row)*stride+col]=actual[size_t(row)*stride+col]=palette[index];}
     std::vector<int> observedOld,observedNew;const std::function<std::array<int,2>(int)> style=[&](int group){return std::array<int,2>{(std::max(0,group)+tick)%12,tick%16};};const std::function<void(int)> oldObserve=[&](int group){observedOld.push_back(group);},newObserve=[&](int group){observedNew.push_back(group);};
     const auto start=std::chrono::steady_clock::now();reference::waterFrame(a,palette,x,y,tick,expected.data(),pitch,&style,&oldObserve);const auto middle=std::chrono::steady_clock::now();candidate::waterFrame(b,palette,x,y,tick,actual.data(),pitch,&style,&newObserve);const auto end=std::chrono::steady_clock::now();
     oldMs+=std::chrono::duration<double,std::milli>(middle-start).count();newMs+=std::chrono::duration<double,std::milli>(end-middle).count();
     if(expected!=actual||observedOld!=observedNew)throw std::runtime_error(std::string("Raster/visibility mismatch: ")+name+" material="+std::to_string(a.type)+" tick="+std::to_string(tick)+" width="+std::to_string(W));
     visible+=observedNew.size();pixels+=expected.size();++cases;
    }
   }
  }
 }
 if(!std::all_of(seen.begin(),seen.end(),[](bool value){return value;}))throw std::runtime_error("Not all original liquid types exercised");
 std::cout<<"{\"cases\":"<<cases<<",\"materialPackages\":"<<materials<<",\"comparedPixelsIncludingPadding\":"<<pixels<<",\"visiblePolygonObservations\":"<<visible<<",\"baselineRasterMs\":"<<oldMs<<",\"candidateRasterMs\":"<<newMs<<",\"allSevenMaterials\":true,\"pixelAndObservationParity\":true}\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
`;
const cpp = path.join(out, 'water-parity.cpp');
const executable = path.join(out, 'water-parity.exe');
fs.writeFileSync(cpp, source);
cp.execFileSync(compiler, [cpp, '-std=c++17', '-O2', '-o', executable], { stdio: 'inherit' });
const result = cp.execFileSync(executable, [assets], {
  encoding: 'utf8',
  env: { ...process.env, PATH: path.dirname(compiler) + path.delimiter + process.env.PATH },
});
const record = { baseline, ...JSON.parse(result) };
fs.writeFileSync(path.join(out, 'result.json'), JSON.stringify(record, null, 2) + '\n');
console.log(JSON.stringify(record));
