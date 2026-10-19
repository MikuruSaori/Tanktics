'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {componentModel,instanceColors,integerGroundHeight}=require('../scripts/tank-components.cjs');
const {decodeLevel}=require('./original-level.cjs'),{prepare,offset}=require('./prepare-world.cjs');
const {prepareScenery}=require('./prepare-scenery.cjs'),{encodePartMeshes}=require('./prepare-part-meshes.cjs');
const {encodeWater,animationProfiles}=require('./world-water.cjs');
const {rotate}=require('./world-idle.cjs');
function prepareLevel({level='L:0',write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),inventory=inspect(data),source=decodeLevel(data,level,inventory),def=source.def;
 const world=prepare({level,write,quiet:true}),scenery=prepareScenery({level,world,write,quiet:true}),manifest=archive.parse(data),parts=[],meshMap=new Map();
 const model=id=>{const loc=modelLocation(id);return inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];};
 const mesh=(id,radar=false)=>{if(id<0)return -1;const key=id+':'+radar;if(meshMap.has(key))return meshMap.get(key);const loc=modelLocation(id),index=parts.length;parts.push({modelId:id,textureBase:[0,21,27,34,41][Number(loc.selector.slice(3))],model:radar?instanceColors(model(id),0):model(id)});meshMap.set(key,index);return index;};
 const entities=source.entities.map(e=>({...e,serializedPosition:e.position.slice()}));
 for(const e of entities){if(e.role===1||e.role===3){
   // Player0's Stoneage radar is established; enemy player-era setup remains
   // unresolved. Preserve enemy ownership and omit that mesh instead of guessing.
   e.modelId=e.kind===3?(e.owner===0?componentModel(exe,3,0,0):-1):componentModel(exe,e.kind,e.subtype);
  }e.mesh=mesh(e.modelId,e.kind===3&&(e.role===1||e.role===3));}
 const lookup=Array.from({length:8},(_,i)=>exe.readInt8(offset(exe,0x68c018+i*512)));
 const ground=(x,z)=>{assert(Number.isInteger(x)&&Number.isInteger(z)&&x>=0&&z>=0&&x<world.t.outer&&z<world.t.inner,'Unsupported structure terrain anchor');const q=x*world.t.inner+z;return integerGroundHeight(world.t.heights[q],world.codes[q],lookup);};
 const bounds=id=>[Math.min(...model(id).vertices.map(v=>v[1]))*256,Math.max(...model(id).vertices.map(v=>v[1]))*256];
 const child=(root,parent,id,local)=>entities.push({...root,role:7,parent,modelId:id,mesh:mesh(id),position:local,angles:[0,0,0],mode:2,kind:-1});
 for(let i=0;i<source.entities.length;i++){const e=entities[i];
  if(e.role===5){assert.equal(e.subtype,0,'Unrecovered factory era');assert(e.angles[0]===0&&e.angles[2]===0,'Unsupported factory tilt');const [x,,z]=e.position;e.position=[x,ground(x/65536,z/65536)-bounds(62)[0],z];
   child(e,i,62,[0,0,0]);child(e,i,61,[0,bounds(62)[1]-bounds(61)[0],0]);
   const side=rotate([0,0,8],e.angles[1]),tx=x+Math.round(side[0]*65536),tz=z+Math.round(side[2]*65536);
   entities.push({...e,role:8,parent:-1,position:[tx,ground(tx/65536,tz/65536)-bounds(63)[0],tz],modelId:63,mesh:mesh(63)});
  }else if(e.role===6){assert(e.subtype<=3,'Unrecovered receiver era');if(e.kind===0){e.modelId=[100,240,379,513][e.subtype];e.mesh=mesh(e.modelId);}
   else{const ids=[[115,116,126],[255,256,266],[394,395,405],[528,529,539]][e.subtype],dy=bounds(ids[0])[1]-bounds(ids[1])[0];child(e,i,ids[0],[0,0,0]);child(e,i,ids[1],[0,dy,0]);child(e,i,ids[2],[0,dy,0]);}
  }
 }
 const meshCache=encodePartMeshes(data,parts),supported=source.water.regions.filter(r=>r.type===1),omitted=source.water.regions.filter(r=>r.type!==1),waterSource={...source.water,regions:supported};
 const entry=id=>{const e=manifest.entries.find(e=>e.selector===id);assert(e,'Missing resource '+id);return data.subarray(e.offset,e.offset+e.size);};
 const water=encodeWater(waterSource,world.t,entry('10:1'),animationProfiles(entry('22:0')));
 const header=Buffer.alloc(40);header.write('TNLD');[1,def.index,world.t.outer,entities.length,parts.length,source.unresolved.length,scenery.instances.length,supported.length,omitted.length].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));
 const records=entities.map(e=>{const b=Buffer.alloc(80),values=[e.role,e.parent,e.owner,e.modelId,e.mesh,...e.position,e.mode,...e.angles,e.flags|0,e.state,e.kind,e.subtype,e.offset,e.memberCount||0,e.productionCount||0,0];values.forEach((v,i)=>b.writeInt32LE(v,i*4));return b;});
 const unknown=source.unresolved.map(g=>{const b=Buffer.alloc(12);[parseInt(g.reader,16),g.count,g.stride].forEach((v,i)=>b.writeUInt32LE(v,i*4));return b;});
 const bytes=Buffer.concat([header,...records,...unknown]),report={level,definition:def,entities,unresolved:source.unresolved,playerRecords:source.playerRecords,water:{supported:supported.length,omitted:omitted.map(r=>({type:r.type,offset:r.offset})),polygons:water.polygons.length},limitations:['Development inspection only; no mission VM, production, enemies, collision or crane interaction in this scene.','Enemy radar meshes and player-era setup remain unresolved; original ownership is retained.','Class17/compound31 receiver identities are inferred; source constructors, models and transforms are recovered.','Tank members are attached sequentially to roots; saved member transforms do not create independent tanks. Activation, hidden/template state and original runtime comparison remain unresolved.','Only type1 water is rendered. Other water records are retained and explicitly omitted.','Setup camera precedes original follow/briefing camera; renderer retains accepted affine/shading/sorting approximations.']};
 if(write){const dir=path.join(__dirname,'world-assets'),depths=Buffer.alloc(scenery.instances.length*8);scenery.instances.forEach((o,i)=>depths.writeDoubleLE(o.depth/65536,i*8));fs.writeFileSync(path.join(dir,def.name+'-scenery-depths.bin'),depths);fs.writeFileSync(path.join(dir,def.name+'-level.bin'),bytes);fs.writeFileSync(path.join(dir,def.name+'-meshes.bin'),meshCache.bytes);fs.writeFileSync(path.join(dir,def.name+'-water.bin'),water.bytes);fs.writeFileSync(path.join(dir,def.name+'-level-manifest.json'),JSON.stringify(report,null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify({level,entities:entities.length,meshes:parts.length,scenery:scenery.instances.length,water:report.water,unresolved:source.unresolved.map(({reader,count})=>({reader,count}))}));
 return {source,world,scenery,entities,parts,bytes,meshCache,water,report};
}
if(require.main===module)prepareLevel({level:process.argv[2]||'L:0'});module.exports={prepareLevel};
