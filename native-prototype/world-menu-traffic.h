// Members of MenuLevelBackdrop::State. Authored menu-only encounters use the
// normal source tank constructor, actor movement/combat packets and cleanup.
struct TrafficBounds {double left=1e30,top=1e30,right=-1e30,bottom=-1e30;bool valid()const{return left<=right&&top<=bottom;}};
struct TrafficRoute {ContactVector start,via,exit;int side=0;};
struct TrafficUnit {int group=-1,type=-1,owner=-1,phase=1;WorldActorLedger::Handle actor,target;TrafficRoute route;bool seen=false,departed=false,attacking=false;ContactVector attackStart,progressPoint;double travelledAfterAttack=0,lastProgress=0,nextAttackAt=0;int event=0,root=-1;bool cleanupDeferred=false;double nextExitSearch=0;};
struct TrafficEvent {int mode=0,count=0,created=0,retries=0;size_t first=0;double started=0,firstVisible=-1,nextSpawnAt=0;bool ready=false,armed=false;};
std::vector<TrafficEvent> trafficEvents;std::set<int> trafficObservedPools;double nextTrafficAt=0,lastTrafficVisible=-1;
std::unordered_map<int,int> trafficHealth;int trafficDamageHits=0,trafficKnockouts=0;double nextKnockoutAt=0;
std::vector<TrafficUnit> traffic;std::vector<int> trafficTypes;std::array<std::vector<int>,2> trafficOwnerTypes;std::set<int> trafficWeapons;
int trafficTeamEra(int owner)const{const auto& catalog=*simulation->templateCatalog;const int head=catalog.component(3,owner);if(head<0)throw std::runtime_error("Menu team radar era unavailable");return catalog.components[head].era;}
bool trafficCompatible(int type,int owner)const{const auto& catalog=*simulation->templateCatalog;const int expected=trafficTeamEra(owner);for(auto part:catalog.templates[type].parts){const int component=catalog.component(part[0],part[0]==3?owner:part[1]);if(component<0||catalog.components[component].era!=expected)return false;}return true;}
bool trafficTankAlive(WorldActorLedger::Handle actor)const{
 const auto& sim=*simulation;if(!sim.actors.valid(actor))return false;const int group=sim.actorOwners.wrapperForActor(actor);if(group<0||group>=int(sim.tanks.size())||!sim.tanks[group].live)return false;const auto stats=sim.drive.physicalStats(group);return stats.radar>=0&&level->components.pieces[stats.radar].active&&level->components.pieces[stats.radar].health.value>=0;
}
bool trafficTargetAlive(const SourceAttackTarget& target)const{
 if(target.fixed||target.source>=0)return true;if(target.group>=0)return trafficTankAlive(target.actor);return target.body>=0&&target.body<int(level->components.pieces.size())&&simulation->actors.valid(target.actor)&&level->components.pieces[target.body].active&&level->components.pieces[target.body].health.value>=0;
}
bool releaseDefeatedTrafficTarget(int group){
 auto& native=*mission->nativeCombat;if(!native.valid(group))return false;auto& state=native.get(group);const auto unit=std::find_if(traffic.begin(),traffic.end(),[&](const auto& u){return u.group==group&&!u.departed;});const bool defeated=(unit!=traffic.end()&&unit->attacking&&!trafficTankAlive(unit->target))||((state.current.actor.slot>=0||state.current.fixed)&&!trafficTargetAlive(state.current));if(!defeated)return false;
 native.resetTarget(group,state);state.automatic=false;if(unit==traffic.end()){const auto resume=state.pendingMove.valid?state.pendingMove:state.move;if(resume.valid&&resume.target<0){if(!native.requestActorMovePacket(group,resume.x,resume.z,resume.radius))throw std::runtime_error("Menu original patrol continuation unavailable");}else if(!native.requestStop(group))throw std::runtime_error("Menu defeated-target stop unavailable");}else{unit->attacking=false;unit->target={};unit->nextAttackAt=elapsed+4;unit->nextExitSearch=elapsed+2;unit->lastProgress=elapsed;const auto& stack=level->components.stacks[group];if(!stack.empty()&&!continueTrafficExit(*unit,simulation->physics.position(stack.front()))&&!native.requestActorMovePacket(group,unit->route.exit.x,unit->route.exit.z,0))throw std::runtime_error("Menu defeated-target continuation unavailable");}return true;
}
void retargetReachableMenuEnemy(int group){
 auto& sim=*simulation;if(sim.paused)return;auto found=std::find_if(traffic.begin(),traffic.end(),[&](const auto& unit){return !unit.departed&&unit.group==group&&unit.attacking;});if(found==traffic.end())return;const int slot=sim.tankTargets.find(group);if(slot<0)return;const auto& from=sim.tankTargets.slots[slot];const int currentGroup=sim.actorOwners.wrapperForActor(found->target),current=sim.tankTargets.find(currentGroup);if(current>=0){const auto& target=sim.tankTargets.slots[current];const int range=SourceWeaponAim::range(target.position-from.position);if(!target.excluded&&trafficTankAlive(found->target)&&range>from.minimum&&range<from.maximum)return;}const int nearest=sim.tankTargets.primary(group);if(nearest<0||nearest==currentGroup||!trafficTankAlive(sim.actorOwners.wrapper(nearest)))return;const int body=sim.combat->targetMember(nearest);if(body<0)return;if(!mission->nativeCombat->request(group,body,false))throw std::runtime_error("Menu reachable enemy retarget packet unavailable");found->target=sim.actorOwners.wrapper(nearest);found->attackStart=sim.physics.position(level->components.stacks[group].front());
}
bool trafficEngaged(const TrafficUnit& unit)const{if(unit.attacking)return true;const auto& sim=*simulation;const int group=unit.group;if(group<0||group>=int(sim.acquisition.size())||!mission->nativeCombat->valid(group)||!mission->nativeCombat->get(group).automatic||!sim.acquisition[group].target.valid())return false;TankExplicitAttack::Target facts;ContactVector point;return mission->nativeCombat->targets.observe(mission->nativeCombat->get(group).current,facts,point)&&facts.live&&facts.allowed;}
int trafficMode=-1,trafficPrepareAttempts=0,trafficPlacementRetries=0,trafficVisible=0,trafficDeparted=0,trafficAttacks=0;bool trafficReady=false,trafficCatalogReady=false;std::function<void(int)> trafficOriginalController;
#ifdef TANKTICS_MENU_PROFILE
std::array<double,6> profileWork{};struct ProfileScope{double& total;Uint64 start=SDL_GetTicksNS();explicit ProfileScope(double& t):total(t){}~ProfileScope(){total+=(SDL_GetTicksNS()-start)/1e6;}};
#endif
uint32_t trafficRandom(){return roll();}
std::array<int,8> trafficModeBag{};int trafficModeCursor=8,lastTrafficMode=-1;
std::array<int,2> trafficLastType{{-1,-1}};
int nextTrafficMode(){
 if(trafficModeCursor==8){for(int i=0;i<8;i++)trafficModeBag[i]=i;for(int i=7;i>0;i--)std::swap(trafficModeBag[i],trafficModeBag[trafficRandom()%(i+1)]);if(trafficModeBag[0]==lastTrafficMode)std::swap(trafficModeBag[0],trafficModeBag[1]);trafficModeCursor=0;}
 return lastTrafficMode=trafficModeBag[trafficModeCursor++];
}
TrafficBounds trafficBounds(int group)const{
 TrafficBounds out;const auto& sim=*simulation;const auto& c=level->components;
 if(group<0||group>=int(c.stacks.size()))return out;
 for(int body:c.stacks[group]){if(!c.pieces[body].active)continue;const auto* pose=sim.nativeTankMemberContactPose(body);if(!pose||!pose->pose.known)continue;const int mesh=c.meshBindings.at(body);if(mesh<0||mesh>=int(level->meshes.parts.size()))continue;
  for(const auto& v:level->meshes.parts[mesh].vertices){const double p[]{v.x,v.y,v.z};double w[3]{};for(int row=0;row<3;row++){w[row]=pose->pose.world[row*4+3]/65536.;for(int column=0;column<3;column++)w[row]+=pose->pose.world[row*4+column]*p[column]/65536.;}const auto q=project(w[0],w[1],w[2]);out.left=std::min(out.left,q.x);out.right=std::max(out.right,q.x);out.top=std::min(out.top,q.y);out.bottom=std::max(out.bottom,q.y);}
 }
 return out;
}
bool trafficOutside(const TrafficBounds& b,double margin=32)const{return b.valid()&&(b.right<camera.x-margin||b.left>camera.x+width+margin||b.bottom<camera.y-margin||b.top>camera.y+480+margin);}
bool trafficExposed(const TrafficBounds& b)const{
 if(!b.valid()||b.right<camera.x||b.left>camera.x+width||b.bottom<camera.y||b.top>camera.y+480)return false;
 const double margin=std::max(0.,(width-640)/2.);return b.left<camera.x+margin||b.right>camera.x+width-margin||b.top<camera.y+12||b.bottom>camera.y+462;
}
bool trafficGround(Point image,ContactVector& out)const{
 const double origin=(level->def.dimension-1)*24+48;double x=0,z=0,height=0;
 for(int n=0;n<6;n++){const double sum=(image.y-234+height*(6*7.9289566e-05*65536))/12,difference=(image.x-origin)/24;x=(sum+difference)/2;z=(sum-difference)/2;if(x<2||z<2||x>=level->def.dimension-3||z>=level->def.dimension-3)return false;height=simulation->physics.world.height(x,z)/65536.;}
 out={x,height,z};return true;
}
bool trafficKnownPathOpen(ContactVector a,ContactVector b)const{
 const int initial=simulation->physics.world.liquidRegion(a.x,a.z);bool leftInitial=false;const int count=std::max(1,int(std::ceil(std::hypot(b.x-a.x,b.z-a.z)*4)));
 for(int n=0;n<=count;n++){const double t=n/double(count);const int pool=simulation->physics.world.liquidRegion(a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t);if(pool!=initial)leftInitial=true;if(trafficObservedPools.count(pool)&&!(initial>=0&&!leftInitial&&pool==initial))return false;}return true;
}
bool trafficRouteFor(int group,TrafficRoute& out,int preferred=-1,const TrafficUnit* leader=nullptr,int follower=0){
 // Optional spectator placement must not monopolize an active menu frame.
 const Uint64 placementDeadline=SDL_GetTicksNS()+2000000;
#ifdef TANKTICS_MENU_PROFILE
 ProfileScope profile(profileWork[1]);
#endif
 auto& drive=simulation->drive;const bool oldActor=drive.orders.at(group).actor;drive.orders[group].actor=true;
 struct ActorScope {bool& value;bool old;~ActorScope(){value=old;}} actorScope{drive.orders[group].actor,oldActor};
 auto scene=drive.planningScene(group,true);const auto* oldPlanning=drive.planning;drive.planning=&scene;
 struct PlanningScope {const TankDrive::PlanningScene*& value;const TankDrive::PlanningScene* old;~PlanningScope(){value=old;}} scope{drive.planning,oldPlanning};
 const double future=std::min(12.,distance/speed*.2),fraction=distance>0?std::clamp((elapsed+future)*speed/distance,0.,1.):0;
 const Point ahead{from.x+(to.x-from.x)*fraction,from.y+(to.y-from.y)*fraction};
 const int preferredSide=preferred>=0?preferred:std::abs(to.x-from.x)>distance*.25?(to.x>from.x?1:0):int(trafficRandom()&1);
 for(int attempt=0;attempt<16;++attempt){
  if(attempt&&SDL_GetTicksNS()>=placementDeadline)break;
  const int side=attempt<12?preferredSide:int(trafficRandom()&1);const double y=90+unit()*300;
  const double depth=160+unit()*240;const Point start{camera.x+(side?width+depth:-depth),camera.y+y};
  const Point via{ahead.x+(side?width-64:64),ahead.y+std::clamp(y+(unit()-.5)*100,80.,400.)};
  const double dx=via.x-start.x,dy=via.y-start.y;double ray=1e30;
  if(dx>1e-6)ray=std::min(ray,(ahead.x+width+184-via.x)/dx);if(dx< -1e-6)ray=std::min(ray,(ahead.x-184-via.x)/dx);
  if(dy>1e-6)ray=std::min(ray,(ahead.y+664-via.y)/dy);if(dy< -1e-6)ray=std::min(ray,(ahead.y-184-via.y)/dy);
  if(!std::isfinite(ray)||ray<=0||ray>100)continue;const Point exit{via.x+dx*ray,via.y+dy*ray};
  TrafficRoute candidate;candidate.side=side;
  if(leader){
   const double dx=leader->route.exit.x-leader->route.start.x,dz=leader->route.exit.z-leader->route.start.z,length=std::hypot(dx,dz);if(length<1)return false;
   const double ux=dx/length,uz=dz/length,lane=attempt<12?((follower&1)?1.:-1.)*(1+follower/2)*1.6+((attempt%3)-1)*.3:0.;
   const ContactVector shift{-uz*lane,0,ux*lane};candidate.start=leader->route.start+shift-ContactVector{ux*(attempt%3)*1.5,0,uz*(attempt%3)*1.5};candidate.via=leader->route.via+shift;candidate.exit=leader->route.exit+shift;
   const auto valid=[&](const ContactVector& p){return p.x>=2&&p.z>=2&&p.x<level->def.dimension-3&&p.z<level->def.dimension-3;};if(!valid(candidate.start)||!valid(candidate.via)||!valid(candidate.exit))continue;
   candidate.start.y=simulation->physics.world.height(candidate.start.x,candidate.start.z)/65536.;candidate.side=leader->route.side;
  }else if(!trafficGround(start,candidate.start)||!trafficGround(via,candidate.via)||!trafficGround(exit,candidate.exit))continue;
  candidate.via.x=std::floor(candidate.via.x);candidate.via.z=std::floor(candidate.via.z);candidate.exit.x=std::floor(candidate.exit.x);candidate.exit.z=std::floor(candidate.exit.z);
  bool occupied=false;for(const auto& other:traffic)if(!other.departed){const auto& members=level->components.stacks[other.group];if(!members.empty()){const auto at=simulation->physics.position(members.front());occupied|=std::hypot(at.x-candidate.start.x,at.z-candidate.start.z)<3.;}}if(occupied)continue;
  // Reject known-invalid entry/learned-pool candidates before expensive native footprint checks.
  // An arrival starts on land, but may drive into a previously unseen pool.
  // Later events learn from actual earlier encounters, including acid.
  if(simulation->physics.world.liquidRegion(candidate.start.x,candidate.start.z)>=0)continue;
  if(!trafficKnownPathOpen(candidate.start,candidate.via)||!trafficKnownPathOpen(candidate.via,candidate.exit))continue;
  if(!drive.freeAt(group,candidate.start.x,candidate.start.z)||!drive.freeAt(group,candidate.via.x,candidate.via.z)||!drive.freeAt(group,candidate.exit.x,candidate.exit.z))continue;
  // Second-map scenery may require the normal route planner to bend around props.
  // Keep real terrain/end-point admission; do not demand a perfectly straight aisle.
  if(level->def.index%6==1){if(!drive.landSegment(group,candidate.start.x,candidate.start.z,candidate.via.x,candidate.via.z,true)||!drive.landSegment(group,candidate.via.x,candidate.via.z,candidate.exit.x,candidate.exit.z,true))continue;}
  else if(!drive.segment(group,candidate.start.x,candidate.start.z,candidate.via.x,candidate.via.z,true)||!drive.segment(group,candidate.via.x,candidate.via.z,candidate.exit.x,candidate.exit.z,true))continue;
  const int root=level->components.stacks[group].front();auto at=candidate.start;at.y-=level->components.pieces[root].minY/65536.;const auto before=simulation->physics.position(root);const auto a=project(before.x,before.y,before.z),b=project(at.x,at.y,at.z);auto bounds=trafficBounds(group);bounds.left+=b.x-a.x;bounds.right+=b.x-a.x;bounds.top+=b.y-a.y;bounds.bottom+=b.y-a.y;if(!trafficOutside(bounds))continue;
  if(level->def.index%6==1){auto end=candidate.exit;end.y=simulation->physics.world.height(end.x,end.z)/65536.-level->components.pieces[root].minY/65536.;const auto p=project(end.x,end.y,end.z);auto exiting=trafficBounds(group);exiting.left+=p.x-a.x;exiting.right+=p.x-a.x;exiting.top+=p.y-a.y;exiting.bottom+=p.y-a.y;const bool pastAhead=exiting.right<ahead.x-96||exiting.left>ahead.x+width+96||exiting.bottom<ahead.y-96||exiting.top>ahead.y+480+96;if(!trafficOutside(exiting,96)||!pastAhead)continue;}
  out=candidate;return true;
 }
 return false;
}
void prepareTrafficWeapons(){if(!trafficWeapons.empty())return;const auto def=levelDefinition("L:"+std::to_string(era*6));const auto data=decodeLevelData(levelBytes(def.name,"-level.bin"),def);for(const auto& e:data.entities)if((e.role==1||e.role==3)&&e.kind==2)trafficWeapons.insert(e.subtype);}
void trafficCatalog(){
 if(trafficCatalogReady)return;auto& sim=*simulation;
 prepareTrafficWeapons();
 if(!sim.templateCatalog)sim.templateCatalog=std::make_unique<TankTemplateCatalog>(decodeTankTemplates(levelBytes(level->def.name,"-tank-templates.bin"),levelBytes(level->def.name,"-tank-template-components.bin"),level->def.index,level->def.dimension));
 // Keep each side in its original player era: friendly map-era versus the
 // next-era enemy. Recombine only prepared parts, never cross-era stacks.
 auto& catalog=*sim.templateCatalog;std::array<std::array<std::vector<uint8_t>,3>,2> choices;
 for(int owner=0;owner<2;owner++)for(const auto& part:catalog.components)if(part.kind<3&&part.era==trafficTeamEra(owner)&&(part.kind!=2||trafficWeapons.count(part.variant)))choices[owner][part.kind].push_back(uint8_t(part.variant));
 for(int attempt=0;attempt<4096&&catalog.templates.size()<64;attempt++){
  const int owner=attempt%2,band=(attempt/2)%10;const auto& parts=choices[owner];if(parts[0].empty()||parts[1].empty()||parts[2].empty())continue;
  const int motors=band<5?1:band<8?1+int(trafficRandom()%2):3,guns=band<5?1:band<8?1+int(trafficRandom()%3):4+int(trafficRandom()%2);const uint8_t track=parts[0][trafficRandom()%parts[0].size()],motor=parts[1][trafficRandom()%parts[1].size()];int capacity=motors*sim.drive.data.engines.at(motor);if(motors+guns+2>10||capacity<=0)continue;
  TankTemplateCatalog::Template build;build.offset=catalog.templates.empty()?0:catalog.templates.back().offset+1;build.parts.push_back({0,track});for(int i=0;i<motors;i++)build.parts.push_back({1,motor});
  int minimum=255;for(auto gun:parts[2])minimum=std::min(minimum,int(sim.drive.data.weapons.at(gun)));bool valid=true;for(int i=0;i<guns;i++){std::vector<uint8_t> allowed;for(auto gun:parts[2])if(sim.drive.data.weapons.at(gun)<=capacity-minimum*(guns-i-1))allowed.push_back(gun);if(allowed.empty()){valid=false;break;}const auto gun=allowed[trafficRandom()%allowed.size()];build.parts.push_back({2,gun});capacity-=sim.drive.data.weapons.at(gun);}if(!valid)continue;build.parts.push_back({3,0});
  if(std::any_of(catalog.templates.begin(),catalog.templates.end(),[&](const auto& old){return old.parts==build.parts;}))continue;catalog.templates.push_back(std::move(build));
 }
 for(int type=0;type<int(catalog.templates.size());type++){bool tracks=false,engine=false,weapon=false,radar=false,allowed=true;int power=0,load=0;for(auto part:catalog.templates[type].parts){tracks|=part[0]==0;engine|=part[0]==1;radar|=part[0]==3;if(part[0]==1)power+=sim.drive.data.engines.at(part[1]);if(part[0]==2){weapon=true;load+=sim.drive.data.weapons.at(part[1]);allowed&=trafficWeapons.count(part[1])!=0;}}if(!tracks||!engine||!weapon||!radar||!allowed||power<load)continue;bool included=false;for(int owner=0;owner<2;owner++)if(trafficCompatible(type,owner)){trafficOwnerTypes[owner].push_back(type);included=true;}if(included)trafficTypes.push_back(type);}
 std::stable_sort(trafficTypes.begin(),trafficTypes.end(),[&](int a,int b){return catalog.templates[a].parts.size()<catalog.templates[b].parts.size();});
 trafficCatalogReady=true;
 trafficOriginalController=sim.tankControllerStep;sim.tankControllerStep=[this](int group){
  // Exclude defeated wrappers and dying parts only in the menu spectator simulation.
  for(auto& entry:simulation->tankTargets.slots)if(entry.identity>=0&&!trafficTankAlive(simulation->actorOwners.wrapper(entry.identity)))entry.excluded=true;
  std::vector<int> dying;for(int body:simulation->componentTargets.slots)if(body>=0&&body<int(level->components.pieces.size())&&(level->components.pieces[body].health.value<0||!trafficTankAlive(simulation->actorOwners.wrapper(level->components.pieces[body].group))))dying.push_back(body);for(int body:dying)simulation->componentTargets.erase(body);
  if(releaseDefeatedTrafficTarget(group))return;
  if(trafficOriginalController)trafficOriginalController(group);
  retargetReachableMenuEnemy(group);releaseDefeatedTrafficTarget(group);
 };
 if(trafficTypes.empty())trafficReady=true;
}
void beginTrafficEvent(int mode){
 TrafficEvent event;event.mode=mode;event.count=mode==2||mode==3?3+int(trafficRandom()%3):mode<2?1+int(trafficRandom()%2):2;event.first=traffic.size();event.started=elapsed;
 trafficEvents.push_back(event);nextTrafficAt=elapsed+10+unit()*10;
 SDL_Log("Menu encounter era=%d event=%zu mode=%d at=%.2f next=%.2f",era,trafficEvents.size()-1,mode,elapsed,nextTrafficAt);
}
bool prepareTraffic(){
 ProductionScope production;trafficCatalog();if(trafficTypes.empty())return true;
 if(trafficEvents.empty())beginTrafficEvent(trafficMode<0?nextTrafficMode():trafficMode);
 auto& event=trafficEvents.back();if(event.ready)return true;if(event.created&&elapsed<event.nextSpawnAt){trafficReady=true;return true;}
 const int index=event.created,mode=event.mode;
 if(index>=event.count){event.ready=true;trafficReady=true;return true;}
 const int owner=mode==0||mode==2?0:mode==1||mode==3?1:mode==5?(index==0?0:1):mode==6?(index==0?1:0):index%2;
 auto types=trafficOwnerTypes.at(owner);if(types.empty())throw std::runtime_error("Menu team has no era-compatible formation");const bool convoy=mode==2||mode==3;
 const auto chassis=[&](int type){for(auto p:simulation->templateCatalog->templates[type].parts)if(p[0]==0)return int(p[1]);return -1;};
 if(convoy&&index){const int track=chassis(traffic[event.first].type);types.erase(std::remove_if(types.begin(),types.end(),[&](int type){return chassis(type)!=track;}),types.end());}
 const int sizeBand=event.retries>=3?0:int(trafficRandom()%10);auto sized=types;sized.erase(std::remove_if(sized.begin(),sized.end(),[&](int type){const auto count=simulation->templateCatalog->templates[type].parts.size();return sizeBand<5?count!=4:sizeBand<8?(count<5||count>7):count<8;}),sized.end());if(!sized.empty())types=std::move(sized);if(types.size()>1)types.erase(std::remove(types.begin(),types.end(),trafficLastType[owner]),types.end());const int type=types[trafficRandom()%types.size()];
 int group;{
#ifdef TANKTICS_MENU_PROFILE
 ProfileScope profile(profileWork[0]);
#endif
 group=simulation->constructTankTemplate(type,owner);}
 if(group<0)throw std::runtime_error("Menu native traffic constructor unavailable");
 TrafficRoute route;const int preferred=index?(mode==4?1-traffic[event.first].route.side:traffic[event.first].route.side):-1;
 if(!trafficRouteFor(group,route,preferred,convoy&&index?&traffic[event.first]:nullptr,index)){
  if(!retireTraffic(group))throw std::runtime_error("Menu unplaced actor teardown unavailable");++trafficPlacementRetries;
  if(++event.retries>=12){event.count=event.created;event.ready=true;trafficReady=true;SDL_Log("Menu encounter staging limited era=%d event=%zu tanks=%d",era,trafficEvents.size()-1,event.created);return true;}
  return false;
 }
 auto& sim=*simulation;const int root=level->components.stacks[group].front();route.start.y=sim.physics.world.height(route.start.x,route.start.z)/65536.-level->components.pieces[root].minY/65536.;
 sim.physics.translate(group,route.start-sim.physics.position(root));if(!sim.publishNativeTankTemplatePlacement(group))throw std::runtime_error("Menu native traffic placement unavailable");
 if(!trafficOutside(trafficBounds(group)))throw std::runtime_error("Menu native traffic birth would be visible");
 // Menu arrivals bypass reinforcement descent; retain the original enemy control-mode fallback.
 if(level->activationSetup.players.at(owner).control==2){sim.tanks[group].modes.flags|=0x80000000u;sim.syncTankCommandFlags(group);}
 if(!mission->nativeCombat||!mission->nativeCombat->requestActorMovePacket(group,route.exit.x,route.exit.z,0))throw std::runtime_error("Menu native traffic source move unavailable");
 TrafficUnit unit;unit.group=group;unit.type=type;unit.owner=owner;unit.actor=sim.actorOwners.wrapper(group);unit.route=route;unit.progressPoint=route.start;unit.lastProgress=elapsed;unit.event=int(trafficEvents.size()-1);unit.root=root;traffic.push_back(unit);trafficLastType[owner]=type;++event.created;++trafficPrepareAttempts;trafficReady=true;event.ready=event.created>=event.count;event.nextSpawnAt=elapsed+(convoy?2.5+this->unit()*1.5:1+this->unit());
 SDL_Log("Menu traffic era=%d event=%d mode=%d group=%d owner=%d template=%d members=%zu offscreen=1",era,unit.event,mode,group,owner,type,level->components.stacks[group].size());
 return true;
}
// Spectator passers leave through the original immediate teardown mode. The
// deferred battle death scan deliberately retains its live-count member tail.
// Reusing that mode to unload a still-intact large tank leaves stale parents.
bool retireTraffic(int group){
#ifdef TANKTICS_MENU_PROFILE
 ProfileScope profile(profileWork[2]);
#endif
 auto& sim=*simulation;auto& context=*sim.nativeResources;const auto actor=sim.actorOwners.wrapper(group);const auto removal=sourcePlayableRetirementServices(*mission->nativeCombat);const auto cleanup=sim.nativeSharedTransientCleanupServices(context);
 LevelSimulation::NativeTankRetirementServices voices;voices.voice=[&sim](auto owner,int command,int rank,bool preflight){if(sim.playableResponseLease.expired()||!sim.nativeBodyDamageServices.death.voice||!sim.actors.valid(owner))return false;if(!preflight)sim.nativeBodyDamageServices.death.voice(owner,command,rank);return true;};
 if(!sim.retireNativeTank(context,actor,cleanup,&removal,&voices,true,true,nullptr,false))return false;
 if(!sim.retireNativeTank(context,actor,cleanup,&removal,&voices,true,false,nullptr,false))throw std::runtime_error("Menu admitted immediate teardown changed");return true;
}

bool continueTrafficExit(TrafficUnit& unit,ContactVector point){
 auto& drive=simulation->drive;const int group=unit.group;const bool oldActor=drive.orders[group].actor;drive.orders[group].actor=true;
 struct ActorScope{bool& field;bool old;~ActorScope(){field=old;}} actorScope{drive.orders[group].actor,oldActor};
 auto scene=drive.planningScene(group,true);const auto* oldPlan=drive.planning;drive.planning=&scene;struct Scope{const TankDrive::PlanningScene*& field;const TankDrive::PlanningScene* old;~Scope(){field=old;}} scope{drive.planning,oldPlan};
 const auto bounds=trafficBounds(group);const auto base=project(point.x,point.y,point.z);double dx=unit.route.exit.x-unit.route.via.x,dz=unit.route.exit.z-unit.route.via.z;const double norm=std::hypot(dx,dz);if(norm<.01)return false;dx/=norm;dz/=norm;
 ContactVector fallback;double fallbackScore=1e30;
 for(int degrees:{0,30,-30,60,-60,90,-90,120,-120}){const double angle=degrees*std::acos(-1.)/180,ux=dx*std::cos(angle)-dz*std::sin(angle),uz=dx*std::sin(angle)+dz*std::cos(angle);
  for(int step=1;step<=20;step++){ContactVector next{std::floor(point.x+ux*step*2),0,std::floor(point.z+uz*step*2)};if(next.x<2||next.z<2||next.x>=level->def.dimension-3||next.z>=level->def.dimension-3)break;next.y=simulation->physics.world.height(next.x,next.z)/65536.-level->components.pieces[level->components.stacks[group].front()].minY/65536.;const auto p=project(next.x,next.y,next.z);auto projected=bounds;projected.left+=p.x-base.x;projected.right+=p.x-base.x;projected.top+=p.y-base.y;projected.bottom+=p.y-base.y;
   if(!trafficOutside(projected,96)||!drive.freeAt(group,next.x,next.z)||!trafficKnownPathOpen(point,next))continue;
   if(drive.segment(group,point.x,point.z,next.x,next.z,true)){if(!mission->nativeCombat->requestActorMovePacket(group,next.x,next.z,0))return false;unit.route.exit=next;return true;}
   const double score=step*2+std::abs(degrees)*.1;if(score<fallbackScore){fallbackScore=score;fallback=next;}
  }
 }
 if(std::isfinite(fallbackScore)&&fallbackScore<1e30){if(!mission->nativeCombat->requestActorMovePacket(group,fallback.x,fallback.z,0))return false;unit.route.exit=fallback;return true;}return false;
}
void trafficCasualties(){
 auto& sim=*simulation;
 for(const auto& unit:traffic){if(unit.departed||level->components.stacks[unit.group].empty())continue;const auto members=level->components.stacks[unit.group];
  for(int body:members){auto& part=level->components.pieces[body];auto found=trafficHealth.find(body);const bool hit=found!=trafficHealth.end()&&part.health.value<found->second&&part.health.value>0;trafficHealth[body]=part.health.value;if(!hit)continue;++trafficDamageHits;
   if(elapsed<nextKnockoutAt||!trafficExposed(trafficBounds(unit.group))||sim.physics.world.liquidRegion(part.x+part.offsetX,part.z+part.offsetZ)>=0)continue;
   const bool opponent=std::any_of(traffic.begin(),traffic.end(),[&](const auto& other){return !other.departed&&other.attacking&&other.owner!=unit.owner&&trafficExposed(trafficBounds(other.group));});if(!opponent||trafficRandom()%4)continue;
   const auto actor=sim.actorOwners.body(body);const auto* state=sim.nativeBodyContactPose(actor);if(!state||part.health.kind<0||part.health.kind>=7)continue;const auto& factors=part.health.factors?*part.health.factors:HealthFactors;int channel=0;for(int i=1;i<7;i++)if(factors[part.health.kind][i]>factors[part.health.kind][channel])channel=i;const int factor=factors[part.health.kind][channel]-part.health.armor;if(factor<=0)continue;
   DamagePacket packet{};packet[channel]=int16_t(std::clamp(std::ceil((part.health.value+1)*65536./factor)+1,1.,30000.));auto preview=part.health;auto copy=packet;applyHealthDamage(preview,state->flags,false,copy);if(preview.value>=0)continue;
   const auto services=sim.sidebarDamageServices(sim.nativeSharedBodyDamageServices(*sim.nativeResources,sim.nativeBodyDamageServices));if(sim.damageNativeComponentPresented(actor,packet,services.component,services.death,true)!=LevelSimulation::PacketDamageHandled)continue;
   if(sim.damageNativeComponentPresented(actor,packet,services.component,services.death)!=LevelSimulation::PacketDamageHandled)throw std::runtime_error("Menu knockout lost native damage admission");++trafficKnockouts;nextKnockoutAt=elapsed+4;trafficHealth[body]=part.health.value;
  }
 }
}
std::unordered_map<int,size_t> originalPatrolWaypoint;std::unordered_map<int,double> originalPatrolRetry;
void stepOriginalMenuPatrols(){
 auto& sim=*simulation;if(!mission||!mission->nativeCombat||sim.paused)return;auto& native=*mission->nativeCombat;
 // The menu suppresses campaign objectives, so repeat only retained authored patrol waypoints.
 for(const auto& tank:sim.activation.assemblies){const int group=tank.group;if(tank.source<0||tank.owner==sim.playerCarrier.owner||!native.valid(group)||!trafficTankAlive(sim.actorOwners.wrapper(group))||!sim.drive.actorStats(group).active||sim.tanks[group].deployment.active())continue;auto& state=native.get(group);const auto& points=state.patrol.points;if(points.size()<2||state.path||(sim.tanks[group].modes.flags&0x00c30600u)||elapsed<originalPatrolRetry[group])continue;if((state.current.fixed||state.current.actor.slot>=0)&&trafficTargetAlive(state.current))continue;if(native.commands.last([&](const auto& command){return NativePhysicalLinks::same(command.actor,state.actor);}))continue;
  const auto point=sim.physics.position(level->components.stacks[group].front());const auto found=originalPatrolWaypoint.find(group);size_t index=0;if(found==originalPatrolWaypoint.end()){double nearest=1e30;for(size_t i=0;i<points.size();i++){const double distance=std::hypot(point.x-points[i][0],point.z-points[i][1]);if(distance<nearest){nearest=distance;index=i;}}}else index=found->second;const bool retry=found!=originalPatrolWaypoint.end()&&sim.drive.orders[group].result==DrivePathResult::Failed;bool chosen=false;for(size_t i=0;i<points.size();i++){const size_t candidate=(index+(retry?i:i+1))%points.size();if(std::hypot(point.x-points[candidate][0],point.z-points[candidate][1])<.5)continue;index=candidate;chosen=true;break;}if(!chosen)continue;
  if(!native.requestActorMovePacket(group,points[index][0],points[index][1],0))throw std::runtime_error("Menu original patrol next-leg packet unavailable");originalPatrolWaypoint[group]=index;originalPatrolRetry[group]=elapsed+(retry?2:.5);
 }
}
void stepTraffic(){
 auto& sim=*simulation;stepOriginalMenuPatrols();if(!trafficReady||!mission->nativeCombat)return;auto& native=*mission->nativeCombat;
 // Remember actual entry even if the tracks retired during the native visit.
 for(const auto& unit:traffic)if(!unit.departed&&unit.root>=0&&unit.root<int(level->components.pieces.size())){const auto& part=level->components.pieces[unit.root];const int pool=sim.physics.world.liquidRegion(part.x+part.offsetX,part.z+part.offsetZ);if(pool>=0)trafficObservedPools.insert(pool);}
 if(!trafficEvents.empty()&&trafficEvents.back().ready&&elapsed>=nextTrafficAt&&distance/speed-elapsed>8)beginTrafficEvent(nextTrafficMode());
 if(!trafficEvents.empty()&&!trafficEvents.back().ready)prepareTraffic();
 for(size_t i=0;i<traffic.size();i++){auto& unit=traffic[i];if(unit.departed)continue;auto& event=trafficEvents.at(unit.event);
  if(!sim.actors.valid(unit.actor)||unit.group>=int(level->components.stacks.size())||level->components.stacks[unit.group].empty()){unit.departed=true;continue;}
  const auto bounds=trafficBounds(unit.group);if(trafficExposed(bounds)){lastTrafficVisible=elapsed;if(!unit.seen){unit.seen=true;++trafficVisible;if(event.firstVisible<0)event.firstVisible=elapsed;}}
  const int root=level->components.stacks[unit.group].front();const auto point=sim.physics.position(root);
  if(unit.attacking&&(!trafficTankAlive(unit.target)||!sim.drive.actorStats(unit.group).weapons)){native.resetTarget(unit.group,native.get(unit.group));native.get(unit.group).automatic=false;unit.attacking=false;unit.target={};unit.nextAttackAt=elapsed+4;unit.nextExitSearch=elapsed;continueTrafficExit(unit,point);}
  if(unit.attacking)unit.travelledAfterAttack=std::hypot(point.x-unit.attackStart.x,point.z-unit.attackStart.z);
  if(unit.seen&&trafficOutside(bounds,64)){if(retireTraffic(unit.group)){unit.departed=true;++trafficDeparted;}else if(!unit.cleanupDeferred){unit.cleanupDeferred=true;SDL_Log("Menu offscreen teardown waiting era=%d event=%d group=%d",era,unit.event,unit.group);}continue;}
  if(std::hypot(point.x-unit.progressPoint.x,point.z-unit.progressPoint.z)>=.2){unit.progressPoint=point;unit.lastProgress=elapsed;}
  if(!trafficEngaged(unit)&&elapsed>=unit.nextExitSearch&&(std::hypot(point.x-unit.route.exit.x,point.z-unit.route.exit.z)<2||sim.drive.orders[unit.group].result==DrivePathResult::Failed||elapsed-unit.lastProgress>2)&&sim.actorReady(unit.group)&&sim.drive.actorStats(unit.group).active&&sim.physics.world.liquidRegion(point.x,point.z)<0){unit.nextExitSearch=elapsed+2;if(continueTrafficExit(unit,point))unit.lastProgress=elapsed;}
 }
 for(size_t e=0;e<trafficEvents.size();e++){auto& event=trafficEvents[e];if(event.mode<4)continue;
  bool shown[2]{};for(const auto& unit:traffic)if(unit.event==int(e)&&!unit.departed&&unit.owner>=0&&unit.owner<2&&trafficExposed(trafficBounds(unit.group)))shown[unit.owner]=true;
  if(shown[0]&&shown[1])event.armed=true;if(!event.armed)continue;
  for(size_t i=event.first;i<event.first+event.created;i++){auto& follower=traffic[i];if(follower.departed||trafficEngaged(follower)||!follower.seen||elapsed<follower.nextAttackAt)continue;
   if(event.mode==5&&follower.owner!=1)continue;if(event.mode==6&&follower.owner!=0)continue;if(event.mode==7&&i!=event.first+1)continue;
   for(auto& leader:traffic){if(leader.event!=int(e)||leader.owner==follower.owner||leader.departed||!leader.seen||!trafficTankAlive(leader.actor)||level->components.stacks[leader.group].empty())continue;
    const int target=level->components.stacks[leader.group].front();if(!native.request(follower.group,target,true))throw std::runtime_error("Menu native pursuit attack unavailable");follower.attacking=true;follower.target=leader.actor;follower.attackStart=sim.physics.position(level->components.stacks[follower.group].front());++trafficAttacks;break;
   }
  }
 }
 // Encounters can also happen between different arrivals. Native attack packets
 // own aiming, weapon clocks and damage; a scripted fleeing leader keeps moving.
 for(size_t i=0;i<traffic.size();i++){auto& unit=traffic[i];const auto& event=trafficEvents[unit.event];const bool runner=(event.mode==5||event.mode==6||event.mode==7)&&i==event.first;
  if(unit.departed||trafficEngaged(unit)||runner||elapsed<unit.nextAttackAt||!sim.actorReady(unit.group)||!sim.drive.actorStats(unit.group).weapons||!trafficExposed(trafficBounds(unit.group))||level->components.stacks[unit.group].empty())continue;
  const auto point=sim.physics.position(level->components.stacks[unit.group].front());
  for(auto& other:traffic){if(other.departed||other.owner==unit.owner||!trafficTankAlive(other.actor)||level->components.stacks[other.group].empty()||!trafficExposed(trafficBounds(other.group)))continue;const int target=level->components.stacks[other.group].front();const auto at=sim.physics.position(target);if(std::hypot(at.x-point.x,at.z-point.z)>12)continue;
   if(!native.request(unit.group,target,true))throw std::runtime_error("Menu incidental combat order unavailable");unit.attacking=true;unit.target=other.actor;unit.attackStart=point;trafficEvents[unit.event].armed=true;++trafficAttacks;break;
  }
 }
 trafficCasualties();
 for(const auto& unit:traffic)if(!unit.departed)releaseDefeatedTrafficTarget(unit.group);
}
