#pragma once
#include <cstdint>
#include <cstddef>
#include <algorithm>
#include <functional>
#include <array>

namespace tanktics {
// Capacity hint only: folded/masked rasters still append every original job.
inline std::size_t pixelJobReserveHint(int64_t width,int64_t height){
 if(width<=0||height<=0)return 0;
 constexpr int64_t cap=2048;
 return std::size_t(std::min(cap,std::min(width,cap)*std::min(height,cap)));
}

struct PixelReadResources {
 std::function<bool(uint16_t,uint32_t,uint8_t&)> texture;
 std::function<bool(uint8_t,uint16_t,uint8_t&)> palette;
 // Optional immutable page views, valid for one packet preparation call.
 std::function<bool(uint16_t,uint16_t,const uint8_t*&)> texturePage;
 std::function<bool(uint8_t,uint8_t,const uint8_t*&)> palettePage;
};
class PacketPixelReader {
 const PixelReadResources& resources;
 uint64_t textureKey=UINT64_MAX;uint16_t paletteKey=UINT16_MAX;
 const uint8_t* textureBytes=nullptr;const uint8_t* paletteBytes=nullptr;
public:
 explicit PacketPixelReader(const PixelReadResources& source):resources(source){}
 PacketPixelReader(PixelReadResources&&)=delete;
 bool texture(uint16_t id,uint32_t offset,uint8_t& out){
  if(!resources.texturePage)return resources.texture&&resources.texture(id,offset,out);
  const uint16_t delta=uint16_t(offset>>16);const uint64_t key=(uint64_t(id)<<16)|delta;
  if(key!=textureKey){const uint8_t* bytes=nullptr;if(!resources.texturePage(id,delta,bytes)||!bytes)return false;textureBytes=bytes;textureKey=key;}
  out=textureBytes[offset&65535u];return true;
 }
 bool palette(uint8_t bank,uint16_t offset,uint8_t& out){
  if(!resources.palettePage)return resources.palette&&resources.palette(bank,offset,out);
  const uint8_t group=uint8_t(offset>>13);const uint16_t key=uint16_t(bank)*8+group;
  if(key!=paletteKey){const uint8_t* bytes=nullptr;if(!resources.palettePage(bank,group,bytes)||!bytes)return false;paletteBytes=bytes;paletteKey=key;}
  out=paletteBytes[offset&8191u];return true;
 }
 // Normal packet pages are immutable for the preparation call; rows are
 // aligned 256-byte slices of one admitted 8KiB page. Keep byte callbacks
 // in their original order when no contiguous view was supplied.
 bool paletteRow(uint8_t bank,uint8_t row,std::array<uint8_t,256>& out){
  const uint16_t start=uint16_t(row)<<8;
  if(resources.palettePage){uint8_t first;if(!palette(bank,start,first))return false;std::copy_n(paletteBytes+(start&8191u),256,out.data());return true;}
  for(unsigned i=0;i<256;++i)if(!palette(bank,uint16_t(start|i),out[i]))return false;return true;
 }

};
}
