// Members of MenuLevelBackdrop::State. Authored menu-only encounters use the
// normal source tank constructor, actor movement/combat packets and cleanup.
struct TrafficBounds {double left=1e30,top=1e30,right=-1e30,bottom=-1e30;bool valid()const{return left<=right&&top<=bottom;}};
struct TrafficRoute {ContactVector start,via,exit;int side=0;};
struct TrafficUnit {int group=-1,type=-1,owner=-1,phase=0;WorldActorLedger::Handle actor;TrafficRoute route;bool seen=false,departed=false,attacking=false;ContactVector attackStart;double travelledAfterAttack=0;int event=0,root=-1;bool cleanupDeferred=false;};
struct TrafficEvent {int mode=0,count=0,created=0,retries=0;size_t first=0;double started=0,firstVisible=-1;bool ready=false,armed=false;};
std::vector<TrafficEvent> trafficEvents;std::set<int> trafficObservedPools;double nextTrafficAt=0,lastTrafficVisible=-1;
std::vector<TrafficUnit> traffic;std::vector<int> trafficTypes;std::set<int> trafficWeapons;
int trafficMode=-1,trafficPrepareAttempts=0,trafficPlacementRetries=0,trafficVisible=0,trafficDeparted=0,trafficAttacks=0;bool trafficReady=false,trafficCatalogReady=false;std::function<void(int)> trafficOriginalController;
uint32_t trafficRandom(){return roll();}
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
bool trafficRouteFor(int group,TrafficRoute& out,int preferred=-1){
 auto& drive=simulation->drive;const bool oldActor=drive.orders.at(group).actor;drive.orders[group].actor=true;
 struct ActorScope {bool& value;bool old;~ActorScope(){value=old;}} actorScope{drive.orders[group].actor,oldActor};
 auto scene=drive.planningScene(group,true);const auto* oldPlanning=drive.planning;drive.planning=&scene;
 struct PlanningScope {const TankDrive::PlanningScene*& value;const TankDrive::PlanningScene* old;~PlanningScope(){value=old;}} scope{drive.planning,oldPlanning};
 const double future=std::min(12.,distance/speed*.2),fraction=distance>0?std::clamp((elapsed+future)*speed/distance,0.,1.):0;
 const Point ahead{from.x+(to.x-from.x)*fraction,from.y+(to.y-from.y)*fraction};
 const int preferredSide=preferred>=0?preferred:std::abs(to.x-from.x)>distance*.25?(to.x>from.x?1:0):int(trafficRandom()&1);
 for(int attempt=0;attempt<192;attempt++){
  const int side=attempt<128?preferredSide:int(trafficRandom()&1);const double y=90+unit()*300;
  const double depth=160+unit()*240;const Point start{camera.x+(side?width+depth:-depth),camera.y+y};
  const Point via{ahead.x+(side?width-64:64),ahead.y+std::clamp(y+(unit()-.5)*100,80.,400.)};
  const Point exit{ahead.x+(side?width+184:-184),ahead.y+std::clamp(y+(unit()>.5?150:-150),16.,464.)};
  TrafficRoute candidate;candidate.side=side;
  if(!trafficGround(start,candidate.start)||!trafficGround(via,candidate.via)||!trafficGround(exit,candidate.exit))continue;
  candidate.via.x=std::floor(candidate.via.x);candidate.via.z=std::floor(candidate.via.z);candidate.exit.x=std::floor(candidate.exit.x);candidate.exit.z=std::floor(candidate.exit.z);
  bool occupied=false;for(const auto& other:traffic)if(!other.departed){const auto& members=level->components.stacks[other.group];if(!members.empty()){const auto at=simulation->physics.position(members.front());occupied|=std::hypot(at.x-candidate.start.x,at.z-candidate.start.z)<3.;}}if(occupied)continue;
  if(!drive.freeAt(group,candidate.start.x,candidate.start.z)||!drive.freeAt(group,candidate.via.x,candidate.via.z)||!drive.freeAt(group,candidate.exit.x,candidate.exit.z))continue;
    if(!drive.segment(group,candidate.start.x,candidate.start.z,candidate.via.x,candidate.via.z,true))continue;
  // An arrival starts on land, but may drive into a previously unseen pool.
  // Later events learn from actual earlier encounters, including acid.
  if(simulation->physics.world.liquidRegion(candidate.start.x,candidate.start.z)>=0)continue;
  bool dry=true;const double length=std::hypot(candidate.via.x-candidate.start.x,candidate.via.z-candidate.start.z);const int samples=std::max(1,int(std::ceil(length*4)));
  for(int sample=0;sample<=samples&&dry;sample++){const double t=sample/double(samples);dry=!trafficObservedPools.count(simulation->physics.world.liquidRegion(candidate.start.x+(candidate.via.x-candidate.start.x)*t,candidate.start.z+(candidate.via.z-candidate.start.z)*t));}if(!dry)continue;
  out=candidate;return true;
 }
 return false;
}
void trafficCatalog(){
 if(trafficCatalogReady)return;auto& sim=*simulation;
 for(const auto& e:level->data.entities)if((e.role==1||e.role==3)&&e.kind==2)trafficWeapons.insert(e.subtype);
 if(!sim.templateCatalog)sim.templateCatalog=std::make_unique<TankTemplateCatalog>(decodeTankTemplates(levelBytes(level->def.name,"-tank-templates.bin"),levelBytes(level->def.name,"-tank-template-components.bin"),level->def.index,level->def.dimension));
 for(int type=0;type<int(sim.templateCatalog->templates.size());type++){bool tracks=false,engine=false,weapon=false,allowed=true;for(auto part:sim.templateCatalog->templates[type].parts){tracks|=part[0]==0;engine|=part[0]==1;if(part[0]==2){weapon=true;allowed&=trafficWeapons.count(part[1])!=0;}}if(tracks&&engine&&weapon&&allowed)trafficTypes.push_back(type);}
 std::stable_sort(trafficTypes.begin(),trafficTypes.end(),[&](int a,int b){return sim.templateCatalog->templates[a].parts.size()<sim.templateCatalog->templates[b].parts.size();});

 trafficCatalogReady=true;
 trafficOriginalController=sim.tankControllerStep;sim.tankControllerStep=[this](int group){
  const auto unit=std::find_if(traffic.begin(),traffic.end(),[&](const auto& v){return v.group==group&&!v.departed;});
  if(unit==traffic.end()||trafficEvents.at(unit->event).armed){if(trafficOriginalController)trafficOriginalController(group);return;}
  auto& native=*mission->nativeCombat;if(simulation->paused||!native.valid(group))return;native.rejectOverload(group);if(!native.valid(group))return;
  if(!simulation->actorReady(group)||simulation->tanks[group].deployment.active()){if(trafficOriginalController)trafficOriginalController(group);return;}
  auto& state=native.get(group);native.stepScriptMove(group,state);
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
 if(trafficEvents.empty())beginTrafficEvent(trafficMode<0?int(trafficRandom()%8):trafficMode);
 auto& event=trafficEvents.back();if(event.ready)return true;
 const int index=event.created,mode=event.mode;
 if(index>=event.count){event.ready=true;trafficReady=true;return true;}
 const bool big=((index+mode)&1)!=0;const size_t band=std::max<size_t>(1,(trafficTypes.size()+1)/2);const int type=trafficTypes[(big?trafficTypes.size()-band:0)+trafficRandom()%band];
 const int owner=mode==0||mode==2?0:mode==1||mode==3?1:mode==5?(index==0?0:1):mode==6?(index==0?1:0):index%2;
 const int group=simulation->constructTankTemplate(type,owner);if(group<0)throw std::runtime_error("Menu native traffic constructor unavailable");
 TrafficRoute route;const int preferred=index?traffic[event.first].route.side:-1;
 if(!trafficRouteFor(group,route,preferred)){
  if(!retireTraffic(group))throw std::runtime_error("Menu unplaced actor teardown unavailable");++trafficPlacementRetries;
  if(++event.retries>=12){event.count=event.created;event.ready=true;trafficReady=true;SDL_Log("Menu encounter staging limited era=%d event=%zu tanks=%d",era,trafficEvents.size()-1,event.created);return true;}
  return false;
 }
 auto& sim=*simulation;const int root=level->components.stacks[group].front();route.start.y=sim.physics.world.height(route.start.x,route.start.z)/65536.-level->components.pieces[root].minY/65536.;
 sim.physics.translate(group,route.start-sim.physics.position(root));if(!sim.publishNativeTankTemplatePlacement(group))throw std::runtime_error("Menu native traffic placement unavailable");
 if(!trafficOutside(trafficBounds(group)))throw std::runtime_error("Menu native traffic birth would be visible");
 if(!mission->nativeCombat||!mission->nativeCombat->requestActorMovePacket(group,route.via.x,route.via.z,0))throw std::runtime_error("Menu native traffic source move unavailable");
 TrafficUnit unit;unit.group=group;unit.type=type;unit.owner=owner;unit.actor=sim.actorOwners.wrapper(group);unit.route=route;unit.event=int(trafficEvents.size()-1);unit.root=root;traffic.push_back(unit);++event.created;++trafficPrepareAttempts;
 SDL_Log("Menu traffic era=%d event=%d mode=%d group=%d owner=%d template=%d members=%zu offscreen=1",era,unit.event,mode,group,owner,type,level->components.stacks[group].size());
 return false;
}
// Spectator passers leave through the original immediate teardown mode. The
// deferred battle death scan deliberately retains its live-count member tail.
// Reusing that mode to unload a still-intact large tank leaves stale parents.
bool retireTraffic(int group){
 auto& sim=*simulation;auto& context=*sim.nativeResources;const auto actor=sim.actorOwners.wrapper(group);const auto removal=sourcePlayableRetirementServices(*mission->nativeCombat);const auto cleanup=sim.nativeSharedTransientCleanupServices(context);
 LevelSimulation::NativeTankRetirementServices voices;voices.voice=[&sim](auto owner,int command,int rank,bool preflight){if(sim.playableResponseLease.expired()||!sim.nativeBodyDamageServices.death.voice||!sim.actors.valid(owner))return false;if(!preflight)sim.nativeBodyDamageServices.death.voice(owner,command,rank);return true;};
 if(!sim.retireNativeTank(context,actor,cleanup,&removal,&voices,true,true,nullptr,false))return false;
 if(!sim.retireNativeTank(context,actor,cleanup,&removal,&voices,true,false,nullptr,false))throw std::runtime_error("Menu admitted immediate teardown changed");return true;
}

void stepTraffic(){
 auto& sim=*simulation;if(!trafficReady||!mission->nativeCombat)return;auto& native=*mission->nativeCombat;
 // Remember actual entry even if the tracks retired during the native visit.
 for(const auto& unit:traffic)if(!unit.departed&&unit.root>=0&&unit.root<int(level->components.pieces.size())){const auto& part=level->components.pieces[unit.root];const int pool=sim.physics.world.liquidRegion(part.x+part.offsetX,part.z+part.offsetZ);if(pool>=0)trafficObservedPools.insert(pool);}
 if(!trafficEvents.empty()&&trafficEvents.back().ready&&elapsed>=nextTrafficAt&&distance/speed-elapsed>8)beginTrafficEvent(int(trafficRandom()%8));
 if(!trafficEvents.empty()&&!trafficEvents.back().ready)prepareTraffic();
 for(size_t i=0;i<traffic.size();i++){auto& unit=traffic[i];if(unit.departed)continue;auto& event=trafficEvents.at(unit.event);
  if(!sim.actors.valid(unit.actor)||unit.group>=int(level->components.stacks.size())||level->components.stacks[unit.group].empty()){unit.departed=true;continue;}
  const auto bounds=trafficBounds(unit.group);if(trafficExposed(bounds)){lastTrafficVisible=elapsed;if(!unit.seen){unit.seen=true;++trafficVisible;if(event.firstVisible<0)event.firstVisible=elapsed;}}
  const int root=level->components.stacks[unit.group].front();const auto point=sim.physics.position(root);
  if(unit.attacking)unit.travelledAfterAttack=std::hypot(point.x-unit.attackStart.x,point.z-unit.attackStart.z);
  if(unit.seen&&trafficOutside(bounds,64)){if(retireTraffic(unit.group)){unit.departed=true;++trafficDeparted;}else if(!unit.cleanupDeferred){unit.cleanupDeferred=true;SDL_Log("Menu offscreen teardown waiting era=%d event=%d group=%d",era,unit.event,unit.group);}continue;}
  if(!unit.attacking&&(event.mode==5||event.mode==6||event.mode==7)&&i==event.first){const auto goal=unit.phase?unit.route.exit:unit.route.via;if(!native.requestActorMovePacket(unit.group,goal.x,goal.z,0))throw std::runtime_error("Menu runner source order unavailable");}
  if(!unit.attacking&&unit.phase==0&&(std::hypot(point.x-unit.route.via.x,point.z-unit.route.via.z)<1||sim.drive.orders[unit.group].result==DrivePathResult::Reached)){if(!native.requestActorMovePacket(unit.group,unit.route.exit.x,unit.route.exit.z,0))throw std::runtime_error("Menu traffic exit order unavailable");unit.phase=1;}
 }
 for(size_t e=0;e<trafficEvents.size();e++){auto& event=trafficEvents[e];if(event.mode<4)continue;
  bool shown[2]{};for(const auto& unit:traffic)if(unit.event==int(e)&&!unit.departed&&unit.owner>=0&&unit.owner<2&&trafficExposed(trafficBounds(unit.group)))shown[unit.owner]=true;
  if(shown[0]&&shown[1])event.armed=true;if(!event.armed)continue;
  for(size_t i=event.first;i<event.first+event.created;i++){auto& follower=traffic[i];if(follower.departed||follower.attacking||!follower.seen)continue;
   if(event.mode==5&&follower.owner!=1)continue;if(event.mode==6&&follower.owner!=0)continue;if(event.mode==7&&i!=event.first+1)continue;
   for(auto& leader:traffic){if(leader.event!=int(e)||leader.owner==follower.owner||leader.departed||!leader.seen||!sim.actors.valid(leader.actor)||level->components.stacks[leader.group].empty())continue;
    const int target=level->components.stacks[leader.group].front();if(!native.request(follower.group,target,true))throw std::runtime_error("Menu native pursuit attack unavailable");follower.attacking=true;follower.attackStart=sim.physics.position(level->components.stacks[follower.group].front());++trafficAttacks;break;
   }
  }
 }
}
