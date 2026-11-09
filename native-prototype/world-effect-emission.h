#pragma once
// Shared original allocation-dependent sprite/patch emission, fixed yaw
// rotation and random-angle staging, independent of any gameplay actor.
// 420160 copies the full source transform, then offsets each translation
// by its forward column times maximum localZ.4227b0 uses FISTP rounding;
// retain the normal nearest-even mode and the float argument boundary.
std::array<int32_t,3> effectMuzzlePosition(std::array<int32_t,3> origin,const PartRotation& matrix,int32_t forward){for(int row=0;row<3;row++){const float product=float(double(matrix[row][2])*double(forward)/65536.0);origin[row]=ModelEffect::add(origin[row],int32_t(std::nearbyint(product)));}return origin;}
struct Weapon19EffectResult {int muzzle=-1,particles=0;};
struct EffectEmission {
 SceneEffects& scene;const std::array<int,5120>& sine;
 std::function<int()> random;
 std::function<int(int,const std::array<int32_t,3>&,int,uint16_t)> ground;
 std::function<void(const std::array<int32_t,3>&,int)> sound;
 std::function<void(const std::array<int32_t,3>&)> nativeDestructionBurst;
 EffectEmission(SceneEffects& s,const std::array<int,5120>& table):scene(s),sine(table){}
 std::array<int,6> bindingBounds(int id)const{if(id<0||id>=int(scene.meshes.parts.size()))return {};std::array<int,6> b{{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN}};for(const auto& v:scene.meshes.parts[id].vertices){const double xyz[]={v.x,v.y,v.z};for(int axis=0;axis<3;axis++){const int n=int(std::lround(xyz[axis]*65536));b[axis*2]=std::min(b[axis*2],n);b[axis*2+1]=std::max(b[axis*2+1],n);}}return b;}
 int bindingRadius(int id)const{return groundEffectRadius(bindingBounds(id));}
 int bindingExtent(int id)const{int extent=0;for(int value:bindingBounds(id))extent=std::max(extent,int(std::abs(int64_t(value))));return extent;}
 int sprite(int subtype,const std::array<int32_t,3>& origin,bool jitter){const int id=scene.spawnSprite(subtype);if(id>=0){auto& e=scene.pool.slots[id];e.position=origin;if(jitter)for(auto& value:e.position)value=ModelEffect::add(value,(random()&0xffff)-0x8000);}return id;}
 void destructionBurst(const std::array<int32_t,3>& origin){if(nativeDestructionBurst){nativeDestructionBurst(origin);return;}for(int n=0;n<16;n++){const int subtype=random()%11;sprite(subtype,origin,true);}}
 int patch(const std::array<int32_t,3>& origin,int radius,int range){const auto life=uint16_t(random()%range+60);const int variant=(~random())&1;return ground?ground(variant,origin,radius,life):-1;}
 int weapon19Muzzle(int binding,const std::array<int32_t,3>& origin,const PartRotation& matrix){if(binding<0||binding>=int(scene.meshes.parts.size()))return -1;const int id=scene.spawnAnimated(0x400d,12);if(id>=0){auto& e=scene.pool.slots[id];e.position=effectMuzzlePosition(origin,matrix,bindingBounds(binding)[5]);e.rotation=matrix;scene.shadeMuzzle(id);}return id;}
 //420160 attempts the muzzle first, then eight independent type0 effects;
 // only successful particle allocations consume their three random values.
 Weapon19EffectResult weapon19(int binding,const std::array<int32_t,3>& origin,const PartRotation& matrix){Weapon19EffectResult out;if(binding<0||binding>=int(scene.meshes.parts.size())||!random)return out;const auto position=effectMuzzlePosition(origin,matrix,bindingBounds(binding)[5]);out.muzzle=weapon19Muzzle(binding,origin,matrix);for(int attempt=0;attempt<8;attempt++){const int id=scene.spawnHeatDistortion();if(id<0)continue;auto& e=scene.pool.slots[id];e.position=position;e.rotation=matrix;for(auto& value:e.velocity)value=(random()&0x7fff)-0x4000;++out.particles;}return out;}
 int meshRadius(int model)const{return bindingRadius(scene.mesh(model));}
 std::array<int32_t,3> rotateVelocity(std::array<int32_t,3> v,int yaw)const{if(!int16_t(yaw))return v;const int s=sine[yaw&4095],c=sine[(yaw&4095)+1024],x=v[0],z=v[2];auto mul=[](int a,int b){return int(std::trunc(float(float(a)*float(b))*1.52587890625e-5f));};v[0]=ModelEffect::add(mul(x,c),mul(s,z));v[2]=ModelEffect::add(mul(c,z),-mul(s,x));return v;}
 int angle(int start,int count){random();return ((random()%count+start)*4096/360)&4095;}
};
