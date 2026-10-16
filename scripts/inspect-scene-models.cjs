'use strict';
// Read-only, build-specific model inventory; generated geometry stays local.
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {ARCHIVE_SHA,parseTerrain}=require('./inspect-world-terrain.cjs');
const {parseWater}=require('../native-prototype/world-water.cjs');
// Ordered version-14 reads from 0x42f5b0, corroborated by each 0x436xxx reader.
const GROUPS=[['436ab0',10,2,36],['436b60',8,2,32],['436c10',0,1,32],['436cc0',2,1,92],['436e00',12,2,36],['436eb0',14,2,36],['436f60',3,1,84],['437020',4,1,32],['437180',24,1,32],['437230',26,2,32],['4372e0',28,1,36],['437390',30,2,32],['4370d0',36,1,32],['436d80',38,1,296],['436dc0',37,1,552],['437440',40,2,12],['437480',39,1,32],['4374c0',25,1,32],['437590',32,1,4]];
function parseObjects(b,start){
 assert(Number.isInteger(start)&&start>=0&&start+44<=b.length,'Truncated object headers');
 assert.equal(b[start+5],14,'Unsupported first object header version');assert.equal(b[start+34],14,'Unsupported second object header version');
 let p=start+44;const groups=GROUPS.map(([reader,field,width,stride])=>{
  const count=width===1?b[start+field]:b.readUInt16LE(start+field),offset=p;
  assert(reader!=='436eb0'||!count||b.readUInt16LE(start+12),'Orphan component group');
  assert(count*stride<=b.length-p,'Truncated object group '+reader);p+=count*stride;
  return {reader:'0x'+reader,count,offset,end:p,stride,records:Array.from({length:count},(_,i)=>({offset:offset+i*stride,bytes:b.subarray(offset+i*stride,offset+(i+1)*stride).toString('hex')}))};
 });return {start,end:p,groups};
}
function sceneryModel(type){
 assert(Number.isInteger(type),'Invalid scenery type');
 // 0x479e50 case 13 -> 0x47a0b0, including the deliberate gap at type 49.
 for(const [lo,hi,base] of [[0,15,577],[16,20,85],[21,28,224],[29,36,357],[37,48,488],[50,77,697],[78,87,90],[88,95,232],[96,109,365],[110,122,500]])if(type>=lo&&type<=hi)return base+type-lo;
 throw Error('Unsupported scenery type');
}
function modelLocation(id){
 assert(Number.isInteger(id),'Invalid model ID');
 for(const [base,count,member] of [[0,134,1],[134,149,2],[283,139,3],[422,137,4],[559,421,0]])if(id>=base&&id<base+count)return {selector:'12:'+member,index:id-base};
 throw Error('Unsupported model ID');
}
function parseBank(b){
 const range=(p,n)=>assert(Number.isInteger(p)&&p>=0&&n>=0&&p<=b.length-n,'Model range outside bank');
 range(0,8);assert.equal(b.toString('ascii',0,4),'3DE0','Unsupported model bank');
 const count=b.readUInt32LE(4);range(8,count*4);
 const models=Array.from({length:count},(_,index)=>{
  const offset=b.readUInt32LE(8+index*4);range(offset,14);
  const faceCount=b.readUInt16LE(offset+2),vertexCount=b.readUInt16LE(offset+4),verticesOffset=b.readUInt32LE(offset+6),facesOffset=b.readUInt32LE(offset+10);
  range(verticesOffset,vertexCount*6);range(facesOffset,faceCount*4);
  // 0x402000 transforms only vectorCount-faceCount positions; the tail holds normals.
  const vectorCount=vertexCount,positionCount=vectorCount-faceCount;assert(positionCount>=3,'Invalid model vector counts');
  const vectors=Array.from({length:vectorCount},(_,i)=>Array.from({length:3},(_,j)=>b.readInt16LE(verticesOffset+i*6+j*2)));
  const faces=Array.from({length:faceCount},(_,i)=>{
   const p=b.readUInt32LE(facesOffset+i*4);range(p,25);
   const flags=b.readUInt16LE(p+1),corners=b.readUInt16LE(p+3),normalIndex=b.readUInt16LE(p+7);
   assert(flags===0||flags===2,'Unsupported face flags');assert(corners===3||corners===4,'Unsupported face corner count');
   assert(normalIndex>=positionCount&&normalIndex<vectorCount,'Invalid face normal index');
   const indices=Array.from({length:corners},(_,j)=>b.readUInt16LE(p+9+j*2));assert(indices.every(v=>v<positionCount),'Invalid face vertex index');
   const packedUV=Array.from({length:corners},(_,j)=>b.readUInt16LE(p+17+j*2));
   return {offset:p,color:b[p],flags,corners,texturePage:b.readUInt16LE(p+5),normalIndex,indices,packedUV,uv:packedUV.map(v=>[v&255,v>>>8])};
  });
  return {index,offset,faceCount,vectorCount,positionCount,verticesOffset,facesOffset,vertices:vectors.slice(0,positionCount),normals:vectors.slice(positionCount),faces};
 });
 return {count,models};
}
function inspect(data){
 assert.equal(g.sha(data),ARCHIVE_SHA,'Unsupported archive');const entries=archive.parse(data).entries;
 const banks=entries.filter(e=>e.selector.startsWith('12:')).map(e=>({selector:e.selector,sha256:e.sha256,...parseBank(data.subarray(e.offset,e.offset+e.size))}));
 assert.equal(banks.length,5,'Expected five model banks');
 const levels=entries.filter(e=>e.kind==='level').map(e=>{
  const b=data.subarray(e.offset,e.offset+e.size),water=parseWater(b,parseTerrain(b)),p=water.end;
  const objectGroups=parseObjects(b,p);
  // 0x4366c0 and 0x437500 read 24 and 20 bytes. 0x42f5b0 reads
  // the first group using high word at header+8, then the low-word group.
  const count=b.readUInt16LE(p+10),end=p+44+count*36;
  assert(end<=b.length,'Truncated first object group');
  const objects=Array.from({length:count},(_,i)=>{const q=p+44+i*36;return {offset:q,flags:b.readUInt32LE(q),state:b[q+4],position:Array.from({length:3},(_,j)=>b.readInt32LE(q+8+j*4)),orientationBytes:b.subarray(q+20,q+30).toString('hex'),kind:b[q+32],subtype:b[q+33]};});
  const scenery=objectGroups.groups.find(g=>g.reader==='0x437440').records.map(r=>{
   const q=r.offset,x=b[q],y=b[q+2],type=b[q+8];assert(x<128&&y<128,'Scenery grid position out of range');
   const modelId=sceneryModel(type),model=modelLocation(modelId);assert(banks.find(b=>b.selector===model.selector)?.models[model.index],'Missing scenery model');
   return {offset:q,x,y,type,modelId,model};
  });
  assert(scenery.length<=512,'Scenery runtime capacity exceeded');assert.equal(new Set(scenery.map(o=>o.x+','+o.y)).size,scenery.length,'Duplicate scenery grid position');
  return {selector:e.selector,headersOffset:p,firstGroupEnd:end,firstGroupCount:count,secondGroupCount:b.readUInt16LE(p+8),objects,objectGroups,scenery};
 });
 return {archiveSha256:ARCHIVE_SHA,banks,levels,limitations:['All nineteen object groups are bounded; only first-group transforms and grid scenery have semantic decoders.','Position integers and orientation bytes retain serialized representation; general transform semantics remain unresolved.','Triangle/quad face records and scenery model selection are decoded; animation, runtime shading and scene ordering remain unresolved. Texture pages are unrelocated bank-local values.']};
}
function main(){const root=path.dirname(__dirname),r=inspect(fs.readFileSync(path.join(root,'game/data/tankdata.bin'))),out=path.join(root,'native-prototype/world-research/scene-model-inventory.json');fs.mkdirSync(path.dirname(out),{recursive:true});fs.writeFileSync(out,JSON.stringify(r,null,2)+'\n');console.log(JSON.stringify({banks:r.banks.map(b=>({selector:b.selector,models:b.count,positions:b.models.reduce((n,m)=>n+m.positionCount,0),normals:b.models.reduce((n,m)=>n+m.normals.length,0),faces:b.models.reduce((n,m)=>n+m.faceCount,0)})),levels:r.levels.length,training:r.levels.find(l=>l.selector==='L:24'),report:'native-prototype/world-research/scene-model-inventory.json'}));}
if(require.main===module)main();
module.exports={parseBank,parseObjects,GROUPS,sceneryModel,modelLocation,inspect};
