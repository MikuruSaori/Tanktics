#pragma once
//486fc0/4876a0 select shell programs before private flag/audio/protection.
//The historical profile name is retained for constructor callers.
struct NativeReceiverCloseProfile {
 struct Plan {NativeModelGraphicClock clock;int model=0,bank=0,sample=100;};
 template<class Read> static bool prepare(int era,const NativeModelGraphicClock& before,Read&& read,Plan& output,bool open=false){constexpr int closed[]={0x1006,0x1006,0x2006,0x3005,0x4001},opened[]={0x1005,0x1005,0x2005,0x3004,0x4000},sounds[]={100,11,9,13,57};if(era<0||era>4)return false;const int selector=open?opened[era]:closed[era];const auto* program=read(uint16_t(selector));if(!program)return false;Plan next;next.clock=before;next.bank=era;next.sample=sounds[era];if(!next.clock.start(uint16_t(selector),*program,next.model))return false;output=next;return true;}
};
//488650 attaches31,32,33 by PREPENDING through4833b0.4876a0 reads
//root.first(33) and shell.next(31): opened Ymin31/Ymax33, not reversed.
struct NativeReceiverBounds {
 static std::array<int32_t,6> compose(const std::array<std::array<int32_t,6>,3>& children,bool open){std::array<int32_t,6> out{};for(int axis:{0,2}){out[axis*2]=std::min({children[0][axis*2],children[1][axis*2],children[2][axis*2]});out[axis*2+1]=std::max({children[0][axis*2+1],children[1][axis*2+1],children[2][axis*2+1]});}out[2]=children[0][2];out[3]=open?children[2][3]:ModelEffect::add(children[1][3],int32_t(uint32_t(children[0][3])-uint32_t(children[1][2])));return out;}
};
struct ReceiverModelBinding {int era=0,open=0,close=0,sound=0;};
struct ReceiverModelCatalog {std::vector<ReceiverModelBinding> bindings;std::vector<ModelEffectProgram> programs;std::vector<int> frameMeshes;PartMeshes meshes;};
ReceiverModelCatalog decodeReceiverModels(const std::vector<uint8_t>& bytes){
 if(bytes.size()<24||bytes.size()>4*1024*1024||std::memcmp(bytes.data(),"TNRA",4)||le32(bytes.data()+4)!=1)throw std::runtime_error("Invalid receiver model catalog");
 const int bindings=int(le32(bytes.data()+8)),programs=int(le32(bytes.data()+12)),meshes=int(le32(bytes.data()+16));const size_t geometry=le32(bytes.data()+20);if(bindings<1||bindings>5||programs<2||programs>10||meshes<10||meshes>50||geometry>bytes.size()-24)throw std::runtime_error("Invalid receiver model counts");size_t at=24;auto read=[&](){if(at+4>bytes.size()-geometry)throw std::runtime_error("Truncated receiver model metadata");const int value=int(le32(bytes.data()+at));at+=4;return value;};ReceiverModelCatalog out;std::array<bool,5> seen{};
 for(int i=0;i<bindings;i++){ReceiverModelBinding b{read(),read(),read(),read()};if(b.era<0||b.era>=5||seen[b.era]||b.open<0||b.open>=programs||b.close<0||b.close>=programs||b.open==b.close||b.sound<0||b.sound>255)throw std::runtime_error("Mixed receiver era binding");seen[b.era]=true;out.bindings.push_back(b);}
 for(int i=0;i<programs;i++){ModelEffectProgram program;program.selector=read();program.flags=read();const int count=read();if(program.selector<0||program.selector>0x4fff||program.flags!=20||count!=10)throw std::runtime_error("Mixed receiver animation program");for(int frame=0;frame<count;frame++){const int model=read(),dwell=read(),mesh=read();if(model<0||model>=980||dwell!=1||mesh<0||mesh>=meshes)throw std::runtime_error("Invalid receiver animation frame");program.frames.push_back({model,dwell});out.frameMeshes.push_back(mesh);}out.programs.push_back(std::move(program));}
 if(at+geometry!=bytes.size())throw std::runtime_error("Trailing receiver model metadata");out.meshes=decodePartMeshes(std::vector<uint8_t>(bytes.begin()+at,bytes.end()),meshes);for(size_t i=0;i<out.programs.size();i++)for(int frame=0;frame<10;frame++)if(out.meshes.parts[out.frameMeshes[i*10+frame]].model!=out.programs[i].frames[frame][0])throw std::runtime_error("Mixed receiver frame geometry");
 const int open[]={0x1005,0x1005,0x2005,0x3004,0x4000},close[]={0x1006,0x1006,0x2006,0x3005,0x4001},sounds[]={100,11,9,13,57};for(const auto& b:out.bindings){const auto& a=out.programs[b.open];const auto& c=out.programs[b.close];if(a.selector!=open[b.era]||c.selector!=close[b.era]||b.sound!=sounds[b.era])throw std::runtime_error("Mixed original receiver program identity");for(int i=0;i<10;i++)if(a.frames[i]!=c.frames[9-i])throw std::runtime_error("Receiver close geometry must reverse opening");}return out;
}
//4922e0 binds class32/33 to494d80/494da0. Each callback adds a
//signed word to logical yaw then calls485510; this is not a graphic tick.
struct NativeReceiverRotationProfile {static bool next(int cls,int16_t before,int16_t& after){if(cls!=32&&cls!=33)return false;after=int16_t(uint16_t(uint16_t(before)+uint16_t(cls==32?125:-56)));return true;}};
struct ReceiverMechanicalState {
 bool closed=true;int shellYaw=0,coreYaw=0;ModelAnimationClock clock;std::weak_ptr<void> nativeRotationOwner;
 void request(bool open,const ReceiverModelBinding& binding,const ReceiverModelCatalog& catalog){closed=!open;const int program=open?binding.open:binding.close;clock.start(program,catalog.programs.at(program));}
 void step(const ReceiverModelCatalog& catalog){if(nativeRotationOwner.expired()){shellYaw=(shellYaw+125)&4095;coreYaw=(coreYaw-56)&4095;}if(clock.program>=0)clock.step(catalog.programs.at(clock.program));}
};
struct ReceiverRuntime {
 //4812b0 retains mutated child angles/matrices between separate leaf deaths.
 std::array<int,2> destructionYaw{};std::array<PartRotation,2> destructionMatrices{};
 int obstacle=-1;bool retiring=false,effectsEmitted=false,nativeBoundsDisabled=false; /*4876a0 bounds persist after re-enabling.*/CompoundHealth health;std::array<ContactObstacle,3> contacts{};
 int source=-1,binding=-1,base=-1,shell=-1,core=-1,sprite=-1;std::array<int32_t,6> nativeBounds{};std::array<uint32_t,3> nativeProtectionBits{};std::array<NativeActorCachedPose,4> nativePoses{};std::array<uint32_t,4> nativePoseFlags{};ReceiverMechanicalState state;std::array<int,9> cached{-1,-1,-1,-1,-1,-1,-1,-1,-1};SceneryInstance pose{};
};
