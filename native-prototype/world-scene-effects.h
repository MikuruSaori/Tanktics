#pragma once
// Visual-only effect slots never enter component/source identity, contacts,
// resource promotion, selection or pickup. Each owns a reusable sprite slot.
struct SceneEffects {
 struct Frame {int sprite=-1,model=-1,mesh=-1,sourceSprite=-1,x=0,y=0,shade=0;uint16_t drawFlags=0;bool valid=false;PartRotation rotation{};};
 std::vector<ModelEffectProgram> extraPrograms;std::unordered_map<int,int> extraModels;
 const ModelEffectProgram& program(int index)const{return index<int(modelArt.programs.size())?modelArt.programs.at(index):extraPrograms.at(index-int(modelArt.programs.size()));}
 void appendCatalog(const std::vector<ModelEffectProgram>& programs,const PartMeshes& art){for(const auto& p:programs)for(const auto& old:extraPrograms)if(old.selector==p.selector)throw std::runtime_error("Duplicate effect program");const int base=appendPartMeshBank(meshes,art);for(size_t i=0;i<art.parts.size();i++)extraModels.emplace(art.parts[i].model,base+int(i));extraPrograms.insert(extraPrograms.end(),programs.begin(),programs.end());}
 ModelEffects pool;Components& components;PartMeshes& meshes;DestructionEffectData data;SpriteEffectArtwork& spriteArt;GroundEffectArtwork& groundArt;ModelEffectAnimations& modelArt;
 std::array<Frame,ModelEffects::Capacity> frames;std::array<SpriteEffectClock,ModelEffects::Capacity> clocks;std::array<ModelAnimationClock,ModelEffects::Capacity> modelClocks;std::array<int,ModelEffects::Capacity> spriteKinds,meshBindings;std::array<uint16_t,ModelEffects::Capacity> drawFlags{};std::array<bool,ModelEffects::Capacity> spriteClockOwnsLife{};int meshBase=0,groundMeshBase=0,animationMeshBase=0,spriteBase=0,rasterizations=0,spriteConversions=0;
 // Artwork/blend ownership belongs to the level, whose lifetime includes the
 // scene and component caches even after a simulation manager is destroyed.
 SceneEffects(Components& c,PartMeshes& m,Scenery& scene,SpriteEffectArtwork& art,GroundEffectArtwork& ground,ModelEffectAnimations& model):components(c),meshes(m),data(decodeDestructionEffects(destructionEffectBytes(".bin"))),spriteArt(art),groundArt(ground),modelArt(model){
  meshBase=appendPartMeshBank(meshes,decodePartMeshes(destructionEffectBytes("-meshes.bin"),12));for(int era=0;era<4;era++){const auto& d=data.factories[era];const int models[]={d.fragment,d.cap,d.satellite};for(int role=0;role<3;role++)if(meshes.parts[meshBase+era*3+role].model!=models[role])throw std::runtime_error("Mixed scene effect mesh binding");}
  groundMeshBase=appendPartMeshBank(meshes,groundArt.meshes);
  {auto deployment=decodeTankDeploymentArtwork(destructionEffectBytes("-deployment.bin"));appendCatalog({},deployment.meshes);}
  animationMeshBase=appendPartMeshBank(meshes,modelArt.meshes);meshBindings.fill(-1);
  for(auto& f:frames){f.sprite=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});}spriteKinds.fill(-1);spriteBase=int(scene.sprites.size());for(size_t i=0;i<spriteArt.art.sprites.size();i++){auto image=spriteArt.art.sprites[i];image.paletteBlend=spriteArt.operations[i]=='S'?&spriteArt.blend:nullptr;scene.sprites.push_back(std::move(image));}components.artwork.sprites.resize(scene.sprites.size());for(size_t i=0;i<spriteArt.art.sprites.size();i++)components.artwork.sprites[spriteBase+i]=scene.sprites[spriteBase+i];
 }
 int mesh(int model)const{const auto extra=extraModels.find(model);if(extra!=extraModels.end())return extra->second;if(model==896||model==897)return groundMeshBase+model-896;for(int i=0;i<12;i++)if(meshes.parts[meshBase+i].model==model)return meshBase+i;for(size_t i=0;i<modelArt.meshes.parts.size();i++)if(meshes.parts[animationMeshBase+i].model==model)return animationMeshBase+int(i);return -1;}
 // A destroyed body may use an owner-colored mesh instance with the same
 // model ID as another body. Retain its exact binding, not a first-model match.
 int spawnMesh(int binding,uint16_t life=0xffff){if(binding<0||binding>=int(meshes.parts.size()))return -1;const int id=pool.spawn(meshes.parts[binding].model,life);if(id>=0){meshBindings[id]=binding;drawFlags[id]=0;spriteClockOwnsLife[id]=false;spriteKinds[id]=-1;clocks[id]={};modelClocks[id]={};}return id;}
 int spawn(int model,uint16_t life=0xffff){return spawnMesh(mesh(model),life);}
 // 481210 writes a draw-context override.402000 combines it with the
 // original face flags: the sprite path and atlas frame updates remain active.
 bool shadeSpriteTrail(int id){if(id<0||id>=int(ModelEffects::Capacity)||!pool.slots[id].active||spriteKinds[id]!=2)return false;drawFlags[id]=0x8009;return true;}
 //4b1aa0: parent resolver and caller-owned countdown retire this visual.
 int spawnTankDelay(const std::array<int,5120>& sine){const int id=spawn(892);if(id>=0){drawFlags[id]=0x6009;pool.slots[id].flags|=0x200;pool.slots[id].fade=-1;pool.slots[id].increment=modelEffectRotation(0x38,0x133,0,sine,0);pool.slots[id].rotates=true;}return id;}
 int spawnAnimated(int selector,uint16_t life=0xffff){for(size_t i=0;i<modelArt.programs.size()+extraPrograms.size();i++){const auto& p=program(int(i));if(p.selector!=selector)continue;const int id=spawn(p.frames.front()[0],life);if(id>=0)modelClocks[id].start(int(i),p);return id;}return -1;}
 // 420160 selects4009; original textured muzzle faces carry2, so the
 // combined primitive is400b. Keep its texture/coverage before shade and blend.
 bool shadeMuzzle(int id){if(id<0||id>=int(ModelEffects::Capacity)||!pool.slots[id].active||spriteKinds[id]>=0||modelClocks[id].program!=4)return false;drawFlags[id]=0x4009;return true;}
 int spawnSprite(int subtype){if(subtype<0||subtype>=11)return -1;const int id=pool.spawn(623+subtype);if(id>=0){meshBindings[id]=-1;drawFlags[id]=0;spriteClockOwnsLife[id]=true;spriteKinds[id]=subtype;modelClocks[id]={};clocks[id]={};clocks[id].start(spriteArt.programs[subtype]);auto& e=pool.slots[id];e.flags=4;e.update=[this,id](ModelEffect&){if(!clocks[id].active)pool.retire(id);};}return id;}
 // 480b90 creates a type10 model effect: its finite lifetime survives the
 // stopped sprite clock, whose static alias210 matches the first frame621.
 int spawnSheepDeath(){if(spriteArt.programs.size()<12||spriteArt.programs[11].sequence!=93)return -1;const int id=pool.spawn(975,10);if(id>=0){meshBindings[id]=-1;drawFlags[id]=0;spriteClockOwnsLife[id]=false;spriteKinds[id]=11;modelClocks[id]={};clocks[id]={};clocks[id].start(spriteArt.programs[11]);}return id;}
 // Original type0 retires after its sequence0 clock becomes inactive.
 int spawnHeatDistortion(){if(spriteArt.programs.size()<13||spriteArt.programs[12].sequence!=0)return -1;const int id=pool.spawn(622);if(id>=0){meshBindings[id]=-1;drawFlags[id]=0;spriteClockOwnsLife[id]=true;spriteKinds[id]=12;modelClocks[id]={};clocks[id]={};clocks[id].start(spriteArt.programs[12]);auto& e=pool.slots[id];e.flags=4;e.update=[this,id](ModelEffect&){if(!clocks[id].active)pool.retire(id);};}return id;}
 //47a940/47a8c0: droplet type7 and splash type6 retain separate programs.
 int spawnLiquidSprite(int material,bool splash=false){if(material<0||material>6||spriteArt.programs.size()!=27)return -1;const int kind=13+material+(splash?7:0);if(spriteArt.programs[kind].sequence!=23+material+(splash?7:0))return -1;const int id=pool.spawn((splash?639:646)+material);if(id<0)return -1;meshBindings[id]=-1;drawFlags[id]=0;spriteClockOwnsLife[id]=true;spriteKinds[id]=kind;modelClocks[id]={};clocks[id]={};clocks[id].start(spriteArt.programs[kind]);auto& e=pool.slots[id];e.flags=splash?4:0x22;e.update=[this,id](ModelEffect&){if(!clocks[id].active)pool.retire(id);};if(!splash)e.ground=[this,id,material](ModelEffect& particle){const int child=spawnLiquidSprite(material,true);if(child>=0){drawFlags[id]=0x6009;pool.slots[child].position=particle.position;}};return id;}
 int spawnGround(int variant,const std::array<int32_t,3>& origin,int radius,uint16_t life,const std::array<int,5120>& sine,const std::function<int32_t(int32_t,int32_t)>& height){
  // The current512-pixel raster guard covers the actual source factory/base
  // spans (largest radius7.5234375). Refuse wider unsupported patches atomically.
  if(variant<0||variant>1||radius<0||radius>8*65536||!height)return -1;const auto pose=groundEffectPose(height,origin[0],origin[2],radius,sine,meshes.terrainAtan);const int id=spawn(896+variant,life);if(id>=0){auto& e=pool.slots[id];e.position=pose.position;e.rotation=pose.matrix;e.fade=-1;}return id;
 }
 // 425bf0 advances animation before actors;479c40 later sees terminated
 // type3 programs and performs their shared motion/deferred cleanup.
 void animationStep(){for(int id:pool.order)if(pool.slots[id].active){if(spriteKinds[id]>=0)clocks[id].step(spriteArt.programs[spriteKinds[id]]);else if(modelClocks[id].active){auto& clock=modelClocks[id];const auto& p=program(clock.program);clock.step(p);pool.slots[id].model=p.frames[clock.frame][0];}}}
 std::vector<std::pair<double,SceneryInstance>> instances(Scenery& scene){
  std::vector<std::pair<double,SceneryInstance>> out;for(int id:pool.order){const auto& e=pool.slots[id];auto& f=frames[id];if(!e.active)continue;const double x=e.position[0]/65536.0,y=e.position[1]/65536.0,z=e.position[2]/65536.0;const int screenX=int(std::floor((x-z)*24+(components.dimension-1)*24+48)),screenY=int(std::floor((x+z)*12+234-y*(6*7.9289566e-05*65536)));if(spriteKinds[id]>=0&&!clocks[id].active&&spriteClockOwnsLife[id])continue;if(spriteKinds[id]>=0){int sprite=spriteBase+spriteArt.programs[spriteKinds[id]].base+(clocks[id].active?clocks[id].frame:0);if(drawFlags[id]){if(!f.valid||f.sourceSprite!=sprite||f.drawFlags!=drawFlags[id]||f.shade!=e.shade||f.mesh!=-1){auto image=scene.sprites[sprite];const int row=std::clamp(16+int(e.shade),0,31);for(auto& color:image.pixels)color=groundArt.shade[row*256+color];image.paletteBlend=&groundArt.blend;scene.sprites[f.sprite]=image;components.artwork.sprites[f.sprite]=image;f.valid=true;f.sourceSprite=sprite;f.drawFlags=drawFlags[id];f.shade=e.shade;f.mesh=-1;++spriteConversions;}sprite=f.sprite;}const auto& image=scene.sprites[sprite];out.push_back({(x+z)*156+y*128,{screenX-image.width/2,screenY-image.height/2,sprite}});continue;}const int binding=meshBindings[id],model=binding>=0&&binding<int(meshes.parts.size())&&meshes.parts[binding].model==e.model?binding:mesh(e.model);if(model<0)continue;
   if(!f.valid||f.model!=e.model||f.mesh!=model||f.drawFlags!=drawFlags[id]||f.rotation!=e.rotation||f.shade!=e.shade){const bool ground=e.model==896||e.model==897;auto image=rasterPartMesh(meshes,model,0,0,0,{1,1,1},false,512,&e.rotation);if(ground||drawFlags[id]==0x4009||drawFlags[id]==0x6009){const int row=std::clamp(16+int(e.shade),0,31);for(auto& color:image.sprite.pixels)color=groundArt.shade[row*256+color];image.sprite.paletteBlend=ground?&groundArt.blend:drawFlags[id]==0x6009?&spriteArt.blend:&groundArt.muzzleBlend;}scene.sprites[f.sprite]=image.sprite;components.artwork.sprites[f.sprite]=image.sprite;f.x=image.x;f.y=image.y;f.model=e.model;f.mesh=model;f.sourceSprite=-1;f.drawFlags=drawFlags[id];f.rotation=e.rotation;f.shade=e.shade;f.valid=true;++rasterizations;}
   out.push_back({(x+z)*156+y*128,{f.x+screenX,f.y+screenY,f.sprite}});
  }return out;
 }
};
