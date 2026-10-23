'use strict';
const assert=require('assert'),fs=require('fs'),path=require('path');
const {prepareScenePowerups,MODELS}=require('./prepare-scene-powerups.cjs');
let checks=0;const check=(a,b)=>{assert.deepStrictEqual(a,b);checks++;};
const before=new Map(['stoneage1-content-level.bin','stoneage1-content-meshes.bin','stoneage1-content-contact.bin','stoneage1-content-factory.bin'].map(f=>[f,fs.readFileSync(path.join(__dirname,'bin/world-assets',f))]));
const result=prepareScenePowerups({write:false,quiet:true}),raw=result.source.unresolved.find(g=>g.reader==='0x436f60'),contacts=JSON.parse(fs.readFileSync(path.join(__dirname,'world-assets/stoneage1-contact-manifest.json')));
check(result.records.length,raw.count);check(result.bytes.length,24+raw.count*168);check(result.bytes.toString('ascii',0,4),'TNPU');check(result.meshes.toString('ascii',0,4),'TNPM');
for(let i=0;i<raw.count;i++){
 const r=result.records[i],b=Buffer.from(raw.records[i].bytes,'hex'),p=24+i*168;
 check(r.raw,b);check(result.bytes.subarray(p+84,p+168),b);check(r.offset,raw.records[i].offset);check(r.subtype,b[0]);check(r.privateFlags,b[4]);check(r.savedFlags,b.readUInt32LE(8));check(r.mode,b.readUInt32LE(24));check(r.position,[12,16,20].map(p=>b.readInt32LE(p)));check(r.angles,[b.readInt16LE(28),b.readInt16LE(30)&4095,b.readInt16LE(32)]);check(r.model,MODELS[r.subtype]);
 const obstacle=contacts.obstacleBindings.findIndex(s=>s[0]===2&&s[1]===r.offset&&s[2]===0x436f60);assert(obstacle>=0);checks++;check(contacts.obstacleBindings[obstacle][3],r.model);check(contacts.obstacles[obstacle].position,r.position);check(contacts.obstacles[obstacle].bounds,r.bounds);check(contacts.obstacles[obstacle].flags,r.flags);check(contacts.obstacles[obstacle].mass,r.mass);
}
check(result.programs.map(p=>p.sequence),[72,73,74,75,76,77,94,78,79,80,81,82]);check(result.sprites.length,115);check(result.programs[1].count,5);check(result.programs[2].ticks,2);
for(const s of result.sprites){check(s.pixels.length,s.width*s.height);assert(s.pixels.some(v=>v!==0));checks++;}
for(const [f,b]of before)check(fs.readFileSync(path.join(__dirname,'bin/world-assets',f)),b);
console.log(checks+' original scene powerup preparation/provenance and unchanged-cache checks passed');
