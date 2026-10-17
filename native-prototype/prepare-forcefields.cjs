'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),{sha}=require('../decode_graphics.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs'),{EXE_SHA}=require('../scripts/scene-sprites.cjs');
const {offset}=require('./prepare-world.cjs'),{encodeForcefieldMesh,forcefieldScales,forcefieldChromeNormals}=require('./world-forcefields.cjs');
function prepareForcefields({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));assert.equal(sha(exe),EXE_SHA);
 const branch=exe.readUInt32LE(offset(exe,0x480398+27*4));assert.equal(branch,0x480331);const modelId=exe.readUInt32LE(offset(exe,branch)+1);assert.equal(modelId,680);
 const location=modelLocation(modelId);assert.deepEqual(location,{selector:'12:0',index:121});
 const model=inspect(data).banks.find(b=>b.selector===location.selector).models[location.index],entries=archive.parse(data).entries;
 const resource=selector=>{const e=entries.find(e=>e.selector===selector);assert(e,'Missing '+selector);return data.subarray(e.offset,e.offset+e.size);};
 // 4335b0 common texture relocation starts at11:0, unlike Stoneage11:21.
 const texture=resource('11:0'),angles=resource('1:0').subarray(0x5000,0x5400),scales=forcefieldScales(exe,offset),bytes=encodeForcefieldMesh(model,texture,angles);
 // 471140 -> 434010 reads group16; 471c50 ->4341a0 reads group17.
 // Blend slots1..4 receive members0..3, so render slot3 selects17:2.
 const shade=resource('16:0'),blend=resource('17:2');assert.equal(shade.length,8192);assert.equal(blend.length,65536);
 // 46e19d/46e2d7 sets chrome ID52eedc to common texture base+2.
 const chromeTexture=resource('11:2');assert.equal(chromeTexture.length,65536);
 const chromeNormals=forcefieldChromeNormals(model),normalBytes=Buffer.alloc(chromeNormals.length*6);chromeNormals.forEach((normal,i)=>normal.forEach((n,j)=>normalBytes.writeInt16LE(n,i*6+j*2)));const chrome=Buffer.concat([chromeTexture,normalBytes]);
 const shadingBytes=Buffer.concat([shade,blend]),identityCounts=Array.from({length:32},(_,row)=>Array.from({length:256},(_,i)=>shade[row*256+i]===i).filter(Boolean).length),unshadedRow=identityCounts.indexOf(Math.max(...identityCounts));assert.equal(unshadedRow,24);
 const report={modelId,location,texture:'11:0',vertices:model.vertices.length,faces:model.faces.length,bytes:bytes.length,scales,bounds:[0,1,2].map(axis=>[Math.min(...model.vertices.map(v=>v[axis]))/256,Math.max(...model.vertices.map(v=>v[axis]))/256]),shading:{shade:'16:0',shadeBytes:shade.length,blend:'17:2',blendBytes:blend.length,bytes:shadingBytes.length,lookup:'blend[(shade[row*256+texel]<<8)|background]',unshadedRow,identityCounts},limits:['Shells are created by Training protect/release actions51/52, rather than serialized independent objects.','Original texture animation, lighting and collision behavior require runtime integration.','The closest-identity shade row24 is available for the existing unshaded viewer; this does not reproduce original dynamic lighting.']};
 report.chrome={texture:'11:2',bytes:chrome.length,textureSha256:sha(chromeTexture),normalBytes:normalBytes.length,normalFormat:'61 smoothed source vertex normals in vertex order; signed16 xyz, six bytes per vertex',limits:'Original469000 smoothing with float32 division and quantized square-root adapter; exact x87 normalization rounding remains unverified.'};
 if(write){fs.writeFileSync(path.join(__dirname,'world-assets/training1-forcefield-mesh.bin'),bytes);fs.writeFileSync(path.join(__dirname,'world-assets/training1-forcefield-shading.bin'),shadingBytes);fs.writeFileSync(path.join(__dirname,'world-assets/training1-forcefield-chrome.bin'),chrome);fs.writeFileSync(path.join(__dirname,'world-assets/forcefield-manifest.json'),JSON.stringify(report,null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify(report));return {bytes,model,texture,angles,scales,shade,blend,shadingBytes,chrome,chromeTexture,chromeNormals,normalBytes,unshadedRow,report};
}
if(require.main===module)prepareForcefields();module.exports={prepareForcefields};
