'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const {inspect,TriggerReplay,verifyHandlers,CONDITIONS,ACTIONS}=require('./training-triggers.cjs');
let checks=0;const check=f=>{f();checks++;},data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),p=inspect(data),handlers=verifyHandlers(exe);
check(()=>assert.equal(p.records.length,356));check(()=>assert.equal(p.named.length,19));
for(const table of [CONDITIONS,ACTIONS])for(const [op,[,address]] of Object.entries(table))check(()=>assert.equal(handlers[op],parseInt(address,16)));
check(()=>assert.throws(()=>verifyHandlers(Buffer.alloc(16))));check(()=>assert.throws(()=>inspect(data.subarray(0,data.length-1))));
const observations={tankCount:()=>0,occupied:()=>false,gone:()=>false,gateNotClosed:()=>false,switchActive:()=>false,inputFlags:0};
const vm=new TriggerReplay(p.records);let events=vm.step(observations);
check(()=>assert(!vm.enabled[61]&&!vm.enabled[83]&&!vm.enabled[250]&&!vm.enabled[335],'Boot disables later tutorial phases in the same sweep'));
check(()=>assert.equal(vm.timers[1],1599,'80 seconds becomes1600 updates, decremented after the sweep'));
check(()=>assert.deepEqual(events.filter(e=>e.opcode===51).map(e=>e.args[0]),[6,4,5,3,10]));
check(()=>assert.equal(vm.integers[62],1));check(()=>assert.equal(vm.integers[63],0));check(()=>assert.equal(vm.levelClock,0,'Level clock initially stopped independently of tutorial timers'));
events=vm.step({...observations,occupied:()=>true});check(()=>assert(!events.some(e=>e.opcode===50),'Presence cannot bypass a disabled phase before a tank is built'));
events=vm.step({...observations,tankCount:()=>1});
check(()=>assert(vm.flags[1]&&vm.enabled[83]&&vm.enabled[84],'Owned unit count reaches construction milestone'));
check(()=>assert(events.some(e=>e.trigger===62&&e.opcode===52&&e.args[0]===10),'Construction releases first switch wrapper'));
check(()=>assert(!vm.enabled[25]&&!vm.enabled[60],'Construction disables the initial briefing range'));
check(()=>assert(events.some(e=>e.trigger===61&&e.opcode===73),'Later records observe flags enabled earlier in the same sweep'));
events=vm.step({...observations,tankCount:()=>1,occupied:(_player,x,z)=>x===1&&z===24});
check(()=>assert(events.some(e=>e.trigger===83&&e.opcode===50&&e.args[0]===10)));
check(()=>assert(vm.flags[2]&&!vm.enabled[83]&&vm.enabled[101],'First switch advances to the second lesson'));
check(()=>assert(!vm.enabled[61]&&!vm.enabled[84],'Second lesson disables the preceding phase'));
function isolated(indices){const v=new TriggerReplay(p.records);v.enabled.fill(false);for(const i of indices)v.enabled[i]=true;return v;}
for(const [flag,record,x,z,success] of [[4,130,15,16,5],[7,171,1,1,8]]){
 let v=isolated([record]);check(()=>assert(!v.step({...observations,occupied:(_p,a,b)=>a===x&&b===z}).some(e=>e.opcode===50),'Target switch alone does not satisfy approach prerequisite'));
 v=isolated([record]);v.flags[flag]=1;const e=v.step({...observations,occupied:(_p,a,b)=>a===x&&b===z});check(()=>assert(v.flags[success]&&e.some(e=>e.opcode===50),'Approach prerequisite enables switch success'));
}
let v=isolated([129,130]);events=v.step({...observations,occupied:(_p,x,z)=>x===11&&z===15});check(()=>assert(v.flags[4]&&!v.flags[5]));events=v.step({...observations,occupied:(_p,x,z)=>x===15&&z===16});check(()=>assert(v.flags[5]));
v=isolated([253]);events=v.step({...observations,occupied:(_p,x,z)=>x===28&&z===16});check(()=>assert(v.flags[21],'Mode2 gate corridor predicate is OR'));
v=isolated([254,256]);events=v.step({...observations,occupied:(_p,x,z)=>x===29&&z===18});check(()=>assert(!v.flags[13]&&events.some(e=>e.trigger===256&&e.opcode===14&&e.args[0]===23),'Arriving beyond gate without corridor observation takes warning branch; later records can clear its flag in the same sweep'));
v=isolated([253,254,270,271]);v.step({...observations,occupied:(_p,x,z)=>x===29&&z===16});events=v.step({...observations,occupied:(_p,x,z)=>x===29&&z===18});
check(()=>assert(v.flags[13]));check(()=>assert.deepEqual(events.filter(e=>e.trigger===270).map(e=>[e.opcode,...e.args]),[[50,16],[49,7],[48,8],[18,270]]));
v=isolated([251,252]);events=v.step({...observations,switchActive:()=>true});check(()=>assert(events.some(e=>e.opcode===48)&&!events.some(e=>e.opcode===49)));
events=v.step({...observations,gateNotClosed:()=>true});check(()=>assert(events.some(e=>e.opcode===49)));
v=isolated([330,331,332,333,334,335]);
for(const z of [25,26,27,28])v.step({...observations,occupied:(_p,x,b)=>x===16&&b===z});
check(()=>assert([15,16,17,18,19].every(i=>v.flags[i]),'Final route uses OR within rows and AND across the first three row flags'));
events=v.step({...observations,occupied:(_p,x,z)=>x===17&&z===29});check(()=>assert(events.some(e=>e.opcode===38&&e.args[0]===0),'Final completion declares player0 winner'));
v=isolated([335,337]);v.flags[18]=1;events=v.step({...observations,occupied:()=>true});check(()=>assert(!events.some(e=>e.opcode===38||e.trigger===337),'Preserve source partial-route gap instead of inventing a warning'));
v=isolated([247]);v.step(observations);check(()=>assert(v.enabled[247]&&!v.enabled[261],'Preserve authored disable261 at record247'));
v=isolated([346]);v.step(observations);check(()=>assert(v.enabled[346]&&!v.enabled[328],'Preserve authored disable328 at record346'));
v=isolated([355]);events=v.step(observations);check(()=>assert(events.some(e=>e.opcode===38&&e.args[0]===1),'Failure record tests timer1, not timer14'));
v=isolated([27]);v.flags[31]=1;v.timers[1]=1500;v.running[1]=1;v.step({...observations,inputFlags:2});check(()=>assert.equal(v.timers[1],1479,'Input skip resets/restarts tutorial timer with end-of-sweep decrement'));
v=isolated([251]);check(()=>assert.throws(()=>v.step({}),/Missing original switch/,'Do not treat absent world observations as false'));
v=isolated([27]);v.flags[31]=1;check(()=>assert.throws(()=>v.step({}),/Missing original input/));
check(()=>assert.equal(p.records[351].yes[0].args[0].value,66,'Retain the source out-of-table text request for runtime-bound review'));
console.log(`${checks} Training trigger checks passed; 356 records, ${Object.keys(CONDITIONS).length} condition handlers and ${Object.keys(ACTIONS).length} action handlers verified.`);

// Source campaign programs use the same structural decoder as Training.
const {decodeLevel,parseMission,parseTankTemplates}=require('../native-prototype/original-level.cjs');
const stoneSource=decodeLevel(data,'L:0'),stoneMission=stoneSource.mission,trainingMission=decodeLevel(data,'L:24').mission;
check(()=>assert.equal(stoneMission.named.length,35));check(()=>assert.equal(stoneMission.triggers.count,161));check(()=>assert.equal(stoneMission.triggers.offset,38918));check(()=>assert.deepEqual(trainingMission.named,p.named));check(()=>assert.equal(trainingMission.triggers.count,p.records.length));
const protectedRefs=stoneMission.triggers.records.filter(r=>!r.conditions.length).flatMap(r=>r.yes.filter(a=>a.opcode===51).map(a=>a.args[0].value));
check(()=>assert.deepEqual(protectedRefs,[32,33,34,0,1,14,16,15]));check(()=>assert.deepEqual(protectedRefs.filter(r=>r<32).map(r=>stoneMission.named[r].name),['snowtrack','amtrack','power1','power3','power2']));check(()=>assert.deepEqual(stoneMission.triggers.records[96].conditions[0].args.map(a=>a.value),[0,4,60,0]));check(()=>assert.equal(stoneMission.named[14].entity,115));
const archive=require('../extract_tankdata_fallback.cjs'),entry=archive.parse(data).entries.find(e=>e.selector==='L:0'),levelBytes=data.subarray(entry.offset,entry.offset+entry.size);
check(()=>assert.throws(()=>parseMission(levelBytes.subarray(0,stoneMission.tableEnd-1),stoneMission.offset)));
const brokenExtent=Buffer.from(levelBytes);brokenExtent.writeUInt32LE(0,stoneMission.triggers.offset+4);check(()=>assert.throws(()=>parseMission(brokenExtent,stoneMission.offset)));
check(()=>assert.throws(()=>parseMission(levelBytes,-1)));console.log('12 shared campaign mission-structure and original protection-binding checks passed');
check(()=>assert.deepEqual([stoneMission.catalog.offset,stoneMission.catalog.end,stoneMission.catalog.templates.length],[38804,38918,11]));check(()=>assert.deepEqual([trainingMission.catalog.offset,trainingMission.catalog.end,trainingMission.catalog.templates.length],[9728,9747,2]));check(()=>assert.equal(stoneMission.catalog.templates.reduce((n,t)=>n+t.parts.length,0),51));check(()=>assert.deepEqual(stoneMission.catalog.templates[0].parts.map(p=>p.kind),[0,1,2,3]));check(()=>assert(stoneMission.catalog.templates.every((t,i)=>t.index===i&&t.parts.length<=10)));
for(let end=stoneMission.tableEnd;end<stoneMission.catalog.end;end++)check(()=>assert.throws(()=>parseTankTemplates(levelBytes.subarray(0,end),stoneMission.tableEnd)));
check(()=>assert.deepEqual(parseTankTemplates(Buffer.from([1,2,7,0,255,2]),0).templates[0].parts,[{kind:0,subtype:7},{kind:2,subtype:255}]));check(()=>assert.equal(parseTankTemplates(Buffer.from([0]),0).end,1));check(()=>assert.equal(parseTankTemplates(Buffer.from([1,0]),0).templates[0].parts.length,0));check(()=>assert.equal(parseTankTemplates(Buffer.concat([Buffer.from([64]),Buffer.alloc(64)]),0).templates.length,64));
for(const bytes of [Buffer.from([65]),Buffer.from([1]),Buffer.from([1,11]),Buffer.from([1,1,0]),Buffer.from([1,1,0,4])])check(()=>assert.throws(()=>parseTankTemplates(bytes,0)));
check(()=>{const bad=Buffer.from(levelBytes);bad[stoneMission.tableEnd]=65;assert.throws(()=>parseMission(bad,stoneMission.offset));});check(()=>{const bad=Buffer.from(levelBytes);bad[stoneMission.tableEnd+3]=4;assert.throws(()=>parseMission(bad,stoneMission.offset));});check(()=>assert.throws(()=>parseMission(Buffer.concat([levelBytes.subarray(0,stoneMission.catalog.end),Buffer.from([0]),levelBytes.subarray(stoneMission.catalog.end)]),stoneMission.offset)));
const templateInventory=require('./inspect-scene-models.cjs').inspect(data),archiveEntries=archive.parse(data).entries;let templateCount=0,templateParts=0;for(const scene of templateInventory.levels){const e=archiveEntries.find(e=>e.selector===scene.selector),bytes=data.subarray(e.offset,e.offset+e.size),mission=parseMission(bytes,scene.objectGroups.end);check(()=>assert.equal(mission.catalog.end,mission.triggers.offset,'Native catalog ends exactly at trigger program '+scene.selector));templateCount+=mission.catalog.templates.length;templateParts+=mission.catalog.templates.reduce((n,t)=>n+t.parts.length,0);}check(()=>assert.deepEqual([templateInventory.levels.length,templateCount,templateParts],[40,484,2530]));
console.log('Native tank-template stream order, identities, bounds, truncation and exact trigger positions verified across40 maps/484 templates/2530 components');


// 4bb040/4bafd0 and callback4bb0a0 require rank strictly above the threshold.
const ranked=new TriggerReplay(stoneMission.triggers.records);ranked.enabled.fill(false);for(const i of [94,95,96,97,101,102,103,104])ranked.enabled[i]=true;
const rankObservations={...observations,tankRanksInBucket:()=>[]};let release=ranked.step(rankObservations);check(()=>assert.deepEqual(release.filter(e=>e.opcode===51).map(e=>e.args[0]),[0,1,14,16,15]));check(()=>assert(!release.some(e=>e.opcode===52)));
release=ranked.step({...rankObservations,tankRanksInBucket:(_owner,bucket)=>bucket===(60*64+4)?[0]:[]});check(()=>assert(!release.some(e=>e.opcode===52),'Rank equal to zero does not pass the original strict predicate'));
release=ranked.step({...rankObservations,tankRanksInBucket:(owner,bucket)=>owner===0&&bucket===(60*64+4)?[1]:[]});check(()=>assert.deepEqual(release.filter(e=>e.opcode===52).map(e=>e.args[0]),[0]));check(()=>assert(!ranked.enabled[96]&&ranked.enabled[97]&&ranked.enabled[102],'One item release cannot unlock unrelated items'));
release=ranked.step({...rankObservations,tankRanksInBucket:(owner,bucket)=>owner===0&&bucket===(31*64+11)?[5]:[]});check(()=>assert.deepEqual(release.filter(e=>e.opcode===52).map(e=>e.args[0]),[14]));check(()=>assert(!ranked.enabled[102]&&ranked.enabled[103]&&ranked.enabled[104]));
check(()=>assert(!ranked.condition({opcode:71,args:[0,1,1,4].map(value=>({value}))},{tankRanksInBucket:()=>[4]})));check(()=>assert(ranked.condition({opcode:71,args:[0,1,1,4].map(value=>({value}))},{tankRanksInBucket:()=>[5]})));
check(()=>assert(!ranked.condition({opcode:71,args:[4,1,1,0].map(value=>({value}))},{})));check(()=>assert(!ranked.condition({opcode:71,args:[0,1,64,0].map(value=>({value}))},{})));check(()=>assert.throws(()=>ranked.condition({opcode:71,args:[0,1,1,0].map(value=>({value}))},{tankRanksInBucket:()=>[256]})));console.log('12 original ranked-tank item-protection release checks passed');

const bindings=stoneMission.bindings;check(()=>assert.equal(bindings.covered,172));check(()=>assert.equal(bindings.complete,true));check(()=>assert.deepEqual(bindings.named.slice(0,2).map(n=>n.binding.source),[0,1]));
for(const reference of [6,7,8,9,10,11,12,13]){const b=bindings.named[reference].binding;check(()=>assert(b&&b.type==='tank'&&b.reader==='0x436e00'&&stoneSource.entities[b.source].role===2&&stoneSource.entities[b.source].owner===1,'Named enemy tank reference binds its original wrapper'));}
check(()=>assert.deepEqual([14,15,16].map(r=>bindings.named[r].binding.offset),[29308,29392,29476]));check(()=>assert([14,15,16].every(r=>bindings.named[r].binding.source===-1&&bindings.named[r].binding.reader==='0x436f60')));
check(()=>assert(bindings.named.every(n=>n.binding),'All source named objects resolve through recovered constructors'));
check(()=>assert.deepEqual(bindings.objects.filter(b=>b?.type==='carrier').map(b=>b.subobject),['wrapper','bird','magnet']));
console.log('15 source mission identity-prefix checks passed');

check(()=>assert.equal(bindings.objects[51],null,'Original carrier free-head rotation leaves no startup actor in slot51'));check(()=>assert.equal(bindings.named[6].binding.runtime,53));console.log('2 original carrier rotated-free-slot checks passed');

for(const r of [17,18])check(()=>assert.equal(bindings.named[r].binding.reader,'0x437180'));
for(let r=19;r<=29;r++)check(()=>assert.equal(stoneSource.entities[bindings.named[r].binding.source].role,11));
check(()=>assert.equal(stoneSource.entities[bindings.named[30].binding.source].role,10));
check(()=>assert(trainingMission.bindings.named.every(n=>n.binding),'All Training named references resolve independently through the shared constructor map'));
check(()=>assert.deepEqual(trainingMission.bindings.named.slice(10).map(n=>n.binding.runtime),[33,34,35,36,37,38,39,40,41]));console.log('16 shared compound gate, switch and crate identity checks passed');

check(()=>assert.equal(bindings.named[31].binding.runtime,158));check(()=>assert.equal(stoneSource.entities[bindings.named[31].binding.source].role,5));for(const r of [32,33,34])check(()=>assert.equal(stoneSource.entities[bindings.named[r].binding.source].role,6));
const sourceCalls=new TriggerReplay(stoneMission.triggers.records);sourceCalls.enabled.fill(false);for(const i of [3,107,108,160])sourceCalls.enabled[i]=true;let called=sourceCalls.step();check(()=>assert(called.some(e=>e.trigger===108&&e.opcode===27&&e.args[0]===0)));check(()=>assert.equal(sourceCalls.returnStack.length,0));check(()=>assert(sourceCalls.halted&&called.at(-1).trigger===107));sourceCalls.flags[4]=1;called=sourceCalls.step();check(()=>assert(called.some(e=>e.opcode===73&&e.args[0]===2)));check(()=>assert(!sourceCalls.enabled[3]&&called.some(e=>e.opcode===27&&e.args[0]===1),'Actions after return run before the deferred jump'));check(()=>assert.equal(sourceCalls.returnStack.length,0));
const loop=new TriggerReplay(Array.from({length:3},(_,index)=>({index,mode:1,conditions:[],yes:index?[]:[{opcode:23,args:[{value:1}]},{opcode:19,args:[{value:0}]}],no:[]})));loop.clockRunning=true;loop.timers[0]=2;loop.running[0]=1;loop.step();check(()=>assert.equal(loop.levelClock,3,'Original sweep budget counts visited records, even with jumps'));check(()=>assert.equal(loop.timers[0],1,'Timer phase runs once per bounded sweep'));console.log('13 source complete-identity and original call-flow checks passed');

const predicates=new TriggerReplay(stoneMission.triggers.records),condition=(opcode,args,inverted=false)=>({opcode,args:args.map(value=>({value})),inverted});predicates.integers[0]=-2147483648;predicates.integers[1]=1;check(()=>assert(predicates.condition(condition(34,[0,1]),{})));check(()=>assert(!predicates.condition(condition(33,[0,1]),{})));check(()=>assert(predicates.condition(condition(33,[1,0]),{})));predicates.integers[0]=1;check(()=>assert(!predicates.condition(condition(34,[0,1]),{})));check(()=>assert(predicates.condition(condition(33,[0,1],true),{})));
let namedQuery;const bucketContext={namedInBucket:(ref,bucket)=>(namedQuery=[ref,bucket],true)};check(()=>assert(predicates.condition(condition(6,[7,1,10]),bucketContext)));check(()=>assert.deepEqual(namedQuery,[7,641]));check(()=>assert(!predicates.condition(condition(6,[7,1,10],true),bucketContext)));check(()=>assert(!predicates.condition(condition(6,[7,0,64]),{})));check(()=>assert.throws(()=>predicates.condition(condition(6,[7,1,10]),{})));
const sourceOps=[...new Set(stoneMission.triggers.records.flatMap(r=>r.conditions.map(c=>c.opcode)))];check(()=>assert(sourceOps.every(op=>CONDITIONS[op]),'Every Stone Age1 predicate now has a recovered handler mapping'));console.log('11 original campaign comparison and named-bucket predicate checks passed');

const timerCases=[[0,0],[1,0],[19,0],[20,1],[21,1],[-1,0],[-19,0],[-20,-1],[-21,-1],[32767,1638],[32768,-1638],[65535,0],[65536,0],[2147483647,0],[-2147483648,0]];for(const [ticks,seconds]of timerCases){predicates.timers[2]=ticks;predicates.action({opcode:54,args:[{value:2},{value:5}]},0,{});check(()=>assert.equal(predicates.integers[5],seconds));}predicates.timers[2]=40;predicates.action({opcode:54,args:[{value:258},{value:5}]},0,{});check(()=>assert.equal(predicates.integers[5],2));console.log('16 original timer-register conversion checks passed');

// Training2 reuses the mission parser without Training1's pinned named-table offset.
const training2=inspect(data,'L:25');assert.equal(training2.records.length,303);assert.equal(training2.named.length,31);const ownership=new TriggerReplay(training2.records),ownershipCommand={opcode:78,args:[{value:7}]};assert(!ownership.condition(ownershipCommand,{namedTankUnowned:()=>false}));assert(ownership.condition(ownershipCommand,{namedTankUnowned:ref=>ref===7}));assert(!ownership.condition({...ownershipCommand,inverted:true},{namedTankUnowned:()=>true}));assert.throws(()=>ownership.condition(ownershipCommand,{}));const moves=training2.records.flatMap(r=>[...r.yes,...r.no]).filter(c=>c.opcode===32);assert.equal(moves.length,12);assert(moves.every(c=>c.operation==='move-named-tank'&&c.handler==='0x4bbaa0'&&c.args.length===3));console.log('Training2 original303 records/31 names, twelve move actions and ownership predicate checks passed');

//4bb140 uses an unsigned qword seconds input, double20 and __ftol low32.
for(const [seconds,ticks] of [[0,0],[1,20],[90,1800],[1200,24000],[214748364,-16],[214748365,4],[2147483647,-20],[-1,-20],[-2147483648,0]]){
 assert.equal(Number(BigInt.asIntN(32,BigInt.asUintN(32,BigInt(seconds))*20n)),ticks);
 const exact=condition(8,[seconds]);predicates.levelClock=ticks;assert(predicates.condition(exact,{}));predicates.levelClock=(ticks-1)|0;assert(!predicates.condition(exact,{}));predicates.levelClock=(ticks+1)|0;assert(!predicates.condition(exact,{}));assert(predicates.condition({...exact,inverted:true},{}));
}
console.log('36 original level-clock equality, inversion and wrapped unsigned seconds checks passed');

// Every original Training5 record is annotated by a verified registered handler;
// this is archive/graph validation, not a simulation of its world effects.
const defense=require('./training-triggers.cjs').program(data,'L:28');assert.equal(defense.records.length,83);assert.equal(defense.named.length,7);
const waves=defense.records.filter(r=>r.yes.some(c=>c.opcode===58));assert.deepEqual(waves.map(r=>r.conditions.find(c=>c.opcode===8).args[0].value),[90,240,360,480,600,720,840,960,1080,1200]);
assert.deepEqual(waves.map(r=>r.yes.find(c=>c.opcode===58).args.map(a=>a.value)),Array.from({length:10},()=>[1,1,10,44,0]));assert(defense.records[33].yes.some(c=>c.opcode===18&&c.args[0].value===31));
console.log('Original Training5 complete83-record/7-name graph and ten authored reinforcement clocks/templates mapped');
