#pragma once
// Shared original allocation-dependent sprite/patch emission, fixed yaw
// rotation and random-angle staging, independent of any gameplay actor.
struct EffectEmission {
 SceneEffects& scene;const std::array<int,5120>& sine;
 std::function<int()> random;
 std::function<int(int,const std::array<int32_t,3>&,int,uint16_t)> ground;
 std::function<void(const std::array<int32_t,3>&,int)> sound;
 EffectEmission(SceneEffects& s,const std::array<int,5120>& table):scene(s),sine(table){}
 std::array<int,6> bindingBounds(int id)const{if(id<0||id>=int(scene.meshes.parts.size()))return {};std::array<int,6> b{{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN}};for(const auto& v:scene.meshes.parts[id].vertices){const double xyz[]={v.x,v.y,v.z};for(int axis=0;axis<3;axis++){const int n=int(std::lround(xyz[axis]*65536));b[axis*2]=std::min(b[axis*2],n);b[axis*2+1]=std::max(b[axis*2+1],n);}}return b;}
 int bindingRadius(int id)const{return groundEffectRadius(bindingBounds(id));}
 int bindingExtent(int id)const{int extent=0;for(int value:bindingBounds(id))extent=std::max(extent,int(std::abs(int64_t(value))));return extent;}
 int sprite(int subtype,const std::array<int32_t,3>& origin,bool jitter){const int id=scene.spawnSprite(subtype);if(id>=0){auto& e=scene.pool.slots[id];e.position=origin;if(jitter)for(auto& value:e.position)value=ModelEffect::add(value,(random()&0xffff)-0x8000);}return id;}
 int patch(const std::array<int32_t,3>& origin,int radius,int range){const auto life=uint16_t(random()%range+60);const int variant=(~random())&1;return ground?ground(variant,origin,radius,life):-1;}
 int meshRadius(int model)const{return bindingRadius(scene.mesh(model));}
 std::array<int32_t,3> rotateVelocity(std::array<int32_t,3> v,int yaw)const{if(!int16_t(yaw))return v;const int s=sine[yaw&4095],c=sine[(yaw&4095)+1024],x=v[0],z=v[2];auto mul=[](int a,int b){return int(std::trunc(float(float(a)*float(b))*1.52587890625e-5f));};v[0]=ModelEffect::add(mul(x,c),mul(s,z));v[2]=ModelEffect::add(mul(c,z),-mul(s,x));return v;}
 int angle(int start,int count){random();return ((random()%count+start)*4096/360)&4095;}
};
