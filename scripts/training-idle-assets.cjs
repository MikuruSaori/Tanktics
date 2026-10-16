'use strict';
// Decode the non-tree Training records routed by 0x4303e0/460/4f0.
const fs=require('fs'),path=require('path'),assert=require('assert');
const {inspect}=require('./inspect-scene-models.cjs');
function candidates(scene){
 const routes=[['0x437180','0x486960'],['0x437230','0x4861c0'],['0x4372e0','0x486b80']];
 return routes.flatMap(([reader,constructor])=>{
  const group=scene.objectGroups.groups.find(g=>g.reader===reader);assert(group,'Missing object group');
  return group.records.map((r,index)=>{
   const b=Buffer.from(r.bytes,'hex');assert.equal(b.length,group.stride,'Invalid object record span');assert(b.length>=32,'Truncated transform');
   const position=Array.from({length:3},(_,i)=>b.readInt32LE(4+i*4));
   return {reader,constructor,index,offset:r.offset,flags:b.readUInt32LE(0),position,
    gridPosition:position.map(v=>v/65536),orientationBytes:b.subarray(16,26).toString('hex'),
    type:b[28],variant:b[29],extra:b.subarray(32).toString('hex')};
  });
 });
}
function main(){const root=path.dirname(__dirname),scene=inspect(fs.readFileSync(path.join(root,'game/data/tankdata.bin'))).levels.find(l=>l.selector==='L:24'),objects=candidates(scene),out=path.join(root,'native-prototype/world-research/training-idle-inventory.json');
 fs.writeFileSync(out,JSON.stringify({level:'L:24',objects,limitations:['Candidate constructor routes only; gameplay roles and model mappings require original constructor analysis.','Orientation bytes retain original representation; do not infer yaw from byte position.','No scenery instances are added or moved by this inspector.']},null,2)+'\n');console.log(JSON.stringify({objects:objects.length,groups:[...new Set(objects.map(o=>o.reader))],report:'native-prototype/world-research/training-idle-inventory.json'}));}
if(require.main===module)main();module.exports={candidates};
