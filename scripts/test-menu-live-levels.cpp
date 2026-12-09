#define TANKTICS_WORLD_LIBRARY
#include "../native-prototype/world-preview.cpp"

int main(int argc,char** argv){try{
 if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))throw std::runtime_error(SDL_GetError());
 int checks=0;int smoothPixelWitnesses=0;auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};
 {std::array<int,2> count{};for(uint32_t seed=1;seed<=1000;seed++)++count[MenuLevelBackdrop::Preload::levelOffset(seed)];check(count[0]>400&&count[1]>400,"Preload randomly visits both first and second level with similar likelihood");}
 const auto productionBefore=tankticsNativeProductionAttempts;
 for(int visit=(argc>1?4:0);visit<8;++visit){const int era=visit%4,offset=visit/4;
  MenuLevelBackdrop::State state(era,0x93a2371u+era*157,offset);state.layout(1040);
  check(state.level->def.index==era*6+offset,"Both approved campaign levels of every era load through the same menu host");
  for(const auto& factory:state.simulation->factories)check(factory.phase==FactoryRuntime::Retired,"Both backdrop variants omit the Part-o-Matic");
  state.trafficCatalog();for(int owner=0;owner<2;owner++)check(!state.trafficOwnerTypes[owner].empty(),"Both backdrop variants retain eligible traffic for both sides");for(int type:state.trafficTypes)for(auto part:state.simulation->templateCatalog->templates[type].parts)if(part[0]==2)check(state.trafficWeapons.count(part[1]),"Second-level scenery retains the approved first-level weapons");
  check(state.mission->nativeCombat&&!state.mission->nativeCombat->smartTanksEnabled,"Backdrop uses ordinary native patrol owner");
  check(state.distance>=640,"Map-crossing route remains available with original patrols or scheduled traffic");
  for(int sample=0;sample<=80;++sample){const double t=sample/80.;MenuLevelBackdrop::State::Point p{state.from.x+(state.to.x-state.from.x)*t,state.from.y+(state.to.y-state.from.y)*t};check(state.inside(p),"Entire randomized crossing remains inside terrain silhouette");const int x=int(p.x),y=int(p.y);const auto& w=state.level->world;bool covered=true;for(int col=0;col<1040;++col)covered&=w.skyCoverage[size_t(y)*w.w+x+col]&&w.skyCoverage[size_t(y+479)*w.w+x+col];for(int row=0;row<480;++row)covered&=w.skyCoverage[size_t(y+row)*w.w+x]&&w.skyCoverage[size_t(y+row)*w.w+x+1039];check(covered,"Exact terrain-write coverage confirms every viewport border stays on map");}
  const auto a=state.from,b=state.to;state.layout(1040);check(std::hypot(a.x-state.from.x,a.y-state.from.y)>1||std::hypot(b.x-state.to.x,b.y-state.to.y)>1,"Next visit chooses a genuinely new direction/crossing");
  if(offset)while(!state.prepareTraffic()){}
  std::vector<ContactVector> before;for(const auto& tank:state.simulation->activation.assemblies)if(tank.owner!=state.simulation->playerCarrier.owner&&!state.level->components.stacks[tank.group].empty())before.push_back(state.simulation->physics.position(state.level->components.stacks[tank.group].front()));
  for(int frame=0;frame<120;++frame)state.advance(.049,0);
  bool moved=false;size_t n=0;for(const auto& tank:state.simulation->activation.assemblies)if(tank.owner!=state.simulation->playerCarrier.owner&&!state.level->components.stacks[tank.group].empty()){const auto p=state.simulation->physics.position(state.level->components.stacks[tank.group].front());if(n<before.size())moved|=std::hypot(p.x-before[n].x,p.z-before[n].z)>.01;++n;}
  check(moved,"Real enemy tank patrols advance through normal simulation");
  bool edgePixelsRestored=false;
  for(int sample=0;sample<3;++sample){state.elapsed=state.distance/MenuLevelBackdrop::State::speed*(sample/2.);state.position();state.paint();check(state.pixels.size()==1040*480,"Actual normal native renderer produces complete menu view");
   const auto overscanMatrix=state.simulation->nativeResources->rendererView->combined;std::vector<uint8_t> regular(1040*480);WorldSky::View regularSky{0,0,1040,480,1040,480,0,0};{GameplayWorldRasterScope raster(1040,480);check(indexedWorldFrame(state.level->world,state.camera,regular,1040,480,1040,&regularSky,false)&&state.simulation->renderNativeWorldObjectPixels(state.camera,state.camera,1040,480,false,regularSky,false,regular),"Original framed native view remains available for edge comparison");}
   int interiorChanges=0;for(int y=0;y<480;++y)for(int x=0;x<1040;++x){if(state.indices[size_t(y)*1040+x]==regular[size_t(y)*1040+x])continue;if(x>=64&&x<976&&y>=64&&y<416)++interiorChanges;if(x<8||x>=1032||y<8||y>=472)edgePixelsRestored=true;}
   const auto regularMatrix=state.simulation->nativeResources->rendererView->combined;bool sameBasis=true;for(int i=0;i<12;++i)if(i!=3&&i!=7&&i!=11)sameBasis&=overscanMatrix[i]==regularMatrix[i];const double dx=(int64_t(overscanMatrix[3])-regularMatrix[3])/65536.,dy=(int64_t(overscanMatrix[7])-regularMatrix[7])/65536.;std::cout<<"Overscan delta="<<dx<<","<<dy<<" interiorPixels="<<interiorChanges<<std::endl;check(sameBasis&&std::abs(dx-8)<=1&&std::abs(dy-8)<=1,"Menu overscan preserves native scale and placement within original fixed-point pixel rounding");
   SDL_Surface* surface=SDL_CreateSurfaceFrom(1040,480,SDL_PIXELFORMAT_ARGB8888,state.pixels.data(),1040*4);if(!surface)throw std::runtime_error(SDL_GetError());const std::string file=std::string(SDL_GetBasePath())+"sandbox-menu-era"+std::to_string(era)+"-level"+std::to_string(offset+1)+"-"+std::to_string(sample)+".bmp";check(SDL_SaveBMP(surface,file.c_str()),"Capture actual start/middle/end pan terrain");SDL_DestroySurface(surface);
  }
  check(edgePixelsRestored,"Real objects now contribute pixels inside the former gameplay-frame cutoff");
  check(state.audio.volume()==0&&MenuLevelBackdrop::State::quietVolume(100)==10&&MenuLevelBackdrop::State::quietVolume(75)==7,"Menu simulation audio is limited to one tenth of Effects volume");
  state.advance(.049,0);const auto sourcePose=state.captureMotion();state.simulationTime=0;state.paint();const auto firstPixels=state.indices;state.simulationTime=.0245;state.paint();const auto middlePixels=state.indices;state.simulationTime=.049;state.paint();smoothPixelWitnesses+=firstPixels!=middlePixels&&middlePixels!=state.indices;state.simulationTime=0;const auto afterPose=state.captureMotion();check(sourcePose.bodies.size()==afterPose.bodies.size(),"Menu interpolation preserves authoritative body count");for(size_t i=0;i<sourcePose.bodies.size();i++)check(sourcePose.bodies[i].x==afterPose.bodies[i].x&&sourcePose.bodies[i].y==afterPose.bodies[i].y&&sourcePose.bodies[i].z==afterPose.bodies[i].z,"Intermediate menu drawing never moves physical tanks");
  std::cout<<"Menu era "<<era<<" crossing="<<state.distance<<" seconds="<<state.distance/MenuLevelBackdrop::State::speed<<" interests="<<state.interests.size()<<" patrolMoved="<<moved<<'\n';
 }

 {MenuLevelBackdrop::State resized(0,0x37182a1);resized.layout(1040);while(!resized.prepareTraffic()){}resized.elapsed=95;resized.nextTrafficAt=110;resized.layout(854);check(resized.elapsed==0&&resized.nextTrafficAt>=10&&resized.nextTrafficAt<=20,"Changing menu aspect ratio restarts the encounter clock with the new pan");const auto before=resized.trafficEvents.size();resized.elapsed=resized.nextTrafficAt;resized.position();resized.stepTraffic();check(resized.trafficEvents.size()==before+1,"The resized pan continues scheduling native encounters without waiting for the old clock");resized.simulation->render(nullptr,1,{},true);resized.paint();check(resized.pixels.size()==854*480,"Resized encounter backdrop uses the complete new native canvas");}
 check(smoothPixelWitnesses>0,"Actual moving patrol pixels interpolate between fixed updates");
 {auto* window=SDL_CreateWindow("Menu preload regression",1040,480,SDL_WINDOW_HIDDEN);check(window,"Preload test window");auto* renderer=SDL_CreateRenderer(window,"software");check(renderer,"Preload test renderer");
  {MenuLevelBackdrop menu;menu.seed=0x13572468;{const auto deadline=SDL_GetTicks()+20000;while(!menu.draw(renderer,0)&&SDL_GetTicks()<deadline&&!menu.unavailable)SDL_Delay(2);check(bool(menu.state),"Initial era asynchronously preloads before first live draw");}double maxPreparationMs=0,maxSwapMs=0;int swaps=0;

   int previousEra=menu.state->era;for(int visit=0;visit<7;++visit){
    menu.state->elapsed=1.01;const auto active=menu.state.get();bool prepared=false;int frames=0;
    const auto deadline=SDL_GetTicks()+20000;
    while(SDL_GetTicks()<deadline){menu.state->clock=SDL_GetTicks()-49;const auto start=SDL_GetTicksNS();check(menu.draw(renderer,0),"Menu stays drawable while preparing next era");maxPreparationMs=std::max(maxPreparationMs,(SDL_GetTicksNS()-start)/1e6);check(menu.state.get()==active,"Preload retains current native world until pan finishes");check(tankticsNativeProductionAttempts==productionBefore,"Concurrent preparation cannot alter gameplay production counter");++frames;
     if(menu.prepared&&menu.prepared->ready&&menu.prepared->width==1040&&menu.prepared->trafficReady){prepared=true;break;}SDL_Delay(2);
    }
    check(prepared,"Next genuine era fully prepares before transition");const int target=menu.prepared->era;check(target==(previousEra+1)%4,"Preload follows the next chronological era and wraps Future to Stone Age");previousEra=target;check(menu.prepared->audio.volume()==0,"Inactive era remains silent");check(menu.prepared->prepareStage==20,"Inactive era keeps exactly original startup visits");const auto next=menu.prepared.get();menu.state->elapsed=menu.state->distance/MenuLevelBackdrop::State::speed;
    const auto start=SDL_GetTicksNS();check(menu.draw(renderer,0),"Ready era swaps without synchronous loading");maxSwapMs=std::max(maxSwapMs,(SDL_GetTicksNS()-start)/1e6);check(menu.state.get()==next&&menu.state->era==target,"Transition uses prepared world instead of rebuilding");check(!menu.prepared&&!menu.preload,"Transition transfers sole prepared ownership");check(menu.state->elapsed==0,"Prepared pan starts at origin without age jump");++swaps;
   }
   menu.state->elapsed=1.01;check(menu.draw(renderer,0)&&bool(menu.preload),"Next decode is pending for cancellation check");menu.suspend();check(!menu.state&&!menu.prepared&&!menu.preload,"Gameplay entry releases active and pending worlds before next host");std::cout<<"Preload swaps="<<swaps<<" maxPreparationMs="<<maxPreparationMs<<" maxSwapMs="<<maxSwapMs<<'\n';
  }
  SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);
 }
 check(tankticsNativeProductionAttempts==productionBefore,"Menu simulation restores process-global production score counter");
 std::cout<<checks<<" actual menu campaign/patrol/randomized-pan/native-render checks passed\n";SDL_Quit();return 0;
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';SDL_Quit();return 1;}}
