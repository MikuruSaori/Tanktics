#pragma once

struct ScenerySprite {int width,height;std::vector<uint8_t> pixels;};
struct SceneryInstance {int x,y,sprite;};
struct Scenery {std::vector<ScenerySprite> sprites;std::vector<SceneryInstance> instances;};
Scenery decodeScenery(const std::vector<uint8_t>& b,int worldWidth,int worldHeight){
 if(b.size()<16||std::memcmp(b.data(),"TNSC",4)||le32(b.data()+4)!=1)throw std::runtime_error("Invalid scenery header");
 const uint32_t sprites=le32(b.data()+8),count=le32(b.data()+12);
 if(!sprites||sprites>215||count>512||b.size()<16+size_t(sprites)*16+size_t(count)*12)throw std::runtime_error("Invalid scenery counts");
 const size_t records=16+size_t(sprites)*16,body=records+size_t(count)*12;size_t expected=0;Scenery out;
 for(uint32_t i=0;i<sprites;i++){
  const auto* p=b.data()+16+size_t(i)*16;const uint32_t w=le32(p),h=le32(p+4),offset=le32(p+8),length=le32(p+12);
  if(!w||w>256||!h||h>256||length!=size_t(w)*h||offset!=expected||length>b.size()-body-expected)throw std::runtime_error("Invalid scenery sprite span");
  out.sprites.push_back({int(w),int(h),std::vector<uint8_t>(b.begin()+body+offset,b.begin()+body+offset+length)});expected+=length;
 }
 if(body+expected!=b.size())throw std::runtime_error("Trailing scenery data");
 for(uint32_t i=0;i<count;i++){
  const auto* p=b.data()+records+size_t(i)*12;const int32_t x=int32_t(le32(p)),y=int32_t(le32(p+4));const uint32_t sprite=le32(p+8);
  if(sprite>=sprites||x< -256||y< -256||x>=worldWidth||y>=worldHeight)throw std::runtime_error("Invalid scenery instance");
  out.instances.push_back({int(x),int(y),int(sprite)});
 }return out;
}
Scenery loadScenery(const World& world){
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-scenery.bin",std::ios::binary);
 if(!f)throw std::runtime_error("Missing scenery asset; run build-world.ps1");
 return decodeScenery(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world.w,world.h);
}
Scenery loadIdle(const World& world,const char* layer){
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-idle-"+layer+".bin",std::ios::binary);
 if(!f)throw std::runtime_error("Missing idle assets; run build-world.ps1");
 return decodeScenery(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world.w,world.h);
}
void sceneryFrame(const Scenery& scene,const std::vector<uint32_t>& palette,int cameraX,int cameraY,void* pixels,int pitch){
 for(const auto& o:scene.instances){const auto& s=scene.sprites[o.sprite];const int dx=o.x-cameraX,dy=o.y-cameraY;
  for(int y=std::max(0,-dy);y<std::min(s.height,H-dy);y++){
   auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(y+dy)*pitch);
   for(int x=std::max(0,-dx);x<std::min(s.width,W-dx);x++){const uint8_t value=s.pixels[size_t(y)*s.width+x];if(value)row[x+dx]=palette[value];}
  }
 }
}
