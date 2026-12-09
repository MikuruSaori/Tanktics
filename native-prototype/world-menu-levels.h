#pragma once
#include <future>
#include <chrono>
// The menu owns no input, save, result, achievement or mission-progress bridge.
// Simulation, patrols, audio and drawing use the same owners as normal gameplay.
struct MenuLevelBackdrop::State {
 struct ProductionScope {uint16_t previous=tankticsNativeProductionAttempts;~ProductionScope(){tankticsNativeProductionAttempts=previous;}};
 struct Point {double x=0,y=0;};
 std::unique_ptr<LoadedLevel> level;
 std::unique_ptr<LevelSimulation> simulation;
 WorldAudio audio;Camera camera,motionCamera;CarrierRenderMotion renderMotion;
 std::unique_ptr<SourceSceneAudio> scene;
 std::unique_ptr<TankAudio> responses;
 std::unique_ptr<SourceMissionSystems> mission;
 std::vector<int> rowLeft,rowRight,viewLeft,viewRight;
 std::vector<Point> interests;
 WorldThunderstorm weather;std::vector<uint8_t> indices,overscanIndices,emission,overscanEmission;std::vector<uint32_t> pixels;
 Point from,to;double distance=0,elapsed=0,simulationTime=0;
 WorldAudioData preparedAudio;int prepareStage=0;bool ready=false;
 uint32_t seed;int era,width=0;Uint64 clock=0;
 SDL_Texture* texture=nullptr;SDL_Renderer* renderer=nullptr;
 static constexpr double speed=18; // Native image pixels per second, independent of frame rate.
 uint32_t roll(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
 double unit(){return (roll()>>8)/16777216.;}
 #include "world-menu-traffic.h"
 explicit State(int selectedEra,uint32_t randomSeed,int levelOffset=0):State(selectedEra,randomSeed,std::make_unique<LoadedLevel>("L:"+std::to_string(selectedEra*6+levelOffset)),loadWorldAudio(),false){}
 State(int selectedEra,uint32_t randomSeed,std::unique_ptr<LoadedLevel> loaded,WorldAudioData cache,bool deferred):level(std::move(loaded)),preparedAudio(std::move(cache)),seed(randomSeed|1u),era(selectedEra){
  if(era<0||era>3||!level||(level->def.index<era*6||level->def.index>era*6+1))throw std::runtime_error("Invalid menu campaign era");
  if(!deferred)while(!prepareStep()){}
 }
 bool prepareStep(){
  if(ready)return true;
  ProductionScope production;
  const int phase=prepareStage++;
  if(phase==0){simulation=std::make_unique<LevelSimulation>(*level,true);simulation->hideCarrierPresentation=true;return false;}
  auto& sim=*simulation;
  if(phase==1){balanceMenuAudio(preparedAudio);audio.open(std::move(preparedAudio));audio.setVolume(0);camera.reset(level->world);scene=std::make_unique<SourceSceneAudio>(sim,camera,audio);scene->bindWorldSound();sim.initializePlayableLevelEffects();return false;}
  if(phase==2){
   responses=std::make_unique<TankAudio>(sim.drive,audio);
   responses->responseAudible=[this](int uid,int event){const int group=simulation->actorOwners.wrapperForActor(simulation->actors.handle(uid));return event!=5&&event!=6&&event!=7&&event!=8&&event!=10&&group>=0&&width>0&&trafficExposed(trafficBounds(group));};
   responses->deviceSources=[this](){return simulation->deviceAmbientSources();};
   responses->rank=[this](int group,int event){return simulation->tankResponseRank(group,event);};
   if(!sim.bindPlayableTankResponses(*responses,false))throw std::runtime_error("Menu campaign tank audio metadata unavailable");
   sim.drive.response=[this](int group,int event){responses->request(group,event);};
   mission=std::make_unique<SourceMissionSystems>(sim,sourcePlayableMissionProfile(level->def.index));
   mission->audio.point=[this](){return sourceMissionSoundPoint(*simulation,camera);};
   mission->skipCutscene();sim.physicalInput();
   if(!sim.initializePlayableBodyProjections(camera))throw std::runtime_error("Menu native projections unavailable");
   return false;
  }
  if(phase<19){const auto listener=scene->listener();if(!scene->sampleFactoryPoint(listener))throw std::runtime_error("Menu startup audio scan unavailable");sim.advanceRoutes(2048,0);sim.step();sim.render(nullptr,1,{},true);responses->step(listener.x,listener.z);return false;}
  clearMenuGameplayObjects();
  // Original mission patrol metadata is useful even with Smart Tanks disabled.
  for(const auto& tank:sim.activation.assemblies){
   if(tank.owner==sim.playerCarrier.owner||!mission->nativeCombat||!mission->nativeCombat->valid(tank.group))continue;
   const auto& stack=level->components.stacks[tank.group];if(stack.empty())continue;
   const auto p=sim.physics.position(stack.front());interests.push_back(project(p.x,p.y,p.z));
   if(mission->nativeCombat&&tank.group<int(mission->nativeCombat->states.size()))
    for(const auto& p:mission->nativeCombat->states[tank.group].patrol.points)
     interests.push_back(project(p[0],sim.physics.world.height(p[0],p[1])/65536.,p[1]));
  }
  // Scenes without eligible original patrols still receive recurring menu traffic.
  const auto& world=level->world;
  if(world.skyCoverage.size()!=world.indexed.size())throw std::runtime_error("Menu pan requires authoritative terrain coverage");
  rowLeft.assign(world.h,world.w);rowRight.assign(world.h,-1);
  for(int y=0;y<world.h;++y)for(int x=0;x<world.w;++x)if(world.skyCoverage[size_t(y)*world.w+x]){rowLeft[y]=std::min(rowLeft[y],x);rowRight[y]=x;}
  return ready=true;
 }
 static bool rankSign(int type){return (type>=82&&type<=87)||(type>=90&&type<=95)||(type>=104&&type<=109)||(type>=117&&type<=122);}
 void clearMenuGameplayObjects(){
  prepareTrafficWeapons();auto& sim=*simulation;auto& native=*sim.nativeResources;const auto cleanup=sim.nativeSharedTransientCleanupServices(native);
  // This is an authored spectator scene, not a running campaign objective.
  // Keep original patrol/combat owners but prevent removed receivers triggering an assault.
  sim.missionStep={};
  for(int ref=0;ref<int(mission->protectedRefs.size());ref++){const int source=mission->actors.sources[ref];if(source<0)continue;const auto& e=level->data.entities[source];const bool rankButton=e.role==11&&std::any_of(level->gridScenery.begin(),level->gridScenery.end(),[&](const auto& sign){return rankSign(sign.type)&&std::hypot(sign.x+.5-e.source[0]/65536.,sign.z+.5-e.source[2]/65536.)<=4;});if(e.role==1||e.role==12||e.role==5||e.role==6||rankButton){mission->protectedRefs[ref]=0;mission->fieldOwners.queueRelease(ref);}}
  mission->fieldOwners.flush();mission->fields.sync();sim.flushNativeProtectionReleases();
  // Original enemy patrols are retained; only stationary starting friendly tanks are omitted.
  for(const auto& tank:sim.activation.assemblies)if(tank.owner==sim.playerCarrier.owner&&sim.actors.valid(sim.actorOwners.wrapper(tank.group))&&!retireTraffic(tank.group))throw std::runtime_error("Menu starting tank removal unavailable");
  // Keep the approved first-level arsenal even on second-level scenery.
  if(level->def.index%6==1)for(const auto& tank:sim.activation.assemblies)if(tank.owner!=sim.playerCarrier.owner&&sim.actors.valid(sim.actorOwners.wrapper(tank.group))){bool allowed=true;for(int body:level->components.stacks[tank.group]){const auto& part=level->components.pieces[body];if(part.kind==2&&!trafficWeapons.count(part.variant))allowed=false;}if(!allowed&&!retireTraffic(tank.group))throw std::runtime_error("Menu later-weapon patrol removal unavailable");}
  for(int source=0;source<int(level->data.entities.size());source++){
   const auto& e=level->data.entities[source];if(e.role!=1&&e.role!=12)continue;
   const int body=level->entityToPiece[source];const auto actor=body>=0?sim.actorOwners.body(body):sim.actorOwners.originalPowerupActor(e.offset);
   if(!sim.actors.valid(actor))continue;
   if(!sim.retireNativeBody(native,actor,cleanup,nullptr,nullptr,true,false)||!sim.retireNativeBody(native,actor,cleanup,nullptr,nullptr,false,false))throw std::runtime_error("Menu loose item removal unavailable");
  }
  for(auto& receiver:sim.receivers)receiver.retiring=true;sim.flushReceiverRemovals();
  for(int i=0;i<int(sim.factories.size());i++)if(!sim.queueFactoryRemoval(i))throw std::runtime_error("Menu factory removal unavailable");sim.flushFactoryRemovals();
  for(const auto& transmitter:sim.transmitters){const auto actor=sim.actorOwners.staticActor(transmitter.source,0);if(sim.actors.valid(actor)&&(!sim.retireNativeUnheldTransmitter(native,actor,cleanup,true,false)||!sim.retireNativeUnheldTransmitter(native,actor,cleanup,false,false)))throw std::runtime_error("Menu stray dish removal unavailable");}
  for(auto& sw:sim.switches){const auto& e=level->data.entities[sw.source];const double x=e.source[0]/65536.,z=e.source[2]/65536.;const bool besideRank=std::any_of(level->gridScenery.begin(),level->gridScenery.end(),[&](const auto& sign){return rankSign(sign.type)&&std::hypot(sign.x+.5-x,sign.z+.5-z)<=4;});if(!besideRank)continue;sim.actorOwners.retireStatic(sw.source,{0});level->retireStaticGroup(sw.source);for(size_t i=0;i<sim.physics.world.sourceObstacles.size();i++){const auto& binding=sim.physics.world.sourceObstacles[i];if(binding[0]==1&&binding[1]==sw.source)sim.physics.obstacleAlive[i]=false;}}
  for(auto& sign:level->gridScenery)if(rankSign(sign.type))sign.flags|=2u;
  sim.flushSceneryRemovals();sim.render(nullptr,1,{},true);
 }
 ~State(){if(texture)SDL_DestroyTexture(texture);mission.reset();responses.reset();scene.reset();simulation.reset();audio.close();}
 Point project(double x,double y,double z)const{return {(x-z)*24+(simulation->physics.world.dimension-1)*24+48,(x+z)*12+234-y*(6*7.9289566e-05*65536)};}
 bool inside(Point p)const{const int y=int(std::floor(p.y));return y>=0&&y<int(viewLeft.size())&&p.x>=viewLeft[y]&&p.x<=viewRight[y];}
 Point boundary(Point anchor,Point direction)const{
  Point last=anchor;
  for(int step=1;step<8192;++step){Point next{anchor.x+direction.x*step*4,anchor.y+direction.y*step*4};if(!inside(next)){double low=(step-1)*4.,high=step*4.;for(int n=0;n<12;++n){const double mid=(low+high)/2;Point p{anchor.x+direction.x*mid,anchor.y+direction.y*mid};if(inside(p))low=mid;else high=mid;}return {anchor.x+direction.x*low,anchor.y+direction.y*low};}last=next;}return last;
 }
 void layout(int canvas){
  width=canvas;const auto& world=level->world;
  // Erode the real terrain silhouette by the complete viewport plus a safety
  // inset. No black/color key: shaded terrain remains valid terrain.
  viewLeft.assign(world.h,world.w);viewRight.assign(world.h,-1);
  std::vector<int> rows;
  for(int y=8;y+488<world.h;++y){int left=0,right=world.w-width;for(int row=y-8;row<y+488;++row){left=std::max(left,rowLeft[row]+8);right=std::min(right,rowRight[row]-width-8);}viewLeft[y]=left;viewRight[y]=right;if(left<=right)rows.push_back(y);}
  if(rows.empty())throw std::runtime_error("Menu viewport cannot fit inside campaign terrain");
  double best=-1;Point selectedFrom,selectedTo;
  for(int attempt=0;attempt<80;++attempt){
   const int y=rows[roll()%rows.size()];Point anchor{viewLeft[y]+unit()*(viewRight[y]-viewLeft[y]),double(y)};
   const double angle=unit()*2*std::acos(-1.);Point direction{std::cos(angle),std::sin(angle)};
   const Point a=boundary(anchor,{-direction.x,-direction.y}),b=boundary(anchor,direction);
   const double length=std::hypot(b.x-a.x,b.y-a.y);if(length<640)continue;
   int visible=0;for(const auto& interest:interests){bool seen=false;for(int sample=0;sample<=48&&!seen;++sample){const double t=sample/48.;const double sx=interest.x-a.x-(b.x-a.x)*t,sy=interest.y-a.y-(b.y-a.y)*t;const double margin=(width-640)/2.;seen=sx>=0&&sx<width&&sy>=8&&sy<472&&(sx<margin+20||sx>width-margin-20);}visible+=seen;}
   if(!visible&&!interests.empty())continue;
   const double score=(visible*600+length)*(.65+unit()*.7);
   if(score>best){best=score;selectedFrom=a;selectedTo=b;}
  }
  if(best<0)throw std::runtime_error("No terrain-covered edge-to-edge menu pan available");
  from=selectedFrom;to=selectedTo;distance=std::hypot(to.x-from.x,to.y-from.y);elapsed=simulationTime=0;clock=0;
  if(trafficCatalogReady)nextTrafficAt=10+unit()*10; // A resized viewport starts a fresh pan clock too.
  camera.left=camera.top=0;camera.right=width;camera.bottom=480;position();
  indices.resize(size_t(width)*480);pixels.resize(indices.size());
  if(texture){SDL_DestroyTexture(texture);texture=nullptr;}
  SDL_Log("Menu campaign era=%d level=%d pan=%.1f,%.1f -> %.1f,%.1f seconds=%.1f interests=%zu",era,level->def.index,from.x,from.y,to.x,to.y,distance/speed,interests.size());
 }
 void position(){const double t=distance>0?std::clamp(elapsed*speed/distance,0.,1.):0;camera.x=from.x+(to.x-from.x)*t;camera.y=from.y+(to.y-from.y)*t;}
 bool finished()const{return distance>0&&elapsed*speed>=distance;}
 static int quietVolume(int value){return std::clamp(value,0,100)/10;}
 static void balanceMenuAudio(WorldAudioData& cache){
  // Private spectator PCM only: lift quiet clips at most25percent, reduce loud
  // clips at most25percent, and cap sample peaks. Original game/music assets stay intact.
  for(auto& clip:cache.clips){double squares=0;int peak=0;for(size_t p=0;p+1<clip.pcm.size();p+=2){const int sample=int16_t(uint16_t(clip.pcm[p])|uint16_t(clip.pcm[p+1])<<8);squares+=double(sample)*sample;peak=std::max(peak,std::abs(sample));}if(!peak)continue;const double rms=std::sqrt(squares/(clip.pcm.size()/2));const double gain=std::min(std::clamp(6000./std::max(1.,rms),.75,1.25),24576./peak);for(size_t p=0;p+1<clip.pcm.size();p+=2){const int sample=int16_t(uint16_t(clip.pcm[p])|uint16_t(clip.pcm[p+1])<<8);const int16_t value=int16_t(std::lround(sample*gain));clip.pcm[p]=uint8_t(value);clip.pcm[p+1]=uint8_t(uint16_t(value)>>8);}}
 }
 CarrierRenderMotion::Pose captureMotion()const{auto pose=CarrierRenderMotion::capture(motionCamera,simulation->carrier,&simulation->physics);simulation->captureNativeFinaleRenderMotion(pose);return pose;}
 void advance(double dt,int effectsVolume){
  ProductionScope production;
  dt=std::clamp(dt,0.,.1);audio.setVolume(quietVolume(effectsVolume));elapsed+=dt;position();simulationTime+=dt;
  while(simulationTime>=.049){const auto listener=scene->listener();if(!scene->sampleFactoryPoint(listener))throw std::runtime_error("Menu native factory audio unavailable");const auto before=captureMotion();{
#ifdef TANKTICS_MENU_PROFILE
 ProfileScope profile(profileWork[3]);
#endif
 simulation->advanceRoutes(2048,0);simulation->step();}stepTraffic();renderMotion.tick(before,captureMotion());responses->step(listener.x,listener.z);simulationTime-=.049;}
  {
#ifdef TANKTICS_MENU_PROFILE
 ProfileScope profile(profileWork[5]);
#endif
 simulation->render(nullptr,1,{},true);}audio.pumpLoops();responses->pump();
 }
 void paint(){
#ifdef TANKTICS_MENU_PROFILE
  ProfileScope profile(profileWork[4]);
#endif
  // Normal gameplay clips inside its decorative frame. Render beyond the menu
  // screen, then crop that frame away: partially visible models reach x/y=0.
  const int edge=simulation->nativeResources->graphicView->byte(0x41);
  if(edge<=0||edge>32)throw std::runtime_error("Menu native frame inset unavailable");
  const int renderWidth=width+edge*2,renderHeight=480+edge*2;
  Camera overscan=camera;overscan.x-=edge;overscan.y-=edge;overscan.right=renderWidth;overscan.bottom=renderHeight;
  GameplayWorldRasterScope raster(renderWidth,renderHeight);WorldSky::View sky{0,0,renderWidth,renderHeight,renderWidth,renderHeight,0,0};sky.storm=weather.active;sky.stormBlend=weather.intensity;
  overscanIndices.resize(size_t(renderWidth)*renderHeight);overscanEmission.clear();if(weather.active)overscanEmission.resize(overscanIndices.size());
  if(!indexedWorldFrame(level->world,overscan,overscanIndices,renderWidth,renderHeight,renderWidth,&sky,false))throw std::runtime_error("Menu campaign terrain unavailable");
  simulation->drawWater(int(overscan.x),int(overscan.y),nullptr,0,overscanIndices.data(),renderWidth,false,nullptr,weather.active?&overscanEmission:nullptr);
  weatherImpactsIndexed(level->world,weather,overscan,{0,0,renderWidth,renderHeight},overscanIndices,renderWidth);
  simulation->drawWeatherTankDrips(weather,motionCamera,overscan,{0,0,renderWidth,renderHeight},overscanIndices,renderWidth,&renderMotion,simulationTime/.049);
  LevelSimulation::NativeGraphicFrameFailure failure;
  if(!simulation->renderNativeWorldObjectPixels(motionCamera,overscan,renderWidth,renderHeight,false,sky,false,overscanIndices,&renderMotion,simulationTime/.049,&failure,nullptr,weather.active?&overscanEmission:nullptr))throw std::runtime_error(std::string("Menu native frame: ")+(failure.stage?failure.stage:"unknown"));
  for(int y=0;y<480;++y)std::copy_n(overscanIndices.data()+size_t(y+edge)*renderWidth+edge,width,indices.data()+size_t(y)*width);
  emission.clear();if(weather.active){emission.resize(size_t(width)*480);for(int y=0;y<480;y++)std::copy_n(overscanEmission.data()+size_t(y+edge)*renderWidth+edge,width,emission.data()+size_t(y)*width);}
  expandWorldIndices(level->world,indices,width,480,width,pixels.data(),width*4);
 }
 void draw(SDL_Renderer* target,int canvas,int effectsVolume,bool thunderstorms=false){
  if(width!=canvas)layout(canvas);
  if(renderer!=target){if(texture)SDL_DestroyTexture(texture);texture=nullptr;renderer=target;}
  const Uint64 now=SDL_GetTicks();const double dt=clock?(now-clock)/1000.:0;clock=now;
  advance(dt,effectsVolume);weather.update(thunderstorms,dt,effectsVolume/10,uint32_t(era+91),!(SDL_GetWindowFlags(SDL_GetRenderWindow(target))&SDL_WINDOW_INPUT_FOCUS),false);paint();weather.draw(pixels.data(),width*4,{0,0,width,480},camera.x,camera.y,1,weather.active?&emission:nullptr,width,{0,0,width,480},&level->world.palette);
  if(!texture){texture=SDL_CreateTexture(target,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,width,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);}
  if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),width*4))throw std::runtime_error(SDL_GetError());
  int w,h;SDL_RendererLogicalPresentation mode;SDL_GetRenderLogicalPresentation(target,&w,&h,&mode);
  SDL_SetRenderLogicalPresentation(target,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);
  const bool drawn=SDL_RenderTexture(target,texture,nullptr,nullptr);
  SDL_SetRenderLogicalPresentation(target,w,h,mode);if(!drawn)throw std::runtime_error(SDL_GetError());
 }
};
// Only detached asset decoding runs off-thread. Native startup, SDL/audio and
// every simulation/render operation stay serialized on the frontend thread.
struct MenuLevelBackdrop::Preload {
 struct Assets {std::unique_ptr<LoadedLevel> level;WorldAudioData audio;};
 int era;uint32_t seed;std::future<Assets> assets;
 static int levelOffset(uint32_t s){return int(WorldThunderstorm::hash(s^0x8174e2b9u)&1u);}
 Preload(int e,uint32_t s):era(e),seed(s),assets(std::async(std::launch::async,[e,s](){return Assets{std::make_unique<LoadedLevel>("L:"+std::to_string(e*6+levelOffset(s))),loadWorldAudio()};})){}
};
MenuLevelBackdrop::MenuLevelBackdrop():seed(uint32_t(SDL_GetPerformanceCounter())|1u){}
MenuLevelBackdrop::~MenuLevelBackdrop()=default;
int MenuLevelBackdrop::takeEra(){
 const auto random=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};
 if(sequenceNext<0){const int pick=int(random()%20);sequenceNext=pick<10?0:pick<15?1:pick<18?2:3;}
 const int era=sequenceNext;sequenceNext=(era+1)%4;return era;
}
void MenuLevelBackdrop::suspend(){preload.reset();prepared.reset();state.reset();nextEra=sequenceNext=-1;}
void MenuLevelBackdrop::prepare(SDL_Renderer* renderer){
 if(unavailable)return;int w=0,h=0;if(!SDL_GetRenderOutputSize(renderer,&w,&h)||h<=0)return;
 try{
  const int canvas=std::clamp(int(std::lround(w*480./h)),640,1600);
  if(!preload&&!prepared&&(!state||state->elapsed>=1)){if(nextEra<0)nextEra=takeEra();seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;preload=std::make_unique<Preload>(state?takeEra():nextEra,seed);}
  if(preload&&preload->assets.wait_for(std::chrono::seconds(0))==std::future_status::ready){auto assets=preload->assets.get();prepared=std::make_unique<State>(preload->era,preload->seed,std::move(assets.level),std::move(assets.audio),true);preload.reset();}
  if(prepared){if(!prepared->ready)prepared->prepareStep();else if(prepared->width!=canvas){prepared->layout(canvas);prepared->paint();}else if(!prepared->trafficReady){if(prepared->prepareTraffic())SDL_Log("Menu next campaign ready era=%d level=%d traffic=%zu",prepared->era,prepared->level->def.index,prepared->traffic.size());}}
 }catch(const std::exception& error){unavailable=true;suspend();SDL_Log("Optional menu preload unavailable: %s",error.what());}
}
bool MenuLevelBackdrop::draw(SDL_Renderer* renderer,int effectsVolume,bool thunderstorms){
 int w=0,h=0;if(unavailable||!SDL_GetRenderOutputSize(renderer,&w,&h)||h<=0)return false;
 try{
  const int canvas=std::clamp(int(std::lround(w*480./h)),640,1600);prepare(renderer);if(unavailable)return false;
  if((!state||state->finished())&&prepared&&prepared->ready&&prepared->width==canvas&&prepared->trafficReady){if(state)prepared->weather.inherit(state->weather);state.reset();state=std::move(prepared);nextEra=state->era;state->clock=0;}
  if(!state)return false;
  const int volume=(SDL_GetWindowFlags(SDL_GetRenderWindow(renderer))&SDL_WINDOW_INPUT_FOCUS)?effectsVolume:0;
  state->draw(renderer,canvas,volume,thunderstorms);return true;
 }catch(const std::exception& error){unavailable=true;suspend();SDL_Log("Optional menu campaign unavailable: %s",error.what());return false;}
}
