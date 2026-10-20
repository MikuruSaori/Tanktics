'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const archive=require('../extract_tankdata_fallback.cjs'),{offset}=require('./prepare-world.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs'),{encodePartMeshes}=require('./prepare-part-meshes.cjs');
function prepareSourceCombat({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 assert.equal(crypto.createHash('sha256').update(data).digest('hex'),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');assert.equal(crypto.createHash('sha256').update(exe).digest('hex'),'efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10');
 const manifest=archive.parse(data),entry=s=>{const e=manifest.entries.find(e=>e.selector===s);assert(e);return data.subarray(e.offset,e.offset+e.size);},weapons=entry('7:0'),programs=entry('8:0');assert.equal(weapons.length,80*24);assert.equal(programs.length,80*48);
 const bytes=Buffer.alloc(28+80*72+61*17+2*32);bytes.write('TNWC');[1,80,61,72,17,2].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));for(let i=0;i<80;i++){weapons.copy(bytes,28+i*72,i*24,(i+1)*24);programs.copy(bytes,28+i*72+24,i*48,(i+1)*48);}
 const descriptors=exe.subarray(offset(exe,0x68a000),offset(exe,0x68a000)+61*15),models=exe.subarray(offset(exe,0x687110),offset(exe,0x687110)+61*2);for(let i=0;i<61;i++){const p=28+80*72+i*17;descriptors.copy(bytes,p,i*15,(i+1)*15);models.copy(bytes,p+15,i*2,(i+1)*2);}
 const inventory=inspect(data),parts=[],visuals=[2,8].map((type,index)=>{const model=models.readUInt16LE(type*2),loc=modelLocation(model),mesh=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index],bounds=[0,1,2].flatMap(axis=>[Math.min(...mesh.vertices.map(v=>v[axis]))*256,Math.max(...mesh.vertices.map(v=>v[axis]))*256]);assert.equal(model,type===2?55:59);const defaults=[-65536,65536,-6553,6553,-65536,65536],collision=bounds.map((v,i)=>v||defaults[i]);parts.push({modelId:model,model:mesh,textureBase:[0,21,27,34,41][Number(loc.selector.slice(3))]});const p=28+80*72+61*17+index*32;[type,index,...collision].forEach((v,i)=>bytes.writeInt32LE(v,p+i*4));return {type,model,bounds,collision};});
 const meshes=encodePartMeshes(data,parts).bytes;if(write)for(const folder of ['world-assets','bin/world-assets']){const dir=path.join(__dirname,folder);fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'shared-source-combat.bin'),bytes);fs.writeFileSync(path.join(dir,'shared-source-combat-meshes.bin'),meshes);}
 if(!quiet)console.log(JSON.stringify({weaponDefinitions:80,projectileDescriptors:61,bytes:bytes.length,meshBytes:meshes.length,visuals}));return {bytes,meshes,weapons,programs,descriptors,models,visuals};
}
if(require.main===module)prepareSourceCombat();module.exports={prepareSourceCombat};
