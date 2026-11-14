#pragma once
// Original protection wrapper scale/placement, with portable contact boxes.
PartMeshes loadForcefieldMeshes(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-forcefield-mesh.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing forcefield mesh cache; run build-world.ps1");auto out=decodePartMeshes(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),1);if(out.parts[0].model!=680)throw std::runtime_error("Invalid protection shell model");return out;}
std::vector<uint8_t> forcefieldBytes(const char* name,size_t size){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/"+name,std::ios::binary);std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)),{});if(b.size()!=size)throw std::runtime_error("Invalid forcefield shading cache; run build-world.ps1");return b;}
struct ForcefieldState {bool active=false;ContactVector origin;int radius=0,scale=0,obstacle=-1,protectedPiece=-1;};
struct Forcefields {
 ContactPhysics& physics;TrainingSession& training;PartMeshes meshes;std::vector<uint8_t> shade,blend;std::vector<std::array<int,3>> normals;bool enabled=false;std::vector<ForcefieldState> fields;std::vector<int> phase,yaw,slots;std::vector<PartMeshImage> images;std::vector<int> cached;
 std::function<bool(int)> isProtected;std::function<bool(int,ForcefieldState&,std::array<int,6>&)> resolve;
 Forcefields(ContactPhysics& p,PartMeshes m,size_t count=19):physics(p),training(p.training),meshes(std::move(m)),fields(count),phase(count),yaw(count),slots(count,-1),images(count),cached(count,-1){if(!count||count>1024)throw std::runtime_error("Invalid protection binding count");
  auto b=forcefieldBytes("training1-forcefield-shading.bin",73728);shade.assign(b.begin(),b.begin()+8192);blend.assign(b.begin()+8192,b.end());auto chrome=forcefieldBytes("training1-forcefield-chrome.bin",65902);meshes.textures.emplace_back(chrome.begin(),chrome.begin()+65536);for(size_t i=65536;i<chrome.size();i+=6){std::array<int,3> n{};for(int j=0;j<3;j++)n[j]=int16_t(uint16_t(chrome[i+j*2])|(uint16_t(chrome[i+j*2+1])<<8));normals.push_back(n);}
 }
 static int radius(const std::array<int,6>& b){const std::array<int,3> v{{std::max(std::abs(b[0]),b[1])+32768,std::abs(b[3]-std::abs(b[2]))+32768,std::max(std::abs(b[4]),b[5])+32768}};double sum=0;for(int n:v)sum+=double(n)*float(n);return int(std::sqrt(std::trunc(sum/65536)))*256+32768;}
 void install(Scenery& scene){for(auto& slot:slots){slot=int(scene.sprites.size());scene.sprites.push_back({1,1,{0},{0}});}std::fill(cached.begin(),cached.end(),-1);}
 void clear(){fields.assign(fields.size(),{});std::fill(phase.begin(),phase.end(),0);std::fill(yaw.begin(),yaw.end(),0);std::fill(cached.begin(),cached.end(),-1);physics.protectionShells.clear();physics.protectedParts.resize(physics.c.pieces.size());for(auto& flags:physics.protectedParts)flags&=uint8_t(~2u);physics.protectedObstacles.clear();}
 void sync(){
  const auto previous=fields;fields.assign(fields.size(),{});physics.protectionShells.clear();physics.protectedParts.resize(physics.c.pieces.size());for(auto& flags:physics.protectedParts)flags&=uint8_t(~2u);physics.protectedObstacles.clear();if(!enabled){clear();return;}physics.protectedObstacles.resize(physics.world.obstacles.size());
  for(int ref=0;ref<int(fields.size());ref++){if(!(isProtected?isProtected(ref):ref<19&&training.protectedObjects[ref]))continue;auto& field=fields[ref];std::array<int,6> bounds{};
   if(resolve){if(!resolve(ref,field,bounds))continue;}
   else if(ref<7){if(!physics.c.pieces[ref].active)continue;field.protectedPiece=ref;bounds=physics.world.parts[ref].bounds;field.origin=physics.position(ref);field.origin.y+=bounds[2]/65536.0;physics.protectedParts[ref]|=2;}
   else if(ref>=10){const auto& sw=training.interactions.switches.at(ref-10);for(size_t index=0;index<physics.world.obstacles.size();index++){const auto& o=physics.world.obstacles[index];if(o.kind==3&&o.position[0]==sw.x*65536&&o.position[2]==sw.z*65536){field.obstacle=int(index);bounds=o.bounds;field.origin={o.position[0]/65536.0,(o.position[1]+bounds[2])/65536.0,o.position[2]/65536.0};physics.protectedObstacles[index]=true;break;}}if(field.obstacle<0)continue;}
   else continue;
   field.active=true;if(!previous[ref].active){phase[ref]=-1;yaw[ref]=0;cached[ref]=-1;}if(field.radius<=0)field.radius=radius(bounds);field.scale=std::clamp(field.radius/65536,1,10);
   ContactObstacle shell{};shell.kind=4;shell.nativeClass=26;shell.gate=ref;shell.protectedPiece=field.protectedPiece;shell.flags=4;shell.mass=65536;shell.position={int(field.origin.x*65536),int(field.origin.y*65536),int(field.origin.z*65536)};shell.bounds={-field.radius,field.radius,-field.radius,field.radius,-field.radius,field.radius};physics.protectionShells.push_back(shell);
  }
 }
 // Class27 update495560 advances yaw by0xc1 every actor tick, including after reveal.
 void step(){for(int ref=0;ref<int(fields.size());ref++)if(fields[ref].active){phase[ref]=std::min(8,phase[ref]+1);yaw[ref]=(yaw[ref]+193)&4095;}}
 int acosAngle(int value)const{const int index=std::min(127,int(std::abs(int64_t(value))*127/65536));const int angle=meshes.atan[128+index];return value<0?2048-angle:angle;}
 std::array<int,2> chromeUV(int vertex,int scale,int angle=0)const{
  // 469650 Q8 normal transform, then 4696e0's signed-square bearing and
  // angle-to-UV conversion. The environment vector is original world up.
  const auto rotation=partRotation(0,angle,0);std::array<int,3> n{};for(int row=0;row<3;row++)for(int column=0;column<3;column++)n[row]+=((rotation[row][column]*scale)>>8)*(normals.at(vertex)[column]>>7);
  const auto square=[](int v){return int(std::trunc(float(float(v)*float(v))*1.52587890625e-5f));};const int denominator=square(n[0])+square(n[2]);int bearing=denominator?acosAngle(int(std::clamp(int64_t(n[2]<0?-1:1)*square(n[2])*65536/denominator,int64_t(-65536),int64_t(65536)))):0;if(n[0]<=0)bearing=(-bearing)&4095;
  const int polar=acosAngle(std::clamp(n[1],-65536,65536));const int u=int(std::trunc(float(bearing*5760)*0.71099853515625f))/65536+96,v=int(std::trunc(float(polar*5760)*1.4219970703125f))/65536;return {u&255,v&255};
 }
 void update(Scenery& scene){if(!enabled)return;constexpr int percent[9]={0,12,24,36,48,60,72,84,100};for(int ref=0;ref<int(fields.size());ref++){const auto& field=fields[ref];const int progress=std::max(0,phase[ref]),key=(field.scale*16+progress)*4096+yaw[ref];if(!field.active||cached[ref]==key)continue;cached[ref]=key;const auto original=meshes.parts[0].faces;const int count=int(original.size())*percent[progress]/100;for(size_t i=original.size()-count;i<original.size();i++){auto& face=meshes.parts[0].faces[i];face.texture=1;for(int corner=0;corner<face.count;corner++)face.uv[corner]=chromeUV(face.indices[corner],field.scale,yaw[ref]);}
   images[ref]=rasterPartMesh(meshes,0,0,yaw[ref],0,{double(field.scale),double(field.scale),double(field.scale)});meshes.parts[0].faces=original;auto& sprite=images[ref].sprite;for(auto& color:sprite.pixels)color=shade[24*256+color];sprite.paletteBlend=&blend;scene.sprites.at(slots[ref])=sprite;
  }}
 std::vector<std::pair<double,SceneryInstance>> instances()const{std::vector<std::pair<double,SceneryInstance>> out;if(!enabled)return out;for(int ref=0;ref<int(fields.size());ref++){const auto& field=fields[ref];if(!field.active)continue;const auto& p=field.origin;int px=int(std::lround((p.x-p.z)*24+(physics.c.dimension-1)*24+48)),py=int(std::lround((p.x+p.z)*12+234-p.y*(6*7.9289566e-05*65536)));out.push_back({(p.x+p.z)*156+(p.y+field.radius/65536.0)*128,{px+images[ref].x,py+images[ref].y,slots[ref]}});}return out;}
};
