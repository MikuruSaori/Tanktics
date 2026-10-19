'use strict';
// Player setup is source metadata. Runtime part/assembly initialization belongs
// to the shared engine, not a guessed serialized "active" bit.
const fs=require('fs'),path=require('path');
const {decodeLevel}=require('./original-level.cjs');
function prepareLevelActivation({level='L:0',write=true,quiet=false,source=null}={}){
 source=source||decodeLevel(fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),level);
 if(source.def.level!==level)throw Error('Mixed activation setup');
 const bytes=Buffer.alloc(20+source.players.length*20);bytes.write('TNAP');
 [1,source.def.index,source.terrain.outer,source.players.length].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));
 source.players.forEach((p,i)=>[p.owner,p.era,p.control,p.color,p.team].forEach((v,k)=>bytes.writeUInt32LE(v,20+i*20+k*4)));
 if(write)fs.writeFileSync(path.join(__dirname,'world-assets',source.def.name+'-activation.bin'),bytes);
 if(!quiet)console.log(JSON.stringify({level,players:source.players,bytes:bytes.length}));
 return {bytes,source};
}
if(require.main===module)prepareLevelActivation({level:process.argv[2]||'L:0'});
module.exports={prepareLevelActivation};
