#pragma once
// Source-bound read-only production view. It never constructs gameplay bodies.
struct FactorySidebarModel {uint16_t model=0;bool radar=false,solidShield=false;};
struct FactorySidebar {
 using NativeQueue=std::function<bool(const std::vector<FactorySidebarModel>&,const GameplaySidebar&,ScenerySprite&)>;
 struct Inspection {bool line=true;int background=0;const ScenerySprite* model=nullptr;const NativeInspectionHealthReadout* health=nullptr;};
 NativeQueue nativeQueue;
 GameplaySidebar art;
 std::vector<PartMeshImage> icons;
 explicit FactorySidebar(const PartMeshes& meshes,const std::vector<FactoryOutput>& definitions,const PowerupArtwork* powerups=nullptr,NativeQueue native={},int era=0):nativeQueue(std::move(native)),art(loadGameplaySidebar(era)){
  if(nativeQueue)return;
  // Reuse native model rasterization; source46c290 has a separate small-model
  // projection. Half-scale is a portable presentation adapter, not pixel parity.
  for(const auto& d:definitions){if(d.type!=20||!powerups){icons.push_back(rasterPartMesh(meshes,d.mesh,0,0,0,{.5,.5,.5}));continue;}
   const auto& source=powerups->art.sprites.at(powerups->frame(d.variant,0));PartMeshImage im;im.sprite.width=(source.width+1)/2;im.sprite.height=(source.height+1)/2;im.x=-im.sprite.width/2;im.y=-(im.sprite.height+1)/2;im.sprite.pixels.resize(size_t(im.sprite.width)*im.sprite.height);im.sprite.coverage.resize(im.sprite.pixels.size());
   for(int y=0;y<im.sprite.height;y++)for(int x=0;x<im.sprite.width;x++){const size_t from=size_t(y*2)*source.width+x*2,to=size_t(y)*im.sprite.width+x;im.sprite.pixels[to]=source.pixels[from];im.sprite.coverage[to]=source.coverage[from];}icons.push_back(std::move(im));
  }
 }
 void camera(Camera& c)const{c.left=168;c.top=8;c.right=W-8;c.bottom=H-8;}
 void draw(const FactoryProduction* factory,const std::vector<FactoryOutput>& definitions,const std::vector<uint32_t>& palette,void* pixels,int pitch,const FactoryHealth* health=nullptr,int carriedHealth=-1,int controlGroup=-1,const Inspection* inspection=nullptr,const NativeCarriedHealthReadout* nativeCarried=nullptr)const{
  SidebarReadouts values;values.carriedHealth=carriedHealth;values.nativeCarried=nativeCarried;values.controlGroup=controlGroup;if(factory){if(!inspection||inspection->line)values.stock=uint16_t(factory->stock);values.production=factory->meter;if(health&&health->known())values.partomaticHealth=health->children[FactoryHealth::Intake].value;}values.inspectionBackground=inspection&&!inspection->line?inspection->background:0;art.draw(palette,pixels,pitch,values);
  if(inspection&&!inspection->line){drawInspection(*inspection,palette,pixels,pitch);return;}if(!factory)return;
  drawQueue(factory->preview(),definitions,palette,pixels,pitch);
 }
 void drawInspection(const Inspection& inspection,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  if(inspection.model){
   const auto& image=*inspection.model;const auto& box=art.image(13);
   if(image.width!=box.width||image.height!=box.height||image.pixels.size()!=size_t(box.width)*box.height||
      image.coverage.size()!=image.pixels.size())throw std::runtime_error("Invalid native HEALTH widget");
   for(int y=0;y<box.height;y++){
    auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(box.y+y)*pitch);
    for(int x=0;x<box.width;x++){
     const size_t at=size_t(y)*box.width+x;
     if(image.coverage[at])row[box.x+x]=palette[image.pixels[at]];
    }
   }
  }
  if(inspection.health&&!art.drawNativeInspectionHealth(*inspection.health,palette,pixels,pitch))
   throw std::runtime_error("Invalid native HEALTH bars");
 }
 void drawQueue(const std::vector<FactoryOrder>& queue,const std::vector<FactoryOutput>& definitions,
                const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  const auto& window=art.image(13);
  if(nativeQueue){std::vector<FactorySidebarModel> requests;for(const auto& order:queue){const int kind=order[1]==0?order[2]:-1,variant=order[1]==0?order[3]:order[2];const auto found=std::find_if(definitions.begin(),definitions.end(),[&](const auto& d){return d.type==order[1]&&d.kind==kind&&d.variant==variant;});if(found==definitions.end())throw std::runtime_error("Unmapped native production preview descriptor");requests.push_back({uint16_t(found->model),found->kind==3,found->type==20&&found->variant==7});}
   ScenerySprite image;if(!nativeQueue(requests,art,image)||image.width!=window.width||image.height!=window.height||image.pixels.size()!=size_t(window.width)*window.height||image.coverage.size()!=image.pixels.size())throw std::runtime_error("Native production preview rendering unavailable");
   for(int y=0;y<window.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(window.y+y)*pitch);for(int x=0;x<window.width;x++){const size_t at=size_t(y)*window.width+x;if(image.coverage[at])row[window.x+x]=palette[image.pixels[at]];}}return;
  }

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
