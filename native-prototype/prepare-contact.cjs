'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {prepare,offset}=require('./prepare-world.cjs'),{prepareIdle}=require('./prepare-idle.cjs'),{prepareScenery}=require('./prepare-scenery.cjs');
const {trainingComponents}=require('../scripts/tank-components.cjs'),{inspect}=require('../scripts/inspect-scene-models.cjs');
const {sampleTerrain,lookupFromExecutable,sectorChoice}=require('./contact-terrain.cjs');
function prepareContact({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),entries=archive.parse(data).entries;
 const resource=s=>{const e=entries.find(e=>e.selector===s);assert(e);return data.subarray(e.offset,e.offset+e.size);};
 const world=prepare({write:false,quiet:true}),idle=prepareIdle({write:false,quiet:true}),trees=prepareScenery({write:false,quiet:true}),parts=trainingComponents(data,exe),bank=inspect(data).banks.find(b=>b.selector==='12:1'),lookup=lookupFromExecutable(exe),mass=resource('4:0'),surfaces=resource('9:0');assert.equal(mass.length,982*4);assert.equal(surfaces.length,56);
 const words=[],put=n=>{assert(Number.isInteger(n)&&n>=-2147483648&&n<=4294967295);words.push(n|0);};
 const props=[];for(const o of idle.report.placements){if(o.kind==='gate-leaf')continue;const kind={'wooden-panel':0,'gate-post':1,'switch':3}[o.kind],m=bank.models[o.modelId];let bounds=[0,1,2].flatMap(axis=>[Math.min(...m.vertices.map(v=>v[axis]))*256,Math.max(...m.vertices.map(v=>v[axis]))*256]);if(kind===0){bounds[0]=bounds[4]=-0xf333;bounds[1]=bounds[5]=0xf333;}if(kind===3)bounds[2]=0;props.push({kind,gate:-1,position:o.position.map(v=>Math.round(v*65536)),yaw:o.yaw&4095,bounds,flags:o.flags,mass:mass.readInt32LE(o.modelId*4)});}
 for(let gate=0;gate<2;gate++){const o=idle.report.placements.find(o=>o.kind==='gate-leaf'&&o.gridPosition[2]===[33,42][gate]);props.push({kind:2,gate,position:o.gridPosition.map(v=>Math.round(v*65536)),yaw:0,bounds:[-2*65536,2*65536,-402*256,402*256,0,0],flags:o.flags,mass:65536});}
 for(const t of trees.instances){const maxY=t.worldY-t.height;props.push({kind:4,gate:-1,position:[t.gridX*65536+32768,t.height,t.gridY*65536+32768],yaw:0,bounds:[-32768,32768,0,t.worldY+Math.trunc(2*maxY/3)-t.height,-32768,32768],flags:1,mass:65536});}
 const dim=world.t.outer,water=Array.from({length:dim*dim},()=>[0,7]);for(const r of world.water.regions)for(const p of [...r.cells,...r.outline])water[p.x*dim+p.y]=[r.height*0x3144,r.type];
 for(const n of [2,dim,parts.length,props.length,47*1024,dim*dim,189])put(n);
 for(let q=0;q<dim*dim;q++){put(world.t.heights[q]);put(world.codes[q]);for(let sector=0;sector<4;sector++)put(world.materials.material(Math.floor(q/dim),q%dim,sector)>>2);put(water[q][0]);put(water[q][1]);}
 for(let s=0;s<47;s++)for(let x=0;x<32;x++)for(let z=0;z<32;z++)put(sampleTerrain(0,s,x,z,lookup));
 for(const p of parts){put(p.flags);put(mass.readInt32LE(p.modelId*4));for(const v of p.collision)put(v);}
 for(const p of props){put(p.kind);put(p.gate);for(const v of p.position)put(v);put(p.yaw);for(const v of p.bounds)put(v);put(p.flags);put(p.mass);}
 for(let i=0;i<14;i++)put(surfaces.readInt32LE(i*4));
 // Original shape/sector slope dispatch, separate from sampled height differences.
 const slopes=exe.subarray(offset(exe,0x68e000),offset(exe,0x68e000)+188);assert.equal(slopes.length,188);for(const id of slopes){assert(id<=8);put(id);}put(resource('1:0').readInt32LE(0x2d8));
 const bytes=Buffer.alloc(4+words.length*4);bytes.write('TNCT');words.forEach((v,i)=>bytes.writeInt32LE(v,4+i*4));if(write)fs.writeFileSync(path.join(__dirname,'world-assets/training1-contact.bin'),bytes);if(!quiet)console.log(JSON.stringify({contactParts:parts.length,obstacles:props.length,trees:props.filter(p=>p.kind===4).length,waterCells:water.filter(p=>p[0]).length,bytes:bytes.length}));return {bytes,world,parts,props,water,surfaces,lookup,sectorChoice};
}
if(require.main===module)prepareContact();module.exports={prepareContact};
