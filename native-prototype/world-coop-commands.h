#pragma once
#include <array>
#include <cstdint>
#include <optional>

// Port modernization, not an original network protocol. A transport must bind
// its connection to Peer; the sender cannot select a peer or faction in bytes.
struct CoopCommandSession {
 static constexpr uint16_t Version=1;
 static constexpr size_t WireSize=44;
 enum class Kind:uint8_t {Move=1,Stop=2};
 enum class SaddleColor {Red,Green};
 struct Peer {int index=-1;uint64_t generation=0;};
 struct Input {Kind kind=Kind::Move;uint64_t epoch=0,sequence=0;WorldActorLedger::Handle actor;int32_t x=0,z=0;}; // Signed24.8 coordinates.
 struct Participant {bool joined=false;uint64_t generation=0,lastSequence=0;};
 enum class Result {Accepted,InvalidPeer,WrongEpoch,Duplicate,Malformed,NotReady,InvalidActor,WrongFaction,BlockedDestination,QueueFull};
 std::array<Participant,2> players{};uint64_t epoch=0;int faction=-1;
 Peer begin(uint64_t levelEpoch,int owner){end();if(!levelEpoch||owner<0||owner>=4)return {};epoch=levelEpoch;faction=owner;players[0].joined=true;return {0,players[0].generation};}
 void end(){epoch=0;faction=-1;for(auto& p:players){p.joined=false;p.lastSequence=0;++p.generation;}}
 std::optional<Peer> join(){if(!epoch||players[1].joined)return {};auto& p=players[1];++p.generation;p.joined=true;p.lastSequence=0;return Peer{1,p.generation};}
 bool valid(Peer peer)const{return epoch&&peer.index>=0&&peer.index<2&&players[peer.index].joined&&players[peer.index].generation==peer.generation;}
 void leave(Peer peer){if(!valid(peer))return;if(peer.index==0){end();return;}auto& p=players[peer.index];p.joined=false;p.lastSequence=0;++p.generation;}
 static SaddleColor saddleColor(int player){return player==0?SaddleColor::Red:SaddleColor::Green;}
 static bool canonical(const Input& in){
  if(!in.epoch||!in.sequence||in.actor.slot<0||in.actor.slot>=WorldActorLedger::Capacity||!in.actor.generation)return false;
  if(in.kind==Kind::Stop)return in.x==0&&in.z==0;
  return in.kind==Kind::Move&&in.x>=-32768&&in.x<=32767&&in.z>=-32768&&in.z<=32767;
 }
 Result inspect(Peer peer,const Input& in)const{if(!valid(peer))return Result::InvalidPeer;if(in.epoch!=epoch)return Result::WrongEpoch;if(!canonical(in))return Result::Malformed;if(in.sequence<=players[peer.index].lastSequence)return Result::Duplicate;return Result::Accepted;}
 void accepted(Peer peer,const Input& in){players[peer.index].lastSequence=in.sequence;} // Only after native enqueue succeeds.
 static std::array<uint8_t,WireSize> encode(const Input& in){
  std::array<uint8_t,WireSize> out{};out[0]='T';out[1]='C';out[2]='O';out[3]='P';
  const auto put=[&](size_t at,uint64_t n,size_t count){for(size_t i=0;i<count;i++)out[at+i]=uint8_t(n>>(8*i));};
  put(4,Version,2);out[6]=uint8_t(in.kind);put(8,in.epoch,8);put(16,in.sequence,8);put(24,uint16_t(in.actor.slot),2);put(28,in.actor.generation,8);put(36,uint32_t(in.x),4);put(40,uint32_t(in.z),4);return out;
 }
 static std::optional<Input> decode(const uint8_t* bytes,size_t size){
  if(!bytes||size!=WireSize||bytes[0]!='T'||bytes[1]!='C'||bytes[2]!='O'||bytes[3]!='P'||bytes[7]||bytes[26]||bytes[27])return {};
  const auto get=[&](size_t at,size_t count){uint64_t out=0;for(size_t i=0;i<count;i++)out|=uint64_t(bytes[at+i])<<(8*i);return out;};
  if(get(4,2)!=Version)return {};
  const auto signed32=[](uint64_t n){return int32_t(n<=0x7fffffffULL?int64_t(n):int64_t(n)-0x100000000LL);};
  Input in;in.kind=Kind(bytes[6]);in.epoch=get(8,8);in.sequence=get(16,8);in.actor={int(get(24,2)),get(28,8)};in.x=signed32(get(36,4));in.z=signed32(get(40,4));if(!canonical(in))return {};return in;
 }
};
