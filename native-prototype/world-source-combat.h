#pragma once
struct SourceWeapon {
 std::array<uint8_t,24> raw{};std::array<uint8_t,48> program{};
 int minimum=0,maximum=0,tolerance=0,turn=0,elevation=0;
 int frames()const{return program[44];}int flags()const{return raw[21];}
};
struct SourceProjectileType {int mass=0,model=-1,mesh=-1;uint32_t set=0,clear=0;uint16_t physics=0;uint8_t variant=0;std::array<int,6> bounds{};};
struct SourceCombatData {std::array<SourceWeapon,80> weapons;std::array<SourceProjectileType,61> types;};
struct WeaponModelAnimations {
 std::array<ModelEffectProgram,2> programs;std::array<std::vector<int>,2> frames;PartMeshes meshes;
};
WeaponModelAnimations decodeWeaponModels(const std::vector<uint8_t>& b){
 constexpr size_t start=20+2*12+21*12;if(b.size()<start+20||b.size()>2*1024*1024||std::memcmp(b.data(),"TNWM",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=2||le32(b.data()+12)!=20||le32(b.data()+16)!=b.size()-start)throw std::runtime_error("Invalid weapon model sequences");WeaponModelAnimations out;out.meshes=decodePartMeshes(std::vector<uint8_t>(b.begin()+start,b.end()),20);size_t at=20;
 for(int i=0;i<2;i++){auto& p=out.programs[i];p.selector=int(le32(b.data()+at));p.flags=int(le32(b.data()+at+4));const int count=int(le32(b.data()+at+8));at+=12;if(p.selector!=(i?14:9)||p.flags!=(i?12:30)||count!=(i?6:15))throw std::runtime_error("Mixed weapon model program");for(int frame=0;frame<count;frame++,at+=12){const int model=int(le32(b.data()+at)),dwell=int(le32(b.data()+at+4)),mesh=int(le32(b.data()+at+8)),expected=i?43+frame:frame<11?20+frame:frame<14?frame+6:20;if(model!=expected||dwell!=(!i&&frame==10?60:1)||mesh<0||mesh>=20||out.meshes.parts[mesh].model!=model)throw std::runtime_error("Mixed weapon model frame");p.frames.push_back({model,dwell});out.frames[i].push_back(mesh);}}
 if(at!=start)throw std::runtime_error("Invalid weapon model sequence span");return out;
}
// 4430c0 binds weapon callbacks, not projectile IDs. Weapon19's 420160
// callback creates invisible type14 through4a12f0 with shared ignition and visuals.
struct SourceWeaponRecipe {
 int projectile=-1;bool ready=false;
 static SourceWeaponRecipe lookup(int weapon){switch(weapon){case 2:return {2,true};case 8:return {8,true};case 19:return {14,true};default:return {};}}
};
std::vector<uint8_t> sourceCombatBytes(const char* suffix){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-source-combat"+suffix,std::ios::binary);if(!f)throw std::runtime_error("Missing original source combat companion; run prepare-source-combat.cjs");return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});}
SourceCombatData decodeSourceCombat(const std::vector<uint8_t>& b){
 if(b.size()!=6889||std::memcmp(b.data(),"TNWC",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=80||le32(b.data()+12)!=61||le32(b.data()+16)!=72||le32(b.data()+20)!=17||le32(b.data()+24)!=2)throw std::runtime_error("Invalid original source combat data");SourceCombatData out;
 auto word=[](const uint8_t* p){return int(uint16_t(p[0])|(uint16_t(p[1])<<8));};
 for(size_t i=0;i<80;i++){const auto p=b.data()+28+i*72;auto& w=out.weapons[i];std::copy_n(p,24,w.raw.begin());std::copy_n(p+24,48,w.program.begin());w.minimum=int32_t(le32(p));w.maximum=int32_t(le32(p+4));w.tolerance=word(p+8);w.turn=word(p+10);w.elevation=word(p+12);}
 for(size_t i=0;i<61;i++){const auto p=b.data()+28+80*72+i*17;auto& t=out.types[i];t.mass=int32_t(le32(p));t.set=le32(p+4);t.clear=le32(p+8);t.physics=uint16_t(word(p+12));t.variant=p[14];t.model=word(p+15);}
 for(int i=0;i<2;i++){const auto p=b.data()+28+80*72+61*17+i*32;const int type=int(le32(p));if(type!=(i?8:2)||int(le32(p+4))!=i)throw std::runtime_error("Mixed source projectile visual binding");auto& t=out.types[type];t.mesh=i;for(int a=0;a<6;a++)t.bounds[a]=int32_t(le32(p+8+a*4));for(int a=0;a<6;a+=2)if(t.bounds[a]>=t.bounds[a+1]||std::abs(int64_t(t.bounds[a]))>65536||std::abs(int64_t(t.bounds[a+1]))>65536)throw std::runtime_error("Invalid original projectile bounds");}
 // 4a1330 gives invisible type14 its collision extent after allocation.
 auto& flame=out.types[14];if(flame.mass!=655||flame.model!=0xffff||flame.physics!=1||flame.variant!=4||flame.set!=0x200000||flame.clear!=0x8040)throw std::runtime_error("Mixed source ignition projectile descriptor");flame.bounds={-65536,65536,-6553,6553,-65536,65536};
 const auto& flameWeapon=out.weapons[19];if(flameWeapon.minimum!=0||flameWeapon.maximum!=7*65536||flameWeapon.tolerance!=341||flameWeapon.turn!=341||flameWeapon.elevation!=341||flameWeapon.flags()!=17||flameWeapon.raw[22]!=12||flameWeapon.raw[23]!=4||flameWeapon.frames()!=2||flameWeapon.program[0]!=1||flameWeapon.program[1]!=5||flameWeapon.program[2]!=0||flameWeapon.program[3]!=35)throw std::runtime_error("Mixed original weapon19 scheduling descriptor");
 for(int variant:{2,8}){const auto& w=out.weapons[variant];if(w.frames()!=3||w.minimum!=(variant==2?6:0)*65536||w.maximum!=(variant==2?14:7)*65536||w.turn<=0||w.turn>=2048)throw std::runtime_error("Mixed supported weapon data");}return out;
}
// 441e10/441bb0: frame-transition updates do not also decrement/fire.
struct SourceWeaponClock {
 int frame=0,remaining=0,progress=0,rate=65536;bool firing=false;
 struct Events {int shots=0;bool cycleSound=false,started=false;};
 Events step(const SourceWeapon& w,bool ready,bool targetActive){
  Events out;if(!firing&&ready){firing=true;frame=0;remaining=w.program[1];out.started=true;}if(!firing)return out;
  out.cycleSound=(w.flags()&1)&&frame==0&&remaining==w.program[1];progress+=rate;
  while(progress>65535){progress-=65536;if(!targetActive){const int last=w.frames()-1;if(w.program[last*2])remaining=0;else if(w.program[frame*2])remaining=w.program[last*2+1];frame=last;}
   if(!remaining){if(frame<w.frames()-1){++frame;remaining=w.program[frame*2+1];}else{frame=0;firing=false;}}
   else{--remaining;if(w.program[frame*2])++out.shots;}
  }return out;
 }
};
//442240 uses independently rounded horizontal squares;41fe00 uses quantized
// lengths, a truncated dot product and the original128-entry acos table.
struct SourceWeaponAim {
 static int32_t rounded(float n){if(!std::isfinite(n)||double(n)<-2147483648.0||double(n)>2147483647.0)return INT32_MIN;return int32_t(std::nearbyint(n));}
 static uint32_t root(uint32_t n){uint32_t out=0,bit=0x40000000;for(int i=0;i<16;i++){const uint32_t trial=out+bit;out>>=1;if(trial<=n){n-=trial;out+=bit;}bit>>=2;}return out;}
 static int range(ContactVector delta){const double x=std::round(delta.x*65536),z=std::round(delta.z*65536);const int sx=rounded(float(x*x/65536.0)),sz=rounded(float(z*z/65536.0));if(sx<0||sz<0)return INT32_MAX;return int(root(uint32_t(sx)+uint32_t(sz))*256);}
 static int angle(const PartMeshes& meshes,const std::array<int32_t,3>& a,const std::array<int32_t,3>& b){auto length=[](const auto& v){return ContactPhysics::componentDistance({v[0]/65536.0,v[1]/65536.0,v[2]/65536.0});};const int first=length(a),second=length(b),denominator=rounded(float(static_cast<long double>(float(first))*second/65536));if(denominator<=0)return 4096;long double product=0;for(int i=0;i<3;i++)product+=static_cast<long double>(a[i])*b[i];product=std::trunc(product/65536);if(product<INT32_MIN||product>INT32_MAX)return 4096;const int cosine=rounded(float(product*65536/denominator));if(cosine==INT32_MIN)return 4096;const int clamped=std::clamp(cosine,-65536,65536),index=int(std::abs(int64_t(clamped))*127/65536),value=meshes.atan[128+index];return clamped<0?2048-value:value;}
 static bool elevation(const PartMeshes& meshes,ContactVector delta,int forwardY,int maximum){if(delta.y<=0)return true;const std::array<int32_t,3> a{{int32_t(std::llround(delta.x*65536)),int32_t(std::llround(delta.y*65536)),int32_t(std::llround(delta.z*65536))}},b{{a[0],forwardY,a[2]}};const int value=angle(meshes,a,b);return value!=4096&&value<=maximum;}
};
struct SourceCombat {
 struct Attack {int target=-1,wrapper=-1;SourceWeaponClock clock;bool actor=false;};
 struct Shot {bool active=false;ProjectilePayload payload;ContactVector position,velocity;int life=0,pitch=0,yaw=0,roll=0,sprite=-1;};
 ContactPhysics& physics;TankDrive& drive;Components& components;PartMeshes& meshes;SourceCombatData data;
 const ProjectileCatalog& catalog;const std::array<int,5120>& sine;std::vector<Attack> attacks;std::array<Shot,256> shots;
 WeaponModelAnimations weaponModels;std::vector<ModelAnimationClock> modelClocks;
 std::function<bool(int)> eligible,actorEligible;std::function<ProjectilePayload(int,int)> payload;std::function<bool(const ProjectilePayload&,int)> impact;std::function<void(int)> flameEffects;
 static constexpr int SceneTargetBase=65536;
 std::function<bool(int)> sceneTargetable;std::function<ContactVector(int)> sceneTargetPosition;std::function<bool(const ProjectilePayload&,const ContactObstacle&)> sceneImpact;
 bool hasTarget(int id)const{return id>=SceneTargetBase?sceneTargetable&&sceneTargetable(id-SceneTargetBase):id>=0&&id<int(components.pieces.size());}
 ContactVector targetPosition(int id)const{return id>=SceneTargetBase?sceneTargetPosition(id-SceneTargetBase):physics.position(id);}
 int fired=0,hits=0,expired=0;std::string status="Select a tank; Ctrl-click a supported target to attack";
 SourceCombat(ContactPhysics& p,TankDrive& d,PartMeshes& m,Scenery& scene,const ProjectileCatalog& c,const std::array<int,5120>& table):physics(p),drive(d),components(p.c),meshes(m),data(decodeSourceCombat(sourceCombatBytes(".bin"))),catalog(c),sine(table){const int base=appendPartMeshBank(meshes,decodePartMeshes(sourceCombatBytes("-meshes.bin"),2));for(int type:{2,8}){data.types[type].mesh+=base;if(meshes.parts[data.types[type].mesh].model!=data.types[type].model)throw std::runtime_error("Mixed source projectile model bank");}for(auto& s:shots){s.sprite=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});components.artwork.sprites.resize(scene.sprites.size());components.artwork.sprites[s.sprite]=scene.sprites.back();}installWeaponModels();}
 void installWeaponModels(){weaponModels=decodeWeaponModels(sourceCombatBytes("-weapon-models.bin"));const int base=appendPartMeshBank(meshes,std::move(weaponModels.meshes));for(auto& frames:weaponModels.frames)for(auto& mesh:frames)mesh+=base;}
 void resetWeaponModel(int id){if(id<0||id>=int(modelClocks.size())||modelClocks[id].program<0)return;modelClocks[id]={};if(id<int(components.visualMeshes.size()))components.visualMeshes[id]=-1;}
 bool startWeaponModel(int id,int selector){for(int i=0;i<2;i++)if(weaponModels.programs[i].selector==selector){modelClocks.resize(components.pieces.size());modelClocks[id].start(i,weaponModels.programs[i]);components.visualMeshes[id]=weaponModels.frames[i][0];return true;}return false;}
 void stepWeaponModels(){modelClocks.resize(components.pieces.size());for(int id=0;id<int(modelClocks.size());id++){auto& clock=modelClocks[id];if(clock.program<0)continue;if(!components.pieces[id].active||components.pieces[id].kind!=2){resetWeaponModel(id);continue;}clock.step(weaponModels.programs[clock.program]);components.visualMeshes[id]=weaponModels.frames[clock.program][clock.frame];}}
 static double quant(double v){return std::trunc(v*65536)/65536.0;}
 static ContactVector quant(ContactVector p){return {quant(p.x),quant(p.y),quant(p.z)};}
 static int degrees(int angle){const int a=((angle&4095)*360+180)>>12;return a>180?a-360:a;}
 int targetMember(int group)const{if(group<0||group>=int(components.stacks.size())||components.stacks[group].empty())return -1;const auto& members=components.stacks[group];for(int kind:{2,1}){int best=-1,health=1025;for(int id:members){const auto& p=components.pieces[id];if(p.active&&p.kind==kind&&p.health.value<health){best=id;health=p.health.value;}}if(best>=0)return best;}for(int kind:{0,3})for(int id:members)if(components.pieces[id].active&&components.pieces[id].kind==kind)return id;return -1;}
 bool targetable(int id)const{if(id>=SceneTargetBase)return sceneTargetable&&sceneTargetable(id-SceneTargetBase);return id>=0&&id<int(components.pieces.size())&&components.pieces[id].active&&components.pieces[id].health.known&&!physics.protectedParts[id]&&(components.pieces[id].entityType==0||components.pieces[id].entityType==9);}
 bool command(int group,int target,bool actor=false){const auto& admission=actor?actorEligible:eligible;if(!admission||!admission(group)||!targetable(target)||(target<SceneTargetBase&&components.pieces[target].group==group))return false;attacks.resize(components.pieces.size());bool accepted=false;const int targetGroup=target<SceneTargetBase?components.pieces[target].group:-1;for(int id:components.stacks[group]){const auto& w=components.pieces[id];if(w.kind!=2||!SourceWeaponRecipe::lookup(w.variant).ready)continue;attacks[id].actor=actor;attacks[id].target=target;attacks[id].wrapper=targetGroup>=0&&components.stacks[targetGroup].size()>1?targetGroup:-1;accepted=true;}if(accepted){drive.orders[group]={};status="Target acquired";}return accepted;}
 void cancel(int group){if(group<0||group>=int(components.stacks.size()))return;for(int id:components.stacks[group]){if(id<int(attacks.size()))attacks[id].target=attacks[id].wrapper=-1;resetWeaponModel(id);}}
 ContactVector muzzle(int id,int type)const{const auto& p=components.pieces[id];const auto& mesh=meshes.parts.at(components.meshBindings.at(id));double minX=1e9,maxZ=-1e9;for(const auto& v:mesh.vertices){minX=std::min(minX,v.x);maxZ=std::max(maxZ,v.z);}const auto& t=data.types[type];const auto local=type==2?ContactVector{minX-t.bounds[0]/65536.0,0,0}:ContactVector{0,0,maxZ};const auto v=transformPartVector(local.x,local.y,local.z,p.pitch,(p.yaw+p.turn*256+p.spinYaw+p.localYaw)&4095,p.roll);return quant(physics.position(id)+ContactVector{v[0],v[1],v[2]});}
 // 420160/4a63c0/4a6510: part actors use the fixed sixteen-unit timer,
 // with the default projectile extent and one velocity step behind the muzzle.
 Shot flameShot(int id,int target)const{if(id<0||id>=int(components.pieces.size())||!components.pieces[id].active||components.pieces[id].variant!=19||!hasTarget(target))throw std::runtime_error("Invalid original flame shooter/target");const auto start=muzzle(id,14),delta=targetPosition(target)-start;const int distance=ContactPhysics::componentDistance(delta),limit=catalog.definitions[14].field0,speed=std::min(distance,limit);const auto unit=distance?quant(delta*(65536.0/distance)):ContactVector{};Shot s;s.active=true;s.payload=payload(id,14);s.velocity=quant(unit*(speed/65536.0));s.position=quant(start-unit-s.velocity);s.life=speed?(int((1048576.0f/float(speed))*65536.0f)+0x18000)/65536:1;return s;}
 // Original420160 continues visual allocations even when4a12f0 refuses a
 // projectile. Normal scheduling still requires the recipe readiness gate.
 bool fireFlame(int id,int target){if(id<0||id>=int(components.pieces.size())||!components.pieces[id].active||components.pieces[id].kind!=2||components.pieces[id].variant!=19||!hasTarget(target))return false;auto free=std::find_if(shots.begin(),shots.end(),[](const auto& s){return !s.active;});const bool allocated=free!=shots.end();if(allocated){auto prepared=flameShot(id,target);prepared.sprite=free->sprite;*free=prepared;++fired;}if(flameEffects)flameEffects(id);return allocated;}
 bool emit(int id,int target){const int weapon=components.pieces[id].variant;const auto recipe=SourceWeaponRecipe::lookup(weapon);if(!recipe.ready)return false;const int type=recipe.projectile;if(type==14)return fireFlame(id,target);auto free=std::find_if(shots.begin(),shots.end(),[](const auto& s){return !s.active;});if(free==shots.end())return false;const auto start=muzzle(id,type),point=targetPosition(target),delta=point-start;auto s=*free;s.active=true;s.payload=payload(id,type);s.pitch=s.yaw=s.roll=0;const int speedLimit=catalog.definitions[type].field0;
  if(type==2){auto horizontal=delta;horizontal.y=0;const int distance=ContactPhysics::componentDistance(horizontal),speed=std::min(distance,speedLimit);const double d=distance/65536.0,v=speed/65536.0;s.position=start;s.velocity=distance?quant(horizontal*(v/d)):ContactVector{};if(distance&&speed){const float time=float(distance)/float(speed);const int fixedTime=int(time*65536.0f),squared=contactMul(fixedTime,fixedTime),height=contactMul(4096,squared)+int(std::trunc(delta.y*65536));s.velocity.y=contactMul(height,speed)/double(distance);s.life=(fixedTime+0x38000)/65536;}else{s.life=1;}}
  else{const int distance=ContactPhysics::componentDistance(delta),speed=std::min(distance,speedLimit);const double d=distance/65536.0,v=speed/65536.0;const auto unit=distance?quant(delta*(1/d)):ContactVector{};s.velocity=distance?quant(delta*(v/d)):ContactVector{};s.position=quant(start-unit*(data.types[type].bounds[4]/65536.0)-s.velocity);s.life=speed?(int((float(data.weapons[weapon].maximum)/float(speed))*65536.0f)+0x18000)/65536:1;}
  *free=s;++fired;return true;
 }
 ContactBox box(const Shot& s)const{const auto& b=data.types[s.payload.type].bounds;ContactVector lo{1e9,1e9,1e9},hi{-1e9,-1e9,-1e9};for(int mask=0;mask<8;mask++){const auto p=transformPartVector(b[(mask&1)?1:0]/65536.0,b[(mask&2)?3:2]/65536.0,b[(mask&4)?5:4]/65536.0,s.pitch,s.yaw,s.roll);lo.x=std::min(lo.x,p[0]);lo.y=std::min(lo.y,p[1]);lo.z=std::min(lo.z,p[2]);hi.x=std::max(hi.x,p[0]);hi.y=std::max(hi.y,p[1]);hi.z=std::max(hi.z,p[2]);}return {s.position+(lo+hi)*.5,(hi-lo)*.5,{1,0,0},{0,0,1}};}
 void step(){
  stepWeaponModels();
  attacks.resize(components.pieces.size());for(size_t id=0;id<attacks.size();id++){auto& a=attacks[id];auto& gun=components.pieces[id];if(gun.kind!=2||!SourceWeaponRecipe::lookup(gun.variant).ready||!gun.active)continue;const auto& w=data.weapons[gun.variant];int target=a.target;if(a.wrapper>=0)target=components.stacks[a.wrapper].size()>1?targetMember(a.wrapper):-1;const bool active=targetable(target)&&(a.actor?actorEligible&&actorEligible(gun.group):eligible&&eligible(gun.group));if(!active){a.target=a.wrapper=-1;target=-1;resetWeaponModel(int(id));}
   bool ready=false;if(active){const auto delta=targetPosition(target)-physics.position(int(id));const int distance=SourceWeaponAim::range(delta);const int desired=int(std::lround(std::atan2(delta.x,delta.z)*2048/3.14159265358979323846))&4095,facing=(gun.yaw+gun.turn*256+gun.spinYaw+gun.localYaw)&4095,error=((desired-facing+6144)&4095)-2048;ready=distance>0&&distance>=w.minimum&&distance<=w.maximum&&std::abs(degrees(error))<=std::abs(degrees(w.tolerance))&&SourceWeaponAim::elevation(meshes,delta,modelEffectRotation(gun.pitch,facing,gun.roll,sine)[1][2],w.elevation);const int move=std::abs(degrees(error))<=std::abs(degrees(w.turn))?error:std::clamp(error,-w.turn,w.turn);gun.localYaw=(gun.localYaw+move)&4095;}
   const auto events=a.clock.step(w,ready,active);if(events.started&&(w.flags()&2))startWeaponModel(int(id),int(w.raw[14])|(int(w.raw[15])<<8));if(events.shots&&(w.flags()&4))startWeaponModel(int(id),int(w.raw[16])|(int(w.raw[17])<<8));const auto point=physics.position(int(id));if(events.cycleSound)worldSound(physics.sound,w.raw[23],w.raw[22],point.x,point.y,point.z);for(int shot=0;shot<events.shots;shot++){if(active)emit(int(id),target);if(!(w.flags()&1))worldSound(physics.sound,w.raw[23],w.raw[22],point.x,point.y,point.z);}
  }
  for(auto& s:shots)if(s.active){if(!s.life){s.active=false;++expired;continue;}--s.life;if(s.payload.type==2)s.velocity.y=quant(s.velocity.y-.125);const int emitter=s.payload.emitterPiece,group=emitter>=0&&emitter<int(components.pieces.size())&&components.pieces[emitter].active?components.pieces[emitter].group:-1;ContactSweep hit;for(size_t retry=0;retry<=physics.world.obstacles.size();retry++){hit=physics.worldSweep(box(s),s.velocity,group,true,true);if(!physics.activateContact(hit))break;}
   if(hit.hit){s.position=quant(s.position+s.velocity*hit.fraction);if(hit.piece>=0){if(s.payload.type==2){auto& velocity=physics.states[components.pieces[hit.piece].group].velocity;velocity.y+=s.velocity.y;physics.launch(hit.piece,velocity);}if(impact&&impact(s.payload,hit.piece))++hits;}if(hit.piece<0&&hit.obstacle&&sceneImpact&&sceneImpact(s.payload,*hit.obstacle))++hits;if(s.payload.type!=14)worldSound(physics.sound,4,0x24,s.position.x,s.position.y,s.position.z);s.active=false;}
   else{s.position=quant(s.position+s.velocity);const auto& t=data.types[s.payload.type];const int radius=std::max({std::abs(t.bounds[0]),std::abs(t.bounds[1]),std::abs(t.bounds[4]),std::abs(t.bounds[5])});const auto a=updatePartAngular(meshes,s.pitch,s.yaw,s.roll,int(s.velocity.x*65536),int(s.velocity.z*65536),radius);s.pitch=a.pitch;s.yaw=a.yaw;s.roll=a.roll;}
  }
  physics.flushRemovals();
 }
 std::vector<std::pair<double,SceneryInstance>> instances(Scenery& scene){std::vector<std::pair<double,SceneryInstance>> out;for(const auto& s:shots)if(s.active&&data.types[s.payload.type].mesh>=0){auto im=rasterPartMesh(meshes,data.types[s.payload.type].mesh,s.pitch,s.yaw,s.roll);scene.sprites[s.sprite]=im.sprite;components.artwork.sprites[s.sprite]=im.sprite;out.push_back({(s.position.x+s.position.z)*156+s.position.y*128,{im.x+int(std::floor((s.position.x-s.position.z)*24+(components.dimension-1)*24+48)),im.y+int(std::floor((s.position.x+s.position.z)*12+234-s.position.y*(6*7.9289566e-05*65536))),s.sprite}});}return out;}
};
