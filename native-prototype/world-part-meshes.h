#pragma once
#include <limits>
// Runtime affine/Z-buffer rasterization extends the accepted idle renderer to tilted parts.
struct PartVector {double x,y,z;};
// Original mode2 matrix Rz*Rx*Ry (0x483bd0 / 0x484590 / 0x483a30).
std::array<double,3> transformPartVector(double x,double y,double z,int pitch,int yaw,int roll){
 const double unit=3.14159265358979323846/2048,px=(pitch&4095)*unit,py=(yaw&4095)*unit,pz=(roll&4095)*unit;
 const double cz=std::cos(pz),sz=std::sin(pz),cx=std::cos(px),sx=std::sin(px),cy=std::cos(py),sy=std::sin(py);
 const double yx=x*cy+z*sy,yz=z*cy-x*sy,xy=y*cx-yz*sx,xz=y*sx+yz*cx;
 return {yx*cz-xy*sz,yx*sz+xy*cz,xz};
}
// Bird constructor 0x488b40 selects mode1: Ry*Rz*Rx (0x483bd0).
// Apply local pitch/roll before heading so forward lean follows flight direction.
std::array<double,3> transformBirdVector(double x,double y,double z,int pitch,int yaw,int roll){
 const auto tilted=transformPartVector(x,y,z,pitch,0,roll);
 return transformPartVector(tilted[0],tilted[1],tilted[2],0,yaw,0);
}
struct PartMeshFace {int flags,color,texture,count;std::array<int,4> indices;std::array<std::array<int,2>,4> uv;uint8_t shadeRow=0,shadeBank=6;int owner=-1;const std::vector<uint8_t>* textureOverride=nullptr;};
struct PartMesh {int model;std::vector<PartVector> vertices;std::vector<PartMeshFace> faces;};
struct PartMeshes {std::array<uint16_t,512> atan{};std::array<uint16_t,128> terrainAtan{};std::vector<std::vector<uint8_t>> textures;std::vector<PartMesh> parts;std::vector<uint8_t> damageShade,normalShade;};
// FUN_0049a3c0 angular tail: rolling scales with horizontal speed / maxabs bound
// radius (+0x18a, initialized by 0x483270), not an invented angular velocity.
struct PartAngularAngles {int pitch,yaw,roll;};
inline bool partAngularEligible(uint32_t flags,bool airborne,bool nodeVisible){return nodeVisible&&(flags&0x80)&&(airborne||!(flags&0x800))&&!(flags&0x20);}
inline int partAngularMagnitude(int velocity,int radius){
 if(radius<=0)return 0;const int64_t speed=velocity<0?-int64_t(velocity):int64_t(velocity);if(speed>INT32_MAX/64)return 0;
 const float ratio=float(float(int(speed*64))/float(radius))*65536.0f;if(!std::isfinite(ratio)||ratio>=2147483648.0f)return 0;
 const int fixed=int(std::trunc(ratio));const float scaled=float(float(745654)*float(fixed))*1.52587890625e-5f;if(!std::isfinite(scaled)||scaled>=2147483648.0f)return 0;
 return (int(std::trunc(scaled))/65536)&4095;
}
inline int partAngularSigned(int a){a&=4095;return a>=2048?a-4096:a;}
inline int partAngularMul(int a,int b){return int(std::trunc(float(float(a)*float(b))*1.52587890625e-5f));}
inline int partAngularLookup(int cosine,int sine,int magnitude,const PartMeshes& meshes){
 if(!magnitude)return 0;const float ratio=float(float(sine)/float(magnitude))*65536.0f;const int fixed=int(std::trunc(std::clamp(ratio,-65536.0f,65536.0f)));const int scaled=int(std::trunc(float(fixed)*127.0f));const int index=std::min(127,int(std::abs(int64_t(scaled))/65536));int a=meshes.atan.at(size_t(index));if(sine<0)a=-a;if(cosine<0)a=2048-a;return a&4095;
}
using PartRotation=std::array<std::array<int,3>,3>;
inline PartRotation partRotation(int pitch,int yaw,int roll){PartRotation out{};for(int column=0;column<3;column++){const auto v=transformPartVector(column==0,column==1,column==2,pitch,yaw,roll);for(int row=0;row<3;row++)out[row][column]=int(std::trunc(v[row]*65536));}return out;}
inline PartRotation multiplyPartRotation(const PartRotation& a,const PartRotation& b){PartRotation result{};auto shift=[](int n){return n>=0?n/256:-int((-int64_t(n)+255)/256);};for(int row=0;row<3;row++)for(int column=0;column<3;column++)for(int i=0;i<3;i++)result[row][column]+=shift(a[row][i])*shift(b[i][column]);return result;}
inline PartAngularAngles partRotationAngles(const PartRotation& result,const PartMeshes& meshes){
 // 0x483090 mode2: derive roll/pitch, undo them on columnZ, derive yaw.
 const int sq=partAngularMul(result[0][1],result[0][1])+partAngularMul(result[1][1],result[1][1]);const int norm=int(std::sqrt(double(std::max(0,sq))))*256;
 const int nextRoll=partAngularLookup(result[1][1],-result[0][1],norm,meshes),nextPitch=partAngularLookup(norm,result[2][1],65536,meshes);
 const double unit=3.14159265358979323846/2048;auto trig=[&](int a){return std::array<int,2>{int(std::trunc(std::cos(a*unit)*65536)),int(std::trunc(std::sin(a*unit)*65536))};};
 const auto rz=trig(-nextRoll),rx=trig(-nextPitch);const int x=partAngularMul(rz[0],result[0][2])-partAngularMul(rz[1],result[1][2]),y=partAngularMul(rz[0],result[1][2])+partAngularMul(rz[1],result[0][2]);const int z=partAngularMul(rx[0],result[2][2])+partAngularMul(rx[1],y);const int nextYaw=partAngularLookup(z,x,65536,meshes);
 return {partAngularSigned(nextPitch),nextYaw,partAngularSigned(nextRoll)};
}
inline PartAngularAngles updatePartAngular(const PartMeshes& meshes,int pitch,int yaw,int roll,int velocityX,int velocityZ,int radius){
 const int dp=partAngularMagnitude(velocityZ,radius)*(velocityZ<0?-1:1),dr=partAngularMagnitude(velocityX,radius)*(velocityX>0?-1:1);if(!dp&&!dr)return {pitch,yaw,roll};
 // Original 47e110 shifts each input coefficient by8 before multiplying.
 return partRotationAngles(multiplyPartRotation(partRotation(dp,0,dr),partRotation(pitch,yaw,roll)),meshes);
}

PartMeshes decodePartMeshes(const std::vector<uint8_t>& b,int expectedCount=7){
 if(expectedCount<0||expectedCount>980||b.size()<20||b.size()>8*1024*1024||std::memcmp(b.data(),"TNPM",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=uint32_t(expectedCount)||le32(b.data()+12)>32||le32(b.data()+16)!=512)throw std::runtime_error("Invalid part mesh header");
 size_t pos=20;auto integer=[&](){if(pos>b.size()||b.size()-pos<4)throw std::runtime_error("Truncated part mesh");int32_t n=int32_t(le32(b.data()+pos));pos+=4;return n;};PartMeshes out;
 if(b.size()-pos<1024)throw std::runtime_error("Truncated part angle table");for(auto& v:out.atan){v=uint16_t(b[pos]|(uint16_t(b[pos+1])<<8));pos+=2;if(v>4095)throw std::runtime_error("Invalid part angle table");}std::copy(out.atan.begin()+256,out.atan.begin()+384,out.terrainAtan.begin());
 for(uint32_t i=0;i<le32(b.data()+12);i++){if(b.size()-pos<65536)throw std::runtime_error("Truncated part texture");out.textures.emplace_back(b.begin()+pos,b.begin()+pos+65536);pos+=65536;}
 for(int k=0;k<expectedCount;k++){PartMesh m;m.model=integer();const int vc=integer(),fc=integer(),reserved=integer();if(m.model<0||m.model>=980||vc<=0||vc>4096||fc<0||fc>8192||reserved)throw std::runtime_error("Invalid part mesh counts");
  for(int i=0;i<vc;i++){const int x=integer(),y=integer(),z=integer();if(std::abs(int64_t(x))>8192||std::abs(int64_t(y))>8192||std::abs(int64_t(z))>8192)throw std::runtime_error("Invalid part mesh vertex");m.vertices.push_back({x/256.0,y/256.0,z/256.0});}
  for(int i=0;i<fc;i++){PartMeshFace f;f.flags=integer();f.color=integer();f.texture=integer();f.count=integer();if(f.color<0||f.color>255||(f.count!=3&&f.count!=4)||((f.flags&2)?(f.texture<0||size_t(f.texture)>=out.textures.size()):f.texture!=-1))throw std::runtime_error("Invalid part mesh face");for(int j=0;j<4;j++){f.indices[j]=integer();f.uv[j][0]=integer();f.uv[j][1]=integer();if(f.indices[j]<0||f.indices[j]>=vc||f.uv[j][0]<0||f.uv[j][0]>255||f.uv[j][1]<0||f.uv[j][1]>255)throw std::runtime_error("Invalid part mesh face coordinates");}m.faces.push_back(f);}
  out.parts.push_back(std::move(m));
 }if(pos!=b.size())throw std::runtime_error("Trailing part mesh data");return out;
}
PartMeshes loadPartMeshes(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-part-meshes.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing part mesh cache; run build-world.ps1");return decodePartMeshes(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
struct PartMeshImage {ScenerySprite sprite;int x,y;};
PartMeshImage rasterPartMeshGeometry(const PartMeshes& meshes,const PartMesh& mesh,int pitch,int yaw,int roll,PartVector scale={1,1,1},bool birdMode=false,int maxExtent=256,const PartRotation* matrix=nullptr,int damageRow=0,double clipY=-std::numeric_limits<double>::infinity(),std::vector<int>* owners=nullptr,const std::array<int,4>* viewport=nullptr,const std::array<std::vector<uint8_t>,8>* paletteBanks=nullptr){
 struct Vertex {double x,y,depth,u=0,v=0,height=0;};std::vector<Vertex> vertices;double minX=1e30,minY=1e30,maxX=-1e30,maxY=-1e30;
 for(const auto& v:mesh.vertices){std::array<double,3> r;if(matrix){const double point[]={v.x*scale.x,v.y*scale.y,v.z*scale.z};for(int row=0;row<3;row++){r[row]=0;for(int column=0;column<3;column++)r[row]+=(*matrix)[row][column]*point[column]/65536.0;}}else r=(birdMode?transformBirdVector:transformPartVector)(v.x*scale.x,v.y*scale.y,v.z*scale.z,pitch,yaw,roll);Vertex p{(r[0]-r[2])*24,(r[0]+r[2])*12-r[1]*(6*7.9289566e-05*65536),(r[0]+r[2])*156+r[1]*128};p.height=r[1];minX=std::min(minX,p.x);maxX=std::max(maxX,p.x);minY=std::min(minY,p.y);maxY=std::max(maxY,p.y);vertices.push_back(p);}
 int x=int(std::floor(minX)),y=int(std::floor(minY)),right=int(std::ceil(maxX))+1,bottom=int(std::ceil(maxY))+1;
 if(viewport){x=std::max(x,(*viewport)[0]);y=std::max(y,(*viewport)[1]);right=std::min(right,(*viewport)[2]);bottom=std::min(bottom,(*viewport)[3]);if(right<=x||bottom<=y){if(owners)owners->assign(1,-1);return {{1,1,{0},{0}},x,y};}}
 const int width=right-x,height=bottom-y;if(maxExtent<1||maxExtent>4096||width<=0||width>maxExtent||height<=0||height>maxExtent){
  const std::string error="Unsupported projected part mesh bounds: model="+std::to_string(mesh.model)+" size="+std::to_string(width)+"x"+std::to_string(height)+" limit="+std::to_string(maxExtent)+" angles="+std::to_string(pitch)+","+std::to_string(yaw)+","+std::to_string(roll);
  // Keep the failing transform even when the frontend notice is too narrow.
  // This exceptional-path journal does not alter geometry or allocation limits.
  std::ofstream journal(std::string(SDL_GetBasePath())+"world-render-errors.log",std::ios::app);
  journal<<error<<" scale="<<scale.x<<','<<scale.y<<','<<scale.z<<" vertices="<<mesh.vertices.size()<<" faces="<<mesh.faces.size()<<" clipY="<<clipY;
  if(matrix){journal<<" matrix=";for(const auto& row:*matrix)for(int value:row)journal<<value<<',';}
  if(viewport){journal<<" viewport=";for(int value:*viewport)journal<<value<<',';}journal<<'\n';
  throw std::runtime_error(error);
 }
 PartMeshImage out{{width,height,std::vector<uint8_t>(size_t(width)*height),std::vector<uint8_t>(size_t(width)*height)},x,y};std::vector<double> depths(size_t(width)*height,-std::numeric_limits<double>::infinity());if(owners)owners->assign(size_t(width)*height,-1);
 const auto edge=[](const Vertex& a,const Vertex& b,double px,double py){return (b.x-a.x)*(py-a.y)-(b.y-a.y)*(px-a.x);};
 auto triangle=[&](Vertex a,Vertex b,Vertex c,const PartMeshFace& face){double area=edge(a,b,c.x,c.y);if(area==0)return;if(area<0){std::swap(b,c);area=-area;}for(int py=std::max(y,int(std::floor(std::min({a.y,b.y,c.y}))));py<=std::min(y+height-1,int(std::ceil(std::max({a.y,b.y,c.y}))));py++)for(int px=std::max(x,int(std::floor(std::min({a.x,b.x,c.x}))));px<=std::min(x+width-1,int(std::ceil(std::max({a.x,b.x,c.x}))));px++){
   const double wa=edge(b,c,px+.5,py+.5),wb=edge(c,a,px+.5,py+.5),wc=edge(a,b,px+.5,py+.5);if(wa<0||wb<0||wc<0)continue;const size_t at=size_t(py-y)*width+px-x;const double depth=(wa*a.depth+wb*b.depth+wc*c.depth)/area;if(depth<depths[at])continue;uint8_t color=uint8_t(face.color);if(face.flags&2){const int u=int(std::floor((wa*a.u+wb*b.u+wc*c.u)/area))&255,v=int(std::floor((wa*a.v+wb*b.v+wc*c.v)/area))&255;color=(face.textureOverride?*face.textureOverride:meshes.textures[face.texture])[size_t(v)*256+u];}const int shadeRow=face.shadeRow?face.shadeRow:damageRow;if(shadeRow){const bool native=face.shadeRow&&paletteBanks;const auto& table=native?paletteBanks->at(face.shadeBank):face.shadeRow&&face.shadeBank==0?meshes.normalShade:meshes.damageShade;if(shadeRow<1||shadeRow>32||table.size()!=8192||(!native&&face.shadeRow&&face.shadeBank!=0&&face.shadeBank!=6))throw std::runtime_error("Unbound original shade row");color=table[size_t(shadeRow-1)*256+color];}out.sprite.pixels[at]=color;out.sprite.coverage[at]=1;depths[at]=depth;if(owners)(*owners)[at]=face.owner;
  }};
 //46a600/402000: clip transformed polygon vertices against the current
 // opaque-liquid plane. Preserve UV/depth at intersections; retain sprite
 // extents so clipping never changes object placement or interaction identity.
 for(const auto& face:mesh.faces){std::array<Vertex,6> v;size_t count=size_t(face.count);for(size_t i=0;i<count;i++){v[i]=vertices[face.indices[i]];v[i].u=face.uv[i][0];v[i].v=face.uv[i][1];}if(std::isfinite(clipY)){std::array<Vertex,6> clipped;size_t kept=0;for(size_t i=0;i<count;i++){const auto& a=v[i];const auto& b=v[(i+1)%count];const bool insideA=a.height>=clipY,insideB=b.height>=clipY;if(insideA)clipped[kept++]=a;if(insideA!=insideB){const double t=(clipY-a.height)/(b.height-a.height);clipped[kept++]={a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.depth+(b.depth-a.depth)*t,a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t,clipY};}}for(size_t i=0;i<kept;i++)v[i]=clipped[i];count=kept;}for(size_t i=1;i+1<count;i++)triangle(v[0],v[i],v[i+1],face);}return out;
}

PartMeshImage rasterPartMesh(const PartMeshes& meshes,int id,int pitch,int yaw,int roll,PartVector scale={1,1,1},bool birdMode=false,int maxExtent=256,const PartRotation* matrix=nullptr,int damageRow=0,double clipY=-std::numeric_limits<double>::infinity()){return rasterPartMeshGeometry(meshes,meshes.parts.at(id),pitch,yaw,roll,scale,birdMode,maxExtent,matrix,damageRow,clipY);}
// Share one face-depth buffer across articulated children. Texture indices
// stay in the source bank; visual composition never changes collision bodies.
struct CompoundMeshPart {int mesh;PartVector position;std::array<int,3> angles{};uint8_t shadeRow=0,shadeBank=6;int owner=-1;int32_t scaleY=65536;};
PartMesh compoundPartMesh(const PartMeshes& meshes,const std::vector<CompoundMeshPart>& parts){
 if(parts.empty()||parts.size()>64)throw std::runtime_error("Invalid compound mesh members");PartMesh out{};out.model=-1;
 for(const auto& part:parts){const auto& mesh=meshes.parts.at(part.mesh);if(out.vertices.size()+mesh.vertices.size()>65536||out.faces.size()+mesh.faces.size()>65536)throw std::runtime_error("Compound mesh exceeds supported bounds");const int base=int(out.vertices.size());for(const auto& v:mesh.vertices){const auto r=transformPartVector(v.x,v.y*(double(part.scaleY)/65536.0),v.z,part.angles[0],part.angles[1],part.angles[2]);out.vertices.push_back({r[0]+part.position.x,r[1]+part.position.y,r[2]+part.position.z});}for(auto face:mesh.faces){face.owner=part.owner;if(part.shadeRow){face.shadeRow=part.shadeRow;face.shadeBank=part.shadeBank;}for(int i=0;i<face.count;i++)face.indices[i]+=base;out.faces.push_back(face);}}
 return out;
}
