#pragma once
// Actual native coarse/fine/special searches establish the contacted structure
// leaf. This is not a synthetic pair or a forced attachment witness.
void sourceStickyReceiverContactAuditTests(){
 using Sim=LevelSimulation;using Actor=WorldActorLedger::Handle;using S=NativeActorContactSelection;
 const int wanted=SDL_getenv("TANKTICS_STICKY_TARGET_CLASS")?std::atoi(SDL_getenv("TANKTICS_STICKY_TARGET_CLASS")):32;
 auto level=std::make_unique<LoadedLevel>("L:20");auto owner=std::make_unique<Sim>(*level,true);auto& sim=*owner;sim.initializePlayableLevelEffects();WorldAudio audio;if(!audio.open()||!audio.setVolume(0))throw std::runtime_error("Structure sticky audio unavailable");Camera camera;camera.reset(level->world);SourceSceneAudio scene(sim,camera,audio);scene.bindWorldSound();if(!scene.bindConstructorAudio(*sim.nativeResources))throw std::runtime_error("Structure sticky constructor audio unavailable");TankAudio responses(sim.drive,audio);responses.rank=[&](int g,int e){return sim.tankResponseRank(g,e);};if(!sim.bindPlayableTankResponses(responses,false))throw std::runtime_error("Structure sticky responses unavailable");SourceMissionSystems mission(sim,sourcePlayableMissionProfile(20));mission.audio.point=[&](){return scene.listener();};mission.dialogueInput();mission.skipCutscene();sim.physicalInput();for(int i=0;i<8;i++)sim.step();if(!sim.initializePlayableBodyProjections(camera))throw std::runtime_error("Structure sticky projections unavailable");
 int emitter=-1;for(int id=0;id<int(level->components.pieces.size());id++){const auto& p=level->components.pieces[id];if(p.active&&!p.entityType&&p.kind==2&&sim.nativeTankMemberContactPose(id)&&sim.tanks[p.group].attachment.ownerReady()&&sim.tanks[p.group].attachment.owner==sim.playerCarrier.owner){emitter=id;break;}}if(emitter<0)throw std::runtime_error("Structure sticky actual local weapon identity absent");auto& context=*sim.nativeResources;Actor target;for(int uid=0;uid<512;uid++)if(sim.actors.slots[uid].live&&sim.actors.slots[uid].nativeClass==wanted){target=sim.actors.handle(uid);break;}NativeActorGeometry geometry;if(!sim.actors.valid(target)||!sim.nativeActorGeometry(target,geometry))throw std::runtime_error("Structure sticky actual target geometry absent");Actor shot;if(sim.constructNativeStickyProjectile(context,sim.actorOwners.body(emitter),sim.nativeGeneralTransientServices(context),shot)!=Sim::SharedTransientCreated)throw std::runtime_error("Structure sticky projectile constructor refused");auto* body=sim.nativeProjectileBody(context,shot);body->privateData[10]=60;body->privateData[11]=0;body->privateData[12]|=1u;
 S::PairLookupResult found;int probes=0;for(int x=0;x<=6&&found.status!=S::Hit;x++)for(int y=0;y<=6&&found.status!=S::Hit;y++)for(int z=0;z<=6&&found.status!=S::Hit;z++){
  const int samples[]{x,y,z};std::array<int32_t,3> point;for(int axis=0;axis<3;axis++)point[axis]=NativeActorCachedPose::add(geometry.position[axis],geometry.bounds[axis*2]+int32_t((int64_t(geometry.bounds[axis*2+1])-geometry.bounds[axis*2])*samples[axis]/6));
  if(!sim.setNativeSharedProjectilePosition(context,shot,point))throw std::runtime_error("Structure sticky probe position refused");body->pose.snapshot();auto hit=sim.nativeCoarseContactPair(shot);if(hit.status==S::Miss)hit=sim.nativeFineContactPair(shot);if(hit.status==S::Miss)hit=sim.nativeSpecialContactPair(shot);if(hit.status==S::Unresolved)throw std::runtime_error("Structure sticky ordinary query sequence unresolved");++probes;if(hit.status==S::Hit&&NativePhysicalLinks::same(hit.second,target))found=hit;
 }
 std::cout<<"Sticky structure class="<<wanted<<" target="<<target.slot<<" probes="<<probes<<" naturalFine="<<int(found.status)<<" root="<<found.root.slot<<" leaf="<<found.second.slot<<std::endl;
 if(found.status!=S::Hit)throw std::runtime_error("Structure sticky fine-leaf witness not found; no attachment coverage claimed");
 const auto before=*body;Sim::NativeStickyAttachmentPlan plan;const bool relative=sim.prepareNativeStickyAttachment(context,shot,target,plan);std::cout<<"Sticky structure actual relative/attachment admission="<<relative<<std::endl;if(!relative)throw std::runtime_error("Source-permitted sticky structure contact has no complete attachment adapter");if(body->pose.world!=before.pose.world||body->privateData!=before.privateData)throw std::runtime_error("Structure sticky preflight mutated projectile");
 if(sim.dispatchNativeStickyComponentPair(context,shot,found)!=S::Hit||!NativePhysicalLinks::same(sim.physicalLinks.parent(shot),target))throw std::runtime_error("Actual receiver fine contact failed attachment");
 for(int tick=0;tick<70&&sim.actors.valid(shot);tick++){sim.step();sim.render();if(sim.actors.valid(shot)){const auto* p=sim.nativeProjectileBody(context,shot);const auto* parent=sim.nativeActorAppliedPose(context,target);if(!p||!parent||p->pose.world!=NativeActorCachedPose::multiply(parent->world,p->pose.local))throw std::runtime_error("Receiver rotation lost sticky descendant pose");}}
 if(sim.actors.valid(shot))throw std::runtime_error("Receiver sticky charge did not retire on original clock");Sim::NativeActorBoundsAccess restored;NativeActorGeometry after;if(!sim.nativeActorBoundsAccess(context,target,restored)||!sim.nativeActorGeometry(target,after)||*restored.words!=geometry.bounds||*restored.cached!=geometry.bounds||after.bounds!=geometry.bounds||!restored.radius||*restored.radius!=geometry.radius)throw std::runtime_error("Receiver charge retirement did not restore actual header geometry/radius");std::cout<<"Actual sticky receiver attachment rotation expiry cleanup passed\n";
}
// Developer regression only. Cases use era-matched original normal native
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
  int assembled(const Entry& entry,std::array<Actor,2>* chargedDuringAssembly=nullptr){
   const auto& wanted=entry.definition;
   for(bool factoryReplacement:{false,true})for(int profile=0;profile<40;profile++){
    const auto source=levelDefinition("L:"+std::to_string(profile));const auto path=std::string(SDL_GetBasePath())+"world-assets/"+source.name+"-tank-templates.bin";if(!std::ifstream(path,std::ios::binary))continue;
    auto catalog=decodeTankTemplates(levelBytes(source.name,"-tank-templates.bin"),levelBytes(source.name,"-tank-template-components.bin"),source.index,source.dimension);
    const int part=catalog.component(wanted.kind,wanted.variant);if(!factoryReplacement&&(part<0||catalog.components[part].model!=wanted.model||catalog.components[part].era!=wanted.era))continue;
    if(factoryReplacement&&(entry.templates||(wanted.kind!=0&&wanted.kind!=2)))continue;
    for(int type=0;type<int(catalog.templates.size());type++)for(int owner=0;owner<4;owner++){
     std::vector<int> members;if(!catalog.resolve(type,owner,members))continue;int replacement=-1;
     if(chargedDuringAssembly&&!factoryReplacement&&std::any_of(members.begin(),members.end(),[&](int index){return catalog.components[index].era!=wanted.era;}))continue;
     if(factoryReplacement){for(int index:members)if(catalog.components[index].kind==wanted.kind&&catalog.components[index].era==wanted.era){replacement=index;break;}if(replacement<0)continue;}
     else if(std::find(members.begin(),members.end(),part)==members.end())continue;
     auto meshes=decodePartMeshes(levelBytes(source.name,"-tank-template-meshes.bin"),int(catalog.components.size()));const int base=appendPartMeshBank(level.meshes,std::move(meshes));for(auto& d:catalog.components)d.mesh+=base;
     if(chargedDuringAssembly||factoryReplacement){
      // The factory-only hover tread17 and weapon9 have no authored tank
      // recipe. Replace one same-kind, same-era member and use the actual
      // normal contact/stacking rules, rather than declaring them covered by
      // raw template topology or fabricating an authored original tank.
      FactoryOutput replacementDefinition;
      if(factoryReplacement){const auto output=levelDefinition("L:"+std::to_string(entry.level));auto definitions=decodeFactoryOutputs(levelBytes(output.name,"-factory-outputs.bin"),true);auto extra=decodePartMeshes(levelBytes(output.name,"-factory-meshes.bin"),int(definitions.size()));const int offset=appendPartMeshBank(level.meshes,std::move(extra));replacementDefinition=definitions.at(entry.index);replacementDefinition.mesh+=offset;}
      const ContactVector point{85,sim.physics.world.height(85,67)/65536.0+12,67};int root=-1,target=-1;std::array<Actor,2> attached{};
      for(int index:members){auto definition=factoryReplacement&&index==replacement?replacementDefinition:catalog.components[index];const int body=sim.appendConstructedBody(definition,point,{sim.factories.front().source,0,0,FactoryOrder{0,0,uint8_t(definition.kind),uint8_t(definition.variant)}},false);if(body<0)throw std::runtime_error("Player assembly original component constructor refused");
       if(target<0&&definition.kind==wanted.kind&&definition.variant==wanted.variant&&definition.model==wanted.model){target=body;if(chargedDuringAssembly)attached=attach(body);}
       if(root<0)root=body;else if(!sourceActualContactAttachFixture(sim,body,root))throw std::runtime_error("Normal original contact refused catalogue player assembly");if(target>=0&&chargedDuringAssembly)children(sim.actorOwners.body(target),attached);
       // Stop at the original recipe prefix that actually incorporates this
       // member into a live wrapper. An unrelated foreign radar later in the
       // recipe may legitimately refuse contact; it is not needed to test
       // the charged tread/motor/weapon joining the genuine assembly.
       if(target>=0&&sim.nativeTankMemberContactPose(target)){if(chargedDuringAssembly)*chargedDuringAssembly=attached;return target;}
      }
      if(target<0)throw std::runtime_error("Player assembly lost target member");if(chargedDuringAssembly)*chargedDuringAssembly=attached;return target;
     }
     sim.templateCatalog=std::make_unique<TankTemplateCatalog>(std::move(catalog));sim.templateMeshesInstalled=true;const int group=sim.constructTankTemplate(type,owner);if(group<0)throw std::runtime_error("Original authored assembled witness refused");
     const int root=level.components.stacks[group].front();const ContactVector point{85,sim.physics.world.height(85,67)/65536.0+12,67};sim.physics.translate(group,point-sim.physics.position(root));if(!sim.publishNativeTankTemplatePlacement(group))throw std::runtime_error("Original assembled placement refused");
     for(int body:level.components.stacks[group]){const auto& p=level.components.pieces[body];if(p.kind==wanted.kind&&p.variant==wanted.variant&&p.model==wanted.model)return body;}throw std::runtime_error("Authored assembly lost requested member");
    }
   }
   throw std::runtime_error("Neither an authored nor a normal player assembly witness was available");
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
   for(auto shot:shots){const auto* p=sim.nativeProjectileBody(*sim.nativeResources,shot);if(!p||!NativePhysicalLinks::same(sim.physicalLinks.parent(shot),target))throw std::runtime_error("Sticky descendant lost canonical parent/current owner");const auto expected=NativeActorCachedPose::multiply(parent->world,p->pose.local);if(p->pose.world!=expected){int word=0;while(word<12&&p->pose.world[word]==expected[word])++word;throw std::runtime_error("Sticky descendant matrix mismatch parentFrame="+std::to_string(parent->appliedFrame)+" childFrame="+std::to_string(p->pose.appliedFrame)+" word="+std::to_string(word)+" actual="+std::to_string(p->pose.world[word])+" expected="+std::to_string(expected[word]));}}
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
  const auto& d=entry.definition;const char* only=SDL_getenv("TANKTICS_STICKY_AUDIT_MODEL");if(only&&std::atoi(only)!=d.model)continue;std::string stage="normal fixture",witness;try{
   const bool assemblyCase=phase==2||phase==3||phase==5;const int fixtureProfile=phase==5&&d.era<4?d.era*6:assemblyCase?entry.level:11;auto owner=std::make_unique<Fixture>(fixtureProfile);auto& f=*owner;auto& sim=f.sim;if(phase==-1){stage="untouched fixture render";f.frame();matrix<<d.kind<<','<<d.variant<<','<<d.era<<','<<d.model<<",-1,PASS,untouched fixture,\n";++passed;continue;}stage="component constructor";std::array<Actor,2> shots;const int body=assemblyCase?f.assembled(entry,phase==5?&shots:nullptr):f.construct(entry);const auto target=sim.actorOwners.body(body);stage="two sticky attachments";if(phase==4){stage="pickup before sticky hit";auto carry=sim.nativeCarrierAttachmentServices(*sim.nativeResources,sharedGameplaySidebar(sim.playerCarrier.era),sim.nativeCarrierTransformActors[0]);std::array<int32_t,3> rv{},lv{};if(sim.attachNativeCarrierLoad(target,rv,lv,carry)!=Sim::AttachmentPrepared)throw std::runtime_error("Uncharged native pickup refused");}if(phase!=5)shots=f.attach(body);
   stage="loose native class/common/render";for(int tick=0;tick<3;tick++){f.frame();f.children(target,shots);}
   if(phase==8){stage="charged map-edge subtree clamp";const auto* state=sim.nativeIndependentContactPose(target);if(!state)throw std::runtime_error("Charged boundary host lost native pose");auto edge=state->pose.logicalPosition;edge[0]=0;if(!sim.setNativeIndependentContactPose(target,edge,state->rotationMode,state->pose.angles))throw std::runtime_error("Original edge setup refused");std::array<int32_t,3> velocity{-65536,0,0};if(sim.stepNativeIndependentBoundaryContact(target,velocity)!=Sim::NativeContactHit)throw std::runtime_error("Original map-edge clamp not exercised");f.children(target,shots);for(int tick=0;tick<3;tick++){f.frame();f.children(target,shots);}}
   if(phase==7){
    stage="charged selected burn feedback";sim.sidebarInspection.current=target;if(!sim.startNativeActorBurn(target,4,1,1))throw std::runtime_error("Charged original component ignition refused");for(int tick=0;tick<4;tick++){f.frame();f.children(target,shots);}
    stage="charged actual liquid entry and lift";auto& world=sim.physics.world;const auto* state=sim.nativeIndependentContactPose(target);if(!state)throw std::runtime_error("Charged liquid host lost independent native pose");const auto angles=state->pose.angles;const int rotation=state->rotationMode;const auto bounds=state->bounds;const bool expectsWet=(state->flags&0x10000000u)==0;int cell=-1;Sim::NativeRootLiquidSample sample;
    for(int index=0;index<int(world.cells.size());index++){const int x=index/world.dimension,z=index%world.dimension;if(x<8||z<8||x>=world.dimension-8||z>=world.dimension-8||!world.cells[index].water)continue;auto probe=state->pose;probe.setRootTranslation({x*65536+32768,-16*65536,z*65536+32768});Sim::NativeRootLiquidSample candidate;if(sim.nativeRootLiquidSample(*sim.nativeResources,state->flags&~0x10000000u,probe,bounds,false,candidate)&&candidate.material<6&&candidate.surface>candidate.terrain+8192){cell=index;sample=candidate;break;}}
    if(cell<0)throw std::runtime_error("No deep original native liquid witness found");const ContactVector immersed{cell/world.dimension+.5,(int64_t(sample.surface)-bounds[2]-2048)/65536.0,cell%world.dimension+.5};
    sim.physics.translate(sim.level.components.pieces[body].group,immersed-sim.physics.position(body));if(!sim.setNativeIndependentContactPose(target,SourceCombat::fixedPoint(immersed),rotation,angles))throw std::runtime_error("Charged native liquid-entry pose refused");f.children(target,shots);bool wet=false;for(int tick=0;tick<3;tick++){stage="charged immersed frame "+std::to_string(tick);f.frame();f.children(target,shots);const auto* live=sim.nativeBodyContactPose(target);wet|=live&&(live->motion.bits&2u);}if(expectsWet&&!wet)throw std::runtime_error("Liquid witness never exercised actual wet mode");if(!expectsWet&&wet)throw std::runtime_error("Original no-liquid part incorrectly entered wet mode");witness="native material="+std::to_string(sample.material)+" wet="+std::to_string(wet)+" surface="+std::to_string(sample.surface)+" floor="+std::to_string(sample.terrain);
    auto lifted=immersed;lifted.y+=8;sim.physics.translate(sim.level.components.pieces[body].group,lifted-sim.physics.position(body));if(!sim.setNativeIndependentContactPose(target,SourceCombat::fixedPoint(lifted),rotation,angles)||!sim.writeNativeIndependentVelocity(target,{}))throw std::runtime_error("Charged liquid lift pose refused");for(int tick=0;tick<8;tick++){f.frame();f.children(target,shots);}
   }
   if(phase==3){stage="charged native assembly removal";if(!sim.nativeComponentRemoval||!sim.nativeComponentRemoval(body))throw std::runtime_error("Normal charged component removal refused");f.children(target,shots);for(int tick=0;tick<3;tick++){f.frame();f.children(target,shots);}}
   if(phase==1||phase==4||phase==6){
    stage="native magnet pickup";auto carry=sim.nativeCarrierAttachmentServices(*sim.nativeResources,sharedGameplaySidebar(sim.playerCarrier.era),sim.nativeCarrierTransformActors[0]);std::array<int32_t,3> rv{},lv{};
    if(phase!=4&&sim.attachNativeCarrierLoad(target,rv,lv,carry)!=Sim::AttachmentPrepared)throw std::runtime_error("Native magnet attachment refused charged component");
    stage="held hierarchy movement";sim.carrier.x+=2;sim.carrier.z+=1;sim.commitNativeCarrierBasePoses();f.children(target,shots);f.frame();f.children(target,shots);
    stage="held Home recall";if(!sim.returnFactory(sim.carrier))throw std::runtime_error("Normal Home refused charged held part");f.children(target,shots);
    if(phase==6){stage="natural held charge expiry and cleanup";for(int tick=0;tick<128&&(sim.actors.valid(shots[0])||sim.actors.valid(shots[1]));tick++)f.frame();if(sim.actors.valid(shots[0])||sim.actors.valid(shots[1]))throw std::runtime_error("Held original60tick charges retained after expiry");if(sim.actors.valid(target)){if(!sim.nativePhysicalRootVelocity(sim.nativeCarrierTransformActors[0],rv)||sim.releaseNativeCarrierLoad(rv,lv,carry)!=Sim::AttachmentPrepared)throw std::runtime_error("Surviving held host failed release after charge expiry");}else if(sim.actors.valid(sim.nativeCarrierLoad)||sim.carrier.attached)throw std::runtime_error("Destroyed held host stranded rig load ownership");for(int tick=0;tick<3;tick++)f.frame();matrix<<d.kind<<','<<d.variant<<','<<d.era<<','<<d.model<<','<<phase<<",PASS,"<<quote(stage)<<','<<quote(witness)<<'\n';++passed;continue;}
    stage="native magnet release";if(!sim.nativePhysicalRootVelocity(sim.nativeCarrierTransformActors[0],rv)||sim.releaseNativeCarrierLoad(rv,lv,carry)!=Sim::AttachmentPrepared)throw std::runtime_error("Native release refused charged component");
    for(int tick=0;tick<3;tick++){f.frame();f.children(target,shots);}
   }
   stage="nonlethal selected damage";sim.sidebarInspection.current=target;auto services=sim.nativeSharedBodyDamageServices(*sim.nativeResources,sim.sidebarDamageServices(sim.nativeBodyDamageServices));DamagePacket packet{};packet[0]=32;
   if(sim.damageNativeComponentPresented(target,packet,services.component,services.death)!=Sim::PacketDamageHandled)throw std::runtime_error("Selected charged component damage refused");
   stage="host lethal damage";sim.level.components.pieces[body].health.value=1;bool lethal=false;const auto* host=sim.nativeBodyContactPose(target);if(!host)throw std::runtime_error("Charged host lost health pose");for(int channel=0;channel<7;channel++){packet={};packet[channel]=256;auto preview=sim.level.components.pieces[body].health;auto probe=packet;applyHealthDamage(preview,host->flags,false,probe);if(preview.value<0){lethal=true;break;}}if(!lethal)throw std::runtime_error("No ordinary native damage channel can destroy this catalogue part");
   if(sim.damageNativeComponentPresented(target,packet,services.component,services.death)!=Sim::PacketDamageHandled)throw std::runtime_error("Charged host death packet refused");
   if(phase==9){stage="charged dead-host UID reused by real tank construction";for(int tick=0;tick<8&&sim.actors.valid(target);tick++)sim.step();if(sim.actors.valid(target)||sim.actors.freeHead!=target.slot)throw std::runtime_error("Real constructor cannot yet reuse the departed host UID");const int group=sim.constructTankTemplate(0,sim.playerCarrier.owner);if(group<0)throw std::runtime_error("Original replacement tank constructor refused");const auto replacement=sim.actorOwners.wrapper(group);if(replacement.slot!=target.slot||replacement.generation==target.generation||sim.actors.valid(target))throw std::runtime_error("Replacement tank did not exercise old raw UID reuse");const int root=sim.level.components.stacks[group].front();const ContactVector point{85,sim.physics.world.height(85,67)/65536.0+12,67};sim.physics.translate(group,point-sim.physics.position(root));if(!sim.publishNativeTankTemplatePlacement(group))throw std::runtime_error("Replacement native tank placement refused");}
   stage="host/charge ordinary retirement";for(int tick=0;tick<512&&(sim.actors.valid(target)||sim.actors.valid(shots[0])||sim.actors.valid(shots[1]));tick++)sim.step();
   if(sim.actors.valid(target)||sim.actors.valid(shots[0])||sim.actors.valid(shots[1]))throw std::runtime_error("Marked host/charges retained beyond normal cleanup window host="+std::to_string(sim.actors.valid(target))+" charge0="+std::to_string(sim.actors.valid(shots[0]))+" charge1="+std::to_string(sim.actors.valid(shots[1]))+" hp="+std::to_string(sim.level.components.pieces[body].health.value)+" state="+std::to_string(sim.level.components.pieces[body].state)+" flags="+std::to_string(host->flags));
   matrix<<d.kind<<','<<d.variant<<','<<d.era<<','<<d.model<<','<<phase<<",PASS,"<<quote(stage)<<','<<quote(witness)<<'\n';++passed;
  }catch(const std::exception& error){++failed;matrix<<d.kind<<','<<d.variant<<','<<d.era<<','<<d.model<<','<<phase<<",FAIL,"<<quote(stage)<<','<<quote(error.what())<<'\n';std::cout<<"Sticky part failure "<<d.kind<<':'<<d.variant<<':'<<d.era<<':'<<d.model<<" stage="<<stage<<" error="<<error.what()<<std::endl;}
  matrix.flush();
 }
 std::cout<<"Complete sticky catalogue phase="<<phase<<" passed="<<passed<<" failed="<<failed<<" total="<<entries.size()<<std::endl;if(!passed&&!failed)throw std::runtime_error("Sticky matrix filter matched no actual catalogue entry");if(failed)throw std::runtime_error("Sticky component matrix has unresolved cases");
}

