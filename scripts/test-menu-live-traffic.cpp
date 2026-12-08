#define TANKTICS_WORLD_LIBRARY
#include "../native-prototype/world-preview.cpp"
int main(int argc,char** argv){try{
 if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))throw std::runtime_error(SDL_GetError());
 int checks=0,setups=0,shown=0,attacks=0,departed=0,events=0,learned=0;std::array<int,2> fired{},pursued{};std::set<std::pair<int,int>> variants;
 const auto check=[&](bool good,const char* text){++checks;if(!good)throw std::runtime_error(text);};
 const int oneEra=argc>1?std::stoi(argv[1]):-1,oneMode=argc>2?std::stoi(argv[2]):-1;
 for(int era=0;era<4;era++)for(int mode=0;mode<8;mode++){
  if((oneEra>=0&&era!=oneEra)||(oneMode>=0&&mode!=oneMode))continue;
  MenuLevelBackdrop::State scene(era,0x918273u+era*389+mode*1289);scene.trafficMode=mode;scene.layout(argc>3?std::stoi(argv[3]):1040);while(!scene.prepareTraffic()){}
  auto& sim=*scene.simulation;size_t checked=0;const auto inspectArrivals=[&](){for(;checked<scene.traffic.size();checked++){const auto& unit=scene.traffic[checked];check(sim.actors.valid(unit.actor),"New arrival owns a real native wrapper");check(scene.trafficOutside(scene.trafficBounds(unit.group)),"Every whole tank is born beyond the current moving viewport");variants.insert({era,unit.type});
   for(int body:scene.level->components.stacks[unit.group])if(scene.level->components.pieces[body].kind==2)check(scene.trafficWeapons.count(scene.level->components.pieces[body].variant)!=0,"Every arrival weapon exists in original first-level data");
   const double length=std::hypot(unit.route.via.x-unit.route.start.x,unit.route.via.z-unit.route.start.z);const int samples=std::max(1,int(std::ceil(length*4)));for(int n=0;n<=samples;n++){const double t=n/double(samples);check(!scene.trafficObservedPools.count(sim.physics.world.liquidRegion(unit.route.start.x+(unit.route.via.x-unit.route.start.x)*t,unit.route.start.z+(unit.route.via.z-unit.route.start.z)*t)),"Subsequent entry corridors avoid actually encountered pools");}
  }};inspectArrivals();
  std::array<int,2> caseFired{};const auto originalWeapon=sim.combat->nativeWeaponClassStep;
  sim.combat->nativeWeaponClassStep=[&](int body){const int before=sim.combat->fired;const bool result=originalWeapon(body);if(sim.combat->fired>before){const int group=scene.level->components.pieces[body].group;for(const auto& unit:scene.traffic)if(unit.group==group&&unit.owner>=0&&unit.owner<2)caseFired[unit.owner]+=sim.combat->fired-before;}return result;};
  const double duration=scene.distance/MenuLevelBackdrop::State::speed;const int ticks=int(std::ceil(duration/.049))+120;int nativeFrames=0;bool captured=false;
  for(int tick=0;tick<ticks;tick++){
   const auto before=scene.captureMotion();const auto listener=scene.scene->listener();check(scene.scene->sampleFactoryPoint(listener),"Native menu listener keeps its actual factory owner");
   sim.advanceRoutes(2048,0);sim.step();scene.elapsed+=.049;scene.position();scene.stepTraffic();inspectArrivals();scene.renderMotion.tick(before,scene.captureMotion());
   if(tick%4==0||tick+1==ticks){sim.render(nullptr,1,{},true);scene.simulationTime=.0245;scene.paint();++nativeFrames;
    if(!captured&&scene.trafficAttacks>0&&scene.lastTrafficVisible==scene.elapsed){auto* surface=SDL_CreateSurfaceFrom(scene.width,480,SDL_PIXELFORMAT_ARGB8888,scene.pixels.data(),scene.width*4);check(surface,"Native encounter capture surface");const auto path=std::filesystem::path(SDL_GetBasePath())/("menu-traffic-era"+std::to_string(era)+"-mode"+std::to_string(mode)+".bmp");check(SDL_SaveBMP(surface,path.string().c_str()),SDL_GetError());SDL_DestroySurface(surface);captured=true;}
   }
  }
  sim.combat->nativeWeaponClassStep=originalWeapon;
  check(scene.trafficEvents.size()>=size_t(std::max(2,int((duration-8)/20))),"Multiple events continue throughout the pan");
  for(size_t i=1;i<scene.trafficEvents.size();i++){const double gap=scene.trafficEvents[i].started-scene.trafficEvents[i-1].started;check(gap>=10&&gap<=20.1,"Random event starts stay10–20seconds apart with native tick rounding");}
  int visibleEvents=0;for(const auto& e:scene.trafficEvents)visibleEvents+=e.firstVisible>=0;
  check(scene.trafficVisible>=2,"At least a couple native tanks become visible despite allowed mishaps");check(visibleEvents>=std::max(2,int(scene.trafficEvents.size()/2)),"Visible encounters are distributed across the pan");check(scene.lastTrafficVisible>=duration*.6,"Added tank activity continues into the later pan");
  for(const auto& unit:scene.traffic)if(unit.attacking&&unit.travelledAfterAttack>.25)pursued[unit.owner]++;
  check(nativeFrames>10,"Recurring encounters render actual native frames");shown+=scene.trafficVisible;attacks+=scene.trafficAttacks;departed+=scene.trafficDeparted;events+=int(scene.trafficEvents.size());learned+=int(scene.trafficObservedPools.size());for(int i=0;i<2;i++)fired[i]+=caseFired[i];++setups;
  std::cout<<"era="<<era<<" first="<<mode<<" events="<<scene.trafficEvents.size()<<" visibleEvents="<<visibleEvents<<" tanks="<<scene.traffic.size()<<" visible="<<scene.trafficVisible<<" attacks="<<scene.trafficAttacks<<" shots="<<caseFired[0]<<","<<caseFired[1]<<" pools="<<scene.trafficObservedPools.size()<<" lastVisible="<<scene.lastTrafficVisible<<" duration="<<duration<<" departed="<<scene.trafficDeparted<<" nativeFrames="<<nativeFrames<<std::endl;
 }
 if(oneEra<0&&oneMode<0){check(setups==32,"Four eras and all eight initial encounter styles execute");check(pursued[0]>0&&pursued[1]>0,"Both friendly and enemy native pursuits actually move");check(fired[0]>0&&fired[1]>0,"Both teams emit genuine source weapon shots");check(learned>0,"Observed hazards inform subsequent native encounters");}
 std::cout<<checks<<" actual native menu encounter checks PASS setups="<<setups<<" events="<<events<<" variants="<<variants.size()<<" visible="<<shown<<" attacks="<<attacks<<" shots="<<fired[0]<<","<<fired[1]<<" pursuits="<<pursued[0]<<","<<pursued[1]<<" learned="<<learned<<" departures="<<departed<<std::endl;
 SDL_Quit();return 0;
}catch(const std::exception& error){std::cerr<<error.what()<<std::endl;return 1;}}
