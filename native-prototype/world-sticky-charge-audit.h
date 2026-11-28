#pragma once
// Developer regression only. Every case uses the normal Medieval6 native
// constructor, class/common scheduler, typed attachments, renderer and cleanup.
// Catalogue witnesses come from all shipped training/campaign/trial profiles.
void sourceStickyPartMatrixTests(int phase=0){
 using Sim=LevelSimulation;using Actor=WorldActorLedger::Handle;
 struct Entry {int level=0,index=0;bool templates=false;FactoryOutput definition;};
 std::vector<Entry> entries;
 for(int profile=0;profile<40;profile++){
  const auto level=levelDefinition("L:"+std::to_string(profile));
  for(bool templates:{false,true}){
   const std::string suffix=templates?"-tank-template-components.bin":"-factory-outputs.bin";if(!std::ifstream(std::string(SDL_GetBasePath())+"world-assets/"+level.name+suffix,std::ios::binary))continue;
   const auto definitions=decodeFactoryOutputs(levelBytes(level.name,suffix),true);
   for(int index=0;index<int(definitions.size());index++){
    const auto& d=definitions[index];if(d.type)continue;
    if(std::none_of(entries.begin(),entries.end(),[&](const auto& e){const auto& p=e.definition;return p.kind==d.kind&&p.variant==d.variant&&p.era==d.era&&p.model==d.model;}))entries.push_back({profile,index,templates,d});
   }
  }
 }
 if(entries.size()!=81)throw std::runtime_error("Sticky part catalogue changed; reconcile its complete inventory");
 std::sort(entries.begin(),entries.end(),[](const auto& a,const auto& b){const auto& x=a.definition;const auto& y=b.definition;return std::array<int,4>{x.kind,x.variant,x.era,x.model}<std::array<int,4>{y.kind,y.variant,y.era,y.model};});
 for(int profile=0;profile<40;profile++){
  const auto def=levelDefinition("L:"+std::to_string(profile));if(!std::ifstream(std::string(SDL_GetBasePath())+"world-assets/"+def.name+"-level.bin",std::ios::binary))continue;const auto data=decodeLevelData(levelBytes(def.name,"-level.bin"),def);
  for(const auto& p:data.entities)if((p.role==1||p.role==3)&&p.model>=0&&std::none_of(entries.begin(),entries.end(),[&](const auto& e){const auto& d=e.definition;return d.kind==p.kind&&d.variant==p.subtype&&d.model==p.model;}))throw std::runtime_error("Authored tank part lacks sticky catalogue coverage");
 }
 struct Fixture {
  LoadedLevel level;Sim sim;WorldAudio audio;Camera camera;
  std::unique_ptr<SourceSceneAudio> scene;std::unique_ptr<TankAudio> responses;std::unique_ptr<SourceMissionSystems> mission;int emitter=-1;
  Fixture(int profile=11):level("L:"+std::to_string(profile)),sim(level,true){
   sim.initializePlayableLevelEffects();if(!audio.open()||!audio.setVolume(0))throw std::runtime_error("Sticky matrix audio owner unavailable");camera.reset(level.world);
   scene=std::make_unique<SourceSceneAudio>(sim,camera,audio);scene->bindWorldSound();if(!scene->bindConstructorAudio(*sim.nativeResources))throw std::runtime_error("Sticky matrix constructor audio unavailable");
   responses=std::make_unique<TankAudio>(sim.drive,audio);responses->rank=[this](int g,int e){return sim.tankResponseRank(g,e);};if(!sim.bindPlayableTankResponses(*responses,false))throw std::runtime_error("Sticky matrix normal responses unavailable");
   mission=std::make_unique<SourceMissionSystems>(sim,sourcePlayableMissionProfile(profile));mission->audio.point=[this](){return scene->listener();};mission->dialogueInput();mission->skipCutscene();sim.physicalInput();for(int tick=0;tick<8;tick++)sim.step();
   for(int body=0;body<int(level.components.pieces.size());body++){const auto& p=level.components.pieces[body];if(p.active&&!p.entityType&&p.kind==2&&sim.nativeTankMemberContactPose(body)&&(emitter<0||p.variant==68))emitter=body;}
   if(emitter<0)throw std::runtime_error("Actual Medieval6 sticky emitter absent");if(!sim.initializePlayableBodyProjections(camera))throw std::runtime_error("Sticky matrix initial native projection unavailable");
  }
  int construct(const Entry& entry){
   const auto source=levelDefinition("L:"+std::to_string(entry.level));auto bank=decodeFactoryOutputs(levelBytes(source.name,entry.templates?"-tank-template-components.bin":"-factory-outputs.bin"),true);
   auto meshes=decodePartMeshes(levelBytes(source.name,entry.templates?"-tank-template-meshes.bin":"-factory-meshes.bin"),int(bank.size()));const int base=appendPartMeshBank(level.meshes,std::move(meshes));auto definition=bank.at(entry.index);definition.mesh+=base;
   const double x=85,z=67,y=sim.physics.world.height(x,z)/65536.0+12;
   const int body=sim.appendConstructedBody(definition,{x,y,z},{sim.factories.front().source,0,0,FactoryOrder{0,0,uint8_t(definition.kind),uint8_t(definition.variant)}},false);
   if(body<0)throw std::runtime_error("Actual catalogue component constructor refused");return body;
  }
  int assembled(const Entry& entry){
   const auto& wanted=entry.definition;
   for(int profile=0;profile<40;profile++){
    const auto source=levelDefinition("L:"+std::to_string(profile));const auto path=std::string(SDL_GetBasePath())+"world-assets/"+source.name+"-tank-templates.bin";if(!std::ifstream(path,std::ios::binary))continue;
    auto catalog=decodeTankTemplates(levelBytes(source.name,"-tank-templates.bin"),levelBytes(source.name,"-tank-template-components.bin"),source.index,source.dimension);
    const int part=catalog.component(wanted.kind,wanted.variant);if(part<0||catalog.components[part].model!=wanted.model||catalog.components[part].era!=wanted.era)continue;
    for(int type=0;type<int(catalog.templates.size());type++)for(int owner=0;owner<4;owner++){
     std::vector<int> members;if(!catalog.resolve(type,owner,members)||std::find(members.begin(),members.end(),part)==members.end())continue;
     auto meshes=decodePartMeshes(levelBytes(source.name,"-tank-template-meshes.bin"),int(catalog.components.size()));const int base=appendPartMeshBank(level.meshes,std::move(meshes));for(auto& d:catalog.components)d.mesh+=base;
     sim.templateCatalog=std::make_unique<TankTemplateCatalog>(std::move(catalog));sim.templateMeshesInstalled=true;const int group=sim.constructTankTemplate(type,owner);if(group<0)throw std::runtime_error("Original authored assembled witness refused");
     const int root=level.components.stacks[group].front();const ContactVector point{85,sim.physics.world.height(85,67)/65536.0+12,67};sim.physics.translate(group,point-sim.physics.position(root));if(!sim.publishNativeTankTemplatePlacement(group))throw std::runtime_error("Original assembled placement refused");
     for(int body:level.components.stacks[group]){const auto& p=level.components.pieces[body];if(p.kind==wanted.kind&&p.variant==wanted.variant&&p.model==wanted.model)return body;}throw std::runtime_error("Authored assembly lost requested member");
    }
   }
   throw std::runtime_error("No authored assembled witness; requires genuine player assembly case");
  }
  std::array<Actor,2> attach(int body){
   std::array<Actor,2> shots;const auto target=sim.actorOwners.body(body);auto& context=*sim.nativeResources;
   for(int n=0;n<2;n++){
    if(level.components.pieces[emitter].variant==68){if(!sim.fireNativeStickyFromCombat(context,emitter,body,&shots[n]))throw std::runtime_error("Original sticky weapon constructor refused");}
    else{
     // Target-lifecycle checks in other eras use the same original type46
     // constructor and real live emitter. The full weapon68 launch is covered
     // by the Medieval6 loose/carry columns; do not import another era's
     // tread animation bank into this host merely to reproduce that launch.
     Sim::NativeProjectileConstructionPlan plan;if(sim.prepareNativeStickyProjectileConstruction(context,sim.actorOwners.body(emitter),sim.nativeGeneralTransientServices(context),plan)!=Sim::SharedTransientCreated)throw std::runtime_error("Original type46 target-lifecycle constructor refused");plan.body.privateData[12]|=1u;plan.body.privateData[10]=60;plan.body.privateData[11]=0;shots[n]=sim.commitNativeProjectileConstruction(context,plan);
    }
    const auto* pose=sim.nativeActorAppliedPose(context,target);if(!pose||!sim.setNativeSharedProjectilePosition(context,shots[n],{pose->world[3]+(n?-4:4)*65536,pose->world[7],pose->world[11]})||!sim.attachNativeStickyProjectile(context,shots[n],target))throw std::runtime_error("Actual sticky sibling attachment refused");
   }return shots;
  }
  void children(Actor target,const std::array<Actor,2>& shots){
   const auto* parent=sim.nativeActorAppliedPose(*sim.nativeResources,target);if(!parent)throw std::runtime_error("Charged host lost applied pose");
   for(auto shot:shots){const auto* p=sim.nativeProjectileBody(*sim.nativeResources,shot);if(!p||!NativePhysicalLinks::same(sim.physicalLinks.parent(shot),target)||p->pose.world!=NativeActorCachedPose::multiply(parent->world,p->pose.local))throw std::runtime_error("Sticky descendant lost canonical parent/current matrix");}
  }
  void frame(){
   GameplayWorldRasterScope raster(W,H);sim.render(nullptr,1,{},true);WorldSky::View sky{168,8,W-176,H-16,W-176,H-16,camera.x,camera.y};std::vector<uint8_t> pixels(size_t(W)*H);
   if(!indexedWorldFrame(level.world,camera,pixels,W,H,W,&sky,true))throw std::runtime_error("Sticky matrix terrain drawing unavailable");sim.drawWater(int(camera.x),int(camera.y),nullptr,0,pixels.data(),W);Sim::NativeGraphicFrameFailure failure;
   if(!sim.renderNativeWorldObjectPixels(camera,camera,W,H,true,sky,true,pixels,nullptr,1,&failure))throw std::runtime_error(std::string("Sticky matrix object drawing: ")+(failure.stage?failure.stage:"unknown"));sim.step();
  }
 };
 const auto quote=[](std::string s){for(size_t p=0;(p=s.find('"',p))!=std::string::npos;p+=2)s.insert(p,1,'"');return '"'+s+'"';};
 std::ofstream matrix(std::string(SDL_GetBasePath())+"tkt303-part-matrix-phase"+std::to_string(phase)+".csv");matrix<<"kind,variant,era,model,phase,result,stage,detail\n";int passed=0,failed=0;
 for(const auto& entry:entries){
  const auto& d=entry.definition;const char* only=SDL_getenv("TANKTICS_STICKY_AUDIT_MODEL");if(only&&std::atoi(only)!=d.model)continue;std::string stage="normal fixture";try{
   auto owner=std::make_unique<Fixture>(phase>=2?entry.level:11);auto& f=*owner;auto& sim=f.sim;if(phase==-1){stage="untouched fixture render";f.frame();matrix<<d.kind<<','<<d.variant<<','<<d.era<<','<<d.model<<",-1,PASS,untouched fixture,\n";++passed;continue;}stage="component constructor";const int body=phase>=2?f.assembled(entry):f.construct(entry);const auto target=sim.actorOwners.body(body);stage="two sticky attachments";const auto shots=f.attach(body);
   stage="loose native class/common/render";for(int tick=0;tick<3;tick++){f.frame();f.children(target,shots);}
   if(phase==3){stage="charged native assembly removal";if(!sim.nativeComponentRemoval||!sim.nativeComponentRemoval(body))throw std::runtime_error("Normal charged component removal refused");f.children(target,shots);for(int tick=0;tick<3;tick++){f.frame();f.children(target,shots);}}
   if(phase==1){
    stage="native magnet pickup";auto carry=sim.nativeCarrierAttachmentServices(*sim.nativeResources,sharedGameplaySidebar(sim.playerCarrier.era),sim.nativeCarrierTransformActors[0]);std::array<int32_t,3> rv{},lv{};
    if(sim.attachNativeCarrierLoad(target,rv,lv,carry)!=Sim::AttachmentPrepared)throw std::runtime_error("Native magnet attachment refused charged component");
    stage="held hierarchy movement";sim.carrier.x+=2;sim.carrier.z+=1;sim.commitNativeCarrierBasePoses();f.children(target,shots);f.frame();f.children(target,shots);
    stage="held Home recall";if(!sim.returnFactory(sim.carrier))throw std::runtime_error("Normal Home refused charged held part");f.children(target,shots);
    stage="native magnet release";if(!sim.nativePhysicalRootVelocity(sim.nativeCarrierTransformActors[0],rv)||sim.releaseNativeCarrierLoad(rv,lv,carry)!=Sim::AttachmentPrepared)throw std::runtime_error("Native release refused charged component");
    for(int tick=0;tick<3;tick++){f.frame();f.children(target,shots);}
   }
   stage="nonlethal selected damage";sim.sidebarInspection.current=target;auto services=sim.nativeSharedBodyDamageServices(*sim.nativeResources,sim.sidebarDamageServices(sim.nativeBodyDamageServices));DamagePacket packet{};packet[0]=32;
   if(sim.damageNativeComponentPresented(target,packet,services.component,services.death)!=Sim::PacketDamageHandled)throw std::runtime_error("Selected charged component damage refused");
   stage="host lethal damage";sim.level.components.pieces[body].health.value=1;bool lethal=false;const auto* host=sim.nativeBodyContactPose(target);if(!host)throw std::runtime_error("Charged host lost health pose");for(int channel=0;channel<7;channel++){packet={};packet[channel]=256;auto preview=sim.level.components.pieces[body].health;auto probe=packet;applyHealthDamage(preview,host->flags,false,probe);if(preview.value<0){lethal=true;break;}}if(!lethal)throw std::runtime_error("No ordinary native damage channel can destroy this catalogue part");
   if(sim.damageNativeComponentPresented(target,packet,services.component,services.death)!=Sim::PacketDamageHandled)throw std::runtime_error("Charged host death packet refused");
   stage="host/charge ordinary retirement";for(int tick=0;tick<512&&(sim.actors.valid(target)||sim.actors.valid(shots[0])||sim.actors.valid(shots[1]));tick++)sim.step();
   if(sim.actors.valid(target)||sim.actors.valid(shots[0])||sim.actors.valid(shots[1]))throw std::runtime_error("Marked host/charges retained beyond normal cleanup window host="+std::to_string(sim.actors.valid(target))+" charge0="+std::to_string(sim.actors.valid(shots[0]))+" charge1="+std::to_string(sim.actors.valid(shots[1]))+" hp="+std::to_string(sim.level.components.pieces[body].health.value)+" state="+std::to_string(sim.level.components.pieces[body].state)+" flags="+std::to_string(host->flags));
   matrix<<d.kind<<','<<d.variant<<','<<d.era<<','<<d.model<<','<<phase<<",PASS,"<<quote(stage)<<",\n";++passed;
  }catch(const std::exception& error){++failed;matrix<<d.kind<<','<<d.variant<<','<<d.era<<','<<d.model<<','<<phase<<",FAIL,"<<quote(stage)<<','<<quote(error.what())<<'\n';std::cout<<"Sticky part failure "<<d.kind<<':'<<d.variant<<':'<<d.era<<':'<<d.model<<" stage="<<stage<<" error="<<error.what()<<std::endl;}
  matrix.flush();
 }
 std::cout<<"Complete sticky catalogue phase="<<phase<<" passed="<<passed<<" failed="<<failed<<" total="<<entries.size()<<std::endl;if(!passed&&!failed)throw std::runtime_error("Sticky matrix filter matched no actual catalogue entry");if(failed)throw std::runtime_error("Sticky component matrix has unresolved cases");
}

