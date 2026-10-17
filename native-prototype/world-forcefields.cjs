'use strict';
const assert=require('assert');
// Protection shell model680 is common-bank geometry, not Stoneage artwork.
function encodeForcefieldMesh(model,texture,angles){
 assert.equal(model.index,121);assert.equal(model.positionCount,61);assert.equal(model.faces.length,60);
 assert.equal(texture.length,65536);assert.equal(angles.length,1024);
 const integers=values=>{const b=Buffer.alloc(values.length*4);values.forEach((n,i)=>{assert(Number.isInteger(n));b.writeInt32LE(n,i*4);});return b;};
 const header=Buffer.alloc(20);header.write('TNPM');[1,1,1,512].forEach((n,i)=>header.writeUInt32LE(n,4+i*4));
 const chunks=[header,angles,texture,integers([680,model.vertices.length,model.faces.length,0])];
 for(const vertex of model.vertices)chunks.push(integers(vertex));
 for(const face of model.faces){assert(face.flags===2&&face.texturePage===0);chunks.push(integers([face.flags,face.color,0,face.indices.length]));for(let i=0;i<4;i++)chunks.push(integers(i<face.indices.length?[face.indices[i],...face.uv[i]]:[0,0,0]));}
 return Buffer.concat(chunks);
}
// 47d000 replaces each descriptor's initial frame byte with a cumulative count.
function forcefieldRadius(bounds){
 assert(bounds.length===6&&bounds.every(Number.isInteger),'Invalid fixed-point shell bounds');
 const v=[Math.max(Math.abs(bounds[0]),bounds[1])+32768,Math.abs(bounds[3]-Math.abs(bounds[2]))+32768,Math.max(Math.abs(bounds[4]),bounds[5])+32768];
 // 41fc20 -> trunc448a80 -> unsigned integer square-root42a730 -> <<8.
 const square=Math.trunc(v.reduce((sum,n)=>sum+n*Math.fround(n),0)/65536);
 assert(square>=0&&square<=0x7fffffff,'Unsupported shell radius range');
 return Math.floor(Math.sqrt(square))*256+32768;
}
function forcefieldChromeNormals(model){
 const normalize=v=>{const square=Math.trunc(v.reduce((sum,n)=>sum+n*Math.fround(n),0)/65536),length=Math.floor(Math.sqrt(Math.max(0,square)))*256;return {length,vector:length?v.map(n=>Math.trunc(Math.fround(Math.fround(n/length)*65536))):[0,0,0]};};
 // 469000 smooths original source face normals. The single-face branch adds
 // a radial contribution from that source vertex; preserve that special case.
 return model.vertices.map((vertex,index)=>{
  const faces=model.faces.filter(f=>f.indices.includes(index)),sum=[0,0,0];
  for(const f of faces){const n=model.normals[f.normalIndex-model.positionCount];for(let axis=0;axis<3;axis++)sum[axis]+=n[axis]*2;}
  if(faces.length===1){const radial=normalize(vertex.map(n=>n*2)).vector;for(let axis=0;axis<3;axis++)sum[axis]+=radial[axis];}
  const normal=normalize(sum),v=normal.length>65536?normal.vector.map(n=>Math.trunc(Math.fround(Math.fround(n)*Math.fround(55705/65536)))):normal.vector;
  return v.map(n=>n>>1);
 });
}
function forcefieldScales(exe,offset){
 let frame=0;const scales=[];
 for(let descriptor=0;descriptor<=20;descriptor++){
  const p=offset(exe,0x684000+descriptor*3),bytes=Array.from(exe.subarray(p,p+3));
  if(descriptor>=11){
   assert.deepEqual(bytes,[0,1,descriptor===11?32:160]);
   const matrix=Array.from({length:12},(_,i)=>exe.readInt32LE(offset(exe,0x684040+frame*48)+i*4));
   assert.deepEqual(matrix,Array.from({length:12},(_,i)=>[0,5,10].includes(i)?(descriptor-10)*65536:0));
   scales.push({descriptor,frame,scale:descriptor-10,matrix});
  }
  frame+=bytes[1]&127;
 }
 return scales;
}
module.exports={encodeForcefieldMesh,forcefieldScales,forcefieldRadius,forcefieldChromeNormals};
