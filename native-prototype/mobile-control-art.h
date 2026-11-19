#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace { namespace MobileControlArt {
struct ScenerySprite {int width,height;std::vector<uint8_t> pixels,coverage;};
uint32_t le32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
#include "world-part-meshes.h"
inline std::vector<uint8_t> read(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
inline SDL_Texture* attack(SDL_Renderer* renderer,const std::filesystem::path& assetRoot){try{
 const auto root=assetRoot.parent_path()/"bin/world-assets";const auto bytes=read(root/"training1-command-markers.bin"),terrain=read(root/"training1.bin");
 if(bytes.size()<32||std::memcmp(bytes.data(),"TNCM",4)||le32(bytes.data()+4)!=1)throw std::runtime_error("Missing command marker artwork");const size_t size=le32(bytes.data()+8);if(size>bytes.size()-32)throw std::runtime_error("Invalid marker meshes");auto meshes=decodePartMeshes(std::vector<uint8_t>(bytes.begin()+32,bytes.begin()+32+size),14);size_t at=32+size;int model=-1;
 for(int i=0;i<8;i++){if(at+12>bytes.size())throw std::runtime_error("Invalid marker sequence");const int selector=int(le32(bytes.data()+at)),count=int(le32(bytes.data()+at+8));at+=12;if(count<1||count>10||at+size_t(count)*8>bytes.size())throw std::runtime_error("Invalid marker frame");if(selector==0x4012)model=int(le32(bytes.data()+at));at+=size_t(count)*8;}
 if(model!=670||at+14>bytes.size()||terrain.size()<792||std::memcmp(terrain.data(),"TNKW",4))throw std::runtime_error("Mixed original attack artwork");const auto red=bytes[at+1];for(auto& face:meshes.parts.at(model-663).faces)if(face.color==102)face.color=red;const auto art=rasterPartMesh(meshes,model-663,0,0,0);const size_t palette=le32(terrain.data()+4)==2?24:16;
 auto* surface=SDL_CreateSurface(art.sprite.width,art.sprite.height,SDL_PIXELFORMAT_RGBA32);if(!surface)return nullptr;for(int y=0;y<surface->h;y++)for(int x=0;x<surface->w;x++){const auto i=size_t(y)*surface->w+x;const auto index=art.sprite.pixels[i];auto* out=static_cast<uint8_t*>(surface->pixels)+y*surface->pitch+x*4;for(int c=0;c<3;c++)out[c]=terrain[palette+index*3+c];out[3]=art.sprite.coverage[i]?255:0;}auto* texture=SDL_CreateTextureFromSurface(renderer,surface);SDL_DestroySurface(surface);if(texture){SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);}return texture;
 }catch(const std::exception& e){SDL_Log("Mobile attack button artwork unavailable: %s",e.what());return nullptr;}}
}

}
