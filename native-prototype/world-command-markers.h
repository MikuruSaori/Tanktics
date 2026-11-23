#pragma once
#include "world-native-number.h"
// 43f570/43f710/43f8b0: world context is independent of raster picking and
// magnet eligibility. Candidates retain their adapter/source identity.
struct BodyTargetCandidate {
 int kind=1,id=-1;ContactVector position{},point{};int radius=0;bool eligible=true;
};
struct BodyTarget {int kind=0,id=-1;ContactVector point{};int distance=0x7fff0000;};
struct BodyTargetQuery {
 static int radius(const std::array<int,6>& bounds){return std::max({std::abs(bounds[0]),std::abs(bounds[1]),std::abs(bounds[4]),std::abs(bounds[5])});}
 static bool entityEligible(uint32_t flags,int type,int parentType=-1){return (flags&4)&&type!=1&&type!=0x13&&type!=10&&type!=11&&type!=3&&(parentType<0||parentType==13);}
 static bool square(int64_t value,int& out){const float f=float(value),v=float(float(f*f)*1.52587890625e-5f);if(!std::isfinite(v)||v>=2147483648.0f)return false;out=int(std::trunc(v));return true;}
 static BodyTarget find(ContactVector body,const std::array<int,6>& bounds,const std::vector<BodyTargetCandidate>& candidates,const ContactWorld& terrain){
  BodyTarget entity,scenery;entity.kind=1;scenery.kind=2;int rr=0;if(!square(radius(bounds),rr))return {};
  // Native safety clamp at the real map extent; no emulation of wrapped bytes
  // indexing outside the original spatial grid.
  const int x0=std::max(0,int(std::trunc(body.x+bounds[0]/65536.0))),x1=std::min(terrain.dimension-1,int(std::trunc(body.x+bounds[1]/65536.0)));
  const int z0=std::max(0,int(std::trunc(body.z+bounds[4]/65536.0))),z1=std::min(terrain.dimension-1,int(std::trunc(body.z+bounds[5]/65536.0)));
  for(const auto& c:candidates){if(!c.eligible||c.id<0||(c.kind!=1&&c.kind!=2)||!std::isfinite(c.position.x)||!std::isfinite(c.position.z)||std::abs(c.position.x)>32767||std::abs(c.position.z)>32767)continue;
   if(c.kind==2&&(int(c.position.x)<x0||int(c.position.x)>x1||int(c.position.z)<z0||int(c.position.z)>z1))continue;
   int dx=0,dz=0,cr=0;
   if(!square(int64_t(std::trunc(c.position.x*65536))-int64_t(std::trunc(body.x*65536)),dx)||!square(int64_t(std::trunc(c.position.z*65536))-int64_t(std::trunc(body.z*65536)),dz)||!square(c.kind==1?c.radius:0,cr))continue;
   const int64_t distance=int64_t(dx)+dz;if(distance>=int64_t(rr)+cr)continue;auto& best=c.kind==1?entity:scenery;
   if(distance<best.distance)best={c.kind,c.id,c.point,int(distance)};
  }
  // Equal distances across categories choose scenery; within a category the
  // first registry/grid entry survives. There is deliberately no height test.
  if(entity.id>=0&&(scenery.id<0||entity.distance<scenery.distance))return entity;if(scenery.id>=0)return scenery;
  return {0,-1,{body.x,terrain.height(body.x,body.z)/65536.0,body.z},0x7fff0000};
 }
};
// Original 3D cursor models and forty weapon-range lights. Context and
// pointer-to-world observations come from the current inspection controls.
#include "world-tank-groups.h"
struct TankGroupArtwork {Scenery selection;std::array<uint8_t,7> colors{};std::array<uint8_t,4> owners{};std::array<uint16_t,980> prefixes{};};
TankGroupArtwork decodeTankGroupArtwork(const std::vector<uint8_t>& bytes){
 if(bytes.size()<32+11+1960+16||std::memcmp(bytes.data(),"TNGG",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=6||le32(bytes.data()+12)!=6||le32(bytes.data()+16)!=980||le32(bytes.data()+20)!=bytes.size()-32-11-1960||le32(bytes.data()+24)!=11||le32(bytes.data()+28))throw std::runtime_error("Invalid original tank group artwork");TankGroupArtwork out;size_t at=32;for(int group=0;group<7;group++){out.colors[group]=bytes[at++];if(out.colors[group]!=TankControlGroups::radarColor(group))throw std::runtime_error("Mixed native group palette");}for(auto& color:out.owners)color=bytes[at++];for(auto& count:out.prefixes){count=uint16_t(bytes[at]|(uint16_t(bytes[at+1])<<8));at+=2;if(count>8192)throw std::runtime_error("Invalid original instance color prefix");}out.selection=decodeScenery(std::vector<uint8_t>(bytes.begin()+at,bytes.end()),8192,8192);if(out.selection.sprites.size()!=36||!out.selection.instances.empty())throw std::runtime_error("Mixed original group selection artwork");for(const auto& sprite:out.selection.sprites)if(sprite.width!=32||sprite.height!=32)throw std::runtime_error("Invalid original group selection dimensions");return out;
}
const TankGroupArtwork& tankGroupArtwork(){static const auto art=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-tank-groups.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing original tank group artwork; run prepare-command-markers.cjs");return decodeTankGroupArtwork(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return art;}
struct CommandMarkerSequence {int selector=0,flags=0;std::vector<std::array<int,2>> frames;};
//415be0: test elapsed visits before incrementing; actor changes restart delay.
struct HoverIdentity {
 int hoverIdentityKind=-1,hoverIdentityId=-1,hoverIdentityTicks=0;std::string hoverIdentityCandidate,hoverIdentityText;
 void updateHoverIdentity(int kind,int id,const std::string& label){if(kind!=hoverIdentityKind||id!=hoverIdentityId){hoverIdentityKind=kind;hoverIdentityId=id;hoverIdentityTicks=0;hoverIdentityText.clear();}hoverIdentityCandidate=label;if(label.empty()){hoverIdentityText.clear();return;}if(hoverIdentityTicks>=40)hoverIdentityText=label;else ++hoverIdentityTicks;}
};
struct HoverNames {
 std::array<std::vector<std::string>,5> banks;
 std::string at(int bank,int index)const{return bank>=0&&bank<5&&index>=0&&index<int(banks[bank].size())?banks[bank][index]:std::string{};}
 std::string common(int index)const{return at(4,index);}
 std::string component(int kind,int variant,int player)const{
  if(kind==3)return common(variant==player?6:7);
  if(kind==1)return variant>=0&&variant<12?common(8+variant%3):variant==12?common(36):std::string{};
  if(kind==0){static constexpr int labels[]={0,1,3,4,0,1,2,3,4,0,1,2,3,4,5,0,1,2,3,4,5,0,3,4,5};return variant>=0&&variant<25?common(labels[variant]):std::string{};}
  if(kind!=2)return {};static constexpr int weapons[4][7]={{8,4,2,1,3,7,9},{16,19,21,18,20,22,27},{37,32,38,39,34,36,41},{54,48,55,50,52,51,59}};
  for(int era=0;era<4;era++)for(int index=0;index<7;index++)if(weapons[era][index]==variant)return at(era,index);
  return variant>=64&&variant<=70?common(37+variant-64):std::string{};
 }
 std::string resource(int subtype,int color=0,int work=32767)const{return subtype==0?common(15):subtype==1?common(16):subtype==4?common(color==0?(work?11:12):color==32767?14:13):std::string{};}
 std::string object(int type,int subtype,int state=0)const{
  if(type==9)return resource(subtype,state==4?32767:state==2?54:0);
  if(type>=13&&type<=16)return common(30);if(type==17)return common(32);if(type>=30&&type<=33)return common(31);if(type==28)return common(44);
  if(type==20){static constexpr int labels[]={23,17,26,19,24,21,-1,25,22,18,27,20};return subtype>=0&&subtype<12?common(labels[subtype]):std::string{};}return {};
 }
};
HoverNames decodeHoverNames(const std::vector<uint8_t>& b){
 if(b.size()<52||b.size()>8192||std::memcmp(b.data(),"TNHN",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=5||le32(b.data()+12)!=74||le32(b.data()+16)!=40||le32(b.data()+20)!=180||le32(b.data()+24)!=420||le32(b.data()+28))throw std::runtime_error("Invalid original hover names");
 HoverNames out;size_t pos=32;for(int bank=0;bank<5;bank++){if(pos+4>b.size()||le32(b.data()+pos)!=(bank==4?46u:7u))throw std::runtime_error("Mixed original hover name bank");pos+=4;for(int index=0;index<(bank==4?46:7);index++){if(pos+4>b.size())throw std::runtime_error("Truncated hover name");const size_t length=le32(b.data()+pos);pos+=4;if(!length||length>64||length>b.size()-pos)throw std::runtime_error("Invalid hover name span");for(size_t i=0;i<length;i++)if(b[pos+i]<32||b[pos+i]>126)throw std::runtime_error("Invalid hover name character");out.banks[bank].emplace_back(reinterpret_cast<const char*>(b.data()+pos),length);pos+=length;}}
 if(pos!=b.size())throw std::runtime_error("Trailing hover name data");return out;
}
struct CommandMarkerData {
 PartMeshes meshes;Scenery selection;ScenerySprite rangeLight;HoverNames names;std::vector<CommandMarkerSequence> sequences;std::array<uint8_t,14> colors{};std::array<int,4096> sine{};
 std::vector<uint8_t> shade,blend;std::array<std::array<int,2>,80> ranges{};
};
CommandMarkerData decodeCommandMarkers(const std::vector<uint8_t>& b){
 if(b.size()<32||b.size()>1024*1024||std::memcmp(b.data(),"TNCM",4)||le32(b.data()+4)!=1||le32(b.data()+12)!=8||le32(b.data()+16)!=4096||le32(b.data()+20)!=8192||le32(b.data()+24)!=65536||le32(b.data()+28)!=14)throw std::runtime_error("Invalid command marker header");
 const size_t meshBytes=le32(b.data()+8);if(meshBytes>b.size()-32)throw std::runtime_error("Truncated command marker meshes");CommandMarkerData out;out.meshes=decodePartMeshes(std::vector<uint8_t>(b.begin()+32,b.begin()+32+meshBytes),14);
 for(int i=0;i<14;i++)if(out.meshes.parts[i].model!=(i==13?979:663+i))throw std::runtime_error("Invalid command marker model sequence");
 size_t pos=32+meshBytes;auto integer=[&](){if(pos>b.size()||b.size()-pos<4)throw std::runtime_error("Truncated command marker animation");const int v=int32_t(le32(b.data()+pos));pos+=4;return v;};
 for(int i=0;i<8;i++){CommandMarkerSequence s;s.selector=integer();s.flags=integer();const int count=integer();if(s.selector!=0x400e + i||count<1||count>10||s.flags!=count*2+1)throw std::runtime_error("Invalid command marker animation");for(int j=0;j<count;j++){const int model=integer(),dwell=integer();if(model<663||model>675||dwell<1||dwell>255)throw std::runtime_error("Invalid command marker animation frame");s.frames.push_back({model,dwell});}out.sequences.push_back(std::move(s));}
 if(b.size()-pos<14+16384+8192+65536+1920+4)throw std::runtime_error("Invalid command marker payload length");for(auto& v:out.colors)v=b[pos++];for(auto& v:out.sine){v=integer();if(v< -65536||v>65536)throw std::runtime_error("Invalid command marker sine table");}
 out.shade.assign(b.begin()+pos,b.begin()+pos+8192);pos+=8192;out.blend.assign(b.begin()+pos,b.begin()+pos+65536);pos+=65536;
 for(auto& range:out.ranges){range={int32_t(le32(b.data()+pos)),int32_t(le32(b.data()+pos+4))};if(range[0]<0||range[1]<range[0]||range[1]>128*65536)throw std::runtime_error("Invalid command marker weapon range");pos+=24;}
 const int selectionBytes=integer();if(selectionBytes<0||size_t(selectionBytes)!=b.size()-pos)throw std::runtime_error("Invalid command selection artwork span");out.selection=decodeScenery(std::vector<uint8_t>(b.begin()+pos,b.end()),8192,8192);if(out.selection.sprites.size()!=6||!out.selection.instances.empty())throw std::runtime_error("Invalid command selection artwork");for(const auto& sprite:out.selection.sprites)if(sprite.width!=32||sprite.height!=32)throw std::runtime_error("Invalid command selection artwork dimensions");
 return out;
}
ScenerySprite decodeRangeIndicator(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=3712||std::memcmp(bytes.data(),"TNRL",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=979||le32(bytes.data()+12)!=214||le32(bytes.data()+16)!=64||le32(bytes.data()+20)!=57||le32(bytes.data()+24)!=6||le32(bytes.data()+28)!=0x6009)throw std::runtime_error("Invalid original range indicator artwork");
 auto art=decodeScenery(std::vector<uint8_t>(bytes.begin()+32,bytes.end()),64,57);if(art.sprites.size()!=1||!art.instances.empty()||art.sprites[0].width!=64||art.sprites[0].height!=57)throw std::runtime_error("Mixed original range indicator sprite");return std::move(art.sprites[0]);
}
CommandMarkerData loadCommandMarkers(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-command-markers.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing command marker cache; run build-world.ps1");auto out=decodeCommandMarkers(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));const auto& groups=tankGroupArtwork().selection.sprites;out.selection.sprites.insert(out.selection.sprites.end(),groups.begin(),groups.end());std::ifstream range(std::string(SDL_GetBasePath())+"world-assets/shared-range-indicator.bin",std::ios::binary);if(!range)throw std::runtime_error("Missing original range indicator; run prepare-command-markers.cjs");out.rangeLight=decodeRangeIndicator(std::vector<uint8_t>((std::istreambuf_iterator<char>(range)),{}));std::ifstream names(std::string(SDL_GetBasePath())+"world-assets/shared-hover-names.bin",std::ios::binary);if(!names)throw std::runtime_error("Missing original hover names; run prepare-command-markers.cjs");out.names=decodeHoverNames(std::vector<uint8_t>((std::istreambuf_iterator<char>(names)),{}));return out;}
//47b250 type11: shared half-wave size phase, per-context Y rotation.
struct CommandCursorMotion {
 int phase=0,yaw=0,scale=65536;
 //47b2d6..47b356: two4227b0 spills, then signed fixed-angle conversion.
 static int phaseStep(){const int factor=nativeFloatCallInteger(745654.0625f);const int scaled=nativeFloatCallInteger(static_cast<long double>(factor)*22.5f);return (scaled/65536)&4095;}
 void step(int kind,const std::array<int,4096>& sine){if(kind>=0&&kind<8){const int value=sine[phase&4095],half=value>=0?value/2:-int((-int64_t(value)+1)/2);scale=std::abs(half)+(kind<6?32768:49152);yaw=(yaw+(kind<6?136:113))&4095;}else scale=65536;phase+=phaseStep();if(phase>2048)phase-=2048;}
 PartRotation matrix(const std::array<int,4096>& sine)const{const int s=sine[yaw&4095],c=sine[(yaw+1024)&4095];PartRotation r{{{{c,0,s}},{{0,65536,0}},{{-s,0,c}}}};auto shift=[](int n){return n>=0?n/256:-int((-int64_t(n)+255)/256);};for(auto& row:r)for(auto& v:row)v=shift(v)*shift(scale);return r;}
};
struct CommandMarkers {
 std::function<bool(int,std::array<int,2>&)> wrapperRange;
 ContactPhysics& physics;CommandMarkerData data;Scenery selection;bool enabled=false,cursorVisible=false;int selected=-1,selectionStyle=0,mode=-1,frame=0,dwell=0,flash=-1,hover=-1,previousHover=-1,ringShade=-16,orbit=0,pulse=0;
 std::vector<std::array<int,2>> selectedMany;std::vector<int> selectionOwners;CommandCursorMotion cursorMotion;ContactVector point{},ringOrigin{};std::array<int,41> slots{};std::array<PartMeshImage,41> images;std::array<ContactVector,40> ringPoints{};int ringCount=0;std::array<int,4> cursorCache{-1,-1,-1,-1};int shadeCache=-100;
 // Requested modernization: unselected friendly hover uses the enemy rank blend.
 std::vector<uint8_t> hoverRankBlend;int hoverRadar=-1,hoverRank=0;
 CommandMarkers(ContactPhysics& p,CommandMarkerData source):physics(p),data(std::move(source)),selection(data.selection){slots.fill(-1);hoverRankBlend=decodeMuzzleBlend(destructionEffectBytes("-muzzle-blend.bin"));for(int rank=0;rank<6;rank++){auto sprite=selection.sprites.at(rank);sprite.paletteBlend=&hoverRankBlend;selection.sprites.push_back(std::move(sprite));}}
 void setRankHover(int radar,int rank=0){hoverRadar=radar;hoverRank=rank;}
 void appendRankHover(int cameraX,int cameraY){if(hoverRadar<0||hoverRank<0||hoverRank>5||std::find(selectionOwners.begin(),selectionOwners.end(),hoverRadar)!=selectionOwners.end())return;const auto count=selection.instances.size();componentSelection(selection,physics.c,hoverRadar,42+hoverRank,cameraX,cameraY,true);if(selection.instances.size()>count)selectionOwners.push_back(hoverRadar);}
 void install(Scenery& scene){for(auto& slot:slots){slot=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});}enabled=true;reset();}
 void reset(){hoverRadar=-1;hoverRank=0;cursorVisible=false;mode=-1;frame=dwell=0;selected=-1;selectionStyle=0;selectedMany.clear();selectionOwners.clear();selection.instances.clear();flash=hover=previousHover=-1;ringShade=-16;orbit=pulse=ringCount=0;cursorMotion={};cursorCache={-1,-1,-1,-1};shadeCache=-100;}
 void setCursor(int selector,ContactVector worldPoint){if(selector<0){cursorVisible=false;return;}if(selector<0x400e||selector>0x4015)throw std::runtime_error("Unsupported command cursor selector");if(mode!=selector){mode=selector;frame=0;dwell=data.sequences.at(mode-0x400e).frames[0][1]&63;}point=worldPoint;cursorVisible=true;}
 void setHover(int ref){hover=ref>=0&&ref<int(physics.c.pieces.size())&&physics.c.pieces[ref].active?ref:-1;}
 void setSelected(int radarRef,int style=0){if(style<0||style>41)throw std::runtime_error("Unsupported selected tank marker style");selectedMany.clear();selected=radarRef>=0&&radarRef<int(physics.c.pieces.size())?radarRef:-1;selectionStyle=style;}
 void setSelectedMany(const std::vector<std::array<int,2>>& values){selectedMany=values;selected=values.empty()?-1:values.back()[0];}
 //43ffc0 only sets feedback active.43f350 advances4407f0 after handling
 //this update's command, so repeated clicks cannot rewind a running sequence.
 void click(){if(flash<0)flash=0;}
 void stepFeedback(){if(!enabled){flash=-1;return;}if(flash>=0&&++flash>=12)flash=-1;}
 std::array<int,2> weaponRange(int ref)const{
  if(ref<0||ref>=int(physics.c.pieces.size())||!physics.c.pieces[ref].active)return {0,0};std::array<int,2> retained{};if(wrapperRange&&wrapperRange(ref,retained))return retained;const auto& c=physics.c;const auto& group=c.stacks.at(c.pieces[ref].group);int inner=INT32_MAX,outer=0;
  // 489f10/48a8c0: only weapon members (kind2); range fields are Q8 shorts.
  for(int id:group){const auto& p=c.pieces[id];if(!p.active||p.kind!=2)continue;const auto& r=data.ranges.at(p.variant);inner=std::min(inner,(r[0]/256)*256);outer=std::max(outer,(r[1]/256)*256);}return {inner==INT32_MAX?0:inner,outer};
 }
 void step(bool nativeCursor=false){
  if(!enabled){reset();return;}
  if(!nativeCursor)cursorMotion.step(mode<0?0:mode-0x400e,data.sine);
  if(!nativeCursor&&mode>=0){const auto& seq=data.sequences.at(mode-0x400e);if(dwell>1)dwell--;else{frame=(frame+1)%int(seq.frames.size());dwell=seq.frames[frame][1]&63;}}
  if(hover>=0&&!physics.c.pieces[hover].active)hover=-1;
  if(hover>=0){previousHover=hover;ringShade=8;}else if(ringShade> -16)ringShade--;else previousHover=-1;
  ringCount=0;if(previousHover>=0){const auto ranges=weaponRange(previousHover);if(ranges[1]){ringOrigin=physics.position(previousHover);const int inner=ranges[0]?ranges[0]:ranges[1];const int center=(ranges[1]+inner)/2,amplitude=(ranges[1]-inner)/2;const int radial=center+int(std::nearbyint(float(data.sine[pulse&4095])*float(amplitude)/65536.0f));
    for(int i=0;i<40;i++){const int angle=(orbit+i*102)&4095;auto& p=ringPoints[i];p.x=ringOrigin.x+double(int(std::nearbyint(float(data.sine[angle])*float(radial)/65536.0f)))/65536.0;p.z=ringOrigin.z+double(int(std::nearbyint(float(data.sine[(angle+1024)&4095])*float(radial)/65536.0f)))/65536.0;const double edge=physics.world.dimension-1-1.0/65536;p.y=physics.world.height(std::clamp(p.x,0.0,edge),std::clamp(p.z,0.0,edge))/65536.0+.5;}ringCount=ringShade> -16?40:0;
    orbit=(orbit+40*102)&4095;
   }else ringShade=-16;
   //4408c0 advances only while a current/fading friendly wrapper exists.
   orbit=(orbit+250)&4095;pulse=(pulse+125)&4095;
  }
 }
 int cursorModel()const{return cursorVisible?data.sequences.at(mode-0x400e).frames.at(frame)[0]:-1;}
 int cursorColor()const{return flash>=0?data.colors[2+flash]:data.colors[(mode==0x4012||mode==0x4013)?1:0];}
 void update(Scenery& scene,int cameraX=0,int cameraY=0,const CommandCursorMotion* presentation=nullptr){
  selection.instances.clear();selectionOwners.clear();if(!enabled)return;if(selectedMany.empty()){componentSelection(selection,physics.c,selected,selectionStyle,cameraX,cameraY);if(!selection.instances.empty())selectionOwners.push_back(selected);}else for(const auto& value:selectedMany){const auto count=selection.instances.size();componentSelection(selection,physics.c,value[0],value[1],cameraX,cameraY,true);if(selection.instances.size()>count)selectionOwners.push_back(value[0]);}
  appendRankHover(cameraX,cameraY);if(cursorVisible){const auto& draw=presentation?*presentation:cursorMotion;const int model=cursorModel(),color=cursorColor();const std::array<int,4> key{model,color,draw.yaw,draw.scale};if(key!=cursorCache){cursorCache=key;const int id=model-663;auto& mesh=data.meshes.parts.at(id);const auto original=mesh.faces;for(auto& face:mesh.faces)if(face.color==102)face.color=color;const auto matrix=draw.matrix(data.sine);images[0]=rasterPartMesh(data.meshes,id,0,0,0,{1,1,1},false,256,&matrix);mesh.faces=original;scene.sprites.at(slots[0])=images[0].sprite;}}
  if(ringCount&&shadeCache!=ringShade){shadeCache=ringShade;auto light=data.rangeLight;const int shade=std::clamp(16+ringShade,0,31);for(auto& color:light.pixels)if(color)color=data.shade[shade*256+color];light.paletteBlend=&data.blend;for(int i=1;i<=40;i++){images[i]={light,-light.width/2,-light.height/2};scene.sprites.at(slots[i])=light;}}
 }
 std::vector<std::pair<double,SceneryInstance>> instances()const{
  std::vector<std::pair<double,SceneryInstance>> out;if(!enabled)return out;auto append=[&](int slot,ContactVector p){const auto& image=images[slot];const int x=int(std::lround((p.x-p.z)*24+(physics.c.dimension-1)*24+48)),y=int(std::lround((p.x+p.z)*12+234-p.y*(6*7.9289566e-05*65536)));out.push_back({(p.x+p.z)*156+p.y*128,{x+image.x,y+image.y,slots[slot]}});};if(cursorVisible)append(0,point);for(int i=0;i<ringCount;i++)append(i+1,ringPoints[i]);return out;
 }
};
// Presentation snapshots never replace cursorPoint, hover, click state or clocks.
struct MarkerRenderMotion {
 struct Pose {bool enabled=false,visible=false;int mode=-1,ringOwner=-1,ringCount=0;uint64_t target=0;ContactVector point{};CommandCursorMotion motion;std::array<ContactVector,40> rings{};};
 Pose previous,current;bool known=false;
 static uint64_t targetKey(const BodyTarget& target){return (uint64_t(uint32_t(target.kind))<<32)|uint32_t(target.id+1);}
 static Pose capture(const CommandMarkers& m,uint64_t target){return {m.enabled,m.cursorVisible,m.mode,m.previousHover,m.ringCount,target,m.point,m.cursorMotion,m.ringPoints};}
 void reset(){known=false;}
 void tick(const Pose& before,const Pose& after){previous=before;current=after;known=true;}
 static bool equal(ContactVector a,ContactVector b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
 static bool nearby(ContactVector a,ContactVector b){return std::abs(a.x-b.x)<16&&std::abs(a.y-b.y)<16&&std::abs(a.z-b.z)<16;}
 bool cursorReady(const CommandMarkers& m)const{return known&&previous.enabled&&current.enabled&&m.enabled&&previous.visible&&current.visible&&m.cursorVisible&&previous.mode==current.mode&&m.mode==current.mode&&previous.target==current.target&&equal(m.point,current.point)&&nearby(previous.point,current.point)&&m.cursorMotion.yaw==current.motion.yaw&&m.cursorMotion.scale==current.motion.scale;}
 static ContactVector blend(ContactVector a,ContactVector b,double alpha){return a+(b-a)*std::clamp(alpha,0.0,1.0);}
 ContactVector point(const CommandMarkers& m,double alpha)const{return cursorReady(m)?blend(previous.point,current.point,alpha):m.point;}
 CommandCursorMotion motion(const CommandMarkers& m,double alpha)const{auto out=m.cursorMotion;if(cursorReady(m)){const double t=std::clamp(alpha,0.0,1.0);out.yaw=(previous.motion.yaw+int(std::lround(partAngularSigned(current.motion.yaw-previous.motion.yaw)*t)))&4095;out.scale=int(std::lround(previous.motion.scale+(current.motion.scale-previous.motion.scale)*t));}return out;}
 std::vector<std::pair<double,SceneryInstance>> instances(const CommandMarkers& m,double alpha)const{
  auto out=m.instances();if(!known)return out;auto shift=[&](auto& item,ContactVector from,ContactVector to){const auto delta=to-from;item.second.x+=int(std::lround((delta.x-delta.z)*24));item.second.y+=int(std::lround((delta.x+delta.z)*12-delta.y*(6*7.9289566e-05*65536)));item.first+=(delta.x+delta.z)*156+delta.y*128;};
  for(auto& item:out){if(item.second.sprite==m.slots[0]&&cursorReady(m)){shift(item,current.point,blend(previous.point,current.point,alpha));continue;}if(!previous.enabled||!current.enabled||previous.ringOwner!=current.ringOwner||m.previousHover!=current.ringOwner)continue;for(int i=0;i<std::min(previous.ringCount,current.ringCount);i++)if(item.second.sprite==m.slots[i+1]&&equal(m.ringPoints[i],current.rings[i])&&nearby(previous.rings[i],current.rings[i])){shift(item,current.rings[i],blend(previous.rings[i],current.rings[i],alpha));break;}}
  return out;
 }
};
void commandMarkerRenderTests(CommandMarkers& source){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};CommandMarkers m(source.physics,source.data);Scenery scene;m.install(scene);m.enabled=true;m.setCursor(0x4011,{20,2,20});m.cursorMotion.yaw=4090;m.cursorMotion.scale=65536;m.update(scene);MarkerRenderMotion history;const auto before=MarkerRenderMotion::capture(m,1);m.point.x=21;m.cursorMotion.yaw=10;m.cursorMotion.scale=49152;const auto after=MarkerRenderMotion::capture(m,1);history.tick(before,after);
 for(double alpha:{0.0,.25,.5,.75,1.0}){const auto draw=history.motion(m,alpha);m.update(scene,0,0,&draw);const auto raw=m.instances(),smooth=history.instances(m,alpha);check(smooth.size()==1&&smooth[0].second.x==raw[0].second.x+int(std::lround((alpha-1)*24))&&smooth[0].second.y==raw[0].second.y+int(std::lround((alpha-1)*12)),"Context marker renders intermediate positions using the current mesh origin");const auto ground=history.point(m,alpha);check(ground.x==20+alpha&&ground.y==2&&ground.z==20,"Selection uses the exact same interpolated ground marker point as the displayed arrows");check(smooth[0].first==raw[0].first+(alpha-1)*156,"Smoothed marker depth joins ordinary world sorting");check(draw.yaw==((4090+int(std::lround(16*alpha)))&4095)&&draw.scale==int(std::lround(65536-16384*alpha)),"Marker spin takes the short wraparound and pulse scale interpolates");}
 check(m.point.x==21&&m.cursorMotion.yaw==10&&m.cursorMotion.scale==49152&&m.flash==-1,"Presentation leaves targeting, spin clock and click feedback authoritative");auto changed=after;changed.target=2;history.tick(before,changed);check(!history.cursorReady(m)&&history.motion(m,.5).yaw==10,"A different target cannot inherit marker motion history");history.tick(before,after);m.cursorVisible=false;check(!history.cursorReady(m)&&history.instances(m,.5).empty(),"Hidden marker disappears immediately without stale presentation");m.cursorVisible=true;auto hidden=before;hidden.visible=false;history.tick(hidden,after);check(!history.cursorReady(m),"Newly visible marker starts at its true location");auto mode=before;mode.mode=0x400f;history.tick(mode,after);check(!history.cursorReady(m),"Interaction mode changes snap");history.tick(before,after);m.point.x=100;check(!history.cursorReady(m),"Marker teleport or external relocation refuses stale history");m.point=after.point;
 m.previousHover=3;m.ringCount=1;m.ringPoints[0]={20,2,20};const auto ringBefore=MarkerRenderMotion::capture(m,1);m.ringPoints[0].x=21;const auto ringAfter=MarkerRenderMotion::capture(m,1);history.tick(ringBefore,ringAfter);m.update(scene);const auto raw=m.instances(),smooth=history.instances(m,.5);check(smooth[1].second.x==raw[1].second.x-12&&smooth[1].second.y==raw[1].second.y-6,"Range marker points interpolate in world space");auto other=ringBefore;other.ringOwner=4;history.tick(other,ringAfter);check(history.instances(m,.5)[1].second.x==raw[1].second.x,"Changed range owner snaps the ring");history.reset();check(history.motion(m,.5).yaw==m.cursorMotion.yaw&&history.instances(m,.5)[1].second.x==raw[1].second.x,"Pause/focus reset returns exact cursor and ring poses");std::cout<<checks<<" shared cursor/marker presentation checks passed\n";
}
void commandMarkerTests(CommandMarkers& markers){
 int checks=0;auto check=[&](bool value,const char* name){checks++;if(!value)throw std::runtime_error(name);};auto& c=markers.physics.c;Scenery scene;c.reset();markers.install(scene);
 {
  const auto& terrain=markers.physics.world;const ContactVector body{20,10,20};const std::array<int,6> bounds{-65536,65536,-65536,65536,-65536,65536};
  std::vector<BodyTargetCandidate> candidates;
  auto target=[&](){return BodyTargetQuery::find(body,bounds,candidates,terrain);};
  check(target().kind==0&&target().point.y==terrain.height(20,20)/65536.0,"Body context falls back to terrain at body XZ");
  for(int type:{1,0x13,10,11,3})check(!BodyTargetQuery::entityEligible(4,type),"Original context excludes non-target entity types");
  check(!BodyTargetQuery::entityEligible(0,0)&&!BodyTargetQuery::entityEligible(4,0,2)&&BodyTargetQuery::entityEligible(4,0,13),"Original context requires enabled flag and accepted parent type");
  candidates.push_back({1,7,{21.25,-40,20},{21.25,-39,20},65536,true});check(target().id==7,"Context uses sum of squared radii and no height restriction");
  candidates[0].position.x=21.5;check(target().kind==0,"Context does not substitute summed-radius overlap");
  candidates[0].position.x=21; candidates.push_back({1,8,{21,30,20},{21,31,20},65536,true});check(target().id==7,"Entity registry order resolves equal distance");
  candidates.push_back({2,9,{20.5,0,20.5},{20.5,4,20.5},0,true});check(target().kind==2&&target().id==9,"Closer scenery wins against entity");
  candidates[0].position={20.5,0,20.5};check(target().kind==2,"Scenery wins equal entity/scenery distance");
  candidates[0].position={20,0,20};check(target().id==7&&target().point.y==-39,"Entity point remains distinct from proximity center");
  candidates[0].eligible=false;check(target().id==9,"Disabled candidate is skipped without changing other target identities");
  candidates={{2,1,{21,0,20},{21,0,20},0,true}};check(target().kind==0,"Scenery radius boundary is strict");
  candidates={{1,1,{1e20,0,20},{},65536,true}};check(target().kind==0,"Invalid context coordinates cannot overflow fixed-point conversion");
  int squared=0;check(!BodyTargetQuery::square(INT32_MAX,squared),"Unsupported context square overflow is rejected");
  check(BodyTargetQuery::radius({-65536,131072,-9*65536,9*65536,-3*65536,65536})==3*65536,"Context radius excludes vertical bounds");
 }
 check(markers.instances().empty(),"Command markers begin hidden");
 {
  CommandCursorMotion motion;constexpr int scales[]={32768,45261,55867,62983,65535,63136,56150,45632,33170};for(int i=0;i<9;i++){motion.step(1,markers.data.sine);check(motion.yaw==(i+1)*136&&motion.scale==scales[i]&&motion.phase==(i<8?(i+1)*255:247),"Original selection cursor spins136 units and follows the pinned half-wave scale/phase");}
  motion={};motion.step(6,markers.data.sine);check(motion.yaw==113&&motion.scale==49152&&motion.phase==255,"Alternate cursor contexts rotate113 units with three-quarter-unit minimum size");motion.step(7,markers.data.sine);check(motion.yaw==226&&motion.scale==61645,"Changing cursor context preserves its original shared pulse phase and accumulated heading");motion={};motion.step(0,markers.data.sine);check(motion.matrix(markers.data.sine)[1][1]==32768,"Cursor scale enters the original fixed coefficient matrix");motion.phase=3072;motion.step(0,markers.data.sine);check(motion.scale==65536,"Negative half-wave uses signed arithmetic before absolute size");
 }
 const auto original=markers.data.meshes.parts;
 for(int selector=0x400e;selector<=0x4015;selector++){
  markers.setCursor(selector,{10,2,12});const auto& sequence=markers.data.sequences.at(selector-0x400e);check(markers.frame==0&&markers.cursorModel()==sequence.frames[0][0],"Original cursor context starts its source mesh");
  int ticks=0;for(const auto& frame:sequence.frames)ticks+=frame[1]&63;
  for(int tick=0;tick<ticks;tick++){markers.step();markers.update(scene);check(markers.instances().size()==1,"Cursor remains a single world mesh");}
  check(markers.frame==0&&markers.dwell==(sequence.frames[0][1]&63),"Original cursor model animation loops with source dwell");
 }
 check(markers.data.sequences[4].frames==std::vector<std::array<int,2>>{{670,4},{671,1},{672,1},{673,1},{674,1},{675,6},{674,1},{673,1},{672,1},{671,1}}&&markers.data.sequences[5].frames==std::vector<std::array<int,2>>{{673,250}},"Ctrl object target animates through ten source meshes while ordinary enemy target retains one mesh");
 CommandCursorMotion objectTarget,enemyTarget;for(int tick=0;tick<9;tick++){objectTarget.step(4,markers.data.sine);enemyTarget.step(5,markers.data.sine);check(objectTarget.phase==enemyTarget.phase&&objectTarget.yaw==enemyTarget.yaw&&objectTarget.scale==enemyTarget.scale,"Both red target contexts share the same original size and rotation clock");}
 markers.setCursor(0x400f,{10,2,12});markers.update(scene);const auto before=markers.instances()[0].second;markers.setCursor(0x400f,{11,3,12});markers.update(scene);const auto after=markers.instances()[0].second;check(after.x-before.x==24&&after.y!=before.y,"Original cursor model follows translated world position");
 check(markers.cursorModel()==663,"Friendly tank cursor uses original large mesh663");markers.setCursor(0x4011,{10,0,10});check(markers.cursorModel()==664,"Terrain order cursor uses original small mesh664");
 markers.setCursor(0x4012,{10,0,10});check(markers.cursorColor()==markers.data.colors[1],"Original attack cursor starts red before any command feedback");markers.click();check(markers.flash==0,"A command marks feedback pending before the original same-visit phase");markers.stepFeedback();check(markers.flash==1&&markers.cursorColor()==markers.data.colors[3],"Original same-visit feedback advances zero index before its first draw");for(int tick=2;tick<12;tick++){const int phase=markers.flash;markers.click();check(markers.flash==phase,"Repeated attack click cannot rewind original running feedback");markers.step();check(markers.flash==phase,"Model and ring phase cannot advance the separate post-command feedback clock");markers.stepFeedback();check(markers.flash==tick&&markers.cursorColor()==markers.data.colors[2+tick],"Original feedback retains its green white green palette order");}markers.click();markers.stepFeedback();check(markers.flash==-1&&markers.cursorColor()==markers.data.colors[1],"Command on the terminal visit finishes existing feedback and restores attack red");markers.click();markers.stepFeedback();check(markers.flash==1,"A later command starts fresh feedback after the previous sequence finishes");for(int tick=0;tick<11;tick++)markers.stepFeedback();
 const int hiddenMode=markers.mode,hiddenYaw=markers.cursorMotion.yaw;markers.setCursor(-1,{});markers.setHover(0);markers.step();markers.update(scene);check(markers.mode==hiddenMode&&markers.cursorMotion.yaw==((hiddenYaw+136)&4095),"Hiding the cursor preserves its animation context and continues original effect rotation");check(markers.ringCount==0&&markers.instances().empty(),"Bare tracks have no invented weapon range ring");
 check(c.demo(),"Weapon range fixture assembly");markers.setHover(0);markers.step();markers.update(scene);const auto ranges=markers.weaponRange(0);check(ranges[1]>0&&markers.ringCount==40,"Armed tank produces forty weapon range lights");check(markers.instances().size()==40,"Range lights join world depth sorting");const auto& light=markers.images[1].sprite;auto expectedLight=markers.data.rangeLight.pixels;for(auto& color:expectedLight)if(color)color=markers.data.shade[24*256+color];check(light.width==64&&light.height==57&&light.pixels==expectedLight&&light.paletteBlend==&markers.data.blend&&markers.images[1].x==-32&&markers.images[1].y==-28,"Original aliased range sprite uses ambient16 plus hover8 and native6009 blending");
 int rangeWeapon=-1;for(int id:c.stacks[0])if(c.pieces[id].kind==2)rangeWeapon=c.pieces[id].variant;check(rangeWeapon>=0,"Range fixture retains a mounted weapon");const auto savedRange=markers.data.ranges[rangeWeapon];auto radius=[&](){const auto& p=markers.ringPoints[0];return std::hypot(p.x-markers.ringOrigin.x,p.z-markers.ringOrigin.z);};markers.data.ranges[rangeWeapon]={0,8*65536};markers.pulse=0;markers.step();const double fixedA=radius();markers.pulse=1024;markers.step();const double fixedB=radius();check(std::abs(fixedA-fixedB)<.001&&std::abs(fixedA-8)<.001,"Zero-minimum pebble range stays at its maximum while orbiting");markers.data.ranges[rangeWeapon]={2*65536,8*65536};markers.pulse=0;markers.step();const double arcedA=radius();markers.pulse=1024;markers.step();const double arcedB=radius();check(arcedB-arcedA>2.9,"Positive-minimum catapult range pulses between its minimum and maximum");markers.data.ranges[rangeWeapon]=savedRange;
 for(int style=0;style<6;style++){markers.setSelected(2,style);const auto pose=c.pose(2);markers.update(scene,c.focus(2)[0]-W/2,pose.y-H/2);check(markers.selection.instances.size()==1&&markers.selection.instances[0].sprite==style&&markers.selection.instances[0].x==c.focus(2)[0]-16&&markers.selection.instances[0].y==pose.y-32,"Original selected radar marker uses its source style and current bounds");}markers.setSelected(-1);markers.update(scene);check(markers.selection.instances.empty(),"Deselection clears original selected radar marker");
 const auto first=markers.ringPoints;markers.step();check(markers.ringPoints[0].x!=first[0].x||markers.ringPoints[0].z!=first[0].z,"Range lights orbit");
 for(const auto& point:markers.ringPoints){const double edge=markers.physics.world.dimension-1-1.0/65536;check(std::abs(point.y-markers.physics.world.height(std::clamp(point.x,0.0,edge),std::clamp(point.z,0.0,edge))/65536.0-.5)<1e-9,"Original range triangles follow terrain plus half-unit clearance");}
 markers.setHover(-1);for(int tick=0;tick<24;tick++)markers.step();check(markers.ringShade== -16&&markers.ringCount==0,"Range triangles fade and hide after hover ends");
 bool unchanged=true;for(size_t i=0;i<original.size();i++)for(size_t f=0;f<original[i].faces.size();f++)unchanged=unchanged&&original[i].faces[f].color==markers.data.meshes.parts[i].faces[f].color;check(unchanged,"Cursor recoloring preserves source meshes");
 markers.reset();check(markers.instances().empty()&&markers.mode==-1&&markers.flash==-1&&markers.previousHover==-1,"Reset clears all command visual state");markers.enabled=false;markers.step();check(markers.instances().empty(),"Disabled inspection modes show no command markers");c.reset();std::cout<<checks<<" native command marker checks passed\n";
}
