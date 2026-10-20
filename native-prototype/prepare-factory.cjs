'use strict';
// 430820 preserves four-byte queue records, byte3 flags, owner and factory era.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),assert=require('assert');
const {decodeLevel}=require('./original-level.cjs');
const archive=require('../extract_tankdata_fallback.cjs'),{inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {componentModel,componentCollision,componentEra,instanceColors}=require('../scripts/tank-components.cjs');
const {encodePartMeshes}=require('./prepare-part-meshes.cjs'),{componentRuntimeFlags,entityTemplateFlags}=require('./level-contact-constructors.cjs');
function prepareFactory({level='L:0',write=true,quiet=false,source=null}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
 assert.equal(crypto.createHash('sha256').update(data).digest('hex'),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f','Unsupported original archive');
 const inventory=inspect(data);source=source||decodeLevel(data,level,inventory);assert.equal(source.def.level,level);const factories=source.entities.flatMap((e,entity)=>e.role===5?[{entity,offset:e.offset,owner:e.owner,era:e.subtype,flags:e.productionFlags,orders:e.productionEntries}]:[]);
 const bytes=Buffer.alloc(20+factories.reduce((n,f)=>n+24+f.orders.length*4,0));bytes.write('TNFP');[1,source.def.index,source.terrain.outer,factories.length].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));let p=20;
 for(const f of factories){assert(f.owner>=0&&f.owner<source.players.length&&f.era>=0&&f.era<=4&&f.flags>=0&&f.flags<=255&&f.orders.length<=128);for(const v of [f.entity,f.offset,f.owner,f.era,f.flags,f.orders.length]){bytes.writeUInt32LE(v,p);p+=4;}for(const order of f.orders){assert.equal(order.length,4);for(const v of order)bytes[p++]=v;}}
 assert.equal(p,bytes.length);
 const exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),entries=archive.parse(data).entries,resource=id=>{const e=entries.find(e=>e.selector===id);assert(e);return data.subarray(e.offset,e.offset+e.size);},mass=resource('4:0'),eraInfo=resource('23:0'),definitions=[],parts=[],seen=new Set();
 for(const f of factories)for(const o of f.orders){assert(o[1]===0||o[1]===20,'Unsupported factory output class');const kind=o[1]===0?o[2]:-1,variant=o[1]===0?o[3]:o[2],key=[o[1],kind,variant].join(':');if(seen.has(key))continue;seen.add(key);const model=o[1]===0?componentModel(exe,kind,variant,kind===3?source.players[variant].era:undefined):[880,881,882,883,884,885,886,886,887,888,889,890][variant];assert(Number.isInteger(model));const loc=modelLocation(model),original=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index],visual=[0,1,2].flatMap(a=>[Math.min(...original.vertices.map(v=>v[a]))*256,Math.max(...original.vertices.map(v=>v[a]))*256]),bounds=o[1]===0?componentCollision(visual,kind):visual,flags=o[1]===0?componentRuntimeFlags({role:3,kind}):((entityTemplateFlags&0xfff7ff7f)|0x4a104)>>>0,era=o[1]===0?componentEra(eraInfo,kind,variant,source.players):-1;
  definitions.push({type:o[1],kind,variant,era,model,flags,mass:mass.readInt32LE(model*4),bounds,minY:visual[2],maxY:visual[3],mesh:parts.length});parts.push({modelId:model,textureBase:[0,21,27,34,41][Number(loc.selector.slice(3))],model:kind===3?instanceColors(original,0):original});
 }
 const outputBytes=Buffer.alloc(16+definitions.length*64);outputBytes.write('TNFO');[1,definitions.length,parts.length].forEach((v,i)=>outputBytes.writeUInt32LE(v,4+i*4));p=16;for(const d of definitions)for(const v of [d.type,d.kind,d.variant,d.era,d.model,d.flags,d.mass,...d.bounds,d.minY,d.maxY,d.mesh]){outputBytes.writeInt32LE(v|0,p);p+=4;}const meshBytes=encodePartMeshes(data,parts).bytes;
 if(write){const dir=path.join(__dirname,'world-assets');fs.writeFileSync(path.join(dir,source.def.name+'-factory.bin'),bytes);fs.writeFileSync(path.join(dir,source.def.name+'-factory-outputs.bin'),outputBytes);fs.writeFileSync(path.join(dir,source.def.name+'-factory-meshes.bin'),meshBytes);}
 if(!quiet)console.log(JSON.stringify({level,factories:factories.length,orders:factories.reduce((n,f)=>n+f.orders.length,0),bytes:bytes.length,outputModels:definitions.length,meshBytes:meshBytes.length}));return {bytes,factories,source,definitions,outputBytes,meshBytes};
}
if(require.main===module)prepareFactory({level:process.argv[2]||'L:0'});
module.exports={prepareFactory};
