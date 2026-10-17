'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),{sha}=require('../decode_graphics.cjs');
const {EXE_SHA}=require('../scripts/scene-sprites.cjs'),{ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs');
const {offset}=require('./prepare-world.cjs'),{encodeScenery}=require('./world-scenery.cjs');
// 470000 -> 4346f0(type0) loads19:0; 466010 installs the atlas descriptors.
// The source names say SKULL; these six 11:16 rectangles visibly depict arrows.
function highlightDescriptors(text){
 assert.equal(typeof text,'string','Invalid highlight descriptor text');
 const lines=text.split('*',1)[0].split(/\r?\n/).filter(line=>line.trim());
 assert(lines.length>=6,'Missing highlight descriptors');
 return lines.slice(0,6).map((line,i)=>{
  const fields=line.split(',').map(s=>s.trim());
  assert.deepEqual(fields,[`SKULL_${i}`,'O','224',String(42+32*i),'32','32'],'Unsupported highlight descriptor');
  return {name:fields[0],mode:fields[1],u:224,v:42+32*i,width:32,height:32};
 });
}
function extractHighlights(texture,descriptors){
 assert(Buffer.isBuffer(texture)&&texture.length===65536,'Invalid highlight texture');
 assert(Array.isArray(descriptors)&&descriptors.length===6,'Invalid highlight descriptor count');
 return descriptors.map((s,i)=>{
  assert(s.u===224&&s.v===42+32*i&&s.width===32&&s.height===32,'Unsupported highlight rectangle');
  const pixels=Buffer.alloc(1024);for(let y=0;y<32;y++)texture.copy(pixels,y*32,(s.v+y)*256+s.u,(s.v+y)*256+s.u+32);
  return {...s,pixels};
 });
}
function validateHighlightSources(data,exe){
 assert.equal(sha(data),ARCHIVE_SHA,'Unsupported highlight archive');assert.equal(sha(exe),EXE_SHA,'Unsupported highlight executable');
 // 441200 initializes animation7: looping six values0..5, each dwell1.
 const sequence='51e8aafeffff88442400b1018b44240025ff0000008d04c08a144540c666008d044540c666000ad1c64001068810884802c6400300884804884805884806c6400702884808c640090388480ac6400b0488480cc6400d0559c3';
 assert.equal(exe.subarray(offset(exe,0x441200),offset(exe,0x441259)).toString('hex'),sequence,'Unsupported highlight animation');
}
function prepareHighlights({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 validateHighlightSources(data,exe);const entries=archive.parse(data).entries;
 const resource=selector=>{const entry=entries.find(e=>e.selector===selector);assert(entry,'Missing highlight resource');return data.subarray(entry.offset,entry.offset+entry.size);};
 const descriptors=highlightDescriptors(resource('19:0').toString('ascii')),texture=resource('11:16'),sprites=extractHighlights(texture,descriptors),bytes=encodeScenery(sprites,[]);
 // TNSCv1 keeps source index0 transparent, matching sprite renderer461289.
 const report={sprites:6,width:32,height:32,bytes:bytes.length,descriptors:'19:0',texture:'11:16',animation:7,frames:[0,1,2,3,4,5],dwell:1,loop:true,sha256:sha(bytes)};
 if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'training1-highlights.bin'),bytes);}
 if(!quiet)console.log(JSON.stringify(report));return {sprites,descriptors,texture,bytes,report};
}
if(require.main===module)prepareHighlights();
module.exports={highlightDescriptors,extractHighlights,validateHighlightSources,prepareHighlights};
