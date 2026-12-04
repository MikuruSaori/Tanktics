#pragma once
#include "world-sheep-navigation.h"
// Recovered factory queue/clock; output creation and sheep parenting are adapters.
using FactoryOrder=std::array<uint8_t,4>;
//480560/4805b0/480600, in FactoryHealth intake/satellite/base order.
std::array<int,3> nativeFactoryChildModels(int era){
 if(era<0||era>3)throw std::runtime_error("Unsupported original factory model era");
 static constexpr int models[4][3]={{61,63,62},{214,216,215},{338,340,339},{476,478,477}};
 return {models[era][0],models[era][1],models[era][2]};
}
// 43cc30 keeps three independent child health words. The wrapper initially
// copies the intake;40d5d0 recomputes its minimum after repairing all children.
struct FactoryHealth : CompoundHealth {
 enum Child {Intake,Satellite,Base};
 // Original x87 subtracts double(-1536), truncates, stores a signed short,
 // then compares against1024 and substitutes6144. Preserve that unusual
 // threshold and short wrap instead of inventing a percentage/clamp rule.
 bool repair(){if(!known())return false;for(auto& h:children){h.value=healthShort(h.value+1536);if(h.value>1024)h.value=6144;}wrapper=std::min({children[0].value,children[1].value,children[2].value});return true;}
};
// 422900/422950 initialize both source sheep variants with private28=32767.
// This state is separate from the serialized sheep mode and tank-part state.
//43bd70/491a30: carried-object zone pulse is separate from hover/selection markers.
struct FactoryZoneHighlight {
 std::array<uint8_t,2> remaining{};std::array<int,2> shade{};
 static int extent(const std::array<int,6>& bounds){int value=0;for(int n:bounds)value=std::max(value,int(std::abs(int64_t(n))));return value;}
 static int zone(ContactVector delta,int held,int intake,int base){auto square=[](double n){const float fixed=float(n*65536.0);return int64_t(std::nearbyint(float(fixed*fixed)*1.5258789e-5f));};const int64_t distance=square(delta.x)+square(delta.z);if(distance<square((int64_t(intake)+held)/65536.0))return 0;if(distance<square((int64_t(base)-held)/65536.0))return 1;return -1;}
 void step(int zone,int phase,const std::array<int,5120>& sine){const int pulse=std::abs(int(std::nearbyint(float(sine[phase&4095])*6.0f))/65536);for(int i=0;i<2;i++)if(remaining[i]){shade[i]=pulse;if(remaining[i]!=128&&!--remaining[i])shade[i]=0;}if(zone>=0&&zone<2)remaining[zone]=2;}
 //16:0 row24 is RGB identity for the raw-texture source raster; bank6 damage uses a different origin.
 int row(int child)const{return remaining[child]?1+std::clamp(24+shade[child],0,31):0;}
};
//4af350 reads applied world X/Z (+146/+166), stored radius18a and localY bounds.
//The x delta stays x87 extended until its call spill; z and radius spill first.
struct NativeFactorySurfaceHeight {
 static int32_t sample(int32_t x,int32_t z,const std::array<int32_t,3>& point,int32_t radius,int32_t minimum,int32_t maximum){const int32_t dx=int32_t(uint32_t(x)-uint32_t(point[0])),dz=int32_t(uint32_t(z)-uint32_t(point[2]));const float fz=float(dz),fr=float(radius);const int32_t sx=nativeFloatCallInteger(static_cast<long double>(dx)*dx/65536.0L),sz=nativeFloatCallInteger(static_cast<long double>(fz)*fz/65536.0L),sr=nativeFloatCallInteger(static_cast<long double>(fr)*fr/65536.0L);return int32_t(uint32_t(sx)+uint32_t(sz))<=sr?int32_t(uint32_t(maximum)-uint32_t(minimum)):0;}
};
//43c900: separate tile-byte5 factory regions, not byte4 fine occupancy.
struct NativeFactoryRegionStamp {
 struct Plan {std::array<uint32_t,4> rectangle{};uint8_t marker=0;bool writes=false;};
 static int32_t coordinate(int32_t value){if(value>=0)return value/65536;const int32_t neg=int32_t(0u-uint32_t(value));const int32_t shifted=neg>=0?neg/65536:-int32_t((-int64_t(neg)+65535)/65536);return int32_t(0u-uint32_t(shifted));}
 static bool prepare(const std::array<int32_t,3>& point,const std::array<int,6>& bounds,int index,Plan& out){
  const auto cell=[](int32_t p,int b){return uint32_t(coordinate(int32_t(uint32_t(p)+uint32_t(b))));};Plan next;next.rectangle={cell(point[0],bounds[0]),cell(point[0],bounds[1]),cell(point[2],bounds[4]),cell(point[2],bounds[5])};next.marker=uint8_t((uint32_t(uint8_t(index))+1u)*64u);const auto& r=next.rectangle;next.writes=r[0]<=r[1]&&r[2]<=r[3];if(next.writes&&(r[1]>=128||r[3]>=128))return false;out=next;return true;
 }
 template<class Writer> static bool visit(const Plan& plan,size_t size,Writer write){if(size!=128*128)return false;if(plan.writes){const auto& r=plan.rectangle;if(r[0]>r[1]||r[2]>r[3]||r[1]>=128||r[3]>=128)return false;for(uint32_t x=r[0];x<=r[1];++x)for(uint32_t z=r[2];z<=r[3];++z)write(x*128+z,plan.marker);}return true;}
 static bool apply(const Plan& plan,std::vector<uint8_t>& tiles){return visit(plan,tiles.size(),[&](uint32_t index,uint8_t marker){tiles[index]=uint8_t((tiles[index]&63u)|marker);});}
};
// Private26 controls color/conversion; private28 is remaining factory work.
// They have different constructor values and must never share a predicate.
struct FactorySheep {int piece=-1,factory=-1,work=0x7fff,mode=2,angle=0,frame=0,visualSprite=-1;double radius=0;int colorProgress=0,actorEra=5,visualColor=102;bool initialized=false,painHit=false;int panicSpin=0;int timer=0,direction=0,desiredYaw=0,turn=0,speed=0,preySlot=-1;uint64_t preyGeneration=0;std::array<int32_t,2> destination{};ModelAnimationClock animation;
 int pickupEra()const{return actorEra;}
 bool requiresCraneRelease()const{return int16_t(uint16_t(colorProgress))==32767||uint8_t(actorEra)==4;}
 //477980 case9 preserves an ongoing423b20 conversion when selected.
 void selectedByMagnet(){if(mode!=0x10)mode=int((uint32_t(mode)&0xffff8400u)|0x400u);}
 static FactorySheep fromSource(int piece,int state){if(state!=0&&state!=1&&state!=2&&state!=4)throw std::runtime_error("Unsupported original sheep constructor state");FactorySheep s;s.piece=piece;s.work=state==1?0:0x7fff;s.actorEra=state==4?4:5;s.colorProgress=state==4?0x7fff:state==2?54:0;s.visualColor=state==4?113:state==2?103:102;s.mode=state==2?0x10:2;return s;}
};
struct SheepAnimations {
 std::array<ModelEffectProgram,12> programs;std::array<std::vector<int>,12> frames;PartMeshes meshes;
};
SheepAnimations decodeSheepAnimations(const std::vector<uint8_t>& bytes){
 constexpr size_t geometry=24+12*16+112*8;
 if(bytes.size()<geometry+20||bytes.size()>8*1024*1024||std::memcmp(bytes.data(),"TNSA",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=12||le32(bytes.data()+12)!=96||le32(bytes.data()+16)!=112||le32(bytes.data()+20)!=bytes.size()-geometry)throw std::runtime_error("Invalid original sheep animation catalog");
 SheepAnimations out;out.meshes=decodePartMeshes(std::vector<uint8_t>(bytes.begin()+geometry,bytes.end()),96);
 for(int mesh=0;mesh<96;mesh++)if(out.meshes.parts[mesh].model!=726+mesh)throw std::runtime_error("Mixed original sheep animation geometry");
 constexpr int flags[]={17,19,24,23,15,17,20,19,19,10,25,25},first[]={726,734,743,755,766,773,781,791,800,809},turn[]={814,815,816,817,816,815,818,819,820,821,820,819},turnTicks[]={2,2,2,4,2,2,2,2,2,4,2,2};
 int base=0;for(int index=0;index<12;index++){
  const auto record=bytes.data()+24+index*16;auto& p=out.programs[index];p.selector=0x4017+index;p.flags=flags[index];const int count=flags[index]>>1;
  if(le32(record)!=uint32_t(p.selector)||le32(record+4)!=uint32_t(p.flags)||le32(record+8)!=uint32_t(base)||le32(record+12)!=uint32_t(count))throw std::runtime_error("Mixed original sheep model program");
  for(int frame=0;frame<count;frame++){
   const auto at=bytes.data()+24+12*16+(base+frame)*8;const int model=index<10?first[index]+frame:turn[(frame+(index==11?6:0))%12],dwell=index==2?2:index==3?(frame>=3&&frame<=7?2:1):index==9?(frame>0&&frame<4?2:1):index>=10?turnTicks[frame]:1;
   if(le32(at)!=uint32_t(model-726)||le32(at+4)!=uint32_t(dwell))throw std::runtime_error("Mixed original sheep model frame");p.frames.push_back({model,dwell});out.frames[index].push_back(model-726);
  }base+=count;
 }return out;
}
inline void sheepAnimationTests(const std::vector<uint8_t>& bytes){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const auto art=decodeSheepAnimations(bytes);check(art.meshes.parts.size()==96,"Original sheep catalog includes every model726 through821");
 for(int mesh=0;mesh<96;mesh++)for(int yaw:{0,1024}){const auto image=rasterPartMesh(art.meshes,mesh,0,yaw,0);check(std::any_of(image.sprite.coverage.begin(),image.sprite.coverage.end(),[](auto pixel){return pixel!=0;}),"Every original sheep walking, running and action model renders at two headings");}
 for(int index=0;index<12;index++){
  const auto& p=art.programs[index];ModelAnimationClock clock;clock.start(index,p);int duration=0;for(size_t frame=0;frame<p.frames.size();frame++){
   check(art.meshes.parts[art.frames[index][frame]].model==p.frames[frame][0],"Sheep model program references the correct shared geometry without duplicated turn models");
   for(int tick=0;tick<p.frames[frame][1];tick++){check(clock.active&&clock.frame==int(frame),"Actual original sheep model persists for each authored dwell update");clock.step(p);++duration;}
  }
  check((p.flags&1)?clock.active&&clock.frame==0:!clock.active&&clock.frame==int(p.frames.size())-1,"Each original sheep animation loops or stops according to its own descriptor");check(duration>0,"Original sheep animation has a finite authored cycle");
 }
 check(art.programs[1].selector==0x4018&&art.programs[1].frames.size()==9&&art.frames[1].front()==8,"Existing treadmill animation retains its exact original frame order");
 check(art.programs[10].frames.front()[0]==814&&art.programs[11].frames.front()[0]==818&&art.programs[10].frames.size()==12&&art.programs[11].frames.size()==12,"Native turning variants retain their alternating mirrored model order");
 for(size_t at:{size_t(4),size_t(8),size_t(12),size_t(16),size_t(20),size_t(24),size_t(28),size_t(32),size_t(36),size_t(24+12*16),size_t(24+12*16+4)}){auto bad=bytes;bad[at]^=1;bool refused=false;try{decodeSheepAnimations(bad);}catch(const std::exception&){refused=true;}check(refused,"Malformed or mixed sheep model catalogs are refused");}
 std::cout<<checks<<" original complete sheep animation catalog and playback checks passed\n";
}
int factoryRadius(const std::array<int,6>& bounds){int sum=0;for(int axis=0;axis<6;axis+=2){const float span=float(bounds[axis+1]-bounds[axis]);sum+=int(span*span/65536.0f);}return (int(std::sqrt(double(sum)))*256)/2;}
struct FactoryOutput {int type=0,kind=0,variant=0,era=0,model=0;ContactPart contact;int minY=0,maxY=0,mesh=0;std::vector<PartPose> frames;};
std::vector<FactoryOutput> decodeFactoryOutputs(const std::vector<uint8_t>& b,bool allowEmpty=false){
 if(b.size()<16||std::memcmp(b.data(),"TNFO",4)||le32(b.data()+4)!=1||(!le32(b.data()+8)&&!allowEmpty)||le32(b.data()+8)>128||le32(b.data()+12)!=le32(b.data()+8)||b.size()!=16+le32(b.data()+8)*64)throw std::runtime_error("Invalid factory output catalog");std::vector<FactoryOutput> out;
 for(size_t p=16;p<b.size();p+=64){int v[16];for(int i=0;i<16;i++)v[i]=int32_t(le32(b.data()+p+i*4));if((v[0]!=0&&v[0]!=20)||(v[0]==0?(v[1]<0||v[1]>3||v[2]<0||v[2]>(v[1]==0?24:v[1]==1?13:v[1]==2?79:3)||v[3]<0||v[3]>5):(v[1]!=-1||v[2]<0||v[2]>11||v[3]!=-1))||v[4]<0||v[4]>=982||!(v[5]&4)||v[6]<=0||v[6]>100*65536||v[13]>v[14]||v[15]!=int(out.size()))throw std::runtime_error("Invalid factory output definition");for(int i=7;i<13;i++)if(std::abs(int64_t(v[i]))>8*65536)throw std::runtime_error("Invalid factory output bound");for(int i=7;i<13;i+=2)if(v[i]>v[i+1])throw std::runtime_error("Invalid factory output span");for(const auto& old:out)if(old.type==v[0]&&old.kind==v[1]&&old.variant==v[2])throw std::runtime_error("Duplicate factory output");out.push_back({v[0],v[1],v[2],v[3],v[4],{uint32_t(v[5]),v[6],{v[7],v[8],v[9],v[10],v[11],v[12]}},v[13],v[14],v[15],{}});}
 return out;
}
struct TankTemplateCatalog {
 struct Template {int offset=0;std::vector<std::array<uint8_t,2>> parts;};
 int level=-1,dimension=0;uint8_t owners=0;std::vector<Template> templates;std::vector<FactoryOutput> components;
 int component(int kind,int variant)const{for(size_t i=0;i<components.size();i++)if(components[i].kind==kind&&components[i].variant==variant)return int(i);return -1;}
 bool resolve(int type,int owner,std::vector<int>& out)const{type=uint8_t(type);owner=uint8_t(owner);if(type>=int(templates.size())||owner>=4||!(owners&(1u<<owner)))return false;std::vector<int> next;for(const auto& part:templates[type].parts){const int index=component(part[0],part[0]==3?owner:part[1]);if(index<0)return false;next.push_back(index);}out=std::move(next);return true;}
};
TankTemplateCatalog decodeTankTemplates(const std::vector<uint8_t>& bytes,const std::vector<uint8_t>& components,int level,int dimension){
 if(bytes.size()<32||std::memcmp(bytes.data(),"TNTT",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=uint32_t(level)||le32(bytes.data()+12)!=uint32_t(dimension)||le32(bytes.data()+16)>64||!le32(bytes.data()+24)||(le32(bytes.data()+24)&~15u)||le32(bytes.data()+28)!=bytes.size())throw std::runtime_error("Invalid native tank template catalog");
 TankTemplateCatalog out;out.level=level;out.dimension=dimension;out.owners=uint8_t(le32(bytes.data()+24));out.components=decodeFactoryOutputs(components,le32(bytes.data()+16)==0);if(out.components.size()!=le32(bytes.data()+20)||std::any_of(out.components.begin(),out.components.end(),[](const auto& d){return d.type!=0;}))throw std::runtime_error("Mixed tank template component bank");size_t p=32;
 for(uint32_t n=0;n<le32(bytes.data()+16);n++){if(bytes.size()-p<8)throw std::runtime_error("Truncated tank template record");TankTemplateCatalog::Template entry;entry.offset=int(le32(bytes.data()+p));const uint32_t count=le32(bytes.data()+p+4);p+=8;if(entry.offset<0||entry.offset>2*1024*1024||(!out.templates.empty()&&entry.offset<=out.templates.back().offset)||count>10||bytes.size()-p<size_t(count)*2)throw std::runtime_error("Invalid tank template identity or members");for(uint32_t i=0;i<count;i++,p+=2){if(bytes[p]>3)throw std::runtime_error("Invalid tank template member kind");entry.parts.push_back({bytes[p],bytes[p+1]});}out.templates.push_back(std::move(entry));}
 if(p!=bytes.size())throw std::runtime_error("Trailing native tank template bytes");for(size_t type=0;type<out.templates.size();type++)for(int owner=0;owner<4;owner++)if(out.owners&(1u<<owner)){std::vector<int> resolved;if(!out.resolve(int(type),owner,resolved))throw std::runtime_error("Missing native tank template component");}return out;
}
struct FactorySetup {int source=-1,offset=0,owner=-1,era=-1;uint8_t flags=0;std::vector<FactoryOrder> orders;};
std::vector<FactorySetup> decodeFactorySetup(const std::vector<uint8_t>& b,int level,int dimension){
 if(b.size()<20||b.size()>4096||std::memcmp(b.data(),"TNFP",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=uint32_t(level)||le32(b.data()+12)!=uint32_t(dimension)||le32(b.data()+16)>4)throw std::runtime_error("Invalid factory setup identity");
 std::vector<FactorySetup> out;size_t p=20;
 for(uint32_t n=0;n<le32(b.data()+16);n++){if(b.size()-p<24)throw std::runtime_error("Truncated factory setup");int v[6];for(int& x:v){x=int32_t(le32(b.data()+p));p+=4;}if(v[0]<0||v[0]>=2048||(!out.empty()&&v[0]<=out.back().source)||v[1]<0||v[2]<0||v[2]>3||v[3]<0||v[3]>4||v[4]<0||v[4]>255||v[5]<0||v[5]>128||b.size()-p<size_t(v[5])*4)throw std::runtime_error("Invalid factory setup binding");FactorySetup f{v[0],v[1],v[2],v[3],uint8_t(v[4]),{}};for(int i=0;i<v[5];i++){FactoryOrder order{};for(auto& x:order)x=b[p++];f.orders.push_back(order);}out.push_back(f);}
 if(p!=b.size())throw std::runtime_error("Trailing factory setup bytes");return out;
}
struct FactoryProduction {
 // Successful output serial is shared with runtime provenance and preview.
 uint64_t dispensed=0,scheduledAt=UINT64_MAX;FactoryOrder scheduledOrder{};
 FactoryOrder scheduled(FactoryOrder order,uint64_t serial)const{return scheduledAt!=UINT64_MAX&&serial==scheduledAt?scheduledOrder:order;}
 int stock=0;uint16_t progress=0,cursor=0;uint8_t flags=0,sheep=0,speed=0;int meter=0;std::vector<FactoryOrder> orders;
 uint16_t speedTicks=0;bool boosted=false; //Private4e/50, separate from queue flags5c.
 void boost(){speed=8;speedTicks=360;boosted=true;}
 //43bd70 runs after production even when the queue or stock is exhausted.
 void stepSpeed(){if(!speedTicks||--speedTicks)return;if(boosted)boosted=false;else{if(speed<=sheep&&speed<7)return;--speed;}speedTicks=20;}
 void credit(int value){stock=healthShort(stock+value);}
 // 4233e0/423210 count parented sheep separately from the capped speed byte.
 void addSheep(){if(sheep==255)throw std::runtime_error("Unsupported factory sheep overflow");sheep++;if(sheep<7)speed++;}
 void removeSheep(){if(!sheep)throw std::runtime_error("Missing factory sheep parent");sheep--;if(sheep<6){if(!speed)throw std::runtime_error("Invalid factory sheep speed");speed--;}}
 bool pending()const{return cursor<orders.size();}
 // 46c1e0 reads ten descriptors without advancing the production cursor.
 std::vector<FactoryOrder> preview()const{std::vector<FactoryOrder> out;size_t next=cursor;for(int i=0;i<10&&next<orders.size();i++){out.push_back(scheduled(orders[next++],dispensed+uint64_t(i)));if(next==orders.size()&&(flags&1))next=0;}return out;}
 // 43bfb0/43c010: resource pause preserves partial progress. Exactly400 is
 // not completion; one output per tick, residual progress and queue repeat.
 bool step(FactoryOrder& output){bool produced=false;if(pending()){if(uint16_t(stock)<=1)meter=0;else{progress=uint16_t(progress+speed+1);if(progress<400)meter=progress;if(progress>400){stock=healthShort(stock-2);output=scheduled(orders[cursor++],dispensed);progress=uint16_t(progress-400);if(cursor>=orders.size()&&(flags&1))cursor=0;produced=true;}}}stepSpeed();return produced;}
};
//489130/4890f0: cargo is distinct from the tank's component stack.
struct TankCargoMember {int identity=-1,type=-1;std::array<int,6> bounds{};ContactVector local{};};
struct TankCargo {
 std::array<TankCargoMember,3> members{};int count=0;
 //4b1961..19a7: private10B high six bits count visits; low two are UI state.
 static bool stepClock(uint8_t& clock,uint32_t& flags){clock=uint8_t(clock-4u);if(clock&0xfcu)return false;flags|=0x4000000u;clock=uint8_t((clock&3u)|0x50u);return true;}
 bool contains(int id)const{for(int i=0;i<count;i++)if(members[i].identity==id)return true;return false;}
 bool carries(int type)const{for(int i=0;i<count;i++)if(members[i].type==type)return true;return false;}
 static int cost(int type){return type==17?3:type==28?1:0;}
 bool eligible(int id,int type,uint32_t flags,int owner,int localOwner)const{return id>=0&&owner==localOwner&&(flags&0x80000000)&&cost(type)>0&&!contains(id)&&!carries(17)&&count+cost(type)<4;}
 bool attach(int id,int type,uint32_t flags,int owner,int localOwner,const std::array<int,6>& bounds,const std::array<int,6>& tracks){
  if(!eligible(id,type,flags,owner,localOwner))return false;for(int axis=0;axis<6;axis+=2)if(bounds[axis]>bounds[axis+1]||tracks[axis]>tracks[axis+1])return false;
  for(int i=count;i>0;i--)members[i]=members[i-1];members[0]={id,type,bounds,{0,(int64_t(tracks[2])-bounds[2])/65536.0,(int64_t(tracks[4])-bounds[5]-(type==28?0x3333:0x8000))/65536.0}};++count;
  for(int i=1;i<count;i++)members[i].local.y=members[i-1].local.y+(int64_t(members[i-1].bounds[3])-members[i].bounds[2])/65536.0;return true;
 }
 //4893f0 removes the oldest cargo; actor unparenting/flight are adapters.
 int release(){if(!count)return -1;const int id=members[count-1].identity;members[--count]={};return id;}
 static int resourceValue(int type){return type==28?20:0;}
 //4b4cb0 compares the sum of two float-staged16.16 squares strictly to100.
 static bool withinFactory(ContactVector delta){auto square=[](double n,int& out){const float fixed=float(n*65536.0),value=float(float(fixed*fixed)*float(1.0/65536));if(!std::isfinite(value)||value<0||value>=2147483648.0f)return false;out=int(value);return true;};int x=0,z=0;return square(delta.x,x)&&square(delta.z,z)&&int64_t(x)+z<6553600;}
};
void tankCargoTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};TankCargo cargo;const std::array<int,6> tracks{-65536,65536,-32768,32768,-65536,65536},box{-16384,16384,-32768,32768,-16384,16384};
 for(unsigned low=0;low<4;low++){uint8_t clock=uint8_t(0x50u|low);uint32_t flags=0x100010u;for(int visit=1;visit<=20;visit++)check(TankCargo::stepClock(clock,flags)==(visit==20)&&(clock&3u)==low,"Original cargo clock expires after twenty visits while preserving UI bits");check(clock==(0x50u|low)&&flags==0x4100010u,"Cargo expiry requests next-visit initialization and reloads the same source clock");}
 check(cargo.release()<0&&!cargo.contains(0)&&!cargo.carries(28),"Empty cargo has no phantom identity");check(!cargo.attach(7,28,0x80000000,1,0,box,tracks)&&!cargo.count,"Enemy tank cannot attach local cargo");check(!cargo.attach(7,28,0,0,0,box,tracks)&&!cargo.count,"Cargo requires original collectible flag");check(!cargo.attach(-1,28,0x80000000,0,0,box,tracks)&&!cargo.attach(7,9,0x80000000,0,0,box,tracks),"Invalid identity or unsupported resource class cannot enter cargo");
 for(int id=7;id<10;id++){check(cargo.attach(id,28,0x80000000,0,0,box,tracks),"Original cargo capacity admits each of three crates");check(cargo.count==id-6&&cargo.members[0].identity==id&&cargo.members[0].local.x==0&&cargo.members[0].local.y==0&&cargo.members[0].local.z==-95027/65536.0,"New cargo enters at the original rear tracks offset with fixed0x3333 clearance");for(int i=0;i<cargo.count;i++)check(cargo.members[i].identity==id-i&&cargo.members[i].local.y==i,"Older crates rise by actual adjoining bound heights");}
 const auto full=cargo.members;check(!cargo.attach(10,28,0x80000000,0,0,box,tracks)&&cargo.count==3&&cargo.members[0].identity==full[0].identity,"Fourth crate is refused without shifting attached cargo");check(!cargo.attach(8,28,0x80000000,0,0,box,tracks),"Repeated contact cannot duplicate a cargo identity");
 FactoryProduction factory;factory.stock=32760;for(int id=7;id<10;id++){check(cargo.release()==id,"Factory launches oldest attached cargo first");factory.credit(TankCargo::resourceValue(28));}check(cargo.count==0&&cargo.release()<0&&factory.stock==-32716,"Three crate deposits grant exact20-unit credits with original signed-short wrapping");
 check(cargo.attach(20,17,0x80000000,0,0,box,tracks)&&cargo.count==1&&cargo.members[0].local.z==-114688/65536.0,"Original class17 consumes full capacity and retains its separate half-unit clearance");check(!cargo.attach(21,28,0x80000000,0,0,box,tracks)&&cargo.release()==20,"Class17 cargo blocks ordinary crate additions until unparented");
 for(const auto delta:{ContactVector{0,1000,0},{9.999,0,0},{6,0,7.999}})check(TankCargo::withinFactory(delta),"Factory cargo launch uses horizontal distance and admits points within ten units");for(const auto delta:{ContactVector{10,0,0},{-10,0,0},{6,0,8},{11,0,0},{INFINITY,0,0}})check(!TankCargo::withinFactory(delta),"Exact ten-unit boundary and unsupported arithmetic cannot launch cargo");
 std::cout<<checks<<" original tank cargo capacity, placement and deposit-accounting checks passed\n";
}
void factoryHealthTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};FactoryHealth health;check(!health.repair(),"Uninitialized factory health cannot receive an invented repair");const auto data=loadHealth();health.initialize(data,{61,63,62});check(health.known()&&health.wrapper==6144,"Factory wrapper copies original intake health rather than model981 maximum");
 for(const auto& child:health.children)check(child.value==6144&&child.maximum==6144&&child.armor==0&&child.kind==1,"All three original factory child models initialize independently");
 const std::array<int,8> before{{1,6144,-512,-511,-513,31231,31232,32767}},after{{6144,6144,1024,6144,1023,6144,-32768,-31233}};
 for(size_t i=0;i<before.size();i++){health.initialize(data,{61,63,62});health.children[0].value=before[i];health.children[0].temporary=27;check(health.repair()&&health.children[0].value==after[i]&&health.wrapper==std::min(after[i],6144),"Original factory repair retains signed-short threshold, overflow and wrapper minimum");check(health.children[0].temporary==27&&health.children[0].maximum==6144&&health.children[0].kind==1,"Factory repair does not rewrite model maxima, damage class or temporary damage");}
 health.initialize(data,{61,63,62});health.children[2].known=false;const auto beforeValue=health.children[0].value;check(!health.repair()&&health.children[0].value==beforeValue,"Unknown child refuses an atomic repair without partial mutation");
 const std::array<int,7> expected{{96,48,32,80,64,64,0}};
 for(auto child:{FactoryHealth::Intake,FactoryHealth::Satellite,FactoryHealth::Base})for(int channel=0;channel<7;channel++){health.initialize(data,{61,63,62});health.children[child].temporary=17;DamagePacket packet{};packet[channel]=64;const auto result=health.damage(child,0,packet);check(result.accepted&&result.damage==expected[channel]&&!result.negative&&!result.crossedZero,"Every original factory child uses recovered seven-channel class damage");for(const auto& member:health.children)check(member.value==6144-expected[channel]&&member.maximum==6144&&member.kind==1,"Factory damage synchronizes all three current child health words to their minimum");check(health.wrapper==6144&&health.children[child].temporary==17,"Factory damage does not invent wrapper-health or temporary-state writes");}
 health.initialize(data,{61,63,62});health.children[0].value=2000;health.children[1].value=3000;health.children[2].value=4000;DamagePacket empty{};check(health.damage(FactoryHealth::Base,0,empty).accepted&&health.children[0].value==2000&&health.children[1].value==2000&&health.children[2].value==2000,"Factory synchronization also runs when an admitted packet deals zero damage");
 health.initialize(data,{61,63,62});DamagePacket lethal{};lethal[0]=4096;auto hit=health.damage(FactoryHealth::Satellite,0,lethal);check(hit.accepted&&hit.crossedZero&&!hit.negative&&health.children[0].value==0&&health.children[1].value==0&&health.children[2].value==0,"Exact zero crosses the kill threshold but does not request below-zero factory retirement");DamagePacket last{};last[0]=1;hit=health.damage(FactoryHealth::Base,0,last);check(hit.accepted&&!hit.crossedZero&&hit.negative&&health.children[0].value==-1&&health.children[1].value==-1&&health.children[2].value==-1,"A subsequent below-zero hit distinguishes retirement from kill crossing");
 health.initialize(data,{61,63,62});DamagePacket amplified{{1,2,0,0,0,0,0}};hit=health.damage(FactoryHealth::Intake,0x800000,amplified);check(hit.accepted&&hit.damage==9&&amplified[0]==4&&amplified[1]==4&&health.children[2].value==6135,"Factory packets retain original flag-based channel amplification exactly once");
 health.initialize(data,{61,63,62});health.children[0].value=2000;DamagePacket guarded{{64,0,0,0,0,0,0}};const auto originalPacket=guarded;check(!health.damage(FactoryHealth::Satellite,0x40000,guarded).accepted&&guarded==originalPacket&&health.children[1].value==6144&&health.children[0].value==2000,"Protected factory hit does not amplify, damage or synchronize children");health.children[2].known=false;check(!health.damage(FactoryHealth::Intake,0,guarded).accepted&&health.children[0].value==2000,"Unknown factory health refuses the whole packet");health.initialize(data,{61,63,62});check(!health.damage(-1,0,guarded).accepted&&!health.damage(3,0,guarded).accepted,"Unsupported factory child cannot index health storage");
 health.initialize(data,{61,63,62});health.children[0].kind=4;DamagePacket overflow{{64,32767,0,0,0,0,0}};const auto overflowPacket=overflow;bool refused=false;try{health.damage(FactoryHealth::Intake,0,overflow);}catch(const std::exception&){refused=true;}check(refused&&overflow==overflowPacket&&health.children[0].value==6144&&health.children[1].value==6144,"Unsupported conversion refuses factory mutation even after an earlier valid channel");
 health.initialize(data,{61,63,62});DamagePacket callbackHit{{5000,0,0,0,0,0,0}};int callbacks=0;const auto result=health.damage(FactoryHealth::Base,0,callbackHit,[&](){++callbacks;check(health.children[FactoryHealth::Base].value==-1356&&health.children[FactoryHealth::Intake].value==6144&&health.children[FactoryHealth::Satellite].value==6144,"Factory death callback observes selected negative health before sibling synchronization");});check(result.negative&&callbacks==1&&health.children[0].value==-1356&&health.children[1].value==-1356,"Factory callback completes before all child health words synchronize");
 std::cout<<checks<<" shared original factory child-health, damage and repair checks passed\n";
}
void factoryBoostTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};FactoryProduction f;f.orders={FactoryOrder{176,0,1,0}};f.flags=1;f.stock=2000;f.progress=37;f.boost();check(f.speed==8&&f.speedTicks==360&&f.boosted&&f.progress==37&&f.flags==1,"Original boost sets private speed/timer without resetting queue progress or aliasing queue flags");FactoryOrder output{};int made=0;for(int tick=0;tick<359;tick++)made+=f.step(output);check(f.boosted&&f.speedTicks==1&&f.speed==8&&made==8&&f.progress==68,"Boost production advances by nine through the first359 native updates");made+=f.step(output);check(!f.boosted&&f.speed==8&&f.speedTicks==20&&f.progress==77,"Update360 clears the boost flag after production and starts the separate20-tick coast clock");
 for(int tick=0;tick<19;tick++)made+=f.step(output);check(f.speed==8&&f.speedTicks==1,"Coast retains its speed until the twentieth update");made+=f.step(output);check(f.speed==7&&f.speedTicks==20&&f.progress==257,"Coast lowers speed by one only after using the previous speed for production");for(int stage=0;stage<7;stage++)for(int tick=0;tick<20;tick++)made+=f.step(output);check(f.speed==0&&f.speedTicks==20&&made==10&&f.progress==157&&f.stock==1980,"All eight coast stages preserve exact original output/resource arithmetic");for(int tick=0;tick<20;tick++)made+=f.step(output);check(f.speed==0&&!f.speedTicks&&f.progress==177&&made==10,"Coast stops at the ordinary zero-sheep rate without unsigned speed underflow");
 f={};f.progress=91;f.boost();bool empty=true;for(int tick=0;tick<360;tick++)empty&=!f.step(output);check(empty,"An exhausted queue cannot emit an output while its independent boost clock advances");check(!f.boosted&&f.speed==8&&f.speedTicks==20&&f.progress==91,"Boost expires with no pending queue and preserves unrelated progress");f.orders={FactoryOrder{176,0,1,0}};f.stock=1;for(int tick=0;tick<20;tick++)f.step(output);check(f.speed==7&&f.speedTicks==20&&f.progress==91&&!f.meter,"Resource pause preserves production progress while coast continues");f.boost();f.addSheep();check(f.sheep==1&&f.speed==9&&f.boosted,"Native worker attachment can increase the current boosted speed");f.removeSheep();check(!f.sheep&&f.speed==8,"Worker removal retains the native count/speed relationship during boost");f.speed=5;f.speedTicks=7;f.boost();check(f.speed==8&&f.speedTicks==360&&f.boosted,"Repeated boost replaces speed and duration rather than accumulating a timer");f.boosted=false;f.sheep=3;f.speed=4;f.speedTicks=1;f.stepSpeed();check(f.speed==3&&f.speedTicks==20,"Coast converges toward a nonzero current worker count");for(int tick=0;tick<20;tick++)f.stepSpeed();check(f.speed==3&&!f.speedTicks,"Coast stops when ordinary speed matches attached sheep");
 std::cout<<checks<<" original factory boost clock, coast and queue checks passed\n";
}
void factoryProductionTests(){
 factoryBoostTests();
 tankCargoTests();factoryHealthTests();
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};FactoryProduction f;f.orders={FactoryOrder{176,0,0,0},FactoryOrder{176,20,9,0}};FactoryOrder out{};
 check(!f.step(out)&&f.progress==0&&f.meter==0,"No resource means no production progress");f.credit(2);bool completed=false;for(int i=0;i<400;i++)completed|=f.step(out);check(!completed,"Original strict completion threshold retains the first400 updates");check(f.progress==400&&f.cursor==0&&f.stock==2&&f.meter==399,"Exact400 preserves stock, queue and last drawn meter");check(f.step(out)&&out==f.orders[0]&&f.stock==0&&f.progress==1&&f.cursor==1,"Update401 consumes two and retains one progress unit");check(!f.step(out)&&f.progress==1&&f.meter==0,"Starvation clears the visible meter without resetting partial work");f.credit(2);for(int i=0;i<400;i++)f.step(out);check(out==f.orders[1]&&!f.pending()&&f.stock==0&&f.progress==1,"Source powerup descriptors retain identity and finite queue exhaustion");const auto stopped=f.progress;f.credit(4);check(!f.step(out)&&f.progress==stopped&&f.stock==4,"Empty queue cannot consume accumulated stock");
 f={};f.orders={FactoryOrder{176,0,1,0}};f.flags=1;f.credit(20);for(int i=0;i<8;i++)f.addSheep();check(f.sheep==8&&f.speed==6,"Only the first six attached sheep increase ordinary production speed");completed=false;for(int i=0;i<57;i++)completed|=f.step(out);check(!completed,"Six-sheep production remains below completion through57 updates");check(f.step(out)&&f.progress==6&&f.cursor==0&&f.stock==18,"Six sheep complete on update58 and repeating queue retains overflow");f.removeSheep();f.removeSheep();check(f.sheep==6&&f.speed==6,"Removing excess sheep does not reduce capped speed");f.removeSheep();check(f.sheep==5&&f.speed==5,"Dropping below six updates the actual speed count");f.stock=32767;f.credit(2);check(f.stock==-32767,"Resource credit preserves original signed16 storage");f.orders.clear();check(!f.step(out),"Unbound output queue remains inert");
 f={};f.orders={FactoryOrder{176,0,0,0},FactoryOrder{176,20,9,0}};f.flags=1;f.cursor=1;const auto preview=f.preview();check(preview.size()==10&&preview[0]==f.orders[1]&&preview[1]==f.orders[0]&&preview[9]==f.orders[0]&&f.cursor==1,"Read-only preview wraps ten original descriptors without changing production");f.flags=0;check(f.preview()==std::vector<FactoryOrder>{f.orders[1]},"Finite preview stops at the final queue entry");f.cursor=2;check(f.preview().empty(),"Exhausted queue does not invent a future output");f.orders.clear();f.flags=1;f.cursor=0;check(f.preview().empty(),"Empty repeating queue stays empty");
 std::cout<<checks<<" shared original factory clock/queue checks passed\n";
}
