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
 struct Slot {bool live=false,nativeTankPoseCommitted=false;uint64_t generation=0;ActorProvenance provenance;int nativeClass=-1,nativeTankIndex=-1,nativePathIndex=-1,nativeResourceCategory=-1;uint16_t nativeSpatialFlags=0;};
 //48cda0 zeroes549088 once per scene;48c390 publishes cleanup results.
 //Allocation and direct release preserve the previous byte across UID reuse.
 std::array<uint8_t,Capacity> nativeCleanupResults{};
 bool nativeCleanupResult(uint16_t uid,uint8_t& result)const{if(uid>=Capacity)return false;result=nativeCleanupResults[uid];return true;}
 std::array<int,ActorProvenance::ProtectionWrapper+1> kindCounts{};std::array<Slot,Capacity> slots{};std::array<int,Capacity> next{},activePrevious{},activeNext{};int freeHead=0,activeHead=Missing,count=0;
 std::array<Handle,96> nativeTanks{};int nativeTankCursor=0,nativeTankCount=0;
 //485ab0 allocates a separate4a2ab0 descriptor and stores its ID at private+e0.
 //4a2ae0 rewinds this allocator to the freed ID;4857e0 does not rewind the
 //tank-private allocator. Never index5ad018 with the private tank ID.
 std::array<Handle,96> nativePaths{};int nativePathCursor=0,nativePathCount=0;
 std::array<uint64_t,96> nativePathGenerations{}; //Port guard for reallocating a descriptor to the same live actor.
 std::function<void(Handle)> nativeTankRetiring;
 WorldActorLedger(){reset();}
 void reset(){nativeCleanupResults.fill(0);if(nativeTankRetiring)for(const auto h:nativeTanks)if(nativeTankIndex(h)>=0)nativeTankRetiring(h);nativeTanks.fill(Handle{});nativeTankCursor=nativeTankCount=0;nativePaths.fill(Handle{});nativePathCursor=nativePathCount=0;count=0;freeHead=0;activeHead=Missing;kindCounts.fill(0);for(int i=0;i<Capacity;i++){slots[i].live=false;++slots[i].generation;slots[i].provenance={};slots[i].nativeClass=slots[i].nativeTankIndex=slots[i].nativePathIndex=slots[i].nativeResourceCategory=-1;slots[i].nativeSpatialFlags=0;slots[i].nativeTankPoseCommitted=false;next[i]=i+1<Capacity?i+1:Missing;activePrevious[i]=activeNext[i]=Missing;}}
 int available()const{return Capacity-count;}
 int countKind(int kind)const{return kind>=0&&kind<int(kindCounts.size())?kindCounts[kind]:0;}
 bool valid(Handle h)const{return h.slot>=0&&h.slot<Capacity&&slots[h.slot].live&&slots[h.slot].generation==h.generation;}
 Handle handle(int slot)const{return slot>=0&&slot<Capacity&&slots[slot].live?Handle{slot,slots[slot].generation}:Handle{};}
 int nativeTankAvailable()const{return int(nativeTanks.size())-nativeTankCount;}
 int nativePathAvailable()const{return int(nativePaths.size())-nativePathCount;}
 int nativePathIndex(Handle h)const{if(!valid(h))return -1;const auto& slot=slots[h.slot];const int index=slot.nativePathIndex;if(slot.nativeClass!=2||index<0||index>=int(nativePaths.size()))return -1;const auto owner=nativePaths[index];return owner.slot==h.slot&&owner.generation==h.generation?index:-1;}
 bool bindPathDescriptor(Handle h){if(nativePathIndex(h)>=0)return true;if(!valid(h)||slots[h.slot].nativeClass!=2||!nativePathAvailable())return false;while(nativePaths[nativePathCursor].slot!=Missing)nativePathCursor=(nativePathCursor+1)%int(nativePaths.size());nativePaths[nativePathCursor]=h;if(++nativePathGenerations[nativePathCursor]==0)++nativePathGenerations[nativePathCursor];slots[h.slot].nativePathIndex=nativePathCursor;++nativePathCount;return true;}
 void releasePathDescriptor(Handle h){const int index=nativePathIndex(h);if(index>=0){nativePaths[index]={};nativePathCursor=index;--nativePathCount;}if(valid(h))slots[h.slot].nativePathIndex=-1;}
 //48c840 zeroes constructor bounds;49bf00/49c2e0 establishes the
 //half-unit footprint on the first pose pass. Contact-built49cc60 calls
 //49c2e0 immediately. This does not describe cached spatial-bucket links.
 bool commitNativeTankPose(Handle h){if(!valid(h)||slots[h.slot].nativeClass!=2)return false;slots[h.slot].nativeTankPoseCommitted=true;return true;}
 //488d40 initializes resource private byte0 separately from subtype byte1.
 //Only a recovered constructor/transition may supply it; semantic provenance,
 //pickup category, sheep color and sheep controller mode cannot substitute.
 bool bindNativeResourceCategory(Handle h,int category){if(!valid(h)||slots[h.slot].nativeClass!=9||category<0||category>255)return false;slots[h.slot].nativeResourceCategory=category;return true;}
 int nativeTankIndex(Handle h)const{if(!valid(h))return -1;const auto& slot=slots[h.slot];const int index=slot.nativeTankIndex;if(slot.nativeClass!=2||index<0||index>=int(nativeTanks.size()))return -1;const auto current=nativeTanks[index];return current.slot==h.slot&&current.generation==h.generation?index:-1;}
 //485730 retains its cursor on success;4857e0 does not rewind it on retirement.
 bool bindTankPrivate(Handle h){if(nativeTankIndex(h)>=0)return bindPathDescriptor(h);if(!valid(h)||slots[h.slot].nativeClass!=2||!nativeTankAvailable()||!nativePathAvailable())return false;while(nativeTanks[nativeTankCursor].slot!=Missing)nativeTankCursor=(nativeTankCursor+1)%int(nativeTanks.size());nativeTanks[nativeTankCursor]=h;slots[h.slot].nativeTankIndex=nativeTankCursor;++nativeTankCount;return bindPathDescriptor(h);}
 void releaseTankPrivate(Handle h){const int index=nativeTankIndex(h);if(index>=0){if(nativeTankRetiring)nativeTankRetiring(h);nativeTanks[index]={};--nativeTankCount;}releasePathDescriptor(h);if(valid(h))slots[h.slot].nativeTankIndex=-1;}
 bool bindNativeMetadata(Handle h,int nativeClass,uint16_t spatialFlags=1){if(!valid(h)||nativeClass<0||nativeClass>255)return false;auto& slot=slots[h.slot];if(nativeClass==2&&((nativeTankIndex(h)<0&&!nativeTankAvailable())||(nativePathIndex(h)<0&&!nativePathAvailable())))return false;if(slot.nativeClass==2&&nativeClass!=2)releaseTankPrivate(h);if(slot.nativeClass!=nativeClass){slot.nativeTankPoseCommitted=false;slot.nativeResourceCategory=-1;}slot.nativeClass=nativeClass;slot.nativeSpatialFlags=spatialFlags;return nativeClass!=2||bindTankPrivate(h);}
 Handle allocate(ActorProvenance provenance={},int nativeClass=-1,uint16_t spatialFlags=1){if(nativeClass< -1||nativeClass>255)throw std::runtime_error("Invalid original native actor class");if(provenance.kind<0||provenance.kind>=int(kindCounts.size()))throw std::runtime_error("Invalid portable actor provenance kind");if(freeHead==Missing||(nativeClass==2&&(!nativeTankAvailable()||!nativePathAvailable())))return {};const int id=freeHead;freeHead=next[id];next[id]=Missing;auto& s=slots[id];s.live=true;++s.generation;s.provenance=provenance;s.nativeClass=nativeClass;s.nativeTankIndex=s.nativePathIndex=-1;s.nativeResourceCategory=-1;s.nativeTankPoseCommitted=false;s.nativeSpatialFlags=nativeClass<0?0:spatialFlags;++count;++kindCounts[provenance.kind];activePrevious[id]=Missing;activeNext[id]=activeHead;if(activeHead!=Missing)activePrevious[activeHead]=id;activeHead=id;const auto h=handle(id);if(nativeClass==2&&!bindTankPrivate(h))throw std::runtime_error("Native private tank admission changed during allocation");return h;}
 bool release(Handle h){if(!valid(h))return false;releaseTankPrivate(h);const int prior=activePrevious[h.slot],later=activeNext[h.slot];if(prior!=Missing)activeNext[prior]=later;else activeHead=later;if(later!=Missing)activePrevious[later]=prior;activePrevious[h.slot]=activeNext[h.slot]=Missing;auto& s=slots[h.slot];--kindCounts[s.provenance.kind];s.live=false;s.provenance={};s.nativeClass=s.nativeTankIndex=s.nativePathIndex=s.nativeResourceCategory=-1;s.nativeSpatialFlags=0;s.nativeTankPoseCommitted=false;next[h.slot]=freeHead;freeHead=h.slot;--count;return true;}
 //4bbf60 preflights members+wrapper;485ab0 checks private96 before global
 // allocation;485e40/485eb0 reserve wrapper first, then ordered components.
 bool reserveTankTemplate(const std::vector<int>& sources,int wrapperSource,std::vector<Handle>& out){if(sources.size()>10||wrapperSource< -1||std::any_of(sources.begin(),sources.end(),[](int source){return source< -1;})||!nativeTankAvailable()||!nativePathAvailable()||available()<int(sources.size()+1))return false;std::vector<Handle> next;next.reserve(sources.size()+1);ActorProvenance p;p.kind=ActorProvenance::Tank;p.source=wrapperSource;next.push_back(allocate(p,2));p.kind=ActorProvenance::Component;for(int source:sources){p.source=source;next.push_back(allocate(p,0));}out=std::move(next);return true;}
 //485590 is called during startup while the untouched tail is slot511. It
 // moves the free head to that tail without creating/counting an actor.
 bool rotateStartupFree(int expected){if(freeHead!=expected||expected<0||expected>=Capacity||slots[expected].live||next[expected]==Missing||slots[511].live||next[511]!=Missing)return false;freeHead=next[expected];next[511]=expected;next[expected]=Missing;return true;}
 //Replay validation must not invoke the live scene callback copied into its
 //candidate. Retire old reservations only after every event has validated.
 void initialize(const std::vector<ActorStartupEvent>& events){WorldActorLedger candidate=*this;candidate.nativeTankRetiring={};candidate.reset();for(const auto& e:events){if(e.provenance.kind==ActorProvenance::RotateFree){if(!candidate.rotateStartupFree(e.slot))throw std::runtime_error("Invalid startup free-list rotation");}else if(candidate.allocate(e.provenance).slot!=e.slot)throw std::runtime_error("Mixed original actor allocation order");}if(nativeTankRetiring)for(const auto h:nativeTanks)if(nativeTankIndex(h)>=0)nativeTankRetiring(h);candidate.nativeTankRetiring=nativeTankRetiring;*this=std::move(candidate);}
 //485600 inserts each new actor at the active head;485820 unlinks it.
 //49ecb0 scans this chain, independently of491680 ascending update slots.
 bool activeOrder(std::vector<Handle>& out)const{out.clear();out.reserve(count);int prior=Missing,slot=activeHead;for(int seen=0;slot!=Missing;seen++){if(seen>=count||slot<0||slot>=Capacity||!slots[slot].live||activePrevious[slot]!=prior){out.clear();return false;}out.push_back(handle(slot));prior=slot;slot=activeNext[slot];}if(int(out.size())!=count){out.clear();return false;}return true;}
 //491680 reads the current table in ascending slot order. Newly allocated
 // higher slots update this pass; reused lower slots wait for the next pass.
 template<class Callback> void visit(Callback callback){for(int i=0;i<Capacity;i++)if(slots[i].live)callback(handle(i),slots[i].provenance);}
};
//473020/4731e0/473480: the separate1424-entry graphic free/active lists.
//Both lists share the same prev/next cells; allocations and frees prepend.
//Owner/generation are port identity metadata, not extra native eligibility.
//Model setup, shadows and node storage remain separate constructor services.
template<int Size> struct NativePresentationPool {
 static constexpr int Capacity=Size,Missing=-1;
 struct Handle {int slot=Missing;uint64_t generation=0;};
 struct Record {bool live=false,releasing=false;uint64_t generation=0;WorldActorLedger::Handle owner;uint16_t model=0;uint8_t kind=0;};
 std::array<Record,Capacity> records{};std::array<int,Capacity> previous{},next{};int freeHead=0,activeHead=Missing,count=0;
 NativePresentationPool(){reset();}
 void reset(){count=0;freeHead=0;activeHead=Missing;for(int i=0;i<Capacity;i++){records[i].live=records[i].releasing=false;if(++records[i].generation==0)++records[i].generation;previous[i]=i?i-1:Missing;next[i]=i+1<Capacity?i+1:Missing;}}
 bool valid(Handle h)const{return h.slot>=0&&h.slot<Capacity&&records[h.slot].live&&records[h.slot].generation==h.generation;}
 Handle handle(int slot)const{return slot>=0&&slot<Capacity&&records[slot].live?Handle{slot,records[slot].generation}:Handle{};}
 int available()const{return Capacity-count;}
 Handle allocate(WorldActorLedger::Handle owner,uint16_t model,uint8_t kind){if(freeHead==Missing)return {};const int slot=freeHead;freeHead=next[slot];if(freeHead!=Missing)previous[freeHead]=Missing;previous[slot]=Missing;next[slot]=activeHead;if(activeHead!=Missing)previous[activeHead]=slot;activeHead=slot;auto& record=records[slot];record.live=true;record.releasing=false;if(++record.generation==0)++record.generation;record.owner=owner;record.model=model;record.kind=kind;++count;return handle(slot);}
 //4798a0 clears the live pointer/count before releasing its graphic; the
 //effect links are returned only afterwards. No new native eligibility bit.
 bool beginRelease(Handle h){if(!valid(h))return false;records[h.slot].live=false;records[h.slot].releasing=true;--count;return true;}
 bool finishRelease(Handle h){if(h.slot<0||h.slot>=Capacity||records[h.slot].live||!records[h.slot].releasing||records[h.slot].generation!=h.generation)return false;const int before=previous[h.slot],after=next[h.slot];if(before==Missing)activeHead=after;else next[before]=after;if(after!=Missing)previous[after]=before;previous[h.slot]=Missing;next[h.slot]=freeHead;if(freeHead!=Missing)previous[freeHead]=h.slot;freeHead=h.slot;records[h.slot].releasing=false;return true;}
 bool release(Handle h){return beginRelease(h)&&finishRelease(h);}
 bool order(int head,bool live,int expected,std::vector<Handle>& out)const{out.clear();int before=Missing;for(int slot=head;slot!=Missing;slot=next[slot]){if(slot<0||slot>=Capacity||int(out.size())>=expected||records[slot].live!=live||previous[slot]!=before){out.clear();return false;}out.push_back({slot,records[slot].generation});before=slot;}if(int(out.size())!=expected){out.clear();return false;}return true;}
 bool activeOrder(std::vector<Handle>& out)const{return order(activeHead,true,count,out);}
 bool freeOrder(std::vector<Handle>& out)const{return order(freeHead,false,available(),out);}
};
//479770/4798a0/47b600 use the same shared-link mechanics for912 effects.
//These aliases model identity/allocation, not the full0x93-byte effect state.
using NativeGraphicPool=NativePresentationPool<0x590>;
using NativeTransientPool=NativePresentationPool<0x390>;
//47d000 initializes cumulative base offsets before these descriptors are used.
//47d2e0/47d330/47d2d0 operate on a separate three-byte actor transform clock;
//this is not the graphic mesh/sprite animation clock.
struct NativeActorTransformProgram {uint8_t base=0,span=0,timing=0;};
struct NativeActorTransformClock {
 int program=-1;uint8_t remainingMode=0,frame=0;
 bool active()const{return program>=0;}
 bool beforeLocal()const{return (remainingMode&128)!=0;}
 void start(int selector,const NativeActorTransformProgram& row){if(selector<0||selector>=21||!(row.span&127)||int(row.base)+(row.span&127)>256)throw std::runtime_error("Invalid original actor transform program");program=selector;frame=row.base;remainingMode=uint8_t((row.span&128)|(row.timing&127));}
 void stop(){program=-1;} //Native stop preserves the remaining bytes/cached pose.
 void step(const NativeActorTransformProgram& row){if(!active())return;const int remaining=remainingMode&127;if(remaining>1){remainingMode=uint8_t((remainingMode&128)|(remaining-1));return;}if(int(frame)<int(row.base)+(row.span&127)-1){++frame;remainingMode=uint8_t((remainingMode&128)|(row.timing&127));return;}if(row.timing&128)start(program,row);else stop();}
};
void nativeActorTransformClockTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};NativeActorTransformClock clock;const NativeActorTransformProgram growth{33,7,1};clock.start(7,growth);check(clock.active()&&clock.program==7&&clock.frame==33&&clock.remainingMode==1&&!clock.beforeLocal(),"Program7 starts at initialized cumulative frame33 rather than raw executable base0");for(int step=0;step<7;step++){clock.step(growth);check(clock.frame==33+std::min(step+1,6)&&clock.active()==(step<6),"Native one-update growth visits every frame and stops after the final consumed frame");}check(clock.frame==39&&clock.remainingMode==1,"47d2d0 disables transform program without resetting cached frame/delay");clock.step(growth);check(clock.frame==39&&!clock.active(),"Stopped actor transform clock cannot advance until explicitly started");
 const NativeActorTransformProgram repeat{22,7,129};clock.start(4,repeat);for(int step=0;step<21;step++){clock.step(repeat);check(clock.active()&&clock.frame==22+(step+1)%7&&clock.remainingMode==1,"Looping program4 restarts its actual seven-frame span without a skipped frame");}
 const NativeActorTransformProgram before{19,131,1};clock.start(3,before);for(int step=0;step<3;step++){check(clock.beforeLocal()&&clock.remainingMode==129,"Descriptor span bit7 selects matrix order independently of looping/delay");clock.step(before);}check(!clock.active()&&clock.frame==21&&clock.beforeLocal(),"Nonlooping matrix-order flag survives native stop");
 const NativeActorTransformProgram hold{78,1,160};clock.start(12,hold);for(int step=0;step<64;step++){clock.step(hold);check(clock.active()&&clock.frame==78&&(clock.remainingMode&127)==32-(step+1)%32,"Single-frame scale program keeps its32-update delay and native loop phase");}
 const NativeActorTransformProgram immediate{77,1,128};clock.start(11,immediate);clock.step(immediate);check(clock.active()&&clock.frame==77&&clock.remainingMode==0,"Zero low delay advances through native immediate loop instead of underflowing");const NativeActorTransformProgram last{255,1,1};clock.start(20,last);clock.step(last);check(!clock.active()&&clock.frame==255,"Last byte-addressable frame stops without wrapping");
 for(int invalid=0;invalid<3;invalid++){bool refused=false;try{clock.start(invalid==0?21:7,invalid==1?NativeActorTransformProgram{0,0,1}:invalid==2?NativeActorTransformProgram{255,2,1}:growth);}catch(const std::exception&){refused=true;}check(refused,"Unsupported transform descriptors fail before changing the existing clock");}std::cout<<checks<<" original actor transform-clock phase and descriptor checks passed\n";
}
//4833b0 inserts physical children at the head;483670 unlinks siblings.
//Keep attachment history independently of slot order and semantic ownership.
struct NativePhysicalLinks {
 using Handle=WorldActorLedger::Handle;struct Node {Handle actor,parent,first,previous,next;};
 WorldActorLedger& ledger;std::vector<Node> nodes; //Bounded512 storage stays off large scene stack frames.
 explicit NativePhysicalLinks(WorldActorLedger& actors):ledger(actors),nodes(512){}
 static bool same(Handle a,Handle b){return a.slot==b.slot&&a.generation==b.generation;}
 bool matches(Handle actor)const{return actor.slot>=0&&actor.slot<512&&same(nodes[actor.slot].actor,actor);}
 bool tracked(Handle actor)const{return ledger.valid(actor)&&matches(actor);}
 void unlink(Handle actor){if(!matches(actor))return;auto& node=nodes[actor.slot];if(matches(node.previous))nodes[node.previous.slot].next=node.next;else if(matches(node.parent)&&same(nodes[node.parent.slot].first,actor))nodes[node.parent.slot].first=node.next;if(matches(node.next))nodes[node.next.slot].previous=node.previous;node.parent=node.previous=node.next={};}
 bool erase(Handle actor){if(!matches(actor))return false;unlink(actor);auto child=nodes[actor.slot].first;for(int guard=0;guard<512&&matches(child);guard++){auto& node=nodes[child.slot];const auto next=node.next;node.parent=node.previous=node.next={};child=next;}nodes[actor.slot]={};return true;}
 bool touch(Handle actor){if(!ledger.valid(actor))return false;if(!matches(actor)){if(nodes[actor.slot].actor.slot>=0)erase(nodes[actor.slot].actor);nodes[actor.slot].actor=actor;}return true;}
 void prune(){for(int slot=0;slot<512;slot++)if(nodes[slot].actor.slot>=0&&!ledger.valid(nodes[slot].actor))erase(nodes[slot].actor);}
 bool attach(Handle actor,Handle parent){
  if(!ledger.valid(actor)||(parent.slot>=0&&!ledger.valid(parent)))return false;
  if(parent.slot>=0){auto ancestor=parent;for(int depth=0;depth<512;depth++){if(same(ancestor,actor))return false;if(!matches(ancestor)||nodes[ancestor.slot].parent.slot<0)break;ancestor=nodes[ancestor.slot].parent;if(depth==511)return false;}}
  if(!touch(actor)||(parent.slot>=0&&!touch(parent)))return false;unlink(actor);if(parent.slot<0)return true;
  auto& node=nodes[actor.slot];auto& owner=nodes[parent.slot];node.parent=parent;node.next=owner.first;if(matches(owner.first))nodes[owner.first.slot].previous=actor;owner.first=actor;return true;
 }
 bool observe(Handle actor,Handle parent){if(parent.slot>=0&&!ledger.valid(parent))return false;if(tracked(actor)&&same(nodes[actor.slot].parent,parent))return true;return attach(actor,parent);}
 Handle parent(Handle actor)const{return tracked(actor)&&tracked(nodes[actor.slot].parent)?nodes[actor.slot].parent:Handle{};}
 std::vector<Handle> children(Handle actor)const{std::vector<Handle> out;if(!tracked(actor))return out;auto child=nodes[actor.slot].first;for(int guard=0;guard<512&&matches(child);guard++){if(tracked(child))out.push_back(child);child=nodes[child.slot].next;}return out;}
};
void nativePhysicalLinkTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger ledger;NativePhysicalLinks links(ledger);const auto root=ledger.allocate(),a=ledger.allocate(),b=ledger.allocate(),c=ledger.allocate(),other=ledger.allocate();auto order=[&](auto parent){std::vector<int> out;for(auto child:links.children(parent))out.push_back(child.slot);return out;};
 check(links.attach(a,root)&&links.attach(b,root)&&links.attach(c,root)&&order(root)==std::vector<int>{c.slot,b.slot,a.slot},"Native physical sibling order follows newest attachment rather than slot sorting");
 check(links.attach(b,{})&&order(root)==std::vector<int>{c.slot,a.slot},"Middle-child detach repairs both native sibling directions");check(links.attach(c,other)&&order(root)==std::vector<int>{a.slot}&&order(other)==std::vector<int>{c.slot},"Reparenting transfers a real child between independent roots");
 check(links.attach(b,root)&&links.observe(a,root)&&order(root)==std::vector<int>{b.slot,a.slot},"Unchanged parent observations cannot restart attachment order");check(!links.attach(root,a)&&order(root)==std::vector<int>{b.slot,a.slot},"Cycle preflight refuses mutation of an otherwise valid native hierarchy");
 check(ledger.release(b),"Sibling retirement uses the genuine actor ledger");const auto replacement=ledger.allocate();check(replacement.slot==b.slot&&replacement.generation!=b.generation&&links.observe(replacement,{})&&order(root)==std::vector<int>{a.slot},"Reused head slot cannot inherit or corrupt the retired generation's sibling links");check(!links.erase(b)&&links.tracked(replacement),"Stale topology removal cannot erase a replacement actor");
 check(ledger.release(root),"Physical root retirement retains its live child identity");links.prune();check(links.tracked(a)&&links.parent(a).slot<0&&links.children(root).empty(),"Retired physical parent leaves no stale inherited child ownership");check(!links.attach(a,root)&&!links.attach({},other)&&links.parent(a).slot<0,"Invalid generation-owned endpoints cannot fabricate physical attachments");
 std::cout<<checks<<" native physical attachment history and generation checks passed\n";
}
//4a0040/4a02a0/4a02f0: per-player ordered tank UID roster, distinct
//from both the global/private actor registry and target-acquisition slots.
struct NativePlayerTankRosters {
 using Handle=WorldActorLedger::Handle;static constexpr int Capacity=96;
 struct Player {bool known=false,present=false,factoryKnown=false,birdKnown=false,rigKnown=false;uint16_t count=0,factoryUID=65535,birdUID=65535,rigUID=65535;std::array<uint16_t,Capacity> uids{};};
 enum Result {Unknown=-1,Refused=0,Changed=1};WorldActorLedger& ledger;std::array<Player,4> players{};bool countKnown=false;uint8_t activeCount=0;
 explicit NativePlayerTankRosters(WorldActorLedger& actors):ledger(actors){}
 void initializeEmptyPointers(){for(auto& player:players){player={};player.known=true;}countKnown=true;activeCount=0;}
 bool create(int owner){if(owner<0||owner>=4||!countKnown||activeCount>=4||!players[owner].known||players[owner].present)return false;auto& player=players[owner];player={};player.known=player.present=player.factoryKnown=player.birdKnown=player.rigKnown=true;player.uids.fill(0xffff);++activeCount;return true;}
 //4a04a0/4a04f0 store raw UID words at player+D2/D4, without a class
 //or generation filter. Counts/pointer presence are separate native owners.
 Result registerCarrier(int owner,uint16_t uid,bool rig,bool preflight=false){if(uid==65535||owner<0||owner>=4)return Refused;if(!countKnown)return Unknown;if(owner>=activeCount)return Refused;if(uid>=512||!players[owner].known||!players[owner].present)return Unknown;if(!ledger.valid(ledger.handle(uid)))return Refused;if(!preflight){auto& player=players[owner];if(rig){player.rigUID=uid;player.rigKnown=true;}else{player.birdUID=uid;player.birdKnown=true;}}return Changed;}
 Result registerBird(int owner,uint16_t uid,bool preflight=false){return registerCarrier(owner,uid,false,preflight);}
 Result registerRig(int owner,uint16_t uid,bool preflight=false){return registerCarrier(owner,uid,true,preflight);}
 //4a0540 uses the byte count and fixed player data, then current raw UID.
 bool birdActor(uint8_t owner,Handle& out)const{if(!countKnown)return false;if(owner>=activeCount){out={};return true;}if(owner>=4)return false;const auto& player=players[owner];if(!player.known||!player.birdKnown)return false;if(player.birdUID==65535){out={};return true;}if(player.birdUID>=512)return false;out=ledger.handle(player.birdUID);return true;}
 //4a0590 masks owner to a byte and dereferences the player pointer directly;
 //it has NO active-count test. Null/unknown player memory remains unbound.
 bool rigActor(uint32_t owner,Handle& out)const{owner&=255;if(owner>=4)return false;const auto& player=players[owner];if(!player.known||!player.present||!player.rigKnown)return false;out=player.rigUID<512?ledger.handle(player.rigUID):Handle{};return true;}
 //4a0040 initializes player+D8 toFFFF;4a0470 overwrites the raw common UID.
 //Known/null player pointers remain separate from that known invalid UID.
 Result registerFactory(int owner,Handle actor){if(owner<0||owner>=4)return Refused;auto& player=players[owner];if(!player.known)return Unknown;if(!player.present)return Refused;if(!ledger.valid(actor))return Unknown;player.factoryUID=uint16_t(actor.slot);player.factoryKnown=true;return Changed;}
 bool factoryUID(int owner,uint16_t& uid)const{if(owner<0||owner>=4)return false;const auto& player=players[owner];if(!player.known||!player.present||!player.factoryKnown)return false;uid=player.factoryUID;return true;}
 Result append(int owner,Handle actor){if(owner<0||owner>=4||actor.slot<0)return Refused;auto& player=players[owner];if(!player.known)return Unknown;if(!player.present||player.count>=Capacity)return Refused;if(!ledger.valid(actor))return Unknown;player.uids[player.count++]=uint16_t(actor.slot);return Changed;}
 Result erase(int owner,Handle actor){if(owner<0||owner>=4||actor.slot<0)return Refused;auto& player=players[owner];if(!player.known||!player.present||!ledger.valid(actor)||player.count>Capacity)return Unknown;int found=0;while(found<Capacity&&player.uids[found]!=actor.slot)++found;if(found==Capacity)return Refused;
  //Source searches all96 words, not just count. A match outside active count
  //still decrements the ushort (including zero->ffff); do not sanitize it.
  for(int index=found;index<player.count;index++)player.uids[index]=index<int(player.count)-1?player.uids[index+1]:0xffff;player.count=uint16_t(player.count-1);return Changed;
 }
};
//485ab0/486000/486060: intrusive control-group chains. Player creation
//assigns seven buckets per owner; constructor af=ff means unlinked.
struct NativeTankControlBuckets {
 using Handle=WorldActorLedger::Handle;struct Node {Handle actor,previous,next;uint8_t bucket=255;};
 WorldActorLedger& ledger;bool ready=false;std::array<Handle,28> heads{};std::vector<Node> nodes;
 explicit NativeTankControlBuckets(WorldActorLedger& actors):ledger(actors),nodes(512){}
 static bool same(Handle a,Handle b){return a.slot==b.slot&&a.generation==b.generation;}
 bool tracked(Handle actor)const{return ledger.valid(actor)&&same(nodes[actor.slot].actor,actor);}
 void initializeEmpty(){heads.fill({});std::fill(nodes.begin(),nodes.end(),Node{});ready=true;}
 bool constructor(Handle actor){if(!ready||!ledger.valid(actor)||ledger.slots[actor.slot].nativeClass!=2)return false;auto& node=nodes[actor.slot];if(tracked(actor))return node.bucket==255;if(node.actor.slot>=0&&node.bucket!=255)return false;node={};node.actor=actor;return true;}
 bool canPrepend(Handle actor,int bucket)const{if(!ready||bucket<0||bucket>=int(heads.size())||!tracked(actor))return false;const auto& node=nodes[actor.slot];if(node.bucket!=255||node.previous.slot>=0||node.next.slot>=0)return false;const auto head=heads[bucket];return head.slot<0||(tracked(head)&&!same(head,actor)&&nodes[head.slot].bucket==bucket&&nodes[head.slot].previous.slot<0);}
 bool prepend(Handle actor,int bucket){if(!canPrepend(actor,bucket))return false;auto& node=nodes[actor.slot];node.bucket=uint8_t(bucket);node.next=heads[bucket];if(node.next.slot>=0)nodes[node.next.slot].previous=actor;heads[bucket]=actor;return true;}
 bool canUnlink(Handle actor)const{if(!ready||!tracked(actor))return false;const auto& node=nodes[actor.slot];if(node.bucket==255)return true;if(node.bucket>=heads.size())return false;const bool head=same(heads[node.bucket],actor);if(head){if(node.previous.slot>=0)return false;}else if(!tracked(node.previous)||nodes[node.previous.slot].bucket!=node.bucket||!same(nodes[node.previous.slot].next,actor))return false;if(node.next.slot>=0&&(!tracked(node.next)||nodes[node.next.slot].bucket!=node.bucket||!same(nodes[node.next.slot].previous,actor)))return false;return true;}
 bool unlink(Handle actor){if(!canUnlink(actor))return false;auto& node=nodes[actor.slot];if(node.bucket==255)return true;const bool head=same(heads[node.bucket],actor);
  if(head)heads[node.bucket]=node.next;else nodes[node.previous.slot].next=node.next;if(node.next.slot>=0)nodes[node.next.slot].previous=node.previous;node.bucket=255;node.previous=node.next={};return true;
 }
};
//488fb0/485730/48bfc0: class19 has a separate64-entry, eight-byte
//private registry in addition to its ordinary512-entry global actor identity.
//Graphic acquisition precedes this allocation in the eventual live constructor.
struct NativeLiquidDripRegistry {
 struct Entry {WorldActorLedger::Handle actor;std::array<uint8_t,8> data{};};
 WorldActorLedger& ledger;std::array<Entry,64> entries{};int cursor=0,count=0;
 explicit NativeLiquidDripRegistry(WorldActorLedger& actors):ledger(actors){}
 NativeLiquidDripRegistry(const NativeLiquidDripRegistry&)=delete;
 NativeLiquidDripRegistry& operator=(const NativeLiquidDripRegistry&)=delete;
 static constexpr uint32_t constructorFlags=(0x40069c0fu&0xffffdd7fu)|0xc000eu;
 //499a70, restricted to a subtype7 class19 participant. Parent IDs are
 //physical actor IDs (ffff means none), not semantic ownership/team IDs.
 //The original min-class19 return reads the first argument's address byte;
 //retain that artifact-specific result rather than inventing a class rule.
 static bool pairAdmitted(int querySlot,int otherClass,int dropletParent,int otherParent){
  if(querySlot<0||querySlot>=WorldActorLedger::Capacity||otherClass<0||otherClass>255)return false;
  if(otherClass==10)return false;
  if(otherClass==1)return true;
  if(otherClass<19)return uint16_t(dropletParent)!=uint16_t(otherParent);
  return ((0x55d328u+uint32_t(querySlot)*0x1edu)&255u)!=0;
 }
 int find(WorldActorLedger::Handle actor)const{if(!ledger.valid(actor)||ledger.slots[actor.slot].nativeClass!=19)return -1;for(size_t i=0;i<entries.size();i++)if(entries[i].actor.slot==actor.slot&&entries[i].actor.generation==actor.generation)return int(i);return -1;}
 WorldActorLedger::Handle allocate(int material){
  if(material<0||material>=7)throw std::runtime_error("Invalid original liquid drip material");
  if(count==int(entries.size()))return {};
  ActorProvenance provenance;provenance.kind=ActorProvenance::Object;provenance.reader=0x488fb0;
  const auto actor=ledger.allocate(provenance,19,1);if(!ledger.valid(actor))return {};
  while(entries[cursor].actor.slot>=0)cursor=(cursor+1)%int(entries.size());
  auto& entry=entries[cursor];entry={};entry.actor=actor;entry.data[0]=entry.data[1]=255;entry.data[2]=uint8_t(material);entry.data[4]=7;++count;return actor;
 }
 bool release(WorldActorLedger::Handle actor){const int index=find(actor);if(index<0)return false;entries[index].actor={};--count;return ledger.release(actor);}
};
void nativeLiquidDripRegistryTests(){
 nativeActorTransformClockTests();
 nativePhysicalLinkTests();
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger ledger;NativeLiquidDripRegistry drips(ledger);std::vector<WorldActorLedger::Handle> batch;
 check(NativeLiquidDripRegistry::constructorFlags==0x400e9c0fu,"Physical drip constructor retains common actor drag/stop/protection flags");
 for(int otherClass:{0,2,3,9,11,13,18}){
  check(!NativeLiquidDripRegistry::pairAdmitted(0,otherClass,-1,-1),"Unparented residue ignores unparented lower-class objects");
  check(!NativeLiquidDripRegistry::pairAdmitted(0,otherClass,31,31),"Residue ignores objects sharing its physical parent");
  check(NativeLiquidDripRegistry::pairAdmitted(0,otherClass,31,-1)&&NativeLiquidDripRegistry::pairAdmitted(0,otherClass,-1,31),"Different physical parents admit residue contact independently of team");
 }
 check(NativeLiquidDripRegistry::pairAdmitted(0,1,-1,-1)&&!NativeLiquidDripRegistry::pairAdmitted(0,10,31,-1),"Projectile exception and main-bird exclusion precede parent filtering");
 for(int slot=0;slot<512;slot++)check(NativeLiquidDripRegistry::pairAdmitted(slot,19,-1,-1)==(slot!=56&&slot!=312),"Class19 minimum retains original query-address low-byte behavior");
 for(int otherClass:{20,22,24,25,26,30})check(NativeLiquidDripRegistry::pairAdmitted(0,otherClass,7,7)&&!NativeLiquidDripRegistry::pairAdmitted(56,otherClass,7,8),"Higher classes use original query-order result rather than lower-class parent filtering");
 check(!NativeLiquidDripRegistry::pairAdmitted(-1,9,1,2)&&!NativeLiquidDripRegistry::pairAdmitted(512,9,1,2)&&!NativeLiquidDripRegistry::pairAdmitted(0,-1,1,2),"Invalid portable identities do not enter native contact policy");
 for(int i=0;i<64;i++){const auto actor=drips.allocate(i%7);batch.push_back(actor);check(ledger.valid(actor)&&ledger.slots[actor.slot].nativeClass==19&&drips.find(actor)==i,"Original private cursor admits exactly64 independent global class19 actors");const auto& data=drips.entries[i].data;check(data==std::array<uint8_t,8>{255,255,uint8_t(i%7),0,7,0,0,0},"Droplet private data keeps missing parent, liquid material, subtype7 and zero constructor bytes");}
 const int head=ledger.freeHead;check(drips.allocate(1).slot<0&&drips.count==64&&ledger.count==64&&ledger.freeHead==head,"Exhausted drip-private registry cannot consume a global actor");
 check(drips.release(batch[3])&&drips.release(batch[60])&&drips.cursor==63,"Retirement scans identity without rewinding the original private allocation cursor");
 const auto reused=drips.allocate(6);check(reused.slot==batch[60].slot&&reused.generation!=batch[60].generation&&drips.find(reused)==3&&drips.cursor==3,"Global LIFO reuse and private circular cursor remain independent");
 check(!drips.release(batch[60])&&ledger.valid(reused)&&drips.count==63,"Stale droplet generation cannot retire a replacement actor");
 for(const auto actor:batch)drips.release(actor);check(drips.release(reused)&&!drips.count&&!ledger.count,"Private/global cleanup releases every retained droplet exactly once");
 std::vector<WorldActorLedger::Handle> filler;while(ledger.available())filler.push_back(ledger.allocate());const int cursor=drips.cursor;check(drips.allocate(0).slot<0&&!drips.count&&drips.cursor==cursor,"Exhausted global registry leaves drip private storage and cursor untouched");for(const auto actor:filler)ledger.release(actor);
 bool refused=false;try{drips.allocate(7);}catch(const std::exception&){refused=true;}check(refused&&!drips.count&&!ledger.count,"Unknown material cannot allocate a droplet");
 std::cout<<checks<<" native liquid drip private/global registry checks passed\n";
}
//483430/4835a0/485110/485300: cached coarse root links, not a
//current-position sort. Each actor owns at most four intrusive bucket nodes.
struct NativeCoarseActorLinks {
 struct Node {int previous=-1,next=-1,bucket=-1;WorldActorLedger::Handle actor;};
 //Fixed-size vectors keep the native bounded storage off large scene stack frames.
 WorldActorLedger& ledger;std::vector<int> heads;std::vector<Node> nodes;std::vector<uint64_t> generations;std::vector<uint8_t> roots;
 explicit NativeCoarseActorLinks(WorldActorLedger& actors):ledger(actors),heads(4096,-1),nodes(2048),generations(512),roots(512){}
 void clearSlot(int slot){for(int i=0;i<4;i++){auto& n=nodes[slot*4+i];if(n.bucket>=0){if(n.previous<0)heads[n.bucket]=n.next;else nodes[n.previous].next=n.next;if(n.next>=0)nodes[n.next].previous=n.previous;}n={};}generations[slot]=0;roots[slot]=false;}
 bool erase(WorldActorLedger::Handle actor){if(actor.slot<0||actor.slot>=512||generations[actor.slot]!=actor.generation)return false;clearSlot(actor.slot);return true;}
 bool tracked(WorldActorLedger::Handle actor)const{return ledger.valid(actor)&&generations[actor.slot]==actor.generation;}
 bool root(WorldActorLedger::Handle actor)const{return tracked(actor)&&roots[actor.slot];}
 bool pose(WorldActorLedger::Handle actor,const std::array<int,4>& rectangle,bool isRoot=true){if(!ledger.valid(actor))return false;clearSlot(actor.slot);generations[actor.slot]=actor.generation;roots[actor.slot]=isRoot;if(!isRoot||!(ledger.slots[actor.slot].nativeSpatialFlags&1)||rectangle[1]<rectangle[0]||rectangle[3]<rectangle[2]||rectangle[1]-rectangle[0]>=2||rectangle[3]-rectangle[2]>=2)return true;
  for(int x=rectangle[0];x<=rectangle[1];x++)for(int z=rectangle[2];z<=rectangle[3];z++){if(x<0||z<0||x>=64||z>=64)continue;const int id=actor.slot*4+(x-rectangle[0])+(z-rectangle[2])*2,bucket=z*64+x;auto& n=nodes[id];n.actor=actor;n.bucket=bucket;n.next=heads[bucket];if(n.next>=0)nodes[n.next].previous=id;heads[bucket]=id;}return true;
 }
 template<class Predicate> WorldActorLedger::Handle first(int x,int z,Predicate eligible)const{if(x<0||z<0||x>=64||z>=64)return {};for(int id=heads[z*64+x];id>=0;id=nodes[id].next)if(ledger.valid(nodes[id].actor)&&eligible(nodes[id].actor))return nodes[id].actor;return {};}
};
//483430/483500/485110: event-owned cached rectangles and fine80 bits.
//Fine occupancy is a shared bit, deliberately not an ownership/refcount grid.
struct NativeActorSpatialCache {
 using Handle=WorldActorLedger::Handle;
 struct Entry {Handle actor;std::array<int16_t,4> rectangle{-1,-1,-1,-1};uint16_t mode=0;bool root=true;};
 struct FineField {std::shared_ptr<void> owner;std::function<uint8_t(int)> read;std::function<void(int,bool)> write;};
 WorldActorLedger& ledger;NativeCoarseActorLinks coarse;std::vector<Entry> entries;std::vector<uint8_t> fine;FineField fineField;
 explicit NativeActorSpatialCache(WorldActorLedger& actors):ledger(actors),coarse(actors),entries(512),fine(128*128){}
 //Constructor staging may copy an unbound cache. A live process terrain field
 //must never be shallow-copied into a speculative writer.
 NativeActorSpatialCache(const NativeActorSpatialCache& other):ledger(other.ledger),coarse(other.coarse),entries(other.entries),fine(other.unboundFine()){}
 const std::vector<uint8_t>& unboundFine()const{if(fineField.owner)throw std::runtime_error("Cannot copy live native terrain occupancy into a speculative cache");return fine;}
 bool bindFineField(FineField field,bool preflight=false){if(fineField.owner||!field.owner||!field.read||!field.write||fine.size()!=128*128)return false;if(preflight)return true;for(int index=0;index<128*128;index++)field.write(index,(fine[index]&128u)!=0);fineField=std::move(field);std::vector<uint8_t>().swap(fine);return true;}
 static int16_t coordinate(int32_t position,int32_t bound,bool coarse){const int32_t sum=int32_t(uint32_t(position)+uint32_t(bound));int value=sum/65536;value=int16_t(uint16_t(value));if(coarse)value=value>=0?value/2:-int((-int64_t(value)+1)/2);return int16_t(value);}
 static std::array<int16_t,4> rectangle(const std::array<int32_t,3>& position,const std::array<int32_t,6>& bounds,bool coarse){return {coordinate(position[0],bounds[0],coarse),coordinate(position[0],bounds[1],coarse),coordinate(position[2],bounds[4],coarse),coordinate(position[2],bounds[5],coarse)};}
 bool tracked(Handle actor)const{return ledger.valid(actor)&&actor.slot>=0&&actor.slot<512&&entries[actor.slot].actor.generation==actor.generation&&entries[actor.slot].actor.slot==actor.slot;}
 void writeFine(const std::array<int16_t,4>& r,bool occupied){if(r[0]<0||r[2]<0||r[0]>r[1]||r[2]>r[3])return;if(r[1]>=128||r[3]>=128)throw std::runtime_error("Unsupported original fine actor rectangle outside128 storage");for(int x=r[1];x>=r[0];x--)for(int z=r[3];z>=r[2];z--){const int index=x*128+z;if(fineField.owner)fineField.write(index,occupied);else{auto& flags=fine[index];flags=uint8_t((flags&0x7fu)|(occupied?0x80u:0));}}}
 bool ensure(Handle actor){if(!ledger.valid(actor))return false;if(tracked(actor))return true;auto& old=entries[actor.slot];if(old.actor.slot>=0){coarse.erase(old.actor);if(!(old.mode&1)&&(old.mode&2)&&old.root)writeFine(old.rectangle,false);}old={};old.actor=actor;old.mode=ledger.slots[actor.slot].nativeSpatialFlags;return true;}
 bool remove(Handle actor){if(!tracked(actor))return false;auto& state=entries[actor.slot];state.mode=ledger.slots[actor.slot].nativeSpatialFlags;if(state.mode&1)coarse.erase(actor);else if((state.mode&2)&&state.root)writeFine(state.rectangle,false);state.rectangle={-1,-1,-1,-1};return true;}
 bool stampRoot(Handle actor,const std::array<int32_t,3>& position,const std::array<int32_t,6>& bounds){if(!ensure(actor))return false;auto& state=entries[actor.slot];state.root=true;state.mode=ledger.slots[actor.slot].nativeSpatialFlags;if(state.mode&1){const auto r=rectangle(position,bounds,true);if(int(r[1])-r[0]<2&&int(r[3])-r[2]<2){state.rectangle=r;coarse.pose(actor,{r[0],r[1],r[2],r[3]});}}else if(state.mode&2){const auto r=rectangle(position,bounds,false);writeFine(r,true);state.rectangle=r;}return true;}
 //Read-only admission for the exact fine writes made by ensure/remove/stamp.
 //Coarse insertion clips cached node holes itself; it has no fine128 write.
 bool canPoseRoot(Handle actor,const std::array<int32_t,3>& position,const std::array<int32_t,6>& bounds)const{
  if(!ledger.valid(actor))return false;const auto writable=[](const auto& r){return r[0]<0||r[2]<0||r[0]>r[1]||r[2]>r[3]||(r[1]<128&&r[3]<128);};const auto& old=entries[actor.slot];const bool current=tracked(actor);if(!current&&old.actor.slot>=0&&!(old.mode&1u)&&(old.mode&2u)&&old.root&&!writable(old.rectangle))return false;const int mode=ledger.slots[actor.slot].nativeSpatialFlags;if(!(mode&1u)&&(mode&2u)){if(current&&old.root&&!writable(old.rectangle))return false;if(!writable(rectangle(position,bounds,false)))return false;}return true;
 }
 bool poseRoot(Handle actor,const std::array<int32_t,3>& position,const std::array<int32_t,6>& bounds){if(!ensure(actor))return false;remove(actor);return stampRoot(actor,position,bounds);}
 //4833b0 removes root occupancy before linking the child at the parent head.
 bool attach(Handle actor){if(!ensure(actor))return false;remove(actor);entries[actor.slot].root=false;return true;}
 bool erase(Handle actor){if(!tracked(actor))return false;remove(actor);entries[actor.slot]={};return true;}
 uint8_t cellFlags(int x,int z)const{if(x<0||z<0||x>=128||z>=128)return 0;const int index=x*128+z;return fineField.owner?fineField.read(index):fine[index];}
};
inline void nativeActorSpatialCacheTests(){
 WorldActorLedger ledger;NativeActorSpatialCache cache(ledger);int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const std::array<int32_t,6> box{-32768,32768,-1,1,-32768,32768};const auto a=ledger.allocate({},9,1),b=ledger.allocate({},9,1);const std::array<int32_t,3> position{10*65536,0,12*65536};
 check(cache.poseRoot(a,position,box)&&cache.entries[a.slot].rectangle==std::array<int16_t,4>{4,5,5,6},"Original coarse rectangle uses signed truncation then signed-short half coordinates");cache.poseRoot(b,position,box);check(cache.coarse.first(4,5,[](auto){return true;}).slot==b.slot,"Actual pose event inserts newest coarse actor at bucket head");cache.poseRoot(a,position,box);check(cache.coarse.first(4,5,[](auto){return true;}).slot==a.slot,"Same-position explicit pose still removes and reinserts root links");check(cache.attach(a)&&cache.entries[a.slot].rectangle==std::array<int16_t,4>{-1,-1,-1,-1}&&!cache.entries[a.slot].root&&cache.coarse.first(4,5,[](auto){return true;}).slot==b.slot,"Physical attachment clears cached root rectangles and links before parenting");cache.poseRoot(a,position,box);check(cache.entries[a.slot].root&&cache.coarse.first(4,5,[](auto){return true;}).slot==a.slot,"Later root placement can restore actual detached actor occupancy");
 cache.poseRoot(a,position,{-3*65536,3*65536,0,0,0,0});check(cache.entries[a.slot].rectangle==std::array<int16_t,4>{-1,-1,-1,-1}&&cache.coarse.first(4,5,[](auto){return true;}).slot==b.slot,"Overwide coarse extent leaves the removed ffff rectangle without invented clipping");
 const auto f=ledger.allocate({},26,2),g=ledger.allocate({},25,2);cache.fine[10*128+12]=0x35;cache.poseRoot(f,position,box);check(cache.entries[f.slot].rectangle==std::array<int16_t,4>{9,10,11,12}&&cache.cellFlags(10,12)==0xb5&&cache.cellFlags(9,11)==0x80,"Fine root uses full cell coordinates and preserves unrelated seven tile bits");cache.poseRoot(g,position,box);cache.erase(f);check(!cache.cellFlags(9,11)&&cache.cellFlags(10,12)==0x35&&cache.tracked(g),"Original fine removal clears shared80 even while another root still overlaps; no invented reference count");cache.poseRoot(g,position,box);check(cache.cellFlags(9,11)==0x80,"Next real pose stamp restores the shared fine occupancy signal");cache.attach(g);check(!(cache.cellFlags(10,12)&0x80)&&!cache.entries[g.slot].root,"Fine attachment removes root signal before child linking");
 cache.poseRoot(g,{-32768,0,12*65536},box);check(cache.entries[g.slot].rectangle==std::array<int16_t,4>{-1,0,11,12}&&!cache.cellFlags(0,11),"Negative fine minimum skips the entire native rectangle rather than partially clipping it");cache.erase(g);
 check(NativeActorSpatialCache::coordinate(-1,0,false)==0&&NativeActorSpatialCache::coordinate(-65536,0,true)==-1&&NativeActorSpatialCache::coordinate(INT32_MAX,1,false)==INT16_MIN,"Pose rectangle goldens retain signed truncation, short conversion and wrapped32 addition");
 cache.poseRoot(f,position,box);cache.erase(f);ledger.release(f);const auto replacement=ledger.allocate({},26,2);cache.poseRoot(replacement,{30*65536,0,32*65536},box);check(replacement.slot==f.slot&&replacement.generation!=f.generation&&!cache.erase(f)&&cache.cellFlags(30,32)==0x80&&!cache.cellFlags(9,11),"Retired global slot generation cannot erase the replacement fine rectangle");
 bool refused=false;try{cache.poseRoot(replacement,{128*65536,0,32*65536},box);}catch(const std::exception&){refused=true;}check(refused,"Fine writes beyond original128 backing remain explicit unsupported memory behavior");cache.erase(replacement);check(!cache.tracked(replacement)&&!(cache.cellFlags(30,32)&0x80),"Retirement removes cached occupancy before global actor release");
 const auto admissionFine=cache.fine;const auto admissionHeads=cache.coarse.heads;check(cache.canPoseRoot(replacement,position,box)&&!cache.canPoseRoot(replacement,{128*65536,0,32*65536},box)&&!cache.canPoseRoot(f,position,box),"Read-only pose admission distinguishes writable fine storage, unsupported128 writes and stale generations");check(cache.canPoseRoot(b,{128*65536,0,32*65536},box),"Coarse pose admission retains original outside-node holes rather than inventing a fine-grid bound restriction");check(cache.fine==admissionFine&&cache.coarse.heads==admissionHeads&&!cache.tracked(replacement),"Pose admission neither allocates entries nor changes real fine/coarse occupancy");
 std::cout<<checks<<" original event-owned actor rectangle and coarse/fine occupancy checks passed\n";
}
inline void nativeCoarseActorLinksTests(){
 WorldActorLedger ledger;NativeCoarseActorLinks links(ledger);int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto first=[&](int x,int z){return links.first(x,z,[](auto){return true;}).slot;};const auto a=ledger.allocate({},9,1),b=ledger.allocate({},9,1),c=ledger.allocate({},9,1);const std::array<int,4> rectangle{3,4,5,6};check(links.pose(a,rectangle),"Live original actor inserts its own coarse nodes");for(int x=3;x<=4;x++)for(int z=5;z<=6;z++)check(first(x,z)==a.slot,"Two-by-two cached footprint binds all four native nodes");links.pose(b,rectangle);links.pose(c,rectangle);check(first(3,5)==c.slot,"Most recently posed actor is native bucket head");check(links.erase(b)&&first(3,5)==c.slot,"Middle-node removal preserves current head");check(links.erase(c)&&first(3,5)==a.slot,"Head removal repairs the next node link");links.pose(b,rectangle);links.pose(a,rectangle);check(first(3,5)==a.slot,"Same-bucket movement reinserts at head independently of actor slot order");check(links.first(3,5,[&](auto h){return h.slot==b.slot;}).slot==b.slot,"Eligibility scan follows native next links past unrelated actors");ledger.release(a);check(first(3,5)==b.slot,"Retired generation cannot remain a visible prey node");const auto reused=ledger.allocate({},9,1);check(reused.slot==a.slot&&reused.generation!=a.generation,"Actual LIFO reuse obtains a new actor generation");links.pose(reused,{9,9,9,9});check(first(3,5)==b.slot&&first(9,9)==reused.slot,"Slot reuse removes all old cached nodes before replacement insertion");check(!links.erase(a)&&!links.pose(a,rectangle)&&first(9,9)==reused.slot,"Stale handle cannot erase or re-pose a replacement actor");links.pose(reused,{9,9,9,9},false);check(first(9,9)<0&&links.tracked(reused)&&!links.root(reused),"Parenting removes root links while preserving current generation tracking");links.pose(reused,{9,9,9,9});check(first(9,9)==reused.slot&&links.root(reused),"Unparented root returns through normal pose insertion");ledger.bindNativeMetadata(reused,9,2);links.pose(reused,{9,9,9,9});check(first(9,9)<0,"Fine-grid-only actor cannot populate coarse prey links");ledger.bindNativeMetadata(reused,9,1);links.pose(reused,{0,2,0,0});check(first(0,0)<0&&first(1,0)<0&&first(2,0)<0,"Native rectangle spanning three buckets is not linked");links.pose(reused,{-1,0,0,1});check(first(0,0)==reused.slot&&first(0,1)==reused.slot&&first(-1,0)<0,"Partially outside footprint keeps valid cached nodes without clamping");links.erase(reused);check(first(0,0)<0&&first(0,1)<0,"Outside cached-node holes do not break unlinking");links.pose(reused,{3,2,0,0});check(first(3,0)<0,"Reversed footprint inserts no nodes");
 ledger.reset();for(int i=0;i<512;i++){const auto h=ledger.allocate({},9,1);check(links.pose(h,{10,11,10,11}),"Fixed cache supports every original global actor at four nodes each");}check(ledger.count==512&&first(10,10)==511&&first(11,11)==511,"Full intrusive cache adds no gameplay actors or capacity pressure");for(int i=511;i>=0;i--){const auto h=ledger.handle(i);links.erase(h);ledger.release(h);}check(first(10,10)<0&&first(11,11)<0,"Complete scene retirement clears both ends of a maximally occupied bucket");std::cout<<checks<<" original cached coarse actor link and lifetime checks passed\n";
}
std::vector<ActorStartupEvent> decodeActorStartup(const std::vector<uint8_t>& bytes,int level,size_t sources){
 if(bytes.size()<24||std::memcmp(bytes.data(),"TNAL",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=uint32_t(level)||le32(bytes.data()+20)!=bytes.size())throw std::runtime_error("Invalid original actor startup package");
 const auto count=le32(bytes.data()+12),occupied=le32(bytes.data()+16);if(count>512||occupied>count||bytes.size()!=24+size_t(count)*24)throw std::runtime_error("Invalid actor startup extent");std::vector<ActorStartupEvent> events;int live=0;
 for(size_t p=24;p<bytes.size();p+=24){ActorStartupEvent e;e.slot=int(le32(bytes.data()+p));auto& a=e.provenance;a.kind=int(le32(bytes.data()+p+4));a.source=int32_t(le32(bytes.data()+p+8));a.reader=le32(bytes.data()+p+12);a.offset=int32_t(le32(bytes.data()+p+16));a.subobject=int(le32(bytes.data()+p+20));if(e.slot<0||e.slot>=512||a.kind<0||a.kind>ActorProvenance::Object||a.source< -1||(a.source>=0&&size_t(a.source)>=sources)||a.reader<0x436000||a.reader>0x438000||a.offset<0||a.subobject<0||a.subobject>12)throw std::runtime_error("Invalid original actor provenance");live+=a.kind!=ActorProvenance::RotateFree;events.push_back(e);}
 if(uint32_t(live)!=occupied)throw std::runtime_error("Mixed actor startup occupancy");WorldActorLedger validation;validation.initialize(events);return events;
}
void nativeActorMetadataLifetimeTests(){nativeCoarseActorLinksTests();nativeActorSpatialCacheTests();nativeLiquidDripRegistryTests();
 WorldActorLedger ledger;ActorProvenance provenance;provenance.kind=ActorProvenance::Tank;int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const auto first=ledger.allocate(provenance);check(ledger.slots[first.slot].nativeClass==-1&&ledger.slots[first.slot].nativeSpatialFlags==0,"Portable provenance never invents a native actor class or spatial mode");check(ledger.bindNativeMetadata(first,9,1)&&ledger.slots[first.slot].provenance.kind==ActorProvenance::Tank,"Explicit original metadata stays independent of semantic actor provenance");check(ledger.release(first)&&ledger.slots[first.slot].nativeClass==-1&&!ledger.slots[first.slot].nativeSpatialFlags,"Retirement clears native metadata before LIFO reuse");const auto reused=ledger.allocate({},1,2);check(reused.slot==first.slot&&ledger.slots[reused.slot].nativeClass==1&&ledger.slots[reused.slot].nativeSpatialFlags==2,"Reused global slot receives the new constructor class and spatial mode");check(!ledger.bindNativeMetadata(first,26,2)&&ledger.slots[reused.slot].nativeClass==1,"Stale generation cannot overwrite a replacement actor's native class");check(!ledger.bindNativeMetadata(reused,-1)&&!ledger.bindNativeMetadata(reused,256)&&ledger.slots[reused.slot].nativeClass==1,"Out-of-byte native classes cannot replace valid metadata");ledger.reset();bool cleared=true;for(const auto& slot:ledger.slots)cleared&=slot.nativeClass==-1&&!slot.nativeSpatialFlags;check(cleared&&!ledger.valid(reused),"Scene reset clears metadata and invalidates all old handles");std::vector<WorldActorLedger::Handle> batch;check(ledger.reserveTankTemplate({10,11},9,batch)&&ledger.slots[batch[0].slot].nativeClass==2&&ledger.slots[batch[1].slot].nativeClass==0&&ledger.slots[batch[2].slot].nativeClass==0,"Actual template reservation registers native wrapper2 and component0 at their own allocations");std::cout<<checks<<" native actor metadata lifetime checks passed\n";
}
void nativeResourceCategoryLifetimeTests(){
 WorldActorLedger ledger;int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 const auto first=ledger.allocate({},9);
 check(ledger.slots[first.slot].nativeResourceCategory<0,"Native class alone does not invent resource private byte0");
 check(ledger.bindNativeResourceCategory(first,0)&&ledger.slots[first.slot].nativeResourceCategory==0,"Recovered resource constructor binds its actual zero category");
 check(ledger.bindNativeMetadata(first,9,2)&&ledger.slots[first.slot].nativeResourceCategory==0,"Spatial mode changes preserve the same resource private allocation");
 check(!ledger.bindNativeResourceCategory(first,-1)&&!ledger.bindNativeResourceCategory(first,256)&&ledger.slots[first.slot].nativeResourceCategory==0,"Invalid resource categories cannot overwrite known constructor state");
 check(ledger.bindNativeResourceCategory(first,1)&&ledger.slots[first.slot].nativeResourceCategory==1,"Explicit native resource state retains nonzero byte values independently of its actor class");
 check(ledger.bindNativeMetadata(first,20)&&ledger.slots[first.slot].nativeResourceCategory<0&&!ledger.bindNativeResourceCategory(first,0),"Changing native class retires resource private state and rejects writes to other classes");
 check(ledger.bindNativeMetadata(first,9)&&ledger.slots[first.slot].nativeResourceCategory<0,"Rebinding a resource class requires its own explicit constructor state");
 ledger.bindNativeResourceCategory(first,0);ledger.release(first);const auto replacement=ledger.allocate({},9);
 check(replacement.slot==first.slot&&ledger.slots[replacement.slot].nativeResourceCategory<0,"LIFO global reuse does not inherit an earlier resource category");
 check(!ledger.bindNativeResourceCategory(first,1)&&ledger.slots[replacement.slot].nativeResourceCategory<0,"Stale resource generations cannot mutate the replacement actor");
 ledger.bindNativeResourceCategory(replacement,0);ledger.reset();bool cleared=true;for(const auto& slot:ledger.slots)cleared&=slot.nativeResourceCategory<0;
 check(cleared&&!ledger.bindNativeResourceCategory(replacement,0),"Scene reset clears every resource category and invalidates old writers");
 std::cout<<checks<<" native resource category lifetime checks passed\n";
}
void nativePathRegistryOwnershipTests(){
 WorldActorLedger ledger;int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(int i=0;i<200;i++)ledger.allocate();const auto a=ledger.allocate({},2),b=ledger.allocate({},2),c=ledger.allocate({},2);
 check(a.slot==200&&ledger.nativeTankIndex(a)==0&&ledger.nativePathIndex(a)==0&&ledger.nativePathIndex(b)==1&&ledger.nativePathIndex(c)==2,"Original wrappers receive separate private and path descriptor allocations independently of global512 IDs");
 check(ledger.nativePathCount==3&&ledger.nativePathCursor==2&&ledger.nativeTankCursor==2,"Both native allocators initially retain their last successful cursor");
 ledger.release(a);check(ledger.nativePathCursor==0&&ledger.nativeTankCursor==2&&ledger.nativePathCount==2,"Path descriptor retirement rewinds only the path allocator to its freed ID");
 const auto d=ledger.allocate({},2);check(d.slot==a.slot&&ledger.nativeTankIndex(d)==3&&ledger.nativePathIndex(d)==0,"After global LIFO reuse the same tank owns distinct private3 and descriptor0 IDs");
 ledger.releasePathDescriptor(a);check(ledger.nativePathIndex(d)==0&&ledger.nativePathCount==3,"Stale actor generations cannot release a replacement path descriptor");
 ledger.release(b);const auto e=ledger.allocate({},2);check(ledger.nativeTankIndex(e)==4&&ledger.nativePathIndex(e)==1,"Retiring another descriptor preserves the independently advancing private allocator");
 const int path=ledger.nativePathIndex(d);check(ledger.bindNativeMetadata(d,2,2)&&ledger.nativePathIndex(d)==path&&ledger.nativePathCount==3,"Same-class metadata changes retain the existing descriptor without a duplicate allocation");
 check(ledger.bindNativeMetadata(d,9)&&ledger.nativePathIndex(d)<0&&ledger.nativeTankIndex(d)<0&&ledger.nativePathCount==2,"Native class replacement retires both allocations at the original wrapper lifetime boundary");
 check(!ledger.bindPathDescriptor(d)&&!ledger.bindTankPrivate(d)&&ledger.nativePathCount==2,"Other native classes cannot consume tank descriptors or partial private entries");
 check(ledger.bindNativeMetadata(d,2)&&ledger.nativePathIndex(d)==0&&ledger.nativeTankIndex(d)==5,"A new tank constructor on the same actor receives independently selected registry IDs");
 bool owners=true;for(int index=0;index<96;index++){const auto owner=ledger.nativePaths[index];if(owner.slot!=WorldActorLedger::Missing)owners&=ledger.valid(owner)&&ledger.nativePathIndex(owner)==index;}
 check(owners,"Every occupied descriptor resolves its current actor generation through the wrapper's own path ID");
 bool filled=true;while(ledger.nativeTankAvailable()){if(!ledger.valid(ledger.allocate({},2))){filled=false;break;}}check(filled,"Every supported tank allocation reserves both available native registries");
 check(ledger.nativePathCount==96&&ledger.nativeTankCount==96&&!ledger.nativePathAvailable(),"Full wrapper population consumes both96-entry registries");
 const int head=ledger.freeHead,count=ledger.count,privateCursor=ledger.nativeTankCursor,pathCursor=ledger.nativePathCursor;
 check(!ledger.valid(ledger.allocate({},2))&&ledger.freeHead==head&&ledger.count==count&&ledger.nativeTankCursor==privateCursor&&ledger.nativePathCursor==pathCursor,"Full native registries reject before global allocation or either cursor mutates");
 ledger.reset();bool empty=true;for(const auto& slot:ledger.slots)empty&=slot.nativePathIndex<0;for(const auto h:ledger.nativePaths)empty&=h.slot==WorldActorLedger::Missing;
 check(empty&&!ledger.nativePathCount&&!ledger.nativePathCursor&&!ledger.nativeTankCount&&!ledger.nativeTankCursor&&!ledger.valid(d),"Scene reset clears both registries and descriptor indices before a new level");
 ActorProvenance p;p.kind=ActorProvenance::Tank;ledger.initialize({{0,p},{1,p}});const auto first=ledger.handle(0),second=ledger.handle(1);
 check(ledger.nativePathIndex(first)<0&&ledger.bindNativeMetadata(first,2)&&ledger.bindNativeMetadata(second,2)&&ledger.nativePathIndex(first)==0&&ledger.nativePathIndex(second)==1,"Replayed source actors receive descriptors from their explicit native constructor binding");
 const int before=ledger.nativePathCount;bool refused=false;try{ledger.initialize({{99,p}});}catch(const std::exception&){refused=true;}
 check(refused&&ledger.nativePathCount==before&&ledger.nativePathIndex(first)==0&&ledger.nativePathIndex(second)==1,"Rejected source replay leaves live descriptor ownership intact");
 ledger.initialize({});check(!ledger.nativePathCount&&!ledger.nativePathCursor&&!ledger.valid(first),"Successful source replay clears the previous descriptor registry");
 std::cout<<checks<<" independent native path descriptor ownership checks passed\n";
}
void nativeTankPrivateRegistryTests(){
 WorldActorLedger ledger;int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};std::vector<WorldActorLedger::Handle> prefix;for(int i=0;i<200;i++)prefix.push_back(ledger.allocate());const auto a=ledger.allocate({},2),b=ledger.allocate({},2),c=ledger.allocate({},2);check(a.slot==200&&b.slot==201&&c.slot==202&&ledger.nativeTankIndex(a)==0&&ledger.nativeTankIndex(b)==1&&ledger.nativeTankIndex(c)==2,"Native private tank IDs remain0..95 independently of high global actor IDs and portable provenance");check(ledger.nativeTankCursor==2&&ledger.nativeTankCount==3,"Native allocator retains its last successful scan cursor");ledger.release(a);const auto later=ledger.allocate({},2);check(later.slot==a.slot&&ledger.nativeTankIndex(later)==3,"Global LIFO reuse does not rewind the independent native tank scan cursor to an earlier hole");ledger.release(later);const auto current=ledger.allocate({},2);check(current.slot==later.slot&&ledger.nativeTankIndex(current)==3,"Retiring the private cursor slot permits immediate reuse at that same cursor");WorldActorLedger::Handle last;while(ledger.nativeTankAvailable())last=ledger.allocate({},2);check(ledger.nativeTankCount==96&&ledger.nativeTankIndex(last)==0&&ledger.nativeTankCursor==0,"Native private scan wraps and consumes earlier holes only after reaching the registry end");const int head=ledger.freeHead,occupied=ledger.count,cursor=ledger.nativeTankCursor;check(!ledger.valid(ledger.allocate({},2))&&ledger.freeHead==head&&ledger.count==occupied&&ledger.nativeTankCursor==cursor,"Full private tank registry refuses atomically before global allocation or cursor changes");check(!ledger.bindNativeMetadata(prefix[0],2)&&ledger.slots[prefix[0].slot].nativeClass==-1&&ledger.nativeTankCount==96,"Late metadata binding cannot overfill the native private96 registry");ledger.release(b);const auto replacement=ledger.allocate({},2);check(replacement.slot==b.slot&&ledger.nativeTankIndex(replacement)==1&&!ledger.release(b)&&ledger.valid(replacement),"Wrapped private allocation and stale global generations preserve the replacement tank");for(int slot=0;slot<512;slot++)if(ledger.slots[slot].live&&ledger.slots[slot].nativeClass==2)ledger.release(ledger.handle(slot));check(ledger.nativeTankCount==0&&ledger.nativeTankCursor==1,"Retiring every tank clears its private entry without resetting the native cursor");const auto empty=ledger.allocate({},2);check(ledger.nativeTankIndex(empty)==1,"An empty registry still allocates at its retained cursor rather than the lowest free index");ledger.reset();check(ledger.nativeTankCount==0&&ledger.nativeTankCursor==0&&ledger.nativeTankIndex(empty)<0,"Scene initialization resets native registry count, cursor and stale bindings");for(int i=0;i<512;i++)ledger.allocate();const int fullCursor=ledger.nativeTankCursor;check(!ledger.valid(ledger.allocate({},2))&&!ledger.nativeTankCount&&ledger.nativeTankCursor==fullCursor,"Full global pool leaves the independent private tank registry untouched");std::cout<<checks<<" original native private96 tank registry checks passed\n";
}
void tankTemplateAdmissionTests(){nativeActorMetadataLifetimeTests();nativeResourceCategoryLifetimeTests();nativePathRegistryOwnershipTests();nativeTankPrivateRegistryTests();int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger ledger;std::vector<WorldActorLedger::Handle> batch;check(ledger.reserveTankTemplate({100,101,102,103},99,batch)&&batch.size()==5,"Native template reservation allocates wrapper plus ordered member actors");check(batch[0].slot==0&&ledger.slots[0].provenance.kind==ActorProvenance::Tank&&ledger.slots[0].provenance.source==99,"Template wrapper reserves original global free head before its components");for(int i=0;i<4;i++)check(batch[i+1].slot==i+1&&ledger.slots[i+1].provenance.kind==ActorProvenance::Component&&ledger.slots[i+1].provenance.source==100+i,"Original template member order retains separate portable source identity");check(ledger.countKind(ActorProvenance::Tank)==1&&ledger.countKind(ActorProvenance::Component)==4,"Global typed counts include wrapper and each component independently");const auto stale=batch[3];ledger.release(stale);std::vector<WorldActorLedger::Handle> reused;check(ledger.reserveTankTemplate({200,201},199,reused)&&reused.front().slot==3&&!ledger.valid(stale),"Template wrapper honors native LIFO reuse and invalidates former component generation");check(ledger.countKind(ActorProvenance::Tank)==2&&ledger.countKind(ActorProvenance::Component)==5&&!ledger.release(stale),"Cross-kind reuse and stale release preserve typed capacity counts");int sum=0;for(int count:ledger.kindCounts)sum+=count;check(sum==ledger.count,"Portable typed count cache agrees with global occupancy");ledger.reset();check(ledger.countKind(ActorProvenance::Tank)==0&&ledger.countKind(ActorProvenance::Component)==0&&!ledger.valid(reused.front()),"Scene reset clears all typed counts and invalidates reserved template actors");
 for(int i=0;i<508;i++)ledger.allocate();batch={{12,99}};const int head=ledger.freeHead;check(!ledger.reserveTankTemplate({0,1,2,3},-1,batch)&&ledger.count==508&&ledger.freeHead==head&&batch[0].slot==12&&batch[0].generation==99,"Insufficient members-plus-wrapper capacity refuses atomically without replacing request output");ledger.reset();for(int i=0;i<507;i++)ledger.allocate();check(ledger.reserveTankTemplate({0,1,2,3},-1,batch)&&batch.front().slot==507&&batch.back().slot==511&&ledger.available()==0,"Exact native five-slot boundary admits four-member template");
 ledger.reset();ActorProvenance tank;tank.kind=ActorProvenance::Tank;std::vector<WorldActorLedger::Handle> wrappers;for(int i=0;i<96;i++)wrappers.push_back(ledger.allocate(tank,2));batch={{12,99}};check(!ledger.reserveTankTemplate({0,1,2,3},-1,batch)&&ledger.count==96&&ledger.freeHead==96&&ledger.available()==416&&batch[0].generation==99,"Separate private96 tank limit refuses while global capacity remains available");ledger.release(wrappers[0]);check(ledger.reserveTankTemplate({0,1,2,3},-1,batch)&&batch.front().slot==0&&ledger.countKind(ActorProvenance::Tank)==96,"Retired tank wrapper restores one native private admission slot");ledger.reset();check(ledger.reserveTankTemplate({},-1,batch)&&batch.size()==1&&ledger.countKind(ActorProvenance::Tank)==1,"Empty native recipe reserves only its original wrapper");const auto count=ledger.count;const auto before=ledger.freeHead;for(int mode=0;mode<3;mode++){auto sources=std::vector<int>{0};if(mode==0)sources.resize(11);if(mode==1)sources[0]=-2;check(!ledger.reserveTankTemplate(sources,mode==2?-2:-1,batch)&&ledger.count==count&&ledger.freeHead==before,"Unsupported template size or provenance refuses before actor mutation");}ActorProvenance bad;bad.kind=10;bool refused=false;try{ledger.allocate(bad);}catch(const std::exception&){refused=true;}check(refused&&ledger.count==count&&ledger.freeHead==before&&!ledger.countKind(-1)&&!ledger.countKind(10),"Invalid portable actor kind cannot corrupt typed admission counters");std::cout<<checks<<" shared native template actor-admission checks passed\n";}
void actorLedgerTests(const std::vector<ActorStartupEvent>& startup,const std::vector<uint8_t>& bytes,size_t sources){
 tankTemplateAdmissionTests();int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger ledger;check(ledger.count==0&&ledger.available()==512&&ledger.freeHead==0,"Global original actor pool starts with512 free slots");std::vector<WorldActorLedger::Handle> handles;for(int i=0;i<512;i++)handles.push_back(ledger.allocate());check(handles.front().slot==0&&handles.back().slot==511&&ledger.available()==0&&ledger.allocate().slot<0,"Global allocator fills ascending slots and refuses exhausted allocation");check(ledger.release(handles[9])&&ledger.release(handles[300])&&ledger.available()==2,"Retiring global actors returns capacity");const auto first=ledger.allocate(),second=ledger.allocate();check(first.slot==300&&second.slot==9&&ledger.count==512,"Global free list reuses most recently retired slot first");check(!ledger.valid(handles[9])&&!ledger.release(handles[9])&&ledger.valid(second),"Generation guard cannot retire a new actor through an obsolete portable handle");check(!ledger.release({})&&ledger.count==512,"Invalid handle cannot corrupt global capacity");ledger.reset();check(!ledger.valid(second)&&ledger.available()==512&&ledger.allocate().slot==0,"Reset invalidates retained portable handles and restores original initial order");
 {ledger.reset();const auto a=ledger.allocate(),b=ledger.allocate(),c=ledger.allocate();std::vector<WorldActorLedger::Handle> active;check(ledger.activeOrder(active)&&active.size()==3&&active[0].slot==c.slot&&active[1].slot==b.slot&&active[2].slot==a.slot,"Native active contact scan starts with the newest allocated actor");check(ledger.release(b)&&ledger.activeOrder(active)&&active.size()==2&&active[0].slot==c.slot&&active[1].slot==a.slot,"Retiring a middle actor unlinks the active chain without changing allocation order");const auto reused=ledger.allocate();check(reused.slot==b.slot&&ledger.activeOrder(active)&&active.size()==3&&active[0].slot==reused.slot&&active[1].slot==c.slot&&active[2].slot==a.slot,"Reused global slot re-enters the native active contact chain at its head");check(ledger.release(reused)&&ledger.release(c)&&ledger.activeOrder(active)&&active.size()==1&&active[0].slot==a.slot,"Head retirement exposes the next live actor without a stale reused generation");ledger.reset();check(ledger.activeOrder(active)&&active.empty(),"Reset clears the active contact chain independently of the free list");}
 ledger.initialize(startup);check(startup.size()==172&&ledger.count==171&&ledger.available()==341&&ledger.freeHead==172,"Source startup reconstructs171 actual actors rather than treating the crane gap as occupied");check(!ledger.slots[51].live&&!ledger.valid(ledger.handle(51))&&startup[51].provenance.kind==0,"Crane free-head rotation creates no active actor");std::vector<WorldActorLedger::Handle> startupActive;check(ledger.activeOrder(startupActive)&&startupActive.size()==171&&startupActive.front().slot==171&&startupActive.back().slot==0&&std::none_of(startupActive.begin(),startupActive.end(),[](auto h){return h.slot==51;}),"Actual source startup retains newest-first active contact order and excludes the rotated free crane slot");check(ledger.slots[53].provenance.kind==ActorProvenance::Tank&&ledger.slots[54].provenance.kind==ActorProvenance::Component&&ledger.slots[155].provenance.subobject==8&&ledger.slots[158].provenance.subobject==1,"Saved wrapper-before-members and factory child-before-wrapper order remain distinct");std::vector<int> visited;ledger.visit([&](auto h,const auto&){visited.push_back(h.slot);});check(visited.size()==171&&visited.front()==0&&visited.back()==171&&std::is_sorted(visited.begin(),visited.end())&&std::find(visited.begin(),visited.end(),51)==visited.end(),"Native update iteration uses ascending active table slots and skips the free crane gap");bool sequence=true;for(int i=172;i<512;i++)sequence&=ledger.allocate().slot==i;check(sequence&&ledger.available()==1&&ledger.freeHead==51,"Rotated crane gap stays behind the entire untouched startup free tail");check(ledger.allocate().slot==51&&ledger.available()==0&&ledger.allocate().slot<0,"Original final free slot remains reusable at the full512 actor limit");
 ledger.reset();const auto a=ledger.allocate(),b=ledger.allocate(),c=ledger.allocate();std::vector<int> order;bool changed=false;ledger.visit([&](auto h,const auto&){order.push_back(h.slot);if(h.slot==b.slot&&!changed){changed=true;ledger.release(a);ledger.release(c);ledger.allocate();ledger.allocate();ledger.allocate();}});check(order==std::vector<int>({0,1,2,3}),"Native actor pass sees newly reused higher slots once and does not revisit a lower reused slot");check(!ledger.valid(a)&&ledger.count==4,"Same-pass reuse preserves generation and occupancy accounting");
 ledger.initialize(startup);const auto before=ledger.handle(0);auto malformed=startup;malformed[53].slot=52;bool refused=false;try{ledger.initialize(malformed);}catch(const std::exception&){refused=true;}check(refused&&ledger.valid(before)&&ledger.count==171,"Malformed allocation replay fails atomically without replacing a valid ledger");
 for(int mode=0;mode<8;mode++){auto corrupt=bytes;if(mode==0)corrupt.pop_back();if(mode==1)corrupt[8]=24;if(mode==2)corrupt[16]=172;if(mode==3)corrupt[24]=1;if(mode==4)corrupt[24+51*24+4]=1;if(mode==5)for(int k=0;k<4;k++)corrupt[24+12+k]=0;if(mode==6)corrupt[24+20]=14;if(mode==7){for(int k=0;k<4;k++)corrupt[24+8+k]=0x7f;}refused=false;try{decodeActorStartup(corrupt,0,sources);}catch(const std::exception&){refused=true;}check(refused,"Source actor package rejects truncated, mixed, malformed or incorrectly rotated constructor provenance");}
 std::cout<<checks<<" global actor ledger and source startup checks passed\n";
}

void nativeCleanupResultOwnershipTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};WorldActorLedger ledger;uint8_t value=99;
 check(std::all_of(ledger.nativeCleanupResults.begin(),ledger.nativeCleanupResults.end(),[](uint8_t byte){return byte==0;}),"48cda0 zeroes every prior cleanup-result byte at scene initialization");
 check(ledger.nativeCleanupResult(511,value)&&value==0,"Cleanup reader accepts an empty global slot independently of live actor identity");value=99;check(!ledger.nativeCleanupResult(512,value)&&value==99,"Out-of-range result lookup refuses without changing its output");
 const auto actor=ledger.allocate();ledger.nativeCleanupResults[actor.slot]=7;check(ledger.nativeCleanupResult(uint16_t(actor.slot),value)&&value==7,"Original result reader retains the complete byte rather than converting it to a death flag");
 check(ledger.release(actor)&&ledger.nativeCleanupResult(uint16_t(actor.slot),value)&&value==7,"Raw global actor release does not impersonate the later48c390 result publication");const auto reused=ledger.allocate();check(reused.slot==actor.slot&&reused.generation!=actor.generation&&ledger.nativeCleanupResult(uint16_t(reused.slot),value)&&value==7,"UID reuse retains prior-pass result while port generation guards stay independent");
 ledger.reset();check(ledger.nativeCleanupResult(uint16_t(actor.slot),value)&&value==0&&!ledger.valid(reused),"New scene resets cleanup bytes with the actor table");std::cout<<checks<<" original actor cleanup-result ownership and UID-reuse checks passed\n";
}
