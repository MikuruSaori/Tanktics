#pragma once
// The menu owns no input, save, result, achievement or mission-progress bridge.
// Simulation, patrols, audio and drawing use the same owners as normal gameplay.
struct MenuLevelBackdrop::State {
 struct ProductionScope {uint16_t previous=tankticsNativeProductionAttempts;~ProductionScope(){tankticsNativeProductionAttempts=previous;}} production;
 struct Point {double x=0,y=0;};
 std::unique_ptr<LoadedLevel> level;
 std::unique_ptr<LevelSimulation> simulation;
 WorldAudio audio;Camera camera;
 std::unique_ptr<SourceSceneAudio> scene;
 std::unique_ptr<TankAudio> responses;
 std::unique_ptr<SourceMissionSystems> mission;
 std::vector<int> rowLeft,rowRight,viewLeft,viewRight;
 std::vector<Point> interests;
 std::vector<uint8_t> indices,overscanIndices;std::vector<uint32_t> pixels;
 Point from,to;double distance=0,elapsed=0,simulationTime=0;
 uint32_t seed;int era,width=0;Uint64 clock=0;
 SDL_Texture* texture=nullptr;SDL_Renderer* renderer=nullptr;
 static constexpr double speed=18; // Native image pixels per second, independent of frame rate.
 uint32_t roll(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
 double unit(){return (roll()>>8)/16777216.;}
 explicit State(int selectedEra,uint32_t randomSeed):seed(randomSeed|1u),era(selectedEra){
  if(era<0||era>3)throw std::runtime_error("Invalid menu campaign era");
  level=std::make_unique<LoadedLevel>("L:"+std::to_string(era*6));
  simulation=std::make_unique<LevelSimulation>(*level,true);
  auto& sim=*simulation;audio.open();audio.setVolume(0);camera.reset(level->world);
  scene=std::make_unique<SourceSceneAudio>(sim,camera,audio);scene->bindWorldSound();
  sim.initializePlayableLevelEffects();
  responses=std::make_unique<TankAudio>(sim.drive,audio);
  responses->deviceSources=[this](){return simulation->deviceAmbientSources();};
  responses->rank=[this](int group,int event){return simulation->tankResponseRank(group,event);};
  if(!sim.bindPlayableTankResponses(*responses,false))throw std::runtime_error("Menu campaign tank audio metadata unavailable");
  sim.drive.response=[this](int group,int event){responses->request(group,event);};
  mission=std::make_unique<SourceMissionSystems>(sim,sourcePlayableMissionProfile(era*6));
  mission->audio.point=[this](){return sourceMissionSoundPoint(*simulation,camera);};
  mission->skipCutscene();sim.physicalInput();
  if(!sim.initializePlayableBodyProjections(camera))throw std::runtime_error("Menu native projections unavailable");
  for(int tick=0;tick<16;++tick){const auto listener=scene->listener();if(!scene->sampleFactoryPoint(listener))throw std::runtime_error("Menu startup audio scan unavailable");sim.advanceRoutes(2048,0);sim.step();sim.render(nullptr,1,{},true);responses->step(listener.x,listener.z);}
  // Original mission patrol metadata is useful even with Smart Tanks disabled.
  for(const auto& tank:sim.activation.assemblies){
   if(tank.owner==sim.playerCarrier.owner||!mission->nativeCombat||!mission->nativeCombat->valid(tank.group))continue;
   const auto& stack=level->components.stacks[tank.group];if(stack.empty())continue;
   const auto p=sim.physics.position(stack.front());interests.push_back(project(p.x,p.y,p.z));
   if(mission->nativeCombat&&tank.group<int(mission->nativeCombat->states.size()))
    for(const auto& p:mission->nativeCombat->states[tank.group].patrol.points)
     interests.push_back(project(p[0],sim.physics.world.height(p[0],p[1])/65536.,p[1]));
  }
  if(interests.empty())throw std::runtime_error("Menu campaign has no live hostile tanks");
  const auto& world=level->world;
  if(world.skyCoverage.size()!=world.indexed.size())throw std::runtime_error("Menu pan requires authoritative terrain coverage");
  rowLeft.assign(world.h,world.w);rowRight.assign(world.h,-1);
  for(int y=0;y<world.h;++y)for(int x=0;x<world.w;++x)if(world.skyCoverage[size_t(y)*world.w+x]){rowLeft[y]=std::min(rowLeft[y],x);rowRight[y]=x;}
 }
 ~State(){if(texture)SDL_DestroyTexture(texture);mission.reset();simulation.reset();responses.reset();scene.reset();audio.close();}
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
   if(!visible)continue;
   const double score=(visible*600+length)*(.65+unit()*.7);
   if(score>best){best=score;selectedFrom=a;selectedTo=b;}
  }
  if(best<0)throw std::runtime_error("No edge-to-edge menu pan exposes an original patrol");
  from=selectedFrom;to=selectedTo;distance=std::hypot(to.x-from.x,to.y-from.y);elapsed=simulationTime=0;clock=0;
  camera.left=camera.top=0;camera.right=width;camera.bottom=480;position();
  indices.resize(size_t(width)*480);pixels.resize(indices.size());
  if(texture){SDL_DestroyTexture(texture);texture=nullptr;}
  SDL_Log("Menu campaign era=%d level=%d pan=%.1f,%.1f -> %.1f,%.1f seconds=%.1f interests=%zu",era,era*6,from.x,from.y,to.x,to.y,distance/speed,interests.size());
 }
 void position(){const double t=distance>0?std::clamp(elapsed*speed/distance,0.,1.):0;camera.x=from.x+(to.x-from.x)*t;camera.y=from.y+(to.y-from.y)*t;}
 bool finished()const{return distance>0&&elapsed*speed>=distance;}
 static int quietVolume(int value){return std::clamp(value,0,100)/5;}
 void advance(double dt,int effectsVolume){
  dt=std::clamp(dt,0.,.1);audio.setVolume(quietVolume(effectsVolume));elapsed+=dt;position();simulationTime+=dt;
  while(simulationTime>=.049){const auto listener=scene->listener();if(!scene->sampleFactoryPoint(listener))throw std::runtime_error("Menu native factory audio unavailable");simulation->advanceRoutes(2048,0);simulation->step();responses->step(listener.x,listener.z);simulationTime-=.049;}
  simulation->render(nullptr,1,{},true);audio.pumpLoops();responses->pump();
 }
 void paint(){
  // Normal gameplay clips inside its decorative frame. Render beyond the menu
  // screen, then crop that frame away: partially visible models reach x/y=0.
  const int edge=simulation->nativeResources->graphicView->byte(0x41);
  if(edge<=0||edge>32)throw std::runtime_error("Menu native frame inset unavailable");
  const int renderWidth=width+edge*2,renderHeight=480+edge*2;
  Camera overscan=camera;overscan.x-=edge;overscan.y-=edge;overscan.right=renderWidth;overscan.bottom=renderHeight;
  GameplayWorldRasterScope raster(renderWidth,renderHeight);WorldSky::View sky{0,0,renderWidth,renderHeight,renderWidth,renderHeight,0,0};
  overscanIndices.resize(size_t(renderWidth)*renderHeight);
  if(!indexedWorldFrame(level->world,overscan,overscanIndices,renderWidth,renderHeight,renderWidth,&sky,false))throw std::runtime_error("Menu campaign terrain unavailable");
  LevelSimulation::NativeGraphicFrameFailure failure;
  if(!simulation->renderNativeWorldObjectPixels(overscan,overscan,renderWidth,renderHeight,false,sky,false,overscanIndices,nullptr,1,&failure))throw std::runtime_error(std::string("Menu native frame: ")+(failure.stage?failure.stage:"unknown"));
  for(int y=0;y<480;++y)std::copy_n(overscanIndices.data()+size_t(y+edge)*renderWidth+edge,width,indices.data()+size_t(y)*width);
  expandWorldIndices(level->world,indices,width,480,width,pixels.data(),width*4);
 }
 void draw(SDL_Renderer* target,int canvas,int effectsVolume){
  if(width!=canvas)layout(canvas);
  if(renderer!=target){if(texture)SDL_DestroyTexture(texture);texture=nullptr;renderer=target;}
  const Uint64 now=SDL_GetTicks();const double dt=clock?(now-clock)/1000.:0;clock=now;
  advance(dt,effectsVolume);paint();
  if(!texture){texture=SDL_CreateTexture(target,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,width,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);}
  if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),width*4))throw std::runtime_error(SDL_GetError());
  int w,h;SDL_RendererLogicalPresentation mode;SDL_GetRenderLogicalPresentation(target,&w,&h,&mode);
  SDL_SetRenderLogicalPresentation(target,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);
  const bool drawn=SDL_RenderTexture(target,texture,nullptr,nullptr);
  SDL_SetRenderLogicalPresentation(target,w,h,mode);if(!drawn)throw std::runtime_error(SDL_GetError());
 }
};
MenuLevelBackdrop::MenuLevelBackdrop():seed(uint32_t(SDL_GetPerformanceCounter())|1u){}
MenuLevelBackdrop::~MenuLevelBackdrop()=default;
void MenuLevelBackdrop::suspend(){state.reset();}
bool MenuLevelBackdrop::draw(SDL_Renderer* renderer,int effectsVolume){
 int w=0,h=0;if(unavailable||!SDL_GetRenderOutputSize(renderer,&w,&h)||h<=0)return false;
 try{
  if(state&&state->finished()){nextEra=(state->era+1)%4;state.reset();}
  if(!state){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;state=std::make_unique<State>(nextEra,seed);}
  const int volume=(SDL_GetWindowFlags(SDL_GetRenderWindow(renderer))&SDL_WINDOW_INPUT_FOCUS)?effectsVolume:0;
  state->draw(renderer,std::clamp(int(std::lround(w*480./h)),640,1600),volume);return true;
 }catch(const std::exception& error){unavailable=true;state.reset();SDL_Log("Optional menu campaign unavailable: %s",error.what());return false;}
}
