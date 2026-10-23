#pragma once
// Original5:0 records. Keep uninterpreted words and trailing bytes intact.
struct ProjectileDefinition {std::array<uint8_t,24> raw{};int32_t field0=0,area=0;DamagePacket damage{};};
struct ProjectileCatalog {std::array<ProjectileDefinition,61> definitions;};
//491510 ->4986c0 ->498880. This is the submerged explosion path, not a
// generic projectile contact effect. The original adds shorts then narrows.
int liquidExplosionDisturbance(const ProjectileCatalog& catalog,int type,bool immersed){
 if(type<0||type>=61||!immersed)return 0;const auto& d=catalog.definitions[type];
 return d.area&&healthShort(int(d.damage[0])+int(d.damage[3]))?3:0;
}
ProjectileCatalog decodeProjectiles(const std::vector<uint8_t>& b){
 if(b.size()!=1480||std::memcmp(b.data(),"TNPJ",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=61||le32(b.data()+12)!=24)throw std::runtime_error("Invalid original projectile catalog");ProjectileCatalog out;
 for(size_t i=0;i<out.definitions.size();i++){auto& d=out.definitions[i];const auto p=b.data()+16+i*24;std::copy_n(p,24,d.raw.begin());d.field0=int32_t(le32(p));d.area=int32_t(le32(p+4));for(int channel=0;channel<7;channel++)d.damage[channel]=healthShort(uint16_t(p[8+channel*2])|(uint16_t(p[9+channel*2])<<8));}return out;
}
ProjectileCatalog loadProjectiles(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-projectiles.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original projectile data; run prepare-projectiles.cjs");return decodeProjectiles(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
// 488360 stores emitter identity and the current wrapper factor at allocation.
// This payload is independent of flight, visuals and collision retirement.
struct ProjectilePayload {
 int type=0,emitterPiece=-1,emitterSource=-1,factor=65536;
 static ProjectilePayload capture(int type,int piece,int source,const TankStatus* parent){if(type<0||type>=61||piece< -1||source< -1||(piece<0)!=(source<0))throw std::runtime_error("Invalid projectile source/type");return {type,piece,source,piece>=0&&parent?parent->projectileFactor():65536};}
 // 4975f0: direct hits skip area types unless called by the area pass.
 // All seven channels use the allocation snapshot and staged float arithmetic.
 bool packet(const ProjectileCatalog& catalog,DamagePacket& out,bool areaPass=false)const{
  if(type<0||type>=61)throw std::runtime_error("Invalid projectile type");const auto& d=catalog.definitions[type];if(!areaPass&&d.area)return false;DamagePacket next{};
  for(size_t i=0;i<next.size();i++){const float scaled=float(float(int(d.damage[i])*65536)*float(factor))*float(1.0/65536);if(!std::isfinite(scaled)||double(scaled)<INT32_MIN||double(scaled)>=2147483648.0)throw std::runtime_error("Unsupported original projectile packet conversion");next[i]=healthShort(int(scaled)/65536);}out=next;return true;
 }
};
void projectilePayloadTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const auto catalog=loadProjectiles();check(catalog.definitions[2].damage==DamagePacket{400,0,0,0,0,0,0}&&catalog.definitions[8].damage[0]==150,"Actual source weapon projectile types retain distinct original damage");check(catalog.definitions[4].damage==DamagePacket{0,0,20,0,0,0,100},"Flame retains seven-channel ignition/direct data without altering accepted Training");TankStatus status;status.setRank(1);auto shot=ProjectilePayload::capture(8,3,17,&status);DamagePacket packet{};check(shot.factor==68812&&shot.emitterPiece==3&&shot.emitterSource==17&&shot.packet(catalog,packet)&&packet[0]==157,"Allocation captures source identity and original rank rounding");status.setRank(5);status.flags=4;check(shot.packet(catalog,packet)&&packet[0]==157,"Existing shot does not follow later rank/status mutation");const auto boosted=ProjectilePayload::capture(8,3,17,&status);check(boosted.factor==255588&&boosted.packet(catalog,packet)&&packet[0]==584,"New shot combines capped-rank coefficient and nonzero status");status={};check(ProjectilePayload::capture(8,-1,-1,&status).factor==65536&&ProjectilePayload::capture(8,3,17,nullptr).factor==65536,"Missing emitter or wrapper defaults to original unit factor");
 for(int type=0;type<61;type++){const auto& d=catalog.definitions[type];const bool expected=d.area&&int16_t(uint16_t(int(d.damage[0])+int(d.damage[3])))!=0;check(liquidExplosionDisturbance(catalog,type,true)==(expected?3:0),"Original projectile table admits only submerged qualifying area explosions");check(!liquidExplosionDisturbance(catalog,type,false),"Dry explosions do not disturb liquid pools");}for(int type:{2,8,11,14,27,39,54,-1,61})check(!liquidExplosionDisturbance(catalog,type,true),"Represented direct shots, zero-channel area weapons and invalid IDs cannot invent an explosion splash");auto wrapped=catalog;wrapped.definitions[7].damage[0]=-32768;wrapped.definitions[7].damage[3]=-32768;check(!liquidExplosionDisturbance(wrapped,7,true),"Original signed-short explosion channel sum can wrap to zero");wrapped.definitions[7].damage[3]=-32767;check(liquidExplosionDisturbance(wrapped,7,true)==3,"Nonzero wrapped short retains native disturbance amount3");
 auto mixed=catalog;mixed.definitions[8].damage={1,-1,3,-3,9,-9,0};shot.factor=98304;check(shot.packet(mixed,packet)&&packet==DamagePacket{1,-1,4,-4,13,-13,0},"Positive and negative projectile channels truncate toward zero");mixed.definitions[8].area=65536;packet.fill(29);check(!shot.packet(mixed,packet)&&packet==DamagePacket{29,29,29,29,29,29,29},"Direct area-type skip cannot mutate a prior packet");check(shot.packet(mixed,packet,true)&&packet==DamagePacket{1,-1,4,-4,13,-13,0},"Explicit area damage pass uses the same stored factor and channels");
 mixed.definitions[8].damage.fill(32767);shot.factor=255588;packet.fill(29);bool rejected=false;try{shot.packet(mixed,packet,true);}catch(const std::exception&){rejected=true;}check(rejected&&packet==DamagePacket{29,29,29,29,29,29,29},"Unsupported conversion overflow refuses the whole packet before target mutation");
 for(int type:{-1,61}){bool refused=false;try{ProjectilePayload::capture(type,0,0,nullptr);}catch(const std::exception&){refused=true;}check(refused,"Unknown projectile type cannot index source tables");}
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-projectiles.bin",std::ios::binary);const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});for(int mode=0;mode<4;mode++){auto bad=bytes;if(mode==0)bad.pop_back();if(mode==1)bad[4]=2;if(mode==2)bad[8]=60;if(mode==3)bad[12]=20;bool refused=false;try{decodeProjectiles(bad);}catch(const std::exception&){refused=true;}check(refused,"Mixed/truncated original projectile catalogs are rejected");}std::cout<<checks<<" shared original projectile payload and damage-packet checks passed\n";
}
