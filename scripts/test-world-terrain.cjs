'use strict';
const assert=require('assert'),fs=require('fs'),path=require('path');
const {parseTerrain,inspect}=require('./inspect-world-terrain.cjs');
const archive=require('../extract_tankdata_fallback.cjs'),graphics=require('../decode_graphics.cjs');
const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
let checks=0;function check(fn){fn();checks++;}
const levels=inspect(data),entries=archive.parse(data).entries.filter(e=>e.kind==='level');
check(()=>assert.equal(levels.length,40));
for(let i=0;i<40;i++){
 const l=levels[i],e=entries[i];
 check(()=>assert.equal(l.gridSha256,graphics.sha(data.subarray(l.gridOffset,l.gridOffset+l.gridBytes))));
 check(()=>assert.equal(l.heights.length,l.outer*l.inner));
 check(()=>assert.throws(()=>parseTerrain(data.subarray(e.offset,l.gridOffset+l.gridBytes-1)),/Truncated terrain/));
}
check(()=>assert.deepEqual([levels[24].outer,levels[24].inner],[63,63]));
check(()=>assert.deepEqual([levels[6].outer,levels[6].inner],[113,113]));
check(()=>assert.deepEqual([levels[38].outer,levels[38].inner],[64,64]));
const synthetic=Buffer.alloc(15+4+64);synthetic[14]=14;synthetic.set([8,8,14,0],15);
for(let i=0;i<64;i++)synthetic[19+i]=i|192;
check(()=>assert.deepEqual(parseTerrain(synthetic).heights,Array.from({length:64},(_,i)=>Math.abs(i<32?i:i-64))));
check(()=>assert.throws(()=>parseTerrain(Buffer.alloc(14)),/Truncated scenario/));
check(()=>{const b=Buffer.from(synthetic);b[14]=13;assert.throws(()=>parseTerrain(b),/Unsupported/);});
check(()=>{const b=Buffer.from(synthetic);b[15]=129;assert.throws(()=>parseTerrain(b),/Invalid map/);});
check(()=>{const b=Buffer.from(synthetic);b[17]=12;assert.throws(()=>parseTerrain(b),/version mismatch/);});
check(()=>{const b=Buffer.from(synthetic);b[13]=255;assert.throws(()=>parseTerrain(b),/Truncated player/);});
console.log(`${checks} world-terrain checks passed`);
