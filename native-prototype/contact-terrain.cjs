'use strict';
// Authored dispatch transcription of retained FUN_004ae290 / FUN_004ab1f0.
// Tables contain operation identifiers only; lookup bytes come from the local executable.
const assert=require('assert');
const {offset}=require('./prepare-world.cjs');
const {sha}=require('../decode_graphics.cjs');
const EXE_SHA='efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10';
const row=s=>s.split(' ').map(v=>v.split(':').map(Number));
// Each pair is integer base-height adjustment : 1-based lookup table, zero for flat.
const common=[
 row('0:0 0:4 0:5 0:3 0:2 0:7 0:6 0:8 0:1'),
 row('0:0 1:3 1:2 1:7 0:6 -1:8 -1:1 -1:4 0:5'),
 row('0:0 2:7 1:6 0:8 -1:1 -2:4 -1:5 0:3 1:2'),
 row('0:0 1:8 0:1 -1:4 -1:5 -1:3 0:2 1:7 1:6')
];
const seams=[
 row('0:5 0:1 0:2 0:6 0:3 0:0 0:0 0:8 0:0 0:1 0:4 0:5 0:7 0:6 0:0 0:2 0:8 0:7 0:3 0:4'),
 row('1:6 0:1 0:2 -1:5 1:7 0:0 0:0 -1:4 0:3 0:5 1:0 1:2 -1:0 -1:1 0:8 0:6 -1:4 -1:3 1:7 1:8'),
 row('0:1 0:5 0:6 0:2 0:0 0:3 0:8 0:0 1:7 1:6 1:0 1:2 -1:0 -1:1 -1:4 -1:5 0:8 0:7 0:3 0:4'),
 row('0:1 1:6 -1:5 0:2 0:0 1:7 -1:4 0:0 0:0 0:1 1:8 1:6 -1:3 -1:5 0:0 0:2 -1:4 -1:3 1:7 1:8')
];
const operations=common.map((r,s)=>Array.from({length:27},(_,i)=>r[i%9]).concat(seams[s]));
function sectorChoice(fx,fz){
 assert(Number.isInteger(fx)&&fx>=0&&fx<32&&Number.isInteger(fz)&&fz>=0&&fz<32,'Invalid terrain subcell');
 // Equality belongs to the same sectors as the original diagonal tie branches.
 if(fx===fz)return fx+fz>30?1:3;
 if(fx===31-fz)return fx<=fz?2:0;
 return fx>fz?(fx+fz<31?0:1):(fx+fz<31?3:2);
}
function lookupFromExecutable(exe){
 assert.equal(sha(exe),EXE_SHA,'Unsupported terrain executable');
 const start=offset(exe,0x68c018);assert(start+4096<=exe.length,'Truncated terrain lookup');
 return exe.subarray(start,start+4096);
}
function sampleTerrain(base,shape,fx,fz,lookupBytes){
 assert(Number.isInteger(base)&&base>=-32&&base<=31,'Invalid signed terrain base');
 assert(Number.isInteger(shape)&&shape>=0&&shape<47,'Unsupported terrain shape');
 assert(lookupBytes&&lookupBytes.length===4096,'Invalid terrain lookup');
 const sector=sectorChoice(fx,fz),[add,table]=operations[sector][shape];
 if(!table)return (base+add)*0x3144;
 const rotations=[[fx,fz],[fz,31-fx],[31-fx,31-fz],[31-fz,fx]], [x,z]=rotations[sector];
 const index=(table-1)*512+(31-x)*16+z;
 // Only a sector wedge of the nominal 32x32 coordinates is queried. Its
 // 16-byte stride, including x/z=31 boundaries, is original, not a typo.
 assert(index>=(table-1)*512&&index<table*512,'Terrain lookup outside table');
 const b=lookupBytes[index],delta=b>127?b-256:b;
 return Math.floor(((base+add)*32+delta)*0x3144/32);
}
//4ae290 splits 16:16 coordinates into a cell and five-bit subcell before
//the recovered sector/lookup dispatch. Exporters require an interior point;
//boundary clamping belongs to the runtime world query.
function sampleTerrainAt(terrain,codes,x,z,lookupBytes){assert(Number.isInteger(x)&&Number.isInteger(z)&&x>=0&&z>=0&&x<terrain.outer*65536&&z<terrain.inner*65536,'Unsupported structure terrain anchor');const ix=Math.floor(x/65536),iz=Math.floor(z/65536),q=ix*terrain.inner+iz;return sampleTerrain(terrain.heights[q],codes[q],(x-ix*65536)>>11,(z-iz*65536)>>11,lookupBytes);}
module.exports={sectorChoice,sampleTerrain,sampleTerrainAt,lookupFromExecutable,operations};
