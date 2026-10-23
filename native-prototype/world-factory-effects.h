#pragma once
// 481b60 and482100..482240. The caller resolves the original factory children
// before retirement; this service never owns gameplay identities or colliders.
struct FactoryEffectPose {
 int era=-1,baseYaw=0,intakeYaw=0;std::array<int32_t,3> wrapper{},base{},intake{},satellite{};
 PartRotation baseMatrix{},intakeMatrix{},satelliteMatrix{};int baseRadius=0,satelliteRadius=0;
};
struct FactoryEffects : EffectEmission {
 CameraShake& shake;
 FactoryEffects(SceneEffects& s,CameraShake& c,const std::array<int,5120>& table):EffectEmission(s,table),shake(c){}
 void trail(ModelEffect& e,bool fragment){if(fragment)e.velocity[1]=ModelEffect::add(e.velocity[1],5734);sprite(6,e.position,true);}
 void removed(ModelEffect& e,bool fragment){if(sprite(1,e.position,false)>=0&&sound)sound(e.position,0x1f);if(fragment)patch(e.position,meshRadius(e.model),60);}
 bool emit(FactoryEffectPose& p){
  // Era4 falls through uninitialized locals in the shipped switch. Refuse it
  // before changing state rather than inventing an effect catalog for it.
  if(p.era<0||p.era>=4||!random||!ground)return false;const auto& d=scene.data.factories[p.era];
  shake.add(32,p.wrapper[0]/65536,p.wrapper[2]/65536);
  for(int n=0;n<16;n++){const int subtype=random()%11;sprite(subtype,p.wrapper,true);}
  const int satellite=scene.spawnAnimated(d.variant,10);if(satellite>=0){auto& e=scene.pool.slots[satellite];e.flags|=0x200;e.position=p.satellite;e.rotation=p.satelliteMatrix;e.update=[this](ModelEffect& q){trail(q,false);};}
  patch(p.satellite,p.satelliteRadius,60);
  const int cap=scene.spawn(d.cap);if(cap>=0){auto& e=scene.pool.slots[cap];e.flags=uint16_t((e.flags&~0x14)|0x22b);e.position=p.intake;e.rotation=p.intakeMatrix;e.update=[this](ModelEffect& q){trail(q,false);};e.removed=[this](ModelEffect& q){removed(q,false);};e.velocity=rotateVelocity({0,0x20000+(random()%5)*0x4000,0},p.intakeYaw);const int pitch=angle(40,21),yaw=angle(40,21),roll=angle(40,21);e.increment=modelEffectRotation(pitch,yaw,roll,sine);e.rotates=true;}
  for(int n=0;n<24;n++){const int id=scene.spawn(d.fragment);if(id<0)continue;auto& e=scene.pool.slots[id];e.flags=uint16_t((e.flags&~0x14)|0x22b);e.position=p.base;e.rotation=p.baseMatrix;e.velocity=rotateVelocity({0,0x10000+(random()%5)*0x2000,0x8000},p.baseYaw);p.baseYaw=(p.baseYaw+0xaa)&4095;p.baseMatrix=modelEffectRotation(0,p.baseYaw,0,sine);e.update=[this](ModelEffect& q){trail(q,true);};e.removed=[this](ModelEffect& q){removed(q,true);};const int yaw=angle(30,11);e.increment=modelEffectRotation(0,yaw,0,sine);e.rotates=true;}
  patch(p.base,p.baseRadius,120);if(sound)sound(p.wrapper,0x20);return true;
 }
};
