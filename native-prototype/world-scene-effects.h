#pragma once
// Visual-only effect slots never enter component/source identity, contacts,
// resource promotion, selection or pickup. Each owns a reusable sprite slot.
struct SceneModelEffects {
 struct Frame {int sprite=-1,model=-1,x=0,y=0;bool valid=false;PartRotation rotation{};};
 ModelEffects pool;Components& components;PartMeshes& meshes;DestructionEffectData data;
 std::array<Frame,256> frames;int meshBase=0,rasterizations=0;
 SceneModelEffects(Components& c,PartMeshes& m,Scenery& scene):components(c),meshes(m),data(decodeDestructionEffects(destructionEffectBytes(".bin"))){
  meshBase=appendPartMeshBank(meshes,decodePartMeshes(destructionEffectBytes("-meshes.bin"),12));for(int era=0;era<4;era++){const auto& d=data.factories[era];const int models[]={d.fragment,d.cap,d.satellite};for(int role=0;role<3;role++)if(meshes.parts[meshBase+era*3+role].model!=models[role])throw std::runtime_error("Mixed scene effect mesh binding");}
  for(auto& f:frames){f.sprite=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});}components.artwork.sprites.resize(scene.sprites.size());
 }
 int mesh(int model)const{for(int i=0;i<12;i++)if(meshes.parts[meshBase+i].model==model)return meshBase+i;return -1;}
 int spawn(int model,uint16_t life=0xffff){return mesh(model)<0?-1:pool.spawn(model,life);}
 std::vector<std::pair<double,SceneryInstance>> instances(Scenery& scene){
  std::vector<std::pair<double,SceneryInstance>> out;for(int id:pool.order){const auto& e=pool.slots[id];auto& f=frames[id];if(!e.active)continue;const int model=mesh(e.model);if(model<0)continue;
   if(!f.valid||f.model!=e.model||f.rotation!=e.rotation){const auto image=rasterPartMesh(meshes,model,0,0,0,{1,1,1},false,256,&e.rotation);scene.sprites[f.sprite]=image.sprite;components.artwork.sprites[f.sprite]=image.sprite;f.x=image.x;f.y=image.y;f.model=e.model;f.rotation=e.rotation;f.valid=true;++rasterizations;}
   const double x=e.position[0]/65536.0,y=e.position[1]/65536.0,z=e.position[2]/65536.0;out.push_back({(x+z)*156+y*128,{f.x+int(std::floor((x-z)*24+(components.dimension-1)*24+48)),f.y+int(std::floor((x+z)*12+234-y*(6*7.9289566e-05*65536))),f.sprite}});
  }return out;
 }
};
