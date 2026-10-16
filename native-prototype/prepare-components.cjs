'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {trainingComponents,integerGroundHeight,instanceColors}=require('../scripts/tank-components.cjs'),{prepare,offset}=require('./prepare-world.cjs'),{prepareIdle}=require('./prepare-idle.cjs'),{meshImage}=require('./world-idle.cjs'),{encodeScenery}=require('./world-scenery.cjs');
function prepareComponents({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),manifest=archive.parse(data),world=prepare({write:false,quiet:true}),idle=prepareIdle({write:false,quiet:true}),parts=trainingComponents(data,exe),sprites=idle.sprites.slice();
 const lookup=Array.from({length:8},(_,i)=>exe.readInt8(offset(exe,0x68c018+i*512)));assert.deepEqual(lookup,[0,0,31,31,31,-31,-31,-31]);
 const dimension=world.t.outer,ground=Int32Array.from(world.t.heights,(base,q)=>integerGroundHeight(base,world.codes[q],lookup));
 for(const part of parts){
  const textures={};for(const face of part.model.faces)if(face.flags&2){const e=manifest.entries.find(e=>e.selector==='11:'+(21+face.texturePage));assert(e,'Missing tank texture');textures[face.texturePage]=data.subarray(e.offset,e.offset+e.size);}
  const model=part.kind===3?instanceColors(part.model,0):part.model;
  part.frames=Array.from({length:16},(_,turn)=>{const im=meshImage(model,textures,part.gridPosition,part.yaw+turn*256,dimension),sprite=sprites.length;sprites.push(im);return {sprite,x:im.x,y:im.y};});
  assert.equal(part.position[1]+part.collision[2],ground[part.gridPosition[0]*dimension+part.gridPosition[2]],'Saved tank piece does not match recovered ground/bounds');
 }
 const scene=encodeScenery(sprites,idle.front),header=Buffer.alloc(32);header.write('TNPC');[1,scene.length,parts.length,idle.front.length,16,dimension,ground.length].forEach((n,i)=>header.writeUInt32LE(n,4+i*4));
 const depths=Buffer.alloc(idle.front.length*8);idle.front.forEach((o,i)=>depths.writeDoubleLE(o.depth,i*8));const heights=Buffer.alloc(ground.length*4);ground.forEach((v,i)=>heights.writeInt32LE(v,i*4));
 const records=parts.map(p=>{const b=Buffer.alloc(40+16*12);[...p.position,p.yaw,p.kind,p.subtype,p.modelId,p.bounds[2],p.bounds[3],p.collision[2]].forEach((v,i)=>b.writeInt32LE(v,i*4));p.frames.forEach((f,i)=>[f.sprite,f.x,f.y].forEach((v,j)=>b.writeInt32LE(v,40+i*12+j*4)));return b;});
 const bytes=Buffer.concat([header,depths,heights,...records,scene]),report={level:'L:24',pieces:parts.map(({model,...p})=>p),groundLookup:lookup,turns:16,staticObjects:idle.front.length,limits:['Temporary inspection controls move pieces in integer grid steps, rotate in16 sampled poses and stack by recovered type/order/bounds rules. These controls are not original crane input.','Original carrier rendering/control, falling/contact physics, contact detection, sounds, tank statistics, powered radar/engine/weapon behavior and autonomous driving are not implemented.','Mesh rasterization/shading and center-depth ordering retain the idle viewer approximations.']};
 if(write){const out=path.join(__dirname,'world-assets');fs.writeFileSync(path.join(out,'training1-components.bin'),bytes);fs.writeFileSync(path.join(out,'components-manifest.json'),JSON.stringify(report,null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify({pieces:parts.length,models:parts.map(p=>p.modelId),sprites:sprites.length,bytes:bytes.length}));return {bytes,parts,sprites,staticInstances:idle.front,ground,dimension,report};
}
if(require.main===module)prepareComponents();module.exports={prepareComponents};
