#pragma once
struct PowerupArtwork {
 struct Program {int sequence=0,first=0,count=0,ticks=0,base=0;bool loop=false;};
 std::array<Program,12> programs{};Scenery art;
 int imageFrame(int subtype,int image)const{if(subtype<0||subtype>=12)return -1;const auto& p=programs[subtype];return image>=p.first&&image<p.first+p.count?p.base+image-p.first:-1;}
 int frame(int subtype,uint64_t elapsed)const{const auto& p=programs.at(subtype);return p.base+int((elapsed/uint64_t(p.ticks))%uint64_t(p.count));}
};
PowerupArtwork decodePowerupArtwork(const std::vector<uint8_t>& b){
 if(b.size()<304||b.size()>1024*1024||std::memcmp(b.data(),"TNPA",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=12||le32(b.data()+12)!=b.size()-304)throw std::runtime_error("Invalid powerup artwork companion");PowerupArtwork out;const int sequences[]={72,73,74,75,76,77,94,78,79,80,81,82},firsts[]={491,501,506,516,526,536,546,556,566,576,586,596};int frames=0;
 for(int i=0;i<12;i++){const auto p=b.data()+16+i*24;const int sequence=int(le32(p)),first=int(le32(p+4)),count=int(le32(p+8)),ticks=int(le32(p+12)),loop=int(le32(p+16)),base=int(le32(p+20));if(sequence!=sequences[i]||first!=firsts[i]||count!=(i==1?5:10)||ticks!=(i==2||i==3||i==4||i==6||i==10||i==11?2:1)||loop!=1||base!=frames)throw std::runtime_error("Invalid original powerup animation");out.programs[i]={sequence,first,count,ticks,base,true};frames+=count;}
 out.art=decodeScenery(std::vector<uint8_t>(b.begin()+304,b.end()),8192,8192);if(out.art.sprites.size()!=size_t(frames)||!out.art.instances.empty())throw std::runtime_error("Mixed powerup animation frames");for(auto& s:out.art.sprites){if(s.coverage.empty()){s.coverage.resize(s.pixels.size());for(size_t i=0;i<s.pixels.size();i++)s.coverage[i]=s.pixels[i]!=0;}}return out;
}
// Retained raw436f60 records;430350 copies private byte4 but not saved flags8.
struct ScenePowerup {
 int source=-1,obstacle=-1,offset=0,subtype=0,privateFlags=0,mode=2,model=0,mesh=0;uint32_t savedFlags=0;
 std::array<int32_t,3> position{};std::array<int,3> angles{};ContactPart contact;std::array<uint8_t,84> raw{};
};
std::vector<ScenePowerup> decodeScenePowerups(const std::vector<uint8_t>& b,int level,int dimension){
 if(b.size()<24||std::memcmp(b.data(),"TNPU",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=uint32_t(level)||le32(b.data()+12)!=uint32_t(dimension)||!le32(b.data()+16)||le32(b.data()+16)>64||le32(b.data()+20)!=168||b.size()!=24+size_t(le32(b.data()+16))*168)throw std::runtime_error("Invalid original scene powerup companion");
 constexpr int models[]={880,881,882,883,884,885,886,886,887,888,889,890};std::vector<ScenePowerup> out;
 for(size_t p=24;p<b.size();p+=168){int32_t v[21];for(int i=0;i<21;i++)v[i]=int32_t(le32(b.data()+p+i*4));
  if(v[0]<0||(!out.empty()&&v[0]<=out.back().offset)||v[1]<0||v[1]>11||v[2]!=0||v[4]!=2||v[11]!=models[v[1]]||v[12]!=int(out.size())||uint32_t(v[13])!=((0x40069c0fu&0xfff7ff7fu)|0x4a104u)||v[14]<=0||v[14]>100*65536||v[9]<0||v[9]>=4096)throw std::runtime_error("Invalid source powerup definition");
  for(int a=0;a<3;a++){if((a!=1&&(v[5+a]<0||v[5+a]>=(dimension-1)*65536))||(a==1&&std::abs(int64_t(v[6]))>64*65536)||std::abs(int64_t(v[8+a]))>32768)throw std::runtime_error("Invalid source powerup pose");if(v[15+a*2]>v[16+a*2]||std::abs(int64_t(v[15+a*2]))>8*65536||std::abs(int64_t(v[16+a*2]))>8*65536)throw std::runtime_error("Invalid source powerup bounds");}
  ScenePowerup s;s.offset=v[0];s.subtype=v[1];s.privateFlags=v[2];s.savedFlags=uint32_t(v[3]);s.mode=v[4];s.position={v[5],v[6],v[7]};s.angles={v[8],v[9],v[10]};s.model=v[11];s.mesh=v[12];s.contact={uint32_t(v[13]),v[14],{v[15],v[16],v[17],v[18],v[19],v[20]}};std::copy_n(b.begin()+p+84,84,s.raw.begin());
  const auto* r=s.raw.data();auto angle=[&](int at){return int(int16_t(uint16_t(r[at])|(uint16_t(r[at+1])<<8)));};
  if(r[0]!=s.subtype||r[4]!=s.privateFlags||le32(r+8)!=s.savedFlags||le32(r+24)!=uint32_t(s.mode)||s.angles!=std::array<int,3>{angle(28),angle(30)&4095,angle(32)})throw std::runtime_error("Mixed raw powerup state/transform");for(int a=0;a<3;a++)if(int32_t(le32(r+12+a*4))!=s.position[a])throw std::runtime_error("Mixed raw powerup position");out.push_back(s);
 }return out;
}
// Append only new banks. Previously bound parts/textures retain their indices.
int appendPartMeshBank(PartMeshes& target,PartMeshes source){
 if(source.atan!=target.atan||source.terrainAtan!=target.terrainAtan)throw std::runtime_error("Mixed shared rendering tables");const int meshBase=int(target.parts.size()),textureBase=int(target.textures.size());
 for(auto& m:source.parts){for(auto& f:m.faces)if(f.texture>=0)f.texture+=textureBase;target.parts.push_back(std::move(m));}for(auto& t:source.textures)target.textures.push_back(std::move(t));return meshBase;
}
