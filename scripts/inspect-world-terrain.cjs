'use strict';
// Build-specific read-only terrain research. Output contains commercial map data.
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),graphics=require('../decode_graphics.cjs');
const root=path.dirname(__dirname);
const ARCHIVE_SHA='65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f';
function parseTerrain(b){
 assert(b.length>=15,'Truncated scenario header');
 const players=b[13],version=b[14];
 assert.equal(version,14,'Unsupported scenario version');
 const headerOffset=15+players*44;
 assert(headerOffset+4<=b.length,'Truncated player records/map header');
 const outer=b[headerOffset],inner=b[headerOffset+1];
 assert(outer>0&&outer<=128&&inner>0&&inner<=128,'Invalid map dimensions');
 assert.equal(b[headerOffset+2],version,'Map version mismatch');
 const dataOffset=headerOffset+4,end=dataOffset+outer*inner;
 assert(end<=b.length,'Truncated terrain grid');
 const raw=b.subarray(dataOffset,end);
 // 0x4311d0 retains six bits, sign extends, then takes absolute value.
 const heights=Array.from(raw,v=>{const n=v&63;return Math.abs(n>=32?n-64:n);});
 return {version,players,outer,inner,headerOffset,dataOffset,end,raw,heights};
}
function inspect(data){
 assert.equal(graphics.sha(data),ARCHIVE_SHA,'Unsupported archive');
 return archive.parse(data).entries.filter(e=>e.kind==='level').map(e=>{
  const t=parseTerrain(data.subarray(e.offset,e.offset+e.size));
  return {selector:e.selector,archiveOffset:e.offset,sourceSha256:e.sha256,version:t.version,players:t.players,
   outer:t.outer,inner:t.inner,gridOffset:e.offset+t.dataOffset,gridBytes:t.raw.length,
   gridSha256:graphics.sha(t.raw),minHeight:Math.min(...t.heights),maxHeight:Math.max(...t.heights),heights:t.heights};
 });
}
function main(){
 const levels=inspect(fs.readFileSync(path.join(root,'game/data/tankdata.bin')));
 const out=path.join(root,'native-prototype/world-research');fs.mkdirSync(out,{recursive:true});
 fs.writeFileSync(path.join(out,'terrain-inventory.json'),JSON.stringify({archiveSha256:ARCHIVE_SHA,limitations:['Grid storage order is outer/inner; world-axis orientation and world-unit height scale remain unresolved.','Heights alone do not reconstruct slope templates, materials, water, objects or the original scene.'],levels},null,2)+'\n');
 console.log(JSON.stringify({levels:levels.length,firstTraining:levels.find(e=>e.selector==='L:24'),report:'native-prototype/world-research/terrain-inventory.json'},(k,v)=>k==='heights'?undefined:v));
}
if(require.main===module)main();
module.exports={parseTerrain,inspect,ARCHIVE_SHA};
