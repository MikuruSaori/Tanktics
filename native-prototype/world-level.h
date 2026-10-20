#pragma once
// Shared level data/renderer adapter. The preview deliberately has no Training VM
// and cannot award progress or issue simulation commands to unverified entities.
struct LevelDefinition {int index,dimension;std::string name;};
LevelDefinition levelDefinition(const std::string& selector){
 if(selector=="L:0")return {0,127,"stoneage1-content"};
 if(selector=="L:24")return {24,63,"training1"};
 throw std::runtime_error("Unsupported original level selector");
}
std::vector<uint8_t> levelBytes(const std::string& name,const std::string& suffix){
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/"+name+suffix,std::ios::binary);
 if(!f)throw std::runtime_error("Missing prepared level asset: "+name+suffix);
 return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});
}
struct LevelEntity {
 int role,parent,owner,model,mesh;std::array<int32_t,3> source;int mode;std::array<int,3> angles;
 uint32_t flags;int state,kind,subtype,offset,members,production,sprite;
};
struct LevelData {int index=0,dimension=0,meshCount=0,sceneryCount=0,supportedWater=0,omittedWater=0;std::vector<LevelEntity> entities;std::vector<std::array<int,3>> unresolved;};
LevelData decodeLevelData(const std::vector<uint8_t>& b,const LevelDefinition& def){
 if(b.size()<40||std::memcmp(b.data(),"TNLD",4)||le32(b.data()+4)!=2)throw std::runtime_error("Invalid original level header");
 const uint32_t count=le32(b.data()+16),meshes=le32(b.data()+20),unknown=le32(b.data()+24);
 if(le32(b.data()+8)!=uint32_t(def.index)||le32(b.data()+12)!=uint32_t(def.dimension)||count>2048||!meshes||meshes>980||unknown>19||le32(b.data()+28)>512||le32(b.data()+32)>255||le32(b.data()+36)>255||b.size()!=40+size_t(count)*80+size_t(unknown)*12)throw std::runtime_error("Level identity/count mismatch");
 LevelData d;d.index=def.index;d.dimension=def.dimension;d.meshCount=int(meshes);d.sceneryCount=int(le32(b.data()+28));d.supportedWater=int(le32(b.data()+32));d.omittedWater=int(le32(b.data()+36));size_t p=40;
 for(uint32_t i=0;i<count;i++,p+=80){int32_t v[20];for(int j=0;j<20;j++)v[j]=int32_t(le32(b.data()+p+j*4));
  if(v[0]<1||v[0]>11||v[1]<-1||v[1]>=int(i)||v[2]<-2||v[2]>5||v[3]<-1||v[3]>=980||v[4]<-1||v[4]>=int(meshes)||v[8]<0||v[8]>6||v[16]<0||v[17]<0||v[17]>10||v[18]<0||v[18]>128||v[19]<-1||v[19]>=215)throw std::runtime_error("Invalid level entity");
  if((v[0]==3&&(v[1]<0||d.entities[v[1]].role!=2))||(v[0]==7&&v[1]<0))throw std::runtime_error("Invalid level entity parent");
  if((v[3]<0)!=(v[4]<0&&v[19]<0)||(v[19]>=0&&(v[0]!=11||v[4]>=0)))throw std::runtime_error("Invalid entity artwork binding");
  d.entities.push_back({v[0],v[1],v[2],v[3],v[4],{v[5],v[6],v[7]},v[8],{v[9],v[10],v[11]},uint32_t(v[12]),v[13],v[14],v[15],v[16],v[17],v[18],v[19]});
 }
 for(uint32_t i=0;i<unknown;i++,p+=12){int reader=int(le32(b.data()+p)),n=int(le32(b.data()+p+4)),stride=int(le32(b.data()+p+8));if(reader<0x400000||reader>0x500000||n<=0||n>65535||stride<1||stride>552)throw std::runtime_error("Invalid unresolved entity group");d.unresolved.push_back({reader,n,stride});}
 for(size_t i=0;i<d.entities.size();i++)if(d.entities[i].role==2){int n=0;for(const auto& e:d.entities)if(e.role==3&&e.parent==int(i))++n;if(n!=d.entities[i].members)throw std::runtime_error("Incomplete tank member stream");}
 return d;
}
std::vector<Water> decodeWaterLayers(const std::vector<uint8_t>& b,const World& world){
 if(b.size()<12||std::memcmp(b.data(),"TNWL",4)||le32(b.data()+4)!=1||le32(b.data()+8)<1||le32(b.data()+8)>2)throw std::runtime_error("Invalid water layer header");
 std::vector<Water> layers;size_t p=12;for(uint32_t i=0;i<le32(b.data()+8);i++){if(b.size()-p<8)throw std::runtime_error("Truncated water layer");const uint32_t type=le32(b.data()+p),length=le32(b.data()+p+4);p+=8;if(length>b.size()-p)throw std::runtime_error("Invalid water layer length");Water w=decodeWater(std::vector<uint8_t>(b.begin()+p,b.begin()+p+length),world.w,world.h);if(uint32_t(w.type)!=type||std::any_of(layers.begin(),layers.end(),[&](const Water& a){return a.type==w.type;}))throw std::runtime_error("Water layer material mismatch");layers.push_back(std::move(w));p+=length;}
 if(p!=b.size())throw std::runtime_error("Trailing water layer bytes");return layers;
}
struct LoadedLevel {
 struct GeneratedOrigin {int factory,queue;uint64_t serial;FactoryOrder order;};
 std::vector<GeneratedOrigin> generated;
 std::vector<ScenePowerup> scenePowerups;
 PowerupArtwork powerupArtwork;int powerupSpriteBase=-1;uint64_t powerupTicks=0;
 LevelDefinition def;World world;std::vector<Water> waters;Scenery scene;LevelData data;PartMeshes meshes;
 std::vector<int> entityAt;std::vector<SceneryInstance> poses;std::vector<int> focusable;
 std::vector<std::pair<double,std::pair<SceneryInstance,int>>> staticScene;
 Components components;std::vector<int> sourceIndices,entityToPiece,entityToGroup,componentMeshes;ContactWorld contact;ActivationSetup activationSetup{};EntityActivation activation;
 explicit LoadedLevel(const std::string& selector):def(levelDefinition(selector)),world(load(def.name)),waters(decodeWaterLayers(levelBytes(def.name,"-water-layers.bin"),world)),scene(loadScenery(world,def.name)),data(decodeLevelData(levelBytes(def.name,"-level.bin"),def)),meshes(decodePartMeshes(levelBytes(def.name,"-meshes.bin"),data.meshCount)){
  size_t waterRegions=0;for(const auto& w:waters){if(w.dimension!=def.dimension)throw std::runtime_error("Mixed water dimensions");waterRegions+=w.focus.size();}
  if(world.w!=def.dimension*48+96||world.h!=def.dimension*24+282||scene.instances.size()!=size_t(data.sceneryCount)||waterRegions!=size_t(data.supportedWater))throw std::runtime_error("Mixed level assets");
  if(def.index==0)appendScenePowerups();
  const Scenery sprites=decodeScenery(levelBytes(def.name,"-sprites.bin"),world.w,world.h);
  std::vector<std::pair<double,std::pair<SceneryInstance,int>>> order;
  for(const auto& o:scene.instances)order.push_back({double(o.y+scene.sprites[o.sprite].height/2),{o,-1}});
  // Restore the same original view-Z used by scenery preparation from its
  // retained placement depths, rather than mixing screen-Y with object depth.
  const auto depths=levelBytes(def.name,"-scenery-depths.bin");if(depths.size()!=scene.instances.size()*8)throw std::runtime_error("Invalid level scenery depths");
  for(size_t i=0;i<order.size();i++){double z;std::memcpy(&z,depths.data()+i*8,8);if(!std::isfinite(z))throw std::runtime_error("Invalid scenery depth");order[i].first=z;}
  std::vector<double> top(data.entities.size(),0);std::vector<bool> first(data.entities.size(),true);poses.resize(data.entities.size(),{0,0,-1});
  entityToPiece.assign(data.entities.size(),-1);entityToGroup.assign(data.entities.size(),-1);components.dimension=def.dimension;
  for(size_t i=0;i<data.entities.size();i++){const auto& e=data.entities[i];if(e.mesh<0&&e.sprite<0)continue;if(e.mesh>=0&&meshes.parts[e.mesh].model!=e.model)throw std::runtime_error("Level model identity mismatch");
   if(e.role==12){if(powerupSpriteBase<0){powerupSpriteBase=int(scene.sprites.size());scene.sprites.insert(scene.sprites.end(),powerupArtwork.art.sprites.begin(),powerupArtwork.art.sprites.end());}const auto pose=powerupPose(e.subtype,{e.source[0]/65536.0,e.source[1]/65536.0,e.source[2]/65536.0},0);poses[i]=pose;order.push_back({(e.source[0]/65536.0+e.source[2]/65536.0)*156+e.source[1]/65536.0*128,{pose,int(i)}});focusable.push_back(int(i));continue;}
   if(e.mode!=0&&e.mode!=2)throw std::runtime_error("Unrecovered entity rotation mode");std::array<double,3> pos{e.source[0]/65536.0,e.source[1]/65536.0,e.source[2]/65536.0};auto a=e.angles;int target=int(i);double stackOffset=0;
   if(e.parent>=0){const auto& root=data.entities[e.parent];target=e.parent;double localY=pos[1];
    if(e.role==3){double lo=1e9,hi=-1e9;for(const auto& v:meshes.parts[e.mesh].vertices){lo=std::min(lo,v.y);hi=std::max(hi,v.y);}localY=first[e.parent]?0:top[e.parent]-lo;top[e.parent]=localY+hi;first[e.parent]=false;pos={0,localY,0};}
    if(e.role==3)stackOffset=localY;const auto r=transformPartVector(pos[0],pos[1],pos[2],root.angles[0],root.angles[1],root.angles[2]);for(int axis=0;axis<3;axis++)pos[axis]=root.source[axis]/65536.0+r[axis];a=root.angles;
   }
   PartMeshImage im;if(e.sprite>=0){if(size_t(e.sprite)>=sprites.sprites.size())throw std::runtime_error("Invalid level sprite reference");im.sprite=sprites.sprites[e.sprite];im.x=-im.sprite.width/2;im.y=-(im.sprite.height+1)/2;}else im=rasterPartMesh(meshes,e.mesh,a[0],a[1],a[2],{1,1,1},false,512);const int sprite=int(scene.sprites.size());scene.sprites.push_back(std::move(im.sprite));
   const double cx=(pos[0]-pos[2])*24+(def.dimension-1)*24+48,cy=(pos[0]+pos[2])*12+234-pos[1]*(6*7.9289566e-05*65536);
   const int x=int(e.sprite>=0?std::trunc(cx):std::floor(cx))+im.x,y=int(e.sprite>=0?std::trunc(cy):std::floor(cy))+im.y;
   poses[i]={x,y,sprite};order.push_back({(pos[0]+pos[2])*156+pos[1]*128,{{x,y,sprite},target}});
   if(e.role==1||e.role==3){
    TankPiece p{};p.sourceX=int(std::lround(pos[0]*65536));p.sourceY=int(std::lround(pos[1]*65536));p.sourceZ=int(std::lround(pos[2]*65536));p.x=int(std::floor(pos[0]));p.z=int(std::floor(pos[2]));p.offsetX=pos[0]-p.x;p.offsetZ=pos[2]-p.z;p.y=pos[1];p.yaw=a[1];p.kind=e.kind;p.variant=e.subtype;p.model=e.model;p.stackOffsetY=stackOffset;
    const auto& vertices=meshes.parts[e.mesh].vertices;double lo=1e9,hi=-1e9;for(const auto& v:vertices){lo=std::min(lo,v.y);hi=std::max(hi,v.y);}p.minY=int(std::lround(lo*65536));p.maxY=int(std::lround(hi*65536));p.collisionMinY=p.minY;
    // The bridge starts with the accepted cached pose, not a new activation or
    // physics decision. Original flags/state/owner remain in LevelData.
    p.frames.assign(16,{sprite,x,y});const int id=int(components.pieces.size());p.group=e.parent<0?id:entityToGroup.at(e.parent);if(p.group<0)p.group=id;
    entityToGroup[target]=p.group;entityToPiece[i]=id;components.pieces.push_back(p);components.stacks.emplace_back();components.stacks[p.group].push_back(id);sourceIndices.push_back(int(i));componentMeshes.push_back(e.mesh);
   }
   if(std::find(focusable.begin(),focusable.end(),target)==focusable.end())focusable.push_back(target);
  }
  components.ground.reserve(def.dimension*def.dimension);
  for(int x=0;x<def.dimension;x++)for(int z=0;z<def.dimension;z++)components.ground.push_back(0);
  for(const auto& o:order)if(o.second.second<0||entityToGroup[o.second.second]<0)staticScene.push_back(o);
  std::stable_sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a.first<b.first;});scene.instances.clear();for(const auto& o:order){scene.instances.push_back(o.second.first);entityAt.push_back(o.second.second);}
  components.artwork.sprites=scene.sprites;
  if(def.index==0)components.renderPose=[this](int id,SceneryInstance& pose){const auto& p=components.pieces.at(id);if(p.entityType!=20)return false;pose=powerupPose(p.variant,{p.x+p.offsetX,p.y,p.z+p.offsetZ},p.animationBirth);return true;};
  if(def.index==0){contact=decodeContact(levelBytes(def.name,"-contact.bin"));
   if(contact.levelIndex!=def.index||contact.dimension!=def.dimension||contact.parts.size()!=sourceIndices.size()||contact.sourceParts.size()!=sourceIndices.size())throw std::runtime_error("Mixed level contact data");
   for(size_t id=0;id<sourceIndices.size();id++){const int entity=sourceIndices[id];const auto& e=data.entities[entity];const std::array<int,6> expected{{entity,e.parent,e.owner,e.state,e.offset,e.model}};if(contact.sourceParts[id]!=expected||contact.parts[id].flags!=e.flags)throw std::runtime_error("Mixed level contact component binding");}
   for(size_t id=0;id<contact.sourceObstacles.size();id++){
    const auto& binding=contact.sourceObstacles[id];const auto& obstacle=contact.obstacles[id];
    if(binding[0]==0){if(binding[1]>=data.sceneryCount)throw std::runtime_error("Mixed scenery contact identity");continue;}
    if(binding[0]==2){if(std::none_of(data.unresolved.begin(),data.unresolved.end(),[&](const auto& g){return g[0]==binding[2];}))throw std::runtime_error("Mixed original reader contact identity");continue;}
    if(binding[1]>=int(data.entities.size()))throw std::runtime_error("Mixed scene contact identity");const auto& e=data.entities[binding[1]];
    if(binding[2]!=e.offset)throw std::runtime_error("Mixed scene contact source offset");
    if(binding[0]==3){if(e.role!=5||std::none_of(data.entities.begin(),data.entities.end(),[&](const auto& child){return child.role==8&&child.offset==e.offset&&child.model==binding[3]&&child.source==obstacle.position;}))throw std::runtime_error("Mixed satellite contact identity");continue;}
    const bool structure=e.role==5||e.role==6;
    if(obstacle.position!=e.source||obstacle.yaw!=(e.angles[1]&4095)||(!structure&&binding[3]!=e.model)||!((e.role==9&&((e.subtype==0&&obstacle.kind==5)||(e.subtype==4&&obstacle.kind==6)))||(e.role==10&&obstacle.kind==6)||(e.role==11&&obstacle.kind==3)||(structure&&obstacle.kind==7)))throw std::runtime_error("Mixed scene contact binding");
    if((e.role==11||(e.role==9&&e.subtype==0))&&obstacle.flags!=e.flags)throw std::runtime_error("Mixed saved collision flags");
   }
   if(contact.runtimePartFlags.size()!=sourceIndices.size())throw std::runtime_error("Missing runtime component flags");
   for(size_t id=0;id<sourceIndices.size();id++){const auto& e=data.entities[sourceIndices[id]];const uint32_t common=(0x40069c0fu&0xfff9ffbfu)|0x2080u,expected=e.role==1?e.flags:e.kind==3?common&0xfffbffffu:common|0x2000000u;if(contact.runtimePartFlags[id]!=expected)throw std::runtime_error("Mixed component constructor flags");}
   linkScenePowerups();activationSetup=decodeActivationSetup(levelBytes(def.name,"-activation.bin"),def.index,def.dimension);initializeActivation();
  }
 }
 void appendScenePowerups(){
  powerupArtwork=decodePowerupArtwork(levelBytes("shared","-powerup-art.bin"));
  scenePowerups=decodeScenePowerups(levelBytes(def.name,"-powerups.bin"),def.index,def.dimension);
  const auto raw=std::find_if(data.unresolved.begin(),data.unresolved.end(),[](const auto& g){return g[0]==0x436f60;});if(raw==data.unresolved.end()||raw->at(1)!=int(scenePowerups.size())||raw->at(2)!=84)throw std::runtime_error("Mixed original powerup reader/count");
  const int meshBase=appendPartMeshBank(meshes,decodePartMeshes(levelBytes(def.name,"-powerup-meshes.bin"),int(scenePowerups.size())));
  for(auto& s:scenePowerups){s.mesh+=meshBase;s.source=int(data.entities.size());if(meshes.parts[s.mesh].model!=s.model)throw std::runtime_error("Mixed original powerup model");data.entities.push_back({12,-1,-1,s.model,s.mesh,s.position,s.mode,s.angles,s.savedFlags,s.privateFlags,-1,s.subtype,s.offset,0,0,-1});}data.meshCount=int(meshes.parts.size());
 }
 void linkScenePowerups(){
  for(auto& s:scenePowerups){for(size_t i=0;i<contact.obstacles.size();i++){if(contact.sourceObstacles[i]!=std::array<int,4>{2,s.offset,0x436f60,s.model})continue;if(s.obstacle>=0)throw std::runtime_error("Duplicate source powerup collider");s.obstacle=int(i);const auto& o=contact.obstacles[i];if(o.kind!=8||o.position!=s.position||o.yaw!=s.angles[1]||o.flags!=s.contact.flags||o.mass!=s.contact.mass||o.bounds!=s.contact.bounds)throw std::runtime_error("Mixed source powerup constructor contact");}if(s.obstacle<0)throw std::runtime_error("Missing source powerup collider");}
  data.unresolved.erase(std::remove_if(data.unresolved.begin(),data.unresolved.end(),[](const auto& g){return g[0]==0x436f60;}),data.unresolved.end());
 }
 SceneryInstance powerupPose(int subtype,ContactVector position,uint64_t birth)const{
  const int frame=powerupArtwork.frame(subtype,powerupTicks>=birth?powerupTicks-birth:0);const auto& sprite=powerupArtwork.art.sprites.at(frame);
  return {int(std::trunc((position.x-position.z)*24+(def.dimension-1)*24+48))-sprite.width/2,int(std::trunc((position.x+position.z)*12+234-position.y*(6*7.9289566e-05*65536)))-(sprite.height+1)/2,powerupSpriteBase+frame};
 }
 void initializeActivation(){
  EntityActivation result;const auto drive=loadDrive();
  for(int source:sourceIndices){const auto& e=data.entities[source];const bool attached=e.role==3;
   result.parts.push_back({e.flags,e.state,e.parent,attached?8:e.state,attached?239:255,!attached,!attached});
  }
  for(size_t entity=0;entity<data.entities.size();entity++){const auto& e=data.entities[entity];if(e.role!=2)continue;
   const int group=entityToGroup[entity];const auto stats=tankComposition(components,drive,group);AssemblyActivation runtime;runtime.source=int(entity);runtime.group=group;runtime.initialized=true;runtime.tracks=stats.tracks;runtime.radar=stats.radar;runtime.power=stats.power;runtime.load=stats.load;runtime.ready=stats.active;runtime.health=components.health(group);
   runtime.commandFlags=e.flags|0x40000000u;
   if(stats.radar>=0){runtime.owner=components.pieces[stats.radar].variant;if(runtime.owner<0||size_t(runtime.owner)>=activationSetup.players.size())throw std::runtime_error("Missing assembly owner setup");runtime.control=activationSetup.players[runtime.owner].control;runtime.registered=true;if(runtime.control==2)runtime.commandFlags|=0x80000000u;runtime.radarSpeed=stats.power<stats.load?0:stats.power-stats.load<4?0x38:0x177;}
   result.assemblies.push_back(runtime);
  }
  if(activationSetup.partEras.size()!=sourceIndices.size())throw std::runtime_error("Missing component era bindings; prepare level contacts/setup");
  for(size_t id=0;id<sourceIndices.size();id++){if(activationSetup.partEras[id][0]!=sourceIndices[id])throw std::runtime_error("Mixed component era identity");components.pieces[id].era=activationSetup.partEras[id][1];components.pieces[id].state=result.parts[id].state;}
  for(size_t i=0;i<data.entities.size();i++){const auto& e=data.entities[i];if(e.role!=4)continue;if(e.owner<0||size_t(e.owner)>=activationSetup.players.size())throw std::runtime_error("Missing carrier player setup");const auto& player=activationSetup.players[e.owner];result.carriers.push_back({int(i),e.owner,player.era,player.control,e.source,true});}
  for(int x=0;x<def.dimension;x++)for(int z=0;z<def.dimension;z++)components.ground[x*def.dimension+z]=contact.height(x,z);
  activation=std::move(result);
 }
 // Keep the same component renderer used by Training. Source records and the
 // non-component scene stay immutable; moving artwork and picking share one list.
 void syncComponents(const std::vector<std::pair<double,SceneryInstance>>& extra={},int extraEntity=-1){
  if(!components.meshes)components.installMeshes(meshes,scene,componentMeshes);
  components.updateMeshImages(scene);auto order=staticScene;
  for(auto& item:order){const int source=item.second.second;if(source<0||source>=int(data.entities.size())||data.entities[source].role!=12)continue;const auto& e=data.entities[source];const auto pose=powerupPose(e.subtype,{e.source[0]/65536.0,e.source[1]/65536.0,e.source[2]/65536.0},0);item.second.first=pose;poses[source]=pose;}
  for(size_t id=0;id<components.pieces.size();id++){const auto& p=components.pieces[id];const int source=sourceIndices[id];if(!p.active){poses[source].sprite=-1;continue;}
   const int rootSource=sourceIndices[components.stacks[p.group].front()];const int parent=rootSource<int(data.entities.size())?data.entities[rootSource].parent:-1;const int entity=components.stacks[p.group].size()>1?(parent>=0?parent:rootSource):source;const auto pose=components.pose(int(id));poses[source]=pose;
   order.push_back({(p.x+p.offsetX+p.z+p.offsetZ)*156+p.y*128,{pose,entity}});
  }
  for(const auto& e:extra)order.push_back({e.first,{e.second,extraEntity}});
  std::stable_sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a.first<b.first;});scene.instances.clear();entityAt.clear();
  for(const auto& o:order){scene.instances.push_back(o.second.first);entityAt.push_back(o.second.second);}
 }
 int sourceInspection(int entity)const{return entity>=0&&entity<int(data.entities.size())?entity:-1;}
 int pick(int x,int y)const{for(size_t k=scene.instances.size();k-->0;){const auto& o=scene.instances[k];const auto& s=scene.sprites[o.sprite];int px=x-o.x,py=y-o.y;if(px>=0&&py>=0&&px<s.width&&py<s.height){const size_t at=size_t(py)*s.width+px;if(s.coverage.empty()?s.pixels[at]!=0:s.coverage[at]!=0)return entityAt[k];}}return -1;}
 void focus(Camera& camera,int id)const{const int piece=entityToPiece.at(id),group=piece>=0?components.pieces[piece].group:entityToGroup.at(id);if(group>=0&&!components.stacks[group].empty()){const auto point=components.focus(components.stacks[group].front());camera.x=point[0]-(camera.left+camera.right)/2;camera.y=point[1]-(camera.top+camera.bottom)/2;}else{const auto& p=data.entities.at(id).source;camera.x=(p[0]/65536.0-p[2]/65536.0)*24+(def.dimension-1)*24+48-(camera.left+camera.right)/2;camera.y=(p[0]/65536.0+p[2]/65536.0)*12+234-p[1]/65536.0*(6*7.9289566e-05*65536)-(camera.top+camera.bottom)/2;}camera.move(world,0,0);}
};
// Composition/ownership selection reuses Training's readiness predicate. This
// does not infer original activation flags or start simulation of loaded tanks.
struct LevelTankSelection {
 LoadedLevel& level;DriveData data;Scenery marker;int group=-1,radar=-1;
 explicit LevelTankSelection(LoadedLevel& l):level(l),data(loadDrive()),marker(loadCommandMarkers().selection){}
 bool select(int entity){
  if(entity<0||size_t(entity)>=level.data.entities.size())return false;const auto& source=level.data.entities[entity];
  if(source.role!=2||source.owner!=0)return false;const int g=level.entityToGroup[entity];const auto stats=tankStats(level.components,data,g);
  if(!stats.active||!level.activation.playerOrders(g,0))return false;group=g;radar=stats.radar;return true;
 }
 void update(int x,int y,int rank=0){componentSelection(marker,level.components,radar,rank,x,y);}
 bool pointer(float x,float y,const Camera& camera){return x>=0&&x<W&&y>=52&&y<H&&select(level.pick(int(camera.x)+int(x),int(camera.y)+int(y)));}
};
ContactWorld levelDriveContacts(const LoadedLevel& level){
 auto world=level.contact;
 if(world.missingObstacles||world.unverifiedActivation||world.sourceObstacles.size()!=world.obstacles.size()||world.runtimePartFlags.size()!=level.components.pieces.size()||level.activation.parts.size()!=level.components.pieces.size()||level.activation.assemblies.empty())throw std::runtime_error("Level is not prepared for bounded land driving");
 // The prepared package remains inert. This boundary installs constructor
 // flags and grants only the supported land-driving scope, with anchored scene
 // objects and source assemblies outside the explicitly ordered actor set.
 for(size_t id=0;id<world.parts.size();id++)world.parts[id].flags=world.runtimePartFlags[id];
 world.simulationReady=true;return world;
}
// 496000: recycling is independent of current health, owner and part kind.
// Only the resource family/subtypes already adapted to native bodies are used.
int recyclingValue(const TankPiece& part,int factoryEra){if(factoryEra<0||factoryEra>4)return -1;if(part.entityType==0)return part.era<0||part.era>5?-1:1+int(part.era!=factoryEra);if(part.entityType==9)return part.variant==0?2:part.variant==4?6:-1;return -1;}
struct FactoryRuntime : FactoryProduction {FactoryHealth health;std::array<int,3> healthSources{{-1,-1,-1}};int source=-1,owner=-1,era=-1,obstacle=-1,intakeSource=-1,baseSource=-1,baseYaw=0,outputObstacle=-1,accepted=0;uint64_t dispensed=0;ContactObstacle intake,base;std::string status;};
struct LevelSimulation {
 LoadedLevel& level;Interactions interactions;TrainingProgram emptyProgram;TrainingSession controls;
 ContactPhysics physics;Crane carrier;TankDrive drive;BirdMagnet bird;EntityActivation activation;CarrierActivation playerCarrier;
 CarrierInputTables carrierInputTables=loadCarrierInput();CarrierInputFilter carrierInput;bool relativeActive=false,relativePending=false;int16_t relativeX=0,relativeY=0;
 std::unique_ptr<CommandMarkers> contextMarkers;BodyTarget context;ContactVector cursorPoint;bool physicalControls=false,contextPending=false,contextKnown=false,attackHeld=false,attackPending=false;
 std::vector<uint8_t> ordered,supported;std::vector<int> sceneBodies;
 HealthData healthData=loadHealth();
 ProjectileCatalog projectileData=loadProjectiles();
 std::unique_ptr<SourceCombat> combat;
 std::vector<FactoryRuntime> factories;
 std::vector<FactorySheep> factorySheep;
 std::vector<PowerupRuntime> powerups;
 struct TankRuntime {bool live=false;TankStatus status;};std::vector<TankRuntime> tanks;
 std::vector<FactoryOutput> factoryOutputs;
 explicit LevelSimulation(LoadedLevel& l):level(l),controls(emptyProgram,l.components,interactions),physics(levelDriveContacts(l),l.components,controls,interactions),carrier(l.components,controls,loadCrane(l.world)),drive(physics,carrier,loadDrive()),bird(carrier,loadBirdMeshes()),activation(l.activation),ordered(l.components.pieces.size(),0),supported(ordered.size(),0){
  // The empty compatibility host never runs a Training VM or imports its scene.
  physics.alignmentAtan=&l.meshes.terrainAtan;physics.componentAttraction=true;carrier.physics=&physics;
  const auto found=std::find_if(activation.carriers.begin(),activation.carriers.end(),[](const auto& c){return c.initialized&&c.owner==0&&c.control==0&&c.era==0;});
  if(found==activation.carriers.end())throw std::runtime_error("Supported local carrier initialization unavailable");playerCarrier=*found;
  for(size_t id=0;id<supported.size();id++){const auto& e=l.data.entities[l.sourceIndices[id]];supported[id]=(e.role==1&&(e.owner<0||e.owner==playerCarrier.owner))||(e.parent>=0&&l.data.entities[e.parent].owner==playerCarrier.owner);l.components.pieces[id].collisionMinY=physics.world.parts[id].bounds[2];}
  for(auto& part:l.components.pieces)part.health=initializeComponentHealth(healthData,part.model,part.era,playerCarrier.era,false);
  carrier.eligible=[this](int id){return supported.at(id)&&pickupOwner(level.components.pieces[id].group);};
  sceneBodies.assign(physics.world.obstacles.size(),-1);carrier.findMagnetCandidate=[this](){return magnetCandidate();};
  physics.resourceDynamics=true;
  physics.activateObstacle=[this](const ContactObstacle& obstacle){for(size_t i=0;i<physics.world.obstacles.size();i++)if(&physics.world.obstacles[i]==&obstacle)return registerResource(int(i))>=0;return false;};
  physics.contactOutcome=[this](int a,int b){return powerupContact(a,b)||resourceContact(a,b);};
  initializeFactories();physics.sceneContactOutcome=[this](int id,const ContactSweep& hit,ContactVector movement){return factoryContact(id,hit,movement);};
  carrier.beforeGrab=[this](int id){if(auto* s=worker(id)){detachWorker(*s);s->mode=0x400;}if(auto* p=powerup(id))p->armed=true;};
  physics.anchoredParent=[this](int group)->const ContactObstacle*{if(group<0||group>=int(level.components.stacks.size())||level.components.stacks[group].size()!=1)return nullptr;const auto* s=worker(level.components.stacks[group].front());return s&&s->factory>=0?&physics.world.obstacles[factories[s->factory].obstacle]:nullptr;};
  physics.sceneContactLeaves=[this](int group,std::vector<const ContactObstacle*>& obstacles){
   if(group<0||group>=int(level.components.stacks.size())||level.components.stacks[group].size()!=1)return;const int id=level.components.stacks[group].front();if(!worker(id))return;
   for(auto& f:factories){const auto wrapper=&physics.world.obstacles[f.obstacle];auto it=std::find(obstacles.begin(),obstacles.end(),wrapper);if(it!=obstacles.end()){*it=&f.base;obstacles.push_back(&f.intake);}}
  };
  l.components.allowStack=[this](int id,int group){return supported.at(id)&&supportedGroup(group)&&pickupOwner(group);};
  physics.integrateGroup=[this](int group){if(!supportedGroup(group))return false;if(const auto* s=worker(level.components.stacks[group].front());s&&s->factory>=0)return false;return level.components.stacks[group].size()==1||ordered[group]||physics.states[group].moving;};
  drive.eligible=[this](int group){return supportedGroup(group)&&activation.playerOrders(group,playerCarrier.owner,true,carrier.held>=0&&level.components.pieces[carrier.held].group==group);};drive.enabled=true;
  physics.motionRootFlags=[this](int group){const auto& members=level.components.stacks[group];const int root=members.front();if(members.size()==1)return physics.world.parts[root].flags;uint32_t flags=(0x40069c0fu&0xbfff77ffu)|0x200102u;const auto& tracks=level.components.pieces[root];if(tracks.kind==0&&!(drive.data.tracks.at(tracks.variant).flags&1))flags|=0x80000;return flags;};physics.initializeMotion();
  tanks.resize(l.components.stacks.size());for(size_t group=0;group<tanks.size();group++)tankChanged(int(group),-1);
  l.components.groupChanged=[this](int group,int added){tankChanged(group,added);};
  combat=std::make_unique<SourceCombat>(physics,drive,l.meshes,l.scene,projectileData);
  combat->eligible=[this](int group){return supportedGroup(group)&&drive.eligible(group)&&drive.stats(group).active;};
  combat->payload=[this](int emitter,int type){return projectilePayload(emitter,type);};
  combat->impact=[this](const ProjectilePayload& shot,int target){return projectileHit(shot,target);};
  l.syncComponents();bird.install(l.scene);carrier.x=playerCarrier.sourcePosition[0]/65536.0;carrier.z=playerCarrier.sourcePosition[2]/65536.0;
  // 477000 ignores the saved rotation/Y: body starts at fixed 504480; the
  // carrier meets the nominal body model's lower visual bound.
  double bodyMin=1e20;for(const auto& v:bird.meshes.parts[2].vertices)bodyMin=std::min(bodyMin,v.y);
  carrier.y=504480/65536.0+bodyMin-carrier.art.maxY/65536.0;carrier.visible=true;refresh();
 }
 ~LevelSimulation(){level.components.allowStack={};level.components.groupChanged={};}
 // Wrapper lifetime is distinct from any one member and from radar ownership.
 // Notifications run at topology mutation, including changes between refreshes.
 void tankChanged(int group,int added){
  if(group<0||group>=int(level.components.stacks.size()))return;tanks.resize(level.components.stacks.size());auto& state=tanks[group];
  const auto& members=level.components.stacks[group];if(members.size()<2){state={};return;}
  if(!state.live){state={};state.live=true;}
  if(added>=0)state.status.attached(level.components.pieces[added].kind);
 }
 TankStatus* tankStatus(int group){return group>=0&&group<int(tanks.size())&&tanks[group].live?&tanks[group].status:nullptr;}
 int rankStyle(int group)const{return group>=0&&group<int(tanks.size())&&tanks[group].live?tanks[group].status.rank:0;}
 bool supportedGroup(int group)const{if(group<0||size_t(group)>=level.components.stacks.size()||level.components.stacks[group].empty())return false;for(int id:level.components.stacks[group])if(!supported[id])return false;return true;}
 void initializeFactories(){
  const auto setup=decodeFactorySetup(levelBytes(level.def.name,"-factory.bin"),level.def.index,level.def.dimension);
  for(size_t source=0;source<level.data.entities.size();source++){const auto& e=level.data.entities[source];if(e.role!=5)continue;
   if(e.subtype!=0||e.angles[0]||e.angles[2]||(e.angles[1]&1023))throw std::runtime_error("Unsupported factory initialization");FactoryRuntime f;f.source=int(source);f.owner=e.owner;f.era=e.subtype;
   const auto saved=std::find_if(setup.begin(),setup.end(),[&](const auto& s){return s.source==f.source;});if(saved==setup.end()||saved->offset!=e.offset||saved->owner!=e.owner||saved->era!=e.subtype||saved->orders.size()!=size_t(e.production))throw std::runtime_error("Mixed factory source queue");f.flags=saved->flags;f.orders=saved->orders;
   for(size_t i=0;i<physics.world.sourceObstacles.size();i++)if(physics.world.sourceObstacles[i][0]==1&&physics.world.sourceObstacles[i][1]==int(source)){f.obstacle=int(i);break;}
   for(size_t i=0;i<physics.world.sourceObstacles.size();i++)if(physics.world.sourceObstacles[i][0]==3&&physics.world.sourceObstacles[i][1]==int(source)){f.outputObstacle=int(i);break;}
   for(size_t i=0;i<level.data.entities.size();i++){const auto& child=level.data.entities[i];if(child.role==7&&child.parent==int(source)&&child.model==61){f.intakeSource=int(i);break;}}
   if(f.obstacle<0||f.intakeSource<0||f.outputObstacle<0)throw std::runtime_error("Missing original factory contact children");const auto& child=level.data.entities[f.intakeSource];if(child.source[0]||child.source[2]||child.angles!=std::array<int,3>{0,0,0})throw std::runtime_error("Unsupported factory child transform");
   // 43cec0/476240: original model bounds with recovered XZ clamp. The
   // retained mesh vertices are original fixed-grid data, not sprite bounds.
   f.intake=physics.world.obstacles[f.obstacle];f.intake.position[1]+=child.source[1];f.intake.bounds={-0x18000,0x18000,INT32_MAX,INT32_MIN,-0x18000,0x18000};for(const auto& v:level.meshes.parts.at(child.mesh).vertices){const int y=int(std::lround(v.y*65536));f.intake.bounds[2]=std::min(f.intake.bounds[2],y);f.intake.bounds[3]=std::max(f.intake.bounds[3],y);}if(f.intake.bounds[2]>f.intake.bounds[3])throw std::runtime_error("Missing factory intake geometry");for(size_t i=0;i<level.data.entities.size();i++){const auto& base=level.data.entities[i];if(base.parent!=f.source||base.model!=62)continue;f.baseSource=int(i);f.base=physics.world.obstacles[f.obstacle];for(int axis=0;axis<3;axis++){f.base.bounds[axis*2]=INT32_MAX;f.base.bounds[axis*2+1]=INT32_MIN;}for(const auto& v:level.meshes.parts.at(base.mesh).vertices){const double xyz[3]={v.x,v.y,v.z};for(int axis=0;axis<3;axis++){const int n=int(std::lround(xyz[axis]*65536));f.base.bounds[axis*2]=std::min(f.base.bounds[axis*2],n);f.base.bounds[axis*2+1]=std::max(f.base.bounds[axis*2+1],n);}}break;}if(f.baseSource<0)throw std::runtime_error("Missing factory base identity");factories.push_back(f);
  }
  if(factories.size()!=setup.size())throw std::runtime_error("Unbound factory setup");
  for(auto& f:factories){
   std::array<int,3> models{{61,63,62}};for(size_t i=0;i<level.data.entities.size();i++){const auto& e=level.data.entities[i];const bool attached=e.role==7&&e.parent==f.source,satellite=e.role==8&&e.offset==level.data.entities[f.source].offset&&e.owner==f.owner&&e.source==physics.world.obstacles[f.outputObstacle].position;if(!attached&&!satellite)continue;for(size_t child=0;child<models.size();child++)if(e.model==models[child]&&(child==FactoryHealth::Satellite?satellite:attached)){if(f.healthSources[child]>=0)throw std::runtime_error("Duplicate factory health child");f.healthSources[child]=int(i);}}
   if(std::any_of(f.healthSources.begin(),f.healthSources.end(),[](int source){return source<0;})||f.healthSources[FactoryHealth::Intake]!=f.intakeSource||f.healthSources[FactoryHealth::Base]!=f.baseSource)throw std::runtime_error("Missing factory health provenance");f.health.initialize(healthData,models);
  }
  factoryOutputs=decodeFactoryOutputs(levelBytes(level.def.name,"-factory-outputs.bin"));auto meshes=decodePartMeshes(levelBytes(level.def.name,"-factory-meshes.bin"),int(factoryOutputs.size()));const int meshBase=appendPartMeshBank(level.meshes,std::move(meshes));for(auto& d:factoryOutputs){d.mesh+=meshBase;if(level.meshes.parts[d.mesh].model!=d.model)throw std::runtime_error("Mixed factory model binding");}
 }
 int appendOutput(FactoryRuntime& f,const FactoryOrder& order,int queue){
  const int kind=order[1]==0?order[2]:-1,variant=order[1]==0?order[3]:order[2];auto found=std::find_if(factoryOutputs.begin(),factoryOutputs.end(),[&](const auto& d){return d.type==order[1]&&d.kind==kind&&d.variant==variant;});if(found==factoryOutputs.end())throw std::runtime_error("Unsupported factory output descriptor");auto& d=*found;const auto& outlet=physics.world.obstacles[f.outputObstacle];const double distance=(outlet.bounds[5]-d.contact.bounds[4]+0x8000)/65536.0;const auto forward=transformPartVector(0,0,distance,0,outlet.yaw,0);ContactVector point{outlet.position[0]/65536.0+forward[0],(outlet.position[1]+outlet.bounds[3]-d.contact.bounds[3]-65536)/65536.0,outlet.position[2]/65536.0+forward[2]};
  ContactObstacle probe{0,-1,{0,0,0},0,d.contact.bounds,d.contact.flags,d.contact.mass};bool clear=false;for(int i=0;i<128;i++){probe.position={int(std::lround(point.x*65536)),int(std::lround(point.y*65536)),int(std::lround(point.z*65536))};if(!physics.worldSweep(physics.box(probe),{},-1,true).hit){clear=true;break;}point.y+=2;}if(!clear){f.status="Output has no supported clear pose";return -1;}
  if(d.frames.empty())for(int yaw=0;yaw<4096;yaw+=256){const auto im=rasterPartMesh(level.meshes,d.mesh,0,yaw,0);const int sprite=int(level.scene.sprites.size());level.scene.sprites.push_back(im.sprite);level.components.artwork.sprites.resize(level.scene.sprites.size());level.components.artwork.sprites[sprite]=im.sprite;d.frames.push_back({sprite,im.x,im.y});}
  TankPiece part{};part.animationBirth=level.powerupTicks;part.entityType=d.type;part.kind=d.kind;part.variant=d.variant;part.era=d.era;part.model=d.model;part.state=d.type==0?8|(d.kind?1:0):0;part.assemblyLockTicks=d.type==0&&d.kind?255:0;part.minY=d.minY;part.maxY=d.maxY;part.collisionMinY=d.contact.bounds[2];part.x=int(std::floor(point.x));part.z=int(std::floor(point.z));part.offsetX=point.x-part.x;part.offsetZ=point.z-part.z;part.y=point.y;part.sourceX=int(std::lround(point.x*65536));part.sourceY=int(std::lround(point.y*65536));part.sourceZ=int(std::lround(point.z*65536));part.frames=d.frames;part.health=d.type==0?initializeComponentHealth(healthData,d.model,d.era,playerCarrier.era,false):initializeHealth(healthData,d.model);
  const int id=level.components.appendBody(part,d.mesh,level.scene);physics.appendBody(d.contact);const int entity=int(level.data.entities.size()+level.generated.size());level.generated.push_back({f.source,queue,f.dispensed,order});level.sourceIndices.push_back(entity);level.componentMeshes.push_back(d.mesh);level.entityToPiece.push_back(id);level.entityToGroup.push_back(id);level.poses.push_back({0,0,-1});activation.parts.push_back({0,part.state,-1,part.state,255,true,false});supported.push_back(1);ordered.push_back(0);drive.orders.emplace_back();if(d.type==20)powerups.push_back({id,false});
  physics.random();const int yaw=(outlet.yaw+(physics.random()%3-1)*341)&4095;const auto velocity=transformPartVector(0,0,.5,0,yaw,0);physics.launch(id,{velocity[0],velocity[1],velocity[2]});f.dispensed++;f.status="Dispensed";return id;
 }
 void stepFactories(){for(auto& s:factorySheep)if(s.factory>=0&&!level.components.pieces[s.piece].active)detachWorker(s);for(auto& f:factories){FactoryProduction next=f;const int queue=f.cursor;FactoryOrder order{};if(next.step(order)&&appendOutput(f,order,queue)<0)continue;static_cast<FactoryProduction&>(f)=std::move(next);}}
 PowerupRuntime* powerup(int id){auto it=std::find_if(powerups.begin(),powerups.end(),[id](const auto& p){return p.piece==id;});return it==powerups.end()?nullptr:&*it;}
 void stepPowerups(){
  // Source constructor enables free motion. Promote on nearby attraction or
  // actual contact/selection while preserving untouched source poses elsewhere.
  for(const auto& s:level.scenePowerups){if(!physics.obstacleAlive[s.obstacle]||s.subtype==3||s.subtype==5||s.subtype==6||s.subtype==9)continue;
   for(const auto& tank:activation.assemblies)if(tank.registered&&tank.owner==playerCarrier.owner){const auto delta=physics.position(level.components.stacks[tank.group].front())-ContactVector{s.position[0]/65536.0,s.position[1]/65536.0,s.position[2]/65536.0};const int distance=powerupDistance(delta);if(distance>0&&distance<0x20000){registerResource(s.obstacle);break;}}
  }
  for(auto& state:powerups){const int id=state.piece;const auto& part=level.components.pieces[id];if(!part.active)continue;if(id==carrier.held){if(carrier.attached)state.armed=true;continue;}
   const auto mode=physics.motion(id);if(!mode.freeKnown()||!mode.isFree()||part.variant==3||part.variant==5||part.variant==6||part.variant==9)continue;
   int nearest=-1,distance=0x20000;const auto origin=physics.position(id);
   for(const auto& tank:activation.assemblies)if(tank.registered&&tank.owner==playerCarrier.owner){const int root=level.components.stacks[tank.group].front();const auto delta=physics.position(root)-origin;const int d=powerupDistance(delta);if(d>0&&d<distance){nearest=root;distance=d;}}
   if(nearest<0)continue;const auto delta=physics.position(nearest)-origin;auto& motion=physics.states[part.group];motion.velocity.x+=std::floor(std::llround(delta.x*65536)/2.0)/65536.0;motion.velocity.z+=std::floor(std::llround(delta.z*65536)/2.0)/65536.0;motion.moving=true;
  }
 }
 bool powerupContact(int a,int b){
  for(const auto pair:{std::array<int,2>{a,b},{b,a}}){const int id=pair[0],target=level.components.pieces[pair[1]].group;const auto* state=powerup(id);const int subtype=level.components.pieces[id].variant;if(!state||!state->armed||!level.components.pieces[id].active||(id==carrier.held&&carrier.attached)||(subtype!=1&&subtype!=2)||physics.protectedParts[id]||physics.parented(level.components.pieces[id].group)||physics.parented(target)||!supportedGroup(target)||!repairableAssembly(level.components,target)||(subtype==2&&!tankStatus(target)))continue;
   if(std::any_of(level.components.stacks[target].begin(),level.components.stacks[target].end(),[&](int member){return physics.protectedParts[member]!=0;})||!physics.retireSingleton(id))continue;
   const auto point=physics.position(id);
   if(subtype==1){repairAssemblyHealth(level.components,target);worldSound(physics.sound,4,0x56,point.x,point.y,point.z);}
   else if(tankStatus(target)->promote()){const auto stats=tankComposition(level.components,drive.data,target);if(stats.radar>=0&&level.components.pieces[stats.radar].variant==playerCarrier.owner){const auto root=physics.position(level.components.stacks[target].front());worldSound(physics.sound,4,0x53,root.x,root.y,root.z);}}
   return true;
  }return false;
 }
 FactorySheep* worker(int id){auto it=std::find_if(factorySheep.begin(),factorySheep.end(),[id](const auto& s){return s.piece==id;});return it==factorySheep.end()?nullptr:&*it;}
 void detachWorker(FactorySheep& s){if(s.factory<0)return;factories[s.factory].removeSheep();s.factory=-1;physics.forget(s.piece);}
 void workerPose(FactorySheep& s){auto& f=factories[s.factory];const int yaw=(f.base.yaw+f.baseYaw+s.angle)&4095;const auto offset=transformPartVector(0,0,s.radius,0,yaw,0);const ContactVector target{f.base.position[0]/65536.0+offset[0],(f.base.position[1]+f.base.bounds[3]-physics.world.parts[s.piece].bounds[2])/65536.0,f.base.position[2]/65536.0+offset[2]};physics.translate(s.piece,target-physics.position(s.piece));auto& part=level.components.pieces[s.piece];part.pitch=part.roll=0;part.yaw=(yaw-1024)&4095;part.airborne=false;physics.forget(s.piece);}
 void bounceWorker(FactorySheep& s,FactoryRuntime& f){const double speed=((int(f.speed)-int(s.radius)+3)*0xccc+0x4ccc)/65536.0;auto away=physics.position(s.piece)-ContactVector{f.base.position[0]/65536.0,f.base.position[1]/65536.0,f.base.position[2]/65536.0};away.y=0;away=away.unit();physics.launch(s.piece,{away.x*speed,speed,away.z*speed});s.mode=0x400;}
 void stepWorkers(){
  for(auto& f:factories)f.baseYaw=(f.baseYaw+f.speed*8+6)&4095;
  for(auto& s:factorySheep)if(s.factory>=0){auto& f=factories[s.factory];if(!level.components.pieces[s.piece].active){detachWorker(s);continue;}s.angle=(s.angle-0x36)&4095;workerPose(s);s.work-=6;if(s.work<=0){s.work=0;detachWorker(s);bounceWorker(s,f);}}
 }
 bool factoryContact(int id,const ContactSweep& hit,ContactVector movement){
  auto& part=level.components.pieces.at(id);const int group=part.group;if(!hit.hit||!hit.obstacle||!part.active||physics.protectedParts[id]||physics.parented(group)||level.components.stacks[group].size()!=1||(id==carrier.held&&carrier.attached))return false;
  for(auto& f:factories)if(hit.obstacle==&physics.world.obstacles[f.obstacle]||hit.obstacle==&f.intake||hit.obstacle==&f.base){
   if(hit.obstacle==&f.base){auto* s=worker(id);if(!s||s->factory>=0)return false;const auto point=physics.position(id)+movement*hit.fraction;const int dx=int(std::lround(point.x*65536))-f.base.position[0],dz=int(std::lround(point.z*65536))-f.base.position[2];const int radius=factoryRadius(f.base.bounds)-factoryRadius(physics.world.parts[id].bounds);const auto squared=[](int n){return int(float(n)*float(n)/65536.0f);};auto projected=physics.box(id,movement*hit.fraction);projected.center.y+=f.intake.position[1]/65536.0-point.y;
    physics.translate(group,movement*hit.fraction);if(int64_t(squared(dx))+squared(dz)<squared(radius)&&s->mode!=0x10&&s->work!=0&&!contactOverlap(projected,physics.box(f.intake))){s->radius=int(std::sqrt(double(squared(dx)+squared(dz))))*256/65536.0;s->angle=(int(std::lround(std::atan2(double(dx),double(dz))*4096/(2*std::acos(-1.0))))-f.base.yaw-f.baseYaw)&4095;s->factory=int(&f-factories.data());s->mode=0x20;f.addSheep();workerPose(*s);}else{s->radius=f.base.bounds[1]/65536.0;bounceWorker(*s,f);}return true;
   }
   const bool repair=part.entityType==20&&part.variant==9&&powerup(id)&&f.health.known();
   const int value=recyclingValue(part,f.era);if(value<0&&!repair)return false;const auto leaf=contactSweep(physics.box(id),movement,physics.box(f.intake),true);
   // The existing conservative wrapper remains the safety boundary. Do not
   // consume on base contact or through an earlier intervening collider.
   if(!leaf.hit||leaf.fraction>hit.fraction+1e-9||!physics.retireSingleton(id))return false;
   // 43c500/40d470 dispatch factory repair without the tank's arming gate.
   if(repair){f.health.repair();const auto point=physics.position(id);worldSound(physics.sound,4,0x51,point.x,point.y,point.z);}else{f.credit(value);f.accepted++;}return true;
  }
  return false;
 }
 bool pickupOwner(int group)const{for(int id:level.components.stacks[group])if(level.components.pieces[id].kind==3)return level.components.pieces[id].variant==playerCarrier.owner;return true;}
 bool resourceObstacle(int id)const{
  if(id<0||id>=int(physics.world.obstacles.size())||!physics.obstacleAlive[id])return false;const auto& binding=physics.world.sourceObstacles[id];if(binding[0]!=1)return false;
  const auto& e=level.data.entities[binding[1]];return e.role==9&&(e.subtype==0||e.subtype==4)&&e.parent<0&&e.owner<0&&e.mesh>=0&&!(size_t(id)<physics.protectedObstacles.size()&&physics.protectedObstacles[id]);
 }
 bool powerupObstacle(int id)const{return id>=0&&id<int(physics.obstacleAlive.size())&&physics.obstacleAlive[id]&&!(size_t(id)<physics.protectedObstacles.size()&&physics.protectedObstacles[id])&&std::any_of(level.scenePowerups.begin(),level.scenePowerups.end(),[&](const auto& s){return s.obstacle==id;});}
 int registerResource(int obstacle){
  if(obstacle<0||obstacle>=int(sceneBodies.size()))return -1;if(sceneBodies[obstacle]>=0)return sceneBodies[obstacle];const bool effect=powerupObstacle(obstacle);if(!effect&&!resourceObstacle(obstacle))return -1;
  const auto& o=physics.world.obstacles[obstacle];const auto entry=std::find_if(level.scenePowerups.begin(),level.scenePowerups.end(),[&](const auto& s){return s.obstacle==obstacle;});const int source=effect?entry->source:physics.world.sourceObstacles[obstacle][1];const auto& e=level.data.entities[source];const auto pose=level.poses[source];TankPiece p{};
  p.entityType=effect?20:9;p.era=effect?-1:0;p.kind=-1;p.variant=e.subtype;p.state=effect?0:e.state;p.sourceX=e.source[0];p.sourceY=e.source[1];p.sourceZ=e.source[2];p.x=int(std::floor(e.source[0]/65536.0));p.z=int(std::floor(e.source[2]/65536.0));p.offsetX=e.source[0]/65536.0-p.x;p.offsetZ=e.source[2]/65536.0-p.z;p.y=e.source[1]/65536.0;p.yaw=e.angles[1];p.pitch=e.angles[0];p.roll=e.angles[2];p.model=e.model;
  double lo=1e20,hi=-1e20;for(const auto& v:level.meshes.parts[e.mesh].vertices){lo=std::min(lo,v.y);hi=std::max(hi,v.y);}p.minY=int(std::lround(lo*65536));p.maxY=int(std::lround(hi*65536));p.collisionMinY=o.bounds[2];p.frames.assign(16,{pose.sprite,pose.x,pose.y});
  p.health=initializeHealth(healthData,p.model);const int id=level.components.appendBody(p,e.mesh,level.scene);physics.appendBody({o.flags,o.mass,o.bounds});
  level.sourceIndices.push_back(source);level.componentMeshes.push_back(e.mesh);level.entityToPiece[source]=level.entityToGroup[source]=id;
  activation.parts.push_back({e.flags,e.state,e.parent,e.state,255,true,true});supported.push_back(1);ordered.push_back(0);drive.orders.emplace_back();
  // Retire only this source collider/draw instance. Existing moving groups,
  // commands and contact state survive registration; the source stays intact.
  physics.obstacleAlive[obstacle]=0;sceneBodies[obstacle]=id;if(effect){powerups.push_back({id,false});physics.launch(id);}else if(e.subtype==4&&(e.state==0||e.state==4))factorySheep.push_back({id});
  auto& fixed=level.staticScene;fixed.erase(std::remove_if(fixed.begin(),fixed.end(),[&](const auto& item){return item.second.second==source;}),fixed.end());return id;
 }
 bool resourceContact(int a,int b){
  // Parented sheep contact through the factory root, not as loose crushable bodies.
  for(int id:{a,b})if(const auto* s=worker(id);s&&s->factory>=0)return false;
  auto& c=level.components;int rock=-1,lower=-1;
  // 496bf0 only delegates a sheep/wrapper pair when the actual contacted
  // leaf is48c500's first tracks member. The crush gate reads wrapper mode,
  // not that child's cleared motion bit or its visual airborne state.
  for(const auto pair:{std::array<int,2>{a,b},{b,a}}){const auto& tracks=c.pieces[pair[0]];const auto& sheep=c.pieces[pair[1]];
   if(tracks.entityType==0&&tracks.kind==0&&c.stacks[tracks.group].size()>1&&c.stacks[tracks.group].front()==pair[0]&&sheep.entityType==9&&sheep.variant==4&&c.stacks[sheep.group].size()==1){const auto upper=physics.rootMotion(tracks.group),target=physics.motion(pair[1]);if(!upper.freeKnown()||!target.freeKnown()||!upper.isFree()||target.isFree()||physics.position(pair[0]).y<=physics.position(pair[1]).y||!physics.retireSingleton(pair[1]))return false;const auto point=physics.position(pair[1]);worldSound(physics.sound,4,0x32,point.x,point.y,point.z);return true;}
  }
  for(const auto pair:{std::array<int,2>{a,b},{b,a}}){const auto& body=c.pieces[pair[0]];const int group=c.pieces[pair[1]].group;
   if(body.entityType==9&&body.variant==0&&c.stacks[body.group].size()==1&&c.stacks[group].size()>1){
    const auto members=c.stacks[group];DamagePacket packet{};packet[0]=healthShort(body.health.value/int(members.size()));
    for(auto it=members.rbegin();it!=members.rend();++it)damagePart(*it,packet);
    packet[0]=4096;damagePart(pair[0],packet);return true;
   }
  }
  for(const auto pair:{std::array<int,2>{a,b},{b,a}}){const auto& upper=c.pieces[pair[0]];const auto& target=c.pieces[pair[1]];
   if(upper.entityType==9&&upper.variant==0&&c.stacks[upper.group].size()==1&&c.stacks[target.group].size()==1&&(target.entityType==0||(target.entityType==9&&target.variant==4))){rock=pair[0];lower=pair[1];break;}}
  if(rock<0||!c.pieces[rock].airborne||physics.states[c.pieces[rock].group].grounded||(c.pieces[lower].airborne&&!physics.states[c.pieces[lower].group].grounded)||physics.position(rock).y<=physics.position(lower).y)return false;
  if(!physics.retireSingleton(lower))return false;const auto point=physics.position(lower);worldSound(physics.sound,4,0x32,point.x,point.y,point.z);return true;
 }
 void damagePart(int id,DamagePacket& packet){auto& part=level.components.pieces[id];if(!part.active||physics.protectedParts[id])return;applyHealthDamage(part.health,physics.world.parts[id].flags,part.entityType==0&&(part.state&2),packet);if(part.health.known&&part.health.value<0)physics.retireDamagedMember(id);}
 ProjectilePayload projectilePayload(int emitter,int type)const{
  if(emitter==-1)return ProjectilePayload::capture(type,-1,-1,nullptr);
  if(emitter<0||emitter>=int(level.components.pieces.size()))throw std::runtime_error("Unknown source projectile emitter");const auto& part=level.components.pieces[emitter];if(!part.active||part.entityType!=0||part.kind!=2)throw std::runtime_error("Source projectile emitter is not a live weapon");
  const auto* parent=part.group>=0&&part.group<int(tanks.size())&&tanks[part.group].live?&tanks[part.group].status:nullptr;return ProjectilePayload::capture(type,emitter,level.sourceIndices[emitter],parent);
 }
 // 4975f0 is the damage/credit pass, independent of projectile motion and
 // collision retirement. Caller supplies the actually contacted member.
 bool projectileHit(const ProjectilePayload& shot,int target,bool areaPass=false){
  auto& c=level.components;if(target<0||target>=int(c.pieces.size())||!c.pieces[target].active||!c.pieces[target].health.known||physics.protectedParts[target])return false;DamagePacket packet{};if(!shot.packet(projectileData,packet,areaPass))return false;
  const auto& part=c.pieces[target];const int before=part.health.value;const int victimOwner=tankComposition(c,drive.data,part.group).radar;const int owner=victimOwner>=0?c.pieces[victimOwner].variant:-1;damagePart(target,packet);
  if(before>0&&part.health.value<1&&shot.emitterPiece>=0&&shot.emitterPiece<int(c.pieces.size())&&c.pieces[shot.emitterPiece].active&&level.sourceIndices[shot.emitterPiece]==shot.emitterSource){const int group=c.pieces[shot.emitterPiece].group;auto* status=tankStatus(group);if(status){const int radar=tankComposition(c,drive.data,group).radar;const int shooter=radar>=0?c.pieces[radar].variant:-1;
    if(part.entityType==0&&shooter>=0&&owner>=0){if(shooter==owner)status->creditFriendlyKill();else status->creditKill();}
    else if(part.entityType==9&&part.variant==4&&shooter>=0){if(shooter==playerCarrier.owner)status->demote();else status->promote();}
   }}return true;
 }
 int magnetCandidate(){
  int chosen=carrier.nearestMagnetPart(),distance=262144,source=INT32_MAX,obstacle=-1;
  if(chosen>=0){carrier.magnetDistance(physics.position(chosen),distance);source=level.sourceIndices[chosen];const auto& p=level.components.pieces[chosen];if(level.components.stacks[p.group].size()>1&&source<int(level.data.entities.size())&&level.data.entities[source].parent>=0)source=level.data.entities[source].parent;}
  for(size_t id=0;id<physics.world.obstacles.size();id++)if(resourceObstacle(int(id))||powerupObstacle(int(id))){const auto& o=physics.world.obstacles[id];int candidate=0;const auto entry=std::find_if(level.scenePowerups.begin(),level.scenePowerups.end(),[&](const auto& s){return s.obstacle==int(id);});const int identity=entry!=level.scenePowerups.end()?entry->source:physics.world.sourceObstacles[id][1];
   if(carrier.magnetDistance({o.position[0]/65536.0,o.position[1]/65536.0,o.position[2]/65536.0},candidate)&&(candidate<distance||(candidate==distance&&identity<source))){distance=candidate;source=identity;obstacle=int(id);}}
  return obstacle>=0?registerResource(obstacle):chosen;
 }
 void refresh(){
  for(size_t id=0;id<activation.parts.size();id++){auto& part=activation.parts[id];part.state=level.components.pieces[id].state;part.runtimeGroup=level.components.pieces[id].group;part.carrierSource=carrier.held==int(id)&&carrier.attached?playerCarrier.source:-1;part.factorySource=-1;if(auto* s=worker(int(id));s&&s->factory>=0)part.factorySource=factories[s->factory].source;part.independent=level.components.stacks[part.runtimeGroup].size()==1&&part.carrierSource<0&&part.factorySource<0;}
  auto previous=activation.assemblies;activation.assemblies.clear();
  for(size_t group=0;group<level.components.stacks.size();group++){
   const auto& members=level.components.stacks[group];if(members.empty())continue;
   const auto stats=tankComposition(level.components,drive.data,int(group),carrier.held);if(members.size()<2)continue;
   AssemblyActivation a;const auto old=std::find_if(previous.begin(),previous.end(),[&](const auto& p){return p.group==int(group);});if(old!=previous.end())a=*old;
   a.group=int(group);a.initialized=true;a.tracks=stats.tracks;a.radar=stats.radar;a.power=stats.power;a.load=stats.load;a.ready=stats.active;a.registered=stats.radar>=0;a.owner=a.registered?level.components.pieces[stats.radar].variant:-1;a.control=a.registered?level.activationSetup.players.at(a.owner).control:-1;a.radarSpeed=!a.registered||stats.power<stats.load?0:stats.power-stats.load<4?0x38:0x177;a.health=level.components.health(int(group));if(auto* state=tankStatus(int(group)))a.status=*state;activation.assemblies.push_back(a);
  }
 }
 bool destination(double x,double z){refresh();if(!drive.destination(x,z))return false;ordered.at(drive.selected)=1;combat->cancel(drive.selected);return true;}
 bool carrierCommand(int owner,int32_t horizontal,int32_t vertical){return playerCarrier.initialized&&playerCarrier.control==0&&owner==playerCarrier.owner&&carrier.motion.queueViewVector(horizontal,vertical);}
 bool carrierRelative(int owner,int16_t x,int16_t y){if(!carrierInputTables.ready||!playerCarrier.initialized||owner!=playerCarrier.owner||playerCarrier.control!=0)return false;relativeActive=relativePending=true;relativeX=x;relativeY=y;return true;}
 bool carrierMagnet(int owner){return playerCarrier.initialized&&playerCarrier.control==0&&owner==playerCarrier.owner&&carrier.queueMagnet();}
 void physicalInput(){
  if(physicalControls)return;if(!carrierInputTables.ready)throw std::runtime_error("Missing original carrier input tables; prepare shared carrier input");
  contextMarkers=std::make_unique<CommandMarkers>(physics,loadCommandMarkers());contextMarkers->install(level.scene);
  physicalControls=relativeActive=true;carrier.motion.commanded=true;carrier.magnetControl=true;updateContext();
 }
 void clearDeviceInput(){relativePending=false;relativeX=relativeY=0;carrierInput={};carrier.motion.pending=false;contextPending=attackPending=attackHeld=false;carrier.pendingMagnet=false;}
 bool contextClick(int owner,bool attack=false){if(!physicalControls||owner!=playerCarrier.owner||playerCarrier.control!=0)return false;contextPending=true;attackPending=attack;return true;}
 bool canAttackContext()const{
  if(context.kind!=1||drive.selected<0||!combat->eligible(drive.selected))return false;
  const int count=int(level.components.pieces.size());
  if(context.id>=0&&context.id<int(level.components.stacks.size())){const int id=combat->targetMember(context.id);return context.id!=drive.selected&&combat->targetable(id);}
  return context.id>=count&&resourceObstacle(context.id-count);
 }
 bool applyContext(){
  if(attackPending){attackPending=false;if(!canAttackContext())return false;const int count=int(level.components.pieces.size());const int target=context.id<count?combat->targetMember(context.id):registerResource(context.id-count);return combat->command(drive.selected,target);}
  if(context.kind==0)return destination(context.point.x,context.point.z);
  if(context.kind==1&&context.id>=0&&context.id<int(level.components.stacks.size())){const auto& members=level.components.stacks[context.id];return !members.empty()&&drive.select(members.back());}
  drive.status="This interaction is not yet supported";return false;
 }
 void updateContext(){
  if(!physicalControls)return;context=bodyTarget();
  auto half=[](double a,double b){return ((int64_t(std::trunc(a*65536))+int64_t(std::trunc(b*65536)))/2)/65536.0;};
  cursorPoint=contextKnown?ContactVector{half(cursorPoint.x,context.point.x),half(cursorPoint.y,context.point.y),half(cursorPoint.z,context.point.z)}:context.point;contextKnown=true;
  int selector=context.kind==0&&drive.selected>=0?0x4011:0x400e;
  if(context.kind==1&&context.id>=0&&context.id<int(level.components.stacks.size())&&drive.stats(context.id).active)selector=0x400f;
  if(attackHeld&&canAttackContext())selector=0x4012;
  contextMarkers->setCursor(selector,cursorPoint);
 }
 void follow(Camera& camera)const{
  // 425ab0 predicts XZ and follows halfway between terrain and body height;
  // 447410 applies quarter-error correction before the entity/physics pass.
  const double x=carrier.x+carrier.motion.velocity.x,z=carrier.z+carrier.motion.velocity.z,y=(physics.world.height(carrier.x,carrier.z)/65536.0+bird.bodyY())/2;
  const int px=int(std::trunc((x-z)*24+(level.def.dimension-1)*24+48)),py=int(std::trunc((x+z)*12+234-y*(6*7.9289566e-05*65536)));
  camera.move(level.world,std::floor((px-camera.x-(camera.left+camera.right)/2)/4),std::floor((py-camera.y-(camera.top+camera.bottom)/2)/4));
 }
 std::vector<BodyTargetCandidate> bodyCandidates()const{
  std::vector<BodyTargetCandidate> out;const auto& c=level.components;
  for(size_t group=0;group<c.stacks.size();group++){
   const auto& members=c.stacks[group];if(members.empty())continue;const int root=members.front(),top=members.back();const auto& p=c.pieces[root];if(!p.active)continue;
   const bool assembly=members.size()>1;int radius=0;for(int id:members)radius=std::max(radius,BodyTargetQuery::radius(physics.world.parts[id].bounds));
   auto point=physics.position(top);point.y+=physics.world.parts[top].bounds[3]/65536.0+(assembly?0:.5);
   // Attached tank members are represented by their runtime assembly, never
   // independent targets. Captured components have a carrier parent instead.
   const bool carried=carrier.held==root&&carrier.attached;
   const bool enabled=assembly?true:BodyTargetQuery::entityEligible(physics.world.parts[root].flags,p.entityType,carried?11:-1);
   out.push_back({1,int(group),physics.position(root),point,radius,enabled});
  }
  for(size_t id=0;id<physics.world.obstacles.size();id++){
   const auto& o=physics.world.obstacles[id];if(!physics.obstacleAlive[id])continue;const auto& binding=physics.world.sourceObstacles[id];
   ContactVector p{o.position[0]/65536.0,o.position[1]/65536.0,o.position[2]/65536.0};auto point=p;point.y+=o.bounds[3]/65536.0;
   if(binding[0]==0){out.push_back({2,int(id),p,point,0,(o.flags&1)!=0});continue;}
   // The supported source scene wrappers are targetable separately from their
   // solidity. Raw readers still lack entity-type/context adapters; do not
   // infer those from a visible model or collision box.
   if(binding[0]!=1&&binding[0]!=3){if(binding[0]==2&&powerupObstacle(int(id)))out.push_back({1,int(c.pieces.size()+id),p,point,BodyTargetQuery::radius(o.bounds),(o.flags&4)!=0});continue;}
   out.push_back({1,int(c.pieces.size()+id),p,point,BodyTargetQuery::radius(o.bounds),(o.flags&4)!=0});
  }
  return out;
 }
 BodyTarget bodyTarget()const{
  // 488b40 obtains the flying body's nominal original bounds. As with the
  // current physical rig, animated tilt/scale collision is not reconstructed.
  std::array<int,6> bounds{INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN};
  for(const auto& v:bird.meshes.parts[2].vertices){const double values[]={v.x,v.y,v.z};for(int a=0;a<3;a++){const int n=int(std::lround(values[a]*65536));bounds[a*2]=std::min(bounds[a*2],n);bounds[a*2+1]=std::max(bounds[a*2+1],n);}}
  return BodyTargetQuery::find({carrier.x,bird.bodyY(),carrier.z},bounds,bodyCandidates(),physics.world);
 }
 bool pointer(float x,float y,const Camera& camera){
  if(x<0||x>=W||y<52||y>=H)return false;const double px=x+camera.x,py=y+camera.y;
  const int piece=carrier.pick(px,py);if(piece>=0)return drive.select(piece);
  double wx=0,wz=0;return drive.terrain(px,py,wx,wz)&&destination(wx,wz);
 }
 bool cranePointer(float x,float y,const Camera& camera,bool click=false){if(x<0||x>=W||y<52||y>=H)return false;
  // This is the legacy position adapter, not a physical command producer.
  // Returning to it must retire pending packets/response from the root path.
  carrier.motion={};carrierInput={};relativeActive=relativePending=false;const double px=x+camera.x,py=y+camera.y;if(click)return carrier.queueClick(px,py);carrier.pointer(px,py);return true;}
 void step(){
  ++level.powerupTicks;
  if(relativeActive){int horizontal=0,vertical=0;const auto saved=carrierInput;
   if(carrierInput.step(carrierInputTables,CarrierMotion::relativeAxis(relativePending?relativeX:0),CarrierMotion::relativeAxis(relativePending?relativeY:0),bird.yaw,horizontal,vertical))carrierCommand(playerCarrier.owner,horizontal,vertical);
   else{carrierInput=saved;relativeActive=false;carrier.motion.pending=false;carrier.status="Unsupported original carrier input arithmetic";}
   relativePending=false;
  }
  carrier.consumeClick();carrier.prepareMagnet();stepWorkers();refresh();stepPowerups();drive.step();
  // Source relative input and independent parts share the normal clock. The
  // legacy pointer adapter remains available to existing isolated checks.
  const bool physical=carrier.motion.pending||carrier.motion.commanded;
  if(physical)carrier.stepPhysical(bird.yaw);
  const auto revision=physics.lifecycleRevision;carrier.step(true);combat->step();stepFactories();refresh();if(physics.lifecycleRevision!=revision)drive.revalidate();if(!physical&&!carrier.pointerKnown&&carrier.held<0)carrier.y=physics.world.height(carrier.x,carrier.z)/65536.0+504480/65536.0;bird.step();
  if(physicalControls){contextMarkers->step();updateContext();if(contextPending){contextPending=false;if(applyContext())contextMarkers->click();}}
 }
 void render(){bird.update(level.scene);auto extra=bird.instances();const auto projectiles=combat->instances(level.scene);extra.insert(extra.end(),projectiles.begin(),projectiles.end());if(contextMarkers){contextMarkers->update(level.scene);const auto markers=contextMarkers->instances();extra.insert(extra.end(),markers.begin(),markers.end());}level.syncComponents(extra,playerCarrier.source);}
};
// Relative SDL counts are accumulated before render-coordinate conversion.
// A device poll drains once per source tick; fractional counts survive. Huge
// bursts are bounded to a signed descriptor, rather than wrapping into flight.
struct LevelCarrierInput {
 double x=0,y=0;bool followCamera=true;
 void motion(const SDL_Event& e){if(e.type!=SDL_EVENT_MOUSE_MOTION||!std::isfinite(e.motion.xrel)||!std::isfinite(e.motion.yrel))return;x=std::clamp(x+e.motion.xrel,-32768.0,32767.0);y=std::clamp(y+e.motion.yrel,-32768.0,32767.0);if(e.motion.xrel||e.motion.yrel)followCamera=true;}
 void sample(LevelSimulation& simulation){const auto dx=int16_t(std::trunc(x)),dy=int16_t(std::trunc(y));x-=dx;y-=dy;simulation.carrierRelative(simulation.playerCarrier.owner,dx,dy);}
 void clear(LevelSimulation& simulation){x=y=0;followCamera=false;simulation.clearDeviceInput();}
};
struct LevelRelativeMouse {
 SDL_Window* window;bool previous,visible;
 explicit LevelRelativeMouse(SDL_Window* w):window(w),previous(SDL_GetWindowRelativeMouseMode(w)),visible(SDL_CursorVisible()){if(!SDL_SetWindowRelativeMouseMode(window,true))throw std::runtime_error(SDL_GetError());}
 ~LevelRelativeMouse(){SDL_SetWindowRelativeMouseMode(window,previous);if(visible)SDL_ShowCursor();else SDL_HideCursor();}
};
void levelPhysicalInputTests(LoadedLevel& level){
 int checks=0;auto check=[&](bool value,const char* why){checks++;if(!value)throw std::runtime_error(why);};const auto pieces=level.components.pieces;const auto stacks=level.components.stacks;
 {
  LevelSimulation sim(level);const auto original=ContactVector{sim.carrier.x,sim.carrier.y,sim.carrier.z};sim.physicalInput();LevelCarrierInput input;
  check(sim.physicalControls&&sim.relativeActive&&sim.carrier.magnetControl&&!sim.carrier.magnetArmed&&sim.carrier.x==original.x&&sim.carrier.z==original.z,"Physical input retains original carrier spawn and inactive magnet");
  SDL_Event motion{};motion.type=SDL_EVENT_MOUSE_MOTION;motion.motion.xrel=3.25f;motion.motion.yrel=4.25f;input.motion(motion);input.motion(motion);motion.motion.xrel=1.75f;motion.motion.yrel=0;input.motion(motion);
  check(input.x==8.25&&input.y==8.5&&!sim.relativePending,"SDL relative events accumulate before the source poll");input.sample(sim);
  check(sim.relativeX==8&&sim.relativeY==8&&input.x==.25&&input.y==.5&&sim.carrier.x==original.x,"Source poll drains whole descriptor counts without moving outside the clock");sim.step();
  check(std::hypot(sim.carrier.x-original.x,sim.carrier.z-original.z)>.01,"Live relative sample drives the shared physical root at the actual source spawn");
  input.sample(sim);sim.step();check(sim.carrier.motion.velocity.length()==0,"Idle source poll stops normal input without invented coasting");
  motion.motion.xrel=INFINITY;motion.motion.yrel=1;input.motion(motion);check(input.x==.25&&input.y==.5,"Invalid SDL samples do not poison accumulated input");
  sim.carrierMagnet(0);sim.contextClick(0);input.clear(sim);check(input.x==0&&input.y==0&&!input.followCamera&&!sim.relativePending&&!sim.contextPending&&!sim.carrier.pendingMagnet,"Focus handoff discards queued device actions without replay");
  Camera camera;camera.reset(level.world);for(int tick=0;tick<80;tick++)sim.follow(camera);const double cx=camera.x,cy=camera.y;sim.follow(camera);check(camera.x==cx&&camera.y==cy,"Stationary crane follow settles rather than continuously edge-scrolling");
  input.followCamera=false;motion.motion.xrel=1;motion.motion.yrel=0;input.motion(motion);check(input.followCamera,"New crane motion resumes follow after a keyboard inspection pan");input.clear(sim);
  auto player=std::find_if(sim.activation.assemblies.begin(),sim.activation.assemblies.end(),[](const auto& a){return a.owner==0&&a.ready;});check(player!=sim.activation.assemblies.end(),"Source provides a ready player assembly for contextual orders");const int group=player->group;const auto origin=sim.physics.position(level.components.stacks[group].front());
  sim.carrier.x=origin.x;sim.carrier.z=origin.z;check(!sim.contextClick(1)&&!sim.contextPending,"Foreign context commands cannot control the local carrier");check(sim.contextClick(0)&&sim.drive.selected<0,"Body selection request waits for the clock");sim.step();
  check(sim.drive.selected==group&&sim.contextMarkers->mode==0x400f,"Source body context selects an eligible original tank using the shared driver");
  sim.carrier.x=origin.x+4;sim.carrier.z=origin.z;sim.step();check(sim.context.kind==0,"Normal land destination resolves beneath the physical body");const auto target=sim.context.point;sim.contextClick(0);sim.step();
  check(!sim.drive.orders[group].route.empty()&&sim.drive.orders[group].x==target.x&&sim.drive.orders[group].z==target.z&&sim.ordered[group],"Body terrain command uses the existing navigation order and activation path");
  check(sim.contextMarkers->mode==0x4011&&sim.contextMarkers->flash==0,"Terrain order uses existing original cursor and click feedback");
  sim.render();check(sim.contextMarkers->instances().size()==1&&level.entityAt.size()==level.scene.instances.size(),"Physical cursor joins shared world rendering and depth ordering");
 }
 level.components.pieces=pieces;level.components.stacks=stacks;level.syncComponents();
 {
  LevelSimulation sim(level);sim.physicalInput();const int engine=level.entityToPiece[8];const auto p=sim.physics.position(engine);sim.carrier.x=p.x;sim.carrier.z=p.z;sim.carrierMagnet(0);sim.step();
  check(sim.carrier.held==engine,"Live source arming selects an original loose component without pixel input");for(int tick=0;tick<120&&!sim.carrier.attached;tick++)sim.step();
  check(sim.carrier.attached&&sim.carrier.rigMass>sim.carrier.art.mass,"Live physical source flight height supports contact capture and combined mass");
  LevelCarrierInput input;input.clear(sim);check(sim.carrier.attached&&sim.carrier.magnetArmed,"Focus handoff preserves the carried component and armed state");sim.carrierMagnet(0);sim.step();check(sim.carrier.held<0&&sim.physics.moving(engine),"Live magnet switch-off releases through shared component physics");
 }
 level.components.pieces=pieces;level.components.stacks=stacks;level.syncComponents();std::cout<<checks<<" source physical-input/context integration checks passed\n";
}
void levelCraneTests(LoadedLevel& level){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};const auto pieces=level.components.pieces;const auto stacks=level.components.stacks;
 {
  LevelSimulation sim(level);auto& crane=sim.carrier;auto& c=level.components;
  for(const auto& a:sim.activation.assemblies){const auto position=sim.physics.position(c.stacks[a.group].front());crane.x=position.x;crane.z=position.z;const auto target=sim.bodyTarget();
   check(target.kind==1&&target.id==a.group,"Original source assembly is one body-context target rather than its children");
   const int top=c.stacks[a.group].back();check(target.point.y==sim.physics.position(top).y+sim.physics.world.parts[top].bounds[3]/65536.0,"Assembly cursor point follows current top member");
   if(a.owner!=0)check(!sim.drive.select(top),"Context visibility does not grant enemy control");
  }
  const int engine=level.entityToPiece[8];const auto position=sim.physics.position(engine);crane.x=position.x;crane.z=position.z;auto target=sim.bodyTarget();
  check(target.kind==1&&target.id==engine,"Source loose engine has independent world context");
  check(target.point.y==position.y+sim.physics.world.parts[engine].bounds[3]/65536.0+.5,"Loose component context includes original half-unit marker clearance");
  crane.held=engine;crane.attached=true;const auto candidates=sim.bodyCandidates();const auto held=std::find_if(candidates.begin(),candidates.end(),[&](const auto& v){return v.kind==1&&v.id==engine;});
  check(held!=candidates.end()&&!held->eligible,"Carrier-parented load cannot become an independent body target");
  check(std::count_if(candidates.begin(),candidates.end(),[](const auto& v){return v.kind==2;})==level.data.sceneryCount,"Original scenery identities participate independently of entity context");
 }
 {
  LevelSimulation sim(level);auto& crane=sim.carrier;const auto source=sim.playerCarrier.sourcePosition;const auto initial=ContactVector{crane.x,crane.y,crane.z};
  check(!sim.carrierCommand(1,65536,65536)&&!sim.carrierRelative(1,8,8)&&!crane.motion.pending&&!sim.relativePending,"Foreign owner cannot queue a local carrier command");
  check(sim.carrierRelative(0,8,8)&&sim.relativePending&&crane.x==initial.x,"Normal relative mouse sample waits for the shared source clock");sim.step();
  check(!crane.motion.pending&&crane.motion.commanded,"Normal source simulation clock consumes the local carrier packet");
  check(crane.x>initial.x&&crane.x<=initial.x+.25&&crane.z==initial.z,"Source carrier advances on its actual terrain through the shared root solver");
  check(sim.playerCarrier.sourcePosition==source&&sim.playerCarrier.source==82&&sim.playerCarrier.owner==0,"Root clock preserves original spawn identity and ownership");
  const double movedX=crane.x;sim.step();check(crane.x==movedX&&crane.motion.velocity.length()==0,"Normal source clock stops an uncommanded clear carrier");
  sim.render();check(crane.visible&&level.components.stacks==stacks,"Source root renders through the shared rig without changing source assemblies");
  Camera camera;crane.motion.queue(8,0);check(!sim.cranePointer(10,20,camera)&&crane.motion.pending,"HUD input cannot consume a source flight packet");
  check(sim.cranePointer(W/2,H/2,camera)&&!crane.motion.pending&&!crane.motion.commanded&&crane.motion.velocity.length()==0,"Legacy pointer handoff clears stale flight commands and contact response");
 }
 level.components.pieces=pieces;level.components.stacks=stacks;level.syncComponents();
 {
  LevelSimulation sim(level);auto& crane=sim.carrier;auto& physics=sim.physics;const int engine=level.entityToPiece[8];const auto source=level.data.entities[8].source;
  const auto pixel=cranePixel(level.components,engine);crane.pointer(pixel[0],pixel[1]);const auto initial=ContactVector{crane.x,crane.y,crane.z};
  check(!sim.carrierMagnet(1)&&!crane.pendingMagnet,"Enemy owner cannot arm the local source magnet");
  check(sim.carrierMagnet(0)&&crane.pendingMagnet&&crane.held<0,"Original source magnet request carries no selected part identity");sim.step();
  check(crane.held==engine&&!crane.attached&&crane.x==initial.x&&crane.z==initial.z,"Source entity phase selects the nearby loose engine without carrier teleportation");
  for(int tick=0;tick<120&&!crane.attached;tick++)sim.step();check(crane.attached&&sim.activation.parts[engine].carrierSource==82,"Actual source engine captures by shared magnet contact on the normal clock");
  check(!sim.carrierMagnet(1)&&crane.attached,"Foreign input cannot release the source load");
  check(sim.carrierMagnet(0)&&crane.attached,"Source switch-off is queued while carrying");sim.step();check(crane.held<0&&!crane.magnetArmed&&physics.moving(engine),"Physical source release restores independent component simulation");
  for(int tick=0;tick<400&&physics.moving(engine);tick++)sim.step();check(!physics.moving(engine)&&level.data.entities[8].source==source,"Contact-released source engine settles without changing source placement metadata");
 }
 level.components.pieces=pieces;level.components.stacks=stacks;level.syncComponents();
 {
  LevelSimulation sim(level);auto& c=level.components;auto& crane=sim.carrier;auto& physics=sim.physics;
  check(sim.playerCarrier.source==82&&sim.playerCarrier.owner==0&&sim.playerCarrier.era==0&&sim.playerCarrier.control==0,"Source carrier identity and local ownership");
  check(crane.rigMass==65536&&crane.rigBounds==crane.art.bounds,"Source rig initializes shared original magnet mass and collision bounds");
  auto sky=crane.rigBox();sky.center.y=64;check(!physics.worldSweep(sky,{.25,0,0}).hit,"Shared sweep can query original Stone Age terrain and scene without imported Training contacts");
  const auto solid=std::find_if(physics.world.obstacles.begin(),physics.world.obstacles.end(),[&](const auto& o){return o.kind!=4&&physics.solid(o);});check(solid!=physics.world.obstacles.end(),"Original Stone Age has a solid sweep target");const auto obstacle=physics.box(*solid);auto probe=crane.rigBox();probe.center=obstacle.center;probe.center.x-=obstacle.half.x+obstacle.half.z+probe.half.x+probe.half.z+2;const auto swept=physics.sceneSweep(probe,{2*(obstacle.half.x+obstacle.half.z+probe.half.x+probe.half.z+2),0,0});check(swept.hit,"Continuous scene sweep respects an actual source-loaded Stone Age collider");check(swept.targetMass>0&&(swept.group>=0||swept.obstacle),"Source-loaded swept contact retains collider identity and original mass for response");
  check(sim.playerCarrier.sourcePosition==std::array<int32_t,3>{106*65536,655616,106*65536},"Original carrier spawn transform retained independently");
  check(crane.held<0&&crane.falling<0&&level.components.stacks==stacks,"Fresh level visit has source grouping and empty carrier");
  check(crane.x==106&&crane.z==106&&std::abs(sim.bird.bodyY()-504480/65536.0)<1e-9,"Recovered carrier constructor starts body at fixed height and source XZ");
  int loose=0;for(size_t id=0;id<c.pieces.size();id++){const auto& e=level.data.entities[level.sourceIndices[id]];if(e.role==1){loose++;check(crane.allowed(int(id))&&physics.integrates(c.pieces[id].group),"Original loose part is independently simulated and pickup eligible");check(c.pieces[id].state==e.state&&c.pieces[id].era>=0,"Loose serialized state and recovered era retained");}else if(e.owner==1||level.data.entities[e.parent].owner==1){check(!crane.allowed(int(id))&&!crane.grab(int(id)),"Enemy assembly cannot be dismantled by local carrier");}}
  check(loose==20,"All twenty source loose parts participate");
  int group=-1;for(const auto& a:sim.activation.assemblies)if(a.playerOrders(0)){group=a.group;break;}const int root=c.stacks[group].front(),radar=c.stacks[group].back();
  const int other=level.entityToGroup[40];physics.states[other].velocity={.01,0,.02};const auto unrelated=physics.states[other].velocity;
  check(sim.drive.select(root)&&sim.destination(103,101),"Source tank accepts an order before dismantling");const auto lower=c.stacks[group];check(crane.grab(root)&&crane.held==radar&&!crane.attached,"Shared top-only removal starts seeking source radar");check(c.stacks[group]==std::vector<int>(lower.begin(),lower.end()-1),"Dismantling preserves source lower grouping");check((physics.states[other].velocity-unrelated).length()==0,"Pickup does not reset unrelated physics");
  sim.step();check(!sim.activation.playerOrders(group,0)&&sim.drive.selected<0&&sim.drive.orders[group].route.empty(),"Radar removal invalidates ownership/readiness and stale movement order");
  for(int i=0;i<100&&!crane.attached;i++)sim.step();check(crane.attached,"Source radar seeking captures through shared contacts");check(sim.activation.parts[radar].carrierSource==82&&!sim.activation.parts[radar].independent,"Capture records carrier parent without overwriting serialized parent");
  level.syncComponents();const auto topPixel=cranePixel(c,c.stacks[group].back());crane.pointer(topPixel[0],topPixel[1]);const auto carried=physics.position(radar);sim.step();check(crane.attached&&(physics.position(radar)-carried).length()<1.0/65536,"Captured source radar remains parented instead of independently falling");check(crane.release(),"Source carrier releases captured radar");
  for(int i=0;i<300&&c.pieces[radar].group!=group;i++)sim.step();check(c.pieces[radar].group==group&&c.stacks[group]==lower,"Collision-aware release restores original tank assembly");sim.refresh();check(sim.activation.playerOrders(group,0)&&sim.drive.select(root),"Radar reattachment restores player readiness and selection");
  check(sim.destination(103,101),"Reassembled original tank accepts a fresh normal order");for(int i=0;i<500;i++){sim.step();if(std::hypot(physics.position(root).x-103,physics.position(root).z-101)<.2)break;}check(std::hypot(physics.position(root).x-103,physics.position(root).z-101)<.3,"Reassembled original tank actually reaches destination");
  const int engine=level.entityToPiece[8];level.syncComponents();const auto pixel=cranePixel(c,engine);Camera camera;camera.x=pixel[0]-320;camera.y=pixel[1]-240;check(sim.cranePointer(320,240,camera,true)&&crane.held<0&&crane.pendingClick,"Normal source-scene right-click queues without changing entities during input");sim.step();check(crane.held==engine&&!crane.pendingClick,"Source clock consumes the queued engine pickup");for(int i=0;i<100&&!crane.attached;i++)sim.step();check(crane.attached,"Original loose engine can seek and capture");
  const auto before=physics.position(engine);check(!sim.cranePointer(320,20,camera,true)&&crane.held==engine&&!crane.pendingClick,"HUD cannot queue release of a source load");crane.pointer(pixel[0]+48,pixel[1]+24);check((physics.position(engine)-before).length()>1,"Shared carried source component follows world target");check(sim.cranePointer(368,264,camera,true)&&crane.held==engine&&crane.pendingClick,"Source drop remains queued until the simulation phase");sim.step();check(crane.held<0&&!crane.pendingClick,"Source drop consumes once on the normal component clock");for(int i=0;i<300&&physics.moving(engine);i++)sim.step();check(crane.held<0&&!physics.moving(engine)&&!c.pieces[engine].airborne,"Released source engine falls and settles through actual terrain/scene contacts");
  sim.render();check(sim.bird.instances().size()==2&&std::count(level.entityAt.begin(),level.entityAt.end(),82)==2,"Shared source bird/magnet renders as two independently sorted meshes");check(level.sourceIndices[engine]==8&&level.data.entities[8].source==std::array<int32_t,3>{6062080,170544,6782976},"Runtime carry/drop does not rewrite source identity/position");
 }
 level.components.pieces=pieces;level.components.stacks=stacks;level.syncComponents();
 {
  LevelSimulation sim(level);auto& c=level.components;auto& crane=sim.carrier;auto& physics=sim.physics;const int tracks=level.entityToPiece[0],engine=level.entityToPiece[8],radar=level.entityToPiece[16];
  // These are actual source records, assembled through ordinary seek/drop
  // and collision code at the original loose track position.
  auto dropOnto=[&](int id,int target){check(crane.grab(id),"Pickup actual loose source component for construction");for(int i=0;i<100&&!crane.attached;i++)sim.step();check(crane.attached,"Loose construction component captures");level.syncComponents();const auto p=cranePixel(c,target);crane.pointer(p[0],p[1]);check(crane.release(),"Release construction component onto source target");for(int i=0;i<300&&c.pieces[id].group!=tracks;i++)sim.step();check(c.pieces[id].group==tracks,"Actual collision drop builds source assembly");};
  const int savedEra=c.pieces[engine].era;c.pieces[engine].era=1;check(!c.stack(engine,tracks,true),"Source cross-era components cannot assemble");c.pieces[engine].era=savedEra;c.pieces[engine].state|=1;check(!c.stack(engine,tracks,true),"Source locked component cannot assemble");c.pieces[engine].state&=~1;
  dropOnto(engine,tracks);dropOnto(radar,engine);sim.refresh();check(sim.activation.playerOrders(tracks,0)&&sim.drive.select(tracks),"New source-built tank registers radar ownership and movement readiness");
  const int yaw=(c.pieces[tracks].yaw+c.pieces[tracks].turn*256+c.pieces[tracks].spinYaw)&4095;for(int id:c.stacks[tracks])check(((c.pieces[id].yaw+c.pieces[id].turn*256+c.pieces[id].spinYaw)&4095)==yaw,"Assembly resets relative yaw while preserving each source yaw field");
  const auto origin=physics.position(tracks);bool ordered=false;double gx=0,gz=0;for(const auto delta:{std::array<double,2>{3,0},{-3,0},{0,3},{0,-3}})if(sim.destination(origin.x+delta[0],origin.z+delta[1])){ordered=true;gx=origin.x+delta[0];gz=origin.z+delta[1];break;}check(ordered,"Newly assembled source tank finds an ordinary local land order");for(int i=0;i<600;i++){sim.step();if(std::hypot(physics.position(tracks).x-gx,physics.position(tracks).z-gz)<.2)break;}check(std::hypot(physics.position(tracks).x-gx,physics.position(tracks).z-gz)<.3,"Newly assembled source tank actually drives with shared TankDrive");Camera camera;level.focus(camera,level.sourceIndices[engine]);const auto focused=c.focus(engine);check(focused[0]>=camera.x&&focused[0]<camera.x+W&&focused[1]>=camera.y&&focused[1]<camera.y+H,"Source member focus follows its current assembly after pickup/attachment/movement");
  level.syncComponents();const auto radarPixel=cranePixel(c,radar);crane.pointer(radarPixel[0],radarPixel[1]);
  check(sim.destination(gx,gz)&&sim.carrierMagnet(0),"Moving-ready source tank receives an original magnet dismantle request");sim.step();
  check(crane.held==radar&&c.pieces[radar].group!=tracks&&!sim.activation.playerOrders(tracks,0)&&sim.drive.selected<0&&sim.drive.orders[tracks].route.empty(),"Magnet detaches only the top radar and invalidates stale tank orders in the same phase");
  check(!physics.driven[tracks]&&physics.driveVelocity[tracks].length()==0,"Dismantled source tank loses propulsion while retaining independent slope/contact response");
  for(int tick=0;tick<120&&!crane.attached;tick++)sim.step();check(crane.attached,"Dismantled source radar reaches contact capture");
  check(c.pieces[radar].state&8,"Original source magnet retains seeking suppression while carrying");
  for(int tick=0;tick<12&&c.pieces[radar].assemblyLockTicks;tick++)sim.step();check(!(c.pieces[radar].state&1),"Source dismantling lock expires on the shared clock while the part is carried");
  bool offset=false;for(const auto delta:{std::array<double,2>{1.5,0},{-1.5,0},{0,1.5},{0,-1.5}})if(crane.tryPhysicalPose({crane.x+delta[0],crane.y+1,crane.z+delta[1]},crane.yaw)){offset=true;break;}
  check(offset,"Shared rig/load sweep permits an off-center release near the actual source tank");const auto releasePoint=physics.position(radar);
  check(sim.carrierMagnet(0),"Original switch-off drops radar beside the remaining assembly");sim.step();
  check(!(c.pieces[radar].state&8)&&c.pieces[radar].group!=tracks,"Source switch-off restores independent component state before attraction");
  sim.step();check(std::hypot(physics.position(radar).x-physics.position(tracks).x,physics.position(radar).z-physics.position(tracks).z)<std::hypot(releasePoint.x-physics.position(tracks).x,releasePoint.z-physics.position(tracks).z),"Normal source entity clock attracts an off-center airborne radar toward its assembly");
  for(int tick=0;tick<400&&c.pieces[radar].group!=tracks;tick++)sim.step();sim.refresh();check(c.pieces[radar].group==tracks&&sim.activation.playerOrders(tracks,0)&&sim.drive.select(tracks),"Contact drop reassembles source tank and restores local ownership/readiness");
  check(sim.destination(origin.x,origin.z),"Reassembled tank accepts a fresh destination after magnet dismantling");for(int tick=0;tick<600;tick++){sim.step();if(std::hypot(physics.position(tracks).x-origin.x,physics.position(tracks).z-origin.z)<.2)break;}check(std::hypot(physics.position(tracks).x-origin.x,physics.position(tracks).z-origin.z)<.3,"Magnet-modified source tank moves through the shared driver again");
 }
 level.components.pieces=pieces;level.components.stacks=stacks;level.syncComponents();std::cout<<checks<<" source carrier/component lifecycle checks passed\n";
}
void levelResourceTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);sim.physicalInput();auto& c=level.components;auto& physics=sim.physics;auto& crane=sim.carrier;const int initial=int(c.pieces.size());
 check(initial==72&&std::count_if(sim.sceneBodies.begin(),sim.sceneBodies.end(),[](int id){return id>=0;})==0,"Unrequested resources retain accepted source scene instances and static contacts");
 int rocks=0,sheep=0;for(size_t i=0;i<physics.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))){const auto& e=level.data.entities[physics.world.sourceObstacles[i][1]];if(e.subtype==0)rocks++;else sheep++;}check(rocks==14&&sheep==15,"Original fourteen boulders and fifteen sheep have eligible resource adapters");
 for(int type:{0,4}){
  int obstacle=-1;for(size_t i=0;i<physics.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[physics.world.sourceObstacles[i][1]].subtype==type){obstacle=int(i);break;}check(obstacle>=0,"Original requested resource subtype is present");const int source=physics.world.sourceObstacles[obstacle][1];const auto record=level.data.entities[source];const auto oldCount=c.pieces.size();
  physics.protectedObstacles.resize(physics.world.obstacles.size(),false);physics.protectedObstacles[obstacle]=true;check(sim.registerResource(obstacle)<0&&c.pieces.size()==oldCount,"Protected scenery cannot enter the carrier lifecycle");physics.protectedObstacles[obstacle]=false;
  crane.x=record.source[0]/65536.0;crane.z=record.source[2]/65536.0;crane.y=record.source[1]/65536.0+10;check(sim.carrierMagnet(0)&&c.pieces.size()==oldCount,"Resource arming waits for the normal source clock");sim.step();
  const int id=sim.sceneBodies[obstacle];if(id<0)std::cerr<<"Resource selection diagnostic: type="<<type<<" source="<<source<<" held="<<crane.held<<" status="<<crane.status<<'\n';check(id>=initial&&crane.held==id,"Source candidate query registers and seeks the actual whole resource");
  check(c.pieces[id].entityType==9&&c.pieces[id].kind==-1&&physics.world.parts[id].mass==physics.world.obstacles[obstacle].mass,"Resource keeps original type/mass without becoming a tank part");
  check(!physics.obstacleAlive[obstacle]&&std::none_of(level.staticScene.begin(),level.staticScene.end(),[&](const auto& item){return item.second.second==source;}),"Dynamic registration retires exactly the original static collider and draw instance");
  check(level.sourceIndices[id]==source&&level.entityToPiece[source]==id&&level.data.entities[source].source==record.source,"Runtime resource retains immutable original source identity and position");
  check(!c.stack(id,0,true)&&!sim.drive.select(id),"Carried resource cannot assemble into or activate a tank");
  for(int tick=0;tick<160&&!crane.attached;tick++)sim.step();if(!crane.attached)std::cerr<<"Resource capture diagnostic: type="<<type<<" source="<<source<<" y="<<physics.position(id).y<<" crane="<<crane.y<<" contacts="<<physics.contacts<<" physics="<<physics.status<<" status="<<crane.status<<'\n';check(crane.attached,"Original resource captures through shared resolved magnet contact");
  check(crane.rigMass==crane.art.mass+physics.world.parts[id].mass&&sim.activation.parts[id].carrierSource==sim.playerCarrier.source,"Whole resource adds original mass and carrier parent metadata");
  const auto before=physics.position(id);check(crane.tryPhysicalPose({crane.x+.25,crane.y,crane.z},crane.yaw),"Captured resource uses collision-checked shared parent translation");check(std::abs(physics.position(id).x-before.x-.25)<1.0/65536,"Whole resource follows the shared carrying transform");
  sim.carrierMagnet(0);sim.step();check(crane.held<0&&!crane.magnetArmed&&physics.moving(id),"Whole-resource drop restores independent physics");for(int tick=0;tick<400&&physics.moving(id);tick++)sim.step();check(!physics.moving(id)&&level.data.entities[source].source==record.source,"Dropped resource settles against actual source terrain without changing its source record");
  sim.render();check(level.poses[source].sprite>=0&&level.entityToGroup[source]==id,"Dropped resource stays in shared rendering and dynamic targeting");
  // Return to the real current body position for repick, not its saved pose.
  const auto dropped=physics.position(id);crane.x=dropped.x;crane.z=dropped.z;crane.y=dropped.y+10;sim.carrierMagnet(0);sim.step();check(crane.held==id&&c.pieces.size()==oldCount+1,"Subsequent pickup reuses one resource identity without duplicating contacts");sim.carrierMagnet(0);sim.step();
 }
 for(size_t obstacle=0;obstacle<physics.world.obstacles.size();obstacle++)if(sim.resourceObstacle(int(obstacle))){const auto original=physics.box(physics.world.obstacles[obstacle]);const int count=int(c.pieces.size());const auto oldVelocity=physics.states.back().velocity;const bool oldMoving=physics.states.back().moving;const int previous=int(physics.states.size())-1;const int id=sim.registerResource(int(obstacle));const auto current=physics.box(id);check(physics.states[previous].moving==oldMoving&&(physics.states[previous].velocity-oldVelocity).length()==0,"Runtime body registration preserves unrelated contact motion");
  check(id==count&&current.center.x==original.center.x&&current.center.y==original.center.y&&current.center.z==original.center.z&&current.half.x==original.half.x&&current.half.y==original.half.y&&current.half.z==original.half.z,"Every registered resource preserves prepared initial collision geometry");check(sim.registerResource(int(obstacle))==id&&c.pieces.size()==size_t(count+1),"Repeated registration is idempotent");}
 check(c.pieces.size()==size_t(initial+rocks+sheep)&&physics.states.size()==c.pieces.size()&&sim.drive.orders.size()==c.pieces.size(),"Shared body/contact/order storage covers all original grabbable resources");
 std::cout<<checks<<" original resource registration and crane lifecycle checks passed\n";
}
void levelResourceContactTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& p=sim.physics;auto& c=level.components;
 int rock=-1;for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==0){rock=sim.registerResource(int(i));break;}check(rock>=0,"Original boulder registers through the shared source body adapter");const auto dormant=c.pieces[rock];const auto dormantPosition=p.position(rock);sim.step();check((p.position(rock)-dormantPosition).length()==0&&c.pieces[rock].pitch==dormant.pitch&&c.pieces[rock].roll==dormant.roll&&!p.states[rock].moving,"Dormant promotion preserves the accepted source pose until a real impulse");
 const int engine=level.entityToPiece[8];int obstacle=-1;ContactVector start;
 // Select an actual unmodified source sheep with an unobstructed vertical
 // approach. This is a contact regression, not a new game spawn or demo.
 for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==4){const auto body=p.box(p.world.obstacles[i]);const auto pos=p.position(engine);const ContactVector candidate{body.center.x,body.center.y+body.half.y-p.world.parts[engine].bounds[2]/65536.0+1,body.center.z},rockStart{body.center.x,body.center.y+body.half.y-p.world.parts[rock].bounds[2]/65536.0+2,body.center.z};const auto hit=p.worldSweep(p.box(engine,candidate-pos),{0,-2,0},c.pieces[engine].group),rockHit=p.worldSweep(p.box(rock,rockStart-p.position(rock)),{0,-3,0},rock);if(hit.obstacle==&p.world.obstacles[i]&&rockHit.obstacle==hit.obstacle){obstacle=int(i);start=candidate;break;}}
 check(obstacle>=0,"An original sheep has a clear source-world contact approach");const int source=p.world.sourceObstacles[obstacle][1];const auto record=level.data.entities[source];const int initial=int(c.pieces.size());
 const auto savedEngine=c.pieces[engine];const double roof=start.y+p.world.parts[engine].bounds[2]/65536.0-.5;ContactObstacle wall{3,-1,{int(start.x*65536),int(roof*65536),int(start.z*65536)},0,{-2*65536,2*65536,-1024,1024,-2*65536,2*65536},4,65536};p.world.obstacles.push_back(wall);p.obstacleAlive.push_back(1);p.translate(engine,start-p.position(engine));p.launch(engine);for(int tick=0;tick<12;tick++)sim.step();check(sim.sceneBodies[obstacle]<0&&int(c.pieces.size())==initial,"An intervening solid blocks contact-time activation of the resource behind it");p.world.obstacles.pop_back();p.obstacleAlive.pop_back();c.pieces[engine]=savedEngine;p.states[engine]={};
 p.translate(engine,start-p.position(engine));p.launch(engine,{.05,0,0});for(int tick=0;tick<40&&sim.sceneBodies[obstacle]<0;tick++)sim.step();const int sheep=sim.sceneBodies[obstacle];
 check(sheep==initial&&c.pieces[sheep].entityType==9&&c.pieces[sheep].variant==4,"Real falling-body contact activates an untouched source sheep without magnet selection");
 check(!p.obstacleAlive[obstacle]&&level.data.entities[source].source==record.source&&level.sourceIndices[sheep]==source,"Contact promotion preserves source identity and retires the old scene collider");for(int tick=0;tick<30&&!p.states[sheep].moving;tick++)sim.step();check(p.states[sheep].moving&&c.pieces[sheep].active,"Contact impulse wakes the promoted body instead of treating it as an anchored prop");
 // Clear only the test's incoming engine from this source approach. Other
 // source actors, contact records and world restrictions remain in place.
 p.translate(engine,{4,8,0});p.states[engine]={};c.pieces[engine].airborne=false;
 auto settle=[&](int id){const auto point=p.position(id);p.translate(c.pieces[id].group,{0,p.world.height(point.x,point.z)/65536.0-(point.y+p.world.parts[id].bounds[2]/65536.0),0});p.states[c.pieces[id].group]={};p.states[c.pieces[id].group].grounded=true;c.pieces[id].airborne=false;};
 p.translate(sheep,ContactVector{record.source[0]/65536.0,record.source[1]/65536.0,record.source[2]/65536.0}-p.position(sheep));settle(sheep);const auto target=p.position(sheep);const double top=p.box(sheep).center.y+p.box(sheep).half.y;const auto originalRock=level.data.entities[level.sourceIndices[rock]].source;p.translate(rock,ContactVector{target.x,top-p.world.parts[rock].bounds[2]/65536.0+2,target.z}-p.position(rock));p.states[rock]={};c.pieces[rock].airborne=false;
 check(!sim.resourceContact(rock,sheep),"A grounded boulder does not receive airborne crush behavior");p.launch(rock);p.launch(sheep);check(!sim.resourceContact(rock,sheep),"An airborne sheep is not crushed by the grounded-target rule");settle(sheep);
 p.states[rock].grounded=true;check(!sim.resourceContact(rock,sheep),"Ground-supported moving bodies are not misclassified by the portable airborne visual flag");p.states[rock].grounded=false;
 check(!sim.resourceContact(sheep,engine),"Sheep/component contact does not invent a boulder crush outcome");
 for(int tick=0;tick<100&&c.pieces[sheep].active;tick++)sim.step();if(c.pieces[sheep].active){const auto r=p.position(rock),s=p.position(sheep);std::cerr<<"Crush diagnostic: rock="<<r.x<<","<<r.y<<","<<r.z<<" target="<<s.x<<","<<s.y<<","<<s.z<<" airborne="<<c.pieces[rock].airborne<<" grounded="<<p.states[rock].grounded<<" contacts="<<p.contacts<<" status="<<p.status<<'\n';}check(!c.pieces[sheep].active&&c.stacks[sheep].empty()&&!p.states[sheep].moving,"Actual falling-boulder contact retires the original grounded sheep through shared lifecycle handling");
 check(c.pieces[rock].active&&level.data.entities[level.sourceIndices[rock]].source==originalRock,"Crushing leaves the original boulder active and source data immutable");sim.render();check(level.poses[source].sprite<0&&std::find(level.entityAt.begin(),level.entityAt.end(),source)==level.entityAt.end(),"Destroyed body leaves shared rendering and picking without a ghost instance");
 check(!sim.carrier.allowed(sheep)&&!sim.drive.select(sheep)&&!p.retireSingleton(sheep),"Destroyed resource cannot be picked up, controlled or retired twice");
 // The same recovered dispatch applies to an independent tank component.
 p.translate(engine,ContactVector{target.x,target.y-p.world.parts[engine].bounds[2]/65536.0,target.z}-p.position(engine));settle(engine);const auto enginePoint=p.position(engine);p.translate(rock,ContactVector{enginePoint.x,p.box(engine).center.y+p.box(engine).half.y-p.world.parts[rock].bounds[2]/65536.0+2,enginePoint.z}-p.position(rock));p.launch(rock);
 for(int tick=0;tick<100&&c.pieces[engine].active;tick++)sim.step();check(!c.pieces[engine].active&&c.stacks[engine].empty(),"Falling boulder crushes a grounded independent component through the same original contact rule");
 for(const auto& group:c.stacks)if(group.size()>1)check(!p.retireSingleton(group.front()),"Singleton retirement cannot silently delete an assembled tank member");
 check(sim.registerResource(obstacle)==sheep&&!c.pieces[sheep].active&&p.removals.empty(),"Source identity remains idempotent and retired bodies are not resurrected");
 std::cout<<checks<<" source resource contact-activation and retirement checks passed\n";
}
void levelResourceDamageTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& p=sim.physics;auto& c=level.components;
 auto nextRock=[&](){for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==0)return sim.registerResource(int(i));return -1;};
 int group=-1,rock=nextRock();check(rock>=0,"Damage regression uses an original boulder body");
 for(const auto& a:sim.activation.assemblies)if(a.owner==0){const auto pos=p.position(c.stacks[a.group].front());const int top=c.stacks[a.group].back();const double y=p.box(top).center.y+p.box(top).half.y-p.world.parts[rock].bounds[2]/65536.0+2;const auto hit=p.worldSweep(p.box(rock,ContactVector{pos.x,y,pos.z}-p.position(rock)),{0,-3,0},rock);if(hit.group==a.group){group=a.group;break;}}
 check(group>=0,"Actual player assembly has a clear original-world boulder approach");const auto members=c.stacks[group];std::vector<int> health;for(int id:members){check(c.pieces[id].health.known&&c.pieces[id].health.value==c.pieces[id].health.maximum,"Source members receive original constructor health");health.push_back(c.pieces[id].health.value);}
 auto drop=[&](int id){const auto point=p.position(c.stacks[group].front());const auto top=p.box(c.stacks[group].back());p.translate(id,ContactVector{point.x,top.center.y+top.half.y-p.world.parts[id].bounds[2]/65536.0+2,point.z}-p.position(id));p.launch(id);for(int tick=0;tick<100&&c.pieces[id].active;tick++)sim.step();};
 const auto source=level.data.entities[level.sourceIndices[rock]].source;int contacted=-1;const auto outcome=p.contactOutcome;p.contactOutcome=[&](int a,int b){if(a==rock&&c.pieces[b].group==group)contacted=b;return outcome(a,b);};drop(rock);p.contactOutcome=outcome;
 check(contacted==members.back()&&contacted!=members.front()&&level.entityToPiece[level.sourceIndices[contacted]]==contacted,"Actual source impact dispatch preserves the upper contacted component instead of substituting tracks");
 check(!c.pieces[rock].active&&c.stacks[rock].empty(),"A boulder breaks on actual assembled-tank contact instead of staying on its top");
 for(size_t i=0;i<members.size();i++)check(c.pieces[members[i]].health.value<health[i]&&c.pieces[members[i]].health.value>0,"One original boulder distributes persistent nonlethal damage across tank members");
 check(c.stacks[group]==members&&sim.drive.select(members.front()),"First nonlethal impact preserves original assembly grouping and player readiness");check(level.data.entities[level.sourceIndices[rock]].source==source,"Boulder breakage does not rewrite its serialized record");
 int radar=-1,engine=-1;for(int id:members){if(c.pieces[id].kind==3)radar=id;if(c.pieces[id].kind==1)engine=id;}
 check(radar>=0&&engine>=0,"Original assembly supplies its radar and engine for lifecycle cases");c.pieces[radar].health.value=1;const auto point=p.position(members.front());check(sim.destination(point.x,point.z),"A real tank order exists before damage changes readiness");rock=nextRock();check(rock>=0,"Second impact reuses another original source boulder");drop(rock);
 check(!c.pieces[radar].active&&sim.drive.selected<0&&sim.drive.orders[group].route.empty()&&!p.driven[group],"Lethal radar damage clears selection, stale orders and propulsion in the same source tick");
 check(c.stacks[group].size()==members.size()-1&&c.pieces[engine].active,"A valid adjacent tracks/engine pair keeps the surviving wrapper");
 c.pieces[engine].health.value=1;DamagePacket lethal{};lethal[0]=4096;std::vector<std::pair<int,ContactVector>> survivors;for(int id:c.stacks[group])if(id!=engine)survivors.push_back({id,p.position(id)});sim.damagePart(engine,lethal);p.flushRemovals();sim.refresh();sim.drive.revalidate();
 check(!c.pieces[engine].active,"Shared health retirement removes the damaged engine");for(const auto& item:survivors){check(c.pieces[item.first].active&&c.pieces[item.first].group==item.first&&c.stacks[item.first]==std::vector<int>{item.first},"Loss of the last valid adjacent assembly pair releases independent survivors");check((p.position(item.first)-item.second).length()==0,"Wrapper breakup preserves composed world positions");}
 sim.render();check(level.poses[level.sourceIndices[radar]].sprite<0&&level.poses[level.sourceIndices[engine]].sprite<0,"Destroyed members leave shared rendering");
 // Real original boulders, with deliberately offset releases. The old box
 // first-hit response kept these on the lower boulder indefinitely.
 int lower=-1;ContactVector base;rock=nextRock();check(rock>=0,"Rock-support regression uses another original boulder");
 for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==0){const auto box=p.box(p.world.obstacles[i]);const ContactVector start{box.center.x+.35,box.center.y+box.half.y-p.world.parts[rock].bounds[2]/65536.0+2,box.center.z};const auto hit=p.worldSweep(p.box(rock,start-p.position(rock)),{0,-3,0},rock);if(hit.obstacle==&p.world.obstacles[i]){lower=sim.registerResource(int(i));base=p.position(lower);break;}}
 check(lower>=0,"Actual source boulder pair has a clear offset release path");const auto upperPose=c.pieces[rock],lowerPose=c.pieces[lower];
 for(double offset:{.05,.65,-.4}){c.pieces[rock]=upperPose;c.pieces[lower]=lowerPose;p.states[rock]={};p.states[lower]={};const auto top=p.box(lower);p.translate(rock,ContactVector{base.x+offset,top.center.y+top.half.y-p.world.parts[rock].bounds[2]/65536.0+2,base.z}-p.position(rock));const auto normal=p.bodyResponseNormal(rock,lower,{0,1,0});check(normal.x*offset>0&&normal.y>0,"Recovered root-to-root resource response retains the lateral offset");p.launch(rock);double movement=0;
  for(int tick=0;tick<600;tick++){const auto before=p.position(rock);sim.step();movement=std::max(movement,(p.position(rock)-before).length());if(!p.moving(rock)&&p.position(rock).y+p.world.parts[rock].bounds[2]/65536.0<p.box(lower).center.y+p.box(lower).half.y-.2)break;}
  const auto upper=p.box(rock),bottom=p.box(lower);if(!(upper.center.y-upper.half.y<bottom.center.y+bottom.half.y-.2))std::cerr<<"Boulder support diagnostic: offset="<<offset<<" upper="<<p.position(rock).x<<","<<p.position(rock).y<<" lower="<<p.position(lower).x<<","<<p.position(lower).y<<" velocity="<<p.states[rock].velocity.x<<","<<p.states[rock].velocity.y<<'\n';
  check(c.pieces[rock].active&&c.pieces[lower].active,"Boulder-on-boulder collision does not invoke tank destruction damage");check(upper.center.y-upper.half.y<bottom.center.y+bottom.half.y-.2&&!contactOverlap(upper,bottom),"An offset dropped boulder rolls away instead of remaining stacked");check(movement<2,"Boulder support recovery advances through bounded physics motion");
 }
 std::cout<<checks<<" source boulder damage, breakup and support checks passed\n";
}
void levelParentResourceTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& p=sim.physics;auto& c=level.components;auto& crane=sim.carrier;std::vector<int> rocks;
 for(size_t i=0;i<p.world.obstacles.size()&&rocks.size()<2;i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==0)rocks.push_back(sim.registerResource(int(i)));
 check(rocks.size()==2,"Parent response uses two original Stone Age boulders");const int load=rocks[0],incoming=rocks[1];const auto originalLoad=level.data.entities[level.sourceIndices[load]].source,originalIncoming=level.data.entities[level.sourceIndices[incoming]].source;const auto point=p.position(load);crane.x=point.x;crane.z=point.z;crane.y=point.y+10;crane.magnetControl=crane.magnetArmed=true;check(crane.grab(load,true),"Original neutral boulder remains eligible for shared magnet pickup");
 for(int tick=0;tick<100&&!crane.attached;tick++)sim.step();check(crane.attached&&crane.held==load&&crane.loadFrame,"Source boulder captures through the real magnet/contact lifecycle");crane.motion.commanded=true;check(crane.tryPhysicalPose({crane.x,20,crane.z},crane.yaw,true),"Loaded parent has a checked clear approach above actual source terrain");sim.refresh();check(sim.activation.parts[load].carrierSource==sim.playerCarrier.source&&!sim.activation.parts[load].independent,"Captured source identity is attached to its actual carrier");
 const auto a=p.box(load),b=p.box(incoming);p.translate(incoming,{a.center.x+a.half.x+b.half.x+.05-b.center.x,a.center.y-b.center.y,a.center.z-b.center.z});p.launch(incoming,{-.75,0,0});crane.motion.commanded=true;const auto pose=p.position(load);int leafDispatch=0;const auto outcome=p.contactOutcome;p.contactOutcome=[&](int first,int second){leafDispatch++;return outcome(first,second);};crane.step();p.contactOutcome=outcome;
 check(leafDispatch==0,"Carried source contact dispatches as a carrier root rather than an independent resource crush/tank-damage pair");
 check(crane.motion.contacted&&crane.motion.velocity.x<0,"Actual source boulder impact transfers response into the combined physical carrier");check(crane.attached&&crane.held==load&&!p.states[load].moving&&p.states[load].velocity.length()==0&&(p.position(load)-pose).length()==0,"Source carried boulder stays parented without independent motion or a position reset");
 check(c.pieces[load].active&&c.pieces[incoming].active&&c.pieces[load].health.value==c.pieces[load].health.maximum,"Ordinary carried boulder contact does not invent tank/crush destruction");check(p.parentBody.group<0&&!p.parentBody.velocity,"Source collision leaves no dangling parent alias between phases");const auto response=crane.motion.velocity;check(crane.release(false)&&(p.states[load].velocity-response).length()==0,"Original boulder drop inherits the parent response from its last contact");sim.refresh();check(sim.activation.parts[load].independent&&sim.activation.parts[load].carrierSource<0,"Release restores original resource independence");check(level.data.entities[level.sourceIndices[load]].source==originalLoad&&level.data.entities[level.sourceIndices[incoming]].source==originalIncoming,"Parent interaction preserves both immutable source records");
 std::cout<<checks<<" source carried-resource parent response checks passed\n";
}
void levelWheelSheepTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& p=sim.physics;auto& c=level.components;int group=-1,sheep=-1;
 for(const auto& a:sim.activation.assemblies)if(a.owner==0){group=a.group;break;}check(group>=0,"Tracks/sheep regression uses an actual original player assembly");const auto members=c.stacks[group];const int tracks=members.front(),top=members.back();for(int id:members)check(p.motion(id).freeKnown()&&!p.motion(id).isFree(),"Original parented members initialize with cleared child free-motion bits");
 ContactVector above;bool launched=false;const auto origin=p.position(tracks);
 for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==4){const int candidate=sim.registerResource(int(i));p.launch(candidate);launched=p.motion(candidate).freeKnown()&&p.motion(candidate).isFree();for(int tick=0;tick<400&&p.moving(candidate);tick++)sim.step();if(p.moving(candidate))continue;const auto point=p.position(candidate);const auto target=p.box(candidate);const ContactVector start{point.x,target.center.y+target.half.y-p.world.parts[tracks].bounds[2]/65536.0+1,point.z};const auto hit=p.worldSweep(p.box(tracks,start-origin),{0,-2,0},group);if(hit.group==candidate){sheep=candidate;above=start;break;}}
 check(sheep>=0,"Original source sheep has a clear real-world tracks approach after settling");const auto record=level.data.entities[level.sourceIndices[sheep]].source;check(launched,"Actual free-body launch establishes the resource motion bit");check(!p.moving(sheep)&&p.motion(sheep).freeKnown()&&!p.motion(sheep).isFree(),"Source terrain settling clears the independent sheep motion bit");p.translate(group,above-origin);p.launch(tracks);check(p.rootMotion(group).freeKnown()&&p.rootMotion(group).isFree()&&!p.motion(tracks).isFree(),"Wrapper launch wakes its own motion without waking a parented tracks child");
 check(!sim.resourceContact(top,sheep)&&c.pieces[sheep].active,"Radar contact cannot impersonate48c500's first tracks leaf");const auto targetMode=p.leafMotion[sheep];p.leafMotion[sheep]={};check(!sim.resourceContact(tracks,sheep),"Unknown target motion refuses unsupported wheel crushing");p.leafMotion[sheep]=targetMode;p.requestRootMotion(sheep,true);check(!sim.resourceContact(tracks,sheep),"A free-moving sheep cannot receive the grounded-target destruction rule");p.leafMotion[sheep]=targetMode;
 p.requestRootMotion(group,false);for(int id:members)c.pieces[id].airborne=true;check(!sim.resourceContact(tracks,sheep),"A visual airborne flag cannot enable grounded-wrapper crushing");p.requestRootMotion(group,true);for(int id:members)c.pieces[id].airborne=false;
 for(int tick=0;tick<100&&c.pieces[sheep].active;tick++)sim.step();check(!c.pieces[sheep].active&&c.stacks[sheep].empty(),"Actual falling tracks contact destroys the grounded source sheep through the shared deferred lifecycle");check(c.stacks[group]==members&&std::all_of(members.begin(),members.end(),[&](int id){return c.pieces[id].active&&!p.motion(id).isFree();}),"Tracks/sheep contact preserves the tank wrapper and independent child-mode semantics");check(level.data.entities[level.sourceIndices[sheep]].source==record,"Tracks/sheep destruction retains original sheep provenance");
 for(int tick=0;tick<200&&p.rootMotion(group).isFree();tick++)sim.step();check(p.rootMotion(group).freeKnown()&&!p.rootMotion(group).isFree()&&sim.drive.select(tracks),"Surviving original tank settles and remains eligible for player commands");const auto landed=p.position(tracks);check(sim.destination(landed.x,landed.z),"Subsequent ordinary tank orders remain available after supported contact");
 std::cout<<checks<<" source root-motion and tracks/sheep checks passed\n";
}
void levelHealthLifecycleTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");check(std::all_of(level.activation.assemblies.begin(),level.activation.assemblies.end(),[](const auto& a){return !a.health.known&&a.health.members>0;}),"Inert level loading does not invent initialized assembly health");LevelSimulation sim(level);auto& p=sim.physics;auto& c=level.components;
 int foreign=0;for(const auto& a:sim.activation.assemblies){const auto total=c.health(a.group);check(a.health.known&&a.health.current==total.current&&a.health.maximum==total.maximum&&a.health.members==int(c.stacks[a.group].size()),"Activation exposes current shared member health without changing ownership/readiness");for(int id:c.stacks[a.group]){const auto& part=c.pieces[id];const int expected=part.era==sim.playerCarrier.era?part.health.maximum:part.health.maximum>>1;check(part.health.value==expected,"Original source component constructor respects the active player era");if(part.era!=sim.playerCarrier.era)foreign++;}}
 check(foreign==44,"All44 original off-era assembled members receive the recovered starting-health penalty");
 auto rock=[&](){for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==0)return sim.registerResource(int(i));return -1;};int group=-1,id=rock();check(id>=0&&c.pieces[id].health.value==c.pieces[id].health.maximum,"Boulder construction does not inherit a component-only era penalty");
 for(const auto& a:sim.activation.assemblies)if(a.owner==0){const auto point=p.position(c.stacks[a.group].front());const auto top=p.box(c.stacks[a.group].back());const ContactVector start{point.x,top.center.y+top.half.y-p.world.parts[id].bounds[2]/65536.0+2,point.z};if(p.worldSweep(p.box(id,start-p.position(id)),{0,-3,0},id).group==a.group){group=a.group;break;}}
 check(group>=0,"Repeated impact case uses a clear original-world player tank approach");const auto members=c.stacks[group];check(members.size()==4&&c.health(group).current==4096&&c.health(group).maximum==4096,"Actual four-part player tank starts with the recovered4096 total health");check(sim.drive.select(members.front()),"Fresh source player assembly remains selectable");
 for(int strike=1;strike<=3;strike++){if(strike>1)id=rock();check(id>=0,"Successive hits use separate original source boulders");const auto source=level.data.entities[level.sourceIndices[id]].source;const auto point=p.position(c.stacks[group].front());const auto top=p.box(c.stacks[group].back());p.translate(id,ContactVector{point.x,top.center.y+top.half.y-p.world.parts[id].bounds[2]/65536.0+2,point.z}-p.position(id));p.launch(id);for(int tick=0;tick<100&&c.pieces[id].active;tick++)sim.step();check(!c.pieces[id].active&&level.data.entities[level.sourceIndices[id]].source==source,"Each real tank contact breaks its boulder without changing source identity");
  const int expected=1024-strike*384;for(int part:members)check(c.pieces[part].health.value==expected&&c.pieces[part].active==(expected>=0),"Recovered full-health four-part impact yields640,256,then-128 per equally protected member");
  if(strike<3){const auto* a=sim.activation.assembly(group);check(a&&a->health.known&&a->health.current==4*expected&&a->health.maximum==4096&&sim.drive.stats(group).active,"Nonlethal hits update parent health while preserving movement readiness");}else check(c.stacks[group].empty()&&!sim.activation.assembly(group)&&sim.drive.selected<0&&sim.drive.orders[group].route.empty()&&!p.driven[group]&&c.health(group).members==0,"Simultaneous lethal member damage removes the wrapper and clears stale control state");
 }
 std::cout<<checks<<" source health initialization, aggregate and repeated-impact checks passed\n";
}
void levelSourceCombatTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 LoadedLevel level("L:0");LevelSimulation sim(level);auto& c=level.components;auto& combat=*sim.combat;auto& p=sim.physics;
 for(int type:{2,8}){SourceWeaponClock clock;std::vector<int> shots;for(int tick=1;tick<=220;tick++){const auto events=clock.step(combat.data.weapons[type],true,true);if(events.shots)shots.push_back(tick);}check(shots.size()>=2&&shots[0]==(type==2?8:5)&&shots[1]-shots[0]==(type==2?103:21),"Source weapon programs preserve transition-only ticks and original cadence");SourceWeaponClock cancelled;for(int tick=0;tick<3;tick++)cancelled.step(combat.data.weapons[type],true,true);int emitted=0;for(int tick=0;tick<110;tick++)emitted+=cancelled.step(combat.data.weapons[type],false,false).shots;check(!emitted&&!cancelled.firing,"Lost target finishes cooldown without emitting a shot");}
 for(int mode=0;mode<4;mode++){auto bytes=sourceCombatBytes(".bin");if(mode==0)bytes.pop_back();if(mode==1)bytes[4]=2;if(mode==2)bytes[8]=79;if(mode==3)bytes[24]=3;bool refused=false;try{decodeSourceCombat(bytes);}catch(const std::exception&){refused=true;}check(refused,"Mixed source weapon companions refuse initialization");}
 const int emitter=level.entityToPiece[38],group=c.pieces[emitter].group,target=level.entityToPiece[43],other=c.pieces[target].group;
 check(c.pieces[emitter].variant==8&&c.pieces[target].variant==2&&combat.targetMember(other)==target,"Original source tank target resolves its weakest weapon first");
 check(!combat.command(group,emitter)&&!combat.command(-1,target),"Self and missing shooter commands cannot mutate source attack state");
 check(combat.command(other,emitter),"Original artillery accepts a target for range gating");for(int tick=0;tick<10;tick++)combat.step();check(combat.fired==0,"Artillery cannot fire inside its recovered six-unit minimum range");combat.cancel(other);
 sim.physicalInput();check(sim.drive.select(emitter),"Live player tank can be selected for physical attack context");sim.context={1,other,p.position(target)};sim.attackPending=true;
 check(sim.canAttackContext()&&sim.applyContext()&&combat.attacks[emitter].target==target,"Ctrl body command acquires a real source target without changing selection");
 std::vector<std::array<int,2>> sounds;p.sound=[&](const WorldSoundEvent& event){sounds.push_back({event.bank,event.sample});};
 bool rendered=false;for(int tick=0;tick<100&&!combat.hits;tick++){sim.step();if(!combat.instances(level.scene).empty())rendered=true;}
 check(combat.fired>0&&rendered,"Source weapon emits original projectile mesh through the shared scene");
 bool damaged=false;for(int id:c.stacks[other])damaged|=c.pieces[id].health.value<1024;check(combat.hits>0&&damaged,"Real source shot flies into a contacted member and applies original damage");
 check(std::find(sounds.begin(),sounds.end(),std::array<int,2>{0,4})!=sounds.end()&&std::find(sounds.begin(),sounds.end(),std::array<int,2>{4,36})!=sounds.end(),"Original source firing and body impact sounds reach shared audio");
 const auto pos=p.position(c.stacks[group].front());check(sim.destination(pos.x+2,pos.z)&&combat.attacks[emitter].target<0,"Ordinary movement replaces an active attack order");
 sim.clearDeviceInput();check(!sim.attackPending&&!sim.attackHeld,"Focus handoff discards sampled attack modifiers");
 combat.cancel(group);for(auto& shot:combat.shots)shot.active=false;
 const auto saved=p.position(c.stacks[group].front());p.translate(group,{0,0,-4});sim.refresh();const int arcFired=combat.fired,arcHits=combat.hits;check(combat.command(other,emitter),"Original artillery can target a tank beyond minimum range");for(int tick=0;tick<60&&combat.hits==arcHits;tick++)sim.step();check(combat.fired>arcFired&&combat.hits>arcHits,"Original arcing shot reaches a source body through shared flight/contact");combat.cancel(other);p.translate(group,saved-p.position(c.stacks[group].front()));sim.refresh();for(auto& shot:combat.shots)shot.active=false;
 check(combat.emit(emitter,target),"Direct trajectory can be allocated from the real original muzzle");auto& straight=*std::find_if(combat.shots.begin(),combat.shots.end(),[](const auto& shot){return shot.active;});check(straight.payload.type==8&&straight.life>=1&&ContactPhysics::componentDistance(straight.velocity)<=65536,"Direct source shot uses original speed and lifetime");
 const auto captured=straight.payload.factor;sim.tankStatus(group)->setRank(5);check(straight.payload.factor==captured,"In-flight shot retains allocation rank after shooter promotion");for(auto& shot:combat.shots)shot.active=false;
 check(combat.emit(target,emitter),"Arcing trajectory allocates from the second original weapon muzzle");auto& arc=*std::find_if(combat.shots.begin(),combat.shots.end(),[](const auto& shot){return shot.active;});const double vy=arc.velocity.y;const auto start=arc.position;combat.step();check(!arc.active||(arc.velocity.y==SourceCombat::quant(vy-.125)&&arc.position.y==SourceCombat::quant(start.y+arc.velocity.y)),"Original gravity is applied before ballistic movement");
 for(auto& shot:combat.shots)shot.active=true;const int before=combat.fired;check(!combat.emit(emitter,target)&&combat.fired==before,"Bounded projectile pool refuses overflow without losing existing shots");for(auto& shot:combat.shots)shot.active=false;
 c.pieces[target].health.value=0;const auto packet=sim.projectilePayload(emitter,8);check(sim.projectileHit(packet,target)&&p.protectedParts[target],"Zero health remains live until damage makes health negative");p.flushRemovals();check(!c.pieces[target].active,"Lethal source projectile joins existing component retirement");
 std::cout<<checks<<" source weapon cadence, flight, context, audio and impact checks passed\n";
}
void levelProjectileTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& c=level.components;auto& p=sim.physics;const int emitter=level.entityToPiece[38],victim=level.entityToPiece[44],group=c.pieces[emitter].group,targetGroup=c.pieces[victim].group;const auto original=level.data.entities[38].source;const auto members=c.stacks[targetGroup];check(emitter>=0&&victim>=0&&c.pieces[emitter].variant==8&&sim.tankStatus(group),"Payload case uses original source weapon8 and a separate player wrapper");sim.tankStatus(group)->setRank(1);const auto shot=sim.projectilePayload(emitter,8);check(shot.emitterSource==38&&shot.factor==68812&&shot.type==8,"Actual source emitter captures live wrapper rank and canonical provenance");sim.tankStatus(group)->setRank(5);sim.tankStatus(group)->flags=4;const auto next=sim.projectilePayload(emitter,8);check(next.factor==255588&&shot.factor==68812,"Old/new source shots separate allocation rank/status snapshots");sim.tankStatus(group)->flags=0;
 const int health=c.pieces[victim].health.value;check(sim.projectileHit(shot,victim)&&c.pieces[victim].health.value==health-235,"Original rank-one projectile packet joins contacted source member damage class");bool others=true;for(int id:members)if(id!=victim)others&=c.pieces[id].health.value==1024;check(others&&c.stacks[targetGroup]==members,"Direct shot affects its contacted member without inventing whole-wrapper impact distribution");
 auto area=shot;area.type=0;const auto oldArea=sim.projectileData.definitions[0].area;sim.projectileData.definitions[0].area=65536;const int previous=c.pieces[victim].health.value;check(!sim.projectileHit(area,victim)&&c.pieces[victim].health.value==previous,"Area-only direct skip leaves actual source health untouched");sim.projectileData.definitions[0].area=oldArea;
 auto* state=sim.tankStatus(group);state->setRank(2);state->kills=0;c.pieces[victim].health.value=1;check(sim.projectileHit(shot,victim)&&state->rank==1&&state->kills==3&&p.protectedParts[victim],"Lethal friendly component hit demotes at zero progress and queues shared cleanup");check(!sim.projectileHit(shot,victim)&&state->rank==1&&state->kills==3,"Pending retirement prevents repeat member damage and duplicate kill credit");p.flushRemovals();sim.refresh();check(!c.pieces[victim].active&&sim.tankStatus(group)->rank==1&&level.data.entities[38].source==original,"Shared retirement removes target while preserving shooter rank/provenance");
 const int engine=c.stacks[targetGroup][1];const int normal=c.pieces[engine].health.value;c.pieces[engine].state|=2;const int temporary=c.pieces[engine].health.temporary;check(sim.projectileHit(shot,engine)&&c.pieces[engine].health.value==normal&&c.pieces[engine].health.temporary==healthShort(temporary-157),"Projectile damage shares existing temporary component-health handling");c.pieces[engine].state&=~2;
 const int radar=c.stacks[group].back();check(c.detachTop(radar)&&c.detachTop(emitter),"Ordinary topology mutation separates projectile emitter from its wrapper");const auto loose=sim.projectilePayload(emitter,8);check(loose.factor==65536&&shot.factor==68812,"Detached weapon has unit new-shot factor while existing payload retains rank");const int unowned=level.entityToPiece[8];check(sim.projectileHit(shot,unowned),"Existing payload remains usable after emitter detaches without fabricated wrapper credit");const int heldHealth=c.pieces[engine].health.value;p.protectedParts[engine]=1;check(!sim.projectileHit(next,engine)&&c.pieces[engine].health.value==heldHealth,"Unsupported/protected body rejects projectile adapter before mutation");p.protectedParts[engine]=0;
 const auto orphan=sim.projectilePayload(-1,2);check(orphan.factor==65536&&orphan.emitterSource==-1&&sim.projectileHit(orphan,engine),"Original missing-emitter allocation uses unit damage without kill attribution");check(level.generated.empty()&&sim.factories.front().stock==0&&sim.factories.front().cursor==0,"Payload/impact foundation cannot emit production bodies, spend stock or invent a firing order");sim.refresh();check(sim.tankStatus(group)&&sim.tankStatus(group)->rank==1&&level.data.entities[38].source==original,"Surviving wrapper rank and immutable source identity survive detached-emitter impacts");
 std::cout<<checks<<" source projectile allocation, damage and rank-attribution checks passed\n";
}
void levelFactoryHealthTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& f=sim.factories.front();auto& p=sim.physics;auto& c=level.components;
 check(f.healthSources==std::array<int,3>{140,141,139}&&f.health.known()&&f.health.wrapper==6144,"Actual factory binds intake, independent satellite and base health to original source identities");const auto original=level.data.entities[f.source].source;const auto children=f.healthSources;
 for(size_t i=0;i<children.size();i++){const auto& e=level.data.entities[children[i]];check(e.model==std::array<int,3>{61,63,62}[i]&&e.offset==level.data.entities[f.source].offset&&f.health.children[i].value==6144,"Factory child health uses source model maximum and common serialized provenance");DamagePacket packet{};packet[0]=int16_t(100+100*i);check(applyHealthDamage(f.health.children[i],0,false,packet)>0&&f.health.children[i].value<6144,"Factory child health shares recovered seven-channel damage arithmetic");}
 f.cursor=13;f.progress=400;f.credit(2);sim.step();const int id=int(c.pieces.size())-1;check(c.pieces[id].entityType==20&&c.pieces[id].variant==9&&!sim.powerup(id)->armed&&level.generated.back().queue==13,"Original queue constructs factory repair9 independently from tank repair1");
 const int stock=f.stock,cursor=f.cursor,accepted=f.accepted;const auto top=p.box(f.intake);const ContactVector above{top.center.x,top.center.y+top.half.y-p.world.parts[id].bounds[2]/65536.0+1,top.center.z};p.translate(id,above-p.position(id));p.forget(id);sim.carrier.x=above.x;sim.carrier.z=above.z;sim.carrier.y=above.y+8;check(sim.carrier.grab(id,true),"Factory repair remains eligible for ordinary crane capture");for(int tick=0;tick<100&&!sim.carrier.attached;tick++)sim.step();check(sim.carrier.attached&&sim.carrier.held==id,"Factory repair captures through shared physical seeking");
 ContactSweep hit;hit.hit=true;hit.fraction=1;hit.obstacle=&p.world.obstacles[f.obstacle];check(!sim.factoryContact(id,hit,{0,-2,0})&&c.pieces[id].active,"Captured factory repair cannot deliver independently");check(sim.carrier.release(false),"Factory repair releases through normal shared lifecycle");p.translate(id,above-p.position(id));p.launch(id);sim.powerup(id)->armed=false;
 hit.obstacle=&f.base;check(!sim.factoryContact(id,hit,{0,-2,0})&&c.pieces[id].active,"Base-only collision cannot impersonate the upper intake repair dispatch");hit.obstacle=&p.world.obstacles[f.outputObstacle];check(!sim.factoryContact(id,hit,{0,-2,0}),"Separate output tower cannot impersonate supported upper-intake repair");
 int repairs=0;p.sound=[&](const WorldSoundEvent& event){if(event.bank==4&&event.sample==0x51)repairs++;};
 for(int tick=0;tick<80&&c.pieces[id].active;tick++)sim.step();check(!c.pieces[id].active&&c.stacks[id].empty()&&repairs==1,"Actual unarmed falling repair9 is consumed once by source factory intake and emits its original sound");for(const auto& child:f.health.children)check(child.value==6144&&child.maximum==6144,"Factory repair restores all three damaged child models");check(f.health.wrapper==6144&&f.stock==stock&&f.cursor==cursor&&f.accepted==accepted,"Factory repair refreshes wrapper health without resource credit or production-queue changes");hit.obstacle=&f.intake;check(!sim.factoryContact(id,hit,{})&&repairs==1,"Retired factory repair cannot deliver or sound twice");sim.render();check(level.poses[level.sourceIndices[id]].sprite<0&&f.healthSources==children&&level.data.entities[f.source].source==original,"Factory repair disappears while source health bindings and factory placement remain intact");
 FactorySidebar sidebar(level.meshes,sim.factoryOutputs,&level.powerupArtwork);const int pitch=640*4;std::vector<uint32_t> actual(640*480),expected(640*480);f.health.children[FactoryHealth::Intake].value=3072;f.health.wrapper=100;sidebar.draw(&f,sim.factoryOutputs,level.world.palette,actual.data(),pitch,&f.health);sidebar.draw(&f,sim.factoryOutputs,level.world.palette,expected.data(),pitch);SidebarReadouts values;values.stock=uint16_t(f.stock);values.production=f.meter;values.partomaticHealth=3072;std::vector<uint32_t> reference(640*480);sidebar.art.draw(level.world.palette,reference.data(),pitch,values);const auto& fill=sidebar.art.image(46);const auto& marker=sidebar.art.image(47);bool matches=true,changed=false;for(int y=std::max(0,fill.y-marker.height);y<std::min(480,fill.y+fill.height+marker.height);y++)for(int x=fill.x;x<fill.x+fill.width;x++){const size_t at=size_t(y)*640+x;matches&=actual[at]==reference[at];changed|=actual[at]!=expected[at];}check(matches&&changed,"Live factory health meter reads original intake health, separately from wrapper minimum and queue");
 std::cout<<checks<<" source factory child-health, physical repair and meter checks passed\n";
}
void levelFactoryTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& p=sim.physics;auto& c=level.components;
 check(sim.factories.size()==1,"Original source initializes exactly one factory without inferring receiver behavior");auto& f=sim.factories.front();check(f.source==83&&f.owner==0&&f.era==0&&f.stock==0&&f.accepted==0&&f.intakeSource==140,"Factory retains original source/owner/era and constructor-zero stock");const auto original=level.data.entities[f.source].source;const auto root=p.world.obstacles[f.obstacle];check(f.intake.bounds==std::array<int,6>{-98304,98304,-59648,59648,-98304,98304}&&f.intake.position[1]==root.position[1]+75520,"Intake reconstructs original model61 constructor bounds and child offset");
 int engine=-1;for(size_t i=0;i<c.pieces.size();i++)if(level.data.entities[level.sourceIndices[i]].role==1&&c.pieces[i].kind==1){engine=int(i);break;}check(engine>=0,"Factory case uses a real source loose engine");auto part=c.pieces[engine];check(recyclingValue(part,0)==1,"Same-era component credits one independently of kind");part.era=1;check(recyclingValue(part,0)==2,"Different-era component credits two");part.health.value=1;check(recyclingValue(part,0)==2,"Recycling value is independent of remaining health");part.era=-1;check(recyclingValue(part,0)<0&&recyclingValue(part,5)<0,"Unknown component/factory era is not guessed");part.entityType=9;part.variant=1;check(recyclingValue(part,0)<0,"Unadapted resource subtype stays unsupported despite recovered future value");
 auto resource=[&](int subtype){for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==subtype)return sim.registerResource(int(i));return -1;};
 auto drop=[&](int id,int value){check(id>=0,"Deposit uses an original source body");const auto source=level.data.entities[level.sourceIndices[id]].source;const int oldStock=f.stock,oldCount=f.accepted;const auto top=p.box(f.intake);const ContactVector start{top.center.x,top.center.y+top.half.y-p.world.parts[id].bounds[2]/65536.0+1,top.center.z};p.translate(id,start-p.position(id));p.launch(id);const auto hit=p.worldSweep(p.box(id),{0,-2,0},id);check(hit.obstacle==&p.world.obstacles[f.obstacle]||hit.obstacle==&f.intake,"Real scene first-hit sweep reaches original factory wrapper or refined intake leaf");for(int tick=0;tick<100&&c.pieces[id].active;tick++)sim.step();check(!c.pieces[id].active&&f.stock==oldStock+value&&f.accepted==oldCount+1,"Actual shared physics retires and credits an intake contact exactly once");check(level.data.entities[level.sourceIndices[id]].source==source&&c.stacks[id].empty(),"Consumed resource preserves immutable source identity and clears live grouping");sim.render();check(level.poses[level.sourceIndices[id]].sprite<0,"Consumed source disappears from shared rendering/picking");ContactSweep again;again.hit=true;again.fraction=0;again.obstacle=&p.world.obstacles[f.obstacle];check(!sim.factoryContact(id,again,{})&&f.stock==oldStock+value,"A retired source cannot be credited twice");};
 drop(resource(0),2);drop(resource(4),6);drop(engine,1);check(f.stock==9&&f.accepted==3,"Shared stock accumulates original boulder, sheep and component values");
 const int rock=resource(0);check(rock>=0,"Base-contact case uses a second original boulder");p.translate(rock,ContactVector{root.position[0]/65536.0+3,root.position[1]/65536.0,root.position[2]/65536.0}-p.position(rock));ContactSweep hit;hit.hit=hit.initial=true;hit.fraction=0;hit.obstacle=&p.world.obstacles[f.obstacle];check(!sim.factoryContact(rock,hit,{})&&c.pieces[rock].active&&f.stock==9,"Factory base contact cannot impersonate upper intake or credit resources");
 hit.obstacle=&p.world.obstacles.back();check(!sim.factoryContact(rock,hit,{})&&f.stock==9,"Unrelated scene records cannot collect resources");const int tank=std::find_if(sim.activation.assemblies.begin(),sim.activation.assemblies.end(),[](const auto& a){return a.owner==0;})->group;hit.obstacle=&p.world.obstacles[f.obstacle];check(!sim.factoryContact(c.stacks[tank].front(),hit,{})&&sim.drive.stats(tank).active,"A complete player tank cannot be recycled as a loose member");
 // Removal can also occur while a component is seeking, before capture.
 int radar=-1;for(size_t i=0;i<c.pieces.size();i++)if(c.pieces[i].active&&c.stacks[c.pieces[i].group].size()==1&&c.pieces[i].entityType==0&&c.pieces[i].kind==3){radar=int(i);break;}check(radar>=0,"Seeking case uses an original loose radar");const auto top=p.box(f.intake);p.translate(radar,ContactVector{top.center.x,top.center.y+top.half.y-p.world.parts[radar].bounds[2]/65536.0+.1,top.center.z}-p.position(radar));sim.carrier.magnetControl=sim.carrier.magnetArmed=true;check(sim.carrier.grab(radar,true)&&bool(c.pieces[radar].state&8),"Original loose component begins armed shared crane seeking");sim.carrier.attachmentPoint=p.position(radar)+ContactVector{0,-1,0};for(int tick=0;tick<10&&c.pieces[radar].active;tick++)sim.carrier.step(true);check(!c.pieces[radar].active&&sim.carrier.held<0&&!sim.carrier.attached&&(c.pieces[radar].state&8)==0&&f.stock==10,"Intake retirement clears seeking and prevents capture of a removed component in the same tick");
 check(level.data.entities[f.source].source==original&&sim.factories.front().owner==0,"Resource accounting does not rewrite factory identity or ownership");
 check(f.orders.size()==59&&f.flags==1&&f.cursor==0&&f.progress>0&&f.sheep==0&&f.speed==0,"Original59-entry repeating queue retains stock-driven partial work before first output");
 FactoryProduction clock=f;clock.stock=118;for(int i=0;i<6;i++)clock.addSheep();for(size_t i=0;i<f.orders.size();i++){FactoryOrder produced{};int ticks=0;while(ticks++<60&&!clock.step(produced)){}check(ticks<=59&&produced==f.orders[i],"Recovered clock preserves every actual source output descriptor, including powerups");}check(clock.stock==0&&clock.cursor==0&&f.stock==10&&f.cursor==0,"Source sequence repeats and consumes exact costs without enabling an unbound live output adapter");
 const auto setupBytes=levelBytes(level.def.name,"-factory.bin");for(int mode=0;mode<8;mode++){auto b=setupBytes;if(mode==0)b.pop_back();if(mode==1)b.push_back(0);if(mode==2)b[8]=24;if(mode==3)b[12]=63;if(mode==4)b[16]=5;if(mode==5)b[28]=4;if(mode==6)b[32]=5;if(mode==7)b[40]=129;bool rejected=false;try{decodeFactorySetup(b,0,127);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed or mixed source factory setup is rejected");}
 std::cout<<checks<<" source factory initialization, intake and recycling checks passed\n";
}
void levelFactorySheepTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& p=sim.physics;auto& c=level.components;auto& f=sim.factories.front();int id=-1;
 for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==4){id=sim.registerResource(int(i));break;}check(id>=0&&f.baseSource==139,"Worker uses original sheep and actual factory base child");const int source=level.sourceIndices[id];const auto original=level.data.entities[source].source;const auto parent=level.data.entities[source].parent;auto worker=[&]()->FactorySheep&{return *sim.worker(id);};check(worker().work==32767&&worker().mode==2&&worker().factory<0,"Both supported loader modes initialize recovered worker eligibility");
 const ContactVector above{f.base.position[0]/65536.0+2.7,(f.base.position[1]+f.base.bounds[3]-p.world.parts[id].bounds[2])/65536.0+2,f.base.position[2]/65536.0};
 auto deposit=[&](){p.translate(id,above-p.position(id));p.launch(id);for(int tick=0;tick<80&&worker().factory<0;tick++)sim.step();};deposit();if(worker().factory<0)std::cerr<<"Worker base diagnostic: bounds="<<f.base.bounds[1]<<","<<f.base.bounds[3]<<" pose="<<p.position(id).x<<","<<p.position(id).y<<","<<p.position(id).z<<" status="<<p.status<<char(10);
 check(worker().factory==0&&worker().mode==0x20&&f.sheep==1&&f.speed==1&&f.stock==0,"Real falling sheep attaches at base and boosts speed without recycling");sim.refresh();check(sim.activation.parts[id].factorySource==f.source&&!sim.activation.parts[id].independent&&!p.integrates(id),"Base parent suppresses independent integration without tank grouping");int rock=-1;for(size_t i=0;i<p.world.obstacles.size();i++)if(sim.resourceObstacle(int(i))&&level.data.entities[p.world.sourceObstacles[i][1]].subtype==0){rock=sim.registerResource(int(i));break;}check(rock>=0&&p.responseMass(id)==p.world.obstacles[f.obstacle].mass&&(p.responsePosition(id)-ContactVector{f.base.position[0]/65536.0,f.base.position[1]/65536.0,f.base.position[2]/65536.0}).length()<1e-9,"Attached worker exposes factory mass and root position to shared contact response");check(!sim.resourceContact(rock,id)&&c.pieces[id].active,"Factory-parented sheep cannot enter independent boulder crushing");const auto anchored=p.position(id);p.states[rock].velocity={-1,0,0};p.impulse(rock,id,{1,0,0},p.responseMass(id));check(!p.moving(id)&&(p.position(id)-anchored).length()<1e-9&&worker().factory==0,"Real shared impulse retains anchored parent and child pose");p.forget(rock);
 const auto pose=p.position(id);const int angle=worker().angle,work=worker().work,yaw=f.baseYaw;sim.step();check(worker().angle==((angle-54)&4095)&&worker().work==work-6&&f.baseYaw==((yaw+14)&4095)&&(p.position(id)-pose).length()>0,"Worker orbit follows base rotation and drains recovered work counter");
 f.credit(2);const int progress=f.progress;sim.step();check(f.progress==progress+2,"Actual production clock consumes worker speed");const auto before=p.position(id);sim.carrier.x=before.x;sim.carrier.z=before.z;sim.carrier.y=before.y+4;check(sim.carrier.grab(id,true)&&worker().factory<0&&f.sheep==0&&f.speed==0&&(p.position(id)-before).length()<1e-9,"Normal magnet retrieval detaches worker at composed pose and removes speed");for(int tick=0;tick<100&&!sim.carrier.attached;tick++)sim.step();check(sim.carrier.attached&&sim.carrier.held==id,"Detached worker captures through existing seeking and carrier contacts");check(sim.carrier.release(false),"Captured worker releases through shared crane lifecycle");deposit();check(worker().factory==0&&f.sheep==1&&f.speed==1,"Released original worker can return to the base");worker().work=6;sim.step();check(worker().work==0&&worker().factory<0&&f.sheep==0&&f.speed==0&&p.moving(id),"Exhaustion unparents worker and applies original outward/upward bounce");deposit();check(worker().factory<0&&f.sheep==0&&f.speed==0,"Exhausted worker cannot silently receive a fresh eligibility counter");check(level.data.entities[source].source==original&&level.data.entities[source].parent==parent&&c.stacks[id]==std::vector<int>{id},"Worker lifecycle preserves original position/parent provenance and singleton grouping");
 std::cout<<checks<<" source factory worker lifecycle checks passed\n";
}
void levelScenePowerupTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");const auto base=levelBytes(level.def.name,"-level.bin");const int originals=int(le32(base.data()+16));
 check(level.scenePowerups.size()==6&&level.data.entities.size()==size_t(originals+6),"Six original raw powerup records append without shifting earlier canonical entities");check(level.powerupArtwork.art.sprites.size()==115&&level.powerupSpriteBase>=0,"All original powerup classes share115 actual sprite frames instead of proxy triangles");
 for(const auto& s:level.scenePowerups){const auto& e=level.data.entities[s.source];const auto pose=level.poses[s.source];check(s.source>=originals&&e.role==12&&e.offset==s.offset&&e.source==s.position&&e.angles==s.angles&&e.flags==s.savedFlags,"Original source offset, saved flags and full transforms remain distinct from constructor state");check(s.obstacle>=0&&level.contact.obstacles[s.obstacle].bounds==s.contact.bounds,"Powerup reuses its original existing contact envelope");check(pose.sprite==level.powerupSpriteBase+level.powerupArtwork.frame(s.subtype,0)&&std::any_of(level.scene.sprites[pose.sprite].coverage.begin(),level.scene.sprites[pose.sprite].coverage.end(),[](auto v){return v!=0;}),"Initial source powerup renders its original nonempty animated icon");check(std::count_if(level.staticScene.begin(),level.staticScene.end(),[&](const auto& row){return row.second.second==s.source;})==1,"Each original placement has exactly one source draw instance");}
 for(int type=0;type<12;type++){const auto& a=level.powerupArtwork.programs[type];check(level.powerupArtwork.frame(type,0)==a.base&&level.powerupArtwork.frame(type,a.ticks)==a.base+1&&level.powerupArtwork.frame(type,uint64_t(a.ticks)*a.count)==a.base,"Original one/two-tick powerup loops retain first frame, dwell and wrap");}
 const auto defs=levelBytes(level.def.name,"-powerups.bin");for(int mode=0;mode<8;mode++){auto bad=defs;if(mode==0)bad.pop_back();if(mode==1)bad[4]=2;if(mode==2)bad[8]=24;if(mode==3)bad[24+8]=1;if(mode==4)bad[24+44]=0;if(mode==5)bad[24+84+12]^=1;if(mode==6)bad[24+84+8]^=1;if(mode==7)bad[24+84+30]^=1;bool rejected=false;try{decodeScenePowerups(bad,0,127);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed/mixed source powerup state, raw transforms or identity is rejected");}
 const auto art=levelBytes("shared","-powerup-art.bin");for(int mode=0;mode<7;mode++){auto bad=art;if(mode==0)bad.pop_back();if(mode==1)bad[4]=2;if(mode==2)bad[8]=11;if(mode==3)bad[16+4]^=1;if(mode==4)bad[16+8]=0;if(mode==5)bad[16+12]=0;if(mode==6)bad[16+20]=1;bool rejected=false;try{decodePowerupArtwork(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed powerup animation program or frame span is rejected");}
 LevelSimulation sim(level);auto& c=level.components;auto& p=sim.physics;auto& factory=sim.factories.front();const auto placed=std::find_if(level.scenePowerups.begin(),level.scenePowerups.end(),[](const auto& s){return s.subtype==2;}),other=std::find_if(level.scenePowerups.begin(),level.scenePowerups.end(),[](const auto& s){return s.subtype==8;});const auto raw=placed->raw;
 check(level.generated.empty()&&c.pieces.size()==72&&sim.sceneBodies[placed->obstacle]<0,"Visible source placements do not fabricate factory output or eagerly replace existing component storage");
 const int group=std::find_if(sim.activation.assemblies.begin(),sim.activation.assemblies.end(),[](const auto& a){return a.owner==0;})->group,root=c.stacks[group].front(),radar=c.stacks[group].back();const auto original=p.position(root);const ContactVector origin{placed->position[0]/65536.0,placed->position[1]/65536.0,placed->position[2]/65536.0};p.translate(group,origin+ContactVector{1,6,0}-original);sim.refresh();sim.stepPowerups();const int id=sim.sceneBodies[placed->obstacle];
 check(id>=72&&c.pieces[id].entityType==20&&c.pieces[id].variant==2&&!sim.powerup(id)->armed,"Approaching a real placed rank powerup activates the original unarmed body");check(level.sourceIndices[id]==placed->source&&level.entityToPiece[placed->source]==id&&level.generated.empty(),"Promoted placed body retains canonical source identity instead of factory provenance");
 check(!p.obstacleAlive[placed->obstacle]&&sim.registerResource(placed->obstacle)==id&&std::none_of(level.staticScene.begin(),level.staticScene.end(),[&](const auto& row){return row.second.second==placed->source;}),"Promotion replaces only its source collider/draw once");check(p.motion(id).freeKnown()&&p.motion(id).isFree()&&p.states[id].velocity.x==.5&&p.states[id].velocity.z==0,"Source constructor free mode joins recovered local-tank attraction");
 p.translate(group,original-p.position(root));p.states[id].velocity={};const auto at=p.position(id);sim.carrier.x=at.x;sim.carrier.z=at.z;sim.carrier.y=at.y+4;check(sim.carrier.grab(id,true)&&sim.powerup(id)->armed,"Original placed body shares ordinary magnet selection and arming");for(int tick=0;tick<100&&!sim.carrier.attached;tick++)sim.step();check(sim.carrier.attached&&sim.carrier.held==id,"Source placed rank powerup uses shared physical capture");
 const auto target=p.position(radar);sim.carrier.motion.commanded=true;check(sim.carrier.tryPhysicalPose({sim.carrier.x,40,sim.carrier.z},sim.carrier.yaw)&&sim.carrier.tryPhysicalPose({target.x,40,target.z},sim.carrier.yaw),"Placed powerup carries to original player tank through checked shared poses");sim.carrier.motion.commanded=false;check(sim.carrier.release(false),"Placed powerup releases normally");for(int tick=0;tick<150&&c.pieces[id].active;tick++)sim.step();sim.render();
 check(!c.pieces[id].active&&sim.tankStatus(group)->rank==1&&level.poses[placed->source].sprite<0,"Actual placed rank body falls, collects, promotes and disappears through shared retirement");check(placed->raw==raw&&level.generated.empty()&&factory.stock==0&&factory.cursor==0,"Placed rank delivery cannot alter raw source bytes, spend stock or advance the production queue");
 const auto still=level.poses[other->source];check(still.sprite==level.powerupSpriteBase+level.powerupArtwork.frame(other->subtype,level.powerupTicks)&&p.obstacleAlive[other->obstacle],"Untouched source powerups animate on the same49ms clock while preserving their source collider");
 const int pending=sim.registerResource(other->obstacle);sim.powerup(pending)->armed=true;check(sim.carrier.allowed(pending)&&!sim.powerupContact(pending,radar)&&c.pieces[pending].active,"Unsupported placed effect is visible/carryable and is not discarded as a fake repair");
 factory.cursor=39;factory.progress=400;factory.credit(2);sim.step();const int output=int(c.pieces.size())-1;const auto birth=c.pieces[output].animationBirth;check(c.pieces[output].variant==2&&birth==level.powerupTicks&&c.pose(output).sprite==level.powerupSpriteBase+level.powerupArtwork.frame(2,0),"New factory powerup starts at its original first sprite frame independently of level age");sim.step();sim.step();check(c.pose(output).sprite==level.powerupSpriteBase+level.powerupArtwork.frame(2,2),"Produced and placed powerups share exact recovered frame timing");const auto pixel=cranePixel(c,output);check(sim.carrier.pick(pixel[0],pixel[1])==output,"Picking uses the same live sprite frame and covered pixels as rendering");
 FactorySidebar sidebar(level.meshes,sim.factoryOutputs,&level.powerupArtwork);const auto d=std::find_if(sim.factoryOutputs.begin(),sim.factoryOutputs.end(),[](const auto& d){return d.type==20&&d.variant==2;});const auto& icon=sidebar.icons[size_t(d-sim.factoryOutputs.begin())].sprite;check(icon.width==23&&icon.height==22&&std::count(icon.coverage.begin(),icon.coverage.end(),uint8_t(1))>20,"Read-only preview uses the real half-size rank icon rather than collision-proxy geometry");
 std::cout<<checks<<" original placed powerup, shared animation and source-delivery checks passed\n";
}
void levelTankRankTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& c=level.components;auto& p=sim.physics;auto& f=sim.factories.front();
 const auto first=std::find_if(sim.activation.assemblies.begin(),sim.activation.assemblies.end(),[](const auto& a){return a.owner==0;});const int group=first->group,root=c.stacks[group].front(),radar=c.stacks[group].back();const auto members=c.stacks[group];const auto source=level.data.entities[level.sourceIndices[root]].source;
 check(sim.tankStatus(group)&&sim.tankStatus(group)->rank==0&&sim.activation.assembly(group)->status.rank==0,"Fresh source wrapper initializes independent zero rank");
 int promotions=0;p.sound=[&](const WorldSoundEvent& e){if(e.bank==4&&e.sample==0x53)++promotions;};
 auto emit=[&](){f.cursor=39;f.progress=400;f.credit(2);sim.step();return int(c.pieces.size())-1;};const int power=emit();check(c.pieces[power].variant==2&&c.pieces[power].model==882&&level.generated.back().queue==39,"Actual repeating source queue emits its rank powerup with provenance");
 check(!sim.powerupContact(power,radar)&&sim.tankStatus(group)->rank==0&&c.pieces[power].active,"Unarmed rank collision cannot promote or consume");
 const ContactVector clear{f.base.position[0]/65536.0-10,20,f.base.position[2]/65536.0};p.translate(power,clear-p.position(power));p.forget(power);sim.carrier.x=clear.x;sim.carrier.z=clear.z;sim.carrier.y=clear.y+4;
 check(sim.carrier.grab(power,true)&&sim.powerup(power)->armed,"Ordinary magnet selection arms the original rank body");for(int tick=0;tick<100&&!sim.carrier.attached;tick++)sim.step();check(sim.carrier.attached&&sim.carrier.held==power,"Rank body shares seeking and physical carrier capture");
 check(!sim.powerupContact(power,radar)&&sim.tankStatus(group)->rank==0,"Captured rank body cannot trigger independent delivery");
 auto target=p.position(radar);target.y+=p.world.parts[radar].bounds[3]/65536.0-p.world.parts[power].bounds[2]/65536.0+1;sim.carrier.motion.commanded=true;
 check(sim.carrier.tryPhysicalPose({sim.carrier.x,40,sim.carrier.z},sim.carrier.yaw)&&sim.carrier.tryPhysicalPose({target.x,40,target.z},sim.carrier.yaw),"Shared checked carrier poses move captured rank body above source tank");sim.carrier.motion.commanded=false;check(sim.carrier.release(false),"Normal release retains armed rank body");
 std::vector<int> health;for(int id:members)health.push_back(c.pieces[id].health.value);for(int tick=0;tick<150&&c.pieces[power].active;tick++)sim.step();
 check(!c.pieces[power].active&&sim.tankStatus(group)->rank==1&&promotions==1,"Real falling rank delivery retires once, promotes and emits original local sound");
 check(sim.activation.assembly(group)->status.rank==1&&sim.tankStatus(group)->projectileFactor()==68812,"Live assembly snapshot and future projectile factor share persistent rank");
 bool sameHealth=true;for(size_t i=0;i<members.size();i++)sameHealth&=health[i]==c.pieces[members[i]].health.value;check(sameHealth&&c.stacks[group]==members,"Promotion preserves component health and immutable source grouping");
 check(!sim.powerupContact(power,radar)&&sim.tankStatus(group)->rank==1&&promotions==1,"Retired delivery cannot promote twice");
 LevelTankSelection selection(level);check(sim.drive.select(radar),"Promoted original tank remains selectable");selection.group=group;selection.radar=radar;const auto focus=c.focus(radar);const auto pose=c.pose(radar);selection.update(focus[0]-320,pose.y-240,sim.rankStyle(group));
 check(selection.marker.instances.size()==1&&selection.marker.instances.front().sprite==1,"Source selection uses original SELECT_G0_R1 artwork after upgrade");
 sim.drive.selected=-1;sim.refresh();sim.refresh();check(sim.tankStatus(group)->rank==1,"Deselection and repeated activation refresh cannot erase rank");
 auto* state=sim.tankStatus(group);state->setRank(5);state->kills=3;state->experience=91;const int cap=emit();sim.powerup(cap)->armed=true;
 check(sim.powerupContact(cap,radar)&&!sim.powerupContact(cap,radar)&&sim.tankStatus(group)->rank==5&&sim.tankStatus(group)->kills==3&&sim.tankStatus(group)->experience==91&&promotions==1,"Original rank-five delivery is consumed once without changing progress or emitting promotion");p.flushRemovals();sim.refresh();selection.update(focus[0]-320,pose.y-240,sim.rankStyle(group));check(selection.marker.instances.front().sprite==5,"Capped tank retains original final-rank marker");
 const int unsupported=std::find_if(sim.activation.assemblies.begin(),sim.activation.assemblies.end(),[](const auto& a){return a.owner==1;})->group;const int refused=emit();sim.powerup(refused)->armed=true;
 check(!sim.powerupContact(refused,c.stacks[unsupported].front())&&!sim.powerupContact(refused,level.entityToPiece[8])&&c.pieces[refused].active,"Unsupported enemy and independent component cannot consume rank adapter");p.retireSingleton(refused);p.flushRemovals();
 check(c.detachTop(radar),"Ordinary top removal detaches source radar");sim.refresh();check(sim.tankStatus(group)->rank==5&&!sim.activation.assembly(group)->registered,"Losing radar registration preserves the surviving wrapper rank");
 c.pieces[radar].airborne=false;check(c.stack(radar,group,true)&&sim.tankStatus(group)->rank==5,"Reattaching radar preserves wrapper rank");
 check(c.detachTop(radar),"Detach radar before original weapon replacement");const int weapon=c.stacks[group].back();check(c.pieces[weapon].kind==2&&c.detachTop(weapon)&&sim.tankStatus(group)->rank==5,"Weapon removal leaves rank on the surviving tracks-engine wrapper");c.pieces[weapon].airborne=false;
 check(c.stack(weapon,group,true)&&sim.tankStatus(group)->rank==0&&!sim.tankStatus(group)->kills&&!sim.tankStatus(group)->experience,"Successful weapon attachment immediately resets rank and progress through shared topology event");c.pieces[radar].airborne=false;check(c.stack(radar,group,true),"Restore source radar through ordinary assembly checks");
 sim.tankStatus(group)->setRank(4);c.pieces[root].airborne=false;c.unstack(root);check(!sim.tankStatus(group),"Wrapper dissolution ends persistent status before any refresh");
 for(size_t i=1;i<members.size();i++){c.pieces[members[i]].airborne=false;check(c.stack(members[i],group,true),"Source members rebuild through shared stacking");}check(sim.tankStatus(group)&&sim.tankStatus(group)->rank==0,"Reusing same root ID cannot resurrect dissolved wrapper rank");
 sim.tankStatus(group)->setRank(3);DamagePacket packet{};packet[0]=1000;for(int id:members)sim.damagePart(id,packet);p.flushRemovals();sim.refresh();check(!sim.tankStatus(group)&&!sim.activation.assembly(group),"Shared damage retirement tears down dead wrapper status and activation");check(level.data.entities[level.sourceIndices[root]].source==source,"Rank and destruction leave immutable original provenance unchanged");
 check(sim.tankStatus(unsupported)&&sim.tankStatus(unsupported)->rank==0,"Another source wrapper has independent status throughout");
 std::cout<<checks<<" source persistent-wrapper and rank-delivery checks passed\n";
}
void levelPowerupTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);auto& c=level.components;auto& p=sim.physics;auto& f=sim.factories.front();const auto tank=std::find_if(sim.activation.assemblies.begin(),sim.activation.assemblies.end(),[](const auto& a){return a.owner==0;});check(tank!=sim.activation.assemblies.end(),"Powerup case uses an original source player tank");const int group=tank->group,root=c.stacks[group].front(),top=c.stacks[group].back();const auto source=level.data.entities[level.sourceIndices[root]].source;const auto members=c.stacks[group];
 auto emit=[&](int index){f.cursor=index;f.progress=400;f.credit(2);sim.step();return int(c.pieces.size())-1;};const int id=emit(30);check(c.pieces[id].entityType==20&&c.pieces[id].variant==1&&c.pieces[id].model==881&&sim.powerup(id)&&!sim.powerup(id)->armed,"Actual source queue constructs an unarmed repair powerup with its original model");const auto origin=level.generated.back();check(origin.factory==f.source&&origin.queue==30&&origin.order==f.orders[30],"Powerup retains actual source factory and queue provenance");check(sim.carrier.allowed(id)&&c.stacks[id]==std::vector<int>{id},"Original powerup shares magnet eligibility without becoming a tank component");
 for(size_t i=0;i<members.size();i++){DamagePacket packet{};packet[0]=int16_t(80+i*20);sim.damagePart(members[i],packet);}std::vector<int> damaged;for(int member:members)damaged.push_back(c.pieces[member].health.value);
 auto above=[&](){auto point=p.position(top);point.y+=p.world.parts[top].bounds[3]/65536.0-p.world.parts[id].bounds[2]/65536.0+1;return point;};p.translate(id,above()-p.position(id));p.launch(id);const int contacts=p.contacts;for(int tick=0;tick<40&&p.contacts==contacts;tick++)sim.step();check(p.contacts>contacts&&c.pieces[id].active&&!sim.powerup(id)->armed,"Unarmed repair really contacts the tank and is not consumed");bool unchanged=true;for(size_t i=0;i<members.size();i++)unchanged&=c.pieces[members[i]].health.value==damaged[i];check(unchanged,"Unarmed collision cannot restore health");
 const auto clear=ContactVector{f.base.position[0]/65536.0-10,20,f.base.position[2]/65536.0};p.translate(id,clear-p.position(id));p.forget(id);sim.carrier.x=clear.x;sim.carrier.z=clear.z;sim.carrier.y=clear.y+4;check(sim.carrier.grab(id,true)&&sim.powerup(id)->armed,"Normal magnet selection arms the real powerup before capture");for(int tick=0;tick<100&&!sim.carrier.attached;tick++)sim.step();check(sim.carrier.attached&&sim.carrier.held==id&&sim.carrier.loadFrame,"Repair powerup uses shared seeking and carried-body capture");
 check(!sim.powerupContact(id,top)&&c.pieces[id].active,"Captured powerup cannot deliver through an independent-body callback");sim.carrier.motion.commanded=true;const auto target=above();check(sim.carrier.tryPhysicalPose({sim.carrier.x,40,sim.carrier.z},sim.carrier.yaw)&&sim.carrier.tryPhysicalPose({target.x,40,target.z},sim.carrier.yaw),"Captured powerup moves above the source tank through checked shared carrier poses");sim.carrier.motion.commanded=false;check(sim.carrier.release(false)&&sim.powerup(id)->armed,"Release retains the original armed state");const auto enemy=std::find_if(sim.activation.assemblies.begin(),sim.activation.assemblies.end(),[](const auto& a){return a.owner==1;});check(enemy!=sim.activation.assemblies.end()&&!sim.powerupContact(id,c.stacks[enemy->group].front())&&c.pieces[id].active,"Unsupported anchored enemy assembly cannot consume or receive player-delivered repair");check(!sim.powerupContact(id,level.entityToPiece[8])&&c.pieces[id].active,"Independent loose component cannot impersonate a tank wrapper");for(int tick=0;tick<150&&c.pieces[id].active;tick++)sim.step();check(!c.pieces[id].active&&c.stacks[id].empty(),"Real dropped repair is consumed by tank contact through deferred retirement");bool repaired=true;for(int member:members)repaired&=c.pieces[member].health.value==c.pieces[member].health.maximum;check(repaired&&sim.activation.assembly(group)->health.current==sim.activation.assembly(group)->health.maximum,"Repair restores every model maximum and refreshes assembly health");check(!sim.powerupContact(id,top)&&sim.drive.stats(group).active&&c.stacks[group]==members,"Consumed powerup cannot apply twice or change grouping/readiness");sim.render();check(level.poses[level.sourceIndices[id]].sprite<0&&level.data.entities[level.sourceIndices[root]].source==source,"Retired powerup disappears without changing original tank provenance");
 const int pending=emit(58);check(c.pieces[pending].variant==4&&sim.carrier.allowed(pending),"Other original powerups share pickup while effects remain explicit dependencies");sim.powerup(pending)->armed=true;check(!sim.powerupContact(pending,top)&&c.pieces[pending].active,"Unsupported timed effect is retained rather than silently discarded or replaced with repair");
 p.translate(pending,p.position(root)+ContactVector{1,6,0}-p.position(pending));p.launch(pending);p.states[pending].velocity={};sim.refresh();sim.stepPowerups();check(p.states[pending].velocity.x==-.5&&p.states[pending].velocity.z==0,"Original free powerup adds half fixed-point XZ displacement toward the local registered tank");check(powerupDistance({0,20,0})==0&&powerupDistance({2,0,0})==131072,"Powerup attraction uses horizontal distance with strict zero/two-unit gates");p.translate(pending,{1,0,0});p.states[pending].velocity={};sim.stepPowerups();check(p.states[pending].velocity.length()==0,"Exact two-unit attraction boundary remains excluded");
 std::cout<<checks<<" source powerup pickup, delivery and repair checks passed\n";
}
void levelFactorySidebarTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");LevelSimulation sim(level);FactorySidebar sidebar(level.meshes,sim.factoryOutputs,&level.powerupArtwork);auto& f=sim.factories.front();const auto& palette=level.world.palette;Camera camera;sidebar.camera(camera);camera.reset(level.world);check(camera.x+168==level.world.startX&&camera.y+8==level.world.startY,"Source sidebar preserves original aperture startup crop");
 Camera full;full.reset(level.world);for(int i=0;i<100;i++){sim.follow(full);sim.follow(camera);}check(std::abs(full.x-camera.x-80)<1e-9&&std::abs(full.y-camera.y)<1e-9,"Physical crane follow shares the restored world aperture center");level.focus(camera,f.source);const auto& source=level.data.entities[f.source].source;const int projected=int((source[0]/65536.0-source[2]/65536.0)*24+(level.def.dimension-1)*24+48);check(std::abs(projected-camera.x-400)<1,"Source entity focus uses aperture center without altering source coordinates");
 const int pitch=640*4+16;const uint32_t sentinel=0xfffe12a9u;std::vector<uint32_t> pixels((pitch/4)*480,sentinel);const auto cursor=f.cursor,progress=f.progress;const int stock=f.stock;const auto pieces=level.components.pieces.size();sidebar.draw(&f,sim.factoryOutputs,palette,pixels.data(),pitch);check(f.cursor==cursor&&f.progress==progress&&f.stock==stock&&level.components.pieces.size()==pieces,"Production sidebar cannot advance queue, stock or gameplay registration");for(const auto xy:{std::array<int,2>{168,8},{631,471},{400,240},{640,200}})check(pixels[xy[1]*(pitch/4)+xy[0]]==sentinel,"Sidebar composition preserves world aperture and padded pitch");check(pixels[100*(pitch/4)+167]!=sentinel&&pixels[100*(pitch/4)+632]!=sentinel,"Original opaque frame covers only its own border/sidebar");
 const auto queue=f.preview();check(queue.size()==10&&queue.front()==f.orders[0]&&queue.back()==f.orders[9],"Live source preview retains upcoming order with bottom slot first");
 const auto& fill=sidebar.art.image(56);auto drawStock=[&](int value){SidebarReadouts r;r.stock=value;sidebar.art.draw(palette,pixels.data(),pitch,r);};drawStock(0);const auto empty=pixels;for(int value:{2,10,20,21,65535}){drawStock(value);const int rows=std::min(200,value*10);bool valid=true;for(int y:{0,99,179,180,199})for(int x=0;x<fill.width;x++){const auto color=fill.states[0][y*fill.width+x];if(color&&y>=200-rows)valid&=pixels[(fill.y+y)*(pitch/4)+fill.x+x]==palette[color];else valid&=pixels[(fill.y+y)*(pitch/4)+fill.x+x]==empty[(fill.y+y)*(pitch/4)+fill.x+x];}check(valid,"Original resource meter scales unsigned stock over20 with saturation");}
 f.credit(2);f.progress=400;f.meter=399;sim.step();sidebar.draw(&f,sim.factoryOutputs,palette,pixels.data(),pitch);check(f.cursor==1&&level.generated.size()==1&&f.preview().front()==f.orders[1],"Actual output emission advances live preview through the same production state");
 std::cout<<checks<<" source factory sidebar, aperture and queue checks passed\n";
}
void levelFactoryOutputTests(){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};LoadedLevel level("L:0");const auto originalCount=level.data.entities.size();const auto originalFactory=level.data.entities[83].source;LevelSimulation sim(level);auto& f=sim.factories.front();auto& c=level.components;auto& p=sim.physics;
 check(sim.factoryOutputs.size()==14&&f.outputObstacle>=0,"All original component and powerup outputs have source definitions and an actual satellite");const auto before=c.pieces.size();f.credit(8);for(int tick=0;tick<400;tick++)sim.step();check(level.generated.empty()&&f.stock==8&&f.progress==400,"Live original clock does not emit at the strict400 boundary");for(int tick=0;tick<1201;tick++)sim.step();check(level.generated.size()==4&&c.pieces.size()==before+4&&f.stock==0&&f.cursor==4,"Actual source simulation emits its first four real queued components at the original output tower");
 std::array<int,4> ids;for(int i=0;i<4;i++){const auto& origin=level.generated[i];const int entity=int(originalCount)+i,id=level.entityToPiece[entity];ids[i]=id;check(origin.factory==83&&origin.queue==i&&origin.serial==uint64_t(i)&&origin.order==f.orders[i],"Generated item retains factory, queue, serial and complete descriptor provenance");check(level.sourceIndices[id]==entity&&p.world.parts[id].flags&&c.pieces[id].health.known,"Runtime body receives stable identity, original collision flags and known model health");bool pickable=true;for(const auto& frame:c.pieces[id].frames)pickable&=c.artwork.sprites.at(frame.sprite).width>0&&c.artwork.sprites.at(frame.sprite).height>0;check(pickable,"All produced heading frames share valid drawing and covered-pixel picking images even on flat terrain");check(c.pieces[id].kind==i&&c.pieces[id].variant==f.orders[i][3]&&sim.supported[id],"Output constructor preserves original component kind/variant and player support");check(i==0?!(c.pieces[id].state&1):bool(c.pieces[id].state&1)&&c.pieces[id].assemblyLockTicks==255,"Original non-tracks output lock remains until normal magnet pickup");}
 check(level.data.entities.size()==originalCount&&level.data.entities[83].source==originalFactory,"Production does not fabricate or rewrite original serialized level records");check(level.sourceInspection(int(originalCount))<0&&level.sourceInspection(-1)<0&&level.sourceInspection(83)==83,"Generated item clicks cannot index immutable original inspection records");sim.render();for(int id:ids)check(level.poses[level.sourceIndices[id]].sprite>=0,"New output participates in shared rendering and picking");
 const int tracks=ids[0];for(int i=1;i<4;i++){const int id=ids[i];const auto pickup=p.position(id);sim.carrier.x=pickup.x;sim.carrier.z=pickup.z;sim.carrier.y=pickup.y+10;sim.carrier.magnetControl=sim.carrier.magnetArmed=true;check(sim.carrier.grab(id,true),"Normal crane can pick a produced component");for(int tick=0;tick<100&&!sim.carrier.attached;tick++)sim.step();check(sim.carrier.attached&&sim.carrier.held==id&&(c.pieces[id].state&1)==0,"Shared magnet captures and unlocks the produced part");c.updateMeshImages(level.scene);const auto pixel=cranePixel(c,c.stacks[tracks].back());sim.carrier.pointer(pixel[0],pixel[1]);check(sim.carrier.release(),"Produced part releases through normal crane controls");for(int tick=0;tick<160&&c.pieces[id].group!=tracks;tick++)sim.step();check(c.pieces[id].group==tracks,"Real output component assembles through supported shared contact physics");}
 check(sim.drive.select(tracks)&&sim.drive.stats(tracks).active,"Tank assembled from actual factory output becomes player-controllable");const auto start=p.position(tracks);bool ordered=false;double gx=0,gz=0;for(const auto delta:{std::array<int,2>{2,0},{-2,0},{0,2},{0,-2}})if(sim.destination(start.x+delta[0],start.z+delta[1])){ordered=true;gx=start.x+delta[0];gz=start.z+delta[1];break;}check(ordered,"Produced tank accepts an ordinary supported terrain order");for(int tick=0;tick<500&&std::hypot(p.position(tracks).x-gx,p.position(tracks).z-gz)>.2;tick++)sim.step();check(std::hypot(p.position(tracks).x-gx,p.position(tracks).z-gz)<.3,"Produced player tank navigates actual source terrain");
 const int stock=f.stock,cursor=f.cursor;const int power=sim.appendOutput(f,f.orders[13],13);check(power>=0&&c.pieces[power].entityType==20&&c.pieces[power].model==888,"Original queued powerup uses its own constructor definition rather than a tank-part substitute");check(sim.carrier.allowed(power,true)&&!sim.powerup(power)->armed&&f.stock==stock&&f.cursor==cursor,"Original powerup is magnet eligible but unarmed at factory construction without queue mutation");for(int tick=0;tick<100;tick++)sim.step();check(c.pieces[power].active&&p.position(power).x>=0&&p.position(power).x<127,"Powerup output remains a collision-safe shared body without invented collection effects");
 sim.render();Camera camera;level.focus(camera,level.sourceIndices[ids[1]]);check(level.generated.size()==5&&level.poses[level.sourceIndices[power]].sprite>=0,"Generated provenance, focus and rendering survive assembly, movement and powerup emission");std::cout<<checks<<" source factory output, provenance and constructed-tank checks passed\n";
}
void levelLoadingTests(const LoadedLevel& l){
 int checks=0;auto check=[&](bool b,const char* why){if(!b)throw std::runtime_error(why);++checks;};
 check(l.def.index==0&&l.data.dimension==127&&l.data.sceneryCount==491,"Stone Age source identity");
 check(l.world.w==6192&&l.world.h==3330&&l.world.startX==2844&&l.world.startY==1425,"Stone Age map/setup camera");
 int loose=0,tanks=0,members=0,carriers=0,factories=0,receivers=0;for(const auto& e:l.data.entities){loose+=e.role==1;tanks+=e.role==2;members+=e.role==3;carriers+=e.role==4;factories+=e.role==5;receivers+=e.role==6;}
 check(loose==20&&tanks==10&&members==52&&carriers==1&&factories==1&&receivers==4,"Original record grouping");
 check(l.data.entities[0].source==std::array<int32_t,3>{327680,53384,7929856},"Original loose-part position");
 check(l.data.entities[16].owner==0&&l.data.entities[16].model==60,"Original player-zero radar");
 check(l.data.supportedWater==11&&l.data.omittedWater==5&&l.waters.size()==2&&l.waters[0].type==1&&l.waters[0].polygons.size()==718&&l.waters[1].type==4&&l.waters[1].polygons.size()==97,"Supported/omitted water separation");
 int crates=0,sheep=0,rocks=0,buttons=0,enemyRadars=0;for(size_t i=0;i<l.data.entities.size();i++){const auto& e=l.data.entities[i];if(e.role==9){if(e.subtype==0){++rocks;check(e.model==575&&l.poses[i].sprite>=0,"Boulder constructor mesh");}if(e.subtype==4){++sheep;check(e.model==593&&l.poses[i].sprite>=0,"Sheep constructor mesh");}}if(e.role==10){++crates;check(e.model==691&&l.poses[i].sprite>=0,"Crate mesh");}if(e.role==11){++buttons;check(e.model==70&&e.sprite==0&&e.state==0&&l.poses[i].sprite>=0,"Original OFF switch sprite");}if(e.role==3&&e.kind==3&&e.owner==1){++enemyRadars;check(e.model==199&&e.parent>=0&&l.data.entities[e.parent].owner==1&&l.poses[i].sprite>=0,"Enemy era radar attached to original assembly");}}
 check(crates==11&&sheep==15&&rocks==14&&buttons==11&&enemyRadars==8,"Complete missing-object source counts");
 const auto waterBytes=levelBytes(l.def.name,"-water-layers.bin");for(int mode=0;mode<3;mode++){auto b=waterBytes;if(mode==0)b.pop_back();if(mode==1)b[12]=4;if(mode==2)b[8]=3;bool rejected=false;try{decodeWaterLayers(b,l.world);}catch(const std::exception&){rejected=true;}check(rejected,"Reject corrupted/mixed material layers");}
 bool picked=false;for(size_t i=0;i<l.poses.size()&&!picked;i++){const auto& o=l.poses[i];if(l.data.entities[i].role!=1||o.sprite<0)continue;const auto& s=l.scene.sprites[o.sprite];for(int y=0;y<s.height&&!picked;y++)for(int x=0;x<s.width&&!picked;x++)picked=l.pick(o.x+x,o.y+y)==int(i);}check(picked,"Covered-pixel development selection");
 const auto def=levelDefinition("L:0");const auto valid=levelBytes(def.name,"-level.bin");for(int mode=0;mode<4;mode++){auto b=valid;if(mode==0)b[8]=24;if(mode==1)b.pop_back();if(mode==2)b[40+4]=0;if(mode==3)b[40+16]=255;bool rejected=false;try{decodeLevelData(b,def);}catch(const std::exception&){rejected=true;}check(rejected,"Reject mixed/truncated/malformed level data");}
 bool rejected=false;try{levelDefinition("../training1");}catch(const std::exception&){rejected=true;}check(rejected,"Reject arbitrary level paths");
 std::cout<<checks<<" native original-level loading/selection checks passed\n";
}
void levelContactTests(LoadedLevel& l){
 int checks=0;auto check=[&](bool ok,const char* why){if(!ok)throw std::runtime_error(why);++checks;};const auto& c=l.contact;
 check(c.dimension==127&&c.levelIndex==0&&c.cells.size()==127*127,"Level-specific contact terrain loaded");
 check(c.parts.size()==72&&c.sourceParts.size()==72,"Original source part contact bindings loaded");
 check(!c.simulationReady&&c.missingObstacles==0&&c.unverifiedActivation==0&&c.obstacles.size()==562&&c.sourceObstacles.size()==562,"Partial scene coverage never means a collision-free playable map");
 std::array<int,8> types{};for(const auto& cell:c.cells)types.at(cell.type)++;for(int type:{1,3,4,5,7})check(types[type]>0,"Contact water retains even visually unsupported source types");
 for(size_t id=0;id<c.sourceParts.size();id++){const auto& e=l.data.entities[l.sourceIndices[id]];check(c.sourceParts[id]==std::array<int,6>{{l.sourceIndices[id],e.parent,e.owner,e.state,e.offset,e.model}},"Collision identity/ownership/state preserved");check(c.parts[id].flags==e.flags&&c.parts[id].mass>0,"Source collision flags and original model mass retained");}
 const auto valid=levelBytes(l.def.name,"-contact.bin");auto put=[](std::vector<uint8_t>& b,size_t p,uint32_t v){for(int i=0;i<4;i++)b[p+i]=uint8_t(v>>(8*i));};
 for(int mode=0;mode<12;mode++){auto b=valid;if(mode==0)b.pop_back();if(mode==1)b.push_back(0);if(mode==2)put(b,8,63);if(mode==3)put(b,32,24);if(mode==4)put(b,12,0xffffffff);if(mode==5)put(b,36,0xffffffff);if(mode==6)put(b,40,72);if(mode==7)put(b,44,7);if(mode==8)put(b,48+4,47);if(mode==9)put(b,48+7*4,8);if(mode==10)put(b,4,4);if(mode==11)put(b,b.size()-c.parts.size()*4-4,982);bool rejected=false;try{decodeContact(b);}catch(const std::exception&){rejected=true;}check(rejected,"Reject corrupt or falsely complete contact package");}
 std::array<int,10> categories{};for(size_t i=0;i<c.obstacles.size();i++){const auto& o=c.obstacles[i];categories.at(o.kind)++;if(o.kind==3)check((o.flags&4)==0&&o.bounds[2]==0,"Original switches remain non-solid sensors");else if(o.kind!=4)check((o.flags&4)!=0,"Constructor-derived scene solidity");const auto b=contactBounds({o.position[0]/65536.0,o.position[1]/65536.0,o.position[2]/65536.0},o.bounds,o.yaw);check(std::isfinite(b.center.y)&&b.half.y>=0,"Source obstacle geometry is valid");}
 check(categories==std::array<int,10>{{2,0,0,11,491,14,26,6,6,6}},"All source categories and compound contacts loaded");
 check(c.runtimePartFlags.size()==72,"Runtime component flags remain separate from serialized provenance");
 Interactions interactions;const auto program=loadTraining();TrainingSession training(program,l.components,interactions);bool blocked=false;try{ContactPhysics physics(c,l.components,training,interactions);}catch(const std::exception& e){blocked=std::string(e.what()).find("coverage/activation incomplete")!=std::string::npos;}check(blocked,"Shared simulation refuses incomplete Stone Age contact coverage");
 const auto trainingContact=loadContact();check(trainingContact.dimension==63&&trainingContact.parts.size()==7&&trainingContact.obstacles.size()==227&&trainingContact.simulationReady,"Training v2 retains original independent contact cache");
 std::cout<<checks<<" native level-contact coverage and safety checks passed\n";
}
void levelActivationTests(LoadedLevel& l){
 int checks=0;auto check=[&](bool ok,const char* why){if(!ok)throw std::runtime_error(why);++checks;};check(l.activation.parts.size()==72&&l.activation.assemblies.size()==10,"Source activation capacity");int ready=0,players=0,ai=0;
 for(const auto& a:l.activation.assemblies){const auto& e=l.data.entities[a.source];check(a.initialized&&a.registered&&a.owner==e.owner,"Original assemblies constructed and ownership registered through radar");check(a.tracks>=0&&a.radar>=0&&a.power>0&&a.radarSpeed>0,"Source track/power/radar readiness");ready+=a.ready;
  check((a.commandFlags&0x40000000u)!=0&&(a.commandFlags&e.flags)==e.flags,"Serialized root command flags are preserved");if(a.control==2){++ai;check((a.commandFlags&0x80000000u)!=0&&!a.playerOrders(0),"AI initialization is distinct from local player control");}else{++players;check(a.playerOrders(0)&&!a.playerOrders(1)&&!a.playerOrders(0,false)&&!a.playerOrders(0,true,true),"Owner, global control and carrier restrictions gate orders");}
  const auto& group=l.components.stacks[a.group];for(size_t i=0;i<group.size();i++){int id=group[i];const auto& p=l.components.pieces[id];const auto& runtime=l.activation.parts[id];check(!runtime.independent&&!runtime.serializedApplied&&runtime.state==8&&runtime.stateKnownMask==239&&runtime.parent==a.source,"Loaded members use constructor state and root physics parent");if(i){const auto& previous=l.components.pieces[group[i-1]];check(std::abs(p.stackOffsetY-previous.stackOffsetY-(previous.maxY-p.minY)/65536.0)<1e-9,"Original attachment height is available to shared terrain alignment");}
   const auto box=contactBounds({p.x+p.offsetX,p.y,p.z+p.offsetZ},l.contact.parts[id].bounds,p.yaw);const auto axis=transformPartVector(1,0,0,0,p.yaw,0);check(std::abs(box.axisX.x-axis[0])<.00001&&std::abs(box.axisX.z-axis[2])<.00001,"Collision uses original source yaw rather than Training zero yaw");
  }
 }
 check(ready==10&&players==2&&ai==8,"Two player assemblies and eight AI assemblies initialize without starting AI");
 for(size_t i=0;i<l.activation.parts.size();i++){const auto& p=l.activation.parts[i];const auto& e=l.data.entities[l.sourceIndices[i]];check(p.sourceFlags==e.flags&&p.sourceState==e.state,"Serialized component data remains intact");if(e.role==1)check(p.independent&&p.serializedApplied&&p.state==e.state&&p.stateKnownMask==255,"Loose part loader applies saved state independently");}
 const auto source=l.data;for(auto& e:l.data.entities)if(e.role==3){e.flags=0;e.state=1;}l.initializeActivation();check(std::all_of(l.activation.parts.begin(),l.activation.parts.end(),[](const auto& p){return p.independent||p.state==8;}),"Dormant-looking serialized member flags cannot disable freshly constructed members");l.data=source;l.initializeActivation();
 const auto valid=levelBytes(l.def.name,"-activation.bin");for(int mode=0;mode<5;mode++){auto b=valid;if(mode==0)b.pop_back();if(mode==1)b[8]=24;if(mode==2)b[16]=5;if(mode==3)b[20]=1;if(mode==4)b[28]=3;bool rejected=false;try{decodeActivationSetup(b,l.def.index,l.def.dimension);}catch(const std::exception&){rejected=true;}check(rejected,"Reject corrupt/mixed activation setup");}
 std::cout<<checks<<" native source activation and attachment checks passed\n";
}
void levelComponentTests(LoadedLevel& l,LevelTankSelection& selection){
 int checks=0;auto check=[&](bool v,const char* why){if(!v)throw std::runtime_error(why);++checks;};
 check(l.components.pieces.size()==72&&l.components.stacks.size()==72,"Source component count exceeds Training seven-part limit");int roots=0,eligible=0;
 for(size_t i=0;i<l.data.entities.size();i++){const auto& e=l.data.entities[i];if(e.role==2){++roots;const int g=l.entityToGroup[i];check(g>=0&&l.components.stacks[g].size()==size_t(e.members),"Source assembly membership retained");const auto stats=tankStats(l.components,selection.data,g);check(stats.radar>=0&&l.components.pieces[stats.radar].variant==e.owner,"Radar ownership retained");if(e.owner==0){check(selection.select(int(i)),"Original player tank can be selected");++eligible;}else check(!selection.select(int(i)),"Enemy and template assemblies are not player selectable");}else if(e.role!=3)check(!selection.select(int(i)),"Loose/non-tank records do not become player tanks");}
 check(roots==10&&eligible==2,"Only the two original player assemblies are eligible");
 for(size_t i=0;i<l.sourceIndices.size();i++){const int entity=l.sourceIndices[i];check(l.entityToPiece[entity]==int(i),"Stable source component identity");const auto actual=l.components.pose(int(i)),expected=l.poses[entity];check(actual.x==expected.x&&actual.y==expected.y&&actual.sprite==expected.sprite,"Component bridge preserves accepted pose");}
 const auto originalScene=l.scene.instances;const auto originalEntities=l.entityAt;const auto originalPieces=l.components.pieces;
 l.syncComponents();check(l.scene.instances.size()==originalScene.size()&&l.entityAt==originalEntities,"Dynamic scene preserves initial source order and instance count");
 for(size_t i=0;i<originalScene.size();i++){const auto& a=originalScene[i];const auto& b=l.scene.instances[i];check(a.x==b.x&&a.y==b.y&&a.sprite==b.sprite,"Dynamic scene preserves accepted initial placements");}
 const int movingGroup=selection.group,root=l.components.stacks.at(movingGroup).front();const auto originalFocus=l.components.focus(root);
 for(int id:l.components.stacks[movingGroup]){auto& p=l.components.pieces[id];p.x+=2;p.z-=1;p.spinYaw=1024;}
 l.syncComponents();const int source=l.sourceIndices[root],entity=l.data.entities[source].parent;const auto moved=l.components.pose(root);const auto focus=l.components.focus(root);check(moved.sprite==l.components.dynamicSlots[root]&&focus[0]-originalFocus[0]==72&&focus[1]-originalFocus[1]==12,"Shared mesh renderer updates heading and translated pose");
 bool picked=false;for(size_t i=0;i<l.scene.instances.size()&&!picked;i++)if(l.entityAt[i]==entity){const auto& o=l.scene.instances[i];const auto& s=l.scene.sprites[o.sprite];for(int y=0;y<s.height&&!picked;y++)for(int x=0;x<s.width&&!picked;x++)picked=l.pick(o.x+x,o.y+y)==entity;}
 check(picked&&selection.select(entity),"Moved source assembly remains pickable and player selectable");
 l.components.pieces=originalPieces;l.syncComponents();check(l.entityAt==originalEntities,"Restoring runtime poses restores source picking order");
 // Synthetic storage fixture only: no Stone Age collision data is substituted.
 Components c=l.components;Scenery scene=c.artwork;c.installMeshes(l.meshes,scene,l.componentMeshes);check(c.dynamicSlots.size()==72&&c.meshBindings.back()==l.componentMeshes.back(),"Shared mesh storage supports reused meshes and more than seven parts");
 auto invalid=l.componentMeshes;invalid.back()=int(l.meshes.parts.size());bool rejected=false;try{c.installMeshes(l.meshes,scene,invalid);}catch(const std::exception&){rejected=true;}check(rejected,"Reject invalid source mesh binding");
 Interactions interactions;const auto program=loadTraining();TrainingSession training(program,c,interactions);ContactWorld fixture;fixture.parts.resize(c.pieces.size());ContactPhysics physics(fixture,c,training,interactions);
 check(physics.states.size()==72&&physics.protectedParts.size()==72&&physics.angularVisible[71],"Dynamic contact state capacity");physics.states[71].moving=true;physics.driven[71]=true;physics.reset();check(!physics.states[71].moving&&!physics.driven[71]&&physics.driveVelocity.size()==72,"Dynamic contact reset retains capacity");
 Crane crane(c,training,{});TankDrive drive(physics,crane,selection.data);drive.orders[71].speed=3;drive.reset();check(drive.orders.size()==72&&drive.orders[71].speed==0&&physics.driven.size()==72,"Dynamic order reset retains capacity");
 selection.group=selection.radar=-1;selection.marker.instances.clear();std::cout<<checks<<" source-component and owner-selection checks passed\n";
}
void levelPointerTests(TrainingSceneHost& host,LoadedLevel& level,LevelTankSelection& selection){
 int checks=0,oldWidth=0,oldHeight=0;SDL_GetWindowSize(host.window,&oldWidth,&oldHeight);auto check=[&](bool v,const char* why){if(!v)throw std::runtime_error(why);++checks;};
 for(auto size:std::vector<std::array<int,2>>{{1280,960},{1400,700},{700,1100}}){
  check(SDL_SetWindowSize(host.window,size[0],size[1]),"Resize source-selection test");SDL_SyncWindow(host.window);SDL_RenderClear(host.renderer);SDL_RenderPresent(host.renderer);Camera camera;
  for(size_t entity=0;entity<level.data.entities.size();entity++)if(level.data.entities[entity].role==2){level.focus(camera,int(entity));bool found=false;
   for(size_t i=0;i<level.scene.instances.size()&&!found;i++)if(level.entityAt[i]==int(entity)){const auto& p=level.scene.instances[i];const auto& sprite=level.scene.sprites[p.sprite];for(int y=0;y<sprite.height&&!found;y++)for(int x=0;x<sprite.width&&!found;x++){const float sx=float(p.x+x-int(camera.x))+.5f,sy=float(p.y+y-int(camera.y))+.5f;if(sx<0||sx>=W||sy<52||sy>=H||level.pick(p.x+x,p.y+y)!=int(entity))continue;SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.button=SDL_BUTTON_LEFT;event.button.windowID=SDL_GetWindowID(host.window);check(SDL_RenderCoordinatesToWindow(host.renderer,sx,sy,&event.button.x,&event.button.y),"Map source pixel into resized window");check(SDL_ConvertEventToRenderCoordinates(host.renderer,&event),"Recover logical source pixel from resized window");const bool selected=selection.pointer(event.button.x,event.button.y,camera);check(selected==(level.data.entities[entity].owner==0),"Resized source click preserves owner selection and camera offset");found=true;}}
   if(level.data.entities[entity].owner==0)check(found,"Original player tank is visible for resized selection test");
  }
  check(!selection.pointer(-1,200,camera)&&!selection.pointer(640,200,camera)&&!selection.pointer(320,10,camera)&&!selection.pointer(320,480,camera),"Letterbox and fixed header cannot select a tank");
 }
 check(SDL_SetWindowSize(host.window,oldWidth,oldHeight),"Restore review window after pointer tests");SDL_SyncWindow(host.window);SDL_Event pending;while(SDL_PollEvent(&pending)){}selection.group=selection.radar=-1;selection.marker.instances.clear();std::cout<<checks<<" resized source-selection input checks passed\n";
}
void levelMovementTests(LoadedLevel& level){
 int checks=0;auto check=[&](bool ok,const char* why){if(!ok)throw std::runtime_error(why);checks++;};const auto original=level.components.pieces;
 // Full source scene regression: a valid initial route must actually arrive,
 // rather than treating a discarded blocked route as successful completion.
 for(const auto goal:{std::array<double,2>{104,117},{116,112},{109,118},{110,94},{101,93}}){
  level.components.pieces=original;LevelSimulation trial(level);
  int player=-1;for(const auto& a:level.activation.assemblies)if(a.playerOrders(0)){player=a.group;break;}
  const int root=level.components.stacks[player].front();trial.drive.select(root);const bool accepted=trial.destination(goal[0],goal[1]);check(accepted,"Original scene/snow detour starts with a valid order");
  bool passable=true;int firstBlocked=-1;for(int tick=0;tick<1000;tick++){trial.step();const auto pos=trial.physics.position(root);passable&=trial.drive.landAt(player,pos.x,pos.z);if(trial.drive.orders[player].blocked&&firstBlocked<0)firstBlocked=tick;if(std::hypot(pos.x-goal[0],pos.z-goal[1])<.2)break;}
  const auto pos=trial.physics.position(root);if(std::hypot(pos.x-goal[0],pos.z-goal[1])>=.3){const auto& order=trial.drive.orders[player];std::cerr<<"Source detour failure goal="<<goal[0]<<","<<goal[1]<<" pos="<<pos.x<<","<<pos.z<<" yaw="<<((level.components.pieces[root].yaw+level.components.pieces[root].spinYaw)&4095)<<" firstBlocked="<<firstBlocked<<" blocked="<<order.blocked<<" next="<<order.next<<" route="<<order.route.size()<<" contacts="<<trial.physics.contacts<<" free="<<trial.drive.freeAt(player,pos.x,pos.z)<<" status="<<trial.drive.status<<'\n';}
  check(std::hypot(pos.x-goal[0],pos.z-goal[1])<.3,"Source tank completes obstacle detour without losing its route");check(passable,"Source tank detours preserve original forbidden material and water restrictions");
 }
 level.components.pieces=original;level.syncComponents();
 LevelSimulation simulation(level);auto& d=simulation.drive;auto& p=simulation.physics;
 std::vector<int> players;for(const auto& a:level.activation.assemblies){if(a.playerOrders(0))players.push_back(a.group);else check(!d.select(level.components.stacks[a.group].front()),"Enemy owner/control rejects shared movement selection");}
 check(players.size()==2,"Both original player assemblies reach shared driving");
 for(int group:players){const int root=level.components.stacks[group].front();const auto start=p.position(root);check(d.select(root),"Select original player tank through shared driver");
  check(simulation.destination(start.x+4,start.z),"Normal land destination on actual Stone Age terrain");
  for(int tick=0;tick<12;tick++)simulation.step();const auto moving=p.position(root);check(std::hypot(moving.x-start.x,moving.z-start.z)>.1,"Original tank advances through shared contact integration");
  check(simulation.destination(start.x+3,start.z+1),"Subsequent normal order replaces route during movement");
  int ticks=0;for(;ticks<240;ticks++){simulation.step();if(d.orders[group].next>=d.orders[group].route.size())break;}
  const auto end=p.position(root);check(std::hypot(end.x-start.x-3,end.z-start.z-1)<.3,"Original tank reaches replacement destination");
  check(!simulation.destination(0,start.z),"Shared map boundary rejects movement");
  check(!simulation.destination(110,112),"Factory contact rejects a destination inside original structure");
  check(d.freeAt(group,end.x,end.z)&&p.solidFree(group),"Moved tank respects prepared scene and component collision");
  level.syncComponents();const int radar=d.stats(group).radar;const auto pixel=cranePixel(level.components,radar);Camera camera;camera.x=pixel[0]-320;camera.y=pixel[1]-240;camera.move(level.world,0,0);d.selected=-1;
  check(simulation.pointer(float(pixel[0]-camera.x),float(pixel[1]-camera.y),camera)&&d.selected==group,"Pointer selects the moved original assembly through shared picking");
  const auto target=d.screen(end.x+2,end.z);check(simulation.pointer(float(target[0]-camera.x),float(target[1]-camera.y),camera),"Normal pointer terrain order uses shared inverse projection");
  check(std::hypot(d.orders[group].x-end.x-2,d.orders[group].z-end.z)<.1,"Pointer target reprojects onto actual Stone Age terrain");
  bool waterBlocked=false;for(int x=1;x<125&&!waterBlocked;x++)for(int z=1;z<125&&!waterBlocked;z++){const auto& cell=p.world.cells[p.world.cell(x,z)];if(cell.type!=7&&cell.water>p.world.height(x,z)+8192){check(!d.freeAt(group,x,z),"Existing land driver rejects submerged original water terrain");waterBlocked=true;}}
  check(waterBlocked,"Water restriction exercised on source level cells");
 }
 for(size_t id=0;id<original.size();id++)if(!simulation.supported[id]){const auto& a=original[id];const auto& b=level.components.pieces[id];check(a.x==b.x&&a.z==b.z&&a.y==b.y&&a.offsetX==b.offsetX&&a.offsetZ==b.offsetZ&&a.spinYaw==b.spinYaw,"Unsupported actors remain anchored without changing accepted source poses");}
 // Isolate the original factory contact for this solver regression: the
 // neighboring receiver overlaps the approach, so a full-scene rebound is not
 // a single-obstacle expectation. Geometry, mass and source pose stay original.
 const int group=players.front(),root=level.components.stacks[group].front();const auto factory=*std::find_if(p.world.obstacles.begin(),p.world.obstacles.end(),[](const auto& o){return o.mass==655360000;});p.world.obstacles={factory};const auto fixed=p.box(factory),body=p.box(root);const auto origin=p.position(root);const double extent=std::abs(body.axisX.x)*body.half.x+std::abs(body.axisZ.x)*body.half.z,x=fixed.center.x-fixed.half.x-extent+.05,z=fixed.center.z,y=origin.y+fixed.center.y-body.center.y;
 p.translate(group,{x-origin.x,y-origin.y,z-origin.z});p.states[group].velocity={.5,0,0};p.states[group].moving=true;p.states[group].grounded=false;p.integrateGroup=[group](int actor){return actor==group;};p.driven[group]=0;const int contacts=p.contacts;p.step();if(!(p.contacts>contacts&&p.states[group].velocity.x<0&&p.states[group].velocity.x> -1))std::cerr<<"Factory contact diagnostic: contacts="<<p.contacts-contacts<<" vx="<<p.states[group].velocity.x<<" y="<<p.position(root).y<<" status="<<p.status<<char(10);check(p.contacts>contacts&&p.states[group].velocity.x<0&&p.states[group].velocity.x> -1,"Actual heavy factory collision rebounds without signed mass overflow");
 level.syncComponents();check(!level.scene.instances.empty(),"Shared moving scene rebuild completes");level.components.pieces=original;level.syncComponents();
 std::cout<<checks<<" original-level shared movement and anchored-contact checks passed\n";
}
int levelPreview(TrainingSceneHost& host,const std::string& selector,bool test){
 SDL_Texture* texture=nullptr;host.quitRequested=false;host.error.clear();host.winner=-1;
 try{LoadedLevel level(selector);LevelTankSelection tankSelection(level);if(test){cameraPanTests(level.world);levelLoadingTests(level);levelContactTests(level);levelActivationTests(level);levelComponentTests(level,tankSelection);levelPointerTests(host,level,tankSelection);levelMovementTests(level);levelCraneTests(level);levelPhysicalInputTests(level);levelResourceTests();levelResourceContactTests();levelResourceDamageTests();levelParentResourceTests();levelWheelSheepTests();levelHealthLifecycleTests();levelProjectileTests();levelSourceCombatTests();levelFactoryHealthTests();levelFactoryTests();levelFactorySheepTests();levelPowerupTests();levelTankRankTests();levelScenePowerupTests();levelFactorySidebarTests();levelFactoryOutputTests();}LevelSimulation simulation(level);simulation.physicalInput();FactorySidebar sidebar(level.meshes,simulation.factoryOutputs,&level.powerupArtwork);LevelCarrierInput input;LevelRelativeMouse relativeMouse(host.window);double simulationTime=0;Camera camera;sidebar.camera(camera);camera.reset(level.world);int selected=-1,next=0,frames=0,gooRegion=0;bool running=true,escaped=false,reset=false;Uint64 last=SDL_GetTicks(),start=last;
  WorldAudio audio;WorldSoundPitch soundPitch;
  if(!test&&audio.open()){audio.setVolume(host.fxVolume);simulation.physics.sound=[&](const WorldSoundEvent& event){const auto* clip=audio.clip(event.bank,event.sample);if(!clip)return;const auto mix=worldSoundSpatial(event,simulation.carrier.x,simulation.carrier.z);if(mix.volume>0)audio.play(event.bank,event.sample,mix.volume/127.0f,mix.pan,soundPitch.rate(event,clip->rate),mix.distance);};}
  texture=SDL_CreateTexture(host.renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
  auto key=[&](SDL_Keycode k){SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.windowID=SDL_GetWindowID(host.window);e.key.key=k;if(!SDL_PushEvent(&e))throw std::runtime_error(SDL_GetError());};
  auto inspectCategory=[&](int category){const int roles[]={10,9,2,11,9};for(size_t n=1;n<=level.data.entities.size();n++){const int id=(std::max(-1,selected)+int(n))%int(level.data.entities.size());const auto& r=level.data.entities[id];if(r.role!=roles[category]||((category==1||category==4)&&r.subtype!=(category==1?4:0))||(category==2&&r.owner!=1))continue;selected=id;level.focus(camera,id);break;}};
  auto capturePreview=[&](const char* name){auto* surface=SDL_RenderReadPixels(host.renderer,nullptr);if(!surface)throw std::runtime_error(SDL_GetError());const bool saved=SDL_SaveBMP(surface,(std::string(SDL_GetBasePath())+"../screenshots/stoneage-content-"+name+".bmp").c_str());SDL_DestroySurface(surface);if(!saved)throw std::runtime_error(SDL_GetError());};
  while(running){SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_EVENT_MOUSE_MOTION&&(SDL_GetWindowFlags(host.window)&SDL_WINDOW_INPUT_FOCUS))input.motion(e);if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST||e.type==SDL_EVENT_WINDOW_FOCUS_GAINED)input.clear(simulation);SDL_ConvertEventToRenderCoordinates(host.renderer,&e);if(e.type==SDL_EVENT_QUIT){host.quitRequested=true;running=false;}if(e.type==SDL_EVENT_KEY_DOWN){if(e.key.key==SDLK_HOME||e.key.key==SDLK_TAB||e.key.key==SDLK_B||e.key.key==SDLK_R||(e.key.key>=SDLK_F1&&e.key.key<=SDLK_F7))input.followCamera=false;if(e.key.key==SDLK_F7){for(size_t id=0;id<level.data.entities.size();id++)if(level.data.entities[id].role==2&&level.data.entities[id].owner==0){selected=int(id);level.focus(camera,selected);break;}}if(e.key.key>=SDLK_F1&&e.key.key<=SDLK_F5)inspectCategory(int(e.key.key-SDLK_F1));if(e.key.key==SDLK_F6){for(const auto& w:level.waters)if(w.type==4){waterFocus(level.world,w,camera,gooRegion++%int(w.focus.size()));selected=-1;break;}}if(e.key.key==SDLK_ESCAPE){escaped=true;running=false;}if(e.key.key==SDLK_HOME){camera.reset(level.world);reset=true;}if(e.key.key==SDLK_TAB&&!level.focusable.empty()){selected=level.focusable[size_t(next++%int(level.focusable.size()))];level.focus(camera,selected);}if(e.key.key==SDLK_B||e.key.key==SDLK_R){for(int id:level.focusable)if(level.data.entities[id].role==(e.key.key==SDLK_B?5:6)){selected=id;level.focus(camera,id);break;}}}if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.windowID==SDL_GetWindowID(host.window)&&e.button.button==SDL_BUTTON_RIGHT)simulation.carrierMagnet(simulation.playerCarrier.owner);if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.windowID==SDL_GetWindowID(host.window)&&e.button.button==SDL_BUTTON_LEFT){selected=GameplaySidebar::worldPoint(int(e.button.x),int(e.button.y))?level.sourceInspection(level.pick(int(camera.x)+int(e.button.x),int(camera.y)+int(e.button.y))):-1;simulation.contextClick(simulation.playerCarrier.owner,(SDL_GetModState()&SDL_KMOD_CTRL)!=0);if(simulation.drive.selected>=0){tankSelection.group=simulation.drive.selected;tankSelection.radar=simulation.drive.stats(tankSelection.group).radar;}}}
   const Uint64 now=SDL_GetTicks();const double dt=std::min(0.05,(now-last)/1000.0);last=now;const bool focused=(SDL_GetWindowFlags(host.window)&SDL_WINDOW_INPUT_FOCUS)!=0;const bool* keys=SDL_GetKeyboardState(nullptr);simulation.attackHeld=focused&&(SDL_GetModState()&SDL_KMOD_CTRL);if(focused){if(keys[SDL_SCANCODE_W]||keys[SDL_SCANCODE_A]||keys[SDL_SCANCODE_S]||keys[SDL_SCANCODE_D]||keys[SDL_SCANCODE_UP]||keys[SDL_SCANCODE_DOWN]||keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_RIGHT])input.followCamera=false;camera.pan(level.world,keys,SDL_GetModState(),dt,500);}
   if(!test){simulationTime+=dt;while(simulationTime>=.049){input.sample(simulation);if(focused&&input.followCamera)simulation.follow(camera);simulation.step();simulationTime-=.049;}simulation.render();tankSelection.group=simulation.drive.selected;tankSelection.radar=tankSelection.group>=0?simulation.drive.stats(tankSelection.group).radar:-1;}
   void* pixels=nullptr;int pitch=0;if(!SDL_LockTexture(texture,nullptr,&pixels,&pitch))throw std::runtime_error(SDL_GetError());frame(level.world,camera,pixels,pitch);for(const auto& w:level.waters)waterFrame(w,level.world.palette,int(camera.x),int(camera.y),test?0:int((now-start)/33),pixels,pitch);sceneryFrame(level.scene,level.world.palette,int(camera.x),int(camera.y),pixels,pitch);tankSelection.update(int(camera.x),int(camera.y),simulation.rankStyle(tankSelection.group));sceneryFrame(tankSelection.marker,level.world.palette,int(camera.x),int(camera.y),pixels,pitch);const auto factory=std::find_if(simulation.factories.begin(),simulation.factories.end(),[&](const auto& f){return f.owner==simulation.playerCarrier.owner;});sidebar.draw(factory==simulation.factories.end()?nullptr:&*factory,simulation.factoryOutputs,level.world.palette,pixels,pitch,factory==simulation.factories.end()?nullptr:&factory->health);SDL_UnlockTexture(texture);
   SDL_SetRenderDrawColor(host.renderer,0,0,0,255);SDL_RenderClear(host.renderer);SDL_RenderTexture(host.renderer,texture,nullptr,nullptr);if(test){SDL_FRect strip{0,0,640,52};SDL_RenderFillRect(host.renderer,&strip);SDL_SetRenderDrawColor(host.renderer,255,235,80,255);SDL_RenderDebugText(host.renderer,8,4,"STONE AGE - shared tanks and crane; mission systems pending");SDL_RenderDebugText(host.renderer,8,18,"WASD pan | Alt+WASD 3x | Home setup | Tab entity | Esc menu");SDL_RenderDebugText(host.renderer,8,32,"Mouse: fly | Left: select/order below bird | Right: magnet toggle");
   if(tankSelection.group>=0)SDL_RenderDebugText(host.renderer,8,450,simulation.drive.status.c_str());if(selected>=0){const auto& r=level.data.entities[selected];char label[160];std::snprintf(label,sizeof(label),"Record %d class %d owner %d  source (%.3f, %.3f, %.3f)",selected,r.role,r.owner,r.source[0]/65536.0,r.source[1]/65536.0,r.source[2]/65536.0);SDL_RenderDebugText(host.renderer,8,464,label);for(size_t i=0;i<level.entityAt.size();i++)if(level.entityAt[i]==selected){const auto& o=level.scene.instances[i];const auto& s=level.scene.sprites[o.sprite];SDL_FRect box{float(o.x-camera.x),float(o.y-camera.y),float(s.width),float(s.height)};SDL_RenderRect(host.renderer,&box);}}}
   if(test){++frames;if(frames==1)key(SDLK_TAB);
    if(frames==2){if(selected!=0)throw std::runtime_error("Preview Tab event failed");const auto& o=level.poses[0];const auto& s=level.scene.sprites[o.sprite];bool sent=false;for(int y=0;y<s.height&&!sent;y++)for(int x=0;x<s.width&&!sent;x++)if(level.pick(o.x+x,o.y+y)==0){SDL_Event click{};click.type=SDL_EVENT_MOUSE_BUTTON_DOWN;click.button.windowID=SDL_GetWindowID(host.window);click.button.button=SDL_BUTTON_LEFT;click.button.x=float(o.x+x-int(camera.x));click.button.y=float(o.y+y-int(camera.y));if(!SDL_PushEvent(&click))throw std::runtime_error(SDL_GetError());sent=true;}if(!sent)throw std::runtime_error("Missing visible inspection pixel");selected=-1;}
    if(frames==3){if(selected!=0)throw std::runtime_error("Preview click event failed");key(SDLK_B);}
    if(frames==4){if(selected<0||level.data.entities[selected].role!=5)throw std::runtime_error("Preview base focus failed");capturePreview("base");key(SDLK_F1);}
    if(frames>=5&&frames<=10){const char* names[]={"crates","sheep","enemy","switches","boulders","goo"};if(frames<10){const int roles[]={10,9,2,11,9};if(selected<0||level.data.entities[selected].role!=roles[frames-5])throw std::runtime_error("World content category focus failed");}else if(selected!=-1||gooRegion!=1)throw std::runtime_error("Green liquid focus failed");capturePreview(names[frames-5]);if(frames<10)key(SDL_Keycode(SDLK_F1+frames-4));else key(SDLK_F7);}
    if(frames==11){if(selected<0||level.data.entities[selected].owner!=0)throw std::runtime_error("Player focus failed");const int group=level.entityToGroup[selected],top=level.components.stacks[group].back();const auto point=simulation.physics.position(top);simulation.carrier.x=point.x;simulation.carrier.z=point.z;bool sent=false;for(size_t i=0;i<level.entityAt.size()&&!sent;i++)if(level.entityAt[i]==selected){const auto& p=level.scene.instances[i];const auto& sprite=level.scene.sprites[p.sprite];for(int y=0;y<sprite.height&&!sent;y++)for(int x=0;x<sprite.width&&!sent;x++)if(level.pick(p.x+x,p.y+y)==selected){SDL_Event click{};click.type=SDL_EVENT_MOUSE_BUTTON_DOWN;click.button.windowID=SDL_GetWindowID(host.window);click.button.button=SDL_BUTTON_LEFT;click.button.x=float(p.x+x-int(camera.x));click.button.y=float(p.y+y-int(camera.y));if(!SDL_PushEvent(&click))throw std::runtime_error(SDL_GetError());sent=true;}}if(!sent)throw std::runtime_error("Missing player-tank click pixel");}
    if(frames==12){simulation.step();simulation.render();tankSelection.group=simulation.drive.selected;tankSelection.radar=tankSelection.group>=0?simulation.drive.stats(tankSelection.group).radar:-1;tankSelection.update(int(camera.x),int(camera.y));if(tankSelection.group<0||tankSelection.marker.instances.empty())throw std::runtime_error("Player tank selection/marker failed");capturePreview("player-selected");const auto pixel=cranePixel(level.components,level.components.stacks[tankSelection.group].back());SDL_Event click{};click.type=SDL_EVENT_MOUSE_BUTTON_DOWN;click.button.windowID=SDL_GetWindowID(host.window);click.button.button=SDL_BUTTON_RIGHT;click.button.x=float(pixel[0]-camera.x);click.button.y=float(pixel[1]-camera.y);if(!SDL_PushEvent(&click))throw std::runtime_error(SDL_GetError());}
    if(frames==13){if(!simulation.carrier.pendingMagnet||simulation.carrier.held>=0)throw std::runtime_error("Source pickup mutated outside the simulation clock");simulation.step();if(simulation.carrier.held<0||simulation.activation.playerOrders(tankSelection.group,0))throw std::runtime_error("Source right-click dismantling/ownership event failed");key(SDLK_HOME);key(SDLK_ESCAPE);}
    if(frames>14)throw std::runtime_error("Preview exit event failed");}
   if(!SDL_RenderPresent(host.renderer))throw std::runtime_error(SDL_GetError());if(!test&&host.verifyOpening&&++frames==2)key(SDLK_ESCAPE);SDL_Delay(8);
  }if(test){if(!escaped||!reset||camera.x+camera.left!=level.world.startX||camera.y+camera.top!=level.world.startY)throw std::runtime_error("Preview Home/Escape event failed");std::cout<<"15 native preview input checks passed\n";}SDL_DestroyTexture(texture);return 0;
 }catch(const std::exception& e){host.error=e.what();std::cerr<<e.what()<<'\n';SDL_DestroyTexture(texture);return 1;}
}
