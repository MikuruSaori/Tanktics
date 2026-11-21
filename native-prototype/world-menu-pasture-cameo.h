// Members of MenuPastureBackdrop::State. Scripted ambient presentation only;
// original meshes, source effect clocks and audio never mutate campaign state.
struct CameoAssets {
 std::vector<FactoryOutput> definitions=decodeFactoryOutputs(levelBytes("medieval4","-factory-outputs.bin"));
 PartMeshes meshes=decodePartMeshes(levelBytes("medieval4","-factory-meshes.bin"),int(definitions.size()));
 TrackAnimations track=decodeTrackAnimations(levelBytes("shared","-track-animations.bin"));
 GroundEffectArtwork effects=loadGroundEffects();
 ModelEffectAnimations flame=decodeModelEffectAnimations(modelEffectAnimationBytes());
 std::array<FactoryOutput,4> parts;std::array<double,4> offsets{};int trackBase=0;
 std::map<std::array<int,4>,PartMeshImage> bodies;
 std::map<std::array<int,3>,PartMeshImage> muzzles;
 CameoAssets(){const std::array<std::array<int,2>,4> wanted{{{{0,4}},{{1,3}},{{2,19}},{{3,0}}}};
  for(int i=0;i<4;i++){const auto found=std::find_if(definitions.begin(),definitions.end(),[&](const auto& d){return d.type==0&&d.kind==wanted[i][0]&&d.variant==wanted[i][1];});if(found==definitions.end())throw std::runtime_error("Missing original medieval flame tank part");parts[i]=*found;if(i)offsets[i]=offsets[i-1]+(parts[i-1].contact.bounds[3]-parts[i].contact.bounds[2])/65536.0;}
  if(parts[0].model!=134||parts[1].model!=143||parts[2].model!=158||parts[3].model!=199)throw std::runtime_error("Mixed medieval cameo geometry");trackBase=appendPartMeshBank(meshes,std::move(track.meshes));
 }
};
std::unique_ptr<CameoAssets> cameoAssets;
WorldAudio ambientAudio;bool ambientAudioFailed=false;int ambientVolume=0;
Uint64 nativeTicks=0,nextCameo=918,lastCameo=0,cameoStarted=0,nextGrazeSound=0;
uint32_t cameoRandom=0x74616e6bu;bool cameoActive=false;int cameoPasses=0,cameoShots=0,cameoIgnitions=0;
int cameoDuration=245,cameoCooldown=0,cameoTarget=-1,cameoBodyYaw=1536,cameoGunYaw=1536,cameoPitch=0;
double cameoSum=0,cameoX=0,cameoZ=0,previousCameoX=0,previousCameoZ=0;
bool cameoVertical=false,cameoReverse=false;int cameoVerticalPasses=0;
std::array<double,2> cameoFrom{},cameoTo{};
ModelAnimationClock cameoTreads,cameoFlame;ContactVector flamePoint{};PartRotation flameRotation{};
uint32_t cameoRoll(){cameoRandom^=cameoRandom<<13;cameoRandom^=cameoRandom>>17;cameoRandom^=cameoRandom<<5;return cameoRandom;}
std::array<int,2> project(ContactVector p)const{return {int(std::lround((p.x-p.z)*24+(ground.dimension-1)*24+48-camera.x)),int(std::lround((p.x+p.z)*12+234-p.y*(6*7.9289566e-05*65536)-camera.y))};}
bool pastureSheepVisible(const Grazer& g)const{const auto at=project({g.x,ground.height(g.x,g.z)/65536.0+g.hopY,g.z});const int side=(width-640)/2;return at[0]>=0&&at[0]<width&&at[1]>=0&&at[1]<480&&(at[0]<side||at[0]>=width-side);}
void configureAudio(int value){value=std::clamp(value,0,100);if(value&&!ambientAudio.ready()&&!ambientAudioFailed)ambientAudioFailed=!ambientAudio.open();if(value!=ambientVolume){ambientVolume=value;if(ambientAudio.ready())ambientAudio.setVolume(value);}if(!value)ambientAudio.stopLoop(0);}
void quietSound(int bank,int sample,ContactVector p,float gain){if(!ambientVolume||!ambientAudio.ready())return;const auto at=project(p);if(at[0]<-80||at[0]>width+80||at[1]<-80||at[1]>560)return;ambientAudio.play(bank,sample,gain,std::clamp(int(at[0]*127.0/std::max(1,width)),0,127));}
void grazeSound(const Grazer& g){if(nativeTicks<nextGrazeSound)return;const auto at=project({g.x,ground.height(g.x,g.z)/65536.0,g.z});const int side=(width-640)/2;if(at[0]>=side&&at[0]<width-side)return;nextGrazeSound=nativeTicks+50;quietSound(4,47,{g.x,ground.height(g.x,g.z)/65536.0,g.z},.08f);}
std::array<double,2> cameoRoutePoint(bool vertical,double line,double t)const{
 if(!vertical){const double px=-96+(width+192)*t,diff=(px+camera.x-(ground.dimension-1)*24-48)/24.0;return {(line+diff)/2,(line-diff)/2};}
 const double py=-96+672*t;double sum=(py+camera.y-234)/12.0,x=0,z=0;
 for(int i=0;i<6;i++){x=(sum+line)/2;z=(sum-line)/2;sum=(py+camera.y-234+ground.height(x,z)/65536.0*(6*7.9289566e-05*65536))/12.0;}
 return {x,z};
}
void startCameo(){
 if(!cameoAssets)cameoAssets=std::make_unique<CameoAssets>();const auto& a=*cameoAssets;
 cameoVertical=cameoPasses%3==1;cameoReverse=(cameoRoll()&1)!=0;double best=-1e9;const double previousLine=cameoSum;
 const int side=(width-640)/2;const double preferred=cameoVertical?(cameoRoll()&1?side*.5:width-side*.5):100+double(cameoRoll()%200);
 std::vector<double> lanes;for(const auto& g:flock)lanes.push_back(cameoVertical?g.x-g.z:g.x+g.z);if(cameoVertical)for(int px=24;px<=width-24;px+=8)if(px<side-8||px>width-side+8)lanes.push_back((px+camera.x-(ground.dimension-1)*24-48)/24.0);
 for(double line:lanes){const auto middle=cameoRoutePoint(cameoVertical,line,.5);const auto at=project({middle[0],ground.height(middle[0],middle[1])/65536.0,middle[1]});if(cameoVertical&&(at[0]<24||at[0]>width-24||(at[0]>side-8&&at[0]<width-side+8)))continue;
  const auto from=cameoRoutePoint(cameoVertical,line,0),to=cameoRoutePoint(cameoVertical,line,1);bool clear=true;
  for(int n=0;n<=64&&clear;n++){const double t=n/64.0,x=from[0]+(to[0]-from[0])*t,z=from[1]+(to[1]-from[1])*t;if(x<1||z<1||x>=ground.dimension-1||z>=ground.dimension-1){clear=false;break;}const auto sample=project({x,ground.height(x,z)/65536.0,z});if(sample[0]<-32||sample[0]>width+32||sample[1]<-32||sample[1]>512)continue;if(ground.cells[ground.cell(x,z)].water){clear=false;break;}for(const auto& p:plants)if(std::hypot(x-p.x,z-p.z)<p.radius+.4){clear=false;break;}}
  if(!clear)continue;double score=-std::abs((cameoVertical?at[0]:at[1])-preferred);if(std::abs(line-previousLine)<1.5)score-=150;if(score>best){best=score;cameoSum=line;cameoFrom=from;cameoTo=to;}
 }
 if(best==-1e9){nextCameo=nativeTicks+100;return;}
 if(cameoReverse)std::swap(cameoFrom,cameoTo);cameoActive=true;lastCameo=cameoStarted=nativeTicks;++cameoPasses;if(cameoVertical)++cameoVerticalPasses;nextCameo=nativeTicks+918+cameoRoll()%409;cameoCooldown=5;cameoTarget=-1;cameoBodyYaw=bearing(cameoTo[0]-cameoFrom[0],cameoTo[1]-cameoFrom[1]);cameoGunYaw=cameoBodyYaw;cameoPitch=0;cameoTreads.start(4,a.track.programs[4]);
 cameoX=previousCameoX=cameoFrom[0];cameoZ=previousCameoZ=cameoFrom[1];
}
PartRotation gunRotation()const{return multiplyPartRotation(partRotation(0,cameoGunYaw,0),partRotation(cameoPitch,0,0));}
void advanceCameo(){
 if(cameoFlame.active&&cameoAssets)cameoFlame.step(cameoAssets->flame.programs[4]);
 if(!cameoActive){if(nativeTicks>=nextCameo)startCameo();return;}
 previousCameoX=cameoX;previousCameoZ=cameoZ;const double t=std::min(1.0,double(nativeTicks-cameoStarted)/cameoDuration);cameoX=cameoFrom[0]+(cameoTo[0]-cameoFrom[0])*t;cameoZ=cameoFrom[1]+(cameoTo[1]-cameoFrom[1])*t;
 if(t>=1){cameoActive=false;cameoTarget=-1;ambientAudio.stopLoop(0);return;}cameoTreads.step(cameoAssets->track.programs[4]);
 if(cameoCooldown)--cameoCooldown;double best=7.0;cameoTarget=-1;for(size_t i=0;i<flock.size();i++){const auto& g=flock[i];if(g.burnTicks||!pastureSheepVisible(g))continue;const double distance=std::hypot(g.x-cameoX,g.z-cameoZ);if(distance<best){best=distance;cameoTarget=int(i);}}
 if(cameoTarget>=0){auto& g=flock[size_t(cameoTarget)];const int wanted=bearing(g.x-cameoX,g.z-cameoZ),difference=SheepNavigation::angleDistance(wanted,cameoGunYaw);if(difference>341)cameoGunYaw=(cameoGunYaw+341*SheepNavigation::turnSign(wanted,cameoGunYaw,[&](){return cameoRoll();}))&4095;else cameoGunYaw=wanted;
  const double rootY=ground.height(cameoX,cameoZ)/65536.0-cameoAssets->parts[0].contact.bounds[2]/65536.0,gunY=rootY+cameoAssets->offsets[2],targetY=ground.height(g.x,g.z)/65536.0+.3;
  cameoPitch=std::clamp(int(std::lround(std::atan2(gunY-targetY,std::max(.1,best))*4096/6.283185307179586)),-512,512);
  if(!cameoCooldown&&SheepNavigation::angleDistance(wanted,cameoGunYaw)<=341){const auto rotation=gunRotation();NativeActorCachedPose::Matrix matrix{};for(int r=0;r<3;r++)for(int c=0;c<3;c++)matrix[r*4+c]=rotation[r][c];matrix[3]=int32_t(std::llround(cameoX*65536));matrix[7]=int32_t(std::llround(gunY*65536));matrix[11]=int32_t(std::llround(cameoZ*65536));std::array<int32_t,3> point,unused;NativePreciseProjectileLaunch::muzzleFields(matrix,cameoAssets->parts[2].contact.bounds[5],point,unused);flamePoint={point[0]/65536.0,point[1]/65536.0,point[2]/65536.0};flameRotation=rotation;cameoFlame.start(4,cameoAssets->flame.programs[4]);cameoCooldown=40;++cameoShots;g.burnTicks=140;g.yaw=bearing(g.x-cameoX,g.z-cameoZ);g.hops=0;++cameoIgnitions;quietSound(4,12,{cameoX,rootY,cameoZ},.12f);quietSound(4,38,{g.x,targetY,g.z},.10f);}
 }
}
void stepBurned(Grazer& g){
 g.previousX=g.x;g.previousZ=g.z;g.previousHopY=g.hopY;if(g.burnTicks)--g.burnTicks;program(g,7);
 const bool grounded=g.hopY<=0;const auto reaction=SheepPanicMotion::step(grounded,g.yaw,g.panicSpin,[&](){return random(g)&32767u;},[&](int yaw,int32_t speed){const auto& sine=nativeLightingSine();return std::array<int32_t,2>{ContactPhysics::forceProduct(sine[yaw],speed),ContactPhysics::forceProduct(sine[yaw+1024],speed)};});
 g.yaw=reaction.yaw;g.panicSpin=reaction.spin;if(grounded){g.hopVelocity=reaction.velocity[1]/65536.0;g.panicX=reaction.velocity[0]/65536.0;g.panicZ=reaction.velocity[2]/65536.0;++g.hops;}
 if(openGrass(g.x+g.panicX,g.z+g.panicZ,&g)){g.x+=g.panicX;g.z+=g.panicZ;}
 g.hopVelocity-=.125;g.hopY=std::max(0.0,g.hopY+g.hopVelocity);if(!g.hopY&&!grounded)quietSound(4,38,{g.x,ground.height(g.x,g.z)/65536.0,g.z},.08f);
 if(!g.burnTicks&&!g.hopY){g.previousHopY=0;g.mode=8;g.timer=50;program(g,7);}g.clock.step(sheep.programs[g.clock.program]);
}
void stepBackground(){++nativeTicks;for(auto& g:flock)step(g);advanceCameo();}
void renderBurning(const Grazer& g,double x,double z,double rise){if(!g.burnTicks)return;const auto& source=sharedBurningArtwork();const int frame=(140-g.burnTicks)%8;const auto& image=source.art.sprites[frame];const auto at=project({x,ground.height(x,z)/65536.0+.3+rise,z});Scenery scene;scene.sprites.push_back(image);scene.instances.push_back({at[0]-image.width/2,at[1]-image.height/2,0});sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);}
PartMeshImage& tankImage(){auto& a=*cameoAssets;const int body=((cameoBodyYaw+32)&4095)&~63,gun=((cameoGunYaw+32)&4095)&~63,pitch=((cameoPitch+32)/64)*64;const std::array<int,4> key{{body,gun,pitch,cameoTreads.frame}};auto found=a.bodies.find(key);if(found!=a.bodies.end())return found->second;PartMesh joined{};joined.model=-1;const auto& lighting=sharedNativeMeshShading();
 for(int part=0;part<4;part++){const int index=part==0?a.trackBase+a.track.firstMesh[4]+cameoTreads.frame:a.parts[part].mesh;const auto rotation=part==2?multiplyPartRotation(partRotation(0,gun,0),partRotation(pitch,0,0)):partRotation(0,body,0);const auto& source=a.meshes.parts[index];const auto lit=nativeLitPartMesh(lighting,source,rotation);const int base=int(joined.vertices.size());for(const auto& v:source.vertices){const double point[]{v.x,v.y,v.z};std::array<double,3> transformed{};for(int r=0;r<3;r++)for(int c=0;c<3;c++)transformed[r]+=rotation[r][c]*point[c]/65536.0;joined.vertices.push_back({transformed[0],transformed[1]+a.offsets[part],transformed[2]});}for(auto face:lit.faces){for(int i=0;i<face.count;i++)face.indices[i]+=base;joined.faces.push_back(face);}}
 auto image=rasterPartMeshGeometry(a.meshes,joined,0,0,0,{1,1,1},false,512,nullptr,0,-std::numeric_limits<double>::infinity(),nullptr,nullptr,&lighting.banks);return a.bodies.emplace(key,std::move(image)).first->second;
}
void renderCameo(double alpha){
 if(cameoActive&&cameoAssets){const double x=previousCameoX+(cameoX-previousCameoX)*alpha,z=previousCameoZ+(cameoZ-previousCameoZ)*alpha,y=ground.height(x,z)/65536.0-cameoAssets->parts[0].contact.bounds[2]/65536.0;const auto at=project({x,y,z});auto& image=tankImage();objectGroundShadowFrame(ground,134,cameoAssets->parts[0].contact.bounds,{x,y,z},cameoBodyYaw,world.palette,int(camera.x),int(camera.y),pixels.data(),width*4);Scenery scene;scene.sprites.push_back(image.sprite);scene.instances.push_back({at[0]+image.x,at[1]+image.y,0});sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);
  if(ambientVolume&&ambientAudio.ready()){const float fade=float(std::clamp((at[0]+96)/96.0,0.0,1.0)*std::clamp((width+96-at[0])/96.0,0.0,1.0)*std::clamp((at[1]+96)/96.0,0.0,1.0)*std::clamp((576-at[1])/96.0,0.0,1.0));ambientAudio.setLoop(0,1,13,.08f*fade,std::clamp(int(at[0]*127.0/width),0,127));}
 }
 if(cameoFlame.active&&cameoAssets){auto& a=*cameoAssets;const int frame=20+cameoFlame.frame;const std::array<int,3> key{{frame,cameoGunYaw,cameoPitch}};auto found=a.muzzles.find(key);if(found==a.muzzles.end()){auto image=rasterPartMesh(a.flame.meshes,frame,0,0,0,{1,1,1},false,512,&flameRotation);for(auto& color:image.sprite.pixels)color=a.effects.shade[16*256+color];image.sprite.paletteBlend=&a.effects.muzzleBlend;found=a.muzzles.emplace(key,std::move(image)).first;}const auto at=project(flamePoint);Scenery scene;scene.sprites.push_back(found->second.sprite);scene.instances.push_back({at[0]+found->second.x,at[1]+found->second.y,0});sceneryFrame(scene,world.palette,0,0,pixels.data(),width*4);}
 if(ambientAudio.ready())ambientAudio.pumpLoops();
}
