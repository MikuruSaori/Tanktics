'use strict';
// Original statistics only; no movement or pathfinding policy is inferred here.
const assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const ARCHIVE_SHA='65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f';
const CACHE_BYTES=20+25*40+14+80;
function decodeDrive(bytes){
 assert(Buffer.isBuffer(bytes)&&bytes.length===CACHE_BYTES,'Invalid drive cache length');
 assert.equal(bytes.toString('ascii',0,4),'TNDV','Invalid drive cache magic');
 assert.deepEqual([4,8,12,16].map(p=>bytes.readUInt32LE(p)),[1,25,14,80],'Invalid drive cache version/counts');
 const tracks=Array.from({length:25},(_,i)=>{const p=20+i*40,flags=bytes.readUInt32LE(p),speed=bytes.readInt32LE(p+4),fields=Array.from({length:8},(_,j)=>bytes.readInt32LE(p+8+j*4));assert(flags<=3&&speed>0&&speed<=65536,'Invalid track drive statistics');assert(fields.slice(0,5).every(v=>v>=0&&v<=131072),'Invalid track surface coefficient');return {variant:i,flags,speed,fields,surfaceMultipliers:fields.slice(0,5)};});
 return {tracks,enginePowers:Array.from(bytes.subarray(1020,1034)),weaponLoads:Array.from(bytes.subarray(1034,1114))};
}
function driveFromArchive(data){
 assert(Buffer.isBuffer(data),'Expected source archive bytes');const manifest=archive.parse(data);assert.equal(manifest.archive_sha256,ARCHIVE_SHA,'Unrecognized drive source archive');
 const resources={};const resource=(selector,size)=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e&&e.size===size,'Invalid drive source resource '+selector);assert(e.offset>=0&&e.offset+e.size<=data.length,'Drive resource out of bounds');resources[selector]={offset:e.offset,size:e.size,sha256:e.sha256};return data.subarray(e.offset,e.offset+e.size);};
 const tracks=resource('6:0',1000),engines=resource('24:0',1456),weapons=resource('7:0',1920),header=Buffer.alloc(20);header.write('TNDV');[1,25,14,80].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));
 const bytes=Buffer.concat([header,tracks,Buffer.from(Array.from({length:14},(_,i)=>engines[i*104+100])),Buffer.from(Array.from({length:80},(_,i)=>weapons[i*24+20]))]);
 return {bytes,...decodeDrive(bytes),report:{archive_sha256:manifest.archive_sha256,resources,bytes:bytes.length,trackFields:'Raw 40-byte records preserved; first five fields after speed are surface coefficients. Remaining fields retain source metadata without interpretation.'}};
}
function driveTests(data){
 let checks=0;const check=(a,b)=>{assert.deepEqual(a,b);checks++;},reject=f=>{assert.throws(f);checks++;};const result=driveFromArchive(data),e=result.report.resources;
 check(result.bytes.subarray(20,1020),data.subarray(e['6:0'].offset,e['6:0'].offset+1000));
 check(result.enginePowers,Array.from({length:14},(_,i)=>data[e['24:0'].offset+i*104+100]));
 check(result.weaponLoads,Array.from({length:80},(_,i)=>data[e['7:0'].offset+i*24+20]));
 check(result.tracks[0],{variant:0,flags:1,speed:10419,fields:[0,58982,65536,72089,0,4378800,10484764,341],surfaceMultipliers:[0,58982,65536,72089,0]});
 check(result.enginePowers.slice(0,3),[1,2,4]);check(result.weaponLoads.slice(0,5),[0,1,1,1,1]);
 reject(()=>driveFromArchive(Buffer.alloc(8)));const badArchive=Buffer.from(data);badArchive[e['6:0'].offset]^=1;reject(()=>driveFromArchive(badArchive));
 reject(()=>decodeDrive(result.bytes.subarray(0,-1)));reject(()=>decodeDrive(Buffer.concat([result.bytes,Buffer.alloc(1)])));
 for(const [offset,value] of [[0,0],[4,2],[8,26],[12,15],[16,81],[20,4],[24,0],[28,0xffffffff]]){const bad=Buffer.from(result.bytes);bad.writeUInt32LE(value,offset);reject(()=>decodeDrive(bad));}
 return {checks,result};
}
module.exports={ARCHIVE_SHA,CACHE_BYTES,decodeDrive,driveFromArchive,driveTests};
