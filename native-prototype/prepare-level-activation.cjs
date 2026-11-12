'use strict';
// Player setup is source metadata. Runtime part/assembly initialization belongs
// to the shared engine, not a guessed serialized "active" bit.
const fs=require('fs'),path=require('path');
const {decodeLevel}=require('./original-level.cjs');
const {componentEra}=require('../scripts/tank-components.cjs');
const archive=require('../extract_tankdata_fallback.cjs');
function prepareLevelActivation({level='L:0',write=true,quiet=false,source=null}={}){
 source=source||decodeLevel(fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),level);
 if(source.def.level!==level)throw Error('Mixed activation setup');
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),entry=archive.parse(data).entries.find(e=>e.selector==='23:0');
 if(!entry||entry.size!==0x1dc)throw Error('Missing original ERAINFO table');const eras=data.subarray(entry.offset,entry.offset+entry.size);
 const parts=source.entities.flatMap((e,entity)=>e.role===1||e.role===3?[{entity,era:componentEra(eras,e.kind,e.subtype,source.players)}]:[]);
 const bytes=Buffer.alloc(24+source.players.length*20+parts.length*8);bytes.write('TNAP');
 [2,source.def.index,source.terrain.outer,source.players.length].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));
 source.players.forEach((p,i)=>[p.owner,p.era,p.control,p.color,p.team].forEach((v,k)=>bytes.writeUInt32LE(v,20+i*20+k*4)));
 const tail=20+source.players.length*20;bytes.writeUInt32LE(parts.length,tail);parts.forEach((p,i)=>{bytes.writeUInt32LE(p.entity,tail+4+i*8);bytes.writeUInt32LE(p.era,tail+8+i*8);});
 if(write)fs.writeFileSync(path.join(__dirname,'world-assets',source.def.name+'-activation.bin'),bytes);
 if(!quiet)console.log(JSON.stringify({level,players:source.players,bytes:bytes.length}));
 return {bytes,source,parts};
}
if(require.main===module)prepareLevelActivation({level:process.argv[2]||'L:0'});
function encodeMission(source){
 const m=source.mission,types={component:1,resource:2,tank:6,powerup:7,object:8},chunks=[],word=(...values)=>{const b=Buffer.alloc(values.length*4);values.forEach((v,i)=>b.writeUInt32LE(v>>>0,i*4));chunks.push(b);};
 for(const n of m.named){const binding=m.bindings.named[n.reference].binding,text=Buffer.from(n.name,'ascii'),type=binding?(binding.type==='carrier'?3+['wrapper','bird','magnet'].indexOf(binding.subobject):types[binding.type]):0;if(binding&&(!type||binding.runtime!==n.entity))throw Error('Invalid source mission identity');word(n.reference,n.entity,type,binding?.source??-1,binding?parseInt(binding.reader,16):0,binding?.offset??-1,text.length);chunks.push(text);}
 for(const r of m.triggers.records){word(r.mode);for(const list of [r.conditions,r.yes,r.no]){word(list.length);for(const c of list){word(c.opcode,c.inverted||0,c.args.length,...c.args.map(a=>a.value));}}}
 const header=Buffer.alloc(28);header.write('TNMI');const total=28+chunks.reduce((n,b)=>n+b.length,0);[4,source.def.index,m.named.length,m.triggers.count,m.bindings.covered,total].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));return Buffer.concat([header,...chunks]);
}
function prepareMission({level='L:0',write=true,quiet=false}={}){const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));require('assert').equal(require('../decode_graphics.cjs').sha(data),require('../scripts/inspect-world-terrain.cjs').ARCHIVE_SHA,'Unsupported mission archive');const source=decodeLevel(data,level),bytes=encodeMission(source);if(write)fs.writeFileSync(path.join(__dirname,'world-assets',source.def.name+'-mission.bin'),bytes);if(!quiet)console.log(JSON.stringify({level,named:source.mission.named.length,triggers:source.mission.triggers.count,bindings:source.mission.bindings.named.filter(n=>n.binding).length,bytes:bytes.length}));return {source,bytes};}
// Preserve successful startup allocation events, including485590's free-head
// rotation. Null bridge entries are still free, queued after slot511.
function prepareActorLedger({level='L:0',write=true,quiet=false,source=null}={}){
 const assert=require('assert');source=source||decodeLevel(fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),level);
 assert.equal(source.def.level,level,'Mixed actor startup level');assert(source.mission.bindings.complete,'Incomplete original constructor coverage');
 const kinds={component:1,resource:2,carrier:3,tank:4,powerup:5,object:6,projectile:7},subobjects=['','wrapper','bird','magnet','post1','post2','leaf1','leaf2','intake','base','satellite','core','shell','middle','top'];
 const events=Array.from(source.mission.bindings.objects,(actor,slot)=>{
  if(actor)return {slot,kind:kinds[actor.type],source:actor.source,reader:parseInt(actor.reader,16),offset:actor.offset,subobject:subobjects.indexOf(actor.subobject)};
  const previous=source.mission.bindings.objects[slot-1];assert(previous?.type==='carrier'&&previous.subobject==='bird','Unrecovered startup allocation gap');
  return {slot,kind:0,source:previous.source,reader:parseInt(previous.reader,16),offset:previous.offset,subobject:0};
 });
 const bytes=Buffer.alloc(24+events.length*24);bytes.write('TNAL');const occupied=events.filter(e=>e.kind).length;
 [1,source.def.index,events.length,occupied,bytes.length].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));
 events.forEach((e,i)=>{assert(Number.isInteger(e.kind)&&e.subobject>=0,'Unknown actor provenance');[e.slot,e.kind,e.source,e.reader,e.offset,e.subobject].forEach((v,k)=>bytes.writeUInt32LE(v>>>0,24+i*24+k*4));});
 if(write)fs.writeFileSync(path.join(__dirname,'world-assets',source.def.name+'-actor-ledger.bin'),bytes);
 if(!quiet)console.log(JSON.stringify({level,events:events.length,occupied,available:512-occupied,bytes:bytes.length}));return {bytes,events,occupied,source};
}
module.exports={prepareLevelActivation,encodeMission,prepareMission,prepareActorLedger};
