#pragma once
// Source-bound read-only production view. It never constructs gameplay bodies.
struct FactorySidebar {
 GameplaySidebar art=loadGameplaySidebar();
 std::vector<PartMeshImage> icons;
 explicit FactorySidebar(const PartMeshes& meshes,const std::vector<FactoryOutput>& definitions){
  // Reuse native model rasterization; source46c290 has a separate small-model
  // projection. Half-scale is a portable presentation adapter, not pixel parity.
  for(const auto& d:definitions)icons.push_back(rasterPartMesh(meshes,d.mesh,0,0,0,{.5,.5,.5}));
 }
 void camera(Camera& c)const{c.left=168;c.top=8;c.right=632;c.bottom=472;}
 void draw(const FactoryProduction* factory,const std::vector<FactoryOutput>& definitions,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  SidebarReadouts values;if(factory){values.stock=uint16_t(factory->stock);values.production=factory->meter;}art.draw(palette,pixels,pitch,values);if(!factory)return;
  const auto& window=art.image(13);const auto queue=factory->preview();
  for(size_t i=0;i<queue.size();i++){
   const auto& order=queue[i];const int kind=order[1]==0?order[2]:-1,variant=order[1]==0?order[3]:order[2];
   const auto found=std::find_if(definitions.begin(),definitions.end(),[&](const auto& d){return d.type==order[1]&&d.kind==kind&&d.variant==variant;});
   if(found==definitions.end())continue;const auto& im=icons.at(size_t(found-definitions.begin()));
   // 46c380: ten entries at18-pixel steps, next item at the bottom.
   const int centerX=window.x+window.width/2,centerY=window.y+window.height-36+window.width/2-int(i)*18;
   for(int y=0;y<im.sprite.height;y++)for(int x=0;x<im.sprite.width;x++){
    const int dx=centerX+im.x+x,dy=centerY+im.y+y;const size_t at=size_t(y)*im.sprite.width+x;
    if(dx<window.x||dx>=window.x+window.width||dy<window.y||dy>=window.y+window.height||!im.sprite.coverage[at])continue;
    reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+dy*pitch)[dx]=palette[im.sprite.pixels[at]];
   }
  }
 }
};
