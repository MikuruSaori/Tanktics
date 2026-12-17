#pragma once
#include "world-magnet-effects.h"
struct SourceWeapon {
 std::array<uint8_t,24> raw{};std::array<uint8_t,48> program{};
 int minimum=0,maximum=0,tolerance=0,turn=0,elevation=0;
 int frames()const{return program[44];}int flags()const{return raw[21];}
};
struct SourceProjectileType {int mass=0,model=-1,mesh=-1;uint32_t set=0,clear=0;uint16_t physics=0;uint8_t variant=0;std::array<int,6> bounds{};
 //48c840 shared template,488360 projectile pool,4a1120 per-type masks.
 uint32_t nativeActorFlags()const{return (((0x40069c0fu&0xbfff7fffu)|0xc0008u|set)&~clear);}
};
struct SourceCombatData {std::array<SourceWeapon,80> weapons;std::array<SourceProjectileType,61> types;};
PartMeshes decodeSheepProjectile(const std::vector<uint8_t>& bytes){if(bytes.size()<64||bytes.size()>2*1024*1024||std::memcmp(bytes.data(),"TN53",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=53||le32(bytes.data()+12)!=568||le32(bytes.data()+16)!=bytes.size()-44)throw std::runtime_error("Invalid native sheep projectile artwork");for(int i=0;i<6;i++)if(int32_t(le32(bytes.data()+20+i*4))!=(i%2?32768:-32768))throw std::runtime_error("Mixed native sheep projectile cube");auto art=decodePartMeshes({bytes.begin()+44,bytes.end()},1);if(art.parts[0].model!=568||art.parts[0].vertices.size()!=3||art.parts[0].faces.size()!=1||art.parts[0].faces[0].color!=23)throw std::runtime_error("Mixed native sheep projectile model");return art;}
struct SheepShotDeathArtwork {Scenery art;SpriteEffectProgram program;};
SheepShotDeathArtwork decodeSheepShotDeath(const std::vector<uint8_t>& b){constexpr size_t header=272;if(b.size()<header+16||b.size()>128*1024||std::memcmp(b.data(),"TNSR",4))throw std::runtime_error("Invalid original sheep-shot retirement artwork");const uint32_t expected[]={1,574,69,467,8,3,175,14,9};for(int i=0;i<9;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed sheep-shot retirement identity");if(le32(b.data()+40)!=b.size()-header||le32(b.data()+44)!=header)throw std::runtime_error("Invalid sheep-shot retirement span");SheepShotDeathArtwork out;out.art=decodeScenery({b.begin()+header,b.end()},1,1);if(out.art.sprites.size()!=9||!out.art.instances.empty())throw std::runtime_error("Mixed sheep-shot retirement sprite count");for(int i=0;i<8;i++){const uint32_t frame[]={uint32_t(467+i),79,14,uint32_t((i%2)*32),uint32_t(68+(i/2)*32),32,32};for(int j=0;j<7;j++)if(le32(b.data()+48+i*28+j*4)!=frame[j])throw std::runtime_error("Mixed original sheep-shot retirement frame");if(out.art.sprites[i].width!=32||out.art.sprites[i].height!=32)throw std::runtime_error("Invalid sheep-shot retirement dimensions");}if(out.art.sprites[8].width!=16||out.art.sprites[8].height!=16)throw std::runtime_error("Mixed sheep-shot fallback alias");out.program={69,467,8,3,0,false};return out;}
struct WeaponModelAnimations {
 std::array<ModelEffectProgram,31> programs;std::array<std::vector<int>,31> frames;PartMeshes meshes;
};
//4a70c0 uses source4007: fifteen distinct meshes repeated in two one-tick runs.
WeaponModelAnimations decodeFutureWeapon65Models(const std::vector<uint8_t>& b){
 constexpr size_t header=396;if(b.size()<header+20||b.size()>8*1024*1024||std::memcmp(b.data(),"TNFW",4))throw std::runtime_error("Invalid original weapon65 firing artwork");const uint32_t expected[]={1,1,15,30,uint32_t(b.size()-header),0x4007,60,30};for(int i=0;i<8;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed weapon65 firing identity");WeaponModelAnimations out;auto& p=out.programs[30];p.selector=0x4007;p.flags=60;for(int frame=0;frame<30;frame++){const int mesh=frame%15;const auto at=36+frame*12;if(le32(b.data()+at)!=uint32_t(839+mesh)||le32(b.data()+at+4)!=1||le32(b.data()+at+8)!=uint32_t(mesh))throw std::runtime_error("Mixed weapon65 firing frame");p.frames.push_back({839+mesh,1});out.frames[30].push_back(mesh);}out.meshes=decodePartMeshes({b.begin()+header,b.end()},15);for(int mesh=0;mesh<15;mesh++)if(out.meshes.parts[mesh].model!=839+mesh)throw std::runtime_error("Mixed weapon65 geometry");return out;
}
//4a7550/4a1900 uses source4009; keep the existing Future64/66/68 and70 caches unchanged.
WeaponModelAnimations decodeFutureWeapon67Models(const std::vector<uint8_t>& b){
 if(b.size()<116||b.size()>8*1024*1024||std::memcmp(b.data(),"TNFW",4))throw std::runtime_error("Invalid original weapon67 firing artwork");const uint32_t header[]={1,1,5,5,uint32_t(b.size()-96),0x4009,10,5};for(int i=0;i<8;i++)if(le32(b.data()+4+i*4)!=header[i])throw std::runtime_error("Mixed weapon67 firing identity");WeaponModelAnimations out;auto& p=out.programs[28];p.selector=0x4009;p.flags=10;for(int frame=0;frame<5;frame++){const auto at=36+frame*12;if(le32(b.data()+at)!=uint32_t(862+frame)||le32(b.data()+at+4)!=1||le32(b.data()+at+8)!=uint32_t(frame))throw std::runtime_error("Mixed weapon67 frame");p.frames.push_back({862+frame,1});out.frames[28].push_back(frame);}out.meshes=decodePartMeshes({b.begin()+96,b.end()},5);for(int mesh=0;mesh<5;mesh++)if(out.meshes.parts[mesh].model!=862+mesh)throw std::runtime_error("Mixed weapon67 geometry");return out;
}
//4a71c0 selector400b: seven one-tick poses, four original meshes.
WeaponModelAnimations decodeFutureWeapon69Models(const std::vector<uint8_t>& b){
 constexpr size_t header=120;if(b.size()<header+20||b.size()>8*1024*1024||std::memcmp(b.data(),"TNFW",4))throw std::runtime_error("Invalid original weapon69 firing artwork");const uint32_t expected[]={1,1,4,7,uint32_t(b.size()-header),0x400b,14,7};for(int i=0;i<8;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed weapon69 firing identity");WeaponModelAnimations out;auto& p=out.programs[29];p.selector=0x400b;p.flags=14;for(int frame=0;frame<7;frame++){const int mesh=frame<4?frame:6-frame;const auto at=36+frame*12;if(le32(b.data()+at)!=uint32_t(872+mesh)||le32(b.data()+at+4)!=1||le32(b.data()+at+8)!=uint32_t(mesh))throw std::runtime_error("Mixed weapon69 firing frame");p.frames.push_back({872+mesh,1});out.frames[29].push_back(mesh);}out.meshes=decodePartMeshes({b.begin()+header,b.end()},4);for(int mesh=0;mesh<4;mesh++)if(out.meshes.parts[mesh].model!=872+mesh)throw std::runtime_error("Mixed weapon69 geometry");return out;
}
WeaponModelAnimations decodeFutureWeaponModels(const std::vector<uint8_t>& b,bool weapon70=false){
 if(weapon70){if(b.size()<296||b.size()>8*1024*1024||std::memcmp(b.data(),"TNFW",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=1||le32(b.data()+12)!=4||le32(b.data()+16)!=20||le32(b.data()+20)!=b.size()-276||le32(b.data()+24)!=0x400c||le32(b.data()+28)!=40||le32(b.data()+32)!=20)throw std::runtime_error("Invalid original weapon70 firing artwork");WeaponModelAnimations out;auto& p=out.programs[27];p.selector=0x400c;p.flags=40;for(int frame=0;frame<20;frame++){const auto at=36+frame*12;if(le32(b.data()+at)!=uint32_t(876+frame%4)||le32(b.data()+at+4)!=1||le32(b.data()+at+8)!=uint32_t(frame%4))throw std::runtime_error("Mixed original weapon70 frame");p.frames.push_back({876+frame%4,1});out.frames[27].push_back(frame%4);}out.meshes=decodePartMeshes({b.begin()+276,b.end()},4);for(int mesh=0;mesh<4;mesh++)if(out.meshes.parts[mesh].model!=876+mesh)throw std::runtime_error("Mixed original weapon70 geometry");return out;}
 if(b.size()<296||b.size()>8*1024*1024||std::memcmp(b.data(),"TNFW",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=3||le32(b.data()+12)!=18||le32(b.data()+16)!=18||le32(b.data()+20)!=b.size()-276)throw std::runtime_error("Invalid original Future firing artwork");WeaponModelAnimations out;size_t at=24;const int selectors[]={0x4006,0x4008,0x400a},flags[]={10,16,10},counts[]={5,8,5},models[]={834,854,867};int mesh=0;for(int i=0;i<3;i++){if(le32(b.data()+at)!=uint32_t(selectors[i])||le32(b.data()+at+4)!=uint32_t(flags[i])||le32(b.data()+at+8)!=uint32_t(counts[i]))throw std::runtime_error("Mixed Future firing programme");at+=12;auto& p=out.programs[24+i];p.selector=selectors[i];p.flags=flags[i];for(int frame=0;frame<counts[i];frame++,mesh++,at+=12){if(le32(b.data()+at)!=uint32_t(models[i]+frame)||le32(b.data()+at+4)!=1||le32(b.data()+at+8)!=uint32_t(mesh))throw std::runtime_error("Mixed Future firing frame");p.frames.push_back({models[i]+frame,1});out.frames[24+i].push_back(mesh);}}if(at!=276||mesh!=18)throw std::runtime_error("Incomplete Future firing artwork");out.meshes=decodePartMeshes({b.begin()+276,b.end()},18);for(int i=0;i<3;i++)for(int frame=0;frame<counts[i];frame++)if(out.meshes.parts[out.frames[24+i][frame]].model!=models[i]+frame)throw std::runtime_error("Mixed Future firing geometry");return out;
}
struct Weapon7Artwork:WeaponModelAnimations{std::array<int,6> bounds{};};
Weapon7Artwork decodeWeapon7(const std::vector<uint8_t>& b){constexpr size_t header=136;if(b.size()<header+20||b.size()>2*1024*1024||std::memcmp(b.data(),"TN07",4))throw std::runtime_error("Invalid original weapon7 artwork");const uint32_t expected[]={1,7,7,57,11,12,6,6};for(int i=0;i<8;++i)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed original weapon7 identity");if(le32(b.data()+36)!=b.size()-header)throw std::runtime_error("Invalid weapon7 mesh span");Weapon7Artwork out;const int bounds[]={-16384,16384,-15616,15616,-15872,15872};for(int i=0;i<6;++i){out.bounds[i]=int32_t(le32(b.data()+40+i*4));if(out.bounds[i]!=bounds[i])throw std::runtime_error("Mixed original guided projectile bounds");}out.meshes=decodePartMeshes({b.begin()+header,b.end()},6);const int ids[]={57,38,39,40,41,42};for(int i=0;i<6;++i)if(out.meshes.parts[i].model!=ids[i])throw std::runtime_error("Mixed original weapon7 model");auto& program=out.programs[9];program.selector=11;program.flags=12;for(int i=0;i<6;++i){const int mesh=i==5?1:i+1;const auto* f=b.data()+64+i*12;if(le32(f)!=uint32_t(ids[mesh])||le32(f+4)!=2||le32(f+8)!=uint32_t(mesh))throw std::runtime_error("Mixed original guided weapon firing frame");program.frames.push_back({ids[mesh],2});out.frames[9].push_back(mesh);}return out;}
struct Weapon18Artwork:WeaponModelAnimations{ScenerySprite projectileSprite;std::array<int,6> bounds{};};
Weapon18Artwork decodeWeapon18(const std::vector<uint8_t>& b){constexpr size_t header=152;if(b.size()<header+20+16||b.size()>2*1024*1024||std::memcmp(b.data(),"TN18",4))throw std::runtime_error("Invalid original weapon18 artwork");const uint32_t expected[]={1,18,13,194,0x100f,12,6,7,2,12,12};for(int i=0;i<11;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed original weapon18 identity");const size_t meshBytes=le32(b.data()+48),artBytes=le32(b.data()+52);if(meshBytes>b.size()-header||artBytes!=b.size()-header-meshBytes)throw std::runtime_error("Invalid weapon18 artwork spans");Weapon18Artwork out;const int bounds[]={-6827,6827,-9654,9654,-6827,6827};for(int i=0;i<6;i++){out.bounds[i]=int32_t(le32(b.data()+56+i*4));if(out.bounds[i]!=bounds[i])throw std::runtime_error("Mixed weapon18 cached sprite bounds");}out.meshes=decodePartMeshes({b.begin()+header,b.begin()+header+meshBytes},7);const int ids[]={194,163,164,165,166,167,168};for(int i=0;i<7;i++)if(out.meshes.parts[i].model!=ids[i])throw std::runtime_error("Mixed original large cannon model");auto& p=out.programs[8];p.selector=0x100f;p.flags=12;for(int i=0;i<6;i++){const auto* f=b.data()+80+i*12;if(le32(f)!=uint32_t(163+i)||le32(f+4)!=1||le32(f+8)!=uint32_t(i+1))throw std::runtime_error("Mixed original large cannon firing frame");p.frames.push_back({163+i,1});out.frames[8].push_back(i+1);}auto art=decodeScenery({b.begin()+header+meshBytes,b.end()},1,1);if(art.sprites.size()!=1||!art.instances.empty()||art.sprites[0].width!=12||art.sprites[0].height!=12)throw std::runtime_error("Mixed large cannon sprite alias");out.projectileSprite=std::move(art.sprites[0]);return out;}
struct Weapon21Artwork:WeaponModelAnimations{std::vector<uint8_t> blend;};
Weapon21Artwork decodeWeapon21(const std::vector<uint8_t>& b){constexpr size_t header=136;if(b.size()<header+20+65536||b.size()>2*1024*1024||std::memcmp(b.data(),"TN21",4))throw std::runtime_error("Invalid original weapon21 artwork");const uint32_t expected[]={1,21,16,197,0x100d,12,6,6};for(int i=0;i<8;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed original weapon21 identity");if(le32(b.data()+36)!=b.size()-header-65536)throw std::runtime_error("Invalid weapon21 mesh span");const int bounds[]={-15104,15104,-14592,14592,-39168,39168};for(int i=0;i<6;i++)if(int32_t(le32(b.data()+40+i*4))!=bounds[i])throw std::runtime_error("Mixed original weapon21 projectile bounds");Weapon21Artwork out;out.meshes=decodePartMeshes({b.begin()+header,b.end()-65536},6);out.blend.assign(b.end()-65536,b.end());const int ids[]={197,153,154,155,156,157},models[]={157,153,154,155,156,157};for(int i=0;i<6;i++)if(out.meshes.parts[i].model!=ids[i])throw std::runtime_error("Mixed weapon21 model");auto& p=out.programs[7];p.selector=0x100d;p.flags=12;for(int i=0;i<6;i++){const int binding=i?i:5;const auto* f=b.data()+64+i*12;if(le32(f)!=uint32_t(models[i])||le32(f+4)!=2||le32(f+8)!=uint32_t(binding))throw std::runtime_error("Mixed weapon21 firing frame");p.frames.push_back({models[i],2});out.frames[7].push_back(binding);}return out;}
WeaponModelAnimations decodeWeapon64(const std::vector<uint8_t>& b){constexpr size_t header=92;if(b.size()<header+20||b.size()>2*1024*1024||std::memcmp(b.data(),"TN64",4))throw std::runtime_error("Invalid original weapon64 artwork");const uint32_t expected[]={1,64,0x4006,10,5,5};for(int i=0;i<6;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed original weapon64 identity");if(le32(b.data()+28)!=b.size()-header)throw std::runtime_error("Invalid weapon64 mesh span");WeaponModelAnimations out;out.meshes=decodePartMeshes({b.begin()+header,b.end()},5);auto& program=out.programs[6];program.selector=0x4006;program.flags=10;for(int i=0;i<5;i++){if(out.meshes.parts[i].model!=834+i)throw std::runtime_error("Mixed weapon64 model");const auto* frame=b.data()+32+i*12;if(le32(frame)!=uint32_t(834+i)||le32(frame+4)!=1||le32(frame+8)!=uint32_t(i))throw std::runtime_error("Mixed original weapon64 frame");program.frames.push_back({834+i,1});out.frames[6].push_back(i);}return out;}
WeaponModelAnimations decodeWeapon27(const std::vector<uint8_t>& b){constexpr size_t header=236;if(b.size()<header+20||b.size()>2*1024*1024||std::memcmp(b.data(),"TN27",4))throw std::runtime_error("Invalid original weapon27 artwork");const uint32_t expected[]={1,27,0x1011,34,17,10};for(int i=0;i<6;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed original weapon27 identity");if(le32(b.data()+28)!=b.size()-header)throw std::runtime_error("Invalid weapon27 mesh span");WeaponModelAnimations out;out.meshes=decodePartMeshes({b.begin()+header,b.end()},10);for(int i=0;i<10;i++)if(out.meshes.parts[i].model!=183+i)throw std::runtime_error("Mixed weapon27 model");auto& program=out.programs[5];program.selector=0x1011;program.flags=34;for(int i=0;i<17;i++){const int model=183+(i<10?i:16-i);const auto* frame=b.data()+32+i*12;if(le32(frame)!=uint32_t(model)||le32(frame+4)!=2||le32(frame+8)!=uint32_t(model-183))throw std::runtime_error("Mixed original weapon27 frame");program.frames.push_back({model,2});out.frames[5].push_back(model-183);}return out;}
struct Weapon3Artwork {PartMeshes meshes;Scenery art;ModelEffectProgram firing;std::vector<int> firingMeshes;std::array<int,6> bounds{};SpriteEffectProgram flight;};
Weapon3Artwork decodeWeapon3(const std::vector<uint8_t>& b){if(b.size()<180||b.size()>2*1024*1024||std::memcmp(b.data(),"TNW3",4))throw std::runtime_error("Invalid original lava thrower catalog");const int values[]={1,3,56,10,12,6,7};for(int i=0;i<7;i++)if(le32(b.data()+4+i*4)!=uint32_t(values[i]))throw std::runtime_error("Mixed lava thrower identity");const size_t meshSize=le32(b.data()+32),artSize=le32(b.data()+36);if(meshSize>b.size()-160||artSize!=b.size()-160-meshSize)throw std::runtime_error("Invalid lava thrower catalog spans");const int spriteValues[]={18,265,5,129,24,6};for(int i=0;i<6;i++)if(le32(b.data()+40+i*4)!=uint32_t(spriteValues[i]))throw std::runtime_error("Mixed lava thrower sprite binding");Weapon3Artwork out;out.meshes=decodePartMeshes({b.begin()+160,b.begin()+160+meshSize},7);for(int i=0;i<7;i++)if(out.meshes.parts[i].model!=(i?30+i:56))throw std::runtime_error("Mixed lava thrower model");for(int i=0;i<6;i++)out.bounds[i]=int32_t(le32(b.data()+64+i*4));if(out.bounds!=std::array<int,6>{-4096,4096,-5793,5793,-4096,4096})throw std::runtime_error("Mixed lava thrower constructor bounds");out.firing.selector=10;out.firing.flags=12;for(int i=0;i<6;i++){const auto p=b.data()+88+i*12;if(le32(p)!=uint32_t(31+i)||le32(p+4)!=1||le32(p+8)!=uint32_t(i+1))throw std::runtime_error("Mixed lava thrower firing frame");out.firing.frames.push_back({31+i,1});out.firingMeshes.push_back(i+1);}out.flight={18,265,5,1,0,true};out.art=decodeScenery({b.begin()+160+meshSize,b.end()},1,1);if(out.art.sprites.size()!=6||!out.art.instances.empty())throw std::runtime_error("Invalid lava thrower sprite count");for(int i=0;i<6;i++)if(out.art.sprites[i].width!=(i==5?8:16)||out.art.sprites[i].height!=(i==5?8:16))throw std::runtime_error("Mixed lava thrower sprite size");return out;}
WeaponModelAnimations decodeWeaponModels(const std::vector<uint8_t>& b){
 constexpr size_t start=20+2*12+21*12;if(b.size()<start+20||b.size()>2*1024*1024||std::memcmp(b.data(),"TNWM",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=2||le32(b.data()+12)!=20||le32(b.data()+16)!=b.size()-start)throw std::runtime_error("Invalid weapon model sequences");WeaponModelAnimations out;out.meshes=decodePartMeshes(std::vector<uint8_t>(b.begin()+start,b.end()),20);size_t at=20;
 for(int i=0;i<2;i++){auto& p=out.programs[i];p.selector=int(le32(b.data()+at));p.flags=int(le32(b.data()+at+4));const int count=int(le32(b.data()+at+8));at+=12;if(p.selector!=(i?14:9)||p.flags!=(i?12:30)||count!=(i?6:15))throw std::runtime_error("Mixed weapon model program");for(int frame=0;frame<count;frame++,at+=12){const int model=int(le32(b.data()+at)),dwell=int(le32(b.data()+at+4)),mesh=int(le32(b.data()+at+8)),expected=i?43+frame:frame<11?20+frame:frame<14?frame+6:20;if(model!=expected||dwell!=(!i&&frame==10?60:1)||mesh<0||mesh>=20||out.meshes.parts[mesh].model!=model)throw std::runtime_error("Mixed weapon model frame");p.frames.push_back({model,dwell});out.frames[i].push_back(mesh);}}
 if(at!=start)throw std::runtime_error("Invalid weapon model sequence span");return out;
}
WeaponModelAnimations decodeMedievalWeaponModels(const std::vector<uint8_t>& bytes){
 if(bytes.size()<24||std::memcmp(bytes.data(),"TNMW",4))throw std::runtime_error("Invalid original Medieval weapon model catalogue");const uint32_t version=le32(bytes.data()+4);if(version!=1&&version!=2&&version!=3&&version!=4&&version!=5&&version!=6&&version!=7&&version!=8&&version!=9)throw std::runtime_error("Unsupported Medieval weapon model version");const bool weapon59=version>=9,weapon52=version>=8,weapon50=version>=7,weapon51=version>=6,industrial=version>=5,weapon41=version>=4,heavy=version>=3,extended=version>=2;const size_t start=weapon59?2544:weapon52?2460:weapon50?1956:weapon51?1884:industrial?1788:weapon41?1608:heavy?672:extended?576:480;const int countPrograms=weapon59?11:weapon52?10:weapon50?9:weapon51?8:industrial?7:weapon41?5:heavy?4:extended?3:2,countMeshes=weapon59?60:weapon52?55:weapon50?51:weapon51?46:industrial?40:weapon41?28:heavy?23:extended?16:8;
 if(bytes.size()<start+20||bytes.size()>2*1024*1024||le32(bytes.data()+8)!=uint32_t(countPrograms)||le32(bytes.data()+12)!=uint32_t(countMeshes)||le32(bytes.data()+16)!=uint32_t(weapon59?199:weapon52?193:weapon50?152:weapon51?147:industrial?140:weapon41?127:heavy?50:extended?43:36)||le32(bytes.data()+20)!=bytes.size()-start)throw std::runtime_error("Invalid Medieval weapon model span");WeaponModelAnimations out;out.meshes=decodePartMeshes({bytes.begin()+start,bytes.end()},countMeshes);for(int mesh=0;mesh<countMeshes;++mesh)if(out.meshes.parts[mesh].model!=(mesh<28?298+mesh:mesh<40?452+mesh-28:mesh<46?442+mesh-40:mesh<51?437+mesh-46:mesh<55?448+mesh-51:464+mesh-55))throw std::runtime_error("Mixed Medieval weapon mesh identity");size_t at=24;const int selectors[]={0x200e,0x2012,0x200f,0x2011,0x2013,0x300e,0x300f,0x3010,0x3012,0x300d,0x3013},flags[]={62,10,14,14,154,10,16,14,10,82,12},counts[]={31,5,7,7,77,5,8,7,5,41,6};
 for(int index=0;index<countPrograms;++index){auto& program=out.programs[13+index];program.selector=int(le32(bytes.data()+at));program.flags=int(le32(bytes.data()+at+4));const int count=int(le32(bytes.data()+at+8));at+=12;if(program.selector!=selectors[index]||program.flags!=flags[index]||count!=counts[index])throw std::runtime_error("Mixed Medieval weapon model program");for(int frame=0;frame<count;++frame,at+=12){const int model=int(le32(bytes.data()+at)),dwell=int(le32(bytes.data()+at+4)),mesh=int(le32(bytes.data()+at+8)),expected=index==10?(frame==5?464:464+frame):index==9?448+frame%4:index==8?437+frame:index==7?(frame==6?442:442+frame):index==6?(frame==7?457:457+frame):index==5?452+frame:index==4?(frame==0?321:322+(frame-1)%4):index==3?314+frame:index==2?307+frame:index==1?301+frame:frame==30?298:299+frame%2;if(model!=expected||dwell!=(index==8?2:index==6?3:1)||mesh!=(index==10?model-464+55:index==9?model-448+51:index==8?model-437+46:index==7?model-442+40:index>=5?model-452+28:model-298))throw std::runtime_error("Mixed Medieval weapon model frame");program.frames.push_back({model,dwell});out.frames[13+index].push_back(mesh);}}if(at!=start)throw std::runtime_error("Mixed Medieval model span");return out;
}
WeaponModelAnimations decodeBallisticWeaponModels(const std::vector<uint8_t>& bytes){
 constexpr size_t start=300;if(bytes.size()<start+20||bytes.size()>2*1024*1024||std::memcmp(bytes.data(),"TNBW",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=2||le32(bytes.data()+12)!=20||le32(bytes.data()+16)!=21||le32(bytes.data()+20)!=bytes.size()-start)throw std::runtime_error("Invalid original ballistic weapon artwork");WeaponModelAnimations out;out.meshes=decodePartMeshes({bytes.begin()+start,bytes.end()},20);size_t at=24;
 for(int index=0;index<2;index++){auto& p=out.programs[10+index];p.selector=int(le32(bytes.data()+at));p.flags=int(le32(bytes.data()+at+4));const int count=int(le32(bytes.data()+at+8));at+=12;if(p.selector!=(index?0x1012:12)||p.flags!=(index?30:12)||count!=(index?15:6))throw std::runtime_error("Mixed original ballistic wind-up descriptor");for(int frame=0;frame<count;frame++,at+=12){const int model=int(le32(bytes.data()+at)),dwell=int(le32(bytes.data()+at+4)),mesh=int(le32(bytes.data()+at+8)),expected=index?(frame<11?172+frame:frame<14?158+frame:172):11+frame;if(model!=expected||dwell!=(index?(frame==10?40:1):2)||mesh<0||mesh>=20||out.meshes.parts[mesh].model!=model)throw std::runtime_error("Mixed original ballistic wind-up frame");p.frames.push_back({model,dwell});out.frames[10+index].push_back(mesh);}}
 if(at!=start)throw std::runtime_error("Invalid ballistic weapon frame span");return out;
}
WeaponModelAnimations decodeWeapon9Models(const std::vector<uint8_t>& b){
 constexpr size_t start=104;if(b.size()<start+20||std::memcmp(b.data(),"TN09",4))throw std::runtime_error("Invalid original weapon9 models");const uint32_t expected[]{1,9,13,12,6,5};for(int i=0;i<6;i++)if(le32(b.data()+4+i*4)!=expected[i])throw std::runtime_error("Mixed original weapon9 descriptor");if(le32(b.data()+28)!=b.size()-start)throw std::runtime_error("Invalid weapon9 mesh span");WeaponModelAnimations out;out.meshes=decodePartMeshes({b.begin()+start,b.end()},5);for(int i=0;i<5;i++)if(out.meshes.parts[i].model!=49+i)throw std::runtime_error("Mixed weapon9 model identity");auto& program=out.programs[12];program.selector=13;program.flags=12;for(int i=0;i<6;i++){const auto* p=b.data()+32+i*12;const int model=int(le32(p)),dwell=int(le32(p+4)),mesh=int(le32(p+8)),expectedModel=i==5?49:49+i;if(model!=expectedModel||dwell!=1||mesh!=model-49)throw std::runtime_error("Mixed weapon9 wind-up frame");program.frames.push_back({model,dwell});out.frames[12].push_back(mesh);}return out;
}
struct Weapon16Assets {ScenerySprite projectileSprite;PartMeshes meshes;std::array<int,6> bounds{};ModelEffectProgram program;std::vector<int> frames;};
Weapon16Assets decodeWeapon16(const std::vector<uint8_t>& bytes){if(bytes.size()<180||bytes.size()>2*1024*1024||std::memcmp(bytes.data(),"TNW6",4)||le32(bytes.data()+4)!=2||le32(bytes.data()+8)!=12||le32(bytes.data()+12)!=6||size_t(le32(bytes.data()+16))+size_t(le32(bytes.data()+128))!=bytes.size()-144||le32(bytes.data()+132)!=1||le32(bytes.data()+136)!=30||le32(bytes.data()+140)!=0||le32(bytes.data()+20)!=11||le32(bytes.data()+24)!=193||le32(bytes.data()+28)!=0)throw std::runtime_error("Invalid original weapon16 catalog");Weapon16Assets out;out.meshes=decodePartMeshes(std::vector<uint8_t>(bytes.begin()+144,bytes.begin()+144+le32(bytes.data()+16)),7);if(out.meshes.parts[0].model!=193)throw std::runtime_error("Mixed original type11 projectile model");for(int i=0;i<6;i++)out.bounds[i]=int32_t(le32(bytes.data()+32+i*4));if(out.bounds!=std::array<int,6>{-4096,4096,-5793,5793,-4096,4096})throw std::runtime_error("Mixed original projectile11 bounds");auto art=decodeScenery(std::vector<uint8_t>(bytes.begin()+144+le32(bytes.data()+16),bytes.end()),1,1);if(art.sprites.size()!=1||!art.instances.empty()||art.sprites[0].width!=8||art.sprites[0].height!=8)throw std::runtime_error("Invalid original cannon sprite");out.projectileSprite=std::move(art.sprites[0]);out.program.selector=0x100e;out.program.flags=12;for(int i=0;i<6;i++){const auto* p=bytes.data()+56+i*12;const int model=int(le32(p)),dwell=int(le32(p+4)),mesh=int(le32(p+8));if(model!=146+i||dwell!=1||mesh!=i+1||out.meshes.parts[mesh].model!=model)throw std::runtime_error("Mixed original cannon model animation");out.program.frames.push_back({model,dwell});out.frames.push_back(mesh);}return out;}
// 4430c0 binds weapon callbacks, not projectile IDs. Weapon19's 420160
// callback creates invisible type14 through4a12f0 with shared ignition and visuals.
struct SourceWeaponRecipe {
 int projectile=-1;bool ready=false;
 static SourceWeaponRecipe lookup(int weapon){switch(weapon){case 2:return {2,true};case 3:return {3,true};case 27:return {22,true};case 64:return {53,true};case 4:return {4,true};case 8:return {8,true};case 16:return {11,true};case 19:return {14,true};case 20:return {15,true};case 21:return {16,true};case 18:return {13,true};default:return {};}}
};
std::vector<uint8_t> sourceCombatBytes(const char* suffix){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-source-combat"+suffix,std::ios::binary);if(!f)throw std::runtime_error("Missing original source combat companion; run prepare-source-combat.cjs");return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});}
void medievalWeaponModelCatalogueTests(){
 int checks=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(const char* suffix:{"-medieval-models.bin","-medieval-models-v2.bin","-medieval-models-v3.bin"}){const auto art=decodeMedievalWeaponModels(sourceCombatBytes(suffix));check(art.programs[13].selector==0x200e&&art.programs[14].selector==0x2012&&art.programs[17].frames.empty(),"Historical Medieval catalogues decode without invented weapon41 frames");}
 const auto bytes=sourceCombatBytes("-medieval-models-v4.bin");const auto art=decodeMedievalWeaponModels(bytes);check(art.meshes.parts.size()==28&&art.programs[17].selector==0x2013&&art.programs[17].flags==154&&art.programs[17].frames.size()==77&&art.frames[17].size()==77,"Original weapon41 retains its77 model frames and flags separately from75 firing visits");for(int frame=0;frame<77;++frame)check(art.programs[17].frames[frame][0]==(frame==0?321:322+(frame-1)%4)&&art.frames[17][frame]==art.programs[17].frames[frame][0]-298,"Original weapon41 catalogue retains exact model and mesh mapping");
 auto corrupt=bytes;corrupt.at(684)=255;bool rejected=false;try{decodeMedievalWeaponModels(corrupt);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed original weapon41 frame identity is rejected before publication");const auto industrialBytes=sourceCombatBytes("-industrial-models.bin");const auto industrial=decodeMedievalWeaponModels(industrialBytes);check(industrial.meshes.parts.size()==40&&industrial.programs[18].selector==0x300e&&industrial.programs[18].flags==10&&industrial.programs[19].selector==0x300f&&industrial.programs[19].flags==16,"Original Industrial model catalogue retains both new selectors and complete shared Medieval art");for(int frame=0;frame<5;++frame)check(industrial.programs[18].frames[frame]==std::array<int,2>{452+frame,1}&&industrial.frames[18][frame]==28+frame,"Industrial weapon54 exact one-tick model and mesh mapping");for(int frame=0;frame<8;++frame)check(industrial.programs[19].frames[frame]==std::array<int,2>{frame==7?457:457+frame,3}&&industrial.frames[19][frame]==(frame==7?33:33+frame),"Industrial weapon55 preserves original three-tick dwells and return pose");auto badIndustrial=industrialBytes;badIndustrial.at(1708)=1;rejected=false;try{decodeMedievalWeaponModels(badIndustrial);}catch(const std::exception&){rejected=true;}check(rejected,"Incorrect Industrial three-tick dwell is rejected before publication");const auto v6Bytes=sourceCombatBytes("-industrial-models-v6.bin");const auto v6=decodeMedievalWeaponModels(v6Bytes);check(v6.meshes.parts.size()==46&&v6.programs[20].selector==0x3010&&v6.programs[20].flags==14&&v6.frames[20].size()==7,"Weapon51 appends original3010 to complete unchanged V5 programs");for(int frame=0;frame<7;frame++)check(v6.programs[20].frames[frame]==std::array<int,2>{frame==6?442:442+frame,1}&&v6.frames[20][frame]==(frame==6?40:40+frame),"Weapon51 exact original one-tick frames and return pose map to appended meshes");for(size_t offset:{size_t(1800),size_t(1804)}){auto bad=v6Bytes;bad[offset]^=1;rejected=false;try{decodeMedievalWeaponModels(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Incorrect weapon51 frame model or dwell refuses before publication");}const auto v7Bytes=sourceCombatBytes("-industrial-models-v7.bin");const auto v7=decodeMedievalWeaponModels(v7Bytes);check(v7.meshes.parts.size()==51&&v7.programs[21].selector==0x3012&&v7.programs[21].flags==10&&v7.frames[21].size()==5,"Weapon50 original3012 appends to complete V6 catalogue");for(int frame=0;frame<5;frame++)check(v7.programs[21].frames[frame]==std::array<int,2>{437+frame,2}&&v7.frames[21][frame]==46+frame,"Weapon50 exact original two-tick model and appended mesh mapping");for(size_t offset:{size_t(1896),size_t(1900)}){auto bad=v7Bytes;bad[offset]^=1;rejected=false;try{decodeMedievalWeaponModels(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Weapon50 invalid frame or two-tick dwell refuses before publication");}const auto v8Bytes=sourceCombatBytes("-industrial-models-v8.bin");const auto v8=decodeMedievalWeaponModels(v8Bytes);check(v8.meshes.parts.size()==55&&v8.programs[22].selector==0x300d&&v8.programs[22].flags==82&&v8.frames[22].size()==41,"Weapon52 original300d appends to complete V7 catalogue");for(int frame=0;frame<41;frame++)check(v8.programs[22].frames[frame]==std::array<int,2>{448+frame%4,1}&&v8.frames[22][frame]==51+frame%4,"Weapon52 exact original41-frame model program and appended mesh mapping");for(size_t offset:{size_t(1968),size_t(1972)}){auto bad=v8Bytes;bad[offset]^=1;rejected=false;try{decodeMedievalWeaponModels(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Weapon52 invalid model or one-tick dwell refuses before publication");}std::cout<<checks<<" original shared weapon model catalogue V1-V8 decode checks passed\n";
}
const Weapon21Artwork& sharedWeapon21Artwork(){static const auto art=decodeWeapon21(sourceCombatBytes("-weapon21.bin"));return art;}
std::array<int32_t,982> decodeActorMasses(const std::vector<uint8_t>& b){if(b.size()!=16+982*4||std::memcmp(b.data(),"TNAM",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=982||le32(b.data()+12)!=4)throw std::runtime_error("Invalid original native actor mass table");std::array<int32_t,982> out{};for(int i=0;i<982;i++)out[i]=int32_t(le32(b.data()+16+i*4));if(out[980]!=6553||out[981]!=655360000)throw std::runtime_error("Mixed original wrapper/factory mass identities");return out;}
using NativeConstructorBounds=std::unordered_map<int,std::array<int32_t,6>>;
NativeConstructorBounds decodeConstructorBounds(const std::vector<uint8_t>& b,const char* magic,const std::vector<int>& ids){if(b.size()!=16+ids.size()*28||std::memcmp(b.data(),magic,4)||le32(b.data()+4)!=1||le32(b.data()+8)!=ids.size()||le32(b.data()+12)!=28)throw std::runtime_error("Invalid native constructor bounds catalog");NativeConstructorBounds out;for(size_t i=0;i<ids.size();i++){const auto* p=b.data()+16+i*28;if(int(le32(p))!=ids[i])throw std::runtime_error("Mixed native constructor model identity");std::array<int32_t,6> bounds;for(int j=0;j<6;j++)bounds[j]=int32_t(le32(p+4+j*4));for(int axis=0;axis<3;axis++)if(bounds[axis*2]>bounds[axis*2+1])throw std::runtime_error("Invalid native constructor bounds");out.emplace(ids[i],bounds);}return out;}
NativeConstructorBounds decodeResourceBounds(const std::vector<uint8_t>& b){return decodeConstructorBounds(b,"TNRB",{575,576,593,691,692,693,694,695,696,880,881,882,883,884,885,886,887,888,889,890});}
NativeConstructorBounds decodeSwitchBounds(const std::vector<uint8_t>& b){return decodeConstructorBounds(b,"TNSB",{70,223,347,485,895});}
NativeConstructorBounds decodeLiquidDripBounds(const std::vector<uint8_t>& b){return decodeConstructorBounds(b,"TNLD",{646,647,648,649,650,651,652});}
const NativeConstructorBounds& sharedLiquidDripBounds(){static const auto bounds=decodeLiquidDripBounds(sourceCombatBytes("-liquid-drip-bounds.bin"));return bounds;}
struct NativeActorTransforms {std::array<NativeActorTransformProgram,21> programs{};std::array<std::array<int32_t,12>,87> matrices{};};
NativeActorTransforms decodeActorTransforms(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=4284||std::memcmp(bytes.data(),"TNAT",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=21||le32(bytes.data()+12)!=87||le32(bytes.data()+16)!=4||le32(bytes.data()+20)!=48)throw std::runtime_error("Invalid initialized native actor transform cache");
 constexpr uint8_t spans[]{4,9,6,131,7,2,2,7,18,18,1,1,1,1,1,1,1,1,1,1,1},timing[]{129,130,1,1,129,129,129,1,1,1,160,32,160,160,160,160,160,160,160,160,160};NativeActorTransforms out;int base=0;
 for(int i=0;i<21;i++){const auto* row=bytes.data()+24+i*4;if(row[0]!=base||row[1]!=spans[i]||row[2]!=timing[i]||row[3])throw std::runtime_error("Mixed initialized actor transform descriptor");out.programs[i]={row[0],row[1],row[2]};base+=row[1]&127;}
 for(int frame=0;frame<87;frame++)for(int field=0;field<12;field++){const int32_t value=int32_t(le32(bytes.data()+108+frame*48+field*4));if(std::abs(int64_t(value))>16*65536)throw std::runtime_error("Unsupported native actor transform coefficient");out.matrices[frame][field]=value;}
 for(int selector:{4,7,8,9}){const auto& p=out.programs[selector];for(int frame=p.base;frame<p.base+(p.span&127);frame++){const auto& m=out.matrices[frame];if(m[0]<=0||m[0]>2*65536)throw std::runtime_error("Uninitialized generated actor transform matrix");for(int field=0;field<12;field++)if(m[field]!=((field==0||field==5||field==10)?m[0]:0))throw std::runtime_error("Mixed generated actor transform matrix");}}
 return out;
}
const NativeActorTransforms& sharedActorTransforms(){static const auto data=decodeActorTransforms(sourceCombatBytes("-actor-transforms.bin"));return data;}
//47e110/47e2e0/484e50/49a240: keep base-pose commit, active transform
//application and499f00 snapshot as distinct phases. Inactive clocks do not
//rebuild world matrices or reset the last applied animation frame.
struct NativeActorCachedPose {
 using Matrix=std::array<int32_t,12>;
 static Matrix identity(){return {65536,0,0,0,0,65536,0,0,0,0,65536,0};}
 static int32_t shift(int32_t value){return value>=0?value/256:-int32_t((-int64_t(value)+255)/256);}
 static int32_t add(int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));}
 static int32_t term(int32_t a,int32_t b){return int32_t(uint32_t(int64_t(shift(a))*shift(b)));}
 static Matrix multiply(const Matrix& a,const Matrix& b){Matrix out{};for(int row=0;row<3;row++){for(int column=0;column<3;column++)for(int i=0;i<3;i++)out[row*4+column]=add(out[row*4+column],term(a[row*4+i],b[i*4+column]));out[row*4+3]=a[row*4+3];for(int i=0;i<3;i++)out[row*4+3]=add(out[row*4+3],term(a[row*4+i],b[i*4+3]));}return out;}
 bool known=false;Matrix local=identity(),world=identity(),previousWorld=identity();std::array<int32_t,3> logicalPosition{},previousPosition{};std::array<int16_t,3> angles{},previousAngles{};int appliedFrame=-1;
 void commitBase(const Matrix& base,const Matrix* parentBase=nullptr){local=base;for(int axis=0;axis<3;axis++)logicalPosition[axis]=base[axis*4+3];world=parentBase?multiply(*parentBase,local):local;appliedFrame=-1;if(!known){previousWorld=world;previousPosition=logicalPosition;previousAngles=angles;}known=true;}
 //484fd0 unparented translation preserves cached rotation;4853a0 shifts
 //descendant world centers without changing local or previous matrices.
 //484fd0: local rotation stays cached; a parent recomposes the full applied
 //matrix through47e2e0. Return the wrapped world delta for4853a0 descendants.
 std::array<int32_t,3> setLocalTranslation(const std::array<int32_t,3>& at,const Matrix* parentApplied=nullptr){
  if(!known)throw std::runtime_error("Unknown native translation pose");const auto previous=world;
  for(int axis=0;axis<3;axis++)logicalPosition[axis]=local[axis*4+3]=at[axis];
  if(parentApplied){world=multiply(*parentApplied,local);appliedFrame=-1;}else for(int axis=0;axis<3;axis++)world[axis*4+3]=at[axis];
  std::array<int32_t,3> delta{};for(int axis=0;axis<3;axis++)delta[axis]=add(world[axis*4+3],int32_t(0u-uint32_t(previous[axis*4+3])));return delta;
 }
 void setRootTranslation(const std::array<int32_t,3>& at){setLocalTranslation(at);}
 void translateWorld(const std::array<int32_t,3>& delta){if(known)for(int axis=0;axis<3;axis++)world[axis*4+3]=add(world[axis*4+3],delta[axis]);}
 void snapshot(){if(known){previousWorld=world;previousPosition=logicalPosition;previousAngles=angles;}}
 bool applyAnimation(const NativeActorTransformClock& clock,const NativeActorTransforms& data,const Matrix* parentApplied=nullptr){
  if(!known||!clock.active())return false;if(clock.program>=21)throw std::runtime_error("Invalid cached actor transform program");const auto& program=data.programs[clock.program];if(clock.frame<program.base||clock.frame>=int(program.base)+(program.span&127))throw std::runtime_error("Invalid cached actor transform frame");
  Matrix animated;if(clock.beforeLocal()){animated=multiply(data.matrices[clock.frame],local);for(int row=0;row<3;row++)animated[row*4+3]=local[row*4+3];}else animated=multiply(local,data.matrices[clock.frame]);
  const auto root=identity();world=multiply(parentApplied?*parentApplied:root,animated);appliedFrame=clock.frame;return true;
 }
};
//49af60 grounded roots /49b530 free roots. Ground alignment/projection
//occurs between prepare and finish, so compare angles after that callback.
struct NativeRootPoseUpdate {
 enum Action {None,Rotate,Translate,FullPose};
 struct Preparation {bool free=false,moved=false,forced=false,contact=false,align=false,project=false;};
 struct Decision {Action action=None;bool rebuildBounds=false,forced=false;bool stampsGrid()const{return action==Translate||action==FullPose;}uint32_t flagsAfter(uint32_t flags)const{if(stampsGrid())flags|=0x1000u;if(action==None)flags&=~0x1000u;if(forced)flags&=~0x400u;return flags;}};
 static Preparation prepare(uint32_t flags,bool free,const std::array<int32_t,3>& current,const std::array<int32_t,3>& previous){Preparation out;out.free=free;out.moved=current!=previous;out.forced=(flags&0x400u)!=0;out.contact=(flags&0x20u)!=0;out.project=!free&&(out.moved||out.forced);out.align=out.project&&(flags&0x800u);return out;}
 static Decision finish(const Preparation& before,const std::array<int16_t,3>& angles,const std::array<int16_t,3>& previousAngles,bool children){Decision result;result.forced=before.forced;const bool turned=angles!=previousAngles;if(before.forced)result.action=FullPose;else if(before.moved)result.action=turned?FullPose:Translate;else if(turned||(before.free&&before.contact))result.action=Rotate;result.rebuildBounds=children&&(result.action==Rotate||result.action==FullPose);return result;}
 //Grid removal/insertion belongs to the pose setter itself (484fd0/485460).
 //4895f0 follows it, writing bounds only; no implicit restamp or radius rebuild.
 template<class Pose,class Bounds> static void apply(const Decision& decision,uint32_t& flags,Pose pose,Bounds bounds){if(decision.action!=None)pose(decision.action);flags=decision.flagsAfter(flags);if(decision.rebuildBounds)bounds();}

};
//49ae00 integrates logical XYZ once, then runs each native class's pose
//and subclass/member phases. Root contacts and animation belong to callers.
struct NativeRootPoseDispatch {
 enum Stage {GeneralPose,ComponentMotion,TankPose,TankMembers,MagnetMotion,CarrierMotion,FactoryMotion,TransmitterMotion,ReceiverMotion};
 template<class Visit> static void step(int nativeClass,std::array<int32_t,3>& logical,const std::array<int32_t,3>& velocity,Visit visit){
  for(int axis=0;axis<3;axis++)logical[axis]=NativeActorCachedPose::add(logical[axis],velocity[axis]);
  switch(nativeClass){
   case 1:visit(ComponentMotion);visit(GeneralPose);break;
   case 2:visit(TankPose);visit(TankMembers);break;
   case 10:visit(MagnetMotion);visit(GeneralPose);break;
   case 11:visit(CarrierMotion);visit(GeneralPose);break;
   case 13:visit(GeneralPose);visit(FactoryMotion);break;
   case 17:visit(GeneralPose);visit(TransmitterMotion);break;
   case 30:visit(GeneralPose);visit(ReceiverMotion);break;
   default:visit(GeneralPose);break;
  }
 }
};
//499f80 wake/sleep gates and49a360 held-root constraint. Logical history
//is compared before motion; sleeping is decided after contacts, before animation.
struct NativeRootPhysicalClock {
 static bool begin(uint32_t& flags,uint16_t mode,const std::array<int32_t,3>& logical,const std::array<int32_t,3>& previous,const std::array<int16_t,3>& angles,const std::array<int16_t,3>& previousAngles){
  if((flags&0x2000u)&&!(flags&1u)&&((flags&0x1420u)||(mode&1u)||logical!=previous||angles!=previousAngles))flags|=1u;
  return (flags&1u)!=0;
 }
 static void constrain(uint32_t& flags,std::array<int32_t,3>& velocity){if(flags&0x200u){velocity={};flags&=~0x20u;}}
 static bool contacts(uint32_t flags,bool unparented){return unparented&&!(flags&0x200u);}
 static void finish(uint32_t& flags,uint16_t mode,bool unparented){if(unparented&&(flags&0x2001u)==0x2001u&&!(mode&1u)&&!(flags&0x1420u))flags&=~1u;}
};
//48c840/485600 leave both liquid bytes zero in a new common actor.
//49dcf0 refreshes exposure on EVERY immersed visit;49df60 clears only wet
//mode. Ring and material callbacks are separate ordered dispatcher events.
//40be50/40bb30: only acid (material3) retains a root shadow.
//49dcf0/49df60 call474ec0/474ea0 on the root graphic before child traversal.
struct NativeLiquidShadowState {
 uint8_t graphicFlags=0;bool known=false;
 void initialize(bool hasShadow){graphicFlags=uint8_t(hasShadow?0x18:0);known=true;}
 bool visible()const{return known&&(graphicFlags&0x18)==0x18;}
 //474ea0/474ec0 also serve48a180 bottom/upper attachment graphics.
 bool assemblyPosition(bool bottom){if(!known)return false;if(graphicFlags&8u){if(bottom)graphicFlags|=0x10u;else graphicFlags&=uint8_t(~0x10u);}return true;}
 bool contact(int material,bool root){if(!known||material<0||material>=7)return false;if(root&&(graphicFlags&8u)&&material!=3)graphicFlags&=uint8_t(~0x10u);return true;}
 bool exit(bool root){if(!known)return false;if(root&&(graphicFlags&8u))graphicFlags|=0x10u;return true;}
};
struct NativeActorLiquidState {
 uint8_t material=0,remaining=0;
 struct Event {bool contact=false,entered=false,left=false,ring=false,rootUpdate=false,exitCallback=false;uint8_t encountered=7,remembered=0;};
 bool refresh(uint32_t& flags,ContactMotionMode& mode,int32_t appliedY,int32_t lower,int32_t surface,int encountered,bool sheep,Event& out){
  Event event;event.remembered=material;if(flags&0x10000000u){out=event;return true;}if(!(mode.known&2u)||encountered<0||encountered>7)return false;event.encountered=uint8_t(encountered);const bool wet=(mode.bits&2u)!=0;
  if(surface&&NativeActorCachedPose::add(appliedY,lower)<surface){event.ring=!wet;if(encountered!=7){event.contact=event.rootUpdate=true;event.entered=!wet;mode.bits|=2u;flags|=0x8000000u;material=uint8_t(encountered);remaining=sheep?64:16;}}
  else if(wet){mode.bits&=uint16_t(~2u);event.left=event.ring=true;event.exitCallback=encountered!=7;}
  event.remembered=material;out=event;return true;
 }
};
//49ee20's seven descriptors: contact, root-update, exit. All exit
//slots are null; exitMaterialLookup is an eligibility query, not a callback.
struct NativeLiquidMaterialCallbacks {
 enum Contact {BlackSheep,RestorePerformance,MudPerformance,ClearProtection,Quicksand};enum Root {NoRoot,LavaRoot,AcidRoot};
 struct Policy {Contact contact=BlackSheep;Root root=NoRoot;bool exit=false;};
 //Common header mutations are shared by all physical classes; subtype effects follow separately.
 static bool common(const Policy& policy,uint32_t& flags,bool preflight=false){if(policy.contact==ClearProtection){if(!preflight)flags&=~0x20000u;return true;}if(policy.contact==Quicksand){if(!preflight)flags|=16u;return true;}return false;}
 static bool lookup(int material,Policy& out){if(material<0||material>6)return false;Policy policy;switch(material){case 0:policy.contact=BlackSheep;policy.root=LavaRoot;break;case 1:case 4:policy.contact=RestorePerformance;break;case 2:policy.contact=MudPerformance;break;case 3:policy.contact=BlackSheep;policy.root=AcidRoot;break;case 5:policy.contact=ClearProtection;break;case 6:policy.contact=Quicksand;break;}out=policy;return true;}
};
//49dcf0/49df60: lower recursive liquid callbacks, separate from49dad0's
//root gate, forces, root-update callback and final transition ring.
struct NativeLiquidHierarchy {
 using Handle=WorldActorLedger::Handle;
 struct View {uint32_t* flags=nullptr;ContactMotionMode* mode=nullptr;NativeActorLiquidState* liquid=nullptr;NativeLiquidShadowState* shadow=nullptr;const int32_t* appliedY=nullptr;const int32_t* lower=nullptr;bool sheep=false,graphic=false;std::function<bool(int,bool,bool)> nativeShadow={};
 //A native projectile exposes its actual uint16 mode word; no copied motion state.
 uint16_t* nativeMode=nullptr;uint16_t* modeStorage()const{return mode?&mode->bits:nativeMode;}void knowWet()const{if(mode)mode->known|=2u;}
 };
 struct Services {
  std::function<bool(Handle,View&)> view;
  //49dcf0/49df60 can continue through a released header and raw UID
  //lookups. Ordinary active trees retain the stricter link checks below.
  std::function<bool(Handle,NativePhysicalLinks::Node&)> topology;
  std::function<bool(Handle,int,bool)> contact,entry,exit;
  std::function<bool(Handle,int&)> material;
  std::function<void(const char*,Handle)> failure;
 };
 struct Item {Handle actor;NativePhysicalLinks::Node links;View view;};
 struct Phase {size_t index=0;bool before=false;};
 static bool collect(const NativePhysicalLinks& links,Handle actor,const Services& services,std::vector<Item>& items,std::vector<Phase>& order){
  const auto fail=[&](const char* why,Handle who){if(services.failure)services.failure(why,who);return false;};
  const auto read=[&](Handle who,NativePhysicalLinks::Node& node){if(services.topology)return services.topology(who,node);if(!links.tracked(who))return false;node=links.nodes[who.slot];return true;};
  NativePhysicalLinks::Node root;if(!services.view||!read(actor,root))return fail("root-links",actor);std::array<bool,512> seen{};
  const auto walk=[&](auto&& self,Handle current,Handle parent)->bool{
   NativePhysicalLinks::Node node;if(current.slot<0||current.slot>=512||seen[current.slot]||!read(current,node))return fail("cycle-or-untracked",current);if(!services.topology&&(!NativePhysicalLinks::same(node.parent,parent)||(parent.slot>=0&&!links.tracked(parent))))return fail("parent",current);
   View view;if(!services.view(current,view)||!view.flags||!view.modeStorage()||!view.liquid||!view.appliedY||!view.lower||(parent.slot<0&&view.graphic&&(!view.shadow||!view.shadow->known)))return fail("view",current);
   for(const auto& item:items)if(item.view.flags==view.flags||item.view.modeStorage()==view.modeStorage()||item.view.liquid==view.liquid)return fail("aliased-owner",current);
   seen[current.slot]=true;const size_t index=items.size();items.push_back({current,node,view});order.push_back({index,true});
   if(node.first.slot>=0){if(!services.topology&&(!links.tracked(node.first)||links.nodes[node.first.slot].previous.slot>=0))return fail("first-link",current);if(!self(self,node.first,current))return false;}
   if(node.next.slot>=0){if(!services.topology&&(!links.tracked(node.next)||!NativePhysicalLinks::same(links.nodes[node.next.slot].previous,current)))return fail("next-link",current);if(!self(self,node.next,parent))return false;}
   order.push_back({index,false});return true;
  };return walk(walk,actor,root.parent);
 }
 static bool run(const NativePhysicalLinks& links,Handle actor,int32_t surface,int material,bool leaving,const Services& services,bool preflight=false){
  const auto fail=[&](const char* why,Handle who){if(services.failure)services.failure(why,who);return false;};
  if(!leaving&&(material<0||material>=7))return fail("material-range",actor);std::vector<Item> items;std::vector<Phase> order;if(!collect(links,actor,services,items,order))return false;
  for(const auto& item:items)if(item.links.parent.slot<0&&item.view.graphic&&item.view.nativeShadow&&!item.view.nativeShadow(material,leaving,true))return fail("root-shadow",item.actor);
  //Admission is read-only. Original callbacks then consume live owner fields
  //in source recursion order, rather than publishing a cached whole-tree copy.
  for(const auto& phase:order){if(phase.before)continue;const auto& item=items[phase.index];const auto& v=item.view;const bool root=item.links.parent.slot<0;
   if(leaving){int encountered=7;if(!services.material||!services.material(item.actor,encountered)||encountered<0||encountered>7)return fail("exit-material",item.actor);if(encountered!=7){NativeLiquidMaterialCallbacks::Policy policy;if(!NativeLiquidMaterialCallbacks::lookup(encountered,policy)||(policy.exit&&(!services.exit||!services.exit(item.actor,encountered,true))))return fail("exit-callback",item.actor);}}
   else if(NativeActorCachedPose::add(*v.appliedY,*v.lower)<surface){if(root&&(!v.mode||!(v.mode->known&2u)))return fail("wet-owner",item.actor);if(!services.contact||!services.contact(item.actor,material,true))return fail("contact-callback",item.actor);if(root&&!(*v.modeStorage()&2u)&&(!services.entry||!services.entry(item.actor,material,true)))return fail("entry-callback",item.actor);}
  }
  if(preflight)return true;
  for(const auto& phase:order){const auto& item=items[phase.index];auto v=item.view;const bool root=item.links.parent.slot<0;if(phase.before){if(root&&v.graphic){const bool ready=v.nativeShadow?v.nativeShadow(material,leaving,false):(leaving?v.shadow->exit(true):v.shadow->contact(material,true));if(!ready)throw std::runtime_error("Native liquid hierarchy lost admitted root shadow");}continue;}
   if(leaving){*v.modeStorage()&=uint16_t(~2u);v.knowWet();int encountered=7;if(!services.material(item.actor,encountered)||encountered<0||encountered>7)throw std::runtime_error("Native liquid exit lost material lookup");if(encountered!=7){NativeLiquidMaterialCallbacks::Policy policy;NativeLiquidMaterialCallbacks::lookup(encountered,policy);if(policy.exit&&!services.exit(item.actor,encountered,false))throw std::runtime_error("Native liquid exit lost admitted callback");}continue;}
   if(NativeActorCachedPose::add(*v.appliedY,*v.lower)>=surface)continue;const bool entered=root&&!(*v.modeStorage()&2u);*v.modeStorage()|=2u;v.knowWet();*v.flags|=0x8000000u;v.liquid->material=uint8_t(material);v.liquid->remaining=v.sheep?64:16;
   if(!services.contact(item.actor,material,false))throw std::runtime_error("Native liquid hierarchy lost admitted contact callback");if(entered&&!services.entry(item.actor,material,false))throw std::runtime_error("Native liquid hierarchy lost admitted root entry callback");
  }return true;
 }
};
void nativeLiquidHierarchyTests(){
 using Hierarchy=NativeLiquidHierarchy;using Handle=WorldActorLedger::Handle;int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger actors;NativePhysicalLinks links(actors);const auto root=actors.allocate(),a=actors.allocate(),b=actors.allocate(),c=actors.allocate();check(links.observe(root,{})&&links.attach(a,root)&&links.attach(b,root)&&links.attach(c,a),"Liquid hierarchy uses genuine child and next-sibling links");
 struct State {uint32_t flags=0;ContactMotionMode mode;NativeActorLiquidState liquid;NativeLiquidShadowState shadow;int32_t y=0,lower=0;};std::array<State,4> states;Hierarchy::Services services;std::vector<int> events,queries;
 services.view=[&](Handle actor,Hierarchy::View& out){auto& v=states[actor.slot];out={&v.flags,&v.mode,&v.liquid,&v.shadow,&v.y,&v.lower,NativePhysicalLinks::same(actor,c),true};return true;};
 services.contact=[&](Handle actor,int material,bool preview){if(preview)return true;const auto& v=states[actor.slot];check((v.mode.bits&2u)&&(v.flags&0x8000000u)&&v.liquid.material==material&&v.liquid.remaining==(NativePhysicalLinks::same(actor,c)?64:16),"Recursive material callback sees its own committed native exposure before source root entry");events.push_back(actor.slot);return true;};services.entry=[&](Handle actor,int,bool preview){if(!preview){check(NativePhysicalLinks::same(actor,root),"Only unparented liquid actor emits root entry");events.push_back(100+actor.slot);}return true;};services.material=[&](Handle actor,int& material){queries.push_back(actor.slot);material=actor.slot%8;return true;};
 auto reset=[&](){for(auto& v:states){v={};v.mode.known=3;v.mode.bits=1;v.shadow.initialize(true);v.liquid={4,9};}states[c.slot].flags=0x10000000u;states[b.slot].y=10;events.clear();queries.clear();};
 for(int material=0;material<7;material++){reset();check(Hierarchy::run(links,root,10,material,false,services,true)&&events.empty()&&states[root.slot].liquid.remaining==9&&states[c.slot].flags==0x10000000u&&states[root.slot].shadow.visible(),"Whole recursive contact admission publishes no shadow exposure callback or child flag");check(Hierarchy::run(links,root,10,material,false,services)&&events==std::vector<int>{c.slot,a.slot,root.slot,100+root.slot},"Native child then next-sibling recursion precedes current actor contact and root entry");check(states[b.slot].liquid.material==4&&states[b.slot].liquid.remaining==9&&!(states[b.slot].mode.bits&2u),"Exact-surface child remains unchanged while immersed siblings refresh");check(states[root.slot].shadow.visible()==(material==3)&&states[a.slot].shadow.visible()&&states[c.slot].shadow.visible(),"Only root shadow changes before descendants and acid retains it");events.clear();check(Hierarchy::run(links,root,10,material,false,services)&&events==std::vector<int>{c.slot,a.slot,root.slot},"Repeated immersion refreshes descendants without repeating root entry");
  states[c.slot].mode.known=0;queries.clear();const auto remaining=states[c.slot].liquid.remaining;check(Hierarchy::run(links,root,0,7,true,services)&&queries==std::vector<int>{c.slot,a.slot,b.slot,root.slot,c.slot,a.slot,b.slot,root.slot},"Exit material reads follow child-sibling-current postorder in admission and actual source phases");for(const auto& v:states)check(!(v.mode.bits&2u)&&(v.mode.known&2u),"Recursive exit writes known clear wet state including previously unknown children");check(states[c.slot].liquid.remaining==remaining&&states[c.slot].liquid.material==material&&states[root.slot].shadow.visible(),"Exit restores root shadow while preserving native child residue and material");
 }
 reset();auto ready=services.contact;services.contact=[&](Handle actor,int material,bool preview){return !NativePhysicalLinks::same(actor,a)&&ready(actor,material,preview);};check(!Hierarchy::run(links,root,10,1,false,services)&&events.empty()&&states[root.slot].shadow.visible()&&states[c.slot].liquid.remaining==9,"Missing later recursive callback refuses before earlier shadow or child writes");services.contact=ready;auto view=services.view;services.view=[&](Handle actor,Hierarchy::View& out){if(!view(actor,out))return false;if(NativePhysicalLinks::same(actor,c))out.flags=&states[a.slot].flags;return true;};check(!Hierarchy::run(links,root,10,1,false,services)&&events.empty(),"Two actor identities cannot alias canonical liquid field storage");services.view=view;const auto previous=links.nodes[c.slot].parent;links.nodes[c.slot].parent=b;check(!Hierarchy::run(links,root,10,1,false,services)&&events.empty(),"Malformed live hierarchy refuses without consuming earlier source events");links.nodes[c.slot].parent=previous;check(!Hierarchy::run(links,root,10,7,false,services),"Contact callback refuses sentinel material rather than inventing exposure");reset();int failures=0;std::string failure;Handle rejected;services.failure=[&](const char* why,Handle actor){++failures;failure=why;rejected=actor;};services.view=[&](Handle actor,Hierarchy::View& out){return !NativePhysicalLinks::same(actor,c)&&view(actor,out);};check(!Hierarchy::run(links,root,10,1,false,services,true)&&failures==1&&failure=="view"&&NativePhysicalLinks::same(rejected,c)&&events.empty(),"Failure observation identifies the exact rejected child without committing callbacks");services.view=view;failures=0;services.contact=[&](Handle actor,int material,bool preview){return !NativePhysicalLinks::same(actor,c)&&ready(actor,material,preview);};check(!Hierarchy::run(links,root,10,1,false,services,true)&&failures==1&&failure=="contact-callback"&&NativePhysicalLinks::same(rejected,c)&&events.empty(),"Failure observation distinguishes a rejected material callback without changing admission");std::cout<<checks<<" native recursive liquid contact exit and canonical ownership checks passed\n";
}
//49bf00/49c2e0: tank2 uses a dedicated terrain preparation and
//fixed XZ wrapper envelope, not4895f0's union of descendant extents.
struct NativeTankRootPoseUpdate {
 struct Preparation {NativeRootPoseUpdate::Preparation root;bool terrain=false;};
 //49c000 is mandatory on forced/moved paths, but dispatches ground, free
 //track-bit1-clear and free amphibious preparation separately. It is not a
 //request to apply generic ground projection/alignment to every tank.
 static Preparation prepare(uint32_t flags,const std::array<int32_t,3>& current,const std::array<int32_t,3>& previous){Preparation before;before.root=NativeRootPoseUpdate::prepare(flags,false,current,previous);before.terrain=before.root.moved||before.root.forced;before.root.project=before.root.align=false;return before;}
 static NativeRootPoseUpdate::Decision finish(const Preparation& before,const std::array<int16_t,3>& angles,const std::array<int16_t,3>& previous){return NativeRootPoseUpdate::finish(before.root,angles,previous,true);}
 static std::array<int32_t,6> bounds(int32_t baseMinimum,int32_t topMaximum,int32_t topLocalY){return {-32768,32768,baseMinimum,NativeActorCachedPose::add(topMaximum,topLocalY),-32768,32768};}
 static constexpr int32_t radius=32768;
};
//4897e0 successful raw attachment motion, before graphic/type registration
//and the unconditional template/history/graphic/derived-state follow-up.
struct NativeComponentAttachmentMotion {
 using Vec=std::array<int32_t,3>;
 struct Result {int32_t mass=0;Vec rootVelocity{},childVelocity{},childPosition{};};
 static int32_t momentum(int32_t mass,int32_t velocity){return nativeFloatCallInteger(static_cast<long double>(mass)*velocity/65536.0L);}
 static int32_t velocity(int32_t childMass,int32_t childVelocity,int32_t rootMass,int32_t rootVelocity){
  const int32_t mass=NativeActorCachedPose::add(childMass,rootMass),sum=NativeActorCachedPose::add(momentum(childMass,childVelocity),momentum(rootMass,rootVelocity));
  return mass?nativeFloatCallInteger(static_cast<long double>(sum)/mass*65536.0L):INT32_MIN;
 }
 static Result prepare(int32_t childMass,const Vec& childVelocity,int32_t rootMass,const Vec& rootVelocity,int previousCount,int32_t topLocalY,int32_t topMaximum,int32_t childMinimum){
  Result out;out.mass=NativeActorCachedPose::add(rootMass,childMass);for(int axis=0;axis<3;axis++)out.rootVelocity[axis]=velocity(childMass,childVelocity[axis],rootMass,rootVelocity[axis]);
  out.childVelocity={0,NativeActorCachedPose::add(childVelocity[1],32768),0};
  if(previousCount)out.childPosition[1]=NativeActorCachedPose::add(NativeActorCachedPose::add(topMaximum,int32_t(0u-uint32_t(childMinimum))),topLocalY);return out;
 }
};
//43d2f0/43d350/43d470: shared on-screen text FIFO. Twenty storage slots
//use one empty slot to distinguish full from empty. These are UTF-16 code
//units, not UTF-8 bytes; source length words survive text truncation.
struct NativeMessageQueue {
 struct Message {std::u16string text,caption;uint16_t textLength=0,captionLength=0;};
 std::array<Message,20> entries{};unsigned write=0,read=0;
 void initialize(){entries={};write=read=0;}
 bool push(const std::u16string& text,uint16_t textLength,const std::u16string& caption,uint16_t captionLength){
  const auto next=(write+1)%entries.size();if(next==read)return false;
  Message message;message.text=text.substr(0,text.find(char16_t(0)));message.caption=caption.substr(0,caption.find(char16_t(0)));
  if(textLength>=150&&message.text.size()>149)message.text.resize(149);
  if(captionLength>=10&&message.caption.size()>9)message.caption.resize(9);
  message.textLength=textLength;message.captionLength=captionLength;entries[write]=std::move(message);write=unsigned(next);return true;
 }
 bool pop(Message& message){if(read==write)return false;message=entries[read];read=unsigned((read+1)%entries.size());return true;}
};
//48c940/489c10/489ba0: eight special-build recognition records. These
//are cheat callbacks, not mission-objective or reinforcement templates.
struct NativeConstructionRecognition {
 struct Entry {uint8_t completed=0,count=0;std::array<uint32_t,10> models{};uint32_t callback=0;};
 std::array<Entry,8> entries{};
 enum Result {Unknown=-1,NoMatch=0,Activated=1,AlreadyComplete=2};
 NativeConstructionRecognition(){initialize();}
 void initialize(){
  //The original reset loop clears only records0..4; records5..7 retain
  //their completion bytes on repeated initialization. Used recipes follow.
  for(int i=0;i<5;i++){entries[i].completed=0;entries[i].callback=0;}
  const std::array<std::array<uint32_t,5>,8> models{{{{0,8,9,10,0}},{{0,10,37,37,37}},{{283,294,295,296,0}},{{422,433,434,435,0}},{{422,433,434,49,0}},{{422,433,434,183,0}},{{422,433,434,321,0}},{{422,433,434,464,0}}}};
  constexpr uint32_t callbacks[]={0x48cae0,0x48cbc0,0x48cc40,0x48ccc0,0x48cd40,0x48cd50,0x48cd60,0x48cd70};
  for(size_t i=0;i<entries.size();i++){auto& entry=entries[i];entry.count=i==1?5:4;for(int n=0;n<entry.count;n++)entry.models[n]=models[i][n];entry.callback=callbacks[i];}
 }
 template<class Read> static Result matches(const Entry& entry,int count,Read read){
  if(count!=entry.count)return NoMatch;if(count<0||count>10)return Unknown;
  for(int i=0;i<count;i++){uint16_t model;if(!read(i,model))return Unknown;if(uint32_t(model)!=entry.models[i])return NoMatch;}return Activated;
 }
 template<class Read,class Ready,class Dispatch> Result check(int count,Read read,Ready ready,Dispatch dispatch,int* selected=nullptr){
  for(size_t index=0;index<entries.size();index++){auto& entry=entries[index];const auto match=matches(entry,count,read);if(match==Unknown)return Unknown;if(match==NoMatch)continue;
   //A completed first match stops the original scan, even if another recipe
   //later in the table would also match. Latch precedes callback invocation.
   if(entry.completed){if(selected)*selected=int(index);return AlreadyComplete;}
   if(entry.callback&&!ready(entry.callback))return Unknown;
   entry.completed=1;if(selected)*selected=int(index);if(entry.callback)dispatch(entry.callback,entry,int(index));return Activated;
  }if(selected)*selected=-1;return NoMatch;
 }
};
//48a1e0 private+d2: retain its numeric meaning without borrowing the
//portable ready/owner predicate.61738c is sine[227] in the617000 table.
struct NativeTankAssemblyDerived {
 static int32_t value(int32_t mass,uint8_t capacity,uint8_t demand,int32_t sine227){
  if(demand>capacity)return 0;const int32_t angleTerm=nativeFloatCallInteger(static_cast<long double>(sine227)*-8192/65536.0L);const int32_t square=nativeFloatCallInteger(static_cast<long double>(angleTerm)*angleTerm/65536.0L);const int32_t weighted=nativeFloatCallInteger(static_cast<long double>(mass)*square/65536.0L);return weighted>=0?weighted/2:-int32_t((-int64_t(weighted)+1)/2);
 }
};
//Event-owned subset of type2 private bytes used by4897e0. Loaded roots
//stay unknown until their original constructor/attachment profile is bound.
//485ab0/4897e0/48a480: raw privateEC words survive between topology events.
//85c40 reads count+1 words; word10 aliases private100's graphic health sum.
struct NativeTankMemberUidStorage {
 bool known=false;uint8_t count=0;std::array<uint16_t,10> words{};
 void constructor(){*this={};known=true;}
 bool append(uint16_t uid){if(!known||count>=words.size())return false;words[count++]=uid;return true;}
 bool remove(unsigned index){if(!known||index>=count)return false;for(unsigned i=index;i+1<count;++i)words[i]=words[i+1];words[--count]=0xffff;return true;}
 bool publish(const std::vector<uint16_t>& live){if(!known||live.size()>words.size())return false;const auto old=count;for(size_t i=0;i<live.size();++i)words[i]=live[i];for(size_t i=live.size();i<old;++i)words[i]=0xffff;count=uint8_t(live.size());return true;}
 bool read(unsigned index,bool healthKnown,uint16_t healthSum,uint16_t& value)const{if(!known||index>words.size())return false;if(index==words.size()){if(!healthKnown)return false;value=healthSum;}else value=words[index];return true;}
};
struct NativeTankAttachmentRegistration {
 bool known=false,pickupKnown=false;uint16_t graphicHealthSum=0;uint8_t capacity=0,demand=0,eraFlags=5,pickupCategory=4,owner=255;
 //Some ordinary topology transitions have replayed the original owner byte
 //without replaying capacity,health and pickup. Admit only that proven read.
 bool ownerKnown=false,motorPowerKnown=false,graphicHealthKnown=false;
 bool motorPowerReady()const{return known||motorPowerKnown;}
 void observeMotorPower(bool powered){eraFlags=uint8_t(powered?eraFlags|0x20u:eraFlags&~0x20u);motorPowerKnown=true;}
 bool ownerReady()const{return known||ownerKnown;}
 void observeOwner(uint8_t value){owner=value;ownerKnown=true;}
 bool graphicHealthReady()const{return known||graphicHealthKnown;}
 void observeGraphicHealth(uint16_t value){graphicHealthSum=value;graphicHealthKnown=true;}
 void constructor(){*this={};known=pickupKnown=ownerKnown=graphicHealthKnown=true;}
 void observeEra(uint8_t era){if((eraFlags&7u)==5u||era!=5u)eraFlags=uint8_t((eraFlags&~7u)|(era&7u));}
 static int rangeWord(int32_t value){const uint16_t bits=uint16_t(value/256);return (bits<32768?int(bits):int(bits)-65536)*256;}
 static void addWeaponRange(std::array<int,2>& range,int32_t minimum,int32_t maximum,bool first){const std::array<int,2> incoming{rangeWord(minimum),rangeWord(maximum)};if(first)range=incoming;else{range[0]=std::min(range[0],incoming[0]);range[1]=std::max(range[1],incoming[1]);}}
};
//4895f0 writes only six cached local extents. Keep these independent
//of pose matrices, already-stamped grid rectangles and cached radii.
struct NativeActorContactBounds {
 using Handle=WorldActorLedger::Handle;
 struct Entry {Handle actor;std::array<int32_t,6> bounds{};};
 WorldActorLedger& ledger;std::vector<Entry> entries;
 explicit NativeActorContactBounds(WorldActorLedger& actors):ledger(actors),entries(512){}
 bool known(Handle actor)const{return ledger.valid(actor)&&entries[actor.slot].actor.slot==actor.slot&&entries[actor.slot].actor.generation==actor.generation;}
 bool initialize(Handle actor,const std::array<int32_t,6>& bounds){if(!ledger.valid(actor))return false;entries[actor.slot]={actor,bounds};return true;}
 const std::array<int32_t,6>* local(Handle actor)const{return known(actor)?&entries[actor.slot].bounds:nullptr;}
 bool writeWorld(Handle actor,const std::array<int32_t,3>& center,const std::array<int32_t,6>& world){if(!known(actor))return false;auto& bounds=entries[actor.slot].bounds;for(int i=0;i<6;i++)bounds[i]=int32_t(uint32_t(world[i])-uint32_t(center[i/2]));return true;}
 bool world(Handle actor,const std::array<int32_t,3>& center,std::array<int32_t,6>& out)const{const auto* bounds=local(actor);if(!bounds)return false;for(int i=0;i<6;i++)out[i]=int32_t(uint32_t(center[i/2])+uint32_t((*bounds)[i]));return true;}
 //48ad10 modifies XZ only.48b0a0 restores nominal magnet bounds on release.
 bool expandXZ(Handle actor,const std::array<int32_t,6>& child){if(!known(actor))return false;auto& bounds=entries[actor.slot].bounds;for(int axis:{0,4}){bounds[axis]=std::min(bounds[axis],child[axis]);bounds[axis+1]=std::max(bounds[axis+1],child[axis+1]);}return true;}
};
const NativeConstructorBounds& sharedSwitchBounds(){static const auto bounds=decodeSwitchBounds(sourceCombatBytes("-switch-bounds.bin"));return bounds;}
const NativeConstructorBounds& sharedResourceBounds(){static const auto bounds=decodeResourceBounds(sourceCombatBytes("-resource-bounds.bin"));return bounds;}
const std::array<int32_t,982>& sharedActorMasses(){static const auto mass=decodeActorMasses(sourceCombatBytes("-actor-mass.bin"));return mass;}
const SheepShotDeathArtwork& sharedSheepShotDeathArtwork(){static const auto art=decodeSheepShotDeath(sourceCombatBytes("-sheep-death.bin"));return art;}
SourceCombatData decodeSourceCombat(const std::vector<uint8_t>& b){
 if(b.size()!=6889||std::memcmp(b.data(),"TNWC",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=80||le32(b.data()+12)!=61||le32(b.data()+16)!=72||le32(b.data()+20)!=17||le32(b.data()+24)!=2)throw std::runtime_error("Invalid original source combat data");SourceCombatData out;
 auto word=[](const uint8_t* p){return int(uint16_t(p[0])|(uint16_t(p[1])<<8));};
 for(size_t i=0;i<80;i++){const auto p=b.data()+28+i*72;auto& w=out.weapons[i];std::copy_n(p,24,w.raw.begin());std::copy_n(p+24,48,w.program.begin());w.minimum=int32_t(le32(p));w.maximum=int32_t(le32(p+4));w.tolerance=word(p+8);w.turn=word(p+10);w.elevation=word(p+12);}
 for(size_t i=0;i<61;i++){const auto p=b.data()+28+80*72+i*17;auto& t=out.types[i];t.mass=int32_t(le32(p));t.set=le32(p+4);t.clear=le32(p+8);t.physics=uint16_t(word(p+12));t.variant=p[14];t.model=word(p+15);}
 for(int i=0;i<2;i++){const auto p=b.data()+28+80*72+61*17+i*32;const int type=int(le32(p));if(type!=(i?8:2)||int(le32(p+4))!=i)throw std::runtime_error("Mixed source projectile visual binding");auto& t=out.types[type];t.mesh=i;for(int a=0;a<6;a++)t.bounds[a]=int32_t(le32(p+8+a*4));for(int a=0;a<6;a+=2)if(t.bounds[a]>=t.bounds[a+1]||std::abs(int64_t(t.bounds[a]))>65536||std::abs(int64_t(t.bounds[a+1]))>65536)throw std::runtime_error("Invalid original projectile bounds");}
 //4a1220 gives invisible type4 a half-unit cube;4a1330 gives type14 its wider flat extent.
 auto& stoneFlame=out.types[4];if(stoneFlame.mass!=655||stoneFlame.model!=0xffff||stoneFlame.physics!=1||stoneFlame.variant!=4||stoneFlame.set!=0x200000||stoneFlame.clear!=0x40)throw std::runtime_error("Mixed Stone Age ignition projectile descriptor");stoneFlame.bounds={-32768,32768,-32768,32768,-32768,32768};
 const auto& stoneWeapon=out.weapons[4];if(stoneWeapon.minimum!=0||stoneWeapon.maximum!=7*65536||stoneWeapon.tolerance!=34||stoneWeapon.turn!=341||stoneWeapon.elevation!=341||stoneWeapon.flags()!=17||stoneWeapon.raw[22]!=12||stoneWeapon.raw[23]!=4||stoneWeapon.frames()!=2||stoneWeapon.program[0]!=1||stoneWeapon.program[1]!=5||stoneWeapon.program[2]!=0||stoneWeapon.program[3]!=35)throw std::runtime_error("Mixed original weapon4 scheduling descriptor");
 //4a1330:
 auto& flame=out.types[14];if(flame.mass!=655||flame.model!=0xffff||flame.physics!=1||flame.variant!=4||flame.set!=0x200000||flame.clear!=0x8040)throw std::runtime_error("Mixed source ignition projectile descriptor");flame.bounds={-65536,65536,-6553,6553,-65536,65536};
 const auto& flameWeapon=out.weapons[19];if(flameWeapon.minimum!=0||flameWeapon.maximum!=7*65536||flameWeapon.tolerance!=341||flameWeapon.turn!=341||flameWeapon.elevation!=341||flameWeapon.flags()!=17||flameWeapon.raw[22]!=12||flameWeapon.raw[23]!=4||flameWeapon.frames()!=2||flameWeapon.program[0]!=1||flameWeapon.program[1]!=5||flameWeapon.program[2]!=0||flameWeapon.program[3]!=35)throw std::runtime_error("Mixed original weapon19 scheduling descriptor");
 for(int variant:{2,8}){const auto& w=out.weapons[variant];if(w.frames()!=3||w.minimum!=(variant==2?6:0)*65536||w.maximum!=(variant==2?14:7)*65536||w.turn<=0||w.turn>=2048)throw std::runtime_error("Mixed supported weapon data");}return out;
}
// 441e10/441bb0: frame-transition updates do not also decrement/fire.
struct SourceWeaponClock {
 int frame=0,remaining=0,progress=0,rate=65536;bool firing=false;std::weak_ptr<void> nativeOwner;
 struct Events {int shots=0;bool cycleSound=false,started=false;};
 Events step(const SourceWeapon& w,bool ready,bool targetActive){
  Events out;if(!nativeOwner.expired())return out;if(!firing&&ready){firing=true;frame=0;remaining=w.program[1];out.started=true;}if(!firing)return out;
  out.cycleSound=(w.flags()&1)&&frame==0&&remaining==w.program[1];progress+=rate;
  while(progress>65535){progress-=65536;if(!targetActive){const int last=w.frames()-1;if(w.program[last*2])remaining=0;else if(w.program[frame*2])remaining=w.program[last*2+1];frame=last;}
   if(!remaining){if(frame<w.frames()-1){++frame;remaining=w.program[frame*2+1];}else{frame=0;firing=false;}}
   else{--remaining;if(w.program[frame*2])++out.shots;}
  }return out;
 }
};
//441e10/441bb0 use private progress4, flags10 and byte frame34/dwell35.
//Auxiliary byte0f is separate: an explicit reset must not overwrite later
//projectile callback writes to it. Graphic clocks remain a different owner.
struct NativeWeaponFiringClock {
 struct State {int32_t progress=0;uint32_t flags=0;uint8_t frame=0,remaining=0;};
 enum Kind {Transform,Model,Sound,Shot,ResetAux};
 struct Event {Kind kind;int first=0,second=0;int32_t progress=0;uint32_t flags=0;uint8_t frame=0,remaining=0;};
 struct Plan {State before,after;std::vector<Event> events;};
 static bool same(const State& a,const State& b){return a.progress==b.progress&&a.flags==b.flags&&a.frame==b.frame&&a.remaining==b.remaining;}
 static bool prepare(const State& before,const SourceWeapon& w,int32_t rate,bool ready,bool parentClass2,Plan& output){
  if(before.flags&4u)return false;auto next=before;Plan plan;plan.before=before;auto event=[&](Kind kind,int first=0,int second=0){plan.events.push_back({kind,first,second,next.progress,next.flags,next.frame,next.remaining});};const auto selector=[&](int offset){return int(w.raw[offset])|(int(w.raw[offset+1])<<8);};if((next.flags&3u)&&(w.frames()<1||w.frames()>22))return false;
  if((next.flags&2u)&&!(next.flags&1u)){if(ready){next.flags|=1u;if(w.flags()&0x20)event(Transform,w.raw[18]);if(w.flags()&2)event(Model,selector(14));}next.frame=0;next.flags&=~2u;event(ResetAux);next.remaining=w.program[1];}
  if(next.flags&1u){if(next.frame>=w.frames())return false;if((w.flags()&1)&&next.frame==0&&next.remaining==w.program[1])event(Sound,w.raw[23],w.raw[22]);next.progress=int32_t(uint32_t(next.progress)+uint32_t(rate));while(next.progress>65535){next.progress=int32_t(uint32_t(next.progress)-65536u);if(!(next.flags&8u)){const int last=w.frames()-1;if(w.program[last*2])next.remaining=0;else if(w.program[next.frame*2])next.remaining=w.program[last*2+1];next.frame=uint8_t(last);}if(!next.remaining){if(next.frame<w.frames()-1){++next.frame;next.remaining=w.program[next.frame*2+1];}else{next.frame=0;next.flags&=~1u;}}else{--next.remaining;if(w.program[next.frame*2]&&parentClass2){if(w.flags()&0x40)event(Transform,w.raw[19]);if(w.flags()&4)event(Model,selector(16));if(!(w.flags()&1))event(Sound,w.raw[23],w.raw[22]);event(Shot);}}}}
  plan.after=next;output=std::move(plan);return true;
 }
};
//485f20 target union: point words0/4/8 or UID word0, mode byte12.
//The reference contains a raw UID, not a generation. Query services must
//distinguish known-invalid from missing live cache/retirement evidence.
struct NativeWeaponTargetReference {
 using Point=std::array<int32_t,3>;enum Result {Unknown=-1,Invalid=0,Resolved=1};std::array<uint8_t,16> bytes{};
 int mode()const{return bytes[12];}uint16_t uid()const{return uint16_t(bytes[0])|(uint16_t(bytes[1])<<8);}
 Point point()const{Point out{};for(int axis=0;axis<3;axis++){uint32_t word=0;for(int b=0;b<4;b++)word|=uint32_t(bytes[axis*4+b])<<(b*8);out[axis]=int32_t(word);}return out;}
 static int resolve(const NativeWeaponTargetReference& ref,const std::function<int(uint16_t,Point&)>& actor,const std::function<int(uint16_t,Point&)>& cached,Point& out){Point next{};int result=Invalid;if(ref.mode()==0){next=ref.point();result=Resolved;}else if(ref.mode()==1||ref.mode()==2){const auto uid=ref.uid();if(uid>=512)return Invalid;const auto& query=ref.mode()==1?actor:cached;if(!query)return Unknown;result=query(uid,next);if(result!=Resolved&&result!=Invalid)return Unknown;}if(result==Resolved)out=next;return result;}
};
//4430c0 installs native callback identities;4430b0 publishes66a998 LAST.
//These are source procedure IDs, never callable host pointers. Backend support
//and allocation readiness remain separate from the original initialized flag.
struct NativeWeaponDispatch {
 std::array<uint32_t,80> callbacks{};bool known=false;int32_t ready=0;
 void initialize(){
  const std::array<std::array<uint32_t,12>,4> rows{{
   {{0,0x4218f0,0x421930,0x421980,0x4219f0,0,0,0x421be0,0x421cd0,0x421d90,0,0}},
   {{0x420060,0,0x4200c0,0x420160,0x420350,0x420420,0x420470,0,0,0,0,0x4204f0}},
   {{0x420f50,0,0x421140,0,0x4211d0,0x421350,0x421410,0x421470,0,0x4215c0,0,0}},
   {{0x4205c0,0,0x4207b0,0x420880,0x420980,0,0x420b50,0x420cf0,0,0,0,0x420eb0}}
  }};for(int row=0;row<4;row++)for(int slot=0;slot<12;slot++)callbacks[row*16+slot]=rows[row][slot];
  const uint32_t final[]={0x4a7430,0x4a70c0,0x4a74e0,0x4a7550,0x4a7180,0x4a71c0,0x4a7060};std::copy(std::begin(final),std::end(final),callbacks.begin()+64);known=true;ready=1;
 }
};
struct NativeWeaponFiringOwner {WorldActorLedger::Handle actor;bool known=false,auxiliaryKnown=false;NativeWeaponFiringClock::State clock;uint8_t auxiliary=0;uint16_t deltaYaw=0,desiredYaw=0;NativeWeaponTargetReference currentTarget,pendingTarget;static NativeWeaponFiringOwner fresh(WorldActorLedger::Handle actor){NativeWeaponFiringOwner out;out.actor=actor;out.known=out.auxiliaryKnown=true;out.currentTarget.bytes[0]=out.currentTarget.bytes[1]=255;return out;}};
//442240 uses independently rounded horizontal squares;41fe00 uses quantized
// lengths, a truncated dot product and the original128-entry acos table.
struct SourceWeaponAim {
 static int32_t rounded(float n){if(!std::isfinite(n)||double(n)<-2147483648.0||double(n)>2147483647.0)return INT32_MIN;return int32_t(std::nearbyint(n));}
 static uint32_t root(uint32_t n){return nativeIntegerSquareRoot(n);}
 static int range(ContactVector delta){const double x=std::round(delta.x*65536),z=std::round(delta.z*65536);const int sx=rounded(float(x*x/65536.0)),sz=rounded(float(z*z/65536.0));if(sx<0||sz<0)return INT32_MAX;return int(root(uint32_t(sx)+uint32_t(sz))*256);}
 static int angle(const PartMeshes& meshes,const std::array<int32_t,3>& a,const std::array<int32_t,3>& b){auto length=[](const auto& v){return ContactPhysics::componentDistance({v[0]/65536.0,v[1]/65536.0,v[2]/65536.0});};const int first=length(a),second=length(b),denominator=rounded(float(static_cast<long double>(float(first))*second/65536));if(denominator<=0)return 4096;long double product=0;for(int i=0;i<3;i++)product+=static_cast<long double>(a[i])*b[i];product=std::trunc(product/65536);if(product<INT32_MIN||product>INT32_MAX)return 4096;const int cosine=rounded(float(product*65536/denominator));if(cosine==INT32_MIN)return 4096;const int clamped=std::clamp(cosine,-65536,65536),index=int(std::abs(int64_t(clamped))*127/65536),value=meshes.atan[128+index];return clamped<0?2048-value:value;}
 static bool elevation(const PartMeshes& meshes,ContactVector delta,int forwardY,int maximum){if(delta.y<=0)return true;const std::array<int32_t,3> a{{int32_t(std::llround(delta.x*65536)),int32_t(std::llround(delta.y*65536)),int32_t(std::llround(delta.z*65536))}},b{{a[0],forwardY,a[2]}};const int value=angle(meshes,a,b);return value!=4096&&value<=maximum;}
};
//483090 descriptor2 extraction uses native table angles and individually
//spilled4227b0 products; the portable visual Euler helper truncates instead.
struct NativeActorPoseConversion {
 using Matrix=NativeActorCachedPose::Matrix;
 static int32_t product(int32_t a,int32_t b){return nativeFloatCallInteger(static_cast<long double>(float(a))*float(b)/65536.0L);}
 template<class Lookup> static bool angleLookup(int32_t cosine,int32_t sine,int32_t length,Lookup lookup,int16_t& out){return nativeDirectionAngleLookup(cosine,sine,length,lookup,out);}

 //4b82d0 indexes the contiguous captured table at61c100 without a128-entry clamp.
 //Quantized inverse norms can legitimately select words in the following table.
 static bool angle(int32_t cosine,int32_t sine,int32_t length,const PartMeshes& meshes,int16_t& out){return angleLookup(cosine,sine,length,[&](int index,int& value){if(index<0||size_t(index)>=meshes.atan.size())return false;value=meshes.atan[size_t(index)];return true;},out);}
 //483180 descriptor0 inverse, including its nonconventional source operand order.
 //4376d0 copies the saved descriptor/angles directly; no loader conversion applies.
 template<class Sine> static bool euler0(const Matrix& matrix,const PartMeshes& meshes,Sine sine,std::array<int16_t,3>& out){
  const int32_t squared=NativeActorCachedPose::add(product(matrix[1],matrix[1]),product(matrix[0],matrix[0]));const int32_t norm=int32_t(SourceWeaponAim::root(uint32_t(squared))<<8);int16_t roll,yaw,pitch;
  if(!angle(matrix[0],matrix[1],norm,meshes,roll)||!angle(matrix[2],norm,65536,meshes,yaw))return false;
  auto add=NativeActorCachedPose::add;auto negative=[](int32_t v){return int32_t(0u-uint32_t(v));};std::array<int32_t,3> column{matrix[2],matrix[6],matrix[10]};
  if(roll){const int a=(-int(roll))&4095;const int32_t c=sine((a+1024)&4095),v=sine(a),x=column[0];column[0]=add(product(c,x),negative(product(v,column[1])));column[1]=add(product(c,column[1]),product(v,x));}
  if(yaw){const int a=(-int(yaw))&4095;const int32_t c=sine((a+1024)&4095),v=sine(a),z=column[2];column[2]=add(product(c,z),negative(product(v,column[0])));column[0]=add(product(c,column[0]),product(v,z));}
  if(!angle(column[1],column[2],65536,meshes,pitch))return false;out={pitch,yaw,roll};return true;
 }
 template<class Sine> static bool euler2(const Matrix& matrix,const PartMeshes& meshes,Sine sine,std::array<int16_t,3>& out){
  const int32_t squared=NativeActorCachedPose::add(product(matrix[1],matrix[1]),product(matrix[5],matrix[5]));const int32_t norm=int32_t(SourceWeaponAim::root(uint32_t(squared))<<8);int16_t roll,pitch,yaw;
  if(!angle(matrix[5],int32_t(0u-uint32_t(matrix[1])),norm,meshes,roll)||!angle(norm,matrix[9],65536,meshes,pitch))return false;
  auto add=NativeActorCachedPose::add;auto negative=[](int32_t v){return int32_t(0u-uint32_t(v));};std::array<int32_t,3> column{matrix[2],matrix[6],matrix[10]};
  if(roll){const int a=(-int(roll))&4095;const int32_t c=sine((a+1024)&4095),v=sine(a),x=column[0];column[0]=add(product(c,x),negative(product(v,column[1])));column[1]=add(product(c,column[1]),product(v,x));}
  if(pitch){const int a=(-int(pitch))&4095;const int32_t c=sine((a+1024)&4095),v=sine(a),y=column[1];column[1]=add(product(c,y),negative(product(v,column[2])));column[2]=add(product(c,column[2]),product(v,y));}
  if(!angle(column[2],column[0],65536,meshes,yaw))return false;out={pitch,yaw,roll};return true;
 }
 //483bd0 inverse descriptors0/2, then484930: reconstruct from saved
 //Euler/logical XYZ, never transpose the animated applied matrix. The mode2
 //zero-X/Y branch really discards nonzero Z (483e36..483e89).
 static bool inverseLocal(const std::array<int32_t,3>& position,const std::array<int16_t,3>& angles,int descriptor,const std::array<int,5120>& sine,Matrix& out){
  if(descriptor!=0&&descriptor!=2)return false;
  const auto axis=[&](int p,int y,int r){const auto rotation=modelEffectRotation(p,y,r,sine);Matrix result=NativeActorCachedPose::identity();for(int row=0;row<3;row++)for(int col=0;col<3;col++)result[row*4+col]=rotation[row][col];return result;};
  const auto fullProduct=[](const Matrix& a,const Matrix& b){Matrix result{};for(int row=0;row<3;row++)for(int col=0;col<3;col++)for(int k=0;k<3;k++)result[row*4+col]=NativeActorCachedPose::add(result[row*4+col],nativeFloatCallInteger(static_cast<long double>(a[row*4+k])*b[k*4+col]/65536.0L));return result;};
  const Matrix x=axis(-int(angles[0]),0,0),y=axis(0,-int(angles[1]),0),z=axis(0,0,-int(angles[2]));Matrix rotation;
  if(descriptor==0)rotation=fullProduct(fullProduct(x,y),z);
  else if(!angles[0]&&!angles[1])rotation=NativeActorCachedPose::identity();
  else if(!angles[0])rotation=angles[2]?fullProduct(y,z):y;
  else if(!angles[1])rotation=angles[2]?fullProduct(x,z):x;
  else{rotation=fullProduct(y,x);if(angles[2])rotation=fullProduct(rotation,z);}
  Matrix translation=NativeActorCachedPose::identity();for(int axis=0;axis<3;axis++)translation[axis*4+3]=int32_t(0u-uint32_t(position[axis]));out=NativeActorCachedPose::multiply(rotation,translation);return true;
 }
 //484a40 for an independent query and a disjoint target ancestry. The
 //query is multiplied by identity once; target inverse locals follow from
 //root to leaf. Shared/parented query paths remain explicitly unresolved.
 template<class Read> static bool relativeFromRoot(WorldActorLedger::Handle actor,WorldActorLedger::Handle target,Read read,Matrix& out){
  if(actor.slot<0||actor.slot>=WorldActorLedger::Capacity||target.slot<0||target.slot>=WorldActorLedger::Capacity)return false;
  Matrix local,inverse;WorldActorLedger::Handle parent;if(!read(actor,local,inverse,parent)||parent.slot>=0)return false;Matrix result=NativeActorCachedPose::multiply(local,NativeActorCachedPose::identity());
  std::array<Matrix,29> inverses;std::array<bool,WorldActorLedger::Capacity> seen{};seen[actor.slot]=true;int count=0;
  while(target.slot>=0){if(target.slot>=WorldActorLedger::Capacity||seen[target.slot]||count>=int(inverses.size()))return false;seen[target.slot]=true;if(!read(target,local,inverse,parent))return false;inverses[count++]=inverse;target=parent;}
  while(count)result=NativeActorCachedPose::multiply(inverses[--count],result);out=result;return true;
 }
 //484b30/484d70: query locals through the common ancestor (inclusive),
 //then target inverse locals below it in root-to-leaf order. The ancestor
 //query branch begins with selector1 and copies uninitialized scratch in
 //484a40; refuse that unbound state rather than inventing an identity.
 template<class Read> static bool relativeCachedActors(WorldActorLedger::Handle actor,WorldActorLedger::Handle target,Read read,Matrix& out){
  using Handle=WorldActorLedger::Handle;struct Step{Handle actor;Matrix local,inverse;};std::vector<Step> from,to;
  const auto same=[](Handle a,Handle b){return a.slot==b.slot&&a.generation==b.generation;};
  auto collect=[&](Handle current,std::vector<Step>& path){std::array<bool,512> seen{};while(current.slot>=0){if(current.slot>=512||seen[current.slot]||path.size()>=32)return false;seen[current.slot]=true;Step step;step.actor=current;Handle parent;if(!read(current,step.local,step.inverse,parent))return false;path.push_back(step);current=parent;}return true;};
  if(actor.slot<0||target.slot<0||!collect(actor,from)||!collect(target,to))return false;
  for(const auto& step:to)if(same(step.actor,actor))return false;
  int fromCount=int(from.size()),inverseCount=int(to.size());bool ancestor=false,shared=false;
  for(size_t i=0;i<from.size();i++)if(same(from[i].actor,target)){fromCount=int(i)+1;inverseCount=0;ancestor=true;break;}
  if(!ancestor){for(size_t j=1;j<to.size()&&!shared;j++)for(size_t i=0;i<from.size();i++)if(same(from[i].actor,to[j].actor)){fromCount=int(i)+1;inverseCount=int(j);shared=true;break;}}
  if(fromCount+inverseCount+(ancestor?0:shared?1:2)>32)return false;
  Matrix result=NativeActorCachedPose::identity();for(int i=0;i<fromCount;i++)result=NativeActorCachedPose::multiply(from[i].local,result);for(int i=inverseCount;i>0;i--)result=NativeActorCachedPose::multiply(to[i-1].inverse,result);out=result;return true;
 }
 //49cef0 uses half of483320's max-absolute Y extent, not half the
 //complete mesh height. Strict comparison and signed shifts are observable.
 static bool above(const Matrix& relative,const std::array<int,6>& first,const std::array<int,6>& second){
  const auto extent=[](const auto& b){const int32_t magnitude=b[2]<0?int32_t(0u-uint32_t(b[2])):b[2];return std::max(magnitude,int32_t(b[3]));};
  const auto half=[](int32_t value){return value>=0?value/2:-int32_t((-int64_t(value)+1)/2);};return half(extent(second))<NativeActorCachedPose::add(relative[7],int32_t(0u-uint32_t(half(extent(first)))));
 }
 //484a40(actor,0) chooses484d00 selector3 at each ancestor and multiplies
 //cached LOCAL bases leaf-to-root. Applied animation/world matrices differ.
 template<class Read> static bool logicalWorld(WorldActorLedger::Handle actor,Read read,Matrix& out){
  Matrix result=NativeActorCachedPose::identity();std::array<bool,WorldActorLedger::Capacity> seen{};int depth=0;
  while(actor.slot>=0){if(actor.slot>=WorldActorLedger::Capacity||seen[actor.slot]||depth++>=32)return false;seen[actor.slot]=true;Matrix local;WorldActorLedger::Handle parent;if(!read(actor,local,parent))return false;result=NativeActorCachedPose::multiply(local,result);actor=parent;}
  out=result;return true;
 }
};
//442240/4b82d0 and442030/441ec0 operate on native fixed positions and
//logical word yaw. These policies do not advance graphics or fire projectiles.
struct NativeWeaponAim {
 using Point=NativeWeaponTargetReference::Point;
 static int32_t subtract(int32_t a,int32_t b){return int32_t(uint32_t(a)-uint32_t(b));}
 static bool range(const Point& target,const Point& own,const SourceWeapon& weapon,int32_t& distance){
  const auto x=subtract(own[0],target[0]),z=subtract(own[2],target[2]);
  const auto sum=NativeActorCachedPose::add(NativeActorPoseConversion::product(x,x),NativeActorPoseConversion::product(z,z));
  distance=int32_t(SourceWeaponAim::root(uint32_t(sum))<<8);return weapon.minimum<=distance&&distance<=weapon.maximum;
 }
 static bool heading(const Point& target,const Point& own,int32_t distance,const PartMeshes& meshes,int16_t& out){return NativeTankSteering::heading(target,own,distance,meshes,out);}

 static int elevationAngle(const PartMeshes& meshes,const Point& a,const Point& b);
 static bool elevation(const PartMeshes& meshes,const Point& target,const Point& own,int32_t forwardY,uint16_t maximum);
 static uint16_t delta(uint16_t desired,uint16_t own,uint16_t parent){return uint16_t((uint32_t(desired)-own-parent)&4095u);}
 static int degrees(uint16_t angle){return ((int(angle&4095u)*360+180)>>12);}
 static int signedDegrees(uint16_t angle){const int value=degrees(angle);return value>180?value-360:value;}
 static void request(uint16_t desired,uint16_t own,uint16_t parent,uint16_t& pending,uint32_t& flags){pending=delta(desired,own,parent);flags=pending?flags|4u:flags&~4u;}
 static bool turn(uint16_t pending,uint16_t step,int32_t performance,uint16_t& own,uint32_t& flags){
  const int difference=signedDegrees(pending);const int32_t scaled=nativeFloatCallInteger(static_cast<long double>(float(performance))*float(degrees(step)<<16)/65536.0L);
  const int64_t threshold=std::abs(int64_t(scaled)/65536);const int64_t magnitude=std::abs(int64_t(difference));bool changed=false;
  if(magnitude>threshold){if(difference){own=uint16_t(uint32_t(own)+(difference>0?uint32_t(step):0u-uint32_t(step)));changed=true;}}
  else if(difference){own=uint16_t(uint32_t(own)+pending);changed=true;}
  flags&=~4u;return changed;
 }
};
//442480 variant27 tail. Native exhaustion is a known outcome, distinct
//from missing port providers; failed allocation consumes only the first draw.
struct NativeWeaponTailRandom {static uint32_t draw(uint32_t& seed){seed=seed*0x41c64e6bu+0x3039u;return (seed>>16)&0x7fffu;}};
//422990 selects the0..1 branch of4b8f70, using61c000, not the
//normalized-direction sine table. Preserve raw WORD comparisons in422a20.
struct NativeFinaleControllerGeometry {
 static bool bearing(int32_t x,int32_t z,const std::array<uint16_t,128>& atan,uint16_t& out){if(x==INT32_MIN||z==INT32_MIN)return false;const bool nx=x<0,nz=z<0;const int32_t ax=nx?-x:x,az=nz?-z:z;const int32_t numerator=std::min(ax,az),denominator=std::max(ax,az);int angle;if(!denominator)angle=2048;else{const int ratio=nativeFloatCallInteger(static_cast<long double>(float(numerator))/float(denominator)*65536.0L);const int scaled=nativeFloatCallInteger(static_cast<long double>(float(ratio))*127.0L);if(scaled<0||scaled/65536>=128)return false;angle=atan[size_t(scaled/65536)];if(az<ax)angle=1024-angle;}out=uint16_t((nx?(nz?angle+2048:-angle):(nz?2048-angle:angle))&4095);return true;}
 static uint16_t separation(uint16_t a,uint16_t b){const unsigned delta=unsigned(a>b?a-b:b-a)&4095u;return uint16_t(delta>2048?4096-delta:delta);}
 static int direction(uint16_t a,uint16_t b,uint32_t& random){const unsigned delta=unsigned(a>b?a-b:b-a)&4095u;if(delta<2048)return a>b?1:a<b?-1:0;if(delta==2048)return NativeWeaponTailRandom::draw(random)&1u?-1:1;return a>b?-1:a<b?1:0;}
 //409270 spills both coordinates to float;408c80 spills only Z.
 static int32_t sectorDistance(int32_t x,int32_t z){const auto xx=nativeFloatCallInteger(static_cast<long double>(float(x))*float(x)/65536.0L),zz=nativeFloatCallInteger(static_cast<long double>(float(z))*float(z)/65536.0L);return int32_t(nativeIntegerSquareRoot(uint32_t(xx)+uint32_t(zz))<<8);}
};

struct NativeWeapon27Tail {
 struct Plan {uint32_t afterLife=0,afterScatter=0,afterPalette=0;uint8_t life=0;bool emit=false,alternatePalette=false;std::array<int32_t,3> position{},velocity{};};
 static uint32_t draw(uint32_t& seed){return NativeWeaponTailRandom::draw(seed);}
 static bool prepare(bool firing,uint32_t seed,int allocation,const NativeActorCachedPose::Matrix& matrix,int32_t maximumZ,Plan& out){
  Plan plan;plan.afterLife=plan.afterScatter=plan.afterPalette=seed;if(!firing){out=plan;return true;}const auto first=draw(seed);plan.life=uint8_t(first%6+6);plan.afterLife=plan.afterScatter=plan.afterPalette=seed;if(allocation<0||allocation>1)return false;if(!allocation){out=plan;return true;}plan.emit=true;
  const auto a=draw(seed),b=draw(seed),c=draw(seed),d=draw(seed),e=draw(seed);const int32_t x=int32_t(((a&65535u)-(b&65535u))*2u),y=int32_t(((c&65535u)-(d&65535u))*2u),forward=int32_t((e&65535u)+0x8000u),z=NativeActorCachedPose::add(forward,maximumZ);plan.afterScatter=seed;
  auto product=[](int32_t coefficient,int32_t value){return nativeFloatCallInteger(static_cast<long double>(coefficient)*float(value)/65536.0L);};auto sum=[](int32_t a,int32_t b,int32_t c){return NativeActorCachedPose::add(NativeActorCachedPose::add(a,b),c);};
  //The original really uses13a (matrix0) for the X contribution to ALL
  //three position rows; velocity uses each row's normal first coefficient.
  for(int row=0;row<3;row++)plan.position[row]=NativeActorCachedPose::add(sum(product(matrix[row*4+1],y),product(matrix[row*4+2],z),product(matrix[0],x)),matrix[row*4+3]);
  const auto divide=[&](int32_t value){return nativeFloatCallInteger(static_cast<long double>(float(value))/float(int(plan.life)*65536)*65536.0L);};const int32_t vx=int32_t(0u-uint32_t(divide(x))),vy=int32_t(0u-uint32_t(divide(y))),vz=int32_t(0u-uint32_t(divide(forward)));
  for(int row=0;row<3;row++)plan.velocity[row]=sum(product(matrix[row*4+1],vy),product(matrix[row*4+2],vz),product(matrix[row*4],vx));plan.alternatePalette=(draw(seed)&1u)!=0;plan.afterPalette=seed;out=plan;return true;
 }
};
//442870 is unconditional: smoke may emit even outside the firing cycle.
//Its inverted/unlocked branch spends native actor health1da, not a new timer.
struct NativeWeapon4Tail {
 struct Input {NativeActorCachedPose::Matrix matrix=NativeActorCachedPose::identity();std::array<int32_t,6> bounds{};std::array<int32_t,3> velocity{};bool unlockKnown=false,unlocked=false,parentKnown=false,healthKnown=false,projectileBoundsKnown=false;uint16_t parent=65535,health=0;uint32_t flags=0;int smokeAllocation=-1,projectileAllocation=-1;int32_t projectileMaximumY=0;};
 struct Plan {uint32_t afterChance=0,afterX=0,afterZ=0,flags=0;uint16_t health=0;bool smoke=false,projectile=false;std::array<int32_t,3> smokePosition{},projectilePosition{},velocity{};};
 static bool prepare(const Input& in,uint32_t seed,Plan& out){
  Plan plan;plan.health=in.health;plan.flags=in.flags;const bool chance=NativeWeaponTailRandom::draw(seed)%5>3;plan.afterChance=plan.afterX=plan.afterZ=seed;
  if(chance){if(in.smokeAllocation<0||in.smokeAllocation>1)return false;plan.smoke=in.smokeAllocation==1;if(plan.smoke)plan.smokePosition={in.matrix[3],NativeActorCachedPose::add(in.matrix[7],in.bounds[3]),in.matrix[11]};}
  if(!in.unlockKnown)return false;if(in.unlocked&&in.matrix[5]<0){if(!in.parentKnown)return false;if(in.parent!=65535){if(in.projectileAllocation<0||in.projectileAllocation>1)return false;if(in.projectileAllocation){if(!in.healthKnown||!in.projectileBoundsKnown)return false;const uint32_t width=uint32_t(in.bounds[1])*2u,depth=uint32_t(in.bounds[5])*2u;if(!width||!depth)return false;plan.projectile=true;const auto x=NativeWeaponTailRandom::draw(seed);plan.afterX=seed;plan.projectilePosition[0]=int32_t(x%width+uint32_t(in.matrix[3])-uint32_t(in.bounds[1]));plan.projectilePosition[1]=int32_t(uint32_t(in.matrix[7])-uint32_t(in.projectileMaximumY)-0x1999u+uint32_t(in.bounds[2]));const auto z=NativeWeaponTailRandom::draw(seed);plan.afterZ=seed;plan.projectilePosition[2]=int32_t(z%depth+uint32_t(in.matrix[11])-uint32_t(in.bounds[5]));plan.velocity=in.velocity;if(in.health)plan.health=uint16_t(in.health-1u);else plan.flags|=0x10u;}}}
  out=plan;return true;
 }
};
//402000 projected-node flag10: rectangle edges are last-pixel inclusive;
//the active46a000 drawing-surface clip rectangle has exclusive maxima.
struct NativeActorProjection {
 static bool intersects(int64_t x,int64_t y,int width,int height,const std::array<int,4>& viewport){return width>0&&height>0&&viewport[0]<viewport[2]&&viewport[1]<viewport[3]&&x<viewport[2]&&x+width-1>=viewport[0]&&y<viewport[3]&&y+height-1>=viewport[1];}
 static uint8_t flags(uint8_t current,int64_t x,int64_t y,int width,int height,const std::array<int,4>& viewport){return uint8_t((current&~0x10u)|(intersects(x,y,width,height,viewport)?0x10u:0u));}
};
//49a3c0 angular tail. The graphic+0xc node's flag10 is produced by the
//native viewport projection; it is not the portable model visibility flag.
struct NativeActorAngularMotion {
 enum Result {Unresolved=-1,Skipped=0,Applied=1};
 static bool magnitude(int32_t velocity,int32_t radius,uint16_t& out){
  if(radius<=0)return false;const uint32_t speed=velocity<0?0u-uint32_t(velocity):uint32_t(velocity);const int32_t shifted=int32_t(speed<<6);
  const int32_t ratio=nativeFloatCallInteger(static_cast<long double>(float(shifted))/float(radius)*65536.0L);const int32_t amount=NativeActorPoseConversion::product(745654,ratio);const int count=amount/65536;out=uint16_t((count&4095)-(ratio<0?1:0));return true;
 }
 static Result euler(const NativeActorCachedPose::Matrix& applied,const std::array<int32_t,3>& velocity,int32_t radius,int descriptor,uint32_t flags,uint16_t mode,uint8_t graphicFlags,const PartMeshes& meshes,const std::array<int,5120>& sine,std::array<int16_t,3>& out){
  if(!partAngularEligible(flags,(mode&1u)!=0,(graphicFlags&0x10u)!=0))return Skipped;if(descriptor!=0&&descriptor!=2)return Unresolved;uint16_t pitch,roll;if(!magnitude(velocity[2],radius,pitch)||!magnitude(velocity[0],radius,roll))return Unresolved;if(velocity[2]<0)pitch=uint16_t(0u-pitch);if(velocity[0]>0)roll=uint16_t(0u-roll);
  const auto rotation=modelEffectRotation(int16_t(pitch),0,int16_t(roll),sine);NativeActorCachedPose::Matrix increment{},base=applied;for(int row=0;row<3;row++){base[row*4+3]=0;for(int column=0;column<3;column++)increment[row*4+column]=rotation[row][column];}
  const auto rotated=NativeActorCachedPose::multiply(increment,base);std::array<int16_t,3> angles;const auto lookup=[&](int a){return sine[a];};if(!(descriptor==0?NativeActorPoseConversion::euler0(rotated,meshes,lookup,angles):NativeActorPoseConversion::euler2(rotated,meshes,lookup,angles)))return Unresolved;out=angles;return Applied;
 }
};


//483270/483320 cache a bounding sphere and an axially symmetric radial
//contact shape.499780 rejects spheres;499850/499930 compare directional
//radii along the center displacement, using the cached world Y axes.
//This is deliberately separate from the port's swept box contacts.
//41fce0/41fd20 x87 __ftol returns its low32 word. Cross spills only
//A.y,A.x,B.x through float; dot keeps integer operands and adds YZ before X.
struct NativeContactVectorArithmetic {
 using Vec=std::array<int32_t,3>;
 static int32_t word(long double value){return int32_t(uint32_t(uint64_t(int64_t(std::trunc(value)))));}
 static int32_t length(const Vec& v){const long double x=static_cast<long double>(v[0])*float(v[0]),y=static_cast<long double>(v[1])*float(v[1]),z=static_cast<long double>(v[2])*v[2];return int32_t(SourceWeaponAim::root(uint32_t(word(((x+y)+z)/65536.0L)))<<8);}
 static int32_t dot(const Vec& a,const Vec& b){return word(((static_cast<long double>(a[1])*b[1]+static_cast<long double>(a[2])*b[2])+static_cast<long double>(a[0])*b[0])/65536.0L);}
 static Vec cross(const Vec& a,const Vec& b){return {word((static_cast<long double>(float(a[1]))*b[2]-static_cast<long double>(a[2])*b[1])/65536.0L),word((static_cast<long double>(a[2])*float(b[0])-static_cast<long double>(float(a[0]))*b[2])/65536.0L),word((static_cast<long double>(float(a[0]))*b[1]-static_cast<long double>(float(a[1]))*float(b[0]))/65536.0L)};}
};
struct NativePreciseProjectileLaunch {
 using Vec=std::array<int32_t,3>;using Matrix=NativeActorCachedPose::Matrix;
 struct Plan {Vec position{},velocity{},muzzlePosition{},muzzleVelocity{};int16_t life=1;};
 static int32_t product(int32_t a,int32_t b){return nativeFloatFixedProduct(a,b);}
 static int32_t ratio(int32_t a,int32_t b){return nativeFloatCallInteger(static_cast<long double>(a)/b*65536.0L);}
 static Vec localPosition(const Matrix& applied,const Vec& local){Vec out{};for(int row=0;row<3;row++){out[row]=applied[row*4+3];for(int axis=0;axis<3;axis++)out[row]=NativeActorCachedPose::add(out[row],product(local[axis],applied[row*4+axis]));}return out;}
 //4a62e0 writes these fields independently of target/flight planning.
 static void muzzleFields(const Matrix& applied,int32_t emitterMaxZ,Vec& position,Vec& velocity){
  for(int row=0;row<3;row++){position[row]=NativeActorCachedPose::add(applied[row*4+3],product(applied[row*4+2],emitterMaxZ));velocity[row]=nativeFloatCallInteger(static_cast<long double>(applied[row*4+2]));}
 }
 static Plan prepare(const Matrix& applied,const Vec& local,const Vec* target,int32_t minZ,int32_t speedLimit,int32_t weaponRange,int32_t emitterMaxZ){
  Plan plan;const auto start=localPosition(applied,local);Vec aim{},delta{},unit{};
  for(int row=0;row<3;row++){aim[row]=target?(*target)[row]:NativeActorCachedPose::add(applied[row*4+3],product(applied[row*4+2],weaponRange));delta[row]=NativeActorCachedPose::add(aim[row],int32_t(0u-uint32_t(start[row])));}
  const int32_t distance=ContactPhysics::normalizeFixed(delta,unit),speed=std::min(distance,speedLimit);
  if(speed)plan.life=int16_t(NativeActorCachedPose::add(ratio(weaponRange,speed),0x18000)/65536);
  const int32_t scale=distance?ratio(speed,distance):0;
  for(int axis=0;axis<3;axis++){plan.velocity[axis]=distance?product(delta[axis],scale):0;plan.position[axis]=NativeActorCachedPose::add(NativeActorCachedPose::add(start[axis],int32_t(0u-uint32_t(product(minZ,unit[axis])))),int32_t(0u-uint32_t(plan.velocity[axis])));}
  muzzleFields(applied,emitterMaxZ,plan.muzzlePosition,plan.muzzleVelocity);return plan;
 }
};
//4a6980 ->4a6ad0: the shared ballistic launch used by4218f0/420470.
//Preserve the three target-only spread draws, horizontal normalization and
//the separate integer/float call spills visible in the shipped x87 sequence.
struct NativeBallisticProjectileLaunch {
 using Vec=NativePreciseProjectileLaunch::Vec;using Matrix=NativeActorCachedPose::Matrix;
 struct Plan {Vec position{},velocity{},aim{};int16_t life=1;};
 //4a6ad0 lower trajectory phase also serves the existing ordinary ballistic callers.
 static bool trajectory(const Matrix& applied,const Vec& local,const Vec& aim,int32_t speedLimit,Plan& out){
  if(speedLimit<=0)return false;Plan plan;plan.position=NativePreciseProjectileLaunch::localPosition(applied,local);plan.aim=aim;
  const Vec horizontal{NativeActorCachedPose::add(plan.aim[0],int32_t(0u-uint32_t(plan.position[0]))),0,NativeActorCachedPose::add(plan.aim[2],int32_t(0u-uint32_t(plan.position[2])))};Vec unit{};
  const int32_t distance=ContactPhysics::normalizeFixed(horizontal,unit),speed=std::min(distance,speedLimit);
  if(speed)plan.life=int16_t(NativeActorCachedPose::add(NativePreciseProjectileLaunch::ratio(distance,speed),0x38000)/65536);
  if(distance){
   for(int axis=0;axis<3;axis++)plan.velocity[axis]=NativePreciseProjectileLaunch::product(unit[axis],speed);
   const float distanceFloat=float(distance),speedFloat=float(speed);const float duration=float(static_cast<long double>(distanceFloat)/speedFloat*65536.0L);
   const int32_t timeA=nativeFloatCallInteger(duration),timeB=nativeFloatCallInteger(duration);
   const int32_t squared=nativeFloatCallInteger(static_cast<long double>(timeB)*float(timeA)/65536.0L);
   const int32_t curve=nativeFloatCallInteger(4096.0L*float(squared)/65536.0L);
   const int32_t rise=NativeActorCachedPose::add(plan.aim[1],int32_t(0u-uint32_t(plan.position[1])));
   const int32_t height=NativeActorCachedPose::add(curve,rise);
   const int32_t numerator=nativeFloatCallInteger(static_cast<long double>(height)*speedFloat/65536.0L);
   plan.velocity[1]=nativeFloatCallInteger(static_cast<long double>(numerator)/distanceFloat*65536.0L);
  }
  out=plan;return true;
 }
 static bool prepare(const Matrix& applied,const Vec* local,const Vec* target,bool precise,int32_t range,int32_t emitterMaxZ,int32_t speedLimit,uint32_t& random,Plan& out){
  if(speedLimit<=0)return false;Vec aim;
  if(target){aim=*target;if(!precise)for(auto& axis:aim)axis=NativeActorCachedPose::add(axis,-65536+int32_t(NativeWeaponTailRandom::draw(random)&0x7fffu)*4);}
  else for(int axis=0;axis<3;axis++)aim[axis]=NativeActorCachedPose::add(applied[axis*4+3],NativePreciseProjectileLaunch::product(applied[axis*4+2],range));
  return trajectory(applied,local?*local:Vec{0,0,emitterMaxZ},aim,speedLimit,out);
 }
};
//4871e0 sizes protection from retained nominal bounds, independently of
//the collision lowerY used for its origin. Preserve wrapped abs/add and the
//41fc20 float-spill/unsigned-root length; scales outside1..10 do not animate.
struct NativeProtectionConstruction {
 static constexpr unsigned ShellYawStep=193;
 static int32_t magnitude(int32_t n){return n<0?int32_t(0u-uint32_t(n)):n;}
 static int32_t radius(const std::array<int32_t,6>& bounds){
  const auto add=[](int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));};
  const NativeContactVectorArithmetic::Vec extent{add(std::max(magnitude(bounds[0]),bounds[1]),32768),add(magnitude(add(bounds[3],int32_t(0u-uint32_t(magnitude(bounds[2]))))),32768),add(std::max(magnitude(bounds[4]),bounds[5]),32768)};
  return add(NativeContactVectorArithmetic::length(extent),32768);
 }
 static int program(int32_t radius){const int scale=radius/65536;return scale>=1&&scale<=10?scale+10:-1;}
};
//41fe00 normalizes with quantized41fc20 lengths, the41fce0 low-word dot,
//a spilled/rounded ratio and scaled index, then the original61c300 acos block.
inline int NativeWeaponAim::elevationAngle(const PartMeshes& meshes,const Point& a,const Point& b){
 const int32_t denominator=NativeActorPoseConversion::product(NativeContactVectorArithmetic::length(a),NativeContactVectorArithmetic::length(b));if(!denominator)return 4096;
 const int32_t dot=NativeContactVectorArithmetic::dot(a,b);const int32_t cosine=std::clamp(nativeFloatCallInteger(static_cast<long double>(dot)/denominator*65536.0L),-65536,65536);
 const int index=nativeFloatCallInteger(static_cast<long double>(cosine<0?-cosine:cosine)*127.0L)/65536;const int value=meshes.atan.at(size_t(128+index));return cosine<0?2048-value:value;
}
inline bool NativeWeaponAim::elevation(const PartMeshes& meshes,const Point& target,const Point& own,int32_t forwardY,uint16_t maximum){
 if(target[1]<=own[1])return true;const Point a{subtract(target[0],own[0]),subtract(target[1],own[1]),subtract(target[2],own[2])},b{a[0],forwardY,a[2]};const int value=elevationAngle(meshes,a,b);return value!=4096&&value<=maximum;
}
//491540 aligns source projectile1/9 (and the later30 tail) to own XYZ velocity.
//The pitch conversion deliberately retains the extra -1 on negative degrees.
//493610/4937d0: area radius thresholds and wrapped APPLIED displacement.
//The X difference stays integer-loaded; Y/Z are spilled to single first.
struct NativeProjectileProximityGeometry {
 using Vec=std::array<int32_t,3>;
 static int32_t squared(const Vec& a,const Vec& b){int32_t sum=0;for(int axis=0;axis<3;axis++){const int32_t delta=int32_t(uint32_t(a[axis])-uint32_t(b[axis]));const long double v=axis?static_cast<long double>(float(delta)):static_cast<long double>(delta);sum=NativeActorCachedPose::add(sum,nativeFloatCallInteger(v*v/65536.0L));}return sum;}
 //408c80: X remains integer-loaded; Z spills to float before squaring.
 static int32_t horizontalDistance(const Vec& a,const Vec& b){const int32_t x=int32_t(uint32_t(a[0])-uint32_t(b[0])),z=int32_t(uint32_t(a[2])-uint32_t(b[2]));const int32_t xx=nativeFloatCallInteger(static_cast<long double>(x)*x/65536.0L),zz=nativeFloatCallInteger(static_cast<long double>(float(z))*float(z)/65536.0L);return int32_t(SourceWeaponAim::root(uint32_t(NativeActorCachedPose::add(xx,zz)))<<8);}
 static std::array<int32_t,2> thresholds(int32_t area){const int32_t grown=nativeFloatCallInteger(static_cast<long double>(area)*1.25L);return {nativeFloatCallInteger(static_cast<long double>(grown)*float(grown)/65536.0L),nativeFloatCallInteger(static_cast<long double>(area)*area/65536.0L)};}
};
//4931f0 uses41fdb0/41fbb0 then direct angle WORD writes. These are
//not491540 facing and do not rebuild APPLIED/local matrices in this stage.
struct NativeProjectileGuidanceGeometry {
 using Vec=std::array<int32_t,3>;
 static Vec velocity(const Vec& delta,int32_t speed){const int length=NativeContactVectorArithmetic::length(delta);Vec out;for(int axis=0;axis<3;axis++){const int unit=length?nativeFloatCallInteger(static_cast<long double>(delta[axis])/float(length)*65536.0L):delta[axis];out[axis]=nativeFloatCallInteger(static_cast<long double>(unit)*float(speed)/65536.0L);}return out;}
 static int16_t angle(int32_t degrees){const int factor=nativeFloatCallInteger(745654.0625L),converted=nativeFloatCallInteger(static_cast<long double>(degrees)*factor/65536.0L);const auto neg=[](int32_t n){return int32_t(0u-uint32_t(n));};const auto sar16=[](int32_t n){return n>=0?n/65536:int32_t(-((-int64_t(n)+65535)/65536));};const int quotient=converted<0?neg(sar16(neg(converted))):sar16(converted);return int16_t(uint16_t((uint32_t(quotient)&4095u)-(degrees<0?1u:0u)));}
};
//4b8930 uses61c300 acos, unlike4b82d0's sine lookup. Both ratios
//load integer operands and spill only the final4227b0 argument.
struct NativeProjectileReturnGeometry {
 using Vec=std::array<int32_t,3>;
 static int32_t add(int32_t a,int32_t b){return NativeActorCachedPose::add(a,b);}
 static Vec difference(const Vec& a,const Vec& b){Vec result;for(int axis=0;axis<3;axis++)result[axis]=add(a[axis],int32_t(0u-uint32_t(b[axis])));return result;}
 static int32_t distance(const Vec& a,const Vec& b){return int32_t(SourceWeaponAim::root(uint32_t(NativeProjectileProximityGeometry::squared(a,b)))<<8);}
 static bool heading(int32_t z,int32_t x,int32_t length,const PartMeshes& meshes,int16_t& out){if(!length){out=x>0&&z>=0?1024:x<=0&&z>0?0:x<0&&z<=0?3072:2048;return true;}const int32_t ratio=nativeFloatCallInteger(static_cast<long double>(z)/length*65536.0L);if(ratio==INT32_MIN)return false;const int32_t scaled=nativeFloatCallInteger(static_cast<long double>(ratio<0?-ratio:ratio)*127.0L);if(scaled<0||scaled/65536>=128)return false;int result=meshes.atan[size_t(128+scaled/65536)];if(ratio<0)result=2048-result;if(x<0||(x==0&&z>0))result=-result;out=int16_t(result&4095);return true;}
 static int wrapDegrees(int value){if(value< -180)value+=360;if(value>180)value-=360;return value;}
 static int eighth(int value){return value>=0?value/8:-int((-int64_t(value)+7)/8);}
 static int16_t word(int degrees){return int16_t(uint16_t(((degrees*4096/360)&4095)-(degrees<0?1:0)));}
};
struct NativeProjectileOrientation {
 static bool angles(const std::array<int32_t,3>& velocity,const PartMeshes& meshes,std::array<int16_t,3>& out){
  const int32_t squared=NativeActorCachedPose::add(NativeActorPoseConversion::product(velocity[0],velocity[0]),NativeActorPoseConversion::product(velocity[2],velocity[2]));const int32_t horizontal=int32_t(SourceWeaponAim::root(uint32_t(squared))<<8);const int angle=NativeWeaponAim::elevationAngle(meshes,velocity,{0,65536,0});const int degrees=((angle&4095)*360+180)>>12;int pitch=degrees-90;if(pitch>180)pitch-=360;const uint16_t word=uint16_t(((pitch*4096/360)&4095)-(pitch<0?1:0));int16_t yaw;if(!NativeWeaponAim::heading({velocity[0],0,velocity[2]}, {},horizontal,meshes,yaw))return false;out={int16_t(word),yaw,0};return true;
 }
};
//41fc70 and4b81d0/4b8050/4b8110: fixed component division and
//separate FISTP products. Test the raw low word BEFORE the angle12 mask.
struct NativeProjectileSpiralGeometry {
 using Vec=std::array<int32_t,3>;
 static Vec spacing(const Vec& velocity,int count){return nativeFixedVectorSpacing(velocity,count);}
 static uint16_t step(int type){const int32_t degrees=nativeFloatCallInteger(type==36?1966080.0L:1474560.0L),factor=nativeFloatCallInteger(745654.0625L);return uint16_t((uint32_t(NativeActorPoseConversion::product(degrees,factor))>>16)&4095u);}
 static void rotate(Vec& value,uint16_t raw,int a,int b,const std::array<int,5120>& sine){if(!raw)return;const int index=raw&4095u;const int32_t x=value[a],y=value[b],cs=sine[size_t(index)+1024],sn=sine[size_t(index)];value[a]=NativeActorCachedPose::add(NativeActorPoseConversion::product(cs,x),int32_t(0u-uint32_t(NativeActorPoseConversion::product(y,sn))));value[b]=NativeActorCachedPose::add(NativeActorPoseConversion::product(y,cs),NativeActorPoseConversion::product(sn,x));}
 static Vec radial(Vec value,uint16_t roll,const std::array<int16_t,3>& angles,const std::array<int,5120>& sine){rotate(value,roll,0,1,sine);rotate(value,uint16_t(angles[0]),1,2,sine);rotate(value,uint16_t(angles[1]),2,0,sine);return value;}
};
//48e340: byte count, float-call phase/degrees conversions, then4b8110.
//The source factor rounds to745654 before fixed-angle conversion; a quarter
//turn may therefore be1023, not an idealized1024. No RNG is consumed here.
struct NativeRadialSpriteBurstGeometry {
 static int16_t yaw(uint8_t count,int index){if(!count)return 0;const int32_t phase=nativeFloatCallInteger(static_cast<long double>(float(index*65536))/float(int(count)*65536)*65536.0L);return NativeProjectileGuidanceGeometry::angle(nativeFloatCallInteger(static_cast<long double>(phase)*360.0L));}
 static std::array<int32_t,3> initial(uint8_t count){return {0,32768,nativeFloatCallInteger(static_cast<long double>(float(int(count)*65536))*float(0.049987793))};}
};
//48fe00 and46b2d0: exact electrical recursion and ordered ribbon input.
//No actor/effect slot is allocated. Renderer submission is a separate owner;
//its failure stops this strip only and does not alter the recursion RNG.
struct NativeElectricalBeamGeometry {
 using Point=std::array<int32_t,3>;
 struct Strip {Point previous,from,to;uint32_t randomAtDraw=0;};
 struct Triangle {std::array<Point,3> points;uint8_t color=0,shade=24;uint16_t flags=0x6008;};
 struct Plan {std::vector<Strip> strips;Point targetAfter{};uint32_t after=0;};
 static Point offset(Point value,int amount){for(int axis:{0,2})value[axis]=NativeActorCachedPose::add(value[axis],amount);return value;}
 static std::array<Triangle,8> triangles(const Strip& strip){const auto ap=offset(strip.previous,6553),am=offset(strip.previous,-6553),bp=offset(strip.from,6553),bm=offset(strip.from,-6553),cp=offset(strip.to,6553),cm=offset(strip.to,-6553);return {{{{ap,am,strip.from},108},{{strip.from,am,ap},108},{{strip.previous,bm,bp},27},{{bp,bm,strip.previous},27},{{cp,cm,strip.from},108},{{strip.from,cm,cp},108},{{bp,bm,strip.to},27},{{strip.to,bp,bm},27}}};}
 template<class Emit> static bool submit(const Strip& strip,Emit emit){for(const auto& triangle:triangles(strip))if(!emit(triangle))return false;return true;}
 static void branch(Point previous,Point from,Point& target,int count,uint32_t& random,std::vector<Strip>& strips){auto draw=[&](){return NativeWeaponTailRandom::draw(random);};auto emit=[&](const Point& p,const Point& f,const Point& t){strips.push_back({p,f,t,random});};NativeElectricalStripGeometry::branch(previous,from,target,count,draw,emit);}
 static bool prepare(Point previous,Point from,Point target,int count,uint32_t random,Plan& out){/*Recovered magnet4, projectile58 depth6 and projectile22 retirement depth8, including recursive suffixes.*/if(count<0||count>8)return false;Plan plan;branch(previous,from,target,count,random,plan.strips);plan.targetAfter=target;plan.after=random;out=std::move(plan);return true;}
};
struct NativeRadialContact {
 struct Shape {std::array<int32_t,3> center{},axis{0,65536,0};int32_t horizontal=0,vertical=0,radius=0;};
 static Shape shape(const std::array<int32_t,3>& center,const PartRotation& matrix,const std::array<int32_t,6>& bounds){
  Shape out;out.center=center;for(int i=0;i<3;i++)out.axis[i]=matrix[i][1];
  const auto magnitude=[](int32_t low,int32_t high){return std::max(low<0?int32_t(0u-uint32_t(low)):low,high);};
  out.horizontal=std::max(magnitude(bounds[0],bounds[1]),magnitude(bounds[4],bounds[5]));out.vertical=magnitude(bounds[2],bounds[3]);out.radius=std::max(out.horizontal,out.vertical);return out;
 }
 static int angle(const PartMeshes& meshes,const std::array<int32_t,3>& axis,const std::array<int32_t,3>& direction){
  //41fce0 is an x87 dot product followed by __ftol, not normalized41fe00.
  long double dot=0;for(int i=0;i<3;i++)dot+=static_cast<long double>(axis[i])*direction[i];
  const int cosine=int(std::clamp(std::trunc(dot/65536),static_cast<long double>(-65536),static_cast<long double>(65536)));
  const int index=int(std::abs(int64_t(cosine))*127/65536),value=meshes.atan[128+index];return cosine<0?2048-value:value;
 }
 static int extent(const Shape& shape,const std::array<int32_t,3>& direction,const PartMeshes& meshes,const std::array<int,5120>& sine){
  const int polar=angle(meshes,shape.axis,direction);if(polar==4096)return 0;
  const int a=NativeExplosion::product(shape.horizontal,shape.horizontal),b=NativeExplosion::product(shape.vertical,shape.vertical),s=NativeExplosion::product(sine[polar&4095],sine[polar&4095]);
  const int numerator=NativeExplosion::product(b,a),denominator=NativeExplosion::add(NativeExplosion::product(65536-s,a),NativeExplosion::product(s,b));
  return int(SourceWeaponAim::root(uint32_t(NativeExplosion::ratio(numerator,denominator))))*256;
 }
 static bool overlaps(const Shape& first,const Shape& second,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!NativeExplosion::admit(first.center,first.radius,second.center,second.radius).inside)return false;
  std::array<int32_t,3> delta{},direction{};for(int i=0;i<3;i++)delta[i]=NativeExplosion::add(second.center[i],int32_t(0u-uint32_t(first.center[i])));
  const int distance=ContactPhysics::forceLength({delta[0]/65536.0,delta[1]/65536.0,delta[2]/65536.0});
  if(distance)for(int i=0;i<3;i++)direction[i]=NativeExplosion::ratio(delta[i],distance);else direction=delta;
  const int firstExtent=extent(first,direction,meshes,sine);if(distance<=firstExtent)return true;
  for(auto& value:direction)value=int32_t(0u-uint32_t(value));return distance<=NativeExplosion::add(firstExtent,extent(second,direction,meshes,sine));
 }
 struct Response {std::array<int32_t,3> first{},second{};int impactSpeed=0;};
 static int normalize(const std::array<int32_t,3>& vector,std::array<int32_t,3>& unit){return ContactPhysics::normalizeFixed(vector,unit);}
 static std::array<int32_t,3> cross(const std::array<int32_t,3>& a,const std::array<int32_t,3>& b){return NativeContactVectorArithmetic::cross(a,b);}
 //496130/496660: quantized normal/tangent decomposition, nearest-even mass
 //exchange and anchored mass adjustment. This adapter does not
 //replace accepted portable resource/crane contacts or dispatch fire effects.
 static Response response(const Shape& a,const Shape& b,const std::array<int32_t,3>& va,const std::array<int32_t,3>& vb,int massA,int massB,uint32_t flagsA,uint32_t flagsB,const PartMeshes& meshes,const std::array<int,5120>& sine){
  std::array<int32_t,3> delta{},normal{};for(int i=0;i<3;i++)delta[i]=NativeExplosion::add(b.center[i],int32_t(0u-uint32_t(a.center[i])));normalize(delta,normal);
  struct Split {std::array<int32_t,3> tangent{};int along=0,across=0;};auto split=[&](const auto& velocity){Split out;std::array<int32_t,3> unit;const int speed=normalize(velocity,unit),polar=speed?angle(meshes,normal,unit):0;if(!polar){out.along=speed;return out;}out.tangent=cross(normal,cross(unit,normal));out.along=NativeExplosion::product(sine[(polar+1024)&4095],speed);out.across=NativeExplosion::product(sine[polar&4095],speed);return out;};
  auto first=split(va),second=split(vb);Response result;const int sum=NativeExplosion::add(first.along,second.along);result.impactSpeed=sum<0?int32_t(0u-uint32_t(sum)):sum;
  if(!(flagsA&0x200u)&&(flagsB&0x200u))massB=int32_t(uint32_t(massA)<<8);else if((flagsA&0x200u)&&!(flagsB&0x200u))massA=int32_t(uint32_t(massB)<<8);
  constexpr int restitution=53083;const int momentum=NativeExplosion::add(NativeExplosion::product(first.along,massA),NativeExplosion::product(second.along,massB));const int center=NativeExplosion::product(NativeExplosion::ratio(momentum,NativeExplosion::add(massA,massB)),65536+restitution);
  first.along=NativeExplosion::add(center,-NativeExplosion::product(first.along,restitution));second.along=NativeExplosion::add(center,-NativeExplosion::product(second.along,restitution));
  for(int i=0;i<3;i++){result.first[i]=NativeExplosion::add(NativeExplosion::product(normal[i],first.along),NativeExplosion::product(first.tangent[i],first.across));result.second[i]=NativeExplosion::add(NativeExplosion::product(normal[i],second.along),NativeExplosion::product(second.tangent[i],second.across));}return result;
 }
};
//49e590/49e7b0 generic scenery response for independent class0/9 roots.
//The normal includes height. Head-on polar0 uses a constant half-unit kick;
//angled contacts normalize BOTH cross products and halve rounded components.
//Retain the shipped1023 grazing angle rather than idealizing it to1024.
struct NativeSceneryContactResponse {
 using Vec=std::array<int32_t,3>;struct Result {Vec velocity{};int impactSpeed=0;};
 static int32_t neg(int32_t value){return int32_t(0u-uint32_t(value));}
 static Result step(const Vec& applied,const Vec& scenery,const Vec& before,const PartMeshes& meshes,const std::array<int,5120>& sine){
  Vec delta{},normal{},incoming{},unit{},crossUnit{},tangent{};for(int axis=0;axis<3;axis++){delta[axis]=NativeActorCachedPose::add(applied[axis],neg(scenery[axis]));incoming[axis]=neg(before[axis]);}NativeRadialContact::normalize(delta,normal);Result out;out.impactSpeed=NativeRadialContact::normalize(incoming,unit);
  NativeRadialContact::normalize(NativeRadialContact::cross(unit,normal),crossUnit);NativeRadialContact::normalize(NativeRadialContact::cross(crossUnit,normal),tangent);const int polar=NativeRadialContact::angle(meshes,normal,unit);
  if(!polar){for(int axis=0;axis<3;axis++)out.velocity[axis]=ContactPhysics::forceProduct(normal[axis],0x8000);return out;}
  const auto half=[](int value){return nativeFloatCallInteger(static_cast<long double>(value)*.5L);};const int along=half(ContactPhysics::forceProduct(sine[(polar+1024)&4095],out.impactSpeed)),across=half(ContactPhysics::forceProduct(sine[polar&4095],out.impactSpeed));for(int axis=0;axis<3;axis++)out.velocity[axis]=NativeActorCachedPose::add(ContactPhysics::forceProduct(normal[axis],along),ContactPhysics::forceProduct(tangent[axis],across));return out;
 }
};
//496920 follows refused component assembly and generic496130. Its small
//separation velocity belongs to the original query component, even if a raw
//assembly step already parented that component into a partial wrapper.
struct NativeComponentContactBump {
 using Vec=std::array<int32_t,3>;
 template<class Random> static Vec step(const Vec& first,const Vec& second,Vec velocity,Random random){
  Vec delta{NativeActorCachedPose::add(first[0],int32_t(0u-uint32_t(second[0]))),0,NativeActorCachedPose::add(first[2],int32_t(0u-uint32_t(second[2])))},unit{};const int length=NativeRadialContact::normalize(delta,unit);velocity[1]=NativeActorCachedPose::add(velocity[1],0x1999);
  if(length){velocity[0]=NativeActorCachedPose::add(velocity[0],ContactPhysics::forceProduct(unit[0],0x1999));velocity[2]=NativeActorCachedPose::add(velocity[2],ContactPhysics::forceProduct(unit[2],0x1999));}else{velocity[0]=NativeActorCachedPose::add(velocity[0],int32_t(uint32_t(random())%0x3333u-0x1999u));velocity[2]=NativeActorCachedPose::add(velocity[2],int32_t(uint32_t(random())%0x3333u-0x1999u));}return velocity;
 }
};
//49f690 cached terrain normals and498d30/499050 landing velocity.
//Inputs to cross are normalized fixed vectors, whose integer components are
//exactly representable in float at41fd20's operand spill boundaries.
struct NativeTerrainContactResponse {
 using Vec=std::array<int32_t,3>;
 static Vec normal(const Vec& downhill,bool sloped){if(!sloped)return {0,65536,0};Vec result;NativeRadialContact::normalize(NativeRadialContact::cross(NativeRadialContact::cross(downhill,Vec{0,65536,0}),downhill),result);return result;}
 static Vec landing(const Vec& velocity,const Vec& normal,bool sloped,int32_t restitution,const PartMeshes& meshes,const std::array<int,5120>& sine){
  const auto neg=[](int32_t v){return int32_t(0u-uint32_t(v));};
  if(!sloped){auto result=velocity;result[1]=neg(NativeActorPoseConversion::product(velocity[1],restitution));return result;}
  Vec incoming{},unit{},tangent{};for(int axis=0;axis<3;axis++)incoming[axis]=neg(velocity[axis]);const int speed=NativeRadialContact::normalize(incoming,unit);NativeRadialContact::normalize(NativeRadialContact::cross(NativeRadialContact::cross(unit,normal),normal),tangent);
  const int polar=NativeRadialContact::angle(meshes,normal,unit);const int along=polar?neg(NativeActorPoseConversion::product(sine[(polar+1024)&4095],speed)):neg(speed),across=polar?NativeActorPoseConversion::product(sine[polar&4095],speed):0;const int rebound=NativeActorPoseConversion::product(along,neg(restitution));Vec result{};
  for(int axis=0;axis<3;axis++)result[axis]=NativeActorCachedPose::add(ContactPhysics::forceProduct(normal[axis],rebound),ContactPhysics::forceProduct(tangent[axis],across));return result;
 }
};
//49da00/49d900/49d690 with41fe00 angle and496660 zero-restitution
//exchange against the original map mass1000. This is not a wall reflection.
struct NativeBoundaryContactResponse {
 using Vec=std::array<int32_t,3>;using Bounds=std::array<int32_t,6>;
 static int length(const Vec& v){return ContactPhysics::forceLength({v[0]/65536.0,v[1]/65536.0,v[2]/65536.0});}
 static int32_t neg(int32_t value){return int32_t(0u-uint32_t(value));}
 static uint8_t query(uint32_t flags,const Vec& applied,const Bounds& bounds,int width,int depth){if(!(flags&8u))return 0;uint8_t mask=0;const Vec limit{int32_t(uint32_t(width)*65536u-65536u),0x4000000,int32_t(uint32_t(depth)*65536u-65536u)};for(int axis=0;axis<3;axis++){if(NativeActorCachedPose::add(applied[axis],bounds[axis*2])<0)mask|=uint8_t(1u<<(axis*2));else{const auto top=NativeActorCachedPose::add(applied[axis],bounds[axis*2+1]);if(axis==1?top>limit[axis]:top>=limit[axis])mask|=uint8_t(2u<<(axis*2));}}return mask;}
 static Vec clamp(Vec logical,uint8_t mask,const Bounds& bounds,int width,int depth){const Vec limit{int32_t(uint32_t(width)*65536u-65536u),0x4000000,int32_t(uint32_t(depth)*65536u-65536u)};for(int axis=0;axis<3;axis++){if(mask&(1u<<(axis*2)))logical[axis]=neg(bounds[axis*2]);if(mask&(2u<<(axis*2)))logical[axis]=NativeActorCachedPose::add(limit[axis],neg(bounds[axis*2+1]));}return logical;}
 static Vec normal(uint8_t mask){Vec result{};int axes=0;for(int axis=0;axis<3;axis++){result[axis]=mask&(1u<<(axis*2))?65536:mask&(2u<<(axis*2))?-65536:0;axes+=result[axis]!=0;}if(axes>1){Vec unit;NativeRadialContact::normalize(result,unit);return unit;}return result;}
 static int angle(const Vec& a,const Vec& b,const PartMeshes& meshes){const int first=length(a),second=length(b),denominator=NativeActorPoseConversion::product(first,second);if(!denominator)return 4096;const int dot=NativeContactVectorArithmetic::dot(a,b);const int ratio=nativeFloatCallInteger(static_cast<long double>(float(dot))/float(denominator)*65536.0L),cosine=std::clamp(ratio,-65536,65536),index=nativeFloatCallInteger(static_cast<long double>(float(cosine<0?-cosine:cosine))*127.0L)/65536,value=meshes.atan.at(128+size_t(index));return cosine<0?2048-value:value;}
 static bool velocity(uint8_t mask,const Vec& before,int32_t mass,const PartMeshes& meshes,const std::array<int,5120>& sine,Vec& out){const int sum=NativeActorCachedPose::add(mass,0x3e80000);if(mass<0||!sum)return false;const auto axis=normal(mask);Vec incoming{},tangent{};for(int i=0;i<3;i++)incoming[i]=neg(before[i]);NativeRadialContact::normalize(NativeRadialContact::cross(NativeRadialContact::cross(incoming,axis),axis),tangent);const int polar=angle(axis,incoming,meshes),speed=length(incoming),along=neg(NativeActorPoseConversion::product(sine[(polar+1024)&4095],speed)),across=NativeActorPoseConversion::product(sine[polar&4095],speed),momentum=NativeActorPoseConversion::product(along,mass);const int center=NativeActorPoseConversion::product(nativeFloatCallInteger(static_cast<long double>(float(momentum))/float(sum)*65536.0L),65536);Vec result{};for(int i=0;i<3;i++)result[i]=NativeActorCachedPose::add(ContactPhysics::forceProduct(axis[i],center),ContactPhysics::forceProduct(tangent[i],across));out=result;return true;}
};
//4990a0/499160/499380/4993d0: migrated independent class0/9/19 queries
//test leaves directly and compound roots through their cached world AABB,
//then test each ordered child before descending after a miss.
struct NativeActorContactSelection {
 using Handle=WorldActorLedger::Handle;
 struct Node {Handle actor;uint32_t flags=0;int nativeClass=-1,liquidSubtype=-1;uint16_t parent=0xffff,emitterParent=0xffff;bool geometryKnown=true;NativeRadialContact::Shape shape;std::array<int32_t,6> worldBounds{};std::vector<Handle> children;int projectileOwner=-1,compoundOwner=-1,localPlayer=-1,projectileControl=-1,coopRig=-1;bool compoundOwnerAbsent=false,ignoreHomingDroplets=false;};
 enum Status {Unresolved,Miss,Hit};
 struct Result {Status status=Unresolved;Handle leaf;};
 using Reader=std::function<bool(Handle,Node&)>;
 using ParentReader=std::function<bool(Handle,uint16_t&)>;
 struct LookupResult {Status status=Unresolved;Handle root,leaf;};
 // Host policy metadata is separate from the original native class/flag rules.
 static bool ignoredHomingContact(const Node& first,const Node& second){return (first.ignoreHomingDroplets&&second.nativeClass==19)||(second.ignoreHomingDroplets&&first.nativeClass==19);}
 static bool supportedQuery(int nativeClass){return nativeClass==0||nativeClass==9||nativeClass==10||nativeClass==19||nativeClass==20;}
 //499a70 subset for the migrated independent queries. Physical parent IDs
 //are not team IDs. A subtype7 droplet has a separate saved emitter parent.
 static Status admission(const Node& query,const Node& other){
  if(!supportedQuery(query.nativeClass)||other.nativeClass<0||other.nativeClass>255)return Unresolved;if(ignoredHomingContact(query,other))return Miss;if(query.nativeClass==10){if(other.nativeClass!=1)return Miss;if(query.localPlayer<0||other.projectileOwner<0)return Unresolved;return query.localPlayer!=other.projectileOwner?Hit:Miss;}if(other.nativeClass==10)return Miss;
  //499a70 sorts class bytes, but499bc8 returns the ORIGINAL first
  //argument address byte when the lower class is19. Use the powerup
  //query UID here, not the droplet UID or the lower-class parent rule.
  if(query.nativeClass==20&&other.nativeClass==19){if(query.actor.slot<0||query.actor.slot>=WorldActorLedger::Capacity)return Unresolved;return NativeLiquidDripRegistry::pairAdmitted(query.actor.slot,other.nativeClass,query.parent,other.parent)?Hit:Miss;}
  if(query.nativeClass==19){if(query.liquidSubtype<0||query.liquidSubtype>255)return Unresolved;if(other.nativeClass==1)return Hit;if(other.nativeClass<19)return query.liquidSubtype==7&&query.parent==other.parent?Miss:Hit;return NativeLiquidDripRegistry::pairAdmitted(query.actor.slot,other.nativeClass,query.parent,other.parent)?Hit:Miss;}
  if(other.nativeClass==19){if(other.liquidSubtype<0||other.liquidSubtype>255)return Unresolved;if(other.liquidSubtype==7&&other.emitterParent==query.parent)return Miss;}return Hit;
 }
 //499d40/499e60 scan cached coarse cells X then Z, in intrusive next order.
 //Repeated roots in different cells are intentionally not deduplicated.
 static LookupResult lookup(const Node& query,uint16_t spatialFlags,const std::array<int16_t,4>& cachedRectangle,const NativeCoarseActorLinks& links,const Reader& read,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!read||!supportedQuery(query.nativeClass)||query.actor.slot<0||query.actor.slot>=512||!query.children.empty())return {};if(!(query.flags&4)||!(spatialFlags&1))return {Miss,{},{}};
  std::array<int,4> rectangle;for(int i=0;i<4;i++)rectangle[i]=std::clamp(int(cachedRectangle[i]),0,63);
  LookupResult result{Miss,{},{}};
  for(int x=rectangle[0];x<=rectangle[1];x++){for(int z=rectangle[2];z<=rectangle[3];z++){
   links.first(x,z,[&](Handle actor){if(same(actor,query.actor))return false;Node root;if(!read(actor,root)||!same(root.actor,actor)){result={Unresolved,{},{}};return true;}if(root.parent!=0xffff||!(root.flags&4))return false;
    const Reader cached=[&](Handle h,Node& node){if(same(h,actor)){node=root;return true;}return read(h,node);};const auto selected=select(query,actor,cached,meshes,sine);if(selected.status==Miss)return false;result={selected.status,actor,selected.leaf};return true;
   });if(result.status!=Miss)return result;
  }}
  return result;
 }
 //49eac0 is a separate pass after coarse contact: any occupied fine tile
 //triggers a descending global-slot scan, not a per-tile ownership lookup.
 static LookupResult lookupFine(const Node& query,int width,int height,const std::function<uint8_t(int,int)>& cellFlags,const WorldActorLedger& ledger,const Reader& read,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!read||!cellFlags||!supportedQuery(query.nativeClass)||!query.geometryKnown||!query.children.empty()||width<1||width>128||height<1||height>128)return {};
  const auto window=NativeSceneryPointQuery::window(query.worldBounds,width,height);const int minX=window[0],maxX=window[1],minZ=window[2],maxZ=window[3];
  for(int x=minX;x<=maxX;x++){for(int z=minZ;z<=maxZ;z++){if(!(cellFlags(x,z)&0x80))continue;for(int slot=511;slot>=0;slot--){const auto actor=ledger.handle(slot);if(!ledger.valid(actor)||!(ledger.slots[slot].nativeSpatialFlags&2)||same(actor,query.actor))continue;Node root;if(!read(actor,root)||!same(root.actor,actor))return {};if(root.parent!=0xffff)continue;
   const Reader cached=[&](Handle h,Node& node){if(same(h,actor)){node=root;return true;}return read(h,node);};const auto selected=select(query,actor,cached,meshes,sine);if(selected.status!=Miss)return {selected.status,actor,selected.leaf};
  }}}
  return {Miss,{},{}};
 }
 //49ecb0 scans the global active chain from its newest head. Unlike the
 //coarse and fine passes, this branch has no spatial-bit or tile admission.
 //Candidate roots must still be physically unparented;4990a0 then selects
 //the actual contacted leaf from the actor pair.
 static LookupResult lookupSpecial(const Node& query,const WorldActorLedger& ledger,const ParentReader& parentOf,const Reader& read,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!parentOf||!read||!supportedQuery(query.nativeClass)||!query.children.empty()||!ledger.valid(query.actor))return {};
  //499700 rejects a disabled query before any foreign shape can matter.
  if(!(query.flags&4u))return {Miss,{},{}};if(!query.geometryKnown)return {};
  std::vector<Handle> order;if(!ledger.activeOrder(order))return {};
  for(const auto actor:order){if(same(actor,query.actor))continue;uint16_t parent=0xffff;if(!parentOf(actor,parent))return {};if(parent!=0xffff)continue;Node root;if(!read(actor,root)||!same(root.actor,actor)||root.parent!=parent)return {};
   const Reader cached=[&](Handle h,Node& node){if(same(h,actor)){node=root;return true;}return read(h,node);};const auto selected=select(query,actor,cached,meshes,sine);if(selected.status!=Miss)return {selected.status,actor,selected.leaf};
  }return {Miss,{},{}};
 }
 //49e410 keeps X/radius as integer-loaded x87 operands, but spills Z to
 //float32 before squaring. Each squared value is a float32 argument to4227b0.
 static int32_t scenerySquared(int32_t coordinate,bool spillInput=false){return NativeSceneryPointQuery::squared(coordinate,spillInput);}
 static bool sceneryOverlap(const Node& query,int x,int z,int32_t top){return NativeSceneryPointQuery::overlap(query.nativeClass,query.shape.center,query.shape.radius,query.worldBounds[2],x,z,top);}
 struct SceneryCell {int index=-1;int32_t top=0;};
 struct SceneryResult {Status status=Unresolved;int index=-1;};
 //49e2c0 scans current fine extents in X/Z order and stops at first hit.
 static SceneryResult lookupScenery(const Node& query,int width,int height,const std::function<bool(int,int,SceneryCell&)>& read){
  if(!read||width<1||width>128||height<1||height>128)return {};const auto window=NativeSceneryPointQuery::window(query.worldBounds,width,height);const int minX=window[0],maxX=window[1],minZ=window[2],maxZ=window[3];
  for(int x=minX;x<=maxX;x++){for(int z=minZ;z<=maxZ;z++){SceneryCell cell;if(read(x,z,cell)&&sceneryOverlap(query,x,z,cell.top))return {Hit,cell.index};}}return {Miss,-1};
 }
 //49e1d0 copies the current42-word pose once.484fd0 reads, but does not
 //modify, that copy: both retries use the SAME midpoint, never a quarter-step.
 static std::array<int32_t,3> backout(const std::array<int32_t,3>& current,const std::array<int32_t,3>& previous,const std::function<void(const std::array<int32_t,3>&)>& commit,const std::function<bool()>& overlaps){
  if(!commit||!overlaps)throw std::runtime_error("Missing native contact backout adapter");std::array<int32_t,3> midpoint;for(int axis=0;axis<3;axis++){const int32_t sum=NativeActorCachedPose::add(current[axis],previous[axis]);midpoint[axis]=sum>=0?sum/2:-int32_t((-int64_t(sum)+1)/2);}
  commit(midpoint);if(overlaps())commit(midpoint);if(overlaps()){commit(previous);return previous;}return midpoint;
 }
 static bool same(Handle a,Handle b){return a.slot==b.slot&&a.generation==b.generation;}
 static bool boundsOverlap(const std::array<int32_t,6>& a,const std::array<int32_t,6>& b){for(int axis=0;axis<3;axis++)if(a[axis*2]>b[axis*2+1]||b[axis*2]>a[axis*2+1])return false;return true;}
 //4990a0/499160/499c30 preserve both contacted outputs and asymmetric
 //child/sibling traversal. Class-specific ownership gates remain explicit.
 struct PairResult {Status status=Unresolved;Handle first,second;};
 using PairAdmission=std::function<Status(const Node&,const Node&)>;
 static PairResult selectPair(const Node& first,const Node& second,const Reader& read,const PairAdmission& rootAdmission,const PairAdmission& leafAdmission,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(first.coopRig>=0&&second.coopRig>=0&&first.coopRig!=second.coopRig)return {Miss,{},{}};
  if(first.actor.slot<0||first.actor.slot>=512||second.actor.slot<0||second.actor.slot>=512)return {};if(!(first.flags&4u)||!(second.flags&4u))return {Miss,{},{}};
  const auto leaf=[&](const Node& a,const Node& b)->PairResult{if(!(a.flags&4u)||!(b.flags&4u))return {Miss,{},{}};if(!leafAdmission)return {};const auto admitted=leafAdmission(a,b);if(admitted!=Hit)return {admitted,{},{}};if(!a.geometryKnown||!b.geometryKnown)return {};return NativeRadialContact::overlaps(a.shape,b.shape,meshes,sine)?PairResult{Hit,a.actor,b.actor}:PairResult{Miss,{},{}};};
  const auto get=[&](Handle actor,Node& node){return read&&actor.slot>=0&&actor.slot<512&&read(actor,node)&&same(actor,node.actor);};
  //An explicit stack retains source lazy preorder without recursive C++ stack use.
  const auto walk=[&](const std::vector<Handle>& siblings,const auto& visit)->PairResult{struct Frame {std::vector<Handle> siblings;size_t next=0;int owner=-1;};std::vector<Frame> frames;frames.push_back({siblings,0,-1});std::array<bool,512> active{};while(!frames.empty()){auto& frame=frames.back();if(frame.next==frame.siblings.size()){if(frame.owner>=0)active[frame.owner]=false;frames.pop_back();continue;}const auto actor=frame.siblings[frame.next++];Node candidate;if(!get(actor,candidate)||active[actor.slot])return {};const auto result=visit(candidate);if(result.status!=Miss)return result;if(!candidate.children.empty()){active[actor.slot]=true;frames.push_back({std::move(candidate.children),0,actor.slot});}}return {Miss,{},{}};};
  const auto single=[&](const Node& fixed,const std::vector<Handle>& siblings){return walk(siblings,[&](const Node& candidate){return leaf(fixed,candidate);});};
  if(first.children.empty()&&second.children.empty())return leaf(first,second);
  if(first.children.empty()!=second.children.empty()){const Node& compound=first.children.empty()?second:first;const Node& fixed=first.children.empty()?first:second;if(!rootAdmission)return {};const auto admitted=rootAdmission(compound,fixed);if(admitted!=Hit)return {admitted,{},{}};}
  if(!first.geometryKnown||!second.geometryKnown)return {};if(!boundsOverlap(first.worldBounds,second.worldBounds))return {Miss,{},{}};
  if(first.children.empty())return single(first,second.children);if(second.children.empty()){auto result=single(second,first.children);std::swap(result.first,result.second);return result;}
  return walk(first.children,[&](const Node& candidate){return single(candidate,second.children);});
 }
 //499d40/49eac0/49ecb0 candidate searches preserve both selected leaves.
 struct PairLookupResult {Status status=Unresolved;Handle root,first,second;Handle unread{};};
 static PairLookupResult lookupPair(const Node& query,uint16_t spatialFlags,const std::array<int16_t,4>& cachedRectangle,const NativeCoarseActorLinks& links,const Reader& read,const PairAdmission& rootAdmission,const PairAdmission& leafAdmission,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!read||!links.ledger.valid(query.actor))return {};if(!(query.flags&4u)||!(spatialFlags&1u))return {Miss,{},{},{}};std::array<int,4> rectangle;for(int i=0;i<4;i++)rectangle[i]=std::clamp(int(cachedRectangle[i]),0,63);PairLookupResult result{Miss,{},{},{}};
  for(int x=rectangle[0];x<=rectangle[1];x++)for(int z=rectangle[2];z<=rectangle[3];z++){links.first(x,z,[&](Handle actor){if(same(actor,query.actor))return false;Node root;if(!read(actor,root)||!same(root.actor,actor)){result={};result.unread=actor;return true;}if(root.parent!=65535||!(root.flags&4u))return false;const auto selected=selectPair(query,root,read,rootAdmission,leafAdmission,meshes,sine);if(selected.status==Miss)return false;result={selected.status,actor,selected.first,selected.second};return true;});if(result.status!=Miss)return result;}return result;
 }
 static PairLookupResult lookupFinePair(const Node& query,int width,int height,const std::function<uint8_t(int,int)>& cellFlags,const WorldActorLedger& ledger,const Reader& read,const PairAdmission& rootAdmission,const PairAdmission& leafAdmission,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!read||!cellFlags||!ledger.valid(query.actor)||!query.geometryKnown||width<1||width>128||height<1||height>128)return {};const auto window=NativeSceneryPointQuery::window(query.worldBounds,width,height);const int minX=window[0],maxX=window[1],minZ=window[2],maxZ=window[3];
  for(int x=minX;x<=maxX;x++)for(int z=minZ;z<=maxZ;z++){if(!(cellFlags(x,z)&128u))continue;for(int slot=511;slot>=0;slot--){const auto actor=ledger.handle(slot);if(!ledger.valid(actor)||!(ledger.slots[slot].nativeSpatialFlags&2u)||same(actor,query.actor))continue;Node root;if(!read(actor,root)||!same(root.actor,actor))return {};if(root.parent!=65535)continue;const auto selected=selectPair(query,root,read,rootAdmission,leafAdmission,meshes,sine);if(selected.status!=Miss)return {selected.status,actor,selected.first,selected.second};}}return {Miss,{},{},{}};
 }
 static PairLookupResult lookupSpecialPair(const Node& query,const WorldActorLedger& ledger,const ParentReader& parentOf,const Reader& read,const PairAdmission& rootAdmission,const PairAdmission& leafAdmission,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!parentOf||!read||!ledger.valid(query.actor))return {};std::vector<Handle> order;if(!ledger.activeOrder(order))return {};for(const auto actor:order){if(same(actor,query.actor))continue;uint16_t parent=65535;if(!parentOf(actor,parent))return {};if(parent!=65535)continue;Node root;if(!read(actor,root)||!same(root.actor,actor)||root.parent!=parent)return {};const auto selected=selectPair(query,root,read,rootAdmission,leafAdmission,meshes,sine);if(selected.status!=Miss)return {selected.status,actor,selected.first,selected.second};}return {Miss,{},{},{}};
 }
 static Result select(const Node& query,Handle other,const Reader& read,const PartMeshes& meshes,const std::array<int,5120>& sine){
  if(!read||!supportedQuery(query.nativeClass)||query.actor.slot<0||query.actor.slot>=512||!query.children.empty())return {};
  Node root;if(!read(other,root)||!same(root.actor,other))return {};if(!(query.flags&4)||!(root.flags&4))return {Miss,{}};
  if(!query.geometryKnown)return {};
  //499a70 rejects disabled/shared-parent/class-excluded leaves before radial
  //geometry is needed. An admitted but unmigrated profile stays unresolved.
  auto leafHit=[&](const Node& node){if(!(node.flags&4))return Miss;const auto accepted=admission(query,node);if(accepted!=Hit)return accepted;if(!node.geometryKnown)return Unresolved;return NativeRadialContact::overlaps(query.shape,node.shape,meshes,sine)?Hit:Miss;};
  if(root.children.empty()){const auto status=leafHit(root);return {status,status==Hit?root.actor:Handle{}};}
  //4994f0 gates compound-root bounds before descendant leaf admission.
  if(!root.geometryKnown)return {};if(!boundsOverlap(root.worldBounds,query.worldBounds))return {Miss,{}};
  std::array<bool,512> visited{};if(other.slot<0||other.slot>=512)return {};visited[other.slot]=true;
  std::function<Result(Handle)> descend=[&](Handle actor)->Result{if(actor.slot<0||actor.slot>=512||visited[actor.slot])return {};visited[actor.slot]=true;Node node;if(!read(actor,node)||!same(node.actor,actor))return {};const auto status=leafHit(node);if(status!=Miss)return {status,status==Hit?actor:Handle{}};for(const auto child:node.children){const auto result=descend(child);if(result.status!=Miss)return result;}return {Miss,{}};};
  for(const auto child:root.children){const auto result=descend(child);if(result.status!=Miss)return result;}return {Miss,{}};
 }
};
using NativeLiquidContactSelection=NativeActorContactSelection; //Compatibility for the existing class19 adapters.
//488360/4a1020/4a11f0/4a1300 construction state. This becomes known
//only through the native constructor, never by importing a legacy flight pose.
//485600 copies the48c840 template: interaction1be=FF, projection1bf=0,
//liquid1e7/1e8 and flash1eb/pulse1ec=0. Shot.health/transform stay canonical.
struct NativeActorPickupClock {uint8_t remaining=0,saved=0;bool remainingKnown=false,savedKnown=false;};
//48c840 copied health/feedback bytes, for constructors that do not install
//model health. Flags, motion, liquid and geometry remain with their real owners.
struct NativeActorHealthFeedback {PartHealth health{0,0,0,0,0,true};ActorRecovery recovery;ActorGraphicFeedback feedback;};
struct NativeActorCommonFields {NativeActorPickupClock pickupRestore{0,0,true,true};uint8_t projectionFlags=0,interactionMarker=255,pulseTicks=0;bool nativeGraphicFeedbackOwned=false;};
struct NativeActorCommonFeedback : NativeActorHealthFeedback, NativeActorCommonFields {};
struct NativeActorTemplateFeedback : NativeActorCommonFeedback {int actorPickupCategory=4;};
struct NativeProjectileBody {
 bool known=false,commonKnown=false,homingTargetLost=false,homingOriginalTargetKnown=false;WorldActorLedger::Handle homingOriginalTarget;IgnitionStatus nativeBurn;NativeActorLiquidState liquidState;NativeActorPickupClock pickupRestore;ActorRecovery recovery;ActorGraphicFeedback feedback;uint8_t projectionFlags=0,interactionMarker=255,pulseTicks=0;bool nativeGraphicFeedbackOwned=false;std::array<uint8_t,39> privateData{};uint32_t flags=0;uint16_t physics=0;uint8_t category=0;int model=-1,rotationMode=2;int32_t mass=0,radius=0;std::array<int32_t,6> bounds{},nominal{};NativeActorCachedPose pose;std::array<int32_t,3> velocity{};std::weak_ptr<void> graphicOwner;
};
struct NativeProjectileConstruction {
 enum Route {Graphic,HalfCube,Wide};
 //485730 zeroes the complete0x27-byte class1 private record;488360
 //writes factor/emitter and4a1120 writes type. Preserve opaque zero tails.
 static std::array<uint8_t,39> privateRecord(int type,int factor,uint16_t emitter){std::array<uint8_t,39> data{};for(int i=0;i<4;i++){data[i]=uint8_t(uint32_t(type)>>(i*8));data[4+i]=uint8_t(uint32_t(factor)>>(i*8));}data[8]=uint8_t(emitter);data[9]=uint8_t(emitter>>8);return data;}

 static std::array<int32_t,6> bounds(Route route,std::array<int32_t,6> graphic={}){
  if(route==HalfCube)return {-32768,32768,-32768,32768,-32768,32768};
  constexpr std::array<int32_t,6> fallback{-65536,65536,-6553,6553,-65536,65536};if(route==Wide)return fallback;for(int i=0;i<6;i++)if(!graphic[i])graphic[i]=fallback[i];return graphic;
 }
 static NativeProjectileBody body(const SourceProjectileType& type,Route route,const std::array<int32_t,6>& graphic={}){
  NativeProjectileBody value;value.known=value.commonKnown=true;value.pickupRestore={0,0,true,true};value.flags=type.nativeActorFlags();value.nativeBurn.lit=(value.flags&0x10000u)!=0;value.physics=type.physics;value.category=type.variant;value.model=route==Graphic?type.model:-1;value.mass=type.mass;value.bounds=value.nominal=bounds(route,graphic);value.radius=NativeExplosion::radius(value.bounds);value.pose.commitBase({});return value;
 }
};
//421be0 launch state, after4a12c0 construction and before484fd0 pose publication.
//48c410 measures full velocity length but uses the horizontal heading cosine.
struct NativeGuidedProjectileLaunch {
 using Vec=std::array<int32_t,3>;using Matrix=NativeActorCachedPose::Matrix;
 static int32_t forwardSpeed(const Matrix& applied,const Vec& velocity,const PartMeshes& meshes,const std::array<int,5120>& sine){
  const Vec forward{applied[2],0,applied[10]},horizontal{velocity[0],0,velocity[2]};
  const int angle=NativeWeaponAim::elevationAngle(meshes,forward,horizontal);
  if(angle==4096)return 0;const int32_t speed=NativeContactVectorArithmetic::length(velocity);
  return angle?NativePreciseProjectileLaunch::product(speed,sine[size_t(angle&4095)+1024]):speed;
 }
 static bool prepare(const NativeProjectileBody& input,const Matrix& applied,const Vec& emitterVelocity,int32_t emitterRadius,const NativeWeaponTargetReference& target,const PartMeshes& meshes,const std::array<int,5120>& sine,NativeProjectileBody& out){
  if(!input.known||input.privateData[0]!=7||input.privateData[1]||input.privateData[2]||input.privateData[3])return false;
  auto next=input;std::copy(target.bytes.begin(),target.bytes.end(),next.privateData.begin()+13);
  const int32_t speed=forwardSpeed(applied,emitterVelocity,meshes,sine);
  const int32_t offset=NativeActorCachedPose::add(NativeActorCachedPose::add(emitterRadius,input.radius),speed);
  next.pose.logicalPosition=NativePreciseProjectileLaunch::localPosition(applied,{0,0,offset});
  for(int axis=0;axis<3;axis++)next.velocity[axis]=NativePreciseProjectileLaunch::product(applied[axis*4+2],NativeActorCachedPose::add(speed,32768));
  next.privateData[12]|=1;next.privateData[10]=80;next.privateData[11]=0;out=std::move(next);return true;
 }
};
struct SourceCombat {
 struct Attack {int target=-1,wrapper=-1;SourceWeaponClock clock;bool actor=false,automatic=false;};
 struct Shot {WorldActorLedger::Handle actor,emitter,launchTank;NativeActorTransformClock transform;NativeProjectileBody nativeBody;bool active=false,ballistic=false,destroying=false,healthDeathPending=false;PartHealth health{0,0,0,0,0,true};ProjectilePayload payload;int launchCollisionOwner=-1;ContactVector position,velocity;int life=0,pitch=0,yaw=0,roll=0,sprite=-1;SceneryInstance drawnPose{};bool drawnPoseKnown=false;SpriteEffectClock animation;};
 ContactPhysics& physics;TankDrive& drive;Components& components;PartMeshes& meshes;SourceCombatData data;
 const ProjectileCatalog& catalog;const std::array<int,5120>& sine;std::vector<Attack> attacks;std::array<Shot,256> shots;
 std::function<bool(const std::pair<std::array<int32_t,3>,PartRotation>&,const std::array<int32_t,3>&)> nativeSheepFire;
 std::function<bool(int)> nativeWeaponClassStep;std::function<void(int)> nativeWeaponAuxiliaryReset;std::function<void(int,int)> nativeWeaponTransform;std::function<bool(WorldActorLedger::Handle)> nativeProjectileRetire;std::function<bool(WorldActorLedger::Handle)> deferNativeProjectileRetirement;std::function<bool(int,int)> nativeGuidedFire,nativeCannonFire,nativeBallisticFire,nativeStickyFire,nativeFlameFire,nativePebbleFire;std::function<int(int,int)> nativeWeaponTargetAssignment;std::function<void(int)> nativeWeaponTargetReset;std::function<bool(int,NativeWeaponTargetReference&)> nativeTargetReference;std::function<int(uint16_t,NativeWeaponTargetReference::Point&)> nativeTargetPosition;
 bool weaponReady(int variant)const{return SourceWeaponRecipe::lookup(variant).ready||(variant==65&&nativeCannonFire&&!weaponModels.programs[30].frames.empty())||(variant==69&&nativeBallisticFire&&!weaponModels.programs[29].frames.empty())||(variant==67&&nativeCannonFire&&!weaponModels.programs[28].frames.empty())||(variant==70&&nativeBallisticFire&&!weaponModels.programs[27].frames.empty())||(variant==59&&nativeCannonFire&&!weaponModels.programs[23].frames.empty())||(variant==52&&nativeCannonFire&&!weaponModels.programs[22].frames.empty())||(variant==50&&nativeCannonFire&&!weaponModels.programs[21].frames.empty())||(variant==51&&nativeCannonFire&&!weaponModels.programs[20].frames.empty())||((variant==54||variant==55)&&nativeCannonFire&&!weaponModels.programs[variant==54?18:19].frames.empty())||(variant==41&&nativeCannonFire&&!weaponModels.programs[17].frames.empty())||((variant==32||variant==48||variant==34||variant==37||variant==39||variant==66)&&bool(nativeCannonFire))||(variant==68&&bool(nativeStickyFire))||(variant==7&&bool(nativeGuidedFire))||((variant==1||variant==9||variant==22||variant==36||variant==38)&&bool(nativeBallisticFire));}
 std::function<bool(const Shot&,const ContactObstacle&)> gridImpact;std::function<WorldActorLedger::Handle(int)> emitterIdentity;std::function<int(const Shot&)> collisionOwner;std::function<bool(int,int,const ContactObstacle*)> collisionCandidate;
 WorldActorLedger* actors=nullptr;std::array<int,512> shotSlots;int shotCursor=0;
 WeaponModelAnimations weaponModels;std::vector<ModelAnimationClock> modelClocks;
 std::function<void(int,int)> orderAccepted;
 std::function<bool(int,int,bool,bool)> pendingOrder; //group,target,actor authority,forced
 std::function<bool(int)> eligible,actorEligible;std::function<ProjectilePayload(int,int)> payload;std::function<bool(const ProjectilePayload&,int)> impact;std::function<void(int)> flameEffects,directEffects,lavaMuzzle,electricMuzzle,heavyMuzzle,heavyShake;std::function<void(const Shot&,int)> electricContact;std::function<void(const Shot&)> rapidTrail,rapidImpact,flameContact,sheepTrail,lavaTrail,catapultTrail,ballisticTrail,shotDeath,cannonTerrain,pebbleObjectContact;std::function<std::pair<std::array<int32_t,3>,PartRotation>(int)> emitterPose;
 // Host transport only: the outgoing original packet still carries the UID.
 static constexpr int SceneTargetBase=65536,PointTargetBase=131072,RawSceneSourceBase=65536-512;
 struct FixedTarget {bool active=false;ContactVector point{};};std::vector<FixedTarget> pointTargets;
 std::function<bool(int)> sceneTargetable;std::function<ContactVector(int)> sceneTargetPosition;std::function<bool(const ProjectilePayload&,const ContactObstacle&)> sceneImpact;
 bool hasTarget(int id)const{if(id>=PointTargetBase)return id-PointTargetBase<int(pointTargets.size())&&pointTargets[id-PointTargetBase].active;return id>=SceneTargetBase?sceneTargetable&&sceneTargetable(id-SceneTargetBase):id>=0&&id<int(components.pieces.size());}
 ContactVector targetPosition(int id)const{if(id>=PointTargetBase)return pointTargets.at(id-PointTargetBase).point;return id>=SceneTargetBase?sceneTargetPosition(id-SceneTargetBase):physics.position(id);}
 //485f20 uses the addressed actor root or explicit point, not whichever
 //member the portable selection used to represent a tank. Native and older
 //launch owners consume the same real target provider in the normal host.
 bool weaponTargetPoint(int id,NativeWeaponTargetReference::Point& out)const{
  using Ref=NativeWeaponTargetReference;if(nativeTargetReference){Ref reference;if(!nativeTargetReference(id,reference))return false;const int result=Ref::resolve(reference,nativeTargetPosition,{},out);if(result==Ref::Unknown)throw std::runtime_error("Original weapon target position unresolved");return result==Ref::Resolved;}if(!hasTarget(id))return false;out=fixedPoint(targetPosition(id));return true;
 }
 int fired=0,hits=0,expired=0;std::string status="Select a tank; Ctrl-click a supported target to attack";
 SourceCombat(ContactPhysics& p,TankDrive& d,PartMeshes& m,Scenery& scene,const ProjectileCatalog& c,const std::array<int,5120>& table):physics(p),drive(d),components(p.c),meshes(m),data(decodeSourceCombat(sourceCombatBytes(".bin"))),catalog(c),sine(table){shotSlots.fill(-1);const int base=appendPartMeshBank(meshes,decodePartMeshes(sourceCombatBytes("-meshes.bin"),2));for(int type:{2,8}){data.types[type].mesh+=base;if(meshes.parts[data.types[type].mesh].model!=data.types[type].model)throw std::runtime_error("Mixed source projectile model bank");}for(auto& s:shots){s.sprite=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});components.artwork.sprites.resize(scene.sprites.size());components.artwork.sprites[s.sprite]=scene.sprites.back();}installWeaponModels();installSheepProjectile();installWeapon3();installWeapon27();installWeapon64();installWeapon21();installWeapon18();installWeapon7();installBallisticWeaponModels();installWeapon9Models();}
 ~SourceCombat(){for(auto& s:shots)retireShot(s);}
 ScenerySprite cannonProjectileSprite,largeCannonProjectileSprite;
 std::array<ScenerySprite,5> lavaFrames;SpriteEffectProgram lavaFlight;
 bool weapon7Installed=false;
 void installWeapon7(){if(weapon7Installed)return;auto art=decodeWeapon7(sourceCombatBytes("-weapon7.bin"));const auto& w=data.weapons[7];auto& t=data.types[7];if(t.model!=57||t.mass!=655||t.set!=0xc0||t.clear!=0x80800||t.physics!=1||t.variant!=4||w.minimum!=4*65536||w.maximum!=12*65536||w.tolerance!=341||w.turn!=1024||w.elevation!=1024||w.flags()!=18||w.raw[14]!=11||w.raw[15]||w.raw[22]!=3||w.raw[23]||w.frames()!=3)throw std::runtime_error("Mixed original weapon7 scheduling descriptor");const int base=appendPartMeshBank(meshes,std::move(art.meshes));t.mesh=base;t.bounds=art.bounds;weaponModels.programs[9]=std::move(art.programs[9]);weaponModels.frames[9]=std::move(art.frames[9]);for(auto& frame:weaponModels.frames[9])frame+=base;weapon7Installed=true;}
 void installWeapon9Models(){auto art=decodeWeapon9Models(sourceCombatBytes("-weapon9-models.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));weaponModels.programs[12]=std::move(art.programs[12]);weaponModels.frames[12]=std::move(art.frames[12]);for(auto& mesh:weaponModels.frames[12])mesh+=base;const auto& w=data.weapons[9];if(w.minimum||w.maximum!=14*65536||w.tolerance!=34||w.turn!=1024||w.elevation!=1024||w.flags()!=2||w.raw[14]!=13||w.raw[15]||w.raw[22]!=5||w.raw[23]||w.frames()!=3)throw std::runtime_error("Mixed original weapon9 scheduling");}
 void installWeapon18(){auto art=decodeWeapon18(sourceCombatBytes("-weapon18.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));data.types[13].mesh=base;data.types[13].bounds=art.bounds;largeCannonProjectileSprite=std::move(art.projectileSprite);weaponModels.programs[8]=std::move(art.programs[8]);weaponModels.frames[8]=std::move(art.frames[8]);for(auto& frame:weaponModels.frames[8])frame+=base;const auto& t=data.types[13];const auto& w=data.weapons[18];if(t.model!=194||t.mass!=655||t.set||t.clear!=0x40||t.physics!=1||t.variant!=4||w.minimum||w.maximum!=10*65536||w.tolerance!=34||w.turn!=512||w.elevation!=512||w.flags()!=2||w.raw[14]!=15||w.raw[15]!=16||w.raw[22]!=11||w.raw[23]!=4||w.frames()!=3||w.program[0]||w.program[1]!=3||w.program[2]!=1||w.program[3]!=1||w.program[4]||w.program[5]!=96)throw std::runtime_error("Mixed original weapon18 definition");}
 void installWeapon21(){auto art=sharedWeapon21Artwork();const int base=appendPartMeshBank(meshes,std::move(art.meshes));auto& t=data.types[16];t.mesh=base;t.bounds={-15104,15104,-14592,14592,-39168,39168};weaponModels.programs[7]=std::move(art.programs[7]);weaponModels.frames[7]=std::move(art.frames[7]);for(auto& frame:weaponModels.frames[7])frame+=base;const auto& w=data.weapons[21];if(t.model!=197||t.mass!=655||t.set||t.clear!=0x8040||t.physics!=1||t.variant!=4||w.minimum!=10*65536||w.maximum!=18*65536||w.tolerance!=102||w.turn!=1024||w.elevation!=1024||w.flags()!=2||w.raw[14]!=13||w.raw[15]!=16||w.raw[22]!=1||w.raw[23]!=1||w.frames()!=3)throw std::runtime_error("Mixed original weapon21 scheduling");}
 void installWeapon64(){auto art=decodeWeapon64(sourceCombatBytes("-weapon64.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));weaponModels.programs[6]=std::move(art.programs[6]);weaponModels.frames[6]=std::move(art.frames[6]);for(auto& frame:weaponModels.frames[6])frame+=base;const auto& w=data.weapons[64];if(w.minimum||w.maximum!=6*65536||w.tolerance!=34||w.turn!=512||w.elevation!=512||w.flags()!=4||w.raw[16]!=6||w.raw[17]!=64||w.raw[22]!=2||w.raw[23]!=4||w.frames()!=2||w.program[0]!=1||w.program[1]!=1||w.program[2]!=0||w.program[3]!=124)throw std::runtime_error("Mixed original weapon64 scheduling");}
 void installWeapon27(){auto art=decodeWeapon27(sourceCombatBytes("-weapon27.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));weaponModels.programs[5]=std::move(art.programs[5]);weaponModels.frames[5]=std::move(art.frames[5]);for(auto& mesh:weaponModels.frames[5])mesh+=base;auto& t=data.types[22];const auto& w=data.weapons[27];if(t.mass!=655||t.model!=0xffff||t.set!=0x200000||t.clear!=0x8040||t.physics!=1||t.variant!=4||w.minimum||w.maximum!=8*65536||w.tolerance!=341||w.turn!=1024||w.elevation!=1024||w.flags()!=2||w.raw[14]!=17||w.raw[15]!=16||w.raw[22]!=3||w.raw[23]!=1||w.frames()!=3)throw std::runtime_error("Mixed original weapon27 descriptor");t.bounds={-32768,32768,-32768,32768,-32768,32768};}
 void installWeapon3(){auto art=decodeWeapon3(sourceCombatBytes("-weapon3.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));data.types[3].mesh=base;data.types[3].bounds=art.bounds;weaponModels.programs[4]=std::move(art.firing);weaponModels.frames[4]=std::move(art.firingMeshes);for(auto& frame:weaponModels.frames[4])frame+=base;for(int i=0;i<5;i++)lavaFrames[i]=std::move(art.art.sprites[i]);lavaFlight=art.flight;const auto& w=data.weapons[3];const auto& t=data.types[3];if(t.model!=56||t.mass!=655||t.set||t.clear!=0x40||t.physics!=1||t.variant!=4||w.minimum||w.maximum!=12*65536||w.tolerance!=113||w.turn!=796||w.elevation!=796||w.flags()!=20||w.raw[16]!=10||w.raw[17]||w.raw[22]!=2||w.raw[23]||w.frames()!=21)throw std::runtime_error("Mixed original lava thrower combat definition");}
 void installWeaponModels(){weaponModels=decodeWeaponModels(sourceCombatBytes("-weapon-models.bin"));const int base=appendPartMeshBank(meshes,std::move(weaponModels.meshes));for(auto& frames:weaponModels.frames)for(auto& mesh:frames)mesh+=base;auto extra=decodeWeapon16(sourceCombatBytes("-weapon16-sprites.bin"));const int extraBase=appendPartMeshBank(meshes,std::move(extra.meshes));data.types[11].mesh=extraBase;data.types[11].bounds=extra.bounds;cannonProjectileSprite=std::move(extra.projectileSprite);weaponModels.programs[2]=std::move(extra.program);weaponModels.frames[2]=std::move(extra.frames);for(auto& mesh:weaponModels.frames[2])mesh+=extraBase;const auto& w=data.weapons[16];if(data.types[11].model!=193||data.types[11].mass!=655||data.types[11].set!=0||data.types[11].clear!=0x40||data.types[11].physics!=1||data.types[11].variant!=4||w.maximum!=8*65536||w.minimum||w.flags()!=18||w.raw[14]!=14||w.raw[15]!=16||w.frames()!=3)throw std::runtime_error("Mixed original weapon16 definition");const auto& rapid=sharedWeapon20Artwork();const int rapidBase=appendPartMeshBank(meshes,rapid.meshes);data.types[15].mesh=rapidBase;data.types[15].bounds=rapid.bounds;weaponModels.programs[3]=rapid.firing;weaponModels.frames[3]=rapid.firingMeshes;for(auto& mesh:weaponModels.frames[3])mesh+=rapidBase;const auto& r=data.weapons[20];const auto& t=data.types[15];if(t.model!=195||t.mass!=655||t.set!=0x200000||t.clear!=0x8040||t.physics!=1||t.variant!=4||r.minimum||r.maximum!=8*65536||r.tolerance!=341||r.turn!=512||r.elevation!=512||r.flags()!=18||r.raw[14]!=16||r.raw[15]!=16||r.frames()!=2||r.program[0]!=1||r.program[1]!=30||r.program[2]!=0||r.program[3]!=60)throw std::runtime_error("Mixed original weapon20 descriptor");}
 void installSheepProjectile(){auto& type=data.types[53];if(type.mass!=655||type.model!=568||type.set!=0x200000||type.clear!=0x40||type.physics!=1||type.variant!=4)throw std::runtime_error("Mixed native sheep projectile definition");type.mesh=appendPartMeshBank(meshes,decodeSheepProjectile(sourceCombatBytes("-sheep.bin")));type.bounds={-32768,32768,-32768,32768,-32768,32768};}
 void installMedievalWeaponModels(bool weapon41=false,bool industrial=false,bool weapon51=false,bool weapon50=false,bool weapon52=false,bool weapon59=false){auto art=decodeMedievalWeaponModels(sourceCombatBytes(weapon59?"-industrial-models-v9.bin":weapon52?"-industrial-models-v8.bin":weapon50?"-industrial-models-v7.bin":weapon51?"-industrial-models-v6.bin":industrial?"-industrial-models.bin":weapon41?"-medieval-models-v4.bin":"-medieval-models-v3.bin"));if(art.programs[15].selector!=0x200f||art.programs[16].selector!=0x2011)throw std::runtime_error("Missing original weapon38 firing model program");if(weapon41&&art.programs[17].selector!=0x2013)throw std::runtime_error("Missing original weapon41 model program");const int base=appendPartMeshBank(meshes,std::move(art.meshes));for(int index=13;index<(weapon59?24:weapon52?23:weapon50?22:weapon51?21:industrial?20:weapon41?18:17);++index){weaponModels.programs[index]=std::move(art.programs[index]);weaponModels.frames[index]=std::move(art.frames[index]);for(auto& mesh:weaponModels.frames[index])mesh+=base;}for(int variant:{34,36}){const auto& w=data.weapons[variant];if((int(w.raw[14])|(int(w.raw[15])<<8))!=(variant==34?0x200e:0x2012)||!(w.flags()&2u))throw std::runtime_error("Mixed Medieval weapon animation selection");}}
 void installFutureWeapon65Models(){auto art=decodeFutureWeapon65Models(sourceCombatBytes("-future65-models.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));weaponModels.programs[30]=std::move(art.programs[30]);weaponModels.frames[30]=std::move(art.frames[30]);for(auto& mesh:weaponModels.frames[30])mesh+=base;const auto& w=data.weapons[65];if(w.flags()!=20||(int(w.raw[16])|(int(w.raw[17])<<8))!=0x4007)throw std::runtime_error("Mixed original weapon65 firing selector");}
 void installFutureWeapon69Models(){auto art=decodeFutureWeapon69Models(sourceCombatBytes("-future69-models.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));weaponModels.programs[29]=std::move(art.programs[29]);weaponModels.frames[29]=std::move(art.frames[29]);for(auto& mesh:weaponModels.frames[29])mesh+=base;const auto& w=data.weapons[69];if(!(w.flags()&4u)||(int(w.raw[16])|(int(w.raw[17])<<8))!=0x400b)throw std::runtime_error("Mixed original weapon69 firing selection");}
 void installFutureWeapon67Models(){auto art=decodeFutureWeapon67Models(sourceCombatBytes("-future67-models.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));weaponModels.programs[28]=std::move(art.programs[28]);weaponModels.frames[28]=std::move(art.frames[28]);for(auto& mesh:weaponModels.frames[28])mesh+=base;const auto& w=data.weapons[67];if(w.flags()!=4||(int(w.raw[16])|(int(w.raw[17])<<8))!=0x4009)throw std::runtime_error("Mixed original weapon67 firing selection");}
 void installFutureWeapon70Models(){auto art=decodeFutureWeaponModels(sourceCombatBytes("-future70-models.bin"),true);const int base=appendPartMeshBank(meshes,std::move(art.meshes));weaponModels.programs[27]=std::move(art.programs[27]);weaponModels.frames[27]=std::move(art.frames[27]);for(auto& mesh:weaponModels.frames[27])mesh+=base;const auto& w=data.weapons[70];if(w.flags()!=2||(int(w.raw[14])|(int(w.raw[15])<<8))!=0x400c)throw std::runtime_error("Mixed original weapon70 firing selection");}
 void installFutureWeaponModels(){auto art=decodeFutureWeaponModels(sourceCombatBytes("-future-models.bin"));const int base=appendPartMeshBank(meshes,std::move(art.meshes));for(int index=24;index<27;index++){weaponModels.programs[index]=std::move(art.programs[index]);weaponModels.frames[index]=std::move(art.frames[index]);for(auto& mesh:weaponModels.frames[index])mesh+=base;}for(int variant:{64,66,68}){const auto& w=data.weapons[variant];if(!(w.flags()&4u)||(int(w.raw[16])|(int(w.raw[17])<<8))!=(variant==64?0x4006:variant==66?0x4008:0x400a))throw std::runtime_error("Mixed Future source firing selection");}}
 void installBallisticWeaponModels(){auto assets=decodeBallisticWeaponModels(sourceCombatBytes("-ballistic-models.bin"));const int base=appendPartMeshBank(meshes,std::move(assets.meshes));for(int index:{10,11}){weaponModels.programs[index]=std::move(assets.programs[index]);weaponModels.frames[index]=std::move(assets.frames[index]);for(auto& mesh:weaponModels.frames[index])mesh+=base;}for(int variant:{1,22}){const auto& w=data.weapons[variant];if(w.minimum!=(variant==1?0:6*65536)||w.maximum!=12*65536||w.flags()!=(variant==1?2:18)||(int(w.raw[14])|(int(w.raw[15])<<8))!=(variant==1?12:0x1012)||w.frames()!=3)throw std::runtime_error("Mixed original ballistic weapon definition");}}
 void resetWeaponModel(int id){if(id<0||id>=int(modelClocks.size())||modelClocks[id].program<0||!modelClocks[id].nativeOwner.expired())return;modelClocks[id]={};if(id<int(components.visualMeshes.size()))components.visualMeshes[id]=-1;}
 bool startWeaponModel(int id,int selector){if(id<0||id>=int(components.pieces.size())||(id<int(modelClocks.size())&&!modelClocks[id].nativeOwner.expired()))return false;for(int i=0;i<int(weaponModels.programs.size());i++)if(weaponModels.programs[i].selector==selector){modelClocks.resize(components.pieces.size());modelClocks[id].start(i,weaponModels.programs[i]);components.visualMeshes[id]=weaponModels.frames[i][0];return true;}return false;}
 void stepWeaponModels(){modelClocks.resize(components.pieces.size());for(int id=0;id<int(modelClocks.size());id++){auto& clock=modelClocks[id];if(!clock.nativeOwner.expired()||clock.program<0)continue;if(!components.pieces[id].active||components.pieces[id].kind!=2){resetWeaponModel(id);continue;}clock.step(weaponModels.programs[clock.program]);components.visualMeshes[id]=weaponModels.frames[clock.program][clock.frame];}}
 static double quant(double v){return std::trunc(v*65536)/65536.0;}
 static ContactVector quant(ContactVector p){return {quant(p.x),quant(p.y),quant(p.z)};}
 static int degrees(int angle){const int a=((angle&4095)*360+180)>>12;return a>180?a-360:a;}
 int targetMember(int group)const{if(group<0||group>=int(components.stacks.size())||components.stacks[group].empty())return -1;const auto& members=components.stacks[group];for(int kind:{2,1}){int best=-1,health=1025;for(int id:members){const auto& p=components.pieces[id];if(p.active&&p.kind==kind&&p.health.value<health){best=id;health=p.health.value;}}if(best>=0)return best;}for(int kind:{0,3})for(int id:members)if(components.pieces[id].active&&components.pieces[id].kind==kind)return id;return -1;}
 bool targetable(int id)const{if(id>=PointTargetBase)return hasTarget(id);if(id>=SceneTargetBase)return sceneTargetable&&sceneTargetable(id-SceneTargetBase);return id>=0&&id<int(components.pieces.size())&&components.pieces[id].active&&components.pieces[id].health.known&&!physics.protectedParts[id]&&(components.pieces[id].entityType==0||components.pieces[id].entityType==9);}
 bool automaticAllowed(int group)const{if(group<0||group>=int(components.stacks.size()))return false;for(int id:components.stacks[group])if(id<int(attacks.size())){const auto& a=attacks[id];if(!a.automatic&&a.target>=0&&(targetable(a.target)||(a.wrapper>=0&&a.wrapper<int(components.stacks.size())&&components.stacks[a.wrapper].size()>1)))return false;}return true;}
 //4b28a0 retains a selected member during a firing cycle. After441260 clears
 //that member latch, a new order can bind one while the cycle keeps running.
 // Wrapper-phase assignment retains ownership/target admission and manual
 // priority, but must not cancel navigation or request a fresh attack order.
 bool canAssign(int group,int target,bool actor=false,bool automatic=false,bool respectManualPriority=true)const{if(automatic&&respectManualPriority&&!automaticAllowed(group))return false;const auto& admission=actor?actorEligible:eligible;if(!admission||!admission(group)||!targetable(target)||(target<SceneTargetBase&&components.pieces[target].group==group))return false;for(int id:components.stacks[group])if(components.pieces[id].kind==2&&weaponReady(components.pieces[id].variant))return true;return false;}
 bool assignTarget(int group,int target,bool actor=false,bool automatic=false,bool respectManualPriority=true){if(!canAssign(group,target,actor,automatic,respectManualPriority))return false;attacks.resize(components.pieces.size());bool accepted=false;const int targetGroup=target<SceneTargetBase?components.pieces[target].group:-1;for(int id:components.stacks[group]){const auto& w=components.pieces[id];if(w.kind!=2||!weaponReady(w.variant))continue;attacks[id].actor=actor;attacks[id].automatic=automatic;accepted=true;if(nativeWeaponTargetAssignment&&!attacks[id].clock.nativeOwner.expired()){const int assigned=nativeWeaponTargetAssignment(id,target);if(assigned<0)throw std::runtime_error("Native weapon target assignment lost its actual owner");if(!assigned)continue;}else if(attacks[id].clock.firing&&attacks[id].target>=0)continue;attacks[id].target=target;attacks[id].wrapper=targetGroup>=0&&components.stacks[targetGroup].size()>1?targetGroup:-1;}return accepted;}
 bool assignPoint(int group,ContactVector point,bool actor=true,bool automatic=false){if(group<0||group>=int(components.stacks.size()))return false;pointTargets.resize(components.stacks.size());pointTargets[group]={true,point};if(assignTarget(group,PointTargetBase+group,actor,automatic,false))return true;pointTargets[group]={};return false;}
 bool command(int group,int target,bool actor=false,bool automatic=false,bool forced=false){if(!automatic&&pendingOrder){if(!canAssign(group,target,actor,false)||!pendingOrder(group,target,actor,forced))return false;status="Target acquired";return true;}if(!assignTarget(group,target,actor,automatic))return false;if(!automatic){drive.orders[group]={};if(orderAccepted)orderAccepted(group,target);}status="Target acquired";return true;}
 //441260 clears the selected-member bit8 and restores the constructor model.
 //Its weapon-cycle bit1, frame, remaining time and fractional progress survive.
 void resetAttack(int id){if(id>=0&&id<int(attacks.size())){if(nativeWeaponTargetReset&&!attacks[id].clock.nativeOwner.expired())nativeWeaponTargetReset(id);auto& a=attacks[id];a.target=a.wrapper=-1;}resetWeaponModel(id);}
 void cancelAutomatic(int group){if(group<0||group>=int(components.stacks.size()))return;for(int id:components.stacks[group])if(id<int(attacks.size())&&attacks[id].automatic)resetAttack(id);}
 void cancel(int group){if(group<0||group>=int(components.stacks.size()))return;if(group<int(pointTargets.size()))pointTargets[group]={};for(int id:components.stacks[group])resetAttack(id);}
 NativeActorCachedPose::Matrix emitterApplied(int id)const{const auto& piece=components.pieces.at(id);const auto pose=emitterPose?emitterPose(id):std::make_pair(fixedPoint(physics.position(id)),modelEffectRotation(piece.pitch,(piece.yaw+piece.turn*256+piece.spinYaw+piece.localYaw)&4095,piece.roll,sine));auto applied=NativeActorCachedPose::identity();for(int row=0;row<3;row++){for(int axis=0;axis<3;axis++)applied[row*4+axis]=pose.second[row][axis];applied[row*4+3]=pose.first[row];}return applied;}
 ContactVector muzzle(int id,int type)const{if(type==11)return worldPoint(NativePreciseProjectileLaunch::localPosition(emitterApplied(id),{0,emitterNominalBounds(id)[3],0x13333}));const auto& p=components.pieces[id];const auto& mesh=meshes.parts.at(components.meshBindings.at(id));double minX=1e9,maxZ=-1e9;for(const auto& v:mesh.vertices){minX=std::min(minX,v.x);maxZ=std::max(maxZ,v.z);}const auto& t=data.types[type];const auto local=type==2?ContactVector{minX-t.bounds[0]/65536.0,0,0}:ContactVector{0,0,maxZ};const auto v=transformPartVector(local.x,local.y,local.z,p.pitch,(p.yaw+p.turn*256+p.spinYaw+p.localYaw)&4095,p.roll);return quant(physics.position(id)+ContactVector{v[0],v[1],v[2]});}
 //420160/4a63c0/4a6510: a component emitter uses weapon maximum range.
 // Start subtracts the cached minimumZ extent and one velocity step.
 static int flameType(int weapon){return weapon==4?4:weapon==19?14:-1;}
 Shot flameShot(int id,int target)const{if(id<0||id>=int(components.pieces.size())||!components.pieces[id].active||flameType(components.pieces[id].variant)<0||!hasTarget(target))throw std::runtime_error("Invalid original flame shooter/target");const int type=flameType(components.pieces[id].variant);const auto start=muzzle(id,type),delta=targetPosition(target)-start;const int distance=ContactPhysics::componentDistance(delta),limit=catalog.definitions[type].field0,speed=std::min(distance,limit);const auto unit=distance?quant(delta*(65536.0/distance)):ContactVector{};Shot s;s.active=true;s.payload=payload(id,type);s.velocity=quant(unit*(speed/65536.0));s.position=quant(start-unit*(data.types[type].bounds[4]/65536.0)-s.velocity);s.life=speed?(int((float(data.weapons[components.pieces[id].variant].maximum)/float(speed))*65536.0f)+0x18000)/65536:1;return s;}
 // Original420160 continues visual allocations even when4a12f0 refuses a
 // projectile. Normal scheduling still requires the recipe readiness gate.
 //488360 requires both a private projectile slot and a global actor slot.
 // Keep presentation effects in their separate912-entry pool.
 void collectShotOwners(){if(actors)for(auto& s:shots)if(!s.active&&actors->valid(s.actor))retireShot(s);}
 auto freeShot(){for(int n=0;n<256;n++){const int id=(shotCursor+n)%256;if(!shots[id].active)return shots.begin()+id;}return shots.end();}
 bool reserveShot(Shot& s){if(actors&&actors->valid(s.actor))return false;s.health={0,0,0,0,0,true};s.healthDeathPending=false;if(!actors){s.transform={};s.nativeBody={};shotCursor=int(&s-shots.data());return true;}ActorProvenance provenance;provenance.kind=ActorProvenance::Projectile; // Emitting body remains in payload; no invented serialized source.
  s.actor=actors->allocate(provenance,1);if(!actors->valid(s.actor))return false;s.transform={};s.nativeBody={};shotCursor=int(&s-shots.data());shotSlots[s.actor.slot]=shotCursor;return true;}
 //Loaded actors already occupy their serialized global UID; bind only the
 //projectile private slot here. No replacement global actor is allocated.
 bool reserveLoadedShot(Shot& shot,WorldActorLedger::Handle actor){if(!actors||!actors->valid(actor)||actors->slots[actor.slot].nativeClass!=1||actors->slots[actor.slot].provenance.kind!=ActorProvenance::Projectile||shot.active||actors->valid(shot.actor)||shotSlots[actor.slot]!=-1)return false;shot.health={0,0,0,0,0,true};shot.healthDeathPending=false;shot.actor=actor;shot.transform={};shot.nativeBody={};shotCursor=int(&shot-shots.data());shotSlots[actor.slot]=shotCursor;return true;}
 //The same mode2 pose is used by the basic pebble mesh and497ec0 remnant.
 NativeActorCachedPose::Matrix pebbleAppliedPose(const Shot& shot)const{if(shot.payload.type!=8||data.types[8].mesh<0||meshes.parts.at(data.types[8].mesh).model!=data.types[8].model)throw std::runtime_error("Missing actual basic pebble graphic pose");if(shot.nativeBody.known){if(!actors||!actors->valid(shot.actor)||shotForActor(shot.actor)<0||le32(shot.nativeBody.privateData.data())!=8||shot.nativeBody.graphicOwner.expired()||!shot.nativeBody.pose.known||shot.nativeBody.model!=data.types[8].model)throw std::runtime_error("Native pebble drawing lost actual pose model or owner");return shot.nativeBody.pose.world;}auto pose=NativeActorCachedPose::identity();const auto rotation=modelEffectRotation(shot.pitch,shot.yaw,shot.roll,sine);const auto point=fixedPoint(shot.position);for(int row=0;row<3;row++){for(int column=0;column<3;column++)pose[row*4+column]=rotation[row][column];pose[row*4+3]=point[row];}return pose;}
 void destroyShot(Shot& s,bool healthCleanup=false){if(!s.active||s.destroying||(s.healthDeathPending&&!healthCleanup))return;s.destroying=true;if(shotDeath)shotDeath(s);retireShot(s);}
 //48c390 scans dead global UIDs after root integration;48bd50 runs48e000
 //type-specific retirement effects before releasing the projectile pool slot.
 void flushHealthDeaths(){if(actors){for(int slot=0;slot<512;++slot){const auto actor=actors->handle(slot);const int id=shotForActor(actor);if(id<0)continue;auto& shot=shots[id];if(shot.nativeBody.known&&!shot.nativeBody.graphicOwner.expired()){actors->nativeCleanupResults[slot]=0;if(shot.nativeBody.flags&16u){if(deferNativeProjectileRetirement&&deferNativeProjectileRetirement(actor))continue;if(!nativeProjectileRetire||!nativeProjectileRetire(actor))throw std::runtime_error("Unresolved native projectile death uid="+std::to_string(slot));actors->nativeCleanupResults[slot]=1;}}else if(shot.healthDeathPending)destroyShot(shot,true);}}else for(auto& s:shots)if(s.active&&s.healthDeathPending)destroyShot(s,true);}
 void retireShot(Shot& s){if(s.nativeBody.known&&!s.nativeBody.graphicOwner.expired())throw std::runtime_error("Native projectile retirement requires shared owner cleanup");s.active=false;s.destroying=false;s.healthDeathPending=false;if(actors&&actors->valid(s.actor)){shotSlots[s.actor.slot]=-1;actors->release(s.actor);}s.actor={};s.emitter={};}
 int shotForActor(WorldActorLedger::Handle h)const{if(!actors||!actors->valid(h))return -1;const int id=shotSlots[h.slot];return id>=0&&shots[id].active&&shots[id].actor.generation==h.generation?id:-1;}
 //488360 ->485730 inherits stopped common1DC.4a1020/4a11f0/4a1300
 //and sprite-start4a11a0 preserve it; shot slots and actor generations own it.
 NativeActorTransformClock* nativeActorTransformClock(WorldActorLedger::Handle actor){const int id=shotForActor(actor);if(id<0||actors->slots[actor.slot].nativeClass!=1||actors->slots[actor.slot].provenance.kind!=ActorProvenance::Projectile||!NativePhysicalLinks::same(shots[id].actor,actor))return nullptr;return &shots[id].transform;}
 bool fireFlame(int id,int target){if(id<0||id>=int(components.pieces.size())||!components.pieces[id].active||components.pieces[id].kind!=2||flameType(components.pieces[id].variant)<0||!hasTarget(target))return false;if(nativeFlameFire)return nativeFlameFire(id,target);collectShotOwners();auto free=freeShot();const bool allocated=free!=shots.end()&&reserveShot(*free);if(allocated){auto prepared=flameShot(id,target);prepared.sprite=free->sprite;prepared.actor=free->actor;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};*free=prepared;++fired;}if(flameEffects)flameEffects(id);return allocated;}
 static int nativeProduct(int a,int b){return SourceWeaponAim::rounded(float(double(float(a))*double(float(b))/65536.0));}
 static int nativeRatio(int a,int b){return SourceWeaponAim::rounded(float(double(float(a))/double(float(b))*65536.0));}
 static std::array<int32_t,3> fixedPoint(ContactVector p){return {int32_t(std::llround(p.x*65536)),int32_t(std::llround(p.y*65536)),int32_t(std::llround(p.z*65536))};}
 static ContactVector worldPoint(const std::array<int32_t,3>& p){return {p[0]/65536.0,p[1]/65536.0,p[2]/65536.0};}
 void alignDirectedShot(Shot& shot)const{const auto v=fixedPoint(shot.velocity);const int angle=SourceWeaponAim::angle(meshes,v,{0,65536,0})&4095;int pitch=((angle*360+180)>>12)-90;if(pitch>180)pitch-=360;shot.pitch=((pitch*4096/360)&4095)-(pitch<0?1:0);const int squared=ModelEffect::add(nativeProduct(v[0],v[0]),nativeProduct(v[2],v[2]));const int horizontal=squared>0?int(std::sqrt(double(squared)))*256:0;int yaw;if(!horizontal)yaw=v[2]>0?0:v[0]>0?1024:v[2]<0?2048:3072;else{const int ratio=nativeRatio(v[0],horizontal),scaled=SourceWeaponAim::rounded(float(double(std::abs(int64_t(ratio)))*127));const int index=std::clamp(scaled/65536,0,127);yaw=meshes.atan[index];if(ratio<0)yaw=-yaw;if(v[2]<0)yaw=2048-yaw;}shot.yaw=yaw&4095;shot.roll=0;}
 //420350 and4a63c0/4a6510 retain four allocation-dependent draws for a
 // resolved actor target, with a one-draw forward fallback after target loss.
 Shot weapon20Shot(int id,int target){const auto& piece=components.pieces.at(id);if(!piece.active||piece.kind!=2||piece.variant!=20)throw std::runtime_error("Invalid weapon20 emitter");const auto bounds=emitterNominalBounds(id);const int jitter=physics.random()%0x3333-0x1999;const std::array<int32_t,3> local{{0,bounds[3]-0x2666,bounds[5]-data.types[15].bounds[4]+jitter}};NativeWeaponTargetReference::Point aim;const bool resolved=weaponTargetPoint(target,aim);if(resolved)for(auto& value:aim)value=NativeActorCachedPose::add(value,-65536+physics.random()*4);const auto plan=NativePreciseProjectileLaunch::prepare(emitterApplied(id),local,resolved?&aim:nullptr,data.types[15].bounds[4],catalog.definitions[15].field0,data.weapons[20].maximum,bounds[5]);Shot shot;shot.active=true;shot.payload=payload(id,15);shot.position=worldPoint(plan.position);shot.velocity=worldPoint(plan.velocity);shot.life=plan.life;alignDirectedShot(shot);return shot;}

 //4a1880(0) has no weapon emitter.4a6ad0 transforms local(0,1,0),
 //normalizes horizontal distance and uses gravity8192 regardless of descriptor200000.
 Shot ballisticShot(const std::pair<std::array<int32_t,3>,PartRotation>& pose,const std::array<int32_t,3>& target,const std::array<int32_t,3>& local,ProjectilePayload packet)const{Shot shot;shot.active=true;shot.ballistic=true;shot.payload=packet;NativeActorCachedPose::Matrix applied;for(int row=0;row<3;row++){for(int axis=0;axis<3;axis++)applied[row*4+axis]=pose.second[row][axis];applied[row*4+3]=pose.first[row];}NativeBallisticProjectileLaunch::Plan launch;if(!NativeBallisticProjectileLaunch::trajectory(applied,local,target,catalog.definitions[packet.type].field0,launch))throw std::runtime_error("Invalid original ballistic speed descriptor");shot.position=worldPoint(launch.position);shot.velocity=worldPoint(launch.velocity);shot.life=launch.life;return shot;}
 Shot sheepShot(const std::pair<std::array<int32_t,3>,PartRotation>& pose,const std::array<int32_t,3>& target)const{return ballisticShot(pose,target,{0,65536,0},ProjectilePayload::capture(53,-1,-1,nullptr));}
 bool fireSheep(const std::pair<std::array<int32_t,3>,PartRotation>& pose,const std::array<int32_t,3>& target){if(nativeSheepFire)return nativeSheepFire(pose,target);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=sheepShot(pose,target);prepared.actor=free->actor;prepared.sprite=free->sprite;*free=prepared;++fired;return true;}
 //421980/4a63c0 precision1 suppresses aim jitter. Constructor nominal
 //bounds differ from shortened collision bounds and from animated artwork.
 Shot preciseLinearShot(int id,int target,int weapon,int type,const std::array<int32_t,3>& local)const{NativeWeaponTargetReference::Point point;const bool resolved=weaponTargetPoint(target,point);const auto bounds=emitterNominalBounds(id);const auto plan=NativePreciseProjectileLaunch::prepare(emitterApplied(id),local,resolved?&point:nullptr,data.types[type].bounds[4],catalog.definitions[type].field0,data.weapons[weapon].maximum,bounds[5]);Shot shot;shot.active=true;shot.payload=payload(id,type);shot.position=worldPoint(plan.position);shot.velocity=worldPoint(plan.velocity);shot.life=plan.life;return shot;}

 std::array<int,6> emitterNominalBounds(int id)const{const auto& piece=components.pieces.at(id);return piece.hasShadowBounds?piece.shadowBounds:nominalShadowBounds(meshes.parts[components.meshBindings[id]]);}
 Shot lavaShot(int id,int target)const{const auto b=emitterNominalBounds(id);auto shot=preciseLinearShot(id,target,3,3,{0,b[3]-0xccc,b[5]+0xccc});shot.animation.start(lavaFlight);return shot;}
 Shot electricShot(int id,int target)const{const auto b=emitterNominalBounds(id);return preciseLinearShot(id,target,27,22,{0,0,b[5]});}
 Shot weapon18Shot(int id,int target)const{return preciseLinearShot(id,target,18,13,{0,emitterNominalBounds(id)[3]+0x1999,0x18000});}
 bool fireWeapon18(int id,int target){if(nativeCannonFire)return nativeCannonFire(id,target);if(heavyShake)heavyShake(id);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=weapon18Shot(id,target);prepared.actor=free->actor;prepared.sprite=free->sprite;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};*free=prepared;++fired;if(heavyMuzzle)heavyMuzzle(id);return true;}
 Shot weapon21Shot(int id,int target)const{const auto& piece=components.pieces.at(id);if(!piece.active||piece.kind!=2||piece.variant!=21)throw std::runtime_error("Invalid weapon21 emitter");const auto pose=emitterPose?emitterPose(id):std::make_pair(fixedPoint(physics.position(id)),modelEffectRotation(piece.pitch,(piece.yaw+piece.turn*256+piece.spinYaw+piece.localYaw)&4095,piece.roll,sine));std::array<int32_t,3> aim{};const bool resolved=weaponTargetPoint(target,aim);if(!resolved){aim=pose.first;for(int axis=0;axis<3;axis++)aim[axis]=ModelEffect::add(aim[axis],nativeProduct(pose.second[axis][2],data.weapons[21].maximum));}auto shot=ballisticShot(pose,aim,{0,emitterNominalBounds(id)[3]-0x1999,0},payload(id,16));alignDirectedShot(shot);return shot;}
 bool fireWeapon21(int id,int target){if(nativeBallisticFire)return nativeBallisticFire(id,target);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=weapon21Shot(id,target);prepared.actor=free->actor;prepared.sprite=free->sprite;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};*free=prepared;++fired;return true;}
 Shot weapon64Shot(int id,int target)const{const auto b=emitterNominalBounds(id);auto shot=preciseLinearShot(id,target,64,53,{0,b[3]-0x4ccc,b[5]-0x6666});auto point=fixedPoint(shot.position);const auto velocity=fixedPoint(shot.velocity);for(int axis=0;axis<3;axis++)point[axis]=ModelEffect::add(point[axis],velocity[axis]);shot.position=worldPoint(point);return shot;}
 bool fireWeapon64(int id,int target){if(nativeCannonFire)return nativeCannonFire(id,target);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=weapon64Shot(id,target);prepared.actor=free->actor;prepared.sprite=free->sprite;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};*free=prepared;++fired;return true;}
 bool fireElectric(int id,int target){if(nativeCannonFire)return nativeCannonFire(id,target);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=electricShot(id,target);prepared.actor=free->actor;prepared.sprite=free->sprite;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};*free=prepared;++fired;if(electricMuzzle)electricMuzzle(id);return true;}
 bool fireLava(int id,int target){if(nativeCannonFire)return nativeCannonFire(id,target);if(id<0||id>=int(components.pieces.size())||!components.pieces[id].active||components.pieces[id].kind!=2||components.pieces[id].variant!=3)return false;if(lavaMuzzle)lavaMuzzle(id);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=lavaShot(id,target);prepared.actor=free->actor;prepared.sprite=free->sprite;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};prepared.nativeBody=NativeProjectileConstruction::body(data.types[3],NativeProjectileConstruction::Graphic,data.types[3].bounds);prepared.nativeBody.known=false;prepared.nativeBody.privateData=NativeProjectileConstruction::privateRecord(3,prepared.payload.factor,prepared.emitter.slot>=0?uint16_t(prepared.emitter.slot):uint16_t(65535));*free=prepared;++fired;return true;}
 //420060 ->4a63c0 precision1 ->4a6510, shared with the recovered
 //native constructor path. The normal host already owns pose/catalogue
 //inputs; it does not need the complete native frame to use this arithmetic.
 Shot weapon16Shot(int id,int target)const{
  const auto& piece=components.pieces.at(id);if(!piece.active||piece.kind!=2||piece.variant!=16)throw std::runtime_error("Invalid weapon16 emitter");
  const auto applied=emitterApplied(id);
  const auto bounds=emitterNominalBounds(id);std::array<int32_t,3> point{};const bool resolved=weaponTargetPoint(target,point);
  const auto plan=NativePreciseProjectileLaunch::prepare(applied,{0,bounds[3],0x13333},resolved?&point:nullptr,data.types[11].bounds[4],catalog.definitions[11].field0,data.weapons[16].maximum,bounds[5]);
  Shot shot;shot.active=true;shot.payload=payload(id,11);shot.position=worldPoint(plan.position);shot.velocity=worldPoint(plan.velocity);shot.life=plan.life;return shot;
 }
 bool fireWeapon16(int id,int target){if(nativeCannonFire)return nativeCannonFire(id,target);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=weapon16Shot(id,target);prepared.actor=free->actor;prepared.sprite=free->sprite;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};*free=prepared;++fired;if(directEffects)directEffects(id);return true;}
 bool fireWeapon20(int id,int target){if(nativeCannonFire)return nativeCannonFire(id,target);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;auto prepared=weapon20Shot(id,target);prepared.sprite=free->sprite;prepared.actor=free->actor;prepared.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};*free=prepared;++fired;if(rapidTrail)rapidTrail(*free);return true;}
 bool emit(int id,int target){const int weapon=components.pieces[id].variant;if(weapon==8&&nativePebbleFire)return nativePebbleFire(id,target);if(weapon==2&&nativeBallisticFire)return nativeBallisticFire(id,target);if((weapon==41||weapon==50||weapon==51||weapon==52||weapon==54||weapon==55||weapon==59)&&!weaponReady(weapon))return false;if(weapon==32||weapon==48||weapon==34||weapon==37||weapon==39||weapon==65||weapon==66||weapon==67||weapon==41||weapon==50||weapon==51||weapon==52||weapon==54||weapon==55||weapon==59)return nativeCannonFire&&nativeCannonFire(id,target);if(weapon==68)return nativeStickyFire&&nativeStickyFire(id,target);if(weapon==7)return nativeGuidedFire&&nativeGuidedFire(id,target);if(weapon==1||weapon==9||weapon==22||weapon==36||weapon==38||weapon==69||weapon==70)return nativeBallisticFire&&nativeBallisticFire(id,target);const auto recipe=SourceWeaponRecipe::lookup(weapon);if(!recipe.ready)return false;const int type=recipe.projectile;if(type==4||type==14)return fireFlame(id,target);if(type==11)return fireWeapon16(id,target);if(type==15)return fireWeapon20(id,target);if(type==3)return fireLava(id,target);if(type==22)return fireElectric(id,target);if(type==53)return fireWeapon64(id,target);if(type==16)return fireWeapon21(id,target);if(type==13)return fireWeapon18(id,target);collectShotOwners();auto free=freeShot();if(free==shots.end()||!reserveShot(*free))return false;const auto start=muzzle(id,type);NativeWeaponTargetReference::Point aim;const bool resolved=weaponTargetPoint(target,aim);if(!resolved)aim=NativePreciseProjectileLaunch::localPosition(emitterApplied(id),{0,0,data.weapons[weapon].maximum});auto point=worldPoint(aim);/*421cd0 ->4a63c0 precision0: allocation precedes the three resolved-target aim draws.*/if(type==8&&resolved){auto aim=fixedPoint(point);for(auto& axis:aim)axis=NativeActorCachedPose::add(axis,-65536+int32_t(NativeWeaponTailRandom::draw(physics.randomState)&0x7fffu)*4);point=worldPoint(aim);}const auto delta=point-start;auto s=*free;s.active=true;s.ballistic=false;s.payload=payload(id,type);s.emitter=emitterIdentity?emitterIdentity(id):WorldActorLedger::Handle{};s.pitch=s.yaw=s.roll=0;const int speedLimit=catalog.definitions[type].field0;
  if(type==2){const auto bounds=emitterNominalBounds(id);const NativeBallisticProjectileLaunch::Vec local{NativeActorCachedPose::add(bounds[0],-data.types[type].bounds[0]),0,0};NativeBallisticProjectileLaunch::Plan plan;if(!NativeBallisticProjectileLaunch::prepare(emitterApplied(id),&local,resolved?&aim:nullptr,true,data.weapons[weapon].maximum,bounds[5],speedLimit,physics.randomState,plan))throw std::runtime_error("Original boulder launch unavailable");s.position=worldPoint(plan.position);s.velocity=worldPoint(plan.velocity);s.life=plan.life;}

  else{const int distance=ContactPhysics::componentDistance(delta),speed=std::min(distance,speedLimit);const double d=distance/65536.0,v=speed/65536.0;const auto unit=distance?quant(delta*(1/d)):ContactVector{};s.velocity=distance?quant(delta*(v/d)):ContactVector{};s.position=quant(start-unit*(data.types[type].bounds[4]/65536.0)-s.velocity);s.life=speed?(int((float(data.weapons[weapon].maximum)/float(speed))*65536.0f)+0x18000)/65536:1;}
  *free=s;++fired;return true;
 }
 ContactBox box(const Shot& s)const{const auto directed=s.payload.type==15?modelEffectRotation(s.pitch,s.yaw,0,sine,0):PartRotation{};const auto& b=data.types[s.payload.type].bounds;ContactVector lo{1e9,1e9,1e9},hi{-1e9,-1e9,-1e9};for(int mask=0;mask<8;mask++){const double x=b[(mask&1)?1:0]/65536.0,y=b[(mask&2)?3:2]/65536.0,z=b[(mask&4)?5:4]/65536.0;auto p=transformPartVector(x,y,z,s.pitch,s.yaw,s.roll);if(s.payload.type==15)for(int row=0;row<3;row++)p[row]=(directed[row][0]*x+directed[row][1]*y+directed[row][2]*z)/65536.0;lo.x=std::min(lo.x,p[0]);lo.y=std::min(lo.y,p[1]);lo.z=std::min(lo.z,p[2]);hi.x=std::max(hi.x,p[0]);hi.y=std::max(hi.y,p[1]);hi.z=std::max(hi.z,p[2]);}return {s.position+(lo+hi)*.5,(hi-lo)*.5,{1,0,0},{0,0,1}};}
 //49c670 ->49e2c0/49e410: grid scenery observes the post-movement actor,
 //scans its cached X/Z bounds in cell order, and uses483270 maxabs radius.
 //Keep this discrete native query separate from portable body/terrain sweeps.
 ContactSweep gridContact(const Shot& s)const{
  ContactSweep result;auto moved=s;moved.position=quant(s.position+s.velocity);const auto body=box(moved);const auto offset=body.center-moved.position;
  const double ex=std::abs(body.axisX.x)*body.half.x+std::abs(body.axisZ.x)*body.half.z,ez=std::abs(body.axisX.z)*body.half.x+std::abs(body.axisZ.z)*body.half.z;
  const double radius=std::max({std::abs(offset.x-ex),std::abs(offset.x+ex),std::abs(offset.y-body.half.y),std::abs(offset.y+body.half.y),std::abs(offset.z-ez),std::abs(offset.z+ez)})+.5;
  const int minX=std::max(0,int(body.center.x-ex)),maxX=std::min(physics.world.dimension-1,int(body.center.x+ex)),minZ=std::max(0,int(body.center.z-ez)),maxZ=std::min(physics.world.dimension-1,int(body.center.z+ez));
  const ContactObstacle* first=nullptr;int firstCell=INT32_MAX;
  for(size_t i=0;i<physics.world.obstacles.size();i++){const auto& o=physics.world.obstacles[i];if(o.kind!=4||!physics.obstacleAlive[i])continue;const double x=o.position[0]/65536.0,z=o.position[2]/65536.0;const int cellX=int(x),cellZ=int(z);if(cellX<minX||cellX>maxX||cellZ<minZ||cellZ>maxZ)continue;
   const double dx=moved.position.x-x,dz=moved.position.z-z;if(dx*dx+dz*dz>=radius*radius||body.center.y-body.half.y>=(o.position[1]+o.bounds[3])/65536.0)continue;const int cell=cellX*physics.world.dimension+cellZ;if(cell<firstCell){first=&o;firstCell=cell;}}
  if(first){result.hit=true;result.fraction=1;result.obstacle=first;result.targetMass=first->mass;}return result;
 }
 void beginStep(){collectShotOwners();stepWeaponModels();for(auto& shot:shots)if(shot.active&&!shot.nativeBody.known&&shot.payload.type==3)shot.animation.step(lavaFlight);attacks.resize(components.pieces.size());}
 void stepWeapon(int id){if(id<0||id>=int(attacks.size()))return;auto& a=attacks[id];if(!a.clock.nativeOwner.expired()){if(nativeWeaponClassStep&&!nativeWeaponClassStep(id))throw std::runtime_error("Native weapon class lost its normal actor update");return;}auto& gun=components.pieces[id];if(gun.kind!=2||!weaponReady(gun.variant)||!gun.active)return;const auto& w=data.weapons[gun.variant];int target=a.target;const bool active=targetable(target)&&(a.actor?actorEligible&&actorEligible(gun.group):eligible&&eligible(gun.group));if(!active){a.target=a.wrapper=-1;target=-1;resetWeaponModel(int(id));}
   bool ready=false;if(active){const auto delta=targetPosition(target)-physics.position(int(id));const int distance=SourceWeaponAim::range(delta);const int desired=int(std::lround(std::atan2(delta.x,delta.z)*2048/3.14159265358979323846))&4095,facing=(gun.yaw+gun.turn*256+gun.spinYaw+gun.localYaw)&4095,error=((desired-facing+6144)&4095)-2048;ready=distance>0&&distance>=w.minimum&&distance<=w.maximum&&std::abs(degrees(error))<=std::abs(degrees(w.tolerance))&&SourceWeaponAim::elevation(meshes,delta,modelEffectRotation(gun.pitch,facing,gun.roll,sine)[1][2],w.elevation);const int move=std::abs(degrees(error))<=std::abs(degrees(w.turn))?error:std::clamp(error,-w.turn,w.turn);gun.localYaw=(gun.localYaw+move)&4095;}
   a.clock.rate=gun.performance;const auto events=a.clock.step(w,ready,active);if(events.started&&(w.flags()&0x20)&&nativeWeaponTransform)nativeWeaponTransform(int(id),w.raw[18]);if(events.started&&nativeWeaponAuxiliaryReset)nativeWeaponAuxiliaryReset(int(id));if(events.started&&(w.flags()&2))startWeaponModel(int(id),int(w.raw[14])|(int(w.raw[15])<<8));const auto point=physics.position(int(id));if(events.cycleSound)worldSound(physics.sound,w.raw[23],w.raw[22],point.x,point.y,point.z);for(int shot=0;shot<events.shots;shot++){if((w.flags()&0x40)&&nativeWeaponTransform)nativeWeaponTransform(int(id),w.raw[19]);if(w.flags()&4)startWeaponModel(int(id),int(w.raw[16])|(int(w.raw[17])<<8));if(!(w.flags()&1))worldSound(physics.sound,w.raw[23],w.raw[22],point.x,point.y,point.z);if(active)emit(int(id),target);}
 }
 void stepShot(Shot& s){if(s.nativeBody.known)throw std::runtime_error("Native projectile requires its physical root backend");if(!s.active)return;if(s.payload.type==2&&catapultTrail)catapultTrail(s);if(s.payload.type==3&&lavaTrail)lavaTrail(s);if(!s.life){destroyShot(s);++expired;return;}--s.life;if(s.payload.type==53&&sheepTrail)sheepTrail(s);if(s.payload.type==16){alignDirectedShot(s);if(ballisticTrail)ballisticTrail(s);}if(s.payload.type==2||s.ballistic)s.velocity.y=quant(s.velocity.y-.125);const int emitter=s.payload.emitterPiece,group=emitter>=0&&emitter<int(components.pieces.size())&&components.pieces[emitter].active?components.pieces[emitter].group:-1;const int owner=collisionOwner?collisionOwner(s):4;const ContactPhysics::SweepAdmission admit=[&](int piece,const ContactObstacle* obstacle){return (!obstacle||obstacle->kind!=4)&&(!collisionCandidate||collisionCandidate(owner,piece,obstacle));};ContactSweep hit;for(size_t retry=0;retry<=physics.world.obstacles.size();retry++){hit=physics.worldSweep(box(s),s.velocity,group,true,true,false,admit);if(!physics.activateContact(hit))break;}if(!hit.hit)hit=gridContact(s);
   if(hit.hit){s.position=quant(s.position+s.velocity*hit.fraction);const bool nativeCannonTerrain=s.payload.type==11&&cannonTerrain&&hit.group<0&&hit.piece<0&&!hit.obstacle&&!hit.mapBoundary;if(nativeCannonTerrain)cannonTerrain(s);if(s.payload.type==22&&electricContact&&(hit.piece>=0||hit.obstacle))electricContact(s,hit.piece);if(hit.piece>=0){if(s.payload.type==2){auto& velocity=physics.states[components.pieces[hit.piece].group].velocity;velocity.y+=s.velocity.y;physics.launch(hit.piece,velocity);}if(impact&&impact(s.payload,hit.piece))++hits;if((s.payload.type==4||s.payload.type==14)&&flameContact)flameContact(s);}if(hit.piece<0&&hit.obstacle){const bool grid=gridImpact&&gridImpact(s,*hit.obstacle);if(grid||(sceneImpact&&sceneImpact(s.payload,*hit.obstacle)))++hits;if(!grid&&(s.payload.type==4||s.payload.type==14)&&flameContact)flameContact(s);}if(s.payload.type==8&&pebbleObjectContact&&(hit.piece>=0||(hit.obstacle&&hit.obstacle->kind!=4)))pebbleObjectContact(s);if(s.payload.type==15){destroyShot(s);if(rapidImpact)rapidImpact(s);}else{if(!nativeCannonTerrain&&s.payload.type!=4&&s.payload.type!=14&&s.payload.type!=53&&s.payload.type!=3&&s.payload.type!=22&&s.payload.type!=16&&s.payload.type!=13)worldSound(physics.sound,4,0x24,s.position.x,s.position.y,s.position.z);destroyShot(s);}}
   else{s.position=quant(s.position+s.velocity);if(s.payload.type==15||s.payload.type==53||s.payload.type==3||s.payload.type==22||s.payload.type==16||s.payload.type==13)return;const auto& t=data.types[s.payload.type];const int radius=std::max({std::abs(t.bounds[0]),std::abs(t.bounds[1]),std::abs(t.bounds[4]),std::abs(t.bounds[5])});const auto a=updatePartAngular(meshes,s.pitch,s.yaw,s.roll,int(s.velocity.x*65536),int(s.velocity.z*65536),radius);s.pitch=a.pitch;s.yaw=a.yaw;s.roll=a.roll;}
 }
 void finishStep(){physics.finishPhysicalStep();}
 void step(){beginStep();for(int id=0;id<int(attacks.size());id++)stepWeapon(id);for(auto& shot:shots)stepShot(shot);finishStep();flushHealthDeaths();}
 //One presentation owner for each admitted native graphic; never draw stale portable coordinates too.
 bool nativeSharedProjectileGraphic(int type)const{return data.types.at(type).mesh<0||type==1||type==2||type==3||type==9||type==13||type==15||type==16||type==17||type==25||type==27||type==28||type==29||type==30||type==31;}
 std::vector<std::pair<double,SceneryInstance>> instances(Scenery& scene){std::vector<std::pair<double,SceneryInstance>> out;for(auto& s:shots)if(s.active&&data.types[s.payload.type].mesh>=0&&(!s.nativeBody.known||(s.nativeBody.model>=0&&!nativeSharedProjectileGraphic(s.payload.type)))){PartMeshImage im;auto point=s.position;if(s.nativeBody.known&&s.payload.type==11){if(!actors||!actors->valid(s.actor)||shotForActor(s.actor)<0||le32(s.nativeBody.privateData.data())!=11||s.nativeBody.graphicOwner.expired()||!s.nativeBody.pose.known||s.nativeBody.model!=data.types[11].model)throw std::runtime_error("Native cannon drawing lost actual pose model or owner");point={s.nativeBody.pose.world[3]/65536.0,s.nativeBody.pose.world[7]/65536.0,s.nativeBody.pose.world[11]/65536.0};}if(s.nativeBody.known&&s.payload.type==7){if(!actors||!actors->valid(s.actor)||shotForActor(s.actor)<0||le32(s.nativeBody.privateData.data())!=uint32_t(s.payload.type)||s.nativeBody.graphicOwner.expired()||!s.nativeBody.pose.known||s.nativeBody.model!=data.types[s.payload.type].model||meshes.parts.at(data.types[s.payload.type].mesh).model!=s.nativeBody.model)throw std::runtime_error("Native mesh projectile drawing lost its actual pose model or graphic owner");PartRotation matrix{};for(int row=0;row<3;row++)for(int column=0;column<3;column++)matrix[row][column]=s.nativeBody.pose.world[row*4+column];point={s.nativeBody.pose.world[3]/65536.0,s.nativeBody.pose.world[7]/65536.0,s.nativeBody.pose.world[11]/65536.0};im=rasterPartMesh(meshes,data.types[s.payload.type].mesh,0,0,0,{1,1,1},false,256,&matrix);}else if(s.payload.type==3){im.sprite=lavaFrames.at(std::clamp(s.animation.frame,0,4));im.x=-im.sprite.width/2;im.y=-im.sprite.height/2;}else if(s.payload.type==11||s.payload.type==13){im.sprite=s.payload.type==13?largeCannonProjectileSprite:cannonProjectileSprite;im.x=-im.sprite.width/2;im.y=-im.sprite.height/2;}else if(s.payload.type==15){const auto matrix=modelEffectRotation(s.pitch,s.yaw,0,sine,0);im=rasterPartMesh(meshes,data.types[s.payload.type].mesh,0,0,0,{1,1,1},false,512,&matrix);}else if(s.payload.type==8){const auto applied=pebbleAppliedPose(s);point={applied[3]/65536.0,applied[7]/65536.0,applied[11]/65536.0};PartRotation matrix{};for(int row=0;row<3;row++)for(int column=0;column<3;column++)matrix[row][column]=applied[row*4+column];im=rasterPartMesh(meshes,data.types[8].mesh,0,0,0,{1,1,1},false,256,&matrix);}else im=rasterPartMesh(meshes,data.types[s.payload.type].mesh,s.pitch,s.yaw,s.roll);scene.sprites[s.sprite]=im.sprite;components.artwork.sprites[s.sprite]=im.sprite;s.drawnPose={im.x+int(std::floor((point.x-point.z)*24+(components.dimension-1)*24+48)),im.y+int(std::floor((point.x+point.z)*12+234-point.y*(6*7.9289566e-05*65536))),s.sprite};s.drawnPoseKnown=true;out.push_back({(point.x+point.z)*156+point.y*128,s.drawnPose});}return out;}
};
