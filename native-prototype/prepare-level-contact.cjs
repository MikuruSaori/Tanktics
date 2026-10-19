'use strict';
// Reuse the recovered terrain query and part-constructor rules. This package is
// deliberately incomplete: visual object bounds are not collision evidence.
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {componentModel,componentCollision}=require('../scripts/tank-components.cjs');
const {decodeLevel}=require('./original-level.cjs');
const {prepare,offset}=require('./prepare-world.cjs');
const {lookupFromExecutable,sampleTerrain}=require('./contact-terrain.cjs');
function prepareLevelContact({level='L:0',write=true,quiet=false,world=null}={}){
 assert.equal(level,'L:0','Only Stone Age contact coverage has been reviewed');
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 const lookup=lookupFromExecutable(exe),inventory=inspect(data),source=decodeLevel(data,level,inventory),entries=archive.parse(data).entries;
 world=world||prepare({level,write:false,quiet:true});assert.equal(world.report.level,level,'Mixed contact terrain');
 const resource=id=>{const e=entries.find(e=>e.selector===id);assert(e);return data.subarray(e.offset,e.offset+e.size);};
 const mass=resource('4:0'),surfaces=resource('9:0'),parts=[];assert.equal(mass.length,982*4);assert.equal(surfaces.length,56);
 source.entities.forEach((e,entity)=>{if(e.role!==1&&e.role!==3)return;
  const era=e.kind===3?source.players.find(p=>p.owner===e.owner).era:undefined,model=componentModel(exe,e.kind,e.subtype,era),loc=modelLocation(model);
  const vertices=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index].vertices;
  const visualBounds=[0,1,2].flatMap(a=>[Math.min(...vertices.map(v=>v[a]))*256,Math.max(...vertices.map(v=>v[a]))*256]);
  // Same recovered constructor clamp and weapon-height adjustment used by
  // Training. These are not unmodified mesh bounds used as a guessed collider.
  const bounds=componentCollision(visualBounds,e.kind);
  parts.push({entity,parent:e.parent,owner:e.owner,state:e.state,offset:e.offset,model,flags:e.flags,mass:mass.readInt32LE(model*4),bounds});
 });
 const dim=world.t.outer;assert.equal(dim,world.t.inner);const water=Array.from({length:dim*dim},()=>[0,7]);
 // Physics uses every serialized region, independent of supported water art.
 for(const r of source.water.regions)for(const p of [...r.cells,...r.outline]){assert(p.x>=0&&p.y>=0&&p.x<dim&&p.y<dim);water[p.x*dim+p.y]=[r.height*0x3144,r.type];}
 const words=[],put=n=>{assert(Number.isInteger(n)&&n>=-2147483648&&n<=4294967295);words.push(n|0);};
 // TNCT v3 adds source identity and unresolved-coverage counts. A nonzero
 // count must prevent construction of the shared simulation, not mean empty space.
 // sceneryCount is sourced from the retained grid group below, not an artwork count.
 const scenery=source.scene.objectGroups.groups.find(g=>g.reader==='0x437440');assert(scenery);
 const missing=source.entities.filter(e=>![1,2,3,4].includes(e.role)).length+source.unresolved.reduce((n,g)=>n+g.count,0)+scenery.count;
 for(const n of [3,dim,parts.length,0,47*1024,dim*dim,189,source.def.index,missing,parts.length,parts.length])put(n);
 for(let q=0;q<dim*dim;q++){put(world.t.heights[q]);put(world.codes[q]);for(let s=0;s<4;s++)put(world.materials.material(Math.floor(q/dim),q%dim,s)>>2);put(water[q][0]);put(water[q][1]);}
 for(let s=0;s<47;s++)for(let x=0;x<32;x++)for(let z=0;z<32;z++)put(sampleTerrain(0,s,x,z,lookup));
 for(const p of parts){put(p.flags);put(p.mass);p.bounds.forEach(put);}
 for(let i=0;i<14;i++)put(surfaces.readInt32LE(i*4));
 for(const id of exe.subarray(offset(exe,0x68e000),offset(exe,0x68e000)+188)){assert(id<=8);put(id);}put(resource('1:0').readInt32LE(0x2d8));
 for(const p of parts)for(const key of ['entity','parent','owner','state','offset','model'])put(p[key]);
 const bytes=Buffer.alloc(4+words.length*4);bytes.write('TNCT');words.forEach((v,i)=>bytes.writeInt32LE(v,4+i*4));
 const report={level,dimension:dim,parts,waterRegions:source.water.regions.map(r=>({type:r.type,height:r.height,offset:r.offset})),missingObstacleRecords:missing,unverifiedActivationRecords:parts.length,simulationReady:false,limitations:['No scene obstacles have been substituted from Training or guessed from visual mesh bounds.','Scenery contact approximation and all non-component constructor collision paths still need a level adapter.','Source flags/state are retained without interpreting hidden/template/activation eligibility.','Water types are source data, not recovered movement/damage rules.']};
 if(write){const dir=path.join(__dirname,'world-assets');fs.writeFileSync(path.join(dir,source.def.name+'-contact.bin'),bytes);fs.writeFileSync(path.join(dir,source.def.name+'-contact-manifest.json'),JSON.stringify(report,null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify({level,dimension:dim,parts:parts.length,missingObstacleRecords:missing,unverifiedActivationRecords:parts.length,bytes:bytes.length}));
 return {bytes,report,source,world,water};
}
if(require.main===module)prepareLevelContact({level:process.argv[2]||'L:0'});
module.exports={prepareLevelContact};
