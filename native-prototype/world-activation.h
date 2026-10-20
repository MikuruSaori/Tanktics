#pragma once
// Recovered construction/attachment state, separate from retained source data.
// This does not claim full original order processing or simulation coverage.
struct ActivationPlayer {int owner,era,control,color,team;};
struct ActivationSetup {int level,dimension;std::vector<ActivationPlayer> players;std::vector<std::array<int,2>> partEras;};
ActivationSetup decodeActivationSetup(const std::vector<uint8_t>& b,int level,int dimension){
 if(b.size()<24||std::memcmp(b.data(),"TNAP",4)||le32(b.data()+4)!=2||le32(b.data()+8)!=uint32_t(level)||le32(b.data()+12)!=uint32_t(dimension))throw std::runtime_error("Invalid activation setup identity");
 const auto count=le32(b.data()+16);if(!count||count>4||b.size()<24+size_t(count)*20)throw std::runtime_error("Invalid activation player count");ActivationSetup setup{level,dimension,{},{}};
 for(uint32_t i=0;i<count;i++){const auto p=b.data()+20+i*20;ActivationPlayer player{int(le32(p)),int(le32(p+4)),int(le32(p+8)),int(le32(p+12)),int(le32(p+16))};if(player.owner!=int(i)||player.era<0||player.era>4||player.control<0||player.control>2||player.color<0||player.color>255||player.team<0||player.team>255)throw std::runtime_error("Invalid activation player");setup.players.push_back(player);}
 const size_t tail=20+size_t(count)*20;const auto parts=le32(b.data()+tail);if(parts>2048||b.size()!=tail+4+size_t(parts)*8)throw std::runtime_error("Invalid activation part eras");int previous=-1;
 for(uint32_t i=0;i<parts;i++){const int entity=int(le32(b.data()+tail+4+i*8)),era=int(le32(b.data()+tail+8+i*8));if(entity<=previous||entity>=2048||era<0||era>5)throw std::runtime_error("Invalid activation era binding");setup.partEras.push_back({entity,era});previous=entity;}return setup;
}
struct CarrierActivation {int source=-1,owner=-1,era=-1,control=-1;std::array<int32_t,3> sourcePosition{};bool initialized=false;};
struct PartActivation {
 uint32_t sourceFlags=0;int sourceState=0,parent=-1;
 // Attached members are freshly constructed (state bit8, lock bit0 clear).
 // Bit16 is the constructor's era-mismatch marker; no era-table guess is used.
 int state=0,stateKnownMask=255;bool independent=true,serializedApplied=true;
 int runtimeGroup=-1,carrierSource=-1; // Original parent above remains immutable provenance.
 int factorySource=-1;
};
struct AssemblyActivation {
 int source=-1,group=-1,owner=-1,control=-1,tracks=-1,radar=-1,power=0,load=0,radarSpeed=0;
 uint32_t commandFlags=0;bool initialized=false,registered=false,ready=false;
 HealthTotals health;
 TankStatus status;
 bool playerOrders(int player,bool controlsEnabled=true,bool carried=false)const{return initialized&&registered&&ready&&owner==player&&control==0&&controlsEnabled&&!carried;}
};
struct EntityActivation {
 std::vector<PartActivation> parts;std::vector<AssemblyActivation> assemblies;std::vector<CarrierActivation> carriers;
 const AssemblyActivation* assembly(int group)const{for(const auto& a:assemblies)if(a.group==group)return &a;return nullptr;}
 bool playerOrders(int group,int player,bool controls=true,bool carried=false)const{const auto* a=assembly(group);return a&&a->playerOrders(player,controls,carried);}
};
