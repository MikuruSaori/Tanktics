'use strict';
// 481b60 selects three mesh effects for each explicitly handled factory era.
// This catalog does not infer an era4 case or replace original effect callbacks.
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {encodePartMeshes}=require('./prepare-part-meshes.cjs');
const archive=require('../extract_tankdata_fallback.cjs'),{offset}=require('./prepare-world.cjs');
const {extractSprite}=require('../scripts/scene-sprites.cjs'),{encodeScenery}=require('./world-scenery.cjs');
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
 const manifest=archive.parse(data),resource=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e,'Missing original effect resource');return data.subarray(e.offset,e.offset+e.size);},originalFrames=[];
 for(const line of resource('20:0').toString('ascii').split('*')[0].split(/\r?\n/).filter(s=>s.trim())){const [head,...fields]=line.split(',').map(s=>s.trim()),page=Number(head.match(/tb=(\d+)/)?.[1]);assert.equal(fields.length%5,0);for(let j=0;j<fields.length;j+=5){const [x,y,width,height]=fields.slice(j+1,j+5).map(Number);originalFrames.push({page,operation:fields[j],x,y,width,height});}}
 const sprites=[],frames=[],spritePrograms=Array.from({length:11},(_,subtype)=>{const sequence=subtype+3,p=offset(exe,0x686000+sequence*3),word=exe.readUInt16LE(p),first=word&2047,count=(word>>>11)+1,flags=exe[p+2],base=sprites.length;assert.equal(flags,1,'Unsupported original one-shot program');for(let i=0;i<count;i++){const f=originalFrames[first+i];assert(f&&['O','S'].includes(f.operation)&&Number.isInteger(f.page)&&f.width>0&&f.height>0&&f.x>=0&&f.y>=0&&f.x+f.width<=256&&f.y+f.height<=256,'Unsupported original effect frame');frames.push({index:first+i,...f});sprites.push(extractSprite(resource('11:'+f.page),f));}return {sequence,first,count,ticks:flags&31,flags,base};});
 // 466150 maps S to4;4662a0 writes0x6018, selecting blend slot3 (17:2).
 const scene=encodeScenery(sprites,[]),blend=resource('17:2');assert.equal(blend.length,65536);const spriteBytes=Buffer.alloc(32+spritePrograms.length*24+frames.length*28+scene.length+blend.length);spriteBytes.write('TNEA');[1,spritePrograms.length,frames.length,24,28,scene.length,blend.length].forEach((v,i)=>spriteBytes.writeUInt32LE(v,4+i*4));spritePrograms.forEach((d,i)=>[d.sequence,d.first,d.count,d.ticks,d.flags,d.base].forEach((v,j)=>spriteBytes.writeUInt32LE(v,32+i*24+j*4)));const meta=32+spritePrograms.length*24;frames.forEach((f,i)=>[f.index,f.operation.charCodeAt(0),f.page,f.x,f.y,f.width,f.height].forEach((v,j)=>spriteBytes.writeUInt32LE(v,meta+i*28+j*4)));const artOffset=meta+frames.length*28;scene.copy(spriteBytes,artOffset);blend.copy(spriteBytes,artOffset+scene.length);
 const groundParts=[896,897].map(id=>{const loc=modelLocation(id),model=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];assert(model.vertices.length===4&&model.vertices.every(v=>v[1]===0)&&model.faces.length===1,'Mixed original terrain patch');return {modelId:id,model,textureBase:0};}),groundMeshes=encodePartMeshes(data,groundParts).bytes,shade=resource('16:0'),groundBlend=resource('17:3');assert.equal(shade.length,8192);assert.equal(groundBlend.length,65536);const groundHeader=Buffer.alloc(20);groundHeader.write('TNGF');[1,groundMeshes.length,shade.length,groundBlend.length].forEach((v,i)=>groundHeader.writeUInt32LE(v,4+i*4));const groundBytes=Buffer.concat([groundHeader,groundMeshes,shade,groundBlend]);
 if(write)for(const folder of ['world-assets','bin/world-assets']){const dir=path.join(__dirname,folder);fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'shared-destruction-effects.bin'),bytes);fs.writeFileSync(path.join(dir,'shared-destruction-effects-meshes.bin'),meshes);fs.writeFileSync(path.join(dir,'shared-destruction-sprites.bin'),spriteBytes);fs.writeFileSync(path.join(dir,'shared-destruction-ground.bin'),groundBytes);}
 if(!quiet)console.log(JSON.stringify({factoryEras:definitions.length,models:parts.map(p=>p.modelId),bytes:bytes.length,meshBytes:meshes.length,spritePrograms:spritePrograms.length,spriteFrames:frames.length,spriteBytes:spriteBytes.length,groundBytes:groundBytes.length}));return {bytes,meshes,definitions,parts,spriteBytes,spritePrograms,frames,sprites,groundBytes,groundParts};
}
if(require.main===module)prepareDestructionEffects();module.exports={prepareDestructionEffects,FACTORY_EFFECTS};
