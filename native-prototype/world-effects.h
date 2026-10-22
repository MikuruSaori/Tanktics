#pragma once
// Unbound model-effect core: 479d60, 47b110, 479cd0,
// 479b30/479bb0/479ad0 and deferred479c50 cleanup. Explicit47b110
// parent resolvers copy the actor world pose before local rotation/lifetime.
// 483bd0 mode2 uses full16-bit float products to build the initial increment;
// 47e2e0 then composes each live matrix with arithmetic8-bit shifted products.
PartRotation modelEffectRotation(int pitch,int yaw,int roll,const std::array<int,5120>& sine){
 const int sx=sine[pitch&4095],cx=sine[(pitch&4095)+1024],sy=sine[yaw&4095],cy=sine[(yaw&4095)+1024],sz=sine[roll&4095],cz=sine[(roll&4095)+1024];
 const PartRotation x{{{{65536,0,0}},{{0,cx,-sx}},{{0,sx,cx}}}},y{{{{cy,0,sy}},{{0,65536,0}},{{-sy,0,cy}}}},z{{{{cz,-sz,0}},{{sz,cz,0}},{{0,0,65536}}}};
 auto product=[](const PartRotation& a,const PartRotation& b){PartRotation out{};for(int row=0;row<3;row++)for(int column=0;column<3;column++)for(int k=0;k<3;k++)out[row][column]+=int(std::trunc(float(float(a[row][k])*float(b[k][column]))/65536.0f));return out;};return product(product(z,x),y);
}
struct ModelEffect {
 bool active=false;int model=-1;uint16_t flags=0x14,life=0xffff;
 int8_t shade=0,fade=0;
 std::array<int32_t,3> position{},velocity{};
 PartRotation rotation=partRotation(0,0,0),increment=partRotation(0,0,0);bool rotates=false;
 std::function<bool(ModelEffect&)> parent;
 std::function<void(ModelEffect&)> update,ground,removed;
 static int32_t add(int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));}
};
struct ModelEffects {
 // 47acc0 initializes the original shared transient pool to0x390 slots.
 static constexpr size_t Capacity=912;
 std::array<ModelEffect,Capacity> slots;std::vector<int> order,pending;
 int spawn(int model,uint16_t life=0xffff){if(model<0)return -1;for(size_t i=0;i<slots.size();i++)if(!slots[i].active){slots[i]={};slots[i].active=true;slots[i].model=model;slots[i].life=life;order.insert(order.begin(),int(i));return int(i);}return -1;}
 bool retire(int id){if(id<0||id>=int(slots.size())||!slots[id].active||(slots[id].flags&0x100))return false;slots[id].flags|=0x100;pending.push_back(id);return true;}
 void step(const std::function<int32_t(int32_t,int32_t)>& height,int baselineShade=16){
  // New effects join the head of the original active list; they start updating
  // on the next pass. Fixed slots also keep callback references stable.
  const auto active=order;for(int id:active){auto& e=slots[id];if(!e.active)continue;
   //47b110 queues invalid parents but completes this effect pass.
   if(e.parent&&!e.parent(e))retire(id);
   if(e.rotates)e.rotation=multiplyPartRotation(e.rotation,e.increment);
   if(e.life!=0xffff){if(e.life)--e.life;else if(e.fade){const auto next=int8_t(uint8_t(uint8_t(e.shade)+uint8_t(e.fade)));const int row=int(next)+baselineShade;if(row>=0&&row<=31)e.shade=next;else e.fade=0;}else retire(id);}
   if(e.update)e.update(e);
   // Queued (0x100) is distinct from motion suppression (0x80): even a
   // lifetime-expired effect completes its final motion before deferred death.
   if(e.flags&0x80)continue;
   if(!(e.flags&0x10))for(auto& v:e.velocity)v=int32_t(std::nearbyint(float(v)*0.9750061f));
   if(!(e.flags&4))e.velocity[1]=ModelEffect::add(e.velocity[1],-8192);
   for(int a=0;a<3;a++)e.position[a]=ModelEffect::add(e.position[a],e.velocity[a]);
   if((e.flags&2)&&height){const auto y=height(e.position[0],e.position[2]);if(e.position[1]<y){e.position[1]=y;if(e.ground)e.ground(e);if(e.flags&0x20)retire(id);else e.velocity[1]=int32_t(0u-uint32_t(e.velocity[1]));}}
  }
 }
 void flush(){while(!pending.empty()){const int id=pending.back();pending.pop_back();auto& e=slots[id];if(!e.active)continue;if(e.removed)e.removed(e);e={};order.erase(std::remove(order.begin(),order.end(),id),order.end());}}
};
struct FactoryEffectDefinition {int fragment=-1,cap=-1,satellite=-1,variant=-1;};
struct DestructionEffectData {std::array<FactoryEffectDefinition,4> factories;};
std::vector<uint8_t> destructionEffectBytes(const char* suffix){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-destruction-effects"+suffix,std::ios::binary);if(!f)throw std::runtime_error("Missing original destruction effects; run prepare-destruction-effects.cjs");return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});}
DestructionEffectData decodeDestructionEffects(const std::vector<uint8_t>& b){
 if(b.size()!=100||std::memcmp(b.data(),"TNDE",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=4||le32(b.data()+12)!=12||le32(b.data()+16)!=20)throw std::runtime_error("Invalid original destruction-effect catalog");DestructionEffectData out;const int expected[4][4]={{133,127,128,4},{282,276,277,0x1001},{421,415,416,0x2001},{558,552,553,0x3000}};
 for(int era=0;era<4;era++){const auto p=b.data()+20+era*20;if(le32(p)!=uint32_t(era))throw std::runtime_error("Mixed factory effect era");for(int k=0;k<4;k++)if(le32(p+4+k*4)!=uint32_t(expected[era][k]))throw std::runtime_error("Mixed original factory effect binding");out.factories[era]={expected[era][0],expected[era][1],expected[era][2],expected[era][3]};}return out;
}
struct TankDeploymentArtwork {PartMeshes meshes;uint16_t drawFlags=0;};
TankDeploymentArtwork decodeTankDeploymentArtwork(const std::vector<uint8_t>& bytes){if(bytes.size()<20||std::memcmp(bytes.data(),"TNDV",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=892||le32(bytes.data()+12)!=0x6009||le32(bytes.data()+16)!=bytes.size()-20)throw std::runtime_error("Invalid original tank deployment artwork");TankDeploymentArtwork out;out.drawFlags=uint16_t(le32(bytes.data()+12));out.meshes=decodePartMeshes(std::vector<uint8_t>(bytes.begin()+20,bytes.end()),1);const auto& part=out.meshes.parts[0];if(part.model!=892||part.vertices.size()!=24||part.faces.size()!=12)throw std::runtime_error("Mixed original tank deployment model");return out;}
void modelEffectParentTests();
void modelEffectTests(){
 modelEffectParentTests();
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};ModelEffects pool;const int id=pool.spawn(133,2);auto& e=pool.slots[id];e.velocity={65536,0,-32768};int updated=0,removed=0;e.update=[&](auto&){++updated;};e.removed=[&](auto&){++removed;};pool.step({});check(e.life==1&&e.position==std::array<int32_t,3>{65536,0,-32768},"Default model effect translates without damping or gravity");pool.step({});check(e.life==0&&e.active&&pool.pending.empty(),"Finite lifetime reaches zero before requesting death");pool.step({});check(updated==3&&e.active&&(e.flags&0x100)&&e.position[0]==3*65536,"Expired model completes callback and motion before deferred cleanup");check(!pool.retire(id)&&removed==0,"Repeated queued retirement cannot duplicate the death callback");pool.flush();check(removed==1&&!e.active&&pool.order.empty(),"Deferred model cleanup invokes death exactly once");pool.flush();check(removed==1,"Empty cleanup cannot repeat death");
 const int next=pool.spawn(127);check(next==id&&!pool.slots[next].parent&&!pool.slots[next].update&&!pool.slots[next].removed&&pool.slots[next].flags==0x14,"Reused slot clears callbacks, flags and stale state");auto& n=pool.slots[next];n.flags=0;n.velocity={65536,65536,-65536};pool.step({});check(n.velocity==std::array<int32_t,3>{63898,55706,-63898}&&n.position==n.velocity&&n.life==0xffff,"Original float damping precedes8192 gravity and fixed-point translation");n.flags=4;n.velocity={1,3,-3};pool.step({});check(n.velocity==std::array<int32_t,3>{1,3,-3},"Original FISTP damping rounds signed fractional products instead of truncating them");n.flags=0x80;const auto pos=n.position,vel=n.velocity;n.update=[&](auto&){++updated;};pool.step({});check(updated==4&&n.position==pos&&n.velocity==vel,"Motion-suppressed effects still run their update callback");
 n.update={};n.flags=0x16;n.position={0,1,0};n.velocity={0,-2,0};int ground=0;n.ground=[&](auto& effect){++ground;check(effect.position[1]==0,"Ground callback receives clamped position");};pool.step([](int32_t,int32_t){return 0;});check(ground==1&&n.velocity[1]==2&&pool.pending.empty(),"Terrain model bounces after callback without implicit removal");n.flags=0x36;n.position[1]=1;n.velocity[1]=-2;pool.step([](int32_t,int32_t){return 0;});check(ground==2&&(n.flags&0x100)&&n.velocity[1]==-2,"Terrain-removal flag queues death without a bounce");pool.flush();
 const int parent=pool.spawn(133,0);int child=-1;pool.slots[parent].update=[&](auto&){child=pool.spawn(127,1);};pool.slots[parent].removed=[&](auto&){check(pool.slots[parent].active,"Dying slot is reserved during its removal callback");};pool.step({});check(child>=0&&child!=parent&&pool.slots[child].life==1,"Callback-created effect waits until the next update pass");pool.flush();check(!pool.slots[parent].active&&pool.slots[child].active,"Child effect survives the spawning effect's cleanup");pool.step({});check(pool.slots[child].life==0,"New effect joins the next pass normally");pool.retire(child);pool.flush();
 for(size_t i=0;i<pool.slots.size();i++)check(pool.spawn(133)>=0,"Original912-slot effect pool admits each independent slot");const auto order=pool.order;check(pool.spawn(133)<0&&pool.order==order,"Pool exhaustion refuses allocation without disturbing live effects");check(!pool.retire(-1)&&!pool.retire(int(ModelEffects::Capacity))&&pool.spawn(-1)<0,"Invalid effects cannot index or mutate the pool");
 std::cout<<checks<<" shared model-effect lifecycle and motion checks passed\n";
}
void modelEffectParentTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};ModelEffects pool;const int id=pool.spawn(892);auto& e=pool.slots[id];const auto identity=partRotation(0,0,0),parentRotation=partRotation(0,1024,0),increment=partRotation(1024,0,0);std::array<int32_t,3> point{65536,2*65536,-3*65536};bool live=true;uint64_t generation=5;const uint64_t captured=generation;int resolutions=0,removed=0,updated=0;e.parent=[&](ModelEffect& effect){++resolutions;if(!live||generation!=captured)return false;effect.position=point;effect.rotation=parentRotation;return true;};e.rotates=true;e.increment=increment;e.removed=[&](auto&){++removed;};e.update=[&](auto& effect){++updated;check(effect.position==point&&effect.rotation==multiplyPartRotation(parentRotation,increment),"Parent world pose is copied before local matrix and callback");};pool.step({});check(resolutions==1&&updated==1&&e.position==point&&e.rotation!=identity,"Live actor parent supplies full world translation and orientation");const auto first=e.rotation;point={-4*65536,5*65536,6*65536};pool.step({});check(resolutions==2&&e.position==point&&e.rotation==first,"Following parent refreshes base transform each tick without accumulating stale local rotation");e.flags|=0x80;point[0]+=100;pool.step({});check(e.position==point&&updated==3,"Motion suppression does not disable explicit parent following or callback");e.update={};e.flags=0x14;e.life=1;e.velocity={7,8,9};live=false;const auto previous=e.position;pool.step({});check(e.active&&(e.flags&0x100)&&e.life==0&&e.position==std::array<int32_t,3>{previous[0]+7,previous[1]+8,previous[2]+9}&&removed==0,"Invalid parent queues retirement but retains final lifetime and motion pass before cleanup");check(!pool.retire(id)&&pool.pending.size()==1,"Parent retirement uses existing deferred deduplication");pool.flush();check(!e.active&&removed==1&&pool.order.empty(),"Parent loss retires the effect exactly once through normal cleanup");const int reused=pool.spawn(892);check(reused==id&&!pool.slots[reused].parent&&!pool.slots[reused].removed&&pool.slots[reused].rotation==identity,"Reused effect slot clears parent resolver and world transform");pool.retire(reused);pool.flush();live=true;generation=6;const int stale=pool.spawn(892);pool.slots[stale].parent=[&](ModelEffect& effect){if(generation!=captured)return false;effect.position=point;return true;};pool.step({});check(pool.slots[stale].active&&(pool.slots[stale].flags&0x100),"Scene resolver can reject a reused actor generation even at the same native slot");pool.flush();check(!pool.slots[stale].active,"Stale actor generation cannot leave a floating parented visual");std::cout<<checks<<" shared original model-effect parent-following checks passed\n";}
void modelEffectMatrixTests(const std::array<int,5120>& sine){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const auto identity=partRotation(0,0,0);check(modelEffectRotation(0,0,0,sine)==identity,"Original sine table preserves exact identity matrix");const PartRotation golden{{{{29407,-52535,25885}},{{49273,37850,20838}},{{-31655,10113,56485}}}};check(modelEffectRotation(101,333,617,sine)==golden,"Mixed-axis initial increment preserves full16-bit product staging");
 ModelEffects pool;const int id=pool.spawn(133);auto& e=pool.slots[id];e.rotates=true;e.increment=modelEffectRotation(0,1024,0,sine);for(int step=0;step<4;step++)pool.step({});check(e.rotation==identity,"Four cardinal incremental turns preserve exact matrix identity");e.rotation=modelEffectRotation(0,1024,0,sine);e.increment=modelEffectRotation(1024,0,0,sine);const PartRotation composed{{{{0,65536,0}},{{0,0,-65536}},{{-65536,0,0}}}};e.flags=0x80;bool observed=false;e.update=[&](auto& effect){observed=effect.rotation==composed;};pool.step({});check(e.rotation==composed&&observed,"Rotation composes on the right before callback even when motion is suppressed");e.update={};e.rotation=identity;e.increment=golden;pool.step({});const PartRotation shifted{{{{29184,-52736,25856}},{{49152,37632,20736}},{{-31744,9984,56320}}}};check(e.rotation==shifted,"Per-tick matrix multiplication retains arithmetic shift behavior for negative entries");
 std::cout<<checks<<" original model-effect incremental matrix checks passed\n";
}
void destructionEffectCatalogTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const auto bytes=destructionEffectBytes(".bin");const auto data=decodeDestructionEffects(bytes);const auto meshes=decodePartMeshes(destructionEffectBytes("-meshes.bin"),12);
 for(int era=0;era<4;era++){const auto& d=data.factories[era];const int ids[]={d.fragment,d.cap,d.satellite};for(int role=0;role<3;role++){const int mesh=era*3+role;check(meshes.parts[mesh].model==ids[role],"Original factory effect mesh preserves era/role binding");for(int yaw:{0,1024}){const auto image=rasterPartMesh(meshes,mesh,0,yaw,0);check(std::any_of(image.sprite.coverage.begin(),image.sprite.coverage.end(),[](auto v){return v!=0;}),"Original effect mesh rasterizes covered artwork at both headings");}}}
 for(int mode=0;mode<9;mode++){auto bad=bytes;if(mode==0)bad.pop_back();else if(mode==1)bad.push_back(0);else if(mode<6)bad[mode*4]^=1;else bad[20+(mode-6)*4]^=1;bool rejected=false;try{decodeDestructionEffects(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed or mixed original effect catalog is rejected");}
 std::cout<<checks<<" original destruction-effect catalog and mesh checks passed\n";
}
