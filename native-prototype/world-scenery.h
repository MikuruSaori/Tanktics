#pragma once
#include "crash-report.h"
#include <unordered_map>

struct ScenerySprite {int width,height;std::vector<uint8_t> pixels;std::vector<uint8_t> coverage{};const std::vector<uint8_t>* paletteBlend=nullptr;std::vector<int16_t> displacement{};std::vector<int32_t> pixelPaletteMaps{};std::vector<std::array<uint8_t,256>> paletteMaps{};};
struct SceneryInstance {int x,y,sprite;};
struct Scenery {std::vector<ScenerySprite> sprites;std::vector<SceneryInstance> instances;struct ColorOverride{SceneryInstance pose;std::array<uint8_t,256> colors;};std::vector<ColorOverride> colorOverrides;};
int switchBlinkFrame(Uint64 elapsedMs){return int((elapsedMs/(3*49))%2);}
Scenery decodeScenery(const std::vector<uint8_t>& b,int worldWidth,int worldHeight){
 if(b.size()<16||std::memcmp(b.data(),"TNSC",4))throw std::runtime_error("Invalid scenery header");
 const uint32_t version=le32(b.data()+4);if(version!=1&&version!=2)throw std::runtime_error("Invalid scenery version");
 const uint32_t sprites=le32(b.data()+8),count=le32(b.data()+12);
 if(!sprites||sprites>215||count>512||b.size()<16+size_t(sprites)*16+size_t(count)*12)throw std::runtime_error("Invalid scenery counts");
 const size_t records=16+size_t(sprites)*16,body=records+size_t(count)*12;size_t expected=0;Scenery out;
 for(uint32_t i=0;i<sprites;i++){
  const auto* p=b.data()+16+size_t(i)*16;const uint32_t w=le32(p),h=le32(p+4),offset=le32(p+8),length=le32(p+12);
  const size_t area=size_t(w)*h;
  if(!w||w>256||!h||h>256||length!=area*(version==2?2:1)||offset!=expected||length>b.size()-body-expected)throw std::runtime_error("Invalid scenery sprite span");
  ScenerySprite s{int(w),int(h),std::vector<uint8_t>(b.begin()+body+offset,b.begin()+body+offset+area)};
  if(version==2){s.coverage.assign(b.begin()+body+offset+area,b.begin()+body+offset+length);if(std::any_of(s.coverage.begin(),s.coverage.end(),[](uint8_t v){return v>1;}))throw std::runtime_error("Invalid scenery coverage");}
  out.sprites.push_back(std::move(s));expected+=length;
 }
 if(body+expected!=b.size())throw std::runtime_error("Trailing scenery data");
 for(uint32_t i=0;i<count;i++){
  const auto* p=b.data()+records+size_t(i)*12;const int32_t x=int32_t(le32(p)),y=int32_t(le32(p+4));const uint32_t sprite=le32(p+8);
  if(sprite>=sprites||x< -256||y< -256||x>=worldWidth||y>=worldHeight)throw std::runtime_error("Invalid scenery instance");
  out.instances.push_back({int(x),int(y),int(sprite)});
 }return out;
}
Scenery loadScenery(const World& world,const std::string& name="training1"){
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/"+name+"-scenery.bin",std::ios::binary);
 if(!f)throw std::runtime_error("Missing scenery asset; run build-world.ps1");
 return decodeScenery(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world.w,world.h);
}
Scenery loadIdle(const World& world,const char* layer){
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-idle-"+layer+".bin",std::ios::binary);
 if(!f)throw std::runtime_error("Missing idle assets; run build-world.ps1");
 return decodeScenery(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world.w,world.h);
}
// Original4613fe stages the complete displacement sprite before copying back.
// Its atlas encodes signed offsets in the736-byte indexed source framebuffer.
// Native RGB has no original offscreen gutter: refuse any unavailable sample.
bool sceneryDistortion(const ScenerySprite& s,int x,int y,void* pixels,int pitch){
 if(s.width<=0||s.height<=0||s.displacement.size()!=size_t(s.width)*s.height){if(gameplayCosmeticOmission("displacement-sprite","Invalid displacement sprite"))return false;throw std::runtime_error("Invalid displacement sprite");}if(x<0||y<0||x+2*s.width>=W||y+s.height>=H)return false;std::vector<uint32_t> staged(s.displacement.size());
 for(int row=0;row<s.height;row++)for(int column=0;column<s.width;column++){const size_t at=size_t(row)*s.width+column;const auto offset=NativeRasterDisplacement::decode(s.displacement[at]);const int sampleX=x+column+offset[0],sampleY=y+row+offset[1];if(sampleX<0||sampleX>=W||sampleY<0||sampleY>=H)return false;const auto* source=reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(pixels)+size_t(sampleY)*pitch);staged[at]=source[sampleX];}
 for(int row=0;row<s.height;row++){auto* target=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(y+row)*pitch);std::copy_n(staged.data()+size_t(row)*s.width,s.width,target+x);}return true;
}
void sceneryFrame(const Scenery& scene,const std::vector<uint32_t>& palette,int cameraX,int cameraY,void* pixels,int pitch,const std::vector<SceneryInstance>* displayInstances=nullptr,const std::function<void(const SceneryInstance&)>& beforeInstance={},std::vector<uint8_t>* uiCoverage=nullptr){
 if(uiCoverage&&uiCoverage->size()!=size_t(W)*H)throw std::runtime_error("Invalid UI scenery coverage surface");
 std::unordered_map<uint32_t,uint8_t> indices;const auto& instances=displayInstances?*displayInstances:scene.instances;size_t ordinal=0;
 for(const auto& o:instances){const auto& original=ordinal<scene.instances.size()?scene.instances[ordinal]:o;const std::array<uint8_t,256>* remap=nullptr;for(const auto& entry:scene.colorOverrides)if(entry.pose.sprite==original.sprite&&entry.pose.x==original.x&&entry.pose.y==original.y){remap=&entry.colors;break;}if(beforeInstance)beforeInstance(original);++ordinal;const auto& s=scene.sprites[o.sprite];const auto color=[&](uint8_t value){return palette[remap?(*remap)[value]:value];};const int dx=o.x-cameraX,dy=o.y-cameraY;if(!s.displacement.empty()){sceneryDistortion(s,dx,dy,pixels,pitch);continue;}
  if(!s.pixelPaletteMaps.empty()&&(s.pixelPaletteMaps.size()!=size_t(s.width)*s.height||s.paletteBlend))throw std::runtime_error("Invalid scenery pixel palette maps");
  if((s.paletteBlend||!s.paletteMaps.empty())&&indices.empty()){if(s.paletteBlend&&s.paletteBlend->size()!=65536)throw std::runtime_error("Invalid scenery blend table");for(size_t i=0;i<palette.size();i++)indices.emplace(palette[i],uint8_t(i));}
  for(int y=std::max(0,-dy);y<std::min(s.height,H-dy);y++){
   auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(y+dy)*pitch);
   for(int x=std::max(0,-dx);x<std::min(s.width,W-dx);x++){const size_t k=size_t(y)*s.width+x;const uint8_t value=s.pixels[k];if(s.coverage.empty()?value:s.coverage[k]){if(uiCoverage)(*uiCoverage)[size_t(y+dy)*W+x+dx]=2;if(!s.pixelPaletteMaps.empty()&&s.pixelPaletteMaps[k]>=0){const auto background=indices.find(row[x+dx]);if(background==indices.end())throw std::runtime_error("Non-indexed background in scenery polygon blend");row[x+dx]=color(s.paletteMaps.at(size_t(s.pixelPaletteMaps[k]))[background->second]);}else if(s.paletteBlend){const auto background=indices.find(row[x+dx]);if(background==indices.end())throw std::runtime_error("Non-indexed background in scenery blend");row[x+dx]=color(s.paletteBlend->at((size_t(value)<<8)|background->second));}else row[x+dx]=color(value);}}
  }
 }
}
