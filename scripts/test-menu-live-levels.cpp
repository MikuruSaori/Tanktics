#define TANKTICS_WORLD_LIBRARY
#include "../native-prototype/world-preview.cpp"

int main(){try{
 if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))throw std::runtime_error(SDL_GetError());
 int checks=0;auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};
 const auto productionBefore=tankticsNativeProductionAttempts;
 for(int era=0;era<4;++era){
  MenuLevelBackdrop::State state(era,0x93a2371u+era*157);state.layout(1040);
  check(state.level->def.index==era*6,"Menu sequence uses only the first campaign level of each era");
  check(state.mission->nativeCombat&&!state.mission->nativeCombat->smartTanksEnabled,"Backdrop uses ordinary native patrol owner");
  check(state.distance>=640&&!state.interests.empty(),"Map-crossing route includes source-backed hostile interests");
  for(int sample=0;sample<=80;++sample){const double t=sample/80.;MenuLevelBackdrop::State::Point p{state.from.x+(state.to.x-state.from.x)*t,state.from.y+(state.to.y-state.from.y)*t};check(state.inside(p),"Entire randomized crossing remains inside terrain silhouette");const int x=int(p.x),y=int(p.y);const auto& w=state.level->world;bool covered=true;for(int col=0;col<1040;++col)covered&=w.skyCoverage[size_t(y)*w.w+x+col]&&w.skyCoverage[size_t(y+479)*w.w+x+col];for(int row=0;row<480;++row)covered&=w.skyCoverage[size_t(y+row)*w.w+x]&&w.skyCoverage[size_t(y+row)*w.w+x+1039];check(covered,"Exact terrain-write coverage confirms every viewport border stays on map");}
  const auto a=state.from,b=state.to;state.layout(1040);check(std::hypot(a.x-state.from.x,a.y-state.from.y)>1||std::hypot(b.x-state.to.x,b.y-state.to.y)>1,"Next visit chooses a genuinely new direction/crossing");
  std::vector<ContactVector> before;for(const auto& tank:state.simulation->activation.assemblies)if(tank.owner!=state.simulation->playerCarrier.owner&&!state.level->components.stacks[tank.group].empty())before.push_back(state.simulation->physics.position(state.level->components.stacks[tank.group].front()));
  for(int frame=0;frame<120;++frame)state.advance(.049,0);
  bool moved=false;size_t n=0;for(const auto& tank:state.simulation->activation.assemblies)if(tank.owner!=state.simulation->playerCarrier.owner&&!state.level->components.stacks[tank.group].empty()){const auto p=state.simulation->physics.position(state.level->components.stacks[tank.group].front());if(n<before.size())moved|=std::hypot(p.x-before[n].x,p.z-before[n].z)>.01;++n;}
  check(moved,"Real enemy tank patrols advance through normal simulation");
  bool edgePixelsRestored=false;
  for(int sample=0;sample<3;++sample){state.elapsed=state.distance/MenuLevelBackdrop::State::speed*(sample/2.);state.position();state.paint();check(state.pixels.size()==1040*480,"Actual normal native renderer produces complete menu view");
   const auto overscanMatrix=state.simulation->nativeResources->rendererView->combined;std::vector<uint8_t> regular(1040*480);WorldSky::View regularSky{0,0,1040,480,1040,480,0,0};{GameplayWorldRasterScope raster(1040,480);check(indexedWorldFrame(state.level->world,state.camera,regular,1040,480,1040,&regularSky,false)&&state.simulation->renderNativeWorldObjectPixels(state.camera,state.camera,1040,480,false,regularSky,false,regular),"Original framed native view remains available for edge comparison");}
   int interiorChanges=0;for(int y=0;y<480;++y)for(int x=0;x<1040;++x){if(state.indices[size_t(y)*1040+x]==regular[size_t(y)*1040+x])continue;if(x>=64&&x<976&&y>=64&&y<416)++interiorChanges;if(x<8||x>=1032||y<8||y>=472)edgePixelsRestored=true;}
   const auto regularMatrix=state.simulation->nativeResources->rendererView->combined;bool sameBasis=true;for(int i=0;i<12;++i)if(i!=3&&i!=7&&i!=11)sameBasis&=overscanMatrix[i]==regularMatrix[i];const double dx=(int64_t(overscanMatrix[3])-regularMatrix[3])/65536.,dy=(int64_t(overscanMatrix[7])-regularMatrix[7])/65536.;std::cout<<"Overscan delta="<<dx<<","<<dy<<" interiorPixels="<<interiorChanges<<std::endl;check(sameBasis&&std::abs(dx-8)<=1&&std::abs(dy-8)<=1,"Menu overscan preserves native scale and placement within original fixed-point pixel rounding");
   SDL_Surface* surface=SDL_CreateSurfaceFrom(1040,480,SDL_PIXELFORMAT_ARGB8888,state.pixels.data(),1040*4);if(!surface)throw std::runtime_error(SDL_GetError());const std::string file=std::string(SDL_GetBasePath())+"sandbox-menu-era"+std::to_string(era)+"-"+std::to_string(sample)+".bmp";check(SDL_SaveBMP(surface,file.c_str()),"Capture actual start/middle/end pan terrain");SDL_DestroySurface(surface);
  }
  check(edgePixelsRestored,"Real objects now contribute pixels inside the former gameplay-frame cutoff");
  check(state.audio.volume()==0&&MenuLevelBackdrop::State::quietVolume(100)==20&&MenuLevelBackdrop::State::quietVolume(75)==15,"Menu simulation audio is limited to one fifth of Effects volume");
  std::cout<<"Menu era "<<era<<" crossing="<<state.distance<<" seconds="<<state.distance/MenuLevelBackdrop::State::speed<<" interests="<<state.interests.size()<<" patrolMoved="<<moved<<'\n';
 }
 check(tankticsNativeProductionAttempts==productionBefore,"Menu simulation restores process-global production score counter");
 std::cout<<checks<<" actual menu campaign/patrol/randomized-pan/native-render checks passed\n";SDL_Quit();return 0;
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';SDL_Quit();return 1;}}
