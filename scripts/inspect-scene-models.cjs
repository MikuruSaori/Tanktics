'use strict';
// Read-only, build-specific model inventory; generated geometry stays local.
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {ARCHIVE_SHA,parseTerrain}=require('./inspect-world-terrain.cjs');
const {parseWater}=require('../native-prototype/world-water.cjs');
function parseBank(b){
 const range=(p,n)=>assert(Number.isInteger(p)&&p>=0&&n>=0&&p<=b.length-n,'Model range outside bank');
 range(0,8);assert.equal(b.toString('ascii',0,4),'3DE0','Unsupported model bank');
 const count=b.readUInt32LE(4);range(8,count*4);
 const models=Array.from({length:count},(_,index)=>{
  const offset=b.readUInt32LE(8+index*4);range(offset,14);
  const faceCount=b.readUInt16LE(offset+2),vertexCount=b.readUInt16LE(offset+4),verticesOffset=b.readUInt32LE(offset+6),facesOffset=b.readUInt32LE(offset+10);
  range(verticesOffset,vertexCount*6);range(facesOffset,faceCount*4);
  const vertices=Array.from({length:vertexCount},(_,i)=>Array.from({length:3},(_,j)=>b.readInt16LE(verticesOffset+i*6+j*2)));
  const faces=Array.from({length:faceCount},(_,i)=>{const p=b.readUInt32LE(facesOffset+i*4);range(p,7);return {offset:p,texturePage:b.readUInt16LE(p+5)};});
  return {index,offset,faceCount,vertexCount,verticesOffset,facesOffset,vertices,faces};
 });
 return {count,models};
}
function inspect(data){
 assert.equal(g.sha(data),ARCHIVE_SHA,'Unsupported archive');const entries=archive.parse(data).entries;
 const banks=entries.filter(e=>e.selector.startsWith('12:')).map(e=>({selector:e.selector,sha256:e.sha256,...parseBank(data.subarray(e.offset,e.offset+e.size))}));
 assert.equal(banks.length,5,'Expected five model banks');
 const levels=entries.filter(e=>e.kind==='level').map(e=>{
  const b=data.subarray(e.offset,e.offset+e.size),water=parseWater(b,parseTerrain(b)),p=water.end;
  assert(p+44<=b.length,'Truncated object headers');
  // 0x4366c0 and 0x437500 read 24 and 20 bytes. 0x42f5b0 reads
  // the first group using high word at header+8, then the low-word group.
  const count=b.readUInt16LE(p+10),end=p+44+count*36;
  assert(end<=b.length,'Truncated first object group');
  const objects=Array.from({length:count},(_,i)=>{const q=p+44+i*36;return {offset:q,flags:b.readUInt32LE(q),state:b[q+4],position:Array.from({length:3},(_,j)=>b.readInt32LE(q+8+j*4)),orientationBytes:b.subarray(q+20,q+30).toString('hex'),kind:b[q+32],subtype:b[q+33]};});
  return {selector:e.selector,headersOffset:p,firstGroupEnd:end,firstGroupCount:count,secondGroupCount:b.readUInt16LE(p+8),objects};
 });
 return {archiveSha256:ARCHIVE_SHA,banks,levels,limitations:['First object group only; its constructors include dynamic entities. This is not a static scenery classification.','Position integers and orientation bytes retain serialized representation; units and model selection remain unresolved.','Face bodies, UVs, animation, shading and scene ordering are not decoded. Texture pages are unrelocated bank-local values.']};
}
function main(){const root=path.dirname(__dirname),r=inspect(fs.readFileSync(path.join(root,'game/data/tankdata.bin'))),out=path.join(root,'native-prototype/world-research/scene-model-inventory.json');fs.writeFileSync(out,JSON.stringify(r,null,2)+'\n');console.log(JSON.stringify({banks:r.banks.map(b=>({selector:b.selector,models:b.count,vertices:b.models.reduce((n,m)=>n+m.vertexCount,0),faces:b.models.reduce((n,m)=>n+m.faceCount,0)})),levels:r.levels.length,training:r.levels.find(l=>l.selector==='L:24'),report:'native-prototype/world-research/scene-model-inventory.json'}));}
if(require.main===module)main();
module.exports={parseBank,inspect};
