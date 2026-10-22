#pragma once
// Original global actor table:48c6f0 initializes,485600 pops the free head,
//485820 pushes retired slots onto that head. Private class registries remain
// independent. Semantic provenance below is port metadata, not a native class.
struct ActorProvenance {
 enum Kind {RotateFree=0,Component,Resource,Carrier,Tank,Powerup,Object,Projectile,ProtectionShell,ProtectionWrapper};
 int kind=Object,source=-1;uint32_t reader=0;int offset=-1,subobject=0;
};
struct ActorStartupEvent {int slot=-1;ActorProvenance provenance;};
struct WorldActorLedger {
 static constexpr int Capacity=512,Missing=-1;
 struct Handle {int slot=Missing;uint64_t generation=0;};
 struct Slot {bool live=false;uint64_t generation=0;ActorProvenance provenance;};
 std::array<Slot,Capacity> slots{};std::array<int,Capacity> next{};int freeHead=0,count=0;
 WorldActorLedger(){reset();}
 void reset(){count=0;freeHead=0;for(int i=0;i<Capacity;i++){slots[i].live=false;++slots[i].generation;slots[i].provenance={};next[i]=i+1<Capacity?i+1:Missing;}}
 int available()const{return Capacity-count;}
 bool valid(Handle h)const{return h.slot>=0&&h.slot<Capacity&&slots[h.slot].live&&slots[h.slot].generation==h.generation;}
 Handle handle(int slot)const{return slot>=0&&slot<Capacity&&slots[slot].live?Handle{slot,slots[slot].generation}:Handle{};}
 Handle allocate(ActorProvenance provenance={}){if(freeHead==Missing)return {};const int id=freeHead;freeHead=next[id];next[id]=Missing;auto& s=slots[id];s.live=true;++s.generation;s.provenance=provenance;++count;return handle(id);}
 bool release(Handle h){if(!valid(h))return false;auto& s=slots[h.slot];s.live=false;s.provenance={};next[h.slot]=freeHead;freeHead=h.slot;--count;return true;}
 //485590 is called during startup while the untouched tail is slot511. It
 // moves the free head to that tail without creating/counting an actor.
 bool rotateStartupFree(int expected){if(freeHead!=expected||expected<0||expected>=Capacity||slots[expected].live||next[expected]==Missing||slots[511].live||next[511]!=Missing)return false;freeHead=next[expected];next[511]=expected;next[expected]=Missing;return true;}
 void initialize(const std::vector<ActorStartupEvent>& events){WorldActorLedger candidate=*this;candidate.reset();for(const auto& e:events){if(e.provenance.kind==ActorProvenance::RotateFree){if(!candidate.rotateStartupFree(e.slot))throw std::runtime_error("Invalid startup free-list rotation");}else if(candidate.allocate(e.provenance).slot!=e.slot)throw std::runtime_error("Mixed original actor allocation order");}*this=std::move(candidate);}
 //491680 reads the current table in ascending slot order. Newly allocated
 // higher slots update this pass; reused lower slots wait for the next pass.
 template<class Callback> void visit(Callback callback){for(int i=0;i<Capacity;i++)if(slots[i].live)callback(handle(i),slots[i].provenance);}
};
std::vector<ActorStartupEvent> decodeActorStartup(const std::vector<uint8_t>& bytes,int level,size_t sources){
 if(bytes.size()<24||std::memcmp(bytes.data(),"TNAL",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=uint32_t(level)||le32(bytes.data()+20)!=bytes.size())throw std::runtime_error("Invalid original actor startup package");
 const auto count=le32(bytes.data()+12),occupied=le32(bytes.data()+16);if(count>512||occupied>count||bytes.size()!=24+size_t(count)*24)throw std::runtime_error("Invalid actor startup extent");std::vector<ActorStartupEvent> events;int live=0;
 for(size_t p=24;p<bytes.size();p+=24){ActorStartupEvent e;e.slot=int(le32(bytes.data()+p));auto& a=e.provenance;a.kind=int(le32(bytes.data()+p+4));a.source=int32_t(le32(bytes.data()+p+8));a.reader=le32(bytes.data()+p+12);a.offset=int32_t(le32(bytes.data()+p+16));a.subobject=int(le32(bytes.data()+p+20));if(e.slot<0||e.slot>=512||a.kind<0||a.kind>ActorProvenance::Object||a.source< -1||(a.source>=0&&size_t(a.source)>=sources)||a.reader<0x436000||a.reader>0x438000||a.offset<0||a.subobject<0||a.subobject>12)throw std::runtime_error("Invalid original actor provenance");live+=a.kind!=ActorProvenance::RotateFree;events.push_back(e);}
 if(uint32_t(live)!=occupied)throw std::runtime_error("Mixed actor startup occupancy");WorldActorLedger validation;validation.initialize(events);return events;
}
void actorLedgerTests(const std::vector<ActorStartupEvent>& startup,const std::vector<uint8_t>& bytes,size_t sources){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger ledger;check(ledger.count==0&&ledger.available()==512&&ledger.freeHead==0,"Global original actor pool starts with512 free slots");std::vector<WorldActorLedger::Handle> handles;for(int i=0;i<512;i++)handles.push_back(ledger.allocate());check(handles.front().slot==0&&handles.back().slot==511&&ledger.available()==0&&ledger.allocate().slot<0,"Global allocator fills ascending slots and refuses exhausted allocation");check(ledger.release(handles[9])&&ledger.release(handles[300])&&ledger.available()==2,"Retiring global actors returns capacity");const auto first=ledger.allocate(),second=ledger.allocate();check(first.slot==300&&second.slot==9&&ledger.count==512,"Global free list reuses most recently retired slot first");check(!ledger.valid(handles[9])&&!ledger.release(handles[9])&&ledger.valid(second),"Generation guard cannot retire a new actor through an obsolete portable handle");check(!ledger.release({})&&ledger.count==512,"Invalid handle cannot corrupt global capacity");ledger.reset();check(!ledger.valid(second)&&ledger.available()==512&&ledger.allocate().slot==0,"Reset invalidates retained portable handles and restores original initial order");
 ledger.initialize(startup);check(startup.size()==172&&ledger.count==171&&ledger.available()==341&&ledger.freeHead==172,"Source startup reconstructs171 actual actors rather than treating the crane gap as occupied");check(!ledger.slots[51].live&&!ledger.valid(ledger.handle(51))&&startup[51].provenance.kind==0,"Crane free-head rotation creates no active actor");check(ledger.slots[53].provenance.kind==ActorProvenance::Tank&&ledger.slots[54].provenance.kind==ActorProvenance::Component&&ledger.slots[155].provenance.subobject==8&&ledger.slots[158].provenance.subobject==1,"Saved wrapper-before-members and factory child-before-wrapper order remain distinct");std::vector<int> visited;ledger.visit([&](auto h,const auto&){visited.push_back(h.slot);});check(visited.size()==171&&visited.front()==0&&visited.back()==171&&std::is_sorted(visited.begin(),visited.end())&&std::find(visited.begin(),visited.end(),51)==visited.end(),"Native update iteration uses ascending active table slots and skips the free crane gap");bool sequence=true;for(int i=172;i<512;i++)sequence&=ledger.allocate().slot==i;check(sequence&&ledger.available()==1&&ledger.freeHead==51,"Rotated crane gap stays behind the entire untouched startup free tail");check(ledger.allocate().slot==51&&ledger.available()==0&&ledger.allocate().slot<0,"Original final free slot remains reusable at the full512 actor limit");
 ledger.reset();const auto a=ledger.allocate(),b=ledger.allocate(),c=ledger.allocate();std::vector<int> order;bool changed=false;ledger.visit([&](auto h,const auto&){order.push_back(h.slot);if(h.slot==b.slot&&!changed){changed=true;ledger.release(a);ledger.release(c);ledger.allocate();ledger.allocate();ledger.allocate();}});check(order==std::vector<int>({0,1,2,3}),"Native actor pass sees newly reused higher slots once and does not revisit a lower reused slot");check(!ledger.valid(a)&&ledger.count==4,"Same-pass reuse preserves generation and occupancy accounting");
 ledger.initialize(startup);const auto before=ledger.handle(0);auto malformed=startup;malformed[53].slot=52;bool refused=false;try{ledger.initialize(malformed);}catch(const std::exception&){refused=true;}check(refused&&ledger.valid(before)&&ledger.count==171,"Malformed allocation replay fails atomically without replacing a valid ledger");
 for(int mode=0;mode<8;mode++){auto corrupt=bytes;if(mode==0)corrupt.pop_back();if(mode==1)corrupt[8]=24;if(mode==2)corrupt[16]=172;if(mode==3)corrupt[24]=1;if(mode==4)corrupt[24+51*24+4]=1;if(mode==5)for(int k=0;k<4;k++)corrupt[24+12+k]=0;if(mode==6)corrupt[24+20]=14;if(mode==7){for(int k=0;k<4;k++)corrupt[24+8+k]=0x7f;}refused=false;try{decodeActorStartup(corrupt,0,sources);}catch(const std::exception&){refused=true;}check(refused,"Source actor package rejects truncated, mixed, malformed or incorrectly rotated constructor provenance");}
 std::cout<<checks<<" global actor ledger and source startup checks passed\n";
}
