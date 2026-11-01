#pragma once
struct FloorSwitch {
 int x,z,variant,duration,sprite,gate,remaining=0;bool on=false,consumed=false;
 void step(bool pulse){
  if(variant==0){if(pulse&&!on)on=true;}
  if(variant==1){if(pulse&&remaining==0){on=!on;remaining=duration;}if(remaining)remaining--;}
  if(variant==2){if(pulse&&!on){on=true;remaining=duration;}if(on){if(remaining)remaining--;else on=false;}}
 }
};
struct GateState {
 int flags=16,position=0;bool solid=true;
 void step(bool open,bool close,const std::function<void()>& started={},const std::function<void(int)>& moved={},const std::function<void()>& closed={}){
  if(open)flags|=1;if(close)flags|=4;
  if(flags&1){flags&=~1;if(!(flags&2)){flags=(flags&~12)|2;if(started)started();}}
  if(flags&2){if(position>17)flags&=~18;else{if(moved)moved(1);position++;if(position>9)solid=false;}}
  if(flags&4){flags&=~4;if(!(flags&24)){flags=(flags&~3)|8;if(started)started();}}
  if(flags&8){if(position==0){flags&=~8;solid=true;if(closed)closed();flags|=16;}else{if(moved)moved(-1);position--;if(position<9)solid=true;}}
 }
};
struct GateLeaf {int sourceSprite,gate;std::vector<PartPose> frames;};
struct Interactions {
 Scenery artwork;std::vector<FloorSwitch> switches;std::vector<GateLeaf> leaves;std::vector<std::array<int,4>> bounds;
 std::array<GateState,2> gates{};int frontOffset=0,backGreen=0;
 WorldSoundSink sound;std::array<std::array<double,3>,2> gateSoundPoints{};
 std::function<double(double,double)> soundHeight;
 void stepSwitch(int index,bool pulse){auto& sw=switches.at(index);const bool before=sw.on;sw.step(pulse);if(!before&&sw.on)worldSound(sound,4,64,sw.x,soundHeight?soundHeight(sw.x,sw.z):0,sw.z);}
 void stepGate(int index,bool open,bool close){gates.at(index).step(open,close,[&](){const auto& point=gateSoundPoints.at(index);worldSound(sound,0,8,point[0],point[1],point[2]);});}
 void reset(){for(auto& s:switches){s.remaining=0;s.on=false;s.consumed=false;}gates={};}
 void install(Scenery& front,Scenery& back,Scenery& blink){frontOffset=int(front.sprites.size());front.sprites.insert(front.sprites.end(),artwork.sprites.begin(),artwork.sprites.end());backGreen=int(back.sprites.size());back.sprites.push_back(artwork.sprites[0]);blink.sprites.push_back(artwork.sprites[0]);}
 bool occupied(const Components& c,int index)const{
  // Original Training condition2 queries the tank spatial bucket, not plate
  // center coverage. Restored at the user's request after strict-contact misses.
  const auto& sw=switches.at(index);return occupiedBucket(c,sw.x/2,sw.z/2);
 }
 bool occupiedBucket(const Components& c,int bucketX,int bucketZ)const{
  for(const auto& group:c.stacks){if(group.size()<2||!std::any_of(group.begin(),group.end(),[&](int id){return c.pieces[id].kind==3;}))continue;
   double minX=1e9,maxX=-1e9,minZ=1e9,maxZ=-1e9;
   for(int id:group){const auto& p=c.pieces[id];const auto& b=bounds[id];const double angle=(p.turn*256+p.spinYaw)*3.14159265358979323846/2048,cs=std::cos(angle),sn=std::sin(angle);
    for(int x:{b[0],b[1]})for(int z:{b[2],b[3]}){double px=p.x+p.offsetX+(x*cs+z*sn)/65536,pz=p.z+p.offsetZ+(z*cs-x*sn)/65536;minX=std::min(minX,px);maxX=std::max(maxX,px);minZ=std::min(minZ,pz);maxZ=std::max(maxZ,pz);}
   }
   if(int(std::floor(minX/2))<=bucketX&&int(std::floor(maxX/2))>=bucketX&&int(std::floor(minZ/2))<=bucketZ&&int(std::floor(maxZ/2))>=bucketZ)return true;
  }return false;
 }
 void step(const Components& c){
  for(size_t i=0;i<switches.size();i++){auto& s=switches[i];const bool contact=occupied(c,int(i));const bool pulse=contact&&(s.variant==2||!s.consumed);if(pulse&&s.variant!=2)s.consumed=true;stepSwitch(int(i),pulse);}
  // Isolated repeatable Training triggers251/252, independent of tutorial messages.
  const bool on=switches[8].on;stepGate(0,on&&(gates[0].flags&16),!on&&!(gates[0].flags&16));
 }
 void visuals(Scenery& front,Scenery& back,Scenery& blink)const{
  for(size_t i=0;i<switches.size();i++){const auto& s=switches[i];back.instances[i].sprite=blink.instances[i].sprite=s.on?backGreen:s.sprite;}
  for(auto& o:front.instances)for(const auto& l:leaves)if(o.sprite==l.sourceSprite){const auto& f=l.frames.at(gates[l.gate].position);o={f.x,f.y,frontOffset+f.sprite};break;}
 }
};
Interactions decodeInteractions(const std::vector<uint8_t>& bytes,const World& world){
 if(bytes.size()<32||std::memcmp(bytes.data(),"TNPI",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+12)!=9||le32(bytes.data()+16)!=4||le32(bytes.data()+20)!=19||le32(bytes.data()+24)!=7||le32(bytes.data()+28)!=0||bytes.size()!=32+216+112+944+size_t(le32(bytes.data()+8)))throw std::runtime_error("Invalid interaction cache header/length");
 Interactions out;size_t p=32;auto read=[&](){int v=int32_t(le32(bytes.data()+p));p+=4;return v;};
 for(int i=0;i<9;i++){FloorSwitch s{};s.x=read();s.z=read();s.variant=read();s.duration=read();s.sprite=read();s.gate=read();if(s.x<0||s.x>=62||s.z<0||s.z>=62||s.variant<0||s.variant>2||s.duration<1||s.duration>10000||s.sprite<0||s.sprite>=40||s.gate!=(i==8?0:-1))throw std::runtime_error("Invalid switch metadata");out.switches.push_back(s);}
 for(int i=0;i<7;i++){std::array<int,4> b{};for(auto& v:b){v=read();if(v< -8*65536||v>8*65536)throw std::runtime_error("Invalid tank bucket bounds");}if(b[0]>b[1]||b[2]>b[3])throw std::runtime_error("Invalid tank bound order");out.bounds.push_back(b);}
 for(int i=0;i<4;i++){GateLeaf l{};l.sourceSprite=read();l.gate=read();if(l.sourceSprite<0||l.sourceSprite>=40||l.gate!=i/2)throw std::runtime_error("Invalid gate metadata");for(int j=0;j<19;j++){PartPose f{read(),read(),read()};if(f.sprite<1||f.sprite>=77||f.x< -256||f.x>=world.w||f.y< -256||f.y>=world.h)throw std::runtime_error("Invalid gate frame");l.frames.push_back(f);}out.leaves.push_back(l);}
 out.artwork=decodeScenery(std::vector<uint8_t>(bytes.begin()+p,bytes.end()),world.w,world.h);if(out.artwork.sprites.size()!=77||!out.artwork.instances.empty())throw std::runtime_error("Invalid interaction artwork");return out;
}
Interactions loadInteractions(const World& world){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-interactions.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing interaction cache; run build-world.ps1");return decodeInteractions(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world);}
