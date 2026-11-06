#pragma once
// 480e00/481210/481280. Poses and local member velocities are captured before
// deferred removal; no gameplay body is created by the presentation service.
struct ComponentEffectPose {
 int mesh=-1,waterType=7;bool inTank=false;
 std::array<int32_t,3> position{},velocity{};PartRotation matrix{};int body=-1,model=-1;
};
int componentDeathSound(int waterType){return waterType==7?0x1f:waterType==6?0x13:-1;}
//A native cloud is not a portable pool index. Keep each actual owner explicit.
struct ComponentEffectBirths {int fragment=-1,portableCloud=-1;NativeTransientPool::Handle nativeCloud,nativeFragment;};
struct ComponentEffects {
 EffectEmission& emission;
 std::function<ComponentEffectBirths(const ComponentEffectPose&)> nativePresentation;
 std::function<NativeTransientPool::Handle(const ComponentEffectPose&)> nativeInitialCloud;
 std::function<NativeTransientPool::Handle(const std::array<int32_t,3>&)> nativeFinalCloud;
 std::function<NativeTransientPool::Handle(const std::array<int32_t,3>&)> nativeFragmentTrail;
 explicit ComponentEffects(EffectEmission& shared):emission(shared){}
 void trail(ModelEffect& e){if(nativeFragmentTrail){nativeFragmentTrail(e.position);return;}const int id=emission.sprite(2,e.position,true);if(id>=0)emission.scene.shadeSpriteTrail(id);}
 void removed(ModelEffect& e,int binding){if((nativeFinalCloud?nativeFinalCloud(e.position).slot>=0:emission.sprite(1,e.position,false)>=0)&&emission.sound)emission.sound(e.position,0x1f);emission.patch(e.position,emission.bindingRadius(binding),60);}
 ComponentEffectBirths emit(const ComponentEffectPose& p){
  if(nativePresentation)return nativePresentation(p);ComponentEffectBirths result;auto& scene=emission.scene;
  if(p.inTank){const int id=scene.spawnMesh(p.mesh);result.fragment=id;if(id>=0){auto& e=scene.pool.slots[id];e.flags=uint16_t((e.flags&~0x14)|0x22b);e.position=p.position;e.rotation=p.matrix;e.update=[this](ModelEffect& q){trail(q);};e.removed=[this,binding=p.mesh](ModelEffect& q){removed(q,binding);};const int vy=(emission.random()&0xffff)+0x8000,vz=emission.random()%0xc000+0x4000,yaw=emission.random()&0xfff;e.velocity=emission.rotateVelocity({0,vy,vz},yaw);const int pitch=emission.angle(40,21),turn=emission.angle(40,21),roll=emission.angle(40,21);e.increment=modelEffectRotation(pitch,turn,roll,emission.sine);e.rotates=true;}}
  if(nativeInitialCloud)result.nativeCloud=nativeInitialCloud(p);else{result.portableCloud=emission.sprite(0,p.position,false);if(result.portableCloud>=0)scene.pool.slots[result.portableCloud].velocity=p.velocity;}const int sample=componentDeathSound(p.waterType);if(sample>=0&&emission.sound)emission.sound(p.position,sample);return result;
 }
};
