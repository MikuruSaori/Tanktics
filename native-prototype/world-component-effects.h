#pragma once
// 480e00/481210/481280. Poses and local member velocities are captured before
// deferred removal; no gameplay body is created by the presentation service.
struct ComponentEffectPose {
 int mesh=-1,waterType=7;bool inTank=false;
 std::array<int32_t,3> position{},velocity{};PartRotation matrix{};
};
int componentDeathSound(int waterType){return waterType==7?0x1f:waterType==6?0x13:-1;}
struct ComponentEffects {
 EffectEmission& emission;
 explicit ComponentEffects(EffectEmission& shared):emission(shared){}
 void trail(ModelEffect& e){const int id=emission.sprite(2,e.position,true);if(id>=0)emission.scene.shadeSpriteTrail(id);}
 void removed(ModelEffect& e,int binding){if(emission.sprite(1,e.position,false)>=0&&emission.sound)emission.sound(e.position,0x1f);emission.patch(e.position,emission.bindingRadius(binding),60);}
 std::array<int,2> emit(const ComponentEffectPose& p){
  std::array<int,2> result{{-1,-1}};auto& scene=emission.scene;
  if(p.inTank){const int id=scene.spawnMesh(p.mesh);result[0]=id;if(id>=0){auto& e=scene.pool.slots[id];e.flags=uint16_t((e.flags&~0x14)|0x22b);e.position=p.position;e.rotation=p.matrix;e.update=[this](ModelEffect& q){trail(q);};e.removed=[this,binding=p.mesh](ModelEffect& q){removed(q,binding);};const int vy=(emission.random()&0xffff)+0x8000,vz=emission.random()%0xc000+0x4000,yaw=emission.random()&0xfff;e.velocity=emission.rotateVelocity({0,vy,vz},yaw);const int pitch=emission.angle(40,21),turn=emission.angle(40,21),roll=emission.angle(40,21);e.increment=modelEffectRotation(pitch,turn,roll,emission.sine);e.rotates=true;}}
  result[1]=emission.sprite(0,p.position,false);if(result[1]>=0)scene.pool.slots[result[1]].velocity=p.velocity;const int sample=componentDeathSound(p.waterType);if(sample>=0&&emission.sound)emission.sound(p.position,sample);return result;
 }
};
