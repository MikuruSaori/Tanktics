'use strict';
// 481b60 selects three mesh effects for each explicitly handled factory era.
// This catalog does not infer an era4 case or replace original effect callbacks.
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {encodePartMeshes}=require('./prepare-part-meshes.cjs');
const FACTORY_EFFECTS=[
 {era:0,fragment:133,cap:127,satellite:128,variant:4},
 {era:1,fragment:282,cap:276,satellite:277,variant:0x1001},
 {era:2,fragment:421,cap:415,satellite:416,variant:0x2001},
 {era:3,fragment:558,cap:552,satellite:553,variant:0x3000}
];
function prepareDestructionEffects({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 const digest=b=>crypto.createHash('sha256').update(b).digest('hex');assert.equal(digest(data),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');assert.equal(digest(exe),'efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10');
 const inventory=inspect(data),parts=[],definitions=FACTORY_EFFECTS.map(def=>({...def}));
 for(const d of definitions)for(const role of ['fragment','cap','satellite']){const id=d[role],loc=modelLocation(id),model=inventory.banks.find(b=>b.selector===loc.selector)?.models[loc.index];assert(model&&model.vertices.length&&model.faces.length,'Missing original factory effect mesh');parts.push({modelId:id,model,textureBase:[0,21,27,34,41][Number(loc.selector.slice(3))]});}
 const bytes=Buffer.alloc(20+definitions.length*20);bytes.write('TNDE');[1,definitions.length,parts.length,20].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));definitions.forEach((d,i)=>[d.era,d.fragment,d.cap,d.satellite,d.variant].forEach((v,j)=>bytes.writeUInt32LE(v,20+i*20+j*4)));const meshes=encodePartMeshes(data,parts).bytes;
 if(write)for(const folder of ['world-assets','bin/world-assets']){const dir=path.join(__dirname,folder);fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'shared-destruction-effects.bin'),bytes);fs.writeFileSync(path.join(dir,'shared-destruction-effects-meshes.bin'),meshes);}
 if(!quiet)console.log(JSON.stringify({factoryEras:definitions.length,models:parts.map(p=>p.modelId),bytes:bytes.length,meshBytes:meshes.length}));return {bytes,meshes,definitions,parts};
}
if(require.main===module)prepareDestructionEffects();module.exports={prepareDestructionEffects,FACTORY_EFFECTS};
