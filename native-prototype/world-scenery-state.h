#pragma once
//4b60b0 grid scenery has its own512-slot pool, outside the global actor pool.
//4b6410 initializes material class6; model OBJHITS/OBJARM are unrelated.
struct GridScenery {
 int original=0,x=0,z=0,type=0,model=0,sprite=0;uint32_t flags=1;int16_t health=1024;uint8_t material=6;
 bool active()const{return (flags&1)!=0;}
 static bool destructible(int type){switch(type){case 82:case 83:case 84:case 85:case 86:case 87:case 90:case 91:case 92:case 93:case 94:case 95:case 99:case 100:case 101:case 102:case 104:case 105:case 106:case 107:case 108:case 109:case 117:case 118:case 119:case 120:case 121:case 122:return false;default:return true;}}
 struct Hit {bool accepted=false,dead=false;int amount=0,channel=0;};
 Hit hit(const DamagePacket& packet){Hit result;if(!active()||(flags&0x10u))return result;int sum=0,best=0;for(int c=0;c<7;c++){const float scaled=float(int(packet[c])*65536)*float(HealthFactors[material][c])*float(1.0/65536);if(!std::isfinite(scaled)||double(scaled)<INT32_MIN||double(scaled)>=2147483648.0)throw std::runtime_error("Unsupported native scenery damage overflow");const int64_t rounded=int64_t(std::nearbyint(scaled))+0x8000;const int amount=int(rounded<0?-((-rounded)>>16):(rounded>>16));sum+=amount;if(healthShort(best)<healthShort(amount)){best=amount;result.channel=c;}}
  result.amount=healthShort(sum);if(!result.amount)return result;result.accepted=true;flags|=0x20u;health=healthShort(int(health)-result.amount);if(health<1){flags|=2u;result.dead=true;}return result;
 }
 bool flush(){if(!active()||!(flags&2u))return false;flags&=~1u;return true;}
};
std::vector<GridScenery> decodeGridScenery(const std::vector<uint8_t>& b,int level,int dimension,int sprites){
 if(b.size()<24||std::memcmp(b.data(),"TNSS",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=uint32_t(level)||le32(b.data()+12)!=uint32_t(dimension)||le32(b.data()+16)>512||le32(b.data()+20)!=b.size()||b.size()!=24+size_t(le32(b.data()+16))*24)throw std::runtime_error("Invalid original scenery state companion");std::vector<GridScenery> out;std::vector<bool> seen(le32(b.data()+16));
 for(size_t at=24;at<b.size();at+=24){GridScenery s;s.original=int(le32(b.data()+at));s.x=int(le32(b.data()+at+4));s.z=int(le32(b.data()+at+8));s.type=int(le32(b.data()+at+12));s.model=int(le32(b.data()+at+16));s.sprite=int(le32(b.data()+at+20));if(s.original<0||s.original>=int(seen.size())||seen[s.original]||s.x<0||s.z<0||s.x>=dimension-1||s.z>=dimension-1||s.type<0||s.type>=123||s.model<0||s.model>=982||s.sprite<0||s.sprite>=sprites)throw std::runtime_error("Invalid original scenery state binding");for(const auto& old:out)if(old.x==s.x&&old.z==s.z)throw std::runtime_error("Duplicate original scenery grid cell");seen[s.original]=true;if(!GridScenery::destructible(s.type))s.flags|=0x10u;out.push_back(s);}return out;
}
void gridSceneryPolicyTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};GridScenery s;DamagePacket packet{};packet[0]=1024;check(!s.hit(packet).accepted&&s.health==1024&&s.flags==1,"Original default scenery class6 ignores ordinary channel0");packet={};packet[6]=1023;const auto first=s.hit(packet);check(first.accepted&&!first.dead&&first.amount==1023&&first.channel==6&&s.health==1&&(s.flags&0x20u),"Seven-channel scenery arithmetic and original hit flag retain exact health1");packet[6]=1;check(s.hit(packet).dead&&s.health==0&&(s.flags&3u)==3u,"Scenery dies at health0 while remaining allocated until cleanup");check(s.flush()&&!s.active()&&!s.flush()&&!s.hit(packet).accepted,"Deferred scenery cleanup removes active state exactly once");s={};packet[6]=-100;check(s.hit(packet).accepted&&s.health==1123,"Signed original scenery payload preserves negative nonzero health arithmetic");
 int protectedCount=0;for(int type=0;type<123;type++){GridScenery row;row.type=type;if(!GridScenery::destructible(type)){row.flags|=0x10u;++protectedCount;}packet={};packet[6]=2048;const auto hit=row.hit(packet);check(hit.dead==GridScenery::destructible(type),"Recovered123-type scenery damage admission remains independent of model health");}check(protectedCount==28,"Native scenery constructor has28 protected scenery types");
 std::cout<<checks<<" original grid scenery damage, admission and deferred-state checks passed\n";
}
