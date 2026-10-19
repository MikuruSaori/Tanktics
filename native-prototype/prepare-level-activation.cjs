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
module.exports={prepareLevelActivation};
