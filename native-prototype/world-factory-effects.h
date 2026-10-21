#pragma once
// 481b60 and482100..482240. The caller resolves the original factory children
// before retirement; this service never owns gameplay identities or colliders.
struct FactoryEffectPose {
 int era=-1,baseYaw=0,intakeYaw=0;std::array<int32_t,3> wrapper{},base{},intake{},satellite{};
 PartRotation baseMatrix{},intakeMatrix{},satelliteMatrix{};int baseRadius=0,satelliteRadius=0;
};
struct FactoryEffects {
 SceneEffects& scene;CameraShake& shake;const std::array<int,5120>& sine;
 std::function<int()> random;
 std::function<int(int,const std::array<int32_t,3>&,int,uint16_t)> ground;
 std::function<void(const std::array<int32_t,3>&,int)> sound;
 FactoryEffects(SceneEffects& s,CameraShake& c,const std::array<int,5120>& table):scene(s),shake(c),sine(table){}
 int meshRadius(int model)const{const int id=scene.mesh(model);if(id<0)return 0;std::array<int,6> b{{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN}};for(const auto& v:scene.meshes.parts[id].vertices){const double xyz[]={v.x,v.y,v.z};for(int axis=0;axis<3;axis++){const int n=int(std::lround(xyz[axis]*65536));b[axis*2]=std::min(b[axis*2],n);b[axis*2+1]=std::max(b[axis*2+1],n);}}return groundEffectRadius(b);}
 int sprite(int subtype,const std::array<int32_t,3>& origin,bool jitter){const int id=scene.spawnSprite(subtype);if(id>=0){auto& e=scene.pool.slots[id];e.position=origin;if(jitter)for(auto& value:e.position)value=ModelEffect::add(value,(random()&0xffff)-0x8000);}return id;}
 int patch(const std::array<int32_t,3>& origin,int radius,int range){const auto life=uint16_t(random()%range+60);const int variant=(~random())&1;return ground?ground(variant,origin,radius,life):-1;}
 void trail(ModelEffect& e,bool fragment){if(fragment)e.velocity[1]=ModelEffect::add(e.velocity[1],5734);sprite(6,e.position,true);}
 void removed(ModelEffect& e,bool fragment){if(sprite(1,e.position,false)>=0&&sound)sound(e.position,0x1f);if(fragment)patch(e.position,meshRadius(e.model),60);}
 std::array<int32_t,3> rotateVelocity(std::array<int32_t,3> v,int yaw)const{if(!int16_t(yaw))return v;const int s=sine[yaw&4095],c=sine[(yaw&4095)+1024],x=v[0],z=v[2];auto mul=[](int a,int b){return int(std::trunc(float(float(a)*float(b))*1.52587890625e-5f));};v[0]=ModelEffect::add(mul(x,c),mul(s,z));v[2]=ModelEffect::add(mul(c,z),-mul(s,x));return v;}
 int angle(int start,int count){random();return ((random()%count+start)*4096/360)&4095;}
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
