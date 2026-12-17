#pragma once
// Shared component storage; Training cache decoding remains a separate adapter.
struct PartPose {int sprite,x,y;};
struct TankPiece {
 PartHealth health;
 NativeComponentRepairState repair;
 ActorRecovery recovery;
 ActorGraphicFeedback graphic;
 int graphicMode()const{return graphic.current(health.flash);}
 void writeGraphicMode(int mode){graphic.write(mode,health.flash);}
 void clearGraphicFeedback(){writeGraphicMode(0);graphic.setShade(0);}
 bool requestRecovery(uint32_t flags,int ticks){if(!recovery.request(flags,ticks))return false;writeGraphicMode(1);return true;}
 // Original component private0 drives tracks and weapon clocks, independently of health.
 int performance=65536;
 int performanceGraphicMode()const{return performance<65536?4:-1;}
 int liquidPerformance(int material){if(entityType!=0)return 0;if(material==2&&(kind==0||kind==2)&&performance==65536){performance=32768;return 1;}if((material==1||material==4)&&performance<65536){performance=65536;return 2;}return 0;}
 int damageRow()const{return health.flash.row()?health.flash.row():recovery.row();}
 void stepFeedback(){graphic.observe(health.flash);const bool recovering=recovery.active;recovery.step();if(recovering&&(!recovery.active||recovery.remaining<25))writeGraphicMode(recovery.highlight?1:0);const bool flash=health.flash.remaining!=0;health.flash.step();if(flash){graphic.setShade(health.flash.shade);if(!health.flash.remaining){writeGraphicMode(recovery.active?1:0);if(recovery.active)recovery.highlight=true;}}}
 NativeChromeMaterial chrome;
 ModelAnimationClock trackClock;bool trackAttached=false;
 uint64_t animationBirth=0,radarGroupEpoch=0; // Port lifetime guard for original radar detach/reattach group reset.
 //487b30 ->485730 zeroes all64 private bytes;4429a0 reads signed private0f.
 uint16_t radarWorkTicks=0;bool radarWorkKnown=true;
 int stackVelocity=0,nativeStateTicks=0;
 int instanceColor=-1,instanceColorFaces=0,renderedInstanceColor=-2;
 int hoverShade=0,renderedHoverShade=-1,renderedGraphicMode=-1,renderedGraphicShade=-1; // Hover input; graphic.shade retains the ordered display value.
 std::array<int,6> shadowBounds{};bool hasShadowBounds=false; // Original graphic extents, independent of conservative collision envelopes.
 int lastTankCollisionOwner=-1; // Modern roller contact remembers the last assembled faction after detachment.
 int era=0,state=0,entityType=0;uint8_t assemblyLockTicks=0;
 int sourceX,sourceY,sourceZ,yaw,kind,variant,model,minY,maxY,collisionMinY;
 bool active=true,airborne=false,localFrames=false;double offsetX=0,offsetZ=0;int x=0,z=0,turn=0,group=0,pitch=0,roll=0,spinYaw=0,localYaw=0;double y=0,stackOffsetY=0;std::vector<PartPose> frames;
};
struct Components {
 std::shared_ptr<tanktics::MeshRasterWorkers> rasterWorkers;bool parallelMeshImages=true;

 bool externalFeedback=false,externalComponentState=false,nativeLighting=false;
 void enableNativeLighting(Scenery& targetScene){nativeLighting=true;for(auto& angles:cachedAngles)angles={-1,-1,-1,-1};updateMeshImages(targetScene);}
 std::function<bool(int,int)> allowStack;
 // Post-mutation topology notification. added==-1 denotes removal/dissolution.
 //49cc60 completes a player/contact assembly after raw4897e0 attachment.
 //Templates use raw attachment and do not issue this additional event.
 std::function<void(int,int)> groupChanged,contactAssembly;
 //Validated departure, before membership/actor ownership can change.
 std::function<void(int)> beforeDetach;
 //Prepare source-owned pose publication while the original parent is alive.
 std::function<std::function<void()>(int)> prepareDetachPublication;
 std::function<bool(int,SceneryInstance&)> renderPose;
 std::function<bool(int,std::array<int32_t,12>&)> actorMeshTransform;
 std::vector<std::array<int32_t,12>> cachedActorTransforms;
 std::function<bool(int,uint16_t&)> chromeFaceCount;
 std::function<bool(int,PartMesh&,const PartRotation&)> chromeMesh;
 std::function<void(int)> temporaryState;
 std::vector<int16_t> cachedChromeFaces;
 bool startChrome(int body,uint8_t selector,bool preflight=false){if(body<0||body>=int(pieces.size())||!pieces[body].active||!chromeFaceCount)return false;NativeChromeClock::Plan plan;if(!pieces[body].chrome.clock.prepareStart(selector,[&](uint16_t& count){return chromeFaceCount(body,count);},plan))return false;if(!preflight)pieces[body].chrome.apply(plan);return true;}
 bool hasActiveChrome()const{return std::any_of(pieces.begin(),pieces.end(),[](const auto& p){return p.active&&p.chrome.enabled&&p.chrome.clock.raw[0]!=255;});}
 bool stepChrome(uint64_t tick,const std::function<bool(int)>& drawable){struct Change{int body;NativeChromeClock::Plan plan;};std::vector<Change> changes;for(int body=0;body<int(pieces.size());body++){const auto& p=pieces[body];if(!p.active||!p.chrome.enabled||p.chrome.clock.raw[0]==255||p.chrome.drawnTick==tick||!drawable||!drawable(body))continue;Change change;change.body=body;if(!chromeFaceCount||!p.chrome.clock.prepareTick([&](uint16_t& count){return chromeFaceCount(body,count);},change.plan))return false;changes.push_back(change);}for(const auto& change:changes){pieces[change.body].chrome.apply(change.plan);pieces[change.body].chrome.drawnTick=tick;}return true;}

 const PartMesh* currentMesh(int body)const{if(!meshes||body<0||body>=int(pieces.size())||body>=int(meshBindings.size())||body>=int(visualMeshes.size()))return nullptr;const int tread=trackMesh(body);const auto& bank=tread>=0?trackArt->meshes:*meshes;const int index=tread>=0?tread:visualMeshes[body]>=0?visualMeshes[body]:meshBindings[body];return index>=0&&index<int(bank.parts.size())?&bank.parts[index]:nullptr;}

 std::function<double(int)> meshClipPlane;std::vector<double> cachedClipPlanes;
 int dimension=0;Scenery artwork;std::vector<double> staticDepths;std::vector<uint8_t> staticVisible;std::vector<int32_t> ground;
 std::vector<TankPiece> pieces;std::vector<std::vector<int>> stacks;
 HealthTotals health(int group)const{HealthTotals total;for(int id:stacks.at(group))if(pieces[id].active)total.include(pieces[id].health);return total;}
 std::shared_ptr<TrackAnimations> trackArt;
 //489cf0: bind on attachment, start frozen;425bf0 advances the retained clock.
 void stepTrackAnimations(){if(!trackArt)return;for(size_t id=0;id<pieces.size();id++){auto& p=pieces[id];if(p.entityType!=0||p.kind!=0)continue;/*Preserve established native attachment; loaded clocks still use their existing first-attachment bridge.*/if(!p.trackClock.nativeOwner.expired()&&p.trackAttached)continue;const bool attached=p.active&&p.group>=0&&p.group<int(stacks.size())&&stacks[p.group].size()>1&&stacks[p.group].front()==int(id);if(attached&&!p.trackAttached&&p.variant>=0&&p.variant<25&&trackArt->firstMesh[p.variant]>=0){p.trackClock.rate=0;p.trackClock.start(p.variant,trackArt->programs[p.variant]);}p.trackAttached=attached;if(!p.trackClock.nativeOwner.expired())continue;if(p.active&&p.trackClock.program>=0)p.trackClock.step(trackArt->programs[p.trackClock.program]);p.trackClock.rate=0;}}
 //4b33f0: stopped or non-positive forward motion freezes the current model.
 void trackMotion(int id,int forward,bool stopped){if(id<0||id>=int(pieces.size()))return;auto& p=pieces[id];if(p.trackAttached&&p.trackClock.program>=0)p.trackClock.rate=!stopped&&forward>0?1:0;}
 int trackMesh(int id)const{const auto& p=pieces[id];return trackArt&&p.entityType==0&&p.kind==0&&p.trackClock.program>=0?trackArt->firstMesh[p.trackClock.program]+p.trackClock.frame:-1;}
 PartMeshes* meshes=nullptr;std::vector<int> dynamicSlots,meshBindings,visualMeshes;std::vector<std::array<int,4>> cachedAngles;std::vector<PartPose> dynamicPartPose;std::vector<int> cachedDamageShade;
 //4429d0: lock-expiry visits do not also query attraction. The explicit
 //actor owner calls this once at that body's native UID; legacy Training
 //keeps its existing bulk clock until its own actor pass is migrated.
 void stepComponentStateBody(int id,const std::function<void(int)>& attraction={}){if(id<0||id>=int(pieces.size()))return;auto& p=pieces[id];if(!p.active)return;if(!externalFeedback)p.stepFeedback();if(p.entityType!=0)return;if(!(p.state&1)||!p.assemblyLockTicks){if(attraction)attraction(id);}else if(p.assemblyLockTicks!=255){if(!--p.assemblyLockTicks)p.state&=~1;}if(p.state&2){if(temporaryState)temporaryState(id);else NativeTemporaryArmor::clearExpired(p.health,p.state);}}
 void stepComponentState(const std::function<void(int)>& attraction={}){for(size_t id=0;id<pieces.size();id++)stepComponentStateBody(int(id),attraction);}
 // 442dd0 attraction is narrower than contact assembly: equal eras only,
 // and a radar needs a tank wrapper rather than an independent engine.
 int attractionTarget(int upper,int lowerGroup)const{
  const auto& p=pieces.at(upper);const auto& lower=stacks.at(lowerGroup);
  if(!p.active||p.entityType!=0||lower.empty()||lowerGroup==p.group||lower.size()>=10)return -1;
  const int top=lower.back();const auto& target=pieces[top];
  if(!target.active||target.entityType!=0||p.era!=target.era||(allowStack&&!allowStack(upper,lowerGroup)))return -1;
  const bool compatible=lower.size()==1?((p.kind==1&&target.kind==0)||(p.kind==2&&target.kind==1)):((p.kind==1&&target.kind==1)||((p.kind==2||p.kind==3)&&(target.kind==1||target.kind==2)));
  return compatible?top:-1;
 }
 //Stable loose slots are per body; native wrappers may add independent group IDs.
 std::vector<int> homeGroups;
 int homeGroup(int body)const{return homeGroups.empty()?body:homeGroups.at(body);}
 void bindHomeGroup(int body,int group){if(homeGroups.empty())for(int id=0;id<int(pieces.size());id++)homeGroups.push_back(id);homeGroups.at(body)=group;}
 int appendBody(TankPiece body,int mesh,Scenery& scene){
  if(!meshes||mesh<0||mesh>=int(meshes->parts.size())||meshes->parts[mesh].model!=body.model)throw std::runtime_error("Invalid runtime body mesh");
  const int id=int(pieces.size()),slot=int(scene.sprites.size());if(homeGroups.empty()){for(int bodyId=0;bodyId<id;bodyId++)homeGroups.push_back(bodyId);}if(homeGroups.size()!=pieces.size())throw std::runtime_error("Invalid component home-group identity");body.group=int(stacks.size());homeGroups.push_back(body.group);
  artwork.sprites.resize(scene.sprites.size());ScenerySprite empty{1,1,{0},{0}};scene.sprites.push_back(empty);artwork.sprites.push_back(empty);
  pieces.push_back(std::move(body));stacks.push_back({id});meshBindings.push_back(mesh);visualMeshes.push_back(-1);dynamicSlots.push_back(slot);cachedAngles.push_back({-1,-1,-1,-1});dynamicPartPose.push_back({slot,0,0});cachedDamageShade.push_back(-1);cachedClipPlanes.push_back(-std::numeric_limits<double>::infinity());if(nativeLighting&&pieces.back().entityType==0)updateMeshImages(scene);return id;
 }
 void installMeshes(PartMeshes& source,Scenery& targetScene,std::vector<int> bindings={}){if(bindings.empty()){for(size_t i=0;i<pieces.size();i++)bindings.push_back(int(i));}if(bindings.size()!=pieces.size()||artwork.sprites.size()>targetScene.sprites.size())throw std::runtime_error("Invalid component mesh installation");for(size_t i=0;i<bindings.size();i++)if(bindings[i]<0||size_t(bindings[i])>=source.parts.size()||source.parts[bindings[i]].model!=pieces[i].model)throw std::runtime_error("Invalid component mesh binding");meshes=&source;if(source.damageShade.empty())source.damageShade=damageShade();if(!trackArt){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-track-animations.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original tread animation assets");trackArt=std::make_shared<TrackAnimations>(decodeTrackAnimations(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{})));trackArt->meshes.damageShade=source.damageShade;}cachedDamageShade.assign(pieces.size(),-1);cachedClipPlanes.assign(pieces.size(),-std::numeric_limits<double>::infinity());meshBindings=std::move(bindings);dynamicSlots.resize(pieces.size());cachedAngles.assign(pieces.size(),{-1,-1,-1,-1});visualMeshes.assign(pieces.size(),-1);dynamicPartPose.resize(pieces.size());artwork.sprites.resize(targetScene.sprites.size());for(size_t i=0;i<pieces.size();i++){dynamicSlots[i]=int(targetScene.sprites.size());ScenerySprite empty{1,1,{0},{0}};targetScene.sprites.push_back(empty);artwork.sprites.push_back(empty);dynamicPartPose[i]={dynamicSlots[i],0,0};}}
 PartMeshImage renderMesh(const PartMeshes& bank,int mesh,const TankPiece& part,const std::array<int,4>& angles,int hit,double clip,const std::array<int32_t,12>* affine=nullptr,int body=-1)const{
  auto geometry=bank.parts.at(mesh);if(part.instanceColor>=0){if(part.instanceColor>255||part.instanceColorFaces<0||part.instanceColorFaces>int(geometry.faces.size()))throw std::runtime_error("Invalid instance color prefix");for(int face=0;face<part.instanceColorFaces;face++)geometry.faces[face].color=part.instanceColor;}
  const bool chromed=body>=0&&part.chrome.enabled&&part.chrome.faces>0;
  if(chromed){PartRotation matrix=modelEffectRotation(angles[0],angles[1],angles[2],nativeLightingSine());if(affine)for(int row=0;row<3;row++)for(int column=0;column<3;column++)matrix[row][column]=(*affine)[row*4+column];if(!chromeMesh||!chromeMesh(body,geometry,matrix))throw std::runtime_error("Unresolved original component chrome material");}
  if(affine){PartRotation matrix{};for(int row=0;row<3;row++)for(int column=0;column<3;column++)matrix[row][column]=(*affine)[row*4+column];const int mode=part.graphicMode(),shade=part.graphic.shade;
   if(nativeLighting&&part.entityType==0&&(mode!=6||chromed))geometry=nativeLitPartMesh(sharedNativeMeshShading(),geometry,matrix,uint8_t(mode),shade,16);
   for(auto& vertex:geometry.vertices){const double input[]{vertex.x,vertex.y,vertex.z};double out[3]{};for(int row=0;row<3;row++){out[row]=(*affine)[row*4+3]/65536.0;for(int column=0;column<3;column++)out[row]+=matrix[row][column]*input[column]/65536.0;}vertex={out[0],out[1],out[2]};}
   const int row=nativeLighting&&part.entityType==0&&mode==6&&!chromed?1+std::min(31,16+shade):hit;return rasterPartMeshGeometry(bank,geometry,0,0,0,{1,1,1},false,256,nullptr,row,clip,nullptr,nullptr,nativeLighting?&sharedNativeMeshShading().banks:nullptr);
  }
  if(nativeLighting&&part.entityType==0){const auto matrix=modelEffectRotation(angles[0],angles[1],angles[2],nativeLightingSine());const int mode=part.graphicMode(),shade=part.graphic.shade;if(mode!=6||chromed)return rasterNativePartMesh(bank,sharedNativeMeshShading(),geometry,matrix,uint8_t(mode),shade,16,256,clip);/*Retained uniform bank6 adapter; full native per-face damage dispatch remains separate.*/const int row=1+std::min(31,16+shade);return rasterPartMeshGeometry(bank,geometry,0,0,0,{1,1,1},false,256,&matrix,row,clip);}
  return rasterPartMeshGeometry(bank,geometry,angles[0],angles[1],angles[2],{1,1,1},false,256,nullptr,hit,clip);
 }
 void updateMeshImages(Scenery& targetScene){if(!meshes)return;cachedActorTransforms.resize(pieces.size());cachedChromeFaces.resize(pieces.size());if(!parallelMeshImages||!nativeLighting||!actorMeshTransform||std::thread::hardware_concurrency()<2||std::any_of(pieces.begin(),pieces.end(),[](const auto& p){return p.active&&p.chrome.enabled;})){for(size_t i=0;i<pieces.size();i++){auto& p=pieces[i];std::array<int32_t,12> affine{};const bool transformed=actorMeshTransform&&actorMeshTransform(int(i),affine);const double clip=meshClipPlane?meshClipPlane(int(i)):-std::numeric_limits<double>::infinity();const int tread=trackMesh(int(i));if(!p.active||(!(nativeLighting&&p.entityType==0)&&tread<0&&visualMeshes.at(i)<0&&!p.pitch&&!p.roll&&!p.spinYaw&&!p.localYaw&&!p.damageRow()&&!std::isfinite(clip)&&p.instanceColor<0)){cachedClipPlanes[i]=clip;continue;}const std::array<int,4> angles{p.pitch,(p.yaw+p.turn*256+p.spinYaw+p.localYaw)&4095,p.roll,tread>=0?-2-tread:visualMeshes.at(i)>=0?visualMeshes.at(i):meshBindings.at(i)};const int hit=p.damageRow();const int16_t chromeFaces=p.chrome.enabled?p.chrome.faces:0;if(cachedChromeFaces[i]==chromeFaces&&cachedActorTransforms[i]==affine&&cachedAngles[i]==angles&&cachedDamageShade[i]==hit&&cachedClipPlanes[i]==clip&&p.renderedInstanceColor==p.instanceColor&&p.renderedHoverShade==p.hoverShade&&p.renderedGraphicMode==p.graphicMode()&&p.renderedGraphicShade==p.graphic.shade)continue;const auto& bank=tread>=0?trackArt->meshes:*meshes;const int mesh=tread>=0?tread:angles[3];const auto im=renderMesh(bank,mesh,p,angles,hit,clip,transformed?&affine:nullptr,int(i));cachedChromeFaces[i]=chromeFaces;cachedActorTransforms[i]=affine;p.renderedInstanceColor=p.instanceColor;p.renderedHoverShade=p.hoverShade;p.renderedGraphicMode=p.graphicMode();p.renderedGraphicShade=p.graphic.shade;const int slot=dynamicSlots[i];artwork.sprites.at(slot)=im.sprite;targetScene.sprites.at(slot)=im.sprite;dynamicPartPose[i]={slot,im.x,im.y};cachedAngles[i]=angles;cachedDamageShade[i]=hit;cachedClipPlanes[i]=clip;}return;}
  struct Job {size_t id;const PartMeshes* bank;int mesh;std::array<int,4> angles;int hit;double clip;bool transformed;std::array<int32_t,12> affine;int16_t chromeFaces;PartMeshImage image;};std::vector<Job> jobs;size_t faces=0;
  for(size_t i=0;i<pieces.size();i++){auto& p=pieces[i];std::array<int32_t,12> affine{};const bool transformed=actorMeshTransform&&actorMeshTransform(int(i),affine);const double clip=meshClipPlane?meshClipPlane(int(i)):-std::numeric_limits<double>::infinity();const int tread=trackMesh(int(i));if(!p.active||(!(nativeLighting&&p.entityType==0)&&tread<0&&visualMeshes.at(i)<0&&!p.pitch&&!p.roll&&!p.spinYaw&&!p.localYaw&&!p.damageRow()&&!std::isfinite(clip)&&p.instanceColor<0)){cachedClipPlanes[i]=clip;continue;}const std::array<int,4> angles{p.pitch,(p.yaw+p.turn*256+p.spinYaw+p.localYaw)&4095,p.roll,tread>=0?-2-tread:visualMeshes.at(i)>=0?visualMeshes.at(i):meshBindings.at(i)};const int hit=p.damageRow();const int16_t chromeFaces=p.chrome.enabled?p.chrome.faces:0;if(cachedChromeFaces[i]==chromeFaces&&cachedActorTransforms[i]==affine&&cachedAngles[i]==angles&&cachedDamageShade[i]==hit&&cachedClipPlanes[i]==clip&&p.renderedInstanceColor==p.instanceColor&&p.renderedHoverShade==p.hoverShade&&p.renderedGraphicMode==p.graphicMode()&&p.renderedGraphicShade==p.graphic.shade)continue;const auto& bank=tread>=0?trackArt->meshes:*meshes;const int mesh=tread>=0?tread:angles[3];jobs.push_back({i,&bank,mesh,angles,hit,clip,transformed,affine,chromeFaces,{}});faces+=bank.parts.at(mesh).faces.size();}
  const auto render=[&](size_t n){auto& j=jobs[n];j.image=renderMesh(*j.bank,j.mesh,pieces[j.id],j.angles,j.hit,j.clip,j.transformed?&j.affine:nullptr,int(j.id));};
  if(jobs.size()>1&&faces>=128){if(!rasterWorkers){try{rasterWorkers=std::make_shared<tanktics::MeshRasterWorkers>();}catch(const std::system_error&){}}if(rasterWorkers)rasterWorkers->run(jobs.size(),render);else for(size_t n=0;n<jobs.size();n++)render(n);}else for(size_t n=0;n<jobs.size();n++)render(n);
  for(const auto& j:jobs){const auto i=j.id;auto& p=pieces[i];const auto& im=j.image;cachedChromeFaces[i]=j.chromeFaces;cachedActorTransforms[i]=j.affine;p.renderedInstanceColor=p.instanceColor;p.renderedHoverShade=p.hoverShade;p.renderedGraphicMode=p.graphicMode();p.renderedGraphicShade=p.graphic.shade;const int slot=dynamicSlots[i];artwork.sprites.at(slot)=im.sprite;targetScene.sprites.at(slot)=im.sprite;dynamicPartPose[i]={slot,im.x,im.y};cachedAngles[i]=j.angles;cachedDamageShade[i]=j.hit;cachedClipPlanes[i]=j.clip;}
 }


 void reset(){cachedClipPlanes.assign(pieces.size(),-std::numeric_limits<double>::infinity());visualMeshes.assign(pieces.size(),-1);staticVisible.assign(staticDepths.size(),1);stacks.assign(homeGroups.empty()?pieces.size():size_t(*std::max_element(homeGroups.begin(),homeGroups.end())+1),{});for(size_t i=0;i<pieces.size();i++){auto& p=pieces[i];if(p.entityType==0&&p.assemblyLockTicks&&p.assemblyLockTicks!=255)p.state&=~1;p.assemblyLockTicks=0;p.trackClock={};p.trackAttached=false;if(p.kind==3)++p.radarGroupEpoch;p.active=true;p.health.flash={};p.chrome={};p.repair={};p.recovery={};p.graphic={};p.performance=65536;p.airborne=false;p.offsetX=p.offsetZ=0;p.pitch=p.roll=p.spinYaw=p.localYaw=0;p.stackOffsetY=0;p.stackVelocity=0;p.nativeStateTicks=0;p.instanceColor=-1;p.instanceColorFaces=0;p.renderedInstanceColor=-2;p.hoverShade=0;p.renderedHoverShade=-1;p.renderedGraphicMode=p.renderedGraphicShade=-1;p.x=p.sourceX/65536;p.z=p.sourceZ/65536;p.y=p.sourceY/65536.0;p.turn=0;p.group=homeGroup(int(i));stacks[p.group].push_back(int(i));}if(groupChanged)for(size_t group=0;group<stacks.size();group++)groupChanged(int(group),-1);}
 void remove(int id){auto& p=pieces.at(id);const int group=p.group;auto& g=stacks.at(group);const bool member=p.active&&std::find(g.begin(),g.end(),id)!=g.end();const auto publish=member&&prepareDetachPublication?prepareDetachPublication(id):std::function<void()>{};if(member&&beforeDetach)beforeDetach(id);g.erase(std::remove(g.begin(),g.end(),id),g.end());p.active=false;if(p.kind==3)++p.radarGroupEpoch;if(publish)publish();if(groupChanged)groupChanged(group,-1);}
 void unstack(int selected){if(!pieces.at(selected).active||pieces.at(selected).airborne)return;const int old=pieces.at(selected).group;const auto group=stacks.at(old);if(beforeDetach)for(int id:group)beforeDetach(id);stacks.at(old).clear();for(int id:group){auto& p=pieces[id];if(p.kind==3)++p.radarGroupEpoch;p.group=homeGroup(id);p.clearGraphicFeedback();p.stackOffsetY=0;stacks[p.group]={id};p.y=(ground.at(p.x*dimension+p.z)-p.collisionMinY)/65536.0;}if(groupChanged)groupChanged(old,-1);}
 bool detachTop(int selected){auto& p=pieces.at(selected);const int old=p.group;auto& group=stacks.at(old);if(!p.active||group.empty()||group.back()!=selected)return false;const auto publish=prepareDetachPublication?prepareDetachPublication(selected):std::function<void()>{};if(beforeDetach)beforeDetach(selected);group.pop_back();if(p.kind==3)++p.radarGroupEpoch;p.group=homeGroup(selected);stacks.at(p.group)={selected};p.clearGraphicFeedback();p.stackOffsetY=0;p.stackVelocity=0;if(publish)publish();if(groupChanged)groupChanged(old,-1);return true;}
 bool move(int selected,int dx,int dz){if(!pieces.at(selected).active||pieces.at(selected).airborne)return false;auto& group=stacks.at(pieces.at(selected).group);if(group.empty())return false;auto& base=pieces.at(group.front());const int x=base.x+dx,z=base.z+dz;if(x<0||z<0||x>=dimension-1||z>=dimension-1)return false;const double newY=(ground.at(x*dimension+z)-base.collisionMinY)/65536.0,delta=newY-base.y;for(int id:group){auto& p=pieces[id];p.x=x;p.z=z;p.y+=delta;}return true;}
 void turn(int selected,int step){if(!pieces.at(selected).active||pieces.at(selected).airborne)return;for(int id:stacks.at(pieces.at(selected).group)){auto& p=pieces[id];p.turn=(p.turn+step+16)%16;}}
 bool demo(){reset();for(int id:{1,5,2}){const auto base=pieces[0],part=pieces[id];if(!move(id,base.x-part.x,base.z-part.z)||!stack(id))return false;}return true;}
 // Shared attachment geometry. User assembly checks compatibility in stack;
 //4897e0 constructor attachment only checks member capacity and upper lock.
 bool attachMember(int selected,int targetGroup,bool align,int verticalKick){if(selected<0||selected>=int(pieces.size())||targetGroup<0||targetGroup>=int(stacks.size()))return false;auto& upper=pieces[selected];if(!upper.active||upper.entityType!=0||(upper.state&1)||upper.group<0||upper.group>=int(stacks.size())||upper.group==targetGroup||stacks[upper.group].size()!=1)return false;auto& lower=stacks[targetGroup];if(lower.empty()||lower.size()>=10)return false;const auto& base=pieces[lower.front()];const auto& top=pieces[lower.back()];if(!base.active||!top.active||base.entityType!=0||top.entityType!=0)return false;stacks[upper.group].clear();if(align){upper.x=base.x;upper.z=base.z;upper.offsetX=base.offsetX;upper.offsetZ=base.offsetZ;}upper.airborne=false;upper.y=top.y+(top.maxY-upper.minY)/65536.0;upper.localYaw=0;upper.stackVelocity=verticalKick;upper.nativeStateTicks=600;upper.turn=base.turn;upper.pitch=base.pitch;upper.roll=base.roll;upper.spinYaw=(base.yaw+base.spinYaw-upper.yaw)&4095;upper.stackOffsetY=top.stackOffsetY+(top.maxY-upper.minY)/65536.0;upper.group=targetGroup;if(upper.kind==3)++upper.radarGroupEpoch;lower.push_back(selected);if(groupChanged)groupChanged(targetGroup,selected);return true;}
 bool attachConstructedMember(int selected,int targetGroup){return attachMember(selected,targetGroup,true,0x8000);}
 bool stack(int selected,int targetGroup=-1,bool contact=false){auto& upper=pieces.at(selected);if(!upper.active||upper.airborne||upper.entityType!=0)return false;if(stacks.at(upper.group).size()!=1)return false;
  for(size_t i=0;i<stacks.size();i++){auto& lower=stacks[i];if((targetGroup>=0&&int(i)!=targetGroup)||lower.empty()||int(i)==upper.group||lower.size()>=10)continue;const auto& base=pieces[lower.front()];const auto& top=pieces[lower.back()];if(!contact&&(base.x!=upper.x||base.z!=upper.z))continue;
   if(base.entityType!=0||top.entityType!=0||(upper.state&1)||(top.state&1)||(allowStack&&!allowStack(selected,int(i))))continue;
   if(upper.era!=5&&std::any_of(lower.begin(),lower.end(),[&](int id){return pieces[id].era!=5&&pieces[id].era!=upper.era;}))continue;
   if(std::any_of(lower.begin(),lower.end(),[&](int id){return pieces[id].kind==3;}))continue;
   if(lower.size()==1){if(!((top.kind==0&&upper.kind==1)||(top.kind==1&&upper.kind==2)))continue;}else if(upper.kind==0||(top.kind==2&&upper.kind==1))continue;
   if(!attachMember(selected,int(i),contact,0))return false;if(contactAssembly)contactAssembly(int(i),selected);return true;
  }return false;
 }
 SceneryInstance meshPose(int id)const{const auto& p=pieces.at(id);if(meshes&&((nativeLighting&&p.entityType==0)||trackMesh(id)>=0||visualMeshes.at(id)>=0||p.pitch||p.roll||p.spinYaw||p.localYaw||p.damageRow()||p.instanceColor>=0||std::isfinite(cachedClipPlanes.at(id)))){const auto f=dynamicPartPose.at(id);const double x=p.x+p.offsetX,z=p.z+p.offsetZ;return {f.x+int(std::lround((x-z)*24+(dimension-1)*24+48)),f.y+int(std::lround((x+z)*12+234-p.y*(6*7.9289566e-05*65536))),f.sprite};}const auto f=p.frames.at(p.turn);if(p.localFrames){const double x=p.x+p.offsetX,z=p.z+p.offsetZ;return {f.x+int(std::lround((x-z)*24+(dimension-1)*24+48)),f.y+int(std::lround((x+z)*12+234-p.y*(6*7.9289566e-05*65536))),f.sprite};}const double dx=p.x+p.offsetX-p.sourceX/65536.0,dz=p.z+p.offsetZ-p.sourceZ/65536.0,dy=p.y-p.sourceY/65536.0;return {f.x+int(std::lround((dx-dz)*24)),f.y+int(std::lround((dx+dz)*12-dy*(6*7.9289566e-05*65536))),f.sprite};}
 SceneryInstance pose(int id)const{SceneryInstance custom;if(renderPose&&renderPose(id,custom))return custom;return meshPose(id);}
 std::vector<SceneryInstance> instances(const std::vector<std::pair<double,SceneryInstance>>& extra={})const{
  std::vector<std::pair<double,SceneryInstance>> order;for(size_t i=0;i<artwork.instances.size();i++)if(staticVisible[i])order.push_back({staticDepths[i],artwork.instances[i]});
  for(size_t i=0;i<pieces.size();i++){const auto& p=pieces[i];if(p.active&&p.graphic.visible)order.push_back({(p.x+p.offsetX+p.z+p.offsetZ)*156+p.y*128,pose(int(i))});}
  order.insert(order.end(),extra.begin(),extra.end());
  std::stable_sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a.first<b.first;});std::vector<SceneryInstance> out;for(const auto& o:order)out.push_back(o.second);return out;
 }
 std::array<int,2> focus(int selected)const{const auto& p=pieces.at(selected);return {int((p.x+p.offsetX-p.z-p.offsetZ)*24+(dimension-1)*24+48),int((p.x+p.offsetX+p.z+p.offsetZ)*12+234-p.y*(6*7.9289566e-05*65536))};}
};
void componentSelection(Scenery& selection,const Components& c,int id,int style,int cameraX,int cameraY,bool append=false){
 if(!append)selection.instances.clear();if(id<0||size_t(id)>=c.pieces.size()||!c.pieces[id].active)return;
 const auto pose=c.pose(id);const auto& sprite=c.artwork.sprites.at(pose.sprite);
 if(pose.x+sprite.width>cameraX&&pose.x<cameraX+W&&pose.y+sprite.height>cameraY&&pose.y<cameraY+H)selection.instances.push_back({c.focus(id)[0]-16,std::max(pose.y,cameraY)-32,style});
}
Components decodeComponents(const std::vector<uint8_t>& b,int worldWidth,int worldHeight){
 if(b.size()<32||std::memcmp(b.data(),"TNPC",4)||le32(b.data()+4)!=1)throw std::runtime_error("Invalid component header");
 const uint32_t sceneBytes=le32(b.data()+8),count=le32(b.data()+12),baseCount=le32(b.data()+16),turns=le32(b.data()+20),dimension=le32(b.data()+24),groundCount=le32(b.data()+28);
 if(count!=7||turns!=16||baseCount!=220||dimension<2||dimension>128||groundCount!=dimension*dimension||b.size()!=32+size_t(baseCount)*8+size_t(groundCount)*4+size_t(count)*(40+turns*12)+sceneBytes)throw std::runtime_error("Invalid component counts/length");
 Components out;out.dimension=int(dimension);size_t p=32;
 for(uint32_t i=0;i<baseCount;i++,p+=8){double depth;std::memcpy(&depth,b.data()+p,8);if(!std::isfinite(depth))throw std::runtime_error("Invalid component depth");out.staticDepths.push_back(depth);}
 for(uint32_t i=0;i<groundCount;i++,p+=4){int32_t height=int32_t(le32(b.data()+p));if(std::abs(int64_t(height))>32*65536)throw std::runtime_error("Invalid component ground");out.ground.push_back(height);}
 for(uint32_t i=0;i<count;i++){
  TankPiece part{};int values[10];for(int j=0;j<10;j++,p+=4)values[j]=int32_t(le32(b.data()+p));part.sourceX=values[0];part.sourceY=values[1];part.sourceZ=values[2];part.yaw=values[3];part.kind=values[4];part.variant=values[5];part.model=values[6];part.minY=values[7];part.maxY=values[8];part.collisionMinY=values[9];
  if(part.sourceX<0||part.sourceZ<0||part.sourceX%65536||part.sourceZ%65536||part.sourceX/65536>=int(dimension)-1||part.sourceZ/65536>=int(dimension)-1||part.sourceY< -32*65536||part.sourceY>32*65536||part.yaw!=0||part.kind<0||part.kind>3||part.variant<0||part.variant>79||part.model<0||part.model>=980||part.minY>part.maxY||part.minY< -8*65536||part.maxY>8*65536||part.collisionMinY<part.minY||part.collisionMinY>part.maxY)throw std::runtime_error("Invalid component source pose");
  for(uint32_t j=0;j<turns;j++,p+=12)part.frames.push_back({int(le32(b.data()+p)),int32_t(le32(b.data()+p+4)),int32_t(le32(b.data()+p+8))});out.pieces.push_back(part);
 }
 out.artwork=decodeScenery(std::vector<uint8_t>(b.begin()+p,b.end()),worldWidth,worldHeight);if(out.artwork.instances.size()!=baseCount)throw std::runtime_error("Component static scene mismatch");
 for(const auto& part:out.pieces)for(const auto& f:part.frames)if(f.sprite<0||size_t(f.sprite)>=out.artwork.sprites.size()||f.x< -256||f.y< -256||f.x>=worldWidth||f.y>=worldHeight)throw std::runtime_error("Invalid component frame");out.reset();return out;
}
Components loadComponents(const World& world){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-components.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing component cache; run build-world.ps1");auto out=decodeComponents(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world.w,world.h);const auto health=loadHealth();for(auto& part:out.pieces)part.health=initializeComponentHealth(health,part.model,part.era,0,false);return out;}
