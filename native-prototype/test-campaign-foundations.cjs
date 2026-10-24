'use strict';
// Original campaign data coverage. This does not unlock a mission or certify playability.
const assert=require('assert'),fs=require('fs'),path=require('path');
const {prepareLevelFoundation}=require('./prepare-level.cjs');
const root=path.dirname(__dirname),data=fs.readFileSync(path.join(root,'game/data/tankdata.bin'));
const archive=require('../extract_tankdata_fallback.cjs').parse(data);
let checks=0;const check=(actual,expected)=>{assert.deepStrictEqual(actual,expected);++checks;};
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
console.log(checks+' original campaign foundation, identity, contact and mission-data checks passed (Stone Age2/3; asset coverage does not certify gameplay)');
