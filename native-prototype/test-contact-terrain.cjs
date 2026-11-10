'use strict';
const assert=require('assert'),fs=require('fs'),path=require('path');
const {sampleTerrain,sampleTerrainAt,sectorChoice,lookupFromExecutable,operations}=require('./contact-terrain.cjs');
const {integerGroundHeight}=require('../scripts/tank-components.cjs');
const lookup=lookupFromExecutable(fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')));
let checks=0;const equal=(a,b)=>{assert.deepEqual(a,b);checks++;};
equal(operations.map(r=>r.length),[47,47,47,47]);
const mismatch=[];const corners=Array.from({length:8},(_,i)=>lookup.readInt8(i*512));
for(let shape=0;shape<47;shape++){
 const actual=sampleTerrain(5,shape,0,0,lookup),old=integerGroundHeight(5,shape,corners);
 if(actual!==old)mismatch.push([shape,actual,old]);
 // Explicit corner outcomes for the original contact-height query, distinct
 // from the accepted integer placement helper for the ten listed shapes.
 const expected={5:62665,7:63454,14:62665,16:63454,23:62665,25:63454,32:63454,39:62665,44:62665,45:63454};
 equal(actual,Object.hasOwn(expected,shape)?expected[shape]:old);
}
equal(mismatch.map(v=>v[0]),[5,7,14,16,23,25,32,39,44,45]);
// Independent numeric fixtures span diagonal ties, every sector and all four
// cell corners. Values include signed lookup deltas and arithmetic-right-shift rounding.
const fixtures=[
 [0,0,3,[63454,63060,62665,63060,63454]],
 [31,0,0,[75277,75277,50842,63060,75277]],
 [0,31,2,[76066,63454,50053,63454,75277]],
 [31,31,1,[87889,75672,38230,75277,63454]],
 [9,4,0,[68183,66607,57936,63060,68183]],
 [4,9,3,[68577,64636,57542,63060,68577]],
 [20,24,2,[81189,71336,44930,68577,70154]],
 [24,20,1,[80795,72913,45324,68183,70548]],
 [16,15,0,[75277,69366,50842,63060,75277]],
 [15,16,2,[76066,69366,50053,63454,75277]]
];
for(const [x,z,sector,expected]of fixtures){equal(sectorChoice(x,z),sector);equal([1,2,5,35,46].map(s=>sampleTerrain(5,s,x,z,lookup)),expected);}
equal(sampleTerrain(-2,5,0,0,lookup),-25619);
equal(sampleTerrain(-2,1,9,4,lookup),-20101);
//Fractional original factory anchors use a non-square cell stride and discard
//the low eleven coordinate bits, rather than interpolating adjacent heights.
const grid={outer:2,inner:3,heights:[0,0,0,0,0,5]},codes=[0,0,0,0,0,1];
equal(sampleTerrainAt(grid,codes,65536+9*2048,131072+4*2048,lookup),68183);
equal(sampleTerrainAt(grid,codes,65536+9*2048+2047,131072+4*2048+2047,lookup),68183);
equal(sampleTerrainAt(grid,codes,65536+4*2048,131072+9*2048,lookup),68577);
for(const [x,z]of [[-1,0],[2*65536,0],[0,3*65536],[1.5,0]]){assert.throws(()=>sampleTerrainAt(grid,codes,x,z,lookup));checks++;}
for(let x=0;x<32;x++)for(let z=0;z<32;z++){
 equal(sampleTerrain(-2,0,x,z,lookup),-2*0x3144);
 for(let s=0;s<47;s++){
  const h=sampleTerrain(5,s,x,z,lookup);assert(Number.isInteger(h));checks++;
  // An entire base-height step is invariant for every rotated seam and tie.
  equal(sampleTerrain(6,s,x,z,lookup)-h,0x3144);
  if(s<9)equal(sampleTerrain(5,s+9,x,z,lookup),h);
 }
}
for(const args of [[5,47,0,0,lookup],[5,0,32,0,lookup],[5,0,0,-1,lookup],[5,0,0.5,0,lookup],[5,0,0,0,lookup.subarray(1)]]){assert.throws(()=>sampleTerrain(...args));checks++;}
console.log(JSON.stringify({checks,subcells:47*32*32,integerOriginCompared:47,integerOriginMatches:47-mismatch.length,integerOriginDifferences:mismatch,limitations:['Static binary transcription; no original-game runtime trace comparison.','Existing integer placement remains unchanged; contact query has ten distinct origin results.']}));
