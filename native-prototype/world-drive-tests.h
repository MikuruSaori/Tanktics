#pragma once
void driveTests(TankDrive& d,PartMeshes& meshes,Scenery& scene){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& p=d.physics;auto& c=d.c;auto& crane=d.crane;const auto original=p.world;const auto originalSwitches=p.interactions.switches;
 auto reset=[&](){d.reset();crane.physics=nullptr;crane.training.reset();crane.reset();p.world=original;p.interactions.switches=originalSwitches;p.world.obstacles.clear();for(auto& cell:p.world.cells){cell.base=cell.shape=cell.water=0;cell.material={1,1,1,1};}std::fill(p.world.samples.begin(),p.world.samples.end(),0);std::fill(p.world.slopes.begin(),p.world.slopes.end(),0);for(int id=0;id<7;id++)c.remove(id);crane.physics=&p;crane.tutorial=false;d.enabled=true;p.alignmentAtan=&meshes.terrainAtan;};
 auto place=[&](int id,double x=20,double z=20){auto& part=c.pieces[id];part.active=true;part.group=id;part.x=int(x);part.z=int(z);part.offsetX=x-part.x;part.offsetZ=z-part.z;part.y=-p.world.parts[id].bounds[2]/65536.0;c.stacks[id]={id};};
 auto build=[&](bool weapon=false){place(0);place(1);place(2);check(c.stack(1,0),"Driving fixture engine assembly");if(weapon){place(5);check(c.stack(5,0),"Driving fixture weapon assembly");}check(c.stack(2,0),"Driving fixture radar assembly");};
 auto tick=[&](){d.step();crane.step();};auto arrive=[&](int limit=1200){for(int i=0;i<limit&&d.orders[0].next<d.orders[0].route.size();i++)tick();check(d.orders[0].next>=d.orders[0].route.size(),"Tank reaches ordered destination in bounded updates");};
 reset();place(0);check(!d.stats(0).active&&!d.select(0),"Bare treads cannot activate or select");place(1);c.stack(1,0);check(!d.stats(0).active,"Tracks and engine lack radar ownership");place(2);c.stack(2,0);check(d.stats(0).active,"Tracks engine and radar activate automatically");
 const auto stats=d.stats(0);check(stats.power==1&&stats.load==0&&std::abs(stats.engineWeight-.875)<1e-9,"Recovered initial engine statistics");check(std::abs(d.maxSpeed(0,20,20)-.159* .9*std::sqrt(2/2.875))<.0001,"Recovered full-speed formula and land surface multiplier");
 c.updateMeshImages(scene);auto pix=cranePixel(c,2);check(d.click(pix[0],pix[1])&&d.selected==0,"Covered radar click selects complete tank");check(d.destination(20,26),"Selected tank accepts terrain destination");auto before=p.position(0);tick();check((p.position(0)-before).length()<.3,"First driving update is continuous rather than grid teleport");check(c.pieces[2].localYaw==0x38,"Powered initial radar rotates at original slow rate");arrive();check(std::hypot(p.position(0).x-20,p.position(0).z-26)<.25,"Tank stops close to destination");auto stopped=p.position(0);for(int i=0;i<30;i++)tick();check((p.position(0)-stopped).length()<.0001,"Idle active tank stays stopped");
 check(d.destination(26,26),"Moving order can be replaced");int yaw=(c.pieces[0].turn*256+c.pieces[0].spinYaw)&4095;tick();int newYaw=(c.pieces[0].turn*256+c.pieces[0].spinYaw)&4095;check(std::abs(((newYaw-yaw+6144)&4095)-2048)<=341,"Steering limits turn to thirty degrees per update");arrive();
 reset();build(true);check(d.stats(0).active&&d.stats(0).load==1&&d.stats(0).weapons==1,"Weapon load equality still powers a complete tank");double armed=d.maxSpeed(0,20,20);reset();build();check(armed<d.maxSpeed(0,20,20),"Added weapon reduces speed through recovered load formula");
 d.select(0);d.destination(20,26);tick();check(crane.grab(0)&&crane.held==2,"Moving tank remains dismantlable with crane");tick();check(!d.stats(0).active&&d.selected<0&&d.orders[0].route.empty()&&!p.driven[0],"Radar removal cancels selection and movement order");
 reset();build();crane.tutorial=true;crane.training.control=false;check(!d.select(0),"Narration lock rejects tank selection");crane.training.control=true;check(d.select(0)&&d.destination(25,20),"Control restoration permits selection and orders");tick();crane.training.control=false;auto locked=p.position(0);for(int i=0;i<10;i++)tick();check(std::hypot(p.position(0).x-locked.x,p.position(0).z-locked.z)<.001,"Control lock pauses propulsion");check(!d.destination(22,22),"Control lock rejects destination changes");crane.training.control=true;arrive();
 reset();build();ContactObstacle wall{};wall.kind=0;wall.gate=-1;wall.position={20*65536,0,23*65536};wall.bounds={-2*65536,2*65536,0,5*65536,-16384,16384};wall.flags=4;wall.mass=65536;p.world.obstacles={wall};d.select(0);check(!d.destination(20,23),"Solid prop destination rejected");check(d.destination(20,27)&&d.orders[0].route.size()>1,"Route planner detours around solid prop");bool safe=true;for(int i=0;i<1200&&d.orders[0].next<d.orders[0].route.size();i++){tick();for(int id:c.stacks[0])if(contactOverlap(p.box(id),p.box(wall)))safe=false;}check(safe,"Tank never penetrates routed solid prop");check(d.orders[0].next>=d.orders[0].route.size(),"Detour arrives");
 reset();build();wall.kind=2;wall.gate=0;wall.position={20*65536,0,23*65536};wall.bounds={-5*65536,5*65536,0,5*65536,-16384,16384};p.world.obstacles={wall};d.select(0);check(!d.segment(0,20,20,20,26),"Closed gate blocks driving segment");p.interactions.gates[0].solid=false;check(d.segment(0,20,20,20,26),"Opened gate clears driving segment");
 reset();build();auto& wet=p.world.cells[p.world.cell(22,20)];wet.water=65536;wet.type=1;d.select(0);check(!d.destination(22,20),"First land-driving slice rejects submerged destination");check(!d.destination(-1,20)&&!d.destination(100,20)&&!d.destination(std::nan(""),20),"Invalid destination bounds and NaN rejected");
 reset();build();d.select(0);d.destination(20,26);p.interactions.switches[0].x=20;p.interactions.switches[0].z=24;bool activated=false;for(int i=0;i<150;i++){tick();p.interactions.step(c);activated|=p.interactions.switches[0].on;}check(activated,"Driving complete tank activates floor switch without inspection moves");
 reset();build();d.select(0);d.destination(20,26);c.remove(2);tick();check(d.selected<0&&d.orders[0].route.empty(),"Script removal invalidates drive order");
 reset();build();d.select(0);d.destination(20,26);d.reset();check(d.selected<0&&d.orders[0].route.empty()&&!p.driven[0],"Reset clears selection and propulsion");
 // Actual Training scenery, other loose parts and first switch remain present.
 reset();p.world=original;crane.training.reset();check(crane.training.assemble(),"Original Training initial tank fixture");d.select(0);check(d.destination(3,49),"Original first Training switch is reachable");bool firstSwitch=false;for(int i=0;i<300;i++){tick();p.interactions.step(c);firstSwitch|=p.interactions.switches[0].on;}check(firstSwitch&&std::hypot(p.position(0).x-3,p.position(0).z-49)<.25,"Tank drives to original first switch and activates it");
 // Drive across actual original slope samples without unrelated props.
 reset();build();p.world=original;p.world.obstacles.clear();auto origin=p.position(0);p.translate(0,{6.4-origin.x,p.world.height(6.4,18.6)/65536.0-p.world.parts[0].bounds[2]/65536.0-origin.y,18.6-origin.z});p.align(0);d.select(0);bool slopeRoute=false;double goalX=0,goalZ=0;for(auto offset:{std::array<double,2>{0,3},{0,-3},{3,0},{-3,0}}){double x=6.4+offset[0],z=18.6+offset[1];if(d.freeAt(0,x,z)&&std::abs(p.world.height(x,z)-p.world.height(6.4,18.6))>4096&&d.destination(x,z)){slopeRoute=true;goalX=x;goalZ=z;break;}}check(slopeRoute,"Original slope has a driveable height-changing route");bool tilted=false;for(int tickCount=0;tickCount<600&&d.orders[0].next<d.orders[0].route.size();tickCount++){tick();tilted|=c.pieces[0].pitch||c.pieces[0].roll;}check(tilted&&std::hypot(p.position(0).x-goalX,p.position(0).z-goalZ)<.25,"Powered tank follows original slope alignment to arrival");
 // Original terrain ray picking: points from every traversable grid node.
 int picked=0;for(int x=2;x<c.dimension-2;x+=3)for(int z=2;z<c.dimension-2;z+=3){auto pixel=d.screen(x,z);double xx=0,zz=0;check(d.terrain(pixel[0],pixel[1],xx,zz),"Original terrain screen ray finds a surface");auto again=d.screen(xx,zz);check(std::hypot(again[0]-pixel[0],again[1]-pixel[1])<=1.01,"Terrain destination reprojects within one pixel");picked++;}check(picked>300,"Terrain picking spans original map");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-drive.bin",std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});for(int mode=0;mode<9;mode++){auto b=bytes;if(mode==0)b.pop_back();else if(mode==1)b.push_back(0);else if(mode<6)b[(mode-2)*4]=127;else if(mode==6)b[20]=4;else if(mode==7)b[24]=b[25]=b[26]=b[27]=0;else b[31]=127;bool rejected=false;try{decodeDrive(b);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed driving cache rejected");}
 p.world=original;p.interactions.switches=originalSwitches;d.reset();d.enabled=false;crane.physics=nullptr;crane.training.reset();crane.reset();p.reset();p.alignmentAtan=nullptr;std::cout<<checks<<" native tank activation/driving checks passed\n";
}
void driveInputTests(SDL_Window* window,SDL_Renderer* renderer,TankDrive& drive,Scenery& scene){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& crane=drive.crane;auto& p=drive.physics;auto& c=drive.c;
 for(auto size:{std::array<int,2>{1280,960},{1400,700},{700,1100}}){
  check(SDL_SetWindowSize(window,size[0],size[1]),"Resize driving input window");SDL_SyncWindow(window);SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);SDL_RenderPresent(renderer);
  drive.reset();crane.training.reset();crane.reset();crane.tutorial=false;drive.enabled=true;check(crane.training.assemble(),"SDL driving tank fixture");c.updateMeshImages(scene);auto source=cranePixel(c,2);double cameraX=source[0]-320,cameraY=source[1]-260;float mx=-1,my=-1;bool present=false;
  auto button=[&](float x,float y,int which=SDL_BUTTON_LEFT){SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.windowID=SDL_GetWindowID(window);event.button.button=Uint8(which);check(SDL_RenderCoordinatesToWindow(renderer,x,y,&event.button.x,&event.button.y),"Convert driving logical mouse into resized window");bool caught=craneMouseEvent(crane,renderer,event,cameraX,cameraY,430,mx,my,present);bool ordered=driveMouseEvent(drive,event,cameraX,cameraY,430,mx,my);return caught||ordered;};
  check(button(320,260)&&drive.selected==0&&crane.held<0,"Left mouse selects tank without grabbing");auto goal=drive.screen(3,49);check(button(float(goal[0]-cameraX),float(goal[1]-cameraY))&&!drive.orders[0].route.empty(),"Left mouse issues terrain movement at actual camera offset");
  const auto route=drive.orders[0].route;check(!button(320,20)&&drive.orders[0].route==route,"HUD mouse cannot replace order");check(!button(320,450)&&drive.orders[0].route==route,"Message mouse cannot replace order");check(!button(-20,260)&&drive.orders[0].route==route,"Letterbox mouse cannot replace order");
  for(int i=0;i<20;i++){drive.step();crane.step();}c.updateMeshImages(scene);auto radar=cranePixel(c,2);check(button(float(radar[0]-cameraX),float(radar[1]-cameraY),SDL_BUTTON_RIGHT)&&crane.held==2,"Right mouse dismantles a driving tank");drive.step();check(drive.selected<0&&drive.orders[0].route.empty(),"SDL dismantling cancels destination order");
  crane.reset();p.reset();
 }
 drive.reset();std::cout<<checks<<" SDL tank selection/destination input checks passed at three window shapes\n";
}
void switchReachTests(TrainingSession& s){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};
 auto& c=s.components;auto& interactions=s.interactions;const auto sw=interactions.switches.at(0);
 auto position=[&](double x,double z,int turn=0){for(int id:c.stacks[0]){auto& p=c.pieces[id];p.x=int(std::floor(x));p.z=int(std::floor(z));p.offsetX=x-p.x;p.offsetZ=z-p.z;p.turn=turn;}};
 check(s.assemble(),"Switch reach complete-tank fixture");
 const auto bounds=interactions.bounds.at(0);const double minX=bounds[0]/65536.0,maxX=bounds[1]/65536.0,minZ=bounds[2]/65536.0,maxZ=bounds[3]/65536.0;
 for(int turn=0;turn<16;turn++){
  const auto& base=c.pieces[0];const double angle=(base.yaw+turn*256+base.spinYaw)*3.14159265358979323846/2048,cs=std::cos(angle),sn=std::sin(angle);
  for(int edge=0;edge<4;edge++)for(bool inside:{true,false}){
   double lx=(minX+maxX)/2,lz=(minZ+maxZ)/2;const double delta=inside?.002:-.002;
   if(edge==0)lx=minX+delta;if(edge==1)lx=maxX-delta;if(edge==2)lz=minZ+delta;if(edge==3)lz=maxZ-delta;
   position(sw.x-lx*cs-lz*sn,sw.z+lx*sn-lz*cs,turn);
   check(interactions.occupied(c,0)==inside,"All headings require switch center inside actual track footprint");
  }
 }
 position(sw.x,sw.z);check(interactions.occupied(c,0),"Complete grounded tank centered on switch activates");
 for(int id:{0,1,2}){c.pieces[id].airborne=true;check(!interactions.occupied(c,0),"Any airborne member prevents switch occupancy");c.pieces[id].airborne=false;}
 c.pieces[1].active=false;check(!interactions.occupied(c,0),"Inactive engine prevents switch occupancy");c.pieces[1].active=true;
 s.reset();position(sw.x,sw.z);check(!interactions.occupied(c,0),"Bare treads centered on switch remain inactive");
 check(s.assemble(),"Switch reach first-lesson fixture");s.step();check(s.vm.flags[1]&&!s.protectedObjects[10],"First-lesson construction releases switch");
 check(c.move(0,3-c.pieces[0].x,50-c.pieces[0].z),"First-lesson tank moves close to first switch");
 check(interactions.occupiedBucket(c,sw.x/2,sw.z/2),"Nearby tank overlaps original coarse switch bucket");
 check(!interactions.occupied(c,0)&&!s.vm.occupied(0,sw.x/2,sw.z/2),"Coarse bucket overlap alone cannot press or script-activate switch");
 check(s.vm.occupied(0,1,25),"Non-switch approach bucket preserves original coarse occupancy");
 check(!s.vm.occupied(1,sw.x/2,sw.z/2),"Other player cannot satisfy Training occupancy");
 s.step();check(!interactions.switches[0].on&&!s.vm.flags[2],"Tank at3,50 cannot advance first-switch lesson");
 check(c.move(0,0,-1),"First-lesson tank moves onto plate");s.step();check(interactions.switches[0].on&&s.vm.flags[2],"Tank at3,49 presses switch and advances lesson");
 s.reset();std::cout<<checks<<" native close-switch reach checks passed\n";
}

void trainingViewportInputTests(SDL_Window* window,SDL_Renderer* renderer,TankDrive& drive,Scenery& scene){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& crane=drive.crane;auto& p=drive.physics;auto& c=drive.c;
 for(auto size:{std::array<int,2>{1280,960},{1400,700},{700,1100}}){
  check(SDL_SetWindowSize(window,size[0],size[1]),"Resize Training input window");SDL_SyncWindow(window);SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);SDL_RenderPresent(renderer);
  drive.reset();crane.training.reset();crane.reset();crane.tutorial=false;drive.enabled=true;check(crane.training.assemble(),"Training viewport fixture");c.updateMeshImages(scene);const auto source=cranePixel(c,2);double cameraX=source[0]-400,cameraY=source[1]-60;float mx=-1,my=-1;bool present=false;
  auto button=[&](float x,float y,int which=SDL_BUTTON_LEFT){SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.windowID=SDL_GetWindowID(window);event.button.button=Uint8(which);check(SDL_RenderCoordinatesToWindow(renderer,x,y,&event.button.x,&event.button.y),"Training logical mouse conversion");const bool grabbed=craneMouseEvent(crane,renderer,event,cameraX,cameraY,472,mx,my,present,168,8,632);const bool ordered=driveMouseEvent(drive,event,cameraX,cameraY,472,mx,my,168,8,632);return grabbed||ordered;};
  check(button(400,60)&&drive.selected==0,"Tank is selectable above former debug strip");const auto goal=drive.screen(3,49);check(button(float(goal[0]-cameraX),float(goal[1]-cameraY)),"Training viewport terrain order");const auto route=drive.orders[0].route;
  for(auto point:{std::array<float,2>{80,200},{167,60},{400,7},{632,200},{400,472},{-10,60}}){check(!button(point[0],point[1]),"Sidebar and frame reject tank orders");check(drive.orders[0].route==route,"Sidebar and frame preserve destination");check(!button(point[0],point[1],SDL_BUTTON_RIGHT)&&crane.held<0,"Sidebar and frame reject crane grabs");}
  check(button(400,60,SDL_BUTTON_RIGHT)&&crane.held==2,"Crane grabs part above former debug strip");crane.reset();p.reset();
 }
 drive.reset();std::cout<<checks<<" SDL Training viewport input checks passed at three window shapes\n";
}
