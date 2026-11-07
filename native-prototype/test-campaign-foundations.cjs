'use strict';
// Original campaign data coverage. This does not unlock a mission or certify playability.
const assert=require('assert'),fs=require('fs'),path=require('path');
const {prepareLevelFoundation}=require('./prepare-level.cjs');
const root=path.dirname(__dirname),data=fs.readFileSync(path.join(root,'game/data/tankdata.bin'));
const archive=require('../extract_tankdata_fallback.cjs').parse(data);
let checks=0;const check=(actual,expected)=>{assert.deepStrictEqual(actual,expected);++checks;};
// Source-only coverage; the normal menu stays gated on real weapon/profile support.
function stoneAge5FoundationChecks(){
 const fifth=prepareLevelFoundation({level:'L:4',write:false,quiet:true}),source=fifth.pack.source;
 check(fifth.summary,{level:'L:4',entities:126,parts:65,contacts:605,gates:2,actors:184,missionRecords:116,messages:7,playable:false});
 check([source.mission.named.length,source.mission.bindings.complete],[25,true]);
 check(fifth.contact.report.unresolved,[]);check(fifth.contact.report.missingObstacleRecords,0);
 check(new Set(fifth.contact.report.obstacleBindings.map(x=>x.join(':'))).size,605);
 check(fifth.pack.report.water.omitted,[]);check(fifth.pack.layers.map(x=>x.type),[0,1,4]);
 check(source.mission.catalog.templates.length,13);
 check([...new Set(source.mission.catalog.templates.flatMap(x=>x.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[1,7,8,16,18,20,21,22]);
 check([...new Set(source.mission.triggers.records.flatMap(r=>r.conditions.map(c=>c.opcode)))].sort((a,b)=>a-b),[0,1,6,33,34,35,36,71]);
 check([...new Set(source.mission.triggers.records.flatMap(r=>[...r.yes,...r.no].map(c=>c.opcode)))].sort((a,b)=>a-b),[13,14,16,17,18,20,21,23,24,25,26,27,31,32,37,38,39,40,41,43,48,50,51,52,53,54,55,58,59,62,63,64,73,84]);
 const entry=archive.entries.find(e=>e.selector==='L:4'),original=data.subarray(entry.offset,entry.offset+entry.size);
 check(require('crypto').createHash('sha256').update(original).digest('hex'),'0257d1ac334f58546ad73d6dab2eaf481be62c42068502bbbce9ead3445f0619');
 for(const e of source.entities){assert(source.scene.objectGroups.groups.some(g=>g.records.some(r=>r.offset===e.offset)));const p=e.role===4||e.role===6?0:e.role===1||e.role===3||e.role===2||e.role===5?8:4;for(let axis=0;axis<3;axis++)check(e.position[axis],original.readInt32LE(e.offset+p+axis*4));}
 for(const n of source.mission.named){const mapped=source.mission.bindings.named[n.reference].binding;assert(mapped);check(mapped.runtime,n.entity);}
 check(fifth.mission.bytes.toString('ascii',0,4),'TNMI');check(fifth.mission.bytes.readUInt32LE(8),4);check(fifth.mission.bytes.readUInt32LE(12),25);check(fifth.mission.bytes.readUInt32LE(16),116);
}
function stoneAge6FoundationChecks(){
 const sixth=prepareLevelFoundation({level:'L:5',write:false,quiet:true}),source=sixth.pack.source;
 check(sixth.summary,{level:'L:5',entities:92,parts:45,contacts:715,gates:6,actors:327,missionRecords:120,messages:8,playable:false});
 check([source.mission.named.length,source.mission.bindings.complete],[28,true]);
 check(sixth.contact.report.unresolved,[]);check(sixth.contact.report.missingObstacleRecords,0);
 check(new Set(sixth.contact.report.obstacleBindings.map(x=>x.join(':'))).size,715);
 check(sixth.pack.report.water.omitted,[]);check(sixth.pack.layers.map(x=>x.type),[0,1,3,4]);
 check(source.mission.catalog.templates.length,14);
 check([...new Set(source.mission.catalog.templates.flatMap(x=>x.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[3,7,8,16,18,20,21,22]);
 check([...new Set(source.entities.filter(e=>(e.role===1||e.role===3)&&e.kind===2).map(e=>e.subtype))].sort((a,b)=>a-b),[3,8,27,64,68]);
 const records=source.mission.triggers.records;
 check([...new Set(records.flatMap(r=>r.conditions.map(c=>c.opcode)))].sort((a,b)=>a-b),[0,1,2,6,33,34,35,36,65,71,78]);
 check([...new Set(records.flatMap(r=>[...r.yes,...r.no].map(c=>c.opcode)))].sort((a,b)=>a-b),[13,14,17,18,20,21,23,24,25,26,27,32,37,38,39,40,41,43,48,50,51,52,53,54,55,58,59,62,63,64,67,73,80,81,84]);
 const entry=archive.entries.find(e=>e.selector==='L:5'),original=data.subarray(entry.offset,entry.offset+entry.size);
 check(require('crypto').createHash('sha256').update(original).digest('hex'),'e25acebc36dd8508b077ec40fece20e6cc83c2824e9e989ceb9927e89ca54cbe');
 for(const e of source.entities){assert(source.scene.objectGroups.groups.some(g=>g.records.some(r=>r.offset===e.offset)));const p=e.role===4||e.role===6?0:e.role===1||e.role===3||e.role===2||e.role===5?8:4;for(let axis=0;axis<3;axis++)check(e.position[axis],original.readInt32LE(e.offset+p+axis*4));}
 for(const n of source.mission.named){const mapped=source.mission.bindings.named[n.reference].binding;assert(mapped);check(mapped.runtime,n.entity);}
 check([source.mission.named[25].name,source.mission.named[27].name],['transocket','transmittor']);
 check(records.flatMap(r=>r.conditions.filter(c=>c.opcode===65).map(c=>[r.index,c.args.map(a=>a.value)])),[[86,[27,104,120,106,122]],[87,[27,104,120,106,122]],[88,[27,104,120,106,122]]]);
 check(records.flatMap(r=>r.yes.filter(c=>c.opcode===67).map(c=>[r.index,c.args.map(a=>a.value)])),[[74,[4,27]],[75,[2,27]],[76,[5,27]],[77,[3,27]]]);
 check(records.flatMap(r=>r.yes.filter(c=>c.opcode===80).map(c=>[r.index,c.args.map(a=>a.value)])),[[87,[27]]]);
 check(records[88].yes.filter(c=>c.opcode===81).map(c=>c.args.map(a=>a.value)),[[2]]);
 const handlers=require('../scripts/training-triggers.cjs').verifyHandlers(fs.readFileSync(path.join(root,'game/tanktics.exe')));
 check([65,67,78,80,81].map(op=>handlers[op]),[0x4bc120,0x4bc450,0x4bc540,0x4bc6b0,0x4bc7e0]);
 check(sixth.mission.bytes.toString('ascii',0,4),'TNMI');check(sixth.mission.bytes.readUInt32LE(8),5);check(sixth.mission.bytes.readUInt32LE(12),28);check(sixth.mission.bytes.readUInt32LE(16),120);
}
if(process.argv.includes('--stoneage6')){stoneAge6FoundationChecks();console.log(checks+' original StoneAge6 foundation identity/contact/script checks passed; normal admission remains gated');process.exit(0);}
if(process.argv.includes('--stoneage5')){stoneAge5FoundationChecks();console.log(checks+' original StoneAge5 foundation identity/contact/script checks passed; not playable');process.exit(0);}
const r=prepareLevelFoundation({level:'L:1',write:false,quiet:true}),s=r.pack.source;
check(r.summary,{level:'L:1',entities:106,parts:44,contacts:496,gates:0,actors:113,missionRecords:111,messages:8,playable:false});
check([s.terrain.outer,s.terrain.inner,s.scene.scenery.length],[127,127,447]);
check([s.mission.named.length,s.mission.bindings.covered,s.mission.bindings.complete],[19,114,true]);
check(s.players.map(p=>[p.era,p.control,p.color,p.team]),[[0,0,0,0],[1,2,1,1]]);
check(r.contact.report.unresolved,[]);check(r.contact.report.missingObstacleRecords,0);
check(new Set(r.contact.report.obstacleBindings.map(x=>x.join(':'))).size,496);
check([...new Set(s.water.regions.map(x=>x.type))].sort((a,b)=>a-b),[1,4,5,6]);
check(r.pack.report.water.omitted,[]);check(r.pack.layers.map(x=>x.type),[1,4,5,6]);
check(s.entities.filter(x=>x.role===6).map(x=>x.kind),[0,1,1,1]);
check(s.entities.filter(x=>x.role===11).length,7);
check(s.entities.filter(x=>x.role===10).length,7);
check(s.entities.filter(x=>x.role===3&&x.kind===2).map(x=>x.subtype),[20,20,20,20,20]);
check(s.mission.catalog.templates.length,9);
check([...new Set(s.mission.catalog.templates.flatMap(x=>x.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[2,4,8,16,19,20]);
// Independent original record offsets retain source transforms; no relocated objects.
const entry=archive.entries.find(e=>e.selector==='L:1'),original=data.subarray(entry.offset,entry.offset+entry.size);
for(const e of s.entities){const group=s.scene.objectGroups.groups.find(g=>g.records.some(v=>v.offset===e.offset));assert(group);const p=e.role===4||e.role===6?0:e.role===1||e.role===3||e.role===2||e.role===5?8:4;for(let axis=0;axis<3;axis++)check(e.position[axis],original.readInt32LE(e.offset+p+axis*4));}
for(const n of s.mission.named){const mapped=s.mission.bindings.named[n.reference].binding;assert(mapped);check(mapped.runtime,n.entity);}
check(r.ledger.events.filter(e=>!e.kind).map(e=>e.slot),[46]);
check(r.ledger.events.filter(e=>e.kind).length,113);
check(r.mission.bytes.toString('ascii',0,4),'TNMI');check(r.mission.bytes.readUInt32LE(8),1);check(r.mission.bytes.readUInt32LE(12),19);check(r.mission.bytes.readUInt32LE(16),111);
const used=conditions=>[...new Set(s.mission.triggers.records.flatMap(x=>conditions?x.conditions:[...x.yes,...x.no]).map(c=>c.opcode))].sort((a,b)=>a-b);
check(used(true),[0,1,6,33,34,35,36,71]);
check(used(false),[13,14,16,17,18,20,21,23,24,25,26,27,31,32,37,38,39,40,41,43,50,51,52,53,54,55,58,59,62,63,64,73,84]);
check(s.mission.triggers.records.flatMap(x=>[...x.yes,...x.no]).filter(c=>c.opcode===58).length,37);
const training=prepareLevelFoundation({level:'L:26',write:false,quiet:true}),v=training.pack.source;
check(training.summary,{level:'L:26',entities:33,parts:9,contacts:245,gates:4,actors:142,missionRecords:335,messages:81,playable:false});
check([v.terrain.outer,v.terrain.inner],[63,63]);
check([v.mission.named.length,v.mission.bindings.covered,v.mission.bindings.complete],[27,143,true]);
check(training.contact.report.unresolved,[]);check(training.contact.report.missingObstacleRecords,0);
check(training.pack.report.water.omitted,[]);check(training.pack.layers.map(x=>x.type),[1,4]);
check(v.entities.filter(e=>e.role===9&&e.subtype===4).map(e=>e.state),[4,0,0,1]);
check(v.entities.filter(e=>e.role===10).length,6);
check(v.mission.triggers.records.filter(r=>r.conditions.some(c=>c.opcode===79)).map(r=>[r.index,...r.conditions.filter(c=>c.opcode===79).map(c=>c.args[0].value)]),[[110,23],[295,24]]);
const trainingEntry=archive.entries.find(e=>e.selector==='L:26'),trainingOriginal=data.subarray(trainingEntry.offset,trainingEntry.offset+trainingEntry.size);
for(const e of v.entities){assert(v.scene.objectGroups.groups.some(g=>g.records.some(r=>r.offset===e.offset)));const p=e.role===4||e.role===6?0:e.role===1||e.role===3||e.role===2||e.role===5?8:4;for(let axis=0;axis<3;axis++)check(e.position[axis],trainingOriginal.readInt32LE(e.offset+p+axis*4));}
for(const n of v.mission.named){const mapped=v.mission.bindings.named[n.reference].binding;assert(mapped);check(mapped.runtime,n.entity);}
check(training.ledger.events.filter(e=>e.kind).length,142);
check(training.mission.bytes.toString('ascii',0,4),'TNMI');check(training.mission.bytes.readUInt32LE(8),26);
if(process.argv.includes('--prepared')){
 const suffixes=['.bin','-scenery.bin','-scenery-depths.bin','-scenery-state.bin','-level.bin','-meshes.bin','-sprites.bin','-water-layers.bin','-structures.bin','-receiver-models.bin','-contact.bin','-activation.bin','-mission.bin','-actor-ledger.bin','-mission-text.bin','-powerups.bin','-powerup-meshes.bin','-factory.bin','-factory-outputs.bin','-factory-meshes.bin','-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin'];
 const read=(folder,suffix)=>fs.readFileSync(path.join(__dirname,folder,'stoneage2'+suffix));
 for(const suffix of suffixes)check(read('world-assets',suffix),read('bin/world-assets',suffix));
 for(const [suffix,bytes] of [['-level.bin',r.pack.bytes],['-meshes.bin',r.pack.meshCache.bytes],['-water-layers.bin',r.pack.layerBytes],['-sprites.bin',r.pack.spriteBytes],['-contact.bin',r.contact.bytes],['-activation.bin',r.setup.bytes],['-mission.bin',r.mission.bytes],['-actor-ledger.bin',r.ledger.bytes],['-mission-text.bin',r.text.bytes]])check(read('bin/world-assets',suffix),bytes);
}
// Third-stage source coverage includes gate allocation before switches and the
// original mixed-era enemy templates. Keep this separate from playable approval.
const third=prepareLevelFoundation({level:'L:2',write:false,quiet:true}),t=third.pack.source;
check(third.summary,{level:'L:2',entities:98,parts:47,contacts:590,gates:3,actors:159,missionRecords:106,messages:7,playable:false});
check([t.terrain.outer,t.terrain.inner,t.scene.scenery.length],[127,127,501]);
check([t.mission.named.length,t.mission.bindings.covered,t.mission.bindings.complete],[21,160,true]);
check(third.contact.report.unresolved,[]);check(third.contact.report.missingObstacleRecords,0);
check(new Set(third.contact.report.obstacleBindings.map(x=>x.join(':'))).size,590);
check(third.pack.report.water.omitted,[]);check(third.pack.layers.map(x=>x.type),[1,3,4,6]);
check(t.water.groups,15);check(t.players.map(p=>[p.era,p.control,p.color,p.team]),[[0,0,0,0],[1,2,1,1]]);
check(t.entities.filter(x=>x.role===6).map(x=>[x.kind,x.subtype]),[[0,0],[1,1],[1,1]]);
check(t.entities.filter(x=>x.role===2).map(x=>[x.owner,x.memberCount]),[[1,6],[1,6],[1,6],[1,6],[0,4],[0,5]]);
check(t.entities.filter(x=>x.role===3&&x.kind===2).map(x=>x.subtype),[20,21,20,21,20,21,20,21,3,8]);
check(t.mission.catalog.templates.length,13);
check([...new Set(t.mission.catalog.templates.flatMap(x=>x.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[2,3,8,16,19,20,21]);
check(third.structures.gates.map(x=>[x.runtime,x.offset,x.era,x.yaw,x.position]),[[78,45768,1,1024,[851968,186332,4194304]],[83,45800,0,3072,[5308416,191196,1966080]],[88,45832,0,3072,[5308416,191196,6422528]]]);
const thirdEntry=archive.entries.find(e=>e.selector==='L:2'),thirdOriginal=data.subarray(thirdEntry.offset,thirdEntry.offset+thirdEntry.size);
check(thirdEntry.sha256,'51f81333fa46e8637314f352b3193b8cb43107af599f6ff4782feb28a7cd2af1');
for(const e of t.entities){const group=t.scene.objectGroups.groups.find(g=>g.records.some(v=>v.offset===e.offset));assert(group);const p=e.role===4||e.role===6?0:e.role===1||e.role===3||e.role===2||e.role===5?8:4;for(let axis=0;axis<3;axis++)check(e.position[axis],thirdOriginal.readInt32LE(e.offset+p+axis*4));}
for(const n of t.mission.named){const mapped=t.mission.bindings.named[n.reference].binding;assert(mapped);check(mapped.runtime,n.entity);}
check(t.mission.named.slice(7,10).map(n=>t.mission.bindings.named[n.reference].binding.subobject),['wrapper','wrapper','wrapper']);
check(third.ledger.events.filter(e=>!e.kind).map(e=>e.slot),[31]);check(third.ledger.events.filter(e=>e.kind).length,159);
check(third.mission.bytes.toString('ascii',0,4),'TNMI');check(third.mission.bytes.readUInt32LE(8),2);check(third.mission.bytes.readUInt32LE(12),21);check(third.mission.bytes.readUInt32LE(16),106);
const thirdUsed=conditions=>[...new Set(t.mission.triggers.records.flatMap(x=>conditions?x.conditions:[...x.yes,...x.no]).map(c=>c.opcode))].sort((a,b)=>a-b);
check(thirdUsed(true),[0,1,2,6,33,34,35,36,71]);
check(thirdUsed(false),[13,14,16,17,18,20,21,23,24,25,26,27,31,32,37,38,39,40,41,43,48,50,51,52,53,54,55,58,59,62,63,64,73,84]);
check(t.mission.triggers.records.flatMap(x=>[...x.yes,...x.no]).filter(c=>c.opcode===58).length,37);
check(t.mission.triggers.records.filter(x=>[...x.yes,...x.no].some(c=>c.opcode===48)).map(x=>[x.index,...x.yes.filter(c=>c.opcode===48).map(c=>c.args[0].value)]),[[78,7],[79,9],[80,8]]);
if(process.argv.includes('--prepared')){
 const suffixes=['.bin','-scenery.bin','-scenery-depths.bin','-scenery-state.bin','-level.bin','-meshes.bin','-sprites.bin','-water-layers.bin','-structures.bin','-receiver-models.bin','-contact.bin','-activation.bin','-mission.bin','-actor-ledger.bin','-mission-text.bin','-powerups.bin','-powerup-meshes.bin','-factory.bin','-factory-outputs.bin','-factory-meshes.bin','-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin'];
 const read=(folder,suffix)=>fs.readFileSync(path.join(__dirname,folder,'stoneage3'+suffix));
 for(const suffix of suffixes)check(read('world-assets',suffix),read('bin/world-assets',suffix));
 for(const [suffix,bytes] of [['-level.bin',third.pack.bytes],['-meshes.bin',third.pack.meshCache.bytes],['-water-layers.bin',third.pack.layerBytes],['-sprites.bin',third.pack.spriteBytes],['-contact.bin',third.contact.bytes],['-activation.bin',third.setup.bytes],['-mission.bin',third.mission.bytes],['-actor-ledger.bin',third.ledger.bytes],['-mission-text.bin',third.text.bytes]])check(read('bin/world-assets',suffix),bytes);
}
// Fourth-stage foundation preserves source sheep states and unsupported weapon
// templates; no runtime weapon substitution or frontend unlock is authorized.
const fourth=prepareLevelFoundation({level:'L:3',write:false,quiet:true}),u=fourth.pack.source;
check(fourth.summary,{level:'L:3',entities:115,parts:49,contacts:560,gates:0,actors:123,missionRecords:116,messages:7,playable:false});
check([u.terrain.outer,u.terrain.inner,u.scene.scenery.length],[127,127,507]);
check([u.mission.named.length,u.mission.bindings.covered,u.mission.bindings.complete],[22,124,true]);
check(fourth.contact.report.unresolved,[]);check(fourth.contact.report.missingObstacleRecords,0);check(new Set(fourth.contact.report.obstacleBindings.map(x=>x.join(':'))).size,560);
check(fourth.pack.report.water.omitted,[]);check(fourth.pack.layers.map(x=>x.type),[0,3,4]);check(u.water.groups,7);
check(u.players.map(p=>[p.era,p.control,p.color,p.team]),[[0,0,0,0],[1,2,1,1]]);
check(u.entities.filter(e=>e.role===2).map(e=>[e.owner,e.memberCount]),[[1,4],[1,5],[1,4],[1,8],[1,6],[1,4],[0,5]]);
check(u.entities.filter(e=>e.role===9&&e.subtype===4).map(e=>e.state),[0,0,0,0,0,0,0,2,4,4,4,4,4]);
check(u.entities.filter(e=>e.role===5).map(e=>[e.productionCount,e.productionFlags]),[[53,1]]);
check(u.entities.filter(e=>e.role===6).map(e=>[e.kind,e.subtype]),[[0,0],[1,1],[1,1],[1,1]]);
check(u.mission.catalog.templates.length,13);check([...new Set(u.mission.catalog.templates.flatMap(x=>x.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[2,3,7,16,18,19,20,21]);
const fourthEntry=archive.entries.find(e=>e.selector==='L:3'),fourthOriginal=data.subarray(fourthEntry.offset,fourthEntry.offset+fourthEntry.size);check(fourthEntry.sha256,'7fc4902543ef9273e5abfb0134a1dfb48d3865dfc87866dc8fc42be85a5be20c');
for(const e of u.entities){assert(u.scene.objectGroups.groups.some(g=>g.records.some(r=>r.offset===e.offset)));const p=e.role===4||e.role===6?0:e.role===1||e.role===3||e.role===2||e.role===5?8:4;for(let axis=0;axis<3;axis++)check(e.position[axis],fourthOriginal.readInt32LE(e.offset+p+axis*4));}
for(const n of u.mission.named){const mapped=u.mission.bindings.named[n.reference].binding;assert(mapped);check(mapped.runtime,n.entity);}
check(fourth.ledger.events.filter(e=>!e.kind).map(e=>e.slot),[38]);check(fourth.ledger.events.filter(e=>e.kind).length,123);check(fourth.mission.bytes.toString('ascii',0,4),'TNMI');check(fourth.mission.bytes.readUInt32LE(8),3);check(fourth.mission.bytes.readUInt32LE(12),22);check(fourth.mission.bytes.readUInt32LE(16),116);
check([...new Set(u.mission.triggers.records.flatMap(r=>r.conditions.map(c=>c.opcode)))].sort((a,b)=>a-b),[0,1,6,33,34,35,36,71]);
check([...new Set(u.mission.triggers.records.flatMap(r=>[...r.yes,...r.no].map(c=>c.opcode)))].sort((a,b)=>a-b),[13,14,16,17,18,20,21,23,24,25,26,27,31,32,37,38,39,40,41,43,50,51,52,53,54,55,58,59,62,63,64,73,84]);
check(u.mission.triggers.records.flatMap(r=>[...r.yes,...r.no]).filter(c=>c.opcode===58).length,37);
if(process.argv.includes('--prepared')){
 const suffixes=['.bin','-scenery.bin','-scenery-depths.bin','-scenery-state.bin','-level.bin','-meshes.bin','-sprites.bin','-water-layers.bin','-structures.bin','-receiver-models.bin','-contact.bin','-activation.bin','-mission.bin','-actor-ledger.bin','-mission-text.bin','-powerups.bin','-powerup-meshes.bin','-factory.bin','-factory-outputs.bin','-factory-meshes.bin','-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin'];
 const read=(folder,suffix)=>fs.readFileSync(path.join(__dirname,folder,'stoneage4'+suffix));for(const suffix of suffixes)check(read('world-assets',suffix),read('bin/world-assets',suffix));
 for(const [suffix,bytes] of [['-level.bin',fourth.pack.bytes],['-meshes.bin',fourth.pack.meshCache.bytes],['-water-layers.bin',fourth.pack.layerBytes],['-sprites.bin',fourth.pack.spriteBytes],['-contact.bin',fourth.contact.bytes],['-activation.bin',fourth.setup.bytes],['-mission.bin',fourth.mission.bytes],['-actor-ledger.bin',fourth.ledger.bytes],['-mission-text.bin',fourth.text.bytes]])check(read('bin/world-assets',suffix),bytes);
 const trainingSuffixes=suffixes.filter(s=>s!=='-receiver-models.bin');for(const suffix of trainingSuffixes)check(fs.readFileSync(path.join(__dirname,'world-assets','training3'+suffix)),fs.readFileSync(path.join(__dirname,'bin/world-assets','training3'+suffix)));
 for(const [suffix,bytes] of [['-level.bin',training.pack.bytes],['-meshes.bin',training.pack.meshCache.bytes],['-water-layers.bin',training.pack.layerBytes],['-sprites.bin',training.pack.spriteBytes],['-contact.bin',training.contact.bytes],['-activation.bin',training.setup.bytes],['-mission.bin',training.mission.bytes],['-actor-ledger.bin',training.ledger.bytes],['-mission-text.bin',training.text.bytes]])check(fs.readFileSync(path.join(__dirname,'bin/world-assets','training3'+suffix)),bytes);
}
stoneAge5FoundationChecks();
console.log(checks+' original campaign foundation, identity, contact and mission-data checks passed (Stone Age2/3/4/5 and Training3; asset coverage does not certify gameplay)');
