'use strict';
// 436f60/430350: independent companion; accepted scene/contact caches stay intact.
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const archive=require('../extract_tankdata_fallback.cjs'),{decodeLevel}=require('./original-level.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {encodePartMeshes}=require('./prepare-part-meshes.cjs');
const {entityTemplateFlags,sceneEnvelope}=require('./level-contact-constructors.cjs');
const {offset}=require('./prepare-world.cjs'),{EXE_SHA,extractSprite}=require('../scripts/scene-sprites.cjs');
const {encodeScenery}=require('./world-scenery.cjs');
const MODELS=[880,881,882,883,884,885,886,886,887,888,889,890];
function prepareScenePowerups({level='L:0',write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
 assert.equal(crypto.createHash('sha256').update(data).digest('hex'),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');
 const inventory=inspect(data),source=decodeLevel(data,level,inventory),manifest=archive.parse(data),masses=manifest.entries.find(e=>e.selector==='4:0');assert(masses&&masses.size===982*4);
 const group=source.unresolved.find(g=>g.reader==='0x436f60');assert(group&&group.stride===84&&group.count>0&&group.count<=64);
 const parts=[],records=group.records.map((r,index)=>{
  const raw=Buffer.from(r.bytes,'hex'),subtype=raw[0],model=MODELS[subtype];assert.equal(raw.length,84);assert(Number.isInteger(model));assert.equal(raw[4],0,'Unsupported source powerup lifetime flags');assert.equal(raw.readUInt32LE(24),2,'Unsupported source powerup transform');
  const position=[12,16,20].map(p=>raw.readInt32LE(p)),angles=[raw.readInt16LE(28),raw.readInt16LE(30)&4095,raw.readInt16LE(32)],loc=modelLocation(model),mesh=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];
  const original=[0,1,2].flatMap(a=>[Math.min(...mesh.vertices.map(v=>v[a]))*256,Math.max(...mesh.vertices.map(v=>v[a]))*256]),bounds=sceneEnvelope(original,angles),flags=((entityTemplateFlags&0xfff7ff7f)|0x4a104)>>>0,mass=data.readInt32LE(masses.offset+model*4);
  parts.push({modelId:model,textureBase:[0,21,27,34,41][Number(loc.selector.slice(3))],model:mesh});
  return {offset:r.offset,subtype,privateFlags:raw[4],savedFlags:raw.readUInt32LE(8),mode:2,position,angles,model,mesh:index,flags,mass,bounds,raw};
 });
 const bytes=Buffer.alloc(24+records.length*168);bytes.write('TNPU');[1,source.def.index,source.terrain.outer,records.length,168].forEach((n,i)=>bytes.writeUInt32LE(n,4+i*4));
 records.forEach((r,i)=>{const p=24+i*168,values=[r.offset,r.subtype,r.privateFlags,r.savedFlags,r.mode,...r.position,...r.angles,r.model,r.mesh,r.flags,r.mass,...r.bounds];assert.equal(values.length,21);values.forEach((n,j)=>bytes.writeInt32LE(n|0,p+j*4));r.raw.copy(bytes,p+84);});
 const meshes=encodePartMeshes(data,parts).bytes;
 // 40c990 ->47f0d0 selects these global sprite programs, not proxy mesh art.
 const exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));assert.equal(crypto.createHash('sha256').update(exe).digest('hex'),EXE_SHA);
 const resource=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e);return data.subarray(e.offset,e.offset+e.size);},frames=[];
 for(const line of resource('20:0').toString('ascii').split('*')[0].split(/\r?\n/).filter(s=>s.trim())){const [head,...fields]=line.split(',').map(s=>s.trim());assert.equal(fields.length%5,0);const page=Number(head.match(/tb=(\d+)/)?.[1]);for(let j=0;j<fields.length;j+=5){const values=fields.slice(j+1,j+5).map(Number);frames.push({head,page,operation:fields[j],x:values[0],y:values[1],width:values[2],height:values[3]});}}
 const sprites=[],programs=[72,73,74,75,76,77,94,78,79,80,81,82].map(sequence=>{const p=offset(exe,0x686000+sequence*3),word=exe.readUInt16LE(p),first=word&2047,count=(word>>>11)+1,ticks=exe[p+2]&31,loop=!!(exe[p+2]&128),base=sprites.length;assert(ticks>0&&loop);for(let i=0;i<count;i++){const frame=frames[first+i];assert(frame&&frame.operation==='O'&&Number.isInteger(frame.page)&&frame.x>=0&&frame.y>=0&&frame.x+frame.width<=256&&frame.y+frame.height<=256);sprites.push(extractSprite(resource('11:'+frame.page),frame));}return {sequence,first,count,ticks,loop,base};});
 const scene=encodeScenery(sprites,[]),art=Buffer.alloc(16+12*24+scene.length);art.write('TNPA');[1,12,scene.length].forEach((n,i)=>art.writeUInt32LE(n,4+i*4));programs.forEach((s,i)=>[s.sequence,s.first,s.count,s.ticks,Number(s.loop),s.base].forEach((v,j)=>art.writeUInt32LE(v,16+i*24+j*4)));scene.copy(art,16+12*24);
 if(write)for(const folder of ['world-assets','bin/world-assets']){const dir=path.join(__dirname,folder);fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,(level==='L:0'?'stoneage1-content':source.def.name)+'-powerups.bin'),bytes);fs.writeFileSync(path.join(dir,(level==='L:0'?'stoneage1-content':source.def.name)+'-powerup-meshes.bin'),meshes);fs.writeFileSync(path.join(dir,'shared-powerup-art.bin'),art);}
 if(!quiet)console.log(JSON.stringify({sourcePowerups:records.length,bytes:bytes.length,meshBytes:meshes.length,animationFrames:sprites.length,artBytes:art.length,subtypes:records.map(r=>r.subtype)}));return {bytes,meshes,records,source,art,programs,sprites};
}
if(require.main===module)prepareScenePowerups();module.exports={prepareScenePowerups,MODELS};
