'use strict';
// Reuse the recovered terrain query and part-constructor rules. This package is
// deliberately incomplete: mesh bounds alone do not establish collision rules.
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs');
const {componentModel,componentCollision}=require('../scripts/tank-components.cjs');
const {decodeLevel}=require('./original-level.cjs');
const {prepare,offset}=require('./prepare-world.cjs');
const {lookupFromExecutable,sampleTerrain,sampleTerrainAt}=require('./contact-terrain.cjs');
const {prepareScenery}=require('./prepare-scenery.cjs');
const {levelSceneContacts,componentRuntimeFlags}=require('./level-contact-constructors.cjs');
const {initialWaterRegions}=require('./world-water.cjs');
function prepareLevelContact({level='L:0',write=true,quiet=false,world=null}={}){
 assert(['L:0','L:1','L:2','L:3','L:4','L:5','L:6','L:7','L:8','L:9','L:10','L:11','L:12','L:13','L:14','L:15','L:16','L:17','L:18','L:19','L:20','L:21','L:22','L:23','L:24','L:25','L:26','L:27','L:28','L:29','L:30','L:31','L:32','L:33','L:34','L:35','L:36','L:37','L:38','L:39'].includes(level),'Contact constructor coverage is not reviewed for this level');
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
  parts.push({entity,parent:e.parent,owner:e.owner,state:e.state,offset:e.offset,model,flags:e.flags,runtimeFlags:componentRuntimeFlags(e),mass:mass.readInt32LE(model*4),bounds});
 });
 const dim=world.t.outer;assert.equal(dim,world.t.inner);const water=Array.from({length:dim*dim},()=>[0,7]);
 // 445c00/4462b0 initialize contact from each group's active head only.
 const liquidRegions=new Uint8Array(dim*dim).fill(255);
 for(const r of initialWaterRegions(source.water))for(const p of [...r.cells,...r.outline]){assert(p.x>=0&&p.y>=0&&p.x<dim&&p.y<dim);water[p.x*dim+p.y]=[r.height*0x3144,r.type];liquidRegions[p.x*dim+p.y]=r.group;}
 const words=[],put=n=>{assert(Number.isInteger(n)&&n>=-2147483648&&n<=4294967295);words.push(n|0);};
 // TNCT v7 retains initial liquid-group identity after the v6 payload.
 // Complete initial contact coverage alone does not authorize full simulation.
 // sceneryCount is sourced from the retained grid group below, not an artwork count.
 const ground=(x,z)=>sampleTerrainAt(world.t,world.codes,x,z,lookup),trig=resource('1:0');assert(trig.length>=5120*4);const sine=Array.from({length:5120},(_,i)=>trig.readInt32LE(i*4));
 const scenery=prepareScenery({level,world,write:false,quiet:true}),scene=levelSceneContacts(source,inventory,mass,scenery,ground,sine),missing=scene.missing;
 for(const n of [7,dim,parts.length,scene.obstacles.length,47*1024,dim*dim,189,source.def.index,missing,0,parts.length])put(n);
 for(let q=0;q<dim*dim;q++){put(world.t.heights[q]);put(world.codes[q]);for(let s=0;s<4;s++)put(world.materials.material(Math.floor(q/dim),q%dim,s)>>2);put(water[q][0]);put(water[q][1]);}
 for(let s=0;s<47;s++)for(let x=0;x<32;x++)for(let z=0;z<32;z++)put(sampleTerrain(0,s,x,z,lookup));
 for(const p of parts){put(p.flags);put(p.mass);p.bounds.forEach(put);}
 for(const p of scene.obstacles){put(p.kind);put(p.gate);p.position.forEach(put);put(p.yaw);p.bounds.forEach(put);put(p.flags);put(p.mass);}
 for(let i=0;i<14;i++)put(surfaces.readInt32LE(i*4));
 for(const id of exe.subarray(offset(exe,0x68e000),offset(exe,0x68e000)+188)){assert(id<=8);put(id);}put(resource('1:0').readInt32LE(0x2d8));
 for(const p of parts)for(const key of ['entity','parent','owner','state','offset','model'])put(p[key]);
 for(const binding of scene.bindings)binding.forEach(put);
 for(const p of parts)put(p.runtimeFlags);
 const payload=Buffer.alloc(4+words.length*4);payload.write('TNCT');words.forEach((v,i)=>payload.writeInt32LE(v,4+i*4));
 const groupCount=Buffer.alloc(4);groupCount.writeUInt32LE(source.water.groups);const bytes=Buffer.concat([payload,groupCount,liquidRegions]);
 const report={level,dimension:dim,parts,obstacles:scene.obstacles,obstacleBindings:scene.bindings,unresolved:scene.unresolved,classification:scene.classified,waterRegions:source.water.regions.map(r=>({type:r.type,height:r.height,offset:r.offset})),missingObstacleRecords:missing,unverifiedActivationRecords:0,simulationReady:false,limitations:['Scenery uses the shared Training radius/canopy approximation on original level records.','Tilted constructor boxes use conservative vertical envelopes. Switches retain original sensor flags. Resources, crates and powerups are anchored initial contact snapshots; motion, pickup and collection remain disabled.','Classified source records and missing coverage are reported separately. Contacts include compound shapes. Gate controllers/leaves remain initially closed, posts are non-solid. Factory/receiver boxes use recovered constructor rules; compound receiver mass currently uses the base mesh mass as an anchored adapter. Full scene dynamics and interactions are not implied by contact coverage.','Zero unverified activation records means loader lifecycle/ownership initialization is established; it does not enable the simulation clock or prove all original command/physics flags.','Source flags/state are retained separately from runtime constructor/attachment state; constructor era-mismatch state bit16 remains explicitly unknown.','Water types are source data, not recovered movement/damage rules.']};
 if(write){const dir=path.join(__dirname,'world-assets');fs.writeFileSync(path.join(dir,source.def.name+'-contact.bin'),bytes);fs.writeFileSync(path.join(dir,source.def.name+'-contact-manifest.json'),JSON.stringify(report,null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify({level,dimension:dim,parts:parts.length,sceneContacts:scene.obstacles.length,missingObstacleRecords:missing,unverifiedActivationRecords:0,bytes:bytes.length}));
 return {bytes,report,source,world,water,liquidRegions,scene};
}
if(require.main===module)prepareLevelContact({level:process.argv[2]||'L:0'});
module.exports={prepareLevelContact};
