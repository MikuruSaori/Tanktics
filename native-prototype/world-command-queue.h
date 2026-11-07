#pragma once
//418c90/418e50 eleven-byte commands.4920f0 consumes signed24.8 point
// coordinates, actor IDs and force provenance without replacing other modes.
struct NativeCommandPacket {
 std::array<uint8_t,11> bytes{};
 int operation()const{return bytes[0]&15;}
 int owner()const{return (bytes[0]>>4)&3;}
 int actor()const{return word(1)&1023;}
 uint16_t word(int at)const{return uint16_t(bytes[at])|uint16_t(bytes[at+1])<<8;}
 int16_t signedWord(int at)const{return int16_t(word(at));}
 void word(int at,uint16_t value){bytes[at]=uint8_t(value);bytes[at+1]=uint8_t(value>>8);}
 static NativeCommandPacket base(int operation,int actor,int owner){
  if(operation<0||operation>15||actor<0||actor>=512||owner<0||owner>=4)throw std::runtime_error("Invalid native command identity");
  NativeCommandPacket out;out.bytes[0]=uint8_t(operation|(owner<<4));out.word(1,uint16_t(actor));return out;
 }
 static NativeCommandPacket move(int actor,int owner,int32_t x,int32_t z,int32_t radius){
  auto out=base(6,actor,owner);out.word(5,uint16_t(x/256));out.word(7,uint16_t(z/256));out.word(9,uint16_t(radius/256));return out;
 }
 //418c90 mode1 retains the raw target UID, with its radius in word7.
 static NativeCommandPacket moveActor(int actor,int owner,uint16_t target,int32_t radius){auto out=base(6,actor,owner);out.word(3,1);out.word(5,target);out.word(7,uint16_t(radius/256));return out;}
 //418de0 emits only operation12 and the checked tank/player identity.
 static NativeCommandPacket unload(int actor,int owner){return base(12,actor,owner);}
 static NativeCommandPacket pointAttack(int actor,int owner,const std::array<int32_t,3>& point){auto out=base(9,actor,owner);for(int i=0;i<3;i++)out.word(3+i*2,uint16_t(point[i]/256));return out;}
 static NativeCommandPacket attack(int actor,int owner,int target,bool forced){
  if(target<0||target>=512)throw std::runtime_error("Invalid native command target");auto out=base(8,actor,owner);out.word(3,uint16_t(target));out.bytes[5]=uint8_t(forced);return out;
 }
};
static_assert(sizeof(NativeCommandPacket)==11,"Native command wire format must remain eleven bytes");
//418900 pending capacity128;4189b0 publishes only after the world frame.
//418960 drains the published buffer before actor callbacks. The original
// consumer storage also supports network aggregation; this is its local path.
template<class T> struct NativeCommandQueue {
 static constexpr size_t Capacity=128;
 std::array<T,Capacity> pending{},committed{};size_t pendingCount=0,committedCount=0,cursor=0;uint32_t frames=0;
 bool push(const T& value){if(pendingCount==Capacity)return false;pending[pendingCount++]=value;return true;}
 bool pop(T& value){if(cursor==committedCount)return false;value=committed[cursor++];return true;}
 void commit(){committedCount=pendingCount;cursor=0;for(size_t i=0;i<pendingCount;i++){committed[i]=pending[i];pending[i]={};}pendingCount=0;++frames;}
 void clear(){pending={};committed={};pendingCount=committedCount=cursor=frames=0;}
 template<class Predicate> bool contains(Predicate predicate)const{for(size_t i=0;i<pendingCount;i++)if(predicate(pending[i]))return true;for(size_t i=cursor;i<committedCount;i++)if(predicate(committed[i]))return true;return false;}
 template<class Predicate> const T* last(Predicate predicate)const{for(size_t i=pendingCount;i>0;i--)if(predicate(pending[i-1]))return &pending[i-1];for(size_t i=committedCount;i>cursor;i--)if(predicate(committed[i-1]))return &committed[i-1];return nullptr;}
};
void nativeCommandQueueTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(int actor:{0,255,256,511})for(int owner=0;owner<4;owner++){
  const auto packet=NativeCommandPacket::move(actor,owner,-65537,3*65536+255,362*1024);
  check(packet.operation()==6&&packet.actor()==actor&&packet.owner()==owner,"Native move command retains opcode, owner and full actor UID");
  check(packet.bytes[3]==0&&packet.bytes[4]==0&&packet.signedWord(5)==-256&&packet.signedWord(7)==768&&packet.signedWord(9)==1448,"Native point packet truncates signed fixed coordinates toward zero and preserves group radius");
  const auto follow=NativeCommandPacket::moveActor(actor,owner,511,-65537);check(follow.operation()==6&&follow.actor()==actor&&follow.owner()==owner&&follow.word(3)==1&&follow.word(5)==511&&follow.signedWord(7)==-256&&!follow.word(9),"Original actor-move6 retains raw target and uses its distinct signed radius field");
  const auto unload=NativeCommandPacket::unload(actor,owner);auto expectedUnload=std::array<uint8_t,11>{};expectedUnload[0]=uint8_t(12|(owner<<4));expectedUnload[1]=uint8_t(actor);expectedUnload[2]=uint8_t(actor>>8);check(unload.bytes==expectedUnload,"Original unload12 packet has only owner/opcode and tank identity, with all payload bytes zero");
  const auto pointAttack=NativeCommandPacket::pointAttack(actor,owner,{-65537,3*65536+255,127*65536+255});check(pointAttack.operation()==9&&pointAttack.actor()==actor&&pointAttack.owner()==owner&&pointAttack.signedWord(3)==-256&&pointAttack.signedWord(5)==768&&pointAttack.signedWord(7)==32512&&!pointAttack.word(9),"Original point-attack9 retains XYZ in separate signed24.8 fields and zero trailing bytes");
  for(bool forced:{false,true}){const auto attack=NativeCommandPacket::attack(actor,owner,511,forced);check(attack.operation()==8&&attack.actor()==actor&&attack.word(3)==511&&attack.bytes[5]==uint8_t(forced)&&attack.word(7)==0&&attack.word(9)==0,"Native actor attack uses its separate target and forced byte without point-field contamination");}
 }
 const auto exact=NativeCommandPacket::move(511,2,-65537,3*65536+255,362*1024);check(exact.bytes==std::array<uint8_t,11>{{0x26,0xff,1,0,0,0,0xff,0,3,0xa8,5}},"Native point command matches the recovered eleven-byte little-endian wire layout");
 NativeCommandQueue<int> queue;int out=-1;for(int i=0;i<128;i++)check(queue.push(i),"Native local producer admits exactly128 pending commands");check(!queue.push(999)&&queue.pendingCount==128&&!queue.pop(out),"Full producer refuses extra commands and none are visible before publication");
 queue.commit();check(queue.frames==1&&!queue.pendingCount&&queue.committedCount==128,"End-of-frame publication resets producer and starts ordered receipt");check(queue.push(200)&&queue.contains([](int n){return n==200;}),"A new frame can queue another command while the published frame is being consumed");for(int i=0;i<128;i++)check(queue.pop(out)&&out==i,"Native committed commands retain FIFO ordering");check(!queue.pop(out)&&queue.pendingCount==1,"Drain cannot consume commands created for the next frame");queue.commit();check(queue.pop(out)&&out==200&&!queue.pop(out),"Following publication exposes the new command once");queue.push(300);queue.commit();queue.push(400);queue.commit();check(queue.pop(out)&&out==400&&!queue.pop(out),"Native publication replaces an unread committed frame rather than accumulating it");queue.clear();check(!queue.frames&&!queue.pendingCount&&!queue.committedCount&&!queue.pop(out),"Native command reset clears both buffers and its frame counter");
 std::cout<<checks<<" native eleven-byte command codec and frame queue checks passed\n";
}
