'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {inspect}=require('../scripts/inspect-scene-models.cjs'),{EXE_SHA}=require('../scripts/scene-sprites.cjs');
const {ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs'),{offset}=require('./prepare-world.cjs');
const {encodeScenery}=require('./world-scenery.cjs');
const MODEL_IDS=[...Array.from({length:13},(_,i)=>663+i),979];
function commandSequences(exe){
 const expected=[[[663,1]],[[663,1]],[[664,1]],[[664,1]],[[670,4],[671,1],[672,1],[673,1],[674,1],[675,6],[674,1],[673,1],[672,1],[671,1]],[[673,250]],[[669,1],[668,1],[667,1],[666,1],[665,1],[666,1],[667,1],[668,1]],[[669,1],[668,1],[667,1],[666,1],[665,1],[666,1],[667,1],[668,1]]];
 return expected.map((frames,index)=>{const selector=0x400e+index,p=offset(exe,0x6253b0+(14+index)*5),flags=exe[p],address=exe.readUInt32LE(p+1);
  assert.equal(flags,frames.length*2+1,'Unsupported command marker descriptor');const original=Array.from({length:flags>>1},(_,i)=>{const p=offset(exe,address+i*3);return [exe.readUInt16LE(p),exe[p+2]];});assert.deepEqual(original,frames,'Unsupported command marker animation');return {selector,flags,frames:original};
 });
}
// 4719b0 uses squared RGB distance, keeping the first tie. Its runtime
// exclusion mask is not modeled; all Training engine-palette entries participate.
function commandPaletteColor(palette,rgb){assert(palette.length===768&&rgb.length===3);let best=Infinity,index=0;for(let i=0;i<256;i++){const distance=rgb.reduce((n,value,k)=>n+(value-palette[i*3+k])**2,0);if(distance<best){best=distance;index=i;}}return index;}
function encodeCommandMeshes(models,angles){
 assert.equal(angles.length,1024);assert.deepEqual(models.map(m=>m.index),[...Array.from({length:13},(_,i)=>104+i),420]);
 const integers=values=>{const b=Buffer.alloc(values.length*4);values.forEach((n,i)=>b.writeInt32LE(n,i*4));return b;},head=Buffer.alloc(20);head.write('TNPM');[1,models.length,0,512].forEach((v,i)=>head.writeUInt32LE(v,4+i*4));const chunks=[head,angles];
 models.forEach((m,index)=>{chunks.push(integers([MODEL_IDS[index],m.vertices.length,m.faces.length,0]));m.vertices.forEach(v=>chunks.push(integers(v)));for(const face of m.faces){assert.equal(face.flags,0,'Unexpected textured command marker');chunks.push(integers([face.flags,face.color,-1,face.indices.length]));for(let i=0;i<4;i++)chunks.push(integers(i<face.indices.length?[face.indices[i],...face.uv[i]]:[0,0,0]));}});
 return Buffer.concat(chunks);
}
function prepareCommandMarkers({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));assert.equal(g.sha(data),ARCHIVE_SHA);assert.equal(g.sha(exe),EXE_SHA);
 const manifest=archive.parse(data),resource=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e,'Missing command marker resource');return data.subarray(e.offset,e.offset+e.size);};
 // 43f020 creates forty 979 nodes; 47aba0/41e360 use the 400e..4015 table.
 assert.equal(exe.readUInt32LE(offset(exe,0x43f037)+1),979);
 const bank=inspect(data).banks.find(b=>b.selector==='12:0'),models=MODEL_IDS.map(id=>bank.models[id-559]),angles=resource('1:0'),meshes=encodeCommandMeshes(models,angles.subarray(0x5000,0x5400)),sequences=commandSequences(exe),sine=angles.subarray(0,16384),shade=resource('16:0'),blend=resource('17:2'),weapons=resource('7:0');
 assert.equal(sine.length,16384);assert.equal(shade.length,8192);assert.equal(blend.length,65536);assert.equal(weapons.length,1920);
 const palette=g.enginePalette(data,manifest).rgb,flashRGB=[[32,255,32],[128,255,128],[192,255,192],...Array.from({length:6},()=>[255,255,255]),[192,255,192],[128,255,128],[32,255,32]],colors=Buffer.from([[32,255,32],[255,0,0],...flashRGB].map(rgb=>commandPaletteColor(palette,rgb)));
 const integers=values=>{const b=Buffer.alloc(values.length*4);values.forEach((n,i)=>b.writeInt32LE(n,i*4));return b;},head=Buffer.alloc(32);head.write('TNCM');[1,meshes.length,8,4096,8192,65536,14].forEach((n,i)=>head.writeUInt32LE(n,4+i*4));
 const sequencesBytes=Buffer.concat(sequences.flatMap(s=>[integers([s.selector,s.flags,s.frames.length]),...s.frames.map(integers)]));
 //41a690/41a730 reserve group6 for ungrouped tanks. Its original rank icons
 //are gray; colored G0..G5 banks belong to assigned control groups.
 const selectionRows=resource('19:0').toString('ascii').split('*',1)[0].split(/\r?\n/).filter(s=>s.trim()).filter(line=>/^SELECT_G6_R[0-5],/.test(line)),atlas=resource('11:16');
 const selectionSprites=selectionRows.map((line,i)=>{assert.deepEqual(line.split(',').map(s=>s.trim()),[`SELECT_G6_R${i}`,'O','192',String(42+i*32),'32','32']);const pixels=Buffer.alloc(1024);for(let y=0;y<32;y++)atlas.copy(pixels,y*32,(42+i*32+y)*256+192,(42+i*32+y)*256+224);return {width:32,height:32,pixels};});assert.equal(selectionSprites.length,6);
 const selection=encodeScenery(selectionSprites,[]),bytes=Buffer.concat([head,meshes,sequencesBytes,colors,sine,shade,blend,weapons,integers([selection.length]),selection]),report={models:MODEL_IDS,meshBytes:meshes.length,bytes:bytes.length,sequences:sequences.map(s=>({selector:s.selector,frames:s.frames.length})),colors:[...colors],selectionStyles:6,resources:['12:0','1:0','16:0','17:2','7:0','19:0','11:16'],sha256:g.sha(bytes)};
 if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'training1-command-markers.bin'),bytes);}
 if(!quiet)console.log(JSON.stringify(report));return {bytes,meshes,models,sequences,colors,sine,shade,blend,weapons,palette,selection,selectionSprites,report};
}
if(require.main===module)prepareCommandMarkers();
module.exports={MODEL_IDS,commandSequences,commandPaletteColor,encodeCommandMeshes,prepareCommandMarkers};
