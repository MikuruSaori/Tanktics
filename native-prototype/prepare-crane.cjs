'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs'),{EXE_SHA}=require('../scripts/scene-sprites.cjs'),{sha}=require('../decode_graphics.cjs');
const {offset}=require('./prepare-world.cjs'),{meshImage,project}=require('./world-idle.cjs'),{encodeScenery}=require('./world-scenery.cjs');
const {instanceColors}=require('../scripts/tank-components.cjs');
function prepareCrane({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 assert.equal(sha(exe),EXE_SHA); // 0x488250 -> 0x4801a0(3,era,0) -> 0x4804c0.
 const branch=exe.readUInt32LE(offset(exe,0x4804f0));assert.equal(branch,0x4804d0);const modelId=exe.readUInt32LE(offset(exe,branch)+1);assert.equal(modelId,71);
 const birdDescriptor=exe[offset(exe,0x625230)],birdFrames=Array.from({length:13},(_,i)=>{const p=offset(exe,0x6246d0+i*3);return {model:exe.readUInt16LE(p),dwell:exe[p+2]};});
 assert.equal(birdDescriptor,27);assert.deepEqual(birdFrames,Array.from({length:13},(_,i)=>({model:72+i,dwell:1})));
 const magnetDescriptor=Array.from(exe.subarray(offset(exe,0x68400c),offset(exe,0x68400c)+3)),magnetMatrices=Array.from({length:7},(_,i)=>Array.from({length:12},(_,j)=>exe.readInt32LE(offset(exe,0x684040+i*48)+j*4)));
 assert.deepEqual(magnetDescriptor,[0,7,129]);assert(magnetMatrices.every(m=>m.every((n,j)=>[0,5,10].includes(j)||n===0)));
 const animation={birdDescriptor,birdFrames,magnetDescriptor,magnetMatrices};
 const bank=inspect(data).banks.find(b=>b.selector==='12:1'),model=bank.models[modelId],entries=archive.parse(data).entries,textures={};
 for(const f of model.faces)if(f.flags&2){const e=entries.find(e=>e.selector==='11:'+(21+f.texturePage));assert(e);textures[f.texturePage]=data.subarray(e.offset,e.offset+e.size);}
 // 0x48b200 installs claw with relative yaw 0x400. No authored replacement art.
 const image=meshImage(model,textures,[0,0,0],1024,63),origin=project([0,0,0],63),scene=encodeScenery([image],[]),header=Buffer.alloc(32);header.write('TNCR');
 [1,scene.length,image.x-origin.x,image.y-origin.y,Math.min(...model.vertices.map(v=>v[1]))*256,Math.max(...model.vertices.map(v=>v[1]))*256,modelId].forEach((n,i)=>header.writeInt32LE(n,4+i*4));
 // The flying bird is thirteen discrete mesh poses, not a skeleton or bitmap.
 // Keep TNCR v1 byte-identical for legacy fixtures; the companion uses the
 // established TNPM mesh layout so runtime yaw/banking needs no sprite atlas.
 // 488b40 -> 4a0450 -> 46ac60 installs the player's color. 4a03b0
 // requests RGB(255,32,32) for player color0; Training palette red is66.
 // Only the leading flat102 marker faces are replaced, as for the radar.
 const playerColor=66,birdModels=[model,...bank.models.slice(72,85).map(m=>instanceColors(m,playerColor))],pages=[0];
 assert.equal(birdModels.length,14);assert(birdModels.slice(1).every(m=>m.faces.some(f=>f.flags&2)&&m.faces.filter(f=>f.flags&2).every(f=>f.texturePage===0)));
 const integers=values=>{const b=Buffer.alloc(values.length*4);values.forEach((n,i)=>{assert(Number.isInteger(n));b.writeInt32LE(n,i*4);});return b;};
 const meshHeader=Buffer.alloc(20);meshHeader.write('TNPM');[1,birdModels.length,pages.length,512].forEach((n,i)=>meshHeader.writeUInt32LE(n,4+i*4));const chunks=[meshHeader];
 const angles=entries.find(e=>e.selector==='1:0');assert(angles&&angles.size>=0x5400);chunks.push(data.subarray(angles.offset+0x5000,angles.offset+0x5400));
 for(const page of pages){const e=entries.find(e=>e.selector==='11:'+(21+page));assert(e&&e.size===65536);chunks.push(data.subarray(e.offset,e.offset+e.size));}
 for(const m of birdModels){chunks.push(integers([m.index,m.vertices.length,m.faces.length,0]));for(const v of m.vertices)chunks.push(integers(v));for(const f of m.faces){chunks.push(integers([f.flags,f.color,f.flags&2?pages.indexOf(f.texturePage):-1,f.indices.length]));for(let i=0;i<4;i++)chunks.push(integers(i<f.indices.length?[f.indices[i],...f.uv[i]]:[0,0,0]));}}
 const massEntry=entries.find(e=>e.selector==='4:0');assert(massEntry&&massEntry.size===982*4);
 const mass=data.readInt32LE(massEntry.offset+modelId*4);assert.equal(mass,65536);
 // 48c840 zeroes template mass;48b200 adds magnet mass and copies its bounds.
 // Companion metadata preserves TNCR v1 for accepted executables.
 const rigBytes=Buffer.alloc(40);rigBytes.write('TNCC');rigBytes.writeInt32LE(1,4);rigBytes.writeInt32LE(mass,8);
 const bounds=[0,1,2].flatMap(axis=>[Math.min(...model.vertices.map(v=>v[axis]))*256,Math.max(...model.vertices.map(v=>v[axis]))*256]);bounds.forEach((n,i)=>rigBytes.writeInt32LE(n,12+i*4));
 const birdBytes=Buffer.concat(chunks),bytes=Buffer.concat([header,scene]);if(write){fs.writeFileSync(path.join(__dirname,'world-assets/training1-carrier-contact.bin'),rigBytes);fs.writeFileSync(path.join(__dirname,'world-assets/training1-crane.bin'),bytes);fs.writeFileSync(path.join(__dirname,'world-assets/training1-bird-meshes.bin'),birdBytes);}if(!quiet)console.log(JSON.stringify({clawModel:modelId,width:image.width,height:image.height,bytes:bytes.length,birdModels:birdModels.map(m=>m.index),birdMeshBytes:birdBytes.length,playerColor}));return {bytes,image,model,birdBytes,birdModels,pages,animation,playerColor};
}
// 4b8000 loads the original trigonometric/angle resource. Prepare independently
// so input work need not rerasterize accepted crane/bird artwork.
function prepareCarrierInput({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));assert.equal(sha(data),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');const entry=archive.parse(data).entries.find(e=>e.selector==='1:0');
 assert(entry&&entry.size>=0x5400);const payload=data.subarray(entry.offset,entry.offset+0x5400),header=Buffer.alloc(16);header.write('TNCI');header.writeUInt32LE(1,4);header.writeUInt32LE(payload.length,8);
 const bytes=Buffer.concat([header,payload]);if(write)fs.writeFileSync(path.join(__dirname,'world-assets/shared-carrier-input.bin'),bytes);if(!quiet)console.log(JSON.stringify({carrierInputBytes:bytes.length,resource:'1:0'}));return bytes;
}
function prepareCarrierSpawn({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));assert.equal(sha(data),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');const source=require('./original-level.cjs').decodeLevel(data,'L:24');const rigs=source.entities.filter(e=>e.role===4&&e.owner===0);assert.equal(rigs.length,1);const rig=rigs[0];const bytes=Buffer.alloc(24);bytes.write('TNCS');bytes.writeUInt32LE(1,4);[rig.owner,...rig.position].forEach((n,i)=>bytes.writeInt32LE(n,8+i*4));if(write)fs.writeFileSync(path.join(__dirname,'world-assets/training1-carrier-spawn.bin'),bytes);if(!quiet)console.log(JSON.stringify({level:'L:24',reader:'0x436c10',owner:rig.owner,sourcePosition:rig.position,bytes:bytes.length}));return bytes;
}
//4740a0 binds shared texture14 after relocated era pages;474740 selects bird style2.
function prepareCarrierShadow({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));assert.equal(sha(data),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');assert.equal(sha(exe),EXE_SHA);const entries=archive.parse(data).entries,resource=id=>{const e=entries.find(e=>e.selector===id);assert(e&&e.size===65536,'Invalid original shadow resource');return data.subarray(e.offset,e.offset+e.size);};const header=Buffer.alloc(24);header.write('TNSH');[1,73,2,65536,65536].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));const bytes=Buffer.concat([header,resource('11:14'),resource('17:3')]);if(write)for(const folder of ['world-assets','bin/world-assets']){const dir=path.join(__dirname,folder);fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'shared-carrier-shadow.bin'),bytes);}if(!quiet)console.log(JSON.stringify({carrierShadowBytes:bytes.length,texture:'11:14',blend:'17:3',style:2,sha256:sha(bytes)}));return bytes;
}
//488250/4804c0: era1 magnet200,era2 magnet348;488b40/480650: bodies201/349.
//Original model programs1000/2000 retain13/8 poses and flags27/17.
//Keep all accepted Stoneage companion bytes and defaults unchanged.
function prepareEraCrane({era=1,write=true,quiet=false}={}){
 assert(era===1||era===2||era===3,'Unreviewed crane era');const magnetId=era===3?486:era===1?200:348,bodyId=era===3?487:era===1?201:349,selector=era===3?null:era===1?0x1000:0x2000,frames=era===3?1:era===1?13:8,prefix=era===3?'shared-future':era===1?'shared-medieval':'shared-industrial';
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 assert.equal(sha(data),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');assert.equal(sha(exe),EXE_SHA);
 const inventory=inspect(data),entries=archive.parse(data).entries,resource=selector=>{const entry=entries.find(e=>e.selector===selector);assert(entry,'Missing original carrier resource');return data.subarray(entry.offset,entry.offset+entry.size);};
 const programs=require('./prepare-destruction-effects.cjs').prepareNativeModelClocks({write:false,quiet:true}).programs,program=selector===null?null:programs.find(p=>p.selector===selector);
 //488b40 era3 uses static487 and existing chrome programme5, not model3000.
 if(era===3)assert(!programs.some(p=>p.frames.some(([model])=>model===487)));else{assert(program);assert.equal(program.flags,era===1?27:17);assert.deepEqual(program.frames,Array.from({length:frames},(_,i)=>[bodyId+i,1]));}
 const part=modelId=>{const loc=modelLocation(modelId),model=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];assert(model&&model.vertices.length&&model.faces.length);return {modelId,model,textureBase:[0,21,27,34,41][Number(loc.selector.slice(3))]};};
 const magnet=part(magnetId),textures={};magnet.model=instanceColors(magnet.model,102);for(const face of magnet.model.faces)if(face.flags&2)textures[face.texturePage]=resource('11:'+(magnet.textureBase+face.texturePage));
 const image=meshImage(magnet.model,textures,[0,0,0],1024,63),origin=project([0,0,0],63),scene=encodeScenery([image],[]),header=Buffer.alloc(32);header.write('TNCR');
 const bounds=[0,1,2].flatMap(axis=>[Math.min(...magnet.model.vertices.map(v=>v[axis]))*256,Math.max(...magnet.model.vertices.map(v=>v[axis]))*256]);
 [1,scene.length,image.x-origin.x,image.y-origin.y,bounds[2],bounds[3],magnetId].forEach((value,i)=>header.writeInt32LE(value,4+i*4));
 const mass=resource('4:0').readInt32LE(magnetId*4),rigBytes=Buffer.alloc(40);rigBytes.write('TNCC');rigBytes.writeInt32LE(1,4);rigBytes.writeInt32LE(mass,8);bounds.forEach((value,i)=>rigBytes.writeInt32LE(value,12+i*4));
 const bodyFrames=program?program.frames:[[bodyId,1]],parts=[magnet,...bodyFrames.map(([modelId])=>{const entry=part(modelId);return {...entry,model:instanceColors(entry.model,66)};})],birdBytes=require('./prepare-part-meshes.cjs').encodePartMeshes(data,parts).bytes,bytes=Buffer.concat([header,scene]);
 if(write)for(const [suffix,value] of [['-crane.bin',bytes],['-carrier-contact.bin',rigBytes],['-bird-meshes.bin',birdBytes]])fs.writeFileSync(path.join(__dirname,'world-assets/'+prefix+suffix),value);
 if(!quiet)console.log(JSON.stringify({era,magnet:magnetId,body:bodyId,selector,frames:bodyFrames.length,mass,bounds,bytes:bytes.length,birdBytes:birdBytes.length}));return {bytes,rigBytes,birdBytes,program,parts,mass,bounds,image};
}
function prepareMedievalCrane(options={}){return prepareEraCrane({...options,era:1});}
function prepareIndustrialCrane(options={}){return prepareEraCrane({...options,era:2});}
function prepareFutureCrane(options={}){return prepareEraCrane({...options,era:3});}
if(require.main===module){if(process.argv.includes('--future'))prepareFutureCrane();else if(process.argv.includes('--industrial'))prepareIndustrialCrane();else if(process.argv.includes('--medieval'))prepareMedievalCrane();else if(process.argv.includes('--shadow'))prepareCarrierShadow();else{prepareCrane();prepareCarrierInput();prepareCarrierSpawn();prepareCarrierShadow();}}module.exports={prepareFutureCrane,prepareIndustrialCrane,prepareMedievalCrane,prepareCrane,prepareCarrierInput,prepareCarrierSpawn,prepareCarrierShadow};
