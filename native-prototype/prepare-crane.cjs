'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {inspect}=require('../scripts/inspect-scene-models.cjs'),{EXE_SHA}=require('../scripts/scene-sprites.cjs'),{sha}=require('../decode_graphics.cjs');
const {offset}=require('./prepare-world.cjs'),{meshImage,project}=require('./world-idle.cjs'),{encodeScenery}=require('./world-scenery.cjs');
function prepareCrane({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 assert.equal(sha(exe),EXE_SHA); // 0x488250 -> 0x4801a0(3,era,0) -> 0x4804c0.
 const branch=exe.readUInt32LE(offset(exe,0x4804f0));assert.equal(branch,0x4804d0);const modelId=exe.readUInt32LE(offset(exe,branch)+1);assert.equal(modelId,71);
 const model=inspect(data).banks.find(b=>b.selector==='12:1').models[modelId],entries=archive.parse(data).entries,textures={};
 for(const f of model.faces)if(f.flags&2){const e=entries.find(e=>e.selector==='11:'+(21+f.texturePage));assert(e);textures[f.texturePage]=data.subarray(e.offset,e.offset+e.size);}
 // 0x48b200 installs claw with relative yaw 0x400. No authored replacement art.
 const image=meshImage(model,textures,[0,0,0],1024,63),origin=project([0,0,0],63),scene=encodeScenery([image],[]),header=Buffer.alloc(32);header.write('TNCR');
 [1,scene.length,image.x-origin.x,image.y-origin.y,Math.min(...model.vertices.map(v=>v[1]))*256,Math.max(...model.vertices.map(v=>v[1]))*256,modelId].forEach((n,i)=>header.writeInt32LE(n,4+i*4));
 const bytes=Buffer.concat([header,scene]);if(write)fs.writeFileSync(path.join(__dirname,'world-assets/training1-crane.bin'),bytes);if(!quiet)console.log(JSON.stringify({clawModel:modelId,width:image.width,height:image.height,bytes:bytes.length}));return {bytes,image,model};
}
if(require.main===module)prepareCrane();module.exports={prepareCrane};
