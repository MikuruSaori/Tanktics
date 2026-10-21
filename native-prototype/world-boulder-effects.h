#pragma once
// 480b90 family0/subtypes0..1 and47aa50: short-lived scaled copies of the
// source mesh. Source promotion, health and deferred body retirement stay outside.
struct BoulderEffectPose {int mesh=-1,radius=0;std::array<int32_t,3> position{};};
struct BoulderEffects {
 EffectEmission& emission;CameraShake& shake;
 BoulderEffects(EffectEmission& shared,CameraShake& camera):emission(shared),shake(camera){}
 std::vector<int> emit(const BoulderEffectPose& p){
  std::vector<int> created;if(p.mesh<0||p.mesh>=int(emission.scene.meshes.parts.size())||p.radius<=0||!emission.random)return created;shake.add(16,p.position[0]/65536,p.position[2]/65536);
  // The first draw checks an always-positive2..5 bound. The original draws a
  // NEW bound after every attempt; drawing one count up front changes the stream.
  emission.random();int attempts=0;do{const uint16_t life=uint16_t(emission.random()%12+6);const int scale=(emission.random()&0x3fff)+0x3333;const int id=emission.scene.spawnMesh(p.mesh,life);
   if(id>=0){created.push_back(id);auto& e=emission.scene.pool.slots[id];const PartRotation size{{{{scale,0,0}},{{0,scale,0}},{{0,0,scale}}}};e.rotation=multiplyPartRotation(size,e.rotation);e.flags=uint16_t((e.flags&~4)|2);emission.random();e.position=p.position;for(auto& value:e.position)value=ModelEffect::add(value,emission.random()%p.radius-(p.radius>>1));e.velocity[0]=(emission.random()&0x7fff)*2-0x8000;e.velocity[1]=(emission.random()&0x7fff)*2-0x4ccd;e.velocity[2]=(emission.random()&0x7fff)*2-0x8000;
    // 480b90 clears the incremental-matrix flag after copying only four bytes
    // into that unused matrix. The visible scaled matrix never rotates/grows.
    e.rotates=false;if(emission.sound)emission.sound(p.position,0x24);
   }
   ++attempts;
  }while(attempts<(emission.random()&3)+2);return created;
 }
};
