#pragma once
// Class17 is the single transmitter beside the factory, separate from the
// compound hostile receiver and the factory's output satellite.
//Owns common1DC transform, saved-placement/applied pose, recovered80000000/200 bits and private byte1. Other
//full native17 flags/velocity/mode use the existing LevelSimulation nativeDeviceMotion owner.
struct NativeTransmitterCommonState {WorldActorLedger::Handle actor;NativeActorTransformClock transform;NativeActorCachedPose pose;NativeActorLiquidState liquidState;NativeLiquidShadowState liquidShadow;IgnitionStatus nativeBurn;PartHealth health{0,0,0,0,0,true};ActorRecovery recovery;ActorGraphicFeedback feedback;NativeActorPickupClock pickupRestore{0,0,true,true};uint8_t projectionFlags=0,interactionMarker=255,pulseTicks=0;bool nativeGraphicFeedbackOwned=false;int actorPickupCategory=4;bool known=false,boundsDisabled=false;uint8_t privateFlags=0;uint32_t mainBits=0x200u;std::array<int32_t,6> bounds{},savedBounds{};};
struct NativeTransmitterTransitionProfile {
 struct Plan {NativeModelGraphicClock clock;int model=0,offModel=0,bank=0,sample=100;};
 template<class Read> static bool prepare(int era,bool active,const NativeModelGraphicClock& before,Read&& read,Plan& output){constexpr int selectors[]={1,0x1002,0x2002,0x3001},models[]={100,240,379,513},sounds[]={10,8,6,10};if(era<0||era>3)return false;const int selector=selectors[era]+(active?1:2);const auto* p=read(uint16_t(selector));if(!p)return false;Plan next;next.clock=before;next.offModel=models[era]+14;next.bank=era;next.sample=sounds[era];if(!next.clock.start(uint16_t(selector),*p,next.model))return false;output=next;return true;}
 static std::array<int32_t,6> offBounds(std::array<int32_t,6> bounds){for(int axis:{0,2}){bounds[axis*2]=std::max(bounds[axis*2],-55705);bounds[axis*2+1]=std::min(bounds[axis*2+1],55705);}return bounds;}
};
struct TransmitterBinding {int era,idle,activate,deactivate,sound;};
struct TransmitterProgram : ModelEffectProgram {std::vector<int> frameMeshes;};
struct TransmitterCatalog {std::vector<TransmitterBinding> bindings;std::vector<TransmitterProgram> programs;PartMeshes meshes;};
TransmitterCatalog decodeTransmitterCatalog(const std::vector<uint8_t>& bytes){
 if(bytes.size()<24||bytes.size()>4*1024*1024||std::memcmp(bytes.data(),"TNTR",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=4||le32(bytes.data()+12)!=12||le32(bytes.data()+16)!=60)throw std::runtime_error("Invalid original transmitter catalog");
 const size_t geometry=le32(bytes.data()+20);if(geometry>bytes.size()-24)throw std::runtime_error("Invalid transmitter geometry span");size_t at=24;
 auto read=[&](){if(at>bytes.size()-geometry||bytes.size()-geometry-at<4)throw std::runtime_error("Truncated transmitter metadata");const auto value=le32(bytes.data()+at);at+=4;return int(value);};
 TransmitterCatalog out;const int selectors[]={1,0x1002,0x2002,0x3001},models[]={100,240,379,513},sounds[]={10,8,6,10};
 for(int era=0;era<4;era++){TransmitterBinding b{read(),read(),read(),read(),read()};if(b.era!=era||b.idle!=era*3||b.activate!=era*3+1||b.deactivate!=era*3+2||b.sound!=sounds[era])throw std::runtime_error("Mixed original transmitter binding");out.bindings.push_back(b);}
 for(int era=0;era<4;era++)for(int mode=0;mode<3;mode++){
  TransmitterProgram p;p.selector=read();p.flags=read();const int count=read();if(p.selector!=selectors[era]+mode||p.flags!=(mode?20:era?11:10)||count!=(mode?10:5))throw std::runtime_error("Mixed original transmitter sequence");
  for(int frame=0;frame<count;frame++){const int model=read(),dwell=read(),mesh=read(),expected=models[era]+(mode==0?frame:mode==1?14-frame:5+frame);if(model!=expected||dwell!=1||mesh<0||mesh>=60)throw std::runtime_error("Invalid transmitter frame");p.frames.push_back({model,dwell});p.frameMeshes.push_back(mesh);}out.programs.push_back(std::move(p));
 }
 if(at+geometry!=bytes.size())throw std::runtime_error("Trailing transmitter metadata");out.meshes=decodePartMeshes(std::vector<uint8_t>(bytes.begin()+at,bytes.end()),60);
 for(const auto& program:out.programs)for(size_t frame=0;frame<program.frames.size();frame++)if(out.meshes.parts[program.frameMeshes[frame]].model!=program.frames[frame][0])throw std::runtime_error("Mixed transmitter frame geometry");return out;
}
//425bb0 advances graphic clocks before class17 actor dispatch.494cf0
//restarts a finished active idle in that same visit, without an extra held frame.
//Stone Age's five-frame
// stream is not marked looping; preserve its restart instead of changing flags.
struct TransmitterPresentation {
 bool disabled=false;ModelAnimationClock clock;
 void initialize(bool off,const TransmitterBinding& b,const TransmitterCatalog& catalog){disabled=off;if(off)clock.start(b.deactivate,catalog.programs.at(b.deactivate));}
 bool request(bool active,const TransmitterBinding& b,const TransmitterCatalog& catalog){if(disabled==!active)return false;disabled=!active;const int program=active?b.activate:b.deactivate;clock.start(program,catalog.programs.at(program));return true;}
 void step(const TransmitterBinding& b,const TransmitterCatalog& catalog){if(!clock.nativeOwner.expired())return;if(clock.program>=0)clock.step(catalog.programs.at(clock.program));if(!disabled&&!clock.active)clock.start(b.idle,catalog.programs.at(b.idle));}
 int mesh(const TransmitterBinding& b,const TransmitterCatalog& catalog)const{const int program=clock.program<0?b.idle:clock.program,frame=clock.program<0?0:clock.frame;return catalog.programs.at(program).frameMeshes.at(frame);}
};
struct TransmitterRuntime {int source=-1,sprite=-1,binding=-1,cachedMesh=-1;bool nativeBoundsDisabled=false;uint32_t nativeMainBits=0x200u;std::array<int32_t,6> nativeBounds{};const NativeTransmitterCommonState* nativeCommon=nullptr;TransmitterPresentation state;};
const TransmitterCatalog& sharedTransmitterCatalog(){static const auto catalog=[](){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-transmitter-models.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original transmitter model catalog; prepare-level.cjs L:0 --transmitters");return decodeTransmitterCatalog(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}();return catalog;}
