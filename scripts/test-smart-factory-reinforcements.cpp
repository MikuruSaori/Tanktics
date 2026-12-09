#define TANKTICS_WORLD_LIBRARY
#include "../native-prototype/world-preview.cpp"

int main(){try{
 SDL_SetHint(SDL_HINT_AUDIO_DRIVER,"dummy");
 if(!SDL_Init(SDL_INIT_AUDIO))throw std::runtime_error(SDL_GetError());
 int checks=0,cases=0;
 const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 // Actual Stone Age 3 script58 recipes, including the two early special drops.
 for(int recipe:{0,1,2,3,4,5,6,7,11,12})for(int variant=0;variant<(recipe==1?3:1);++variant){
  const bool smart=variant!=1,tough=variant==2;
  auto level=std::make_unique<LoadedLevel>("L:2");
  auto owned=std::make_unique<LevelSimulation>(*level,true,LevelSimulation::BodyDynamics::Compatibility,tough);
  auto& sim=*owned;
  WorldAudio audio;check(audio.open()&&audio.setVolume(0),"Ordinary muted scene audio opens");
  Camera camera;camera.reset(level->world);SourceSceneAudio scene(sim,camera,audio);scene.bindWorldSound();
  sim.initializePlayableLevelEffects();check(scene.bindConstructorAudio(*sim.nativeResources),"Normal constructor audio binds");
  TankAudio responses(sim.drive,audio);responses.rank=[&](int group,int event){return sim.tankResponseRank(group,event);};
  check(sim.bindPlayableTankResponses(responses,false),"Native response metadata binds");
  sim.drive.response=[&](int group,int event){responses.request(group,event);};
  SourceMissionSystems mission(sim,sourcePlayableMissionProfile(2));
  mission.audio.point=[&](){return sourceMissionSoundPoint(sim,camera);};
  check(mission.skipCutscene()>0&&mission.control,"Actual opening completes with transmitters intact");sim.physicalInput();
  auto& combat=*mission.nativeCombat;combat.smartTanksEnabled=smart;
  auto navigation=std::static_pointer_cast<SourceNativeNavigation>(combat.nativeNavigationOwner);
  int group=-1;
  for(size_t record=0;record<mission.actors.data.program.records.size()&&group<0;++record)
   for(const auto& command:mission.actors.data.program.records[record].yes)
    if(command.opcode==58&&command.args[0]==recipe&&command.args[1]==1){
     group=int(level->components.stacks.size());mission.vm.action(command,int(record));break;
    }
  check(group>=0&&sim.tanks[group].deployment.active(),"Real mission action constructs the enemy drop");
  ContactVector landed{};bool onGround=false,moved=false,gridChecked=!smart||recipe!=1;
  const auto range=sim.tanks[group].weaponRange;
  int frame=0;
  for(;frame<700&&!moved;++frame){
   sim.advanceRoutes(2048,0);sim.step();if(frame%16==0)sim.render();
   check(sim.tanks[group].live&&!level->components.stacks[group].empty(),"Reinforcement survives its original landing and departure");
   const auto at=sim.physics.position(level->components.stacks[group].front());
   if(!sim.tanks[group].deployment.active()&&!onGround){onGround=true;landed=at;}
   auto& state=combat.get(group);
   if(onGround&&sim.actorReady(group)&&!gridChecked&&sim.actors.valid(state.active.actor)){
    const auto snapshot=sourceNavigationSnapshot(sim,&mission);std::optional<NativeNavigationGrid> attacking,ordinary;
    check(navigation->prepareSmartPlanningGrid(group,snapshot,snapshot.grid,attacking)&&attacking.has_value(),"Smart factory attack planning copy is available");
    const auto target=state.active;state.active={};
    const bool prepared=navigation->prepareSmartPlanningGrid(group,snapshot,snapshot.grid,ordinary);
    state.active=target;
    check(prepared&&ordinary.has_value(),"Same factory remains an obstacle for unrelated movement");
    const auto factory=std::find_if(snapshot.actors.begin(),snapshot.actors.end(),[&](const auto& row){return NativePhysicalLinks::same(row.handle,target.actor);});
    check(factory!=snapshot.actors.end()&&factory->state.nativeClass==13,"The addressed target is the actual Part-o-Matic root");
    const auto bounds=NativeNavigationGrid::actorRectangle(factory->x,factory->z,factory->bounds);
    int changed=0;bool scoped=true,terrainSame=true;
    for(int z=0;z<snapshot.grid.height;++z)for(int x=0;x<snapshot.grid.width;++x){
     const auto a=attacking->mask(x,z),b=ordinary->mask(x,z);
     terrainSame&=(a&0xffffu)==(b&0xffffu);
     if(a!=b){++changed;scoped&=x>=bounds[0]&&x<=bounds[1]&&z>=bounds[2]&&z<=bounds[3]&&(a&b)==a;}
    }
    check(changed>0&&scoped&&terrainSame,"Only addressed factory planning promotion changes; terrain and other blockers remain");
    check(attacking->reservations==ordinary->reservations&&sim.tanks[group].weaponRange==range,"Reservations and original firing range are unchanged");
    gridChecked=true;
   }
   moved=onGround&&std::hypot(at.x-landed.x,at.z-landed.z)>4;
  }
  check(onGround&&moved&&gridChecked,"Actual reinforcement lands and starts driving toward the factory");
  check(!mission.vm.flags[1]&&mission.winner<0,"Departure does not depend on transmitter destruction or endgame assault");
  ++cases;std::cout<<"recipe="<<recipe<<" smart="<<smart<<" tough="<<tough<<" departureFrame="<<frame<<std::endl;
 }
 std::cout<<checks<<" actual reinforcement/departure/scoped-planning checks PASS across "<<cases<<" cases"<<std::endl;
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}}
