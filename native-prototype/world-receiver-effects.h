#pragma once
// 4812b0,481990..481b00: original era1 receiver transient destruction.
struct ReceiverDestructionCatalog {std::vector<ModelEffectProgram> programs;PartMeshes meshes;};
ReceiverDestructionCatalog decodeReceiverDestruction(const std::vector<uint8_t>& b){
 if(b.size()<20||b.size()>1024*1024||std::memcmp(b.data(),"TNRE",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=2||le32(b.data()+12)!=9)throw std::runtime_error("Invalid receiver destruction catalog");size_t at=20;const size_t geometry=le32(b.data()+16);if(geometry>b.size()-at)throw std::runtime_error("Truncated receiver effects");auto read=[&](){if(at+4>b.size()-geometry)throw std::runtime_error("Truncated receiver effect program");const int v=int(le32(b.data()+at));at+=4;return v;};ReceiverDestructionCatalog out;
 for(int n=0;n<2;n++){ModelEffectProgram p;p.selector=read();p.flags=read();if(p.selector!=0x1007+n||p.flags!=8||read()!=4)throw std::runtime_error("Mixed receiver effect program");for(int i=0;i<4;i++){const int model=read(),dwell=read();if(model!=267+n*4+i||dwell!=3)throw std::runtime_error("Mixed receiver effect frame");p.frames.push_back({model,dwell});}out.programs.push_back(p);}if(at+geometry!=b.size())throw std::runtime_error("Trailing receiver effect metadata");out.meshes=decodePartMeshes(std::vector<uint8_t>(b.begin()+at,b.end()),9);for(int i=0;i<9;i++)if(out.meshes.parts[i].model!=267+i)throw std::runtime_error("Mixed receiver effect geometry");return out;
}
struct ReceiverEffectPose {
 int era=1,shellYaw=0,baseYaw=0;std::array<int32_t,3> wrapper{},base{},shell{},core{};PartRotation baseMatrix{},shellMatrix{},coreMatrix{};
};
struct ReceiverEffects : EffectEmission {
 CameraShake& shake;
 ReceiverEffects(SceneEffects& scene,CameraShake& camera,const std::array<int,5120>& table):EffectEmission(scene,table),shake(camera){}
 void trail(ModelEffect& e,bool shell){if(shell)e.velocity[1]=ModelEffect::add(e.velocity[1],6554);const int id=sprite(2,e.position,true);if(id>=0)scene.shadeSpriteTrail(id);}
 void removed(ModelEffect& e,int sample){if(sprite(1,e.position,false)>=0&&sound)sound(e.position,sample);patch(e.position,meshRadius(e.model),60);}
 bool emit(ReceiverEffectPose p,ReceiverEffectPose* finalPose=nullptr){
  if(p.era!=1||!random||!ground)return false;shake.add(32,p.wrapper[0]/65536,p.wrapper[2]/65536);for(int n=0;n<16;n++){const int subtype=random()%11;sprite(subtype,p.wrapper,true);}
  const int core=scene.spawnAnimated(0x1008,12);if(core>=0){auto& e=scene.pool.slots[core];e.flags|=0x200;e.position=p.core;e.rotation=p.coreMatrix;e.update=[this](ModelEffect& q){sprite(6,q.position,true);};}
  p.baseYaw=(p.baseYaw+angle(20,21))&4095;const int rises[]={0x8000,0x9999,0xe666,0x10000,0x11999,0x18000};
  auto jitter=[&](float scale){return int(std::nearbyint(float(float((random()%5)<<16)*scale)*65536.0f));};
  for(int n=0;n<6;n++){
   const int shell=scene.spawnAnimated(0x1007);if(shell>=0){auto& e=scene.pool.slots[shell];e.flags=uint16_t((e.flags&~0x14)|0x22b);e.position=p.shell;e.rotation=p.shellMatrix;e.velocity=rotateVelocity({0,rises[n]+jitter(1.9073487e-7f),0x2666},p.shellYaw);p.shellYaw=(p.shellYaw+0x2aa)&4095;p.shellMatrix=modelEffectRotation(0,p.shellYaw,0,sine);e.update=[this](ModelEffect& q){trail(q,true);};e.removed=[this](ModelEffect& q){removed(q,0x1e);};e.increment=modelEffectRotation(0,angle(30,11),0,sine);e.rotates=true;}
   const int base=scene.spawn(275);if(base>=0){auto& e=scene.pool.slots[base];e.flags=uint16_t((e.flags&~0x14)|0x22b);e.position=p.base;e.rotation=p.baseMatrix;const int vy=0x10000+jitter(7.6293946e-7f),vz=0x3333+jitter(7.6293946e-7f);e.velocity=rotateVelocity({0,vy,vz},p.baseYaw);p.baseYaw=(p.baseYaw+0x2aa)&4095;p.baseMatrix=modelEffectRotation(0,p.baseYaw,0,sine);e.update=[this](ModelEffect& q){trail(q,false);};e.removed=[this](ModelEffect& q){removed(q,0x1f);};random();const int turn=int((-40-random()%21)*4096/360)&4095;e.increment=modelEffectRotation(0,turn,0,sine);e.rotates=true;}
  }if(finalPose)*finalPose=p;if(sound)sound(p.wrapper,0x20);return true;
 }
};
