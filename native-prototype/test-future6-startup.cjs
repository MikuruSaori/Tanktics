'use strict';
// Actual L23 allocation identities, independently cross-checked against its saved
// named UIDs. This tests source-data preparation, not native runtime readiness.
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const {inspect}=require('../scripts/inspect-scene-models.cjs');
const {decodeLevel,missionBindings}=require('./original-level.cjs');
const {prepareActorLedger}=require('./prepare-level-activation.cjs');
const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),inventory=inspect(data);
const source=decodeLevel(data,'L:23',inventory),pack=prepareActorLedger({level:'L:23',source,write:false,quiet:true});
assert.equal(source.entities.length,182);
assert.equal(source.mission.named.length,48);
assert.equal(source.mission.triggers.records.length,188);
assert.equal(source.mission.catalog.templates.length,13);
assert(source.mission.bindings.complete);
assert.equal(pack.events.length,312);
assert.equal(pack.occupied,311); // One original crane free-head rotation, not an actor.
assert.equal(pack.events.filter(e=>e.kind===0).length,1);
for(const slot of [282,283]){
 const e=pack.events[slot],item=source.entities[e.source];
 assert.deepEqual([e.kind,e.reader,e.subobject],[7,0x437390,0]);
 assert.deepEqual([item.role,item.kind,item.subtype,item.owner,item.state],[13,1,50,1,1]);
 const record=source.scene.objectGroups.groups.find(g=>g.reader==='0x437390').records.find(r=>r.offset===e.offset),raw=Buffer.from(record.bytes,'hex');
 assert.equal(item.flags,raw.readUInt32LE(0));
 assert.deepEqual(item.position,[4,8,12].map(at=>raw.readInt32LE(at)));
 assert.deepEqual(item.angles,[20,22,24].map(at=>raw.readInt16LE(at)));
}
assert.deepEqual(pack.events.slice(308).map(e=>[e.kind,e.reader,e.subobject]),[
 [6,0x4374c0,1],[6,0x4374c0,9],[6,0x4374c0,13],[6,0x4374c0,14]
]);
const boss=source.mission.named.find(n=>n.name==='bossfloss');
assert.equal(boss.entity,308);
const wrapper=source.mission.bindings.objects[boss.entity];
assert.equal(wrapper.subobject,'wrapper');
assert.equal(source.entities[wrapper.source].role,14);
assert(pack.events.slice(308).every(e=>e.source===wrapper.source&&e.offset===wrapper.offset));
assert(source.mission.bindings.named.every(n=>n.binding),'Every original saved UID must resolve, including names after the two mines');
assert.equal(pack.bytes.toString('ascii',0,4),'TNAL');
assert.deepEqual([8,12,16,20].map(at=>pack.bytes.readUInt32LE(at)),[23,312,311,pack.bytes.length]);
for(const e of pack.events){const at=24+e.slot*24;assert.deepEqual([0,4,8,12,16,20].map(k=>pack.bytes.readInt32LE(at+k)),[e.slot,e.kind,e.source,e.reader,e.offset,e.subobject]);}

// Unrecovered 49/51 constructors must not silently shift the remainder of the
// allocation table or reuse the type50 interpretation.
const group=inventory.levels.find(l=>l.selector==='L:23').objectGroups.groups.find(g=>g.reader==='0x437390'),record=group.records[0],original=record.bytes;
try{
 for(const subtype of [49,51]){
  const raw=Buffer.from(original,'hex');raw[29]=subtype;record.bytes=raw.toString('hex');
  const unsupported=decodeLevel(data,'L:23',inventory);
  assert(!unsupported.mission.bindings.complete);
  assert.equal(unsupported.mission.bindings.covered,282);
  assert(unsupported.unresolved.some(g=>g.reader==='0x437390'&&g.count===1));
 }
}finally{record.bytes=original;}
const missingBoss={...source,entities:source.entities.filter(e=>e.role!==14)};
assert(!missionBindings(missingBoss).complete,'Missing compound identity cannot be declared covered');

// Retained actual startup packages protect previously playable scenes.
const retained={
 'L:0':'2f8343f5bfc825705992d217bdcdabf415a17d57a7eff3675337d04221e193f6',
 'L:22':'1e40f99346beab4500a6d5078e6691809103d818f6cb74ef4e6491c282db10fc',
 'L:24':'1e923aba43911557b2d4d8300153480985ec7560c143c955b56f7f304bbab584'
};
for(const [level,hash] of Object.entries(retained)){
 const bytes=prepareActorLedger({level,source:decodeLevel(data,level,inventory),write:false,quiet:true}).bytes;
 assert.equal(crypto.createHash('sha256').update(bytes).digest('hex'),hash);
}
const levelData=require('./prepare-level.cjs').prepareLevel({level:'L:23',write:process.argv.includes('--write'),quiet:true});assert.equal(levelData.entities.length,185);for(const e of levelData.entities.filter(e=>e.role===13)){assert.equal(e.kind,1);assert.equal(e.subtype,50);assert.equal(e.mode,2);assert.equal(e.owner,1);assert.equal(e.mesh,-1);}assert.equal(levelData.entities.filter(e=>e.role===14).length,1);
if(process.argv.includes('--write'))prepareActorLedger({level:'L:23',source,write:true,quiet:true});
console.log('Future6 original 312-slot/311-live startup identities, all48 named UIDs, mine/compound guards and three retained level packages passed');
