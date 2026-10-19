'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {trainingComponents,instanceColors}=require('../scripts/tank-components.cjs');
// Local runtime cache only. Commercial vertices, textures and lookup bytes are never authored source.
function preparePartMeshes({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),parts=trainingComponents(data,exe).map(p=>({...p,model:p.kind===3?instanceColors(p.model,0):p.model})),{bytes,pages}=encodePartMeshes(data,parts);
 if(write)fs.writeFileSync(path.join(__dirname,'world-assets/training1-part-meshes.bin'),bytes);if(!quiet)console.log(JSON.stringify({partMeshes:parts.length,textures:pages.length,bytes:bytes.length}));return {bytes,parts,pages};
}
function encodePartMeshes(data,parts){
 const manifest=archive.parse(data),pageOf=(p,f)=>(p.textureBase??21)+f.texturePage,pages=[...new Set(parts.flatMap(p=>p.model.faces.filter(f=>f.flags&2).map(f=>pageOf(p,f))))].sort((a,b)=>a-b),chunks=[];
 const integers=values=>{const b=Buffer.alloc(values.length*4);values.forEach((n,i)=>{assert(Number.isInteger(n),'Nonintegral mesh cache field');b.writeInt32LE(n,i*4);});return b;};
 const header=Buffer.alloc(20);header.write('TNPM');[1,parts.length,pages.length,512].forEach((n,i)=>header.writeUInt32LE(n,4+i*4));chunks.push(header);
 const angles=manifest.entries.find(e=>e.selector==='1:0');assert(angles&&angles.size>=0x5400,'Missing original angle table');chunks.push(data.subarray(angles.offset+0x5000,angles.offset+0x5400));
 for(const page of pages){const e=manifest.entries.find(e=>e.selector==='11:'+page);assert(e&&e.size===65536,'Missing original part texture');chunks.push(data.subarray(e.offset,e.offset+e.size));}
 for(const part of parts){const model=part.model;assert(model.vertices.length&&model.vertices.length<=4096&&model.faces.length<=8192,'Unsupported mesh counts');chunks.push(integers([part.modelId,model.vertices.length,model.faces.length,0]));for(const v of model.vertices)chunks.push(integers(v));for(const face of model.faces){assert(face.indices.length===3||face.indices.length===4,'Unsupported mesh face');chunks.push(integers([face.flags,face.color,face.flags&2?pages.indexOf(pageOf(part,face)):-1,face.indices.length]));for(let i=0;i<4;i++)chunks.push(integers(i<face.indices.length?[face.indices[i],...face.uv[i]]:[0,0,0]));}}
 return {bytes:Buffer.concat(chunks),pages};
}
if(require.main===module)preparePartMeshes();module.exports={preparePartMeshes,encodePartMeshes};
