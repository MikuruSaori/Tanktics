'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {componentModel,instanceColors,integerGroundHeight}=require('../scripts/tank-components.cjs');
const {decodeLevel}=require('./original-level.cjs'),{prepare,offset}=require('./prepare-world.cjs');
const {prepareScenery}=require('./prepare-scenery.cjs'),{encodePartMeshes}=require('./prepare-part-meshes.cjs');
const {encodeWater,animationProfiles}=require('./world-water.cjs');
const {rotate}=require('./world-idle.cjs');
const {switchIdleFrames}=require('../scripts/scene-sprites.cjs'),{encodeScenery}=require('./world-scenery.cjs');
function prepareLevel({level='L:0',write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),inventory=inspect(data),source=decodeLevel(data,level,inventory),def=source.def;
 const world=prepare({level,write,quiet:true}),scenery=prepareScenery({level,world,write,quiet:true}),manifest=archive.parse(data),parts=[],meshMap=new Map();
 const model=id=>{const loc=modelLocation(id);return inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];};
 const mesh=(id,radar=false)=>{if(id<0)return -1;const key=id+':'+radar;if(meshMap.has(key))return meshMap.get(key);const loc=modelLocation(id),index=parts.length;parts.push({modelId:id,textureBase:[0,21,27,34,41][Number(loc.selector.slice(3))],model:radar?instanceColors(model(id),0):model(id)});meshMap.set(key,index);return index;};
 const entities=source.entities.map(e=>({...e,serializedPosition:e.position.slice()}));
 for(const e of entities){if(e.role===1||e.role===3){
   if(e.kind===3){const player=source.players.find(p=>p.owner===e.owner);assert(player,'Missing radar owner setup');e.modelId=componentModel(exe,3,e.subtype,player.era);}
   else e.modelId=componentModel(exe,e.kind,e.subtype);
  }else if(e.role===9){assert([0,1,4].includes(e.subtype),'Unsupported resource subtype');e.modelId={0:575,1:576,4:593}[e.subtype];}
  else if(e.role===10){assert(e.subtype<=5,'Unsupported crate subtype');e.modelId=691+e.subtype;}
  else if(e.role===11){assert.equal(e.era,0,'Unsupported switch era');e.modelId=70;e.sprite=0;}
  e.mesh=e.role===11?-1:mesh(e.modelId,e.kind===3&&(e.role===1||e.role===3));}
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
 const meshCache=encodePartMeshes(data,parts),{supported,omitted,layers,water,layerBytes}=buildWaterLayers(source,data,manifest);
 const spriteBytes=encodeScenery(switchIdleFrames(data,manifest),[]);
 const header=Buffer.alloc(40);header.write('TNLD');[2,def.index,world.t.outer,entities.length,parts.length,source.unresolved.length,scenery.instances.length,supported.length,omitted.length].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));
 const records=entities.map(e=>{const b=Buffer.alloc(80),values=[e.role,e.parent,e.owner,e.modelId,e.mesh,...e.position,e.mode,...e.angles,e.flags|0,e.state,e.kind,e.subtype,e.offset,e.memberCount||0,e.productionCount||e.timer||0,e.sprite??-1];values.forEach((v,i)=>b.writeInt32LE(v,i*4));return b;});
 const unknown=source.unresolved.map(g=>{const b=Buffer.alloc(12);[parseInt(g.reader,16),g.count,g.stride].forEach((v,i)=>b.writeUInt32LE(v,i*4));return b;});
 const bytes=Buffer.concat([header,...records,...unknown]),report={level,definition:def,entities,unresolved:source.unresolved,players:source.players,playerRecords:source.playerRecords,water:{supported:supported.length,omitted:omitted.map(r=>({type:r.type,offset:r.offset})),layers:layers.map(l=>({type:l.type,resource:'10:'+l.type,regions:l.focus.length,polygons:l.polygons.length})),polygons:layers.reduce((n,l)=>n+l.polygons.length,0)},limitations:['Development inspection only; no mission VM, production, enemies, collision or crane interaction in this scene.','Class17/compound31 receiver identities are inferred; source constructors, models and transforms are recovered.','Tank members are attached sequentially to roots; saved member transforms do not create independent tanks. Activation, hidden/template state and original runtime comparison remain unresolved.','Original materials1/3/4/5 are rendered; hazard contact behavior and semantic identification remain separately unverified.','Sheep use their constructor mesh in a static pose; original sheep animations are deferred. Switches retain OFF constructor state and serialized timers; no script pulses are applied.','Setup camera precedes original follow/briefing camera; renderer retains accepted affine/shading/sorting approximations.']};
 if(write){const dir=path.join(__dirname,'world-assets'),depths=Buffer.alloc(scenery.instances.length*8);scenery.instances.forEach((o,i)=>depths.writeDoubleLE(o.depth/65536,i*8));fs.writeFileSync(path.join(dir,def.name+'-scenery-depths.bin'),depths);fs.writeFileSync(path.join(dir,def.name+'-level.bin'),bytes);fs.writeFileSync(path.join(dir,def.name+'-meshes.bin'),meshCache.bytes);fs.writeFileSync(path.join(dir,def.name+'-sprites.bin'),spriteBytes);fs.writeFileSync(path.join(dir,def.name+'-water-layers.bin'),layerBytes);fs.writeFileSync(path.join(dir,def.name+'-level-manifest.json'),JSON.stringify(report,null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify({level,entities:entities.length,meshes:parts.length,scenery:scenery.instances.length,water:report.water,unresolved:source.unresolved.map(({reader,count})=>({reader,count}))}));
 return {source,world,scenery,entities,parts,bytes,meshCache,water,layers,layerBytes,spriteBytes,report};
}
function buildWaterLayers(source,data,manifest=archive.parse(data)){
 const supported=source.water.regions.filter(r=>[1,3,4,5].includes(r.type)),omitted=source.water.regions.filter(r=>![1,3,4,5].includes(r.type));
 const entry=id=>{const e=manifest.entries.find(e=>e.selector===id);assert(e,'Missing resource '+id);return data.subarray(e.offset,e.offset+e.size);};
 const profiles=animationProfiles(entry('22:0')),layers=[1,3,4,5].filter(type=>supported.some(r=>r.type===type)).map(type=>({type,...encodeWater({...source.water,regions:supported.filter(r=>r.type===type)},source.terrain,entry('10:'+type),profiles,{type})})),water=layers[0];
 const layerHeader=Buffer.alloc(12);layerHeader.write('TNWL');layerHeader.writeUInt32LE(1,4);layerHeader.writeUInt32LE(layers.length,8);const layerBytes=Buffer.concat([layerHeader,...layers.flatMap(l=>{const b=Buffer.alloc(8);b.writeUInt32LE(l.type);b.writeUInt32LE(l.bytes.length,4);return [b,l.bytes];})]);

 return {supported,omitted,layers,water,layerBytes};
}
function prepareLevelLiquids({level='L:0',write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),source=decodeLevel(data,level),result=buildWaterLayers(source,data);
 if(write){const dir=path.join(__dirname,'world-assets'),file=path.join(dir,source.def.name+'-level.bin'),metadata=fs.readFileSync(file);assert(metadata.toString('ascii',0,4)==='TNLD'&&metadata.readUInt32LE(4)===2&&metadata.readUInt32LE(8)===source.def.index,'Mismatched level metadata');assert.equal(metadata.readUInt32LE(32)+metadata.readUInt32LE(36),source.water.regions.length,'Mismatched liquid coverage');metadata.writeUInt32LE(result.supported.length,32);metadata.writeUInt32LE(result.omitted.length,36);fs.writeFileSync(file,metadata);fs.writeFileSync(path.join(dir,source.def.name+'-water-layers.bin'),result.layerBytes);const reportFile=path.join(dir,source.def.name+'-level-manifest.json');if(fs.existsSync(reportFile)){const report=JSON.parse(fs.readFileSync(reportFile));report.water={supported:result.supported.length,omitted:result.omitted.map(r=>({type:r.type,offset:r.offset})),layers:result.layers.map(l=>({type:l.type,resource:'10:'+l.type,regions:l.focus.length,polygons:l.polygons.length})),polygons:result.layers.reduce((n,l)=>n+l.polygons.length,0)};report.limitations=report.limitations.map(l=>l.includes('types3/5 remain')?'Original materials1/3/4/5 are rendered; hazard contact behavior and semantic identification remain separately unverified.':l);fs.writeFileSync(reportFile,JSON.stringify(report,null,2)+'\n');}}
 if(!quiet)console.log(JSON.stringify({level,layers:result.layers.map(l=>({type:l.type,regions:l.focus.length,polygons:l.polygons.length})),omitted:result.omitted.length}));return result;
}
if(require.main===module)(process.argv.includes('--liquids')?prepareLevelLiquids:prepareLevel)({level:process.argv[2]||'L:0'});module.exports={prepareLevel,buildWaterLayers,prepareLevelLiquids};
