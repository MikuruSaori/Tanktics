#pragma once
// Original reviewed Stoneage/Medieval/Industrial mesh sequences and parent offsets.
PartMeshes loadBirdMeshes(int era=0){if(era<0||era>3)throw std::runtime_error("Unreviewed flying-body artwork era");std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/"+(era==3?"shared-future":era==2?"shared-industrial":era?"shared-medieval":"training1")+"-bird-meshes.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing bird mesh cache; run prepare-crane.cjs");auto out=decodePartMeshes(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),era==3?2:era==2?9:14);for(int i=0;i<(era==3?2:era==2?9:14);i++)if(out.parts[i].model!=(era==3?486:era==2?348:era?200:71)+i)throw std::runtime_error("Invalid bird mesh sequence");return out;}
struct BirdMagnet {
 Crane& crane;PartMeshes meshes;int era=0;bool enabled=false,known=false,magnetOn=false;int frame=0,magnetFrame=0,yaw=0,pitch=0,roll=0;double previousX=0,previousZ=0;
 ModelAnimationClock nativeWingClock;std::weak_ptr<void> nativeStaticBodyOwner;
 std::function<std::array<int,2>()> nativeMagnetStyle;std::array<int,2> cachedMagnetStyle{{-1,-1}};
 std::function<bool(std::array<int,2>&)> nativeBodyPrefix;std::array<int,2> cachedNativeBodyPrefix{{-1,-1}};
 bool nativeClassSoundOwned=false;NativeChromeMaterial chrome;std::function<bool(PartMeshImage&)> nativeBodyImage;std::function<bool(PartRotation&)> nativeBodyMatrix;std::function<bool(std::array<int,2>&)> nativeBodyStyle;std::array<int,2> cachedNativeBodyStyle{};std::function<bool(std::array<int32_t,3>&)> nativeBodyPosition;PartRotation cachedNativeBodyMatrix{};bool cachedNativeBodyMatrixKnown=false;std::function<bool(PartRotation&)> nativeMagnetMatrix;
 bool nativeBankPending=false,nativeWingRatePending=false;int nativeWingRate=1;std::array<int32_t,3> nativeBankVelocity{};
 std::array<int,2> slots{};std::array<PartMeshImage,2> images;std::array<int,5> cached{-1,-1,-1,-1,-1};
 std::function<bool(PartMeshImage&,MagnetStreaks::Point&)> nativeStreakImage;std::function<std::array<int,4>()> nativeStreakViewport;std::array<int,4> streakViewport{};
 int streakSlot=-1;uint64_t streakRevision=UINT64_MAX;PartMeshImage streakImage;MagnetStreaks::Point streakOrigin{};
 BirdMagnet(Crane& c,PartMeshes source,int style=0):crane(c),meshes(std::move(source)),era(style){if(era<0||era>3)throw std::runtime_error("Unreviewed flying-body style");}
 int nominalMesh()const{return era?1:2;}
 int nominalModel()const{return era==3?487:era==2?349:era?201:73;}
 int firstModel()const{return era==3?487:era==2?349:era?201:72;}
 int modelSelector()const{return era==3?255:era==2?0x2000:era?0x1000:0;}
 int frameCount()const{return era==3?1:era==2?8:13;}
 //49b740/49bae0 share49b780 with different rate thresholds.49bb20
 //only calls49b780; Industrial preserves its existing graphic rate.
 int nativeAnimationRate(int speed)const{return era==2?nativeWingRate:era?(speed<0x4ccc?1:speed<=0x7fff?2:3):(speed<0x6666?1:speed<=0xb332?2:3);}
 int renderRate(double speed)const{return era==2?nativeWingRate:era?(speed<0x4ccc/65536.0?1:speed<=0x7fff/65536.0?2:3):rate(speed);}
 void install(Scenery& scene){for(int i=0;i<2;i++){slots[i]=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});}streakSlot=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});enabled=true;reset();}
 void reset(){nativeClassSoundOwned=false;nativeWingClock={};nativeWingRatePending=false;nativeWingRate=1;nativeBankPending=false;nativeBankVelocity={};known=magnetOn=false;frame=magnetFrame=yaw=pitch=roll=0;cached={-1,-1,-1,-1,-1};cachedMagnetStyle={-1,-1};streakRevision=UINT64_MAX;}
 static PartVector magnetScale(int frame){constexpr int coefficients[7][3]={{65536,65536,65536},{72089,65536,52428},{65536,65536,65536},{58982,65536,78643},{65536,65536,65536},{63897,67174,63897},{62259,68812,62259}};return {coefficients[frame%7][0]/65536.0,coefficients[frame%7][1]/65536.0,coefficients[frame%7][2]/65536.0};}
 static int rate(double speed){return speed<0x6666/65536.0?1:speed<=0xb332/65536.0?2:3;}
 static int approach(int current,int target){return (current+int(std::floor(partAngularSigned(target-current)/4.0)))&4095;}
 //49b650/49b740/49b780: independent bird root banking, after rig linkage.
 void queueNativeBank(std::array<int32_t,3> velocity){velocity[1]=0;nativeBankVelocity=velocity;nativeBankPending=true;}
 static int nativeDegrees(int angle){return (((angle&4095)*360)+180)>>12;}
 static int nativeDelta(int delta){if(delta<0)delta+=360;if(delta>=180)delta-=360;return delta;}
 static int nativeAngle(int degrees){return ((int64_t(degrees)*4096/360)&4095)-(degrees<0?1:0);}
 static int nativePitchAngle(int degrees){const int multiplier=int(std::nearbyint(745654.0625f));const float scaled=float(double(multiplier)*double(float(degrees))/65536.0);const int value=int(std::nearbyint(scaled));return ((value/65536)&4095)-(degrees<0?1:0);}
 struct NativeBankPose {int speed=0,yaw=0,pitch=0,roll=0;};
 NativeBankPose planNativeBank(std::array<int32_t,3> velocity,int yaw,int pitch,int roll)const{
  velocity[1]=0;const int speed=ContactPhysics::forceLength({velocity[0]/65536.0,0,velocity[2]/65536.0});int target=yaw;
  if(speed){const int ratio=int(std::nearbyint(float(double(float(velocity[2]))/double(float(speed))*65536.0)));const int scaled=int(std::nearbyint(float(double(std::abs(int64_t(ratio)))*127.0)));const int index=scaled/65536;const int angle=meshes.atan.at(128+index);const int cosine=ratio<0?2048-angle:angle;target=(velocity[0]<1?-cosine:cosine)&4095;}
  if(target!=4096){const int oldYaw=nativeDegrees(yaw),turn=nativeDelta(nativeDegrees(target)-oldYaw),oldPitch=nativeDegrees(pitch),oldRoll=nativeDegrees(roll);const int desiredPitch=int32_t(uint32_t(speed)<<6);pitch=partAngularSigned(nativePitchAngle((nativeDelta(desiredPitch-oldPitch)>>2)+oldPitch));roll=partAngularSigned(nativeAngle((nativeDelta((-turn>>1)-oldRoll)>>2)+oldRoll));yaw=nativeAngle((turn>>2)+oldYaw)&4095;}
  return {speed,yaw,pitch,roll};
 }
 NativeBankPose planNativeBank(std::array<int32_t,3> velocity)const{return planNativeBank(velocity,yaw,pitch,roll);}
 int nativeBank(std::array<int32_t,3> velocity){const auto pose=planNativeBank(velocity);yaw=pose.yaw;pitch=pose.pitch;roll=pose.roll;return pose.speed;}
 void stepMagnet(){const bool on=crane.magnetEnabled();if(on)magnetFrame=magnetOn?(magnetFrame+1)%7:0;else magnetFrame=0;magnetOn=on;}
 //49bb30: static Future body spins independently; signed source velocity
 //and shared root-phase sine determine the first/X angle.49be40 still links rig yaw+400.
 NativeBankPose planNativeFutureBank(const std::array<int32_t,3>& velocity,const std::array<int,5120>& sine,uint32_t phase,int oldYaw,int oldRoll)const{const auto magnitude=[](int32_t value){return value<0?0u-uint32_t(value):uint32_t(value);};const int32_t speed=int32_t((magnitude(velocity[0])+magnitude(velocity[2]))<<3);const float wave=float(static_cast<long double>(sine[phase&4095u])*float(speed)/65536.0L);const int amount=int(std::nearbyint(wave));return {speed,int16_t(uint16_t(oldYaw)+0xaau),int16_t(nativePitchAngle(amount)),oldRoll};}
 void futureBank(const std::array<int32_t,3>& velocity,const std::array<int,5120>& sine,uint32_t phase){const auto next=planNativeFutureBank(velocity,sine,phase,yaw,roll);yaw=next.yaw;pitch=next.pitch;roll=next.roll;frame=0;}
 void step(const std::array<int,5120>* sine=nullptr,uint32_t phase=0){
  if(era==3){if(nativeBodyMatrix){if(enabled&&(crane.visible||crane.held>=0))stepMagnet();return;}if(!enabled)return;if(!sine)throw std::runtime_error("Missing original Future flying phase");const auto& v=crane.motion.velocity;const std::array<int32_t,3> velocity=nativeBankPending?nativeBankVelocity:std::array<int32_t,3>{int32_t(v.x*65536),0,int32_t(v.z*65536)};futureBank(velocity,*sine,phase);nativeBankPending=false;if(crane.visible||crane.held>=0)stepMagnet();return;}
  if(!nativeWingClock.nativeOwner.expired()){if(enabled&&(crane.visible||crane.held>=0))stepMagnet();return;}
  if(!enabled){nativeBankPending=false;return;}if(!crane.visible&&crane.held<0){known=false;nativeBankPending=false;return;}
  const double dx=known?crane.x-previousX:0,dz=known?crane.z-previousZ:0,speed=std::hypot(dx,dz);previousX=crane.x;previousZ=crane.z;known=true;
  //41e450 advances original looping poses; Industrial has eight, earlier eras thirteen.
  const bool native=nativeBankPending;const int previousRate=nativeWingRate;const bool originalCadence=native||nativeWingRatePending;const int nativeSpeed=native?nativeBank(nativeBankVelocity):0;nativeBankPending=false;nativeWingRatePending=native;nativeWingRate=native?nativeAnimationRate(nativeSpeed):renderRate(speed);/*425bf0 advances graphics before the root writes next wing rate.*/frame=(frame+(originalCadence?previousRate:renderRate(speed)))%frameCount();stepMagnet();
  if(native)return;
  if(speed>1.0/65536){const int target=int(std::lround(std::atan2(dx,dz)*2048/3.14159265358979323846))&4095;const int error=partAngularSigned(target-yaw);roll=partAngularSigned(approach(roll,-error/2));yaw=approach(yaw,target);}
  else roll=partAngularSigned(approach(roll,0));
  // 49b780 banks the bird, not its parent carrier/load. Pointer displacement is
  // only a visual velocity estimate until the original crane drive is ported.
  pitch=partAngularSigned(approach(pitch,int(std::min(speed,1.0)*64*4096/360)));
 }
 double bodyY()const{double minY=1e20;for(const auto& v:meshes.parts[nominalMesh()].vertices)minY=std::min(minY,v.y);return crane.y+crane.art.maxY/65536.0-minY;}
 void shadow(const std::vector<uint32_t>& palette,double x,double z,int cameraX,int cameraY,void* pixels,int pitch)const{if(enabled&&(crane.visible||crane.held>=0)&&crane.physics)carrierShadowFrame(crane.physics->world,meshes.parts.at(nominalMesh()),palette,x,z,yaw,cameraX,cameraY,pixels,pitch);}
 void update(Scenery& scene){if(!enabled||(!crane.visible&&crane.held<0))return;const auto viewport=nativeStreakViewport?nativeStreakViewport():std::array<int,4>{};if(streakRevision!=crane.magnetStreaks.revision||viewport!=streakViewport){streakRevision=crane.magnetStreaks.revision;streakViewport=viewport;if(!crane.magnetStreaks.strips.empty()){if(nativeStreakImage){if(!nativeStreakImage(streakImage,streakOrigin))throw std::runtime_error("Unresolved native magnet triangle image");}else{const auto geometry=crane.magnetStreaks.mesh(streakOrigin);const std::array<int,4> localViewport{-512,-512,512,512};streakImage=rasterPartMeshGeometry(meshes,geometry,0,0,0,{1,1,1},false,1024,nullptr,0,-std::numeric_limits<double>::infinity(),nullptr,&localViewport);streakImage.sprite.paletteBlend=&magnetStreakBlend();}scene.sprites.at(streakSlot)=streakImage.sprite;}}const std::array<int,5> key{frame,pitch,yaw,roll,crane.magnetEnabled()?magnetFrame+1:0};const auto style=nativeMagnetStyle?nativeMagnetStyle():std::array<int,2>{};PartRotation bodyMatrix{};const bool nativeBody=bool(nativeBodyMatrix);if(nativeBody&&!nativeBodyMatrix(bodyMatrix))throw std::runtime_error("Native flying body matrix unavailable");std::array<int,2> bodyStyle{};if(nativeBodyStyle&&!nativeBodyStyle(bodyStyle))throw std::runtime_error("Native flying body feedback style unavailable");std::array<int,2> prefix{{-1,0}};if(nativeBodyPrefix&&!nativeBodyPrefix(prefix))throw std::runtime_error("Native flying body prefix unavailable");if(key==cached&&prefix==cachedNativeBodyPrefix&&style==cachedMagnetStyle&&bodyStyle==cachedNativeBodyStyle&&nativeBody==cachedNativeBodyMatrixKnown&&(!nativeBody||bodyMatrix==cachedNativeBodyMatrix))return;cachedNativeBodyPrefix=prefix;cachedNativeBodyStyle=bodyStyle;cachedNativeBodyMatrixKnown=nativeBody;cachedNativeBodyMatrix=bodyMatrix;cached=key;cachedMagnetStyle=style;if(era==3){PartRotation matrix;if(!nativeMagnetMatrix||!nativeMagnetMatrix(matrix))throw std::runtime_error("Unresolved original Future magnet matrix");images[0]=rasterPartMesh(meshes,0,0,0,0,{1,1,1},false,256,&matrix);}else images[0]=rasterPartMesh(meshes,0,0,(yaw+2048)&4095,0,crane.magnetEnabled()?magnetScale(magnetFrame):PartVector{1,1,1});if(style[0]||style[1]){PartRotation matrix;if(era==3){if(!nativeMagnetMatrix||!nativeMagnetMatrix(matrix))throw std::runtime_error("Missing original magnet shade matrix");}else matrix=modelEffectRotation(0,(yaw+2048)&4095,0,nativeLightingSine());const auto scale=era==3||!crane.magnetEnabled()?PartVector{1,1,1}:magnetScale(magnetFrame);auto lighting=matrix;const double scales[]{scale.x,scale.y,scale.z};for(int row=0;row<3;row++)for(int column=0;column<3;column++)lighting[row][column]=int32_t(lighting[row][column]*scales[column]);const auto& shading=sharedNativeMeshShading();const auto geometry=nativeLitPartMesh(shading,meshes.parts[0],lighting,uint8_t(style[0]),style[1],16);images[0]=rasterPartMeshGeometry(meshes,geometry,0,0,0,scale,false,256,&matrix,0,-std::numeric_limits<double>::infinity(),nullptr,nullptr,&shading.banks);}if(era==3){if(!nativeBodyImage||!nativeBodyImage(images[1]))throw std::runtime_error("Unresolved original Future chrome body");}else{auto bodyGeometry=meshes.parts.at(frame+1);if(prefix[1]<0||prefix[1]>int(bodyGeometry.faces.size()))throw std::runtime_error("Native flying prefix exceeds current model");if(prefix[0]>=0)for(int i=0;i<prefix[1];i++)bodyGeometry.faces[i].color=prefix[0];images[1]=nativeBody?rasterPartMeshGeometry(meshes,bodyGeometry,0,0,0,{1,1,1},false,256,&bodyMatrix):rasterPartMesh(meshes,frame+1,pitch,yaw,roll,{1,1,1},true);if(bodyStyle[0]||bodyStyle[1]){if(!nativeBody)throw std::runtime_error("Missing source flying body feedback matrix");const auto& shading=sharedNativeMeshShading();const auto geometry=nativeLitPartMesh(shading,bodyGeometry,bodyMatrix,uint8_t(bodyStyle[0]),bodyStyle[1],16);images[1]=rasterPartMeshGeometry(meshes,geometry,0,0,0,{1,1,1},false,256,&bodyMatrix,0,-std::numeric_limits<double>::infinity(),nullptr,nullptr,&shading.banks);}}for(int i=0;i<2;i++)scene.sprites.at(slots[i])=images[i].sprite;}
 std::vector<std::pair<double,SceneryInstance>> instances()const{
  if(!enabled||(!crane.visible&&crane.held<0))return {};std::vector<std::pair<double,SceneryInstance>> out;
  for(int i=0;i<2;i++){double x=crane.x,y=i?bodyY():crane.y,z=crane.z;if(i&&nativeBodyPosition){std::array<int32_t,3> at;if(!nativeBodyPosition(at))throw std::runtime_error("Native flying body center unavailable");x=at[0]/65536.0;y=at[1]/65536.0;z=at[2]/65536.0;}const int px=int(std::lround((x-z)*24+(crane.c.dimension-1)*24+48)),py=int(std::lround((x+z)*12+234-y*(6*7.9289566e-05*65536)));out.push_back({(x+z)*156+y*128,{px+images[i].x,py+images[i].y,slots[i]}});}if(!crane.magnetStreaks.strips.empty()&&streakRevision==crane.magnetStreaks.revision){const double x=streakOrigin[0]/65536.0,y=streakOrigin[1]/65536.0,z=streakOrigin[2]/65536.0;out.push_back({(x+z)*156+y*128,{int(std::floor((x-z)*24+(crane.c.dimension-1)*24+48))+streakImage.x,int(std::floor((x+z)*12+234-y*(6*7.9289566e-05*65536)))+streakImage.y,streakSlot}});}return out;
 }
};
void industrialCraneArtworkTests(const World& world,const Crane& original){
 int checks=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto crane=original;crane.art=loadCrane(world,2);BirdMagnet bird(crane,loadBirdMeshes(2),2);Scenery scene;bird.install(scene);crane.visible=true;crane.held=-1;crane.x=crane.z=20;
 check(crane.art.mass==65536&&crane.art.bounds==std::array<int,6>{-27136,26880,-50176,0,-6656,5888},"Industrial magnet preserves original mass and saved constructor bounds");
 check(bird.nominalModel()==349&&bird.firstModel()==349&&bird.modelSelector()==0x2000&&bird.frameCount()==8&&bird.meshes.parts.size()==9,"Industrial carrier binds original348 magnet and eight349..356 poses");
 for(int frame=0;frame<24;++frame){bird.queueNativeBank({0x8000,0,0x8000});bird.step();check(bird.frame==(frame+1)%8&&bird.nativeWingRate==1,"Original49bb20 banks without changing Industrial animation rate");bird.update(scene);check(bird.images[1].sprite.width>1&&bird.images[1].sprite.height>1,"Industrial carrier frame reaches ordinary mesh rasterizer");}
 bird.nativeWingRate=2;bird.queueNativeBank({0,0,0});bird.step();check(bird.nativeWingRate==2,"Industrial stationary banking also preserves prior graphic rate");
 std::cout<<checks<<" original Industrial crane artwork and banking checks passed\n";
}
void birdTests(BirdMagnet& bird){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=bird.crane;const auto saved=c;Scenery scene;bird.install(scene);c.visible=true;c.held=-1;c.x=20;c.z=20;c.y=8;
 check(BirdMagnet::rate(0)==1&&BirdMagnet::rate(0x6666/65536.0)==2&&BirdMagnet::rate(0xb332/65536.0)==2&&BirdMagnet::rate(.71)==3,"Original bird speed thresholds");
 for(int i=0;i<13;i++){bird.step();check(bird.frame==(i+1)%13,"Original thirteen-pose looping sequence");}
 check(bird.bodyY()==c.y+c.art.maxY/65536.0,"Bird feet align to magnet top");
 // Directional regressions inspect the actual transformed nose and up axes,
 // catching the former part-mode tilt that leaned backwards after a half-turn.
 for(int heading=0;heading<4096;heading+=512){
  bird.reset();bird.yaw=(heading+2048)&4095;const double angle=heading*3.14159265358979323846/2048,dx=std::sin(angle),dz=std::cos(angle);bird.step();
  for(int tick=0;tick<48;tick++){c.x+=dx*.25;c.z+=dz*.25;bird.step();}
  const auto nose=transformBirdVector(0,0,1,bird.pitch,bird.yaw,bird.roll),up=transformBirdVector(0,1,0,bird.pitch,bird.yaw,bird.roll);
  check(std::abs(partAngularSigned(bird.yaw-heading))<=4,"Bird turns toward all eight travel headings");
  check((nose[0]*dx+nose[2]*dz)/std::hypot(nose[0],nose[2])>.999,"Rendered beak faces travel direction");
  check(nose[1]<-.1&&up[0]*dx+up[2]*dz>.1,"Bird leans forward along travel at every heading");
  const int stoppedYaw=bird.yaw;for(int tick=0;tick<40;tick++)bird.step();check(bird.yaw==stoppedYaw&&std::abs(bird.pitch)<=4&&std::abs(bird.roll)<=4,"Stopped bird levels while retaining heading");
 }
 bird.reset();bird.yaw=4090;bird.step();c.z+=.25;bird.step();check(std::abs(partAngularSigned(bird.yaw))<6,"Heading wraps through zero using the short turn");
 for(int pose=0;pose<13;pose++)for(int yaw:{0,1024,2048,3072}){bird.frame=pose;bird.yaw=yaw;bird.update(scene);const auto& im=bird.images[1].sprite;check(im.width>1&&im.height>1&&std::count(im.coverage.begin(),im.coverage.end(),1)>100,"Every bird pose renders at four headings");check(bird.instances().size()==2&&bird.instances()[1].first>=bird.instances()[0].first,"Bird and magnet retain separate depth roots");}
 c.held=1;bird.step();check(bird.magnetFrame==0&&bird.magnetOn,"Magnet enable starts transform frame zero");for(int i=1;i<=14;i++){bird.step();bird.update(scene);check(bird.magnetFrame==i%7,"Seven-frame magnet transform loops");const auto im=rasterPartMesh(bird.meshes,0,0,(bird.yaw+2048)&4095,0,BirdMagnet::magnetScale(i%7));check(bird.images[0].sprite.pixels==im.sprite.pixels&&bird.images[0].sprite.coverage==im.sprite.coverage,"Magnet rendering applies original transform");}c.held=-1;bird.step();bird.update(scene);check(!bird.magnetOn&&bird.magnetFrame==0,"Release clears magnet transform animation");
 const double y=c.y;const int held=c.held;for(int i=0;i<40;i++){c.x+=.2;c.z-=.1;bird.step();}check(c.y==y&&c.held==held,"Bird banking cannot move carrier or load");
 bird.pitch=700;bird.roll=-500;bird.yaw=3900;bird.update(scene);check(bird.images[1].sprite.width<=256&&bird.images[1].sprite.height<=256,"Combined bird banking stays within raster bounds");
 c.visible=false;check(bird.instances().empty(),"Hidden pointer suppresses bird and magnet");bird.step();check(!bird.known,"Hidden pointer invalidates visual velocity");bird.reset();check(bird.frame==0&&bird.yaw==0&&!bird.known,"Bird reset clears animation and banking");
 c.visible=saved.visible;c.held=saved.held;c.x=saved.x;c.y=saved.y;c.z=saved.z;bird.enabled=false;bird.reset();std::cout<<checks<<" bird/magnet checks passed\n";
}
void birdInputTests(SDL_Window* window,SDL_Renderer* renderer,BirdMagnet& bird,Scenery& scene){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};auto& c=bird.crane;
 for(auto size:{std::array<int,2>{1280,960},{1400,700},{700,1100}}){
  check(SDL_SetWindowSize(window,size[0],size[1]),"Resize bird input fixture");SDL_SyncWindow(window);SDL_RenderClear(renderer);tanktics::present60(renderer);c.training.reset();c.reset();bird.reset();c.tutorial=false;
  c.c.updateMeshImages(scene);auto p=cranePixel(c.c,1);double cameraX=p[0]-320,cameraY=p[1]-260;float mx=-1,my=-1;bool present=false;
  auto button=[&](float x,float y){SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.windowID=SDL_GetWindowID(window);event.button.button=SDL_BUTTON_RIGHT;check(SDL_RenderCoordinatesToWindow(renderer,x,y,&event.button.x,&event.button.y),"Convert bird fixture coordinates");return craneMouseEvent(c,renderer,event,cameraX,cameraY,430,mx,my,present);};
  check(button(320,260)&&c.held==1,"Bird-enabled right-click picks engine");for(int i=0;i<12;i++){c.step();bird.step();}bird.update(scene);check(bird.instances().size()==2&&bird.magnetOn,"Captured load retains bird and active magnet");check(!button(320,20)&&c.held==1,"Bird-enabled HUD excludes release");
  c.c.updateMeshImages(scene);p=cranePixel(c.c,0);cameraX=p[0]-320;cameraY=p[1]-260;check(button(320,260)&&c.held<0,"Bird-enabled right-click releases load");for(int i=0;i<100;i++){c.step();bird.step();}bird.update(scene);check(c.c.stacks[0]==std::vector<int>({0,1})&&!bird.magnetOn,"Bird-enabled drop assembles and clears active pulse");
 }
 c.training.reset();c.reset();bird.reset();std::cout<<checks<<" SDL bird/magnet input checks passed at three window shapes\n";
}
