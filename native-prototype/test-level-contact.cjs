'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const {prepareLevelContact}=require('./prepare-level-contact.cjs');
const {prepareContact}=require('./prepare-contact.cjs');
const {trainingComponents}=require('../scripts/tank-components.cjs');
const {prepareLevelActivation}=require('./prepare-level-activation.cjs');
const {prepareFactory}=require('./prepare-factory.cjs');
const {rollEnvelope,sceneEnvelope,entityTemplateFlags,componentRuntimeFlags}=require('./level-contact-constructors.cjs');
const root=path.dirname(__dirname),read=p=>fs.readFileSync(path.join(root,p));
const result=prepareLevelContact({write:false,quiet:true}),{bytes,world,source,report}=result;
let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);checks++;};
const factory=prepareFactory({write:false,quiet:true,source});eq(factory.bytes,read('native-prototype/bin/world-assets/stoneage1-content-factory.bin'));eq(factory.factories.length,1);eq(factory.factories[0].orders.length,59);eq(factory.factories[0].flags,1);eq(factory.factories[0].orders[0],[176,0,0,0]);eq(factory.factories[0].orders[13],[176,20,9,0]);eq(factory.factories[0].orders[58],[176,20,4,0]);
eq(factory.outputBytes,read('native-prototype/bin/world-assets/stoneage1-content-factory-outputs.bin'));eq(factory.meshBytes,read('native-prototype/bin/world-assets/stoneage1-content-factory-meshes.bin'));eq(factory.definitions.length,14);eq(factory.definitions.filter(d=>d.type===20).map(d=>d.model),[888,881,882,884]);eq(factory.definitions.filter(d=>d.type===0).map(d=>d.model),[0,8,20,60,43,2,9,37,10,6]);for(const d of factory.definitions){eq(d.mesh,factory.definitions.indexOf(d));eq(Boolean(d.flags&4),true);eq(d.mass>0,true);eq(d.era,d.type===0?0:-1);}
for(const f of factory.factories){const e=source.entities[f.entity],r=source.scene.objectGroups.groups.find(g=>g.reader===e.reader).records.find(r=>r.offset===e.offset),raw=Buffer.from(r.bytes,'hex');eq([f.offset,f.owner,f.era,f.flags],[r.offset,raw[0],raw[1],raw[3]]);for(let i=0;i<f.orders.length;i++)eq(f.orders[i],Array.from(raw.subarray(32+i*4,36+i*4)));}
eq(bytes,read('native-prototype/bin/world-assets/stoneage1-content-contact.bin'));
eq(report.simulationReady,false);eq(report.missingObstacleRecords,0);eq(report.parts.length,72);eq(report.unverifiedActivationRecords,0);
eq(report.obstacles.length,562);eq(report.obstacleBindings.length,562);
eq(report.obstacles.reduce((n,o)=>(n[o.kind]=(n[o.kind]||0)+1,n),{}),{0:2,3:11,4:491,5:14,6:26,7:6,8:6,9:6});
eq(new Set(report.obstacleBindings.map(b=>b.join(':'))).size,562);
eq(entityTemplateFlags,0x40069c0f);eq(report.unresolved,[]);
eq(report.classification.length,66); // Original non-scenery records, counted once each.
for(let i=0;i<report.obstacles.length;i++){
 const o=report.obstacles[i],binding=report.obstacleBindings[i];if(binding[0]===0){eq(o.kind,4);continue;}
 if(binding[0]===2){const group=source.unresolved.find(g=>parseInt(g.reader,16)===binding[2]),record=group.records.find(r=>r.offset===binding[1]);assert(record);const b=Buffer.from(record.bytes,'hex'),p=group.reader==='0x436f60'?12:4;if(group.reader!=='0x437180'||binding[3]===221)eq([o.position[0],o.position[2]],[b.readInt32LE(p),b.readInt32LE(p+8)]);eq(Boolean(o.flags&4),true);continue;}
 const e=source.entities[binding[1]];eq(binding[2],e.offset);eq(o.yaw,e.angles[1]&4095);
 if(e.role!==5)eq(o.position,e.position);
 if(e.role===11||e.role===9&&e.subtype===0)eq(o.flags,e.flags);
 eq(Boolean(o.flags&4),e.role!==11);
 if(e.role===10)eq(o.flags,(entityTemplateFlags|0x80062880)>>>0);
}
for(const p of report.parts)eq(p.runtimeFlags,componentRuntimeFlags(source.entities[p.entity]));
// A mixed saved heading/pitch powerup must enclose all original mode2 corners.
const shape=[-65536,131072,-196608,262144,-32768,32768],angles=[-121,30396,56],envelope=sceneEnvelope(shape,angles);
const [a,b,c]=angles.map(n=>(n&4095)*Math.PI/2048);
for(const x of [shape[0],shape[1]])for(const y of [shape[2],shape[3]])for(const z of [shape[4],shape[5]]){
 const xx=x*Math.cos(b)+z*Math.sin(b),zz=z*Math.cos(b)-x*Math.sin(b),yy=y*Math.cos(a)-zz*Math.sin(a),pz=y*Math.sin(a)+zz*Math.cos(a),px=xx*Math.cos(c)-yy*Math.sin(c),py=xx*Math.sin(c)+yy*Math.cos(c),point=[px*Math.cos(b)-pz*Math.sin(b),py,px*Math.sin(b)+pz*Math.cos(b)];
 for(let axis=0;axis<3;axis++){assert(point[axis]>=envelope[axis*2]&&point[axis]<=envelope[axis*2+1]);checks++;}
}
// Quarter-turn envelope is independent of the source model: axes must swap.
eq(rollEnvelope([-65536,131072,-196608,262144,-32768,32768],1024),[-262144,196608,-65536,131072,-32768,32768]);
const actors=require('./prepare-level-activation.cjs').prepareActorLedger({write:false,quiet:true,source});
eq(actors.bytes,read('native-prototype/bin/world-assets/stoneage1-content-actor-ledger.bin'));eq([actors.events.length,actors.occupied],[172,171]);eq(actors.events.filter(e=>!e.kind).map(e=>e.slot),[51]);
for(const event of actors.events){const binding=source.mission.bindings.objects[event.slot];if(binding)eq([event.source,event.offset,event.reader],[binding.source,binding.offset,parseInt(binding.reader,16)]);else eq([event.kind,event.reader,event.source],[0,0x436c10,82]);}
let rejected=false;try{require('./prepare-level-activation.cjs').prepareActorLedger({write:false,quiet:true,source:{...source,mission:{...source.mission,bindings:{...source.mission.bindings,complete:false}}}});}catch{rejected=true;}eq(rejected,true);
const setup=prepareLevelActivation({write:false,quiet:true,source}),originalPlayers=source.playerRecords.map(p=>Buffer.from(p,'hex'));
eq(setup.bytes,read('native-prototype/bin/world-assets/stoneage1-content-activation.bin'));
for(let i=0;i<originalPlayers.length;i++){eq([0,1,2,3].map(k=>setup.bytes.readUInt32LE(24+i*20+k*4)),Array.from(originalPlayers[i].subarray(36,40)));}
eq(setup.bytes.readUInt32LE(4),2);eq(setup.parts.length,72);eq(setup.parts.reduce((m,p)=>(m[p.era]=(m[p.era]||0)+1,m),{}),{0:28,1:44});
for(const part of setup.parts){const e=source.entities[part.entity];eq(part.era,e.kind===3?source.players[e.owner].era:e.parent>=0?source.entities[e.parent].owner===0?0:1:0);}
const activeWater=require('./world-water.cjs').initialWaterRegions(source.water);eq(activeWater.length,10);eq(activeWater.map(r=>r.height),[3,1,3,4,9,9,12,12,3,12]);
const rawWater=Array.from({length:127*127},()=>[0,7]);for(const r of activeWater)for(const cell of [...r.cells,...r.outline])rawWater[cell.x*127+cell.y]=[r.height*0x3144,r.type];
eq(source.water.regions.length,16);eq([...new Set(source.water.regions.map(r=>r.type))].sort(),[1,3,4,5]);
let p=48;for(let q=0;q<127*127;q++,p+=32){eq(bytes.readInt32LE(p),world.t.heights[q]);eq(bytes.readInt32LE(p+4),world.codes[q]);for(let s=0;s<4;s++)eq(bytes.readInt32LE(p+8+s*4),world.materials.material(Math.floor(q/127),q%127,s)>>2);eq([bytes.readInt32LE(p+24),bytes.readInt32LE(p+28)],rawWater[q]);}
eq(bytes.readUInt32LE(4),7);const regionStart=bytes.length-127*127-4;eq(bytes.readUInt32LE(regionStart),source.water.groups);const expectedRegions=new Uint8Array(127*127).fill(255);for(const r of activeWater)for(const cell of [...r.cells,...r.outline])expectedRegions[cell.x*127+cell.y]=r.group;eq(Buffer.from(result.liquidRegions),Buffer.from(expectedRegions));eq(bytes.subarray(regionStart+4),Buffer.from(expectedRegions));eq(new Set(expectedRegions).size,11);for(let q=0;q<127*127;q++)eq(expectedRegions[q]===255,rawWater[q][1]===7);
const training=prepareContact({write:false,quiet:true});
// Accepted Training cache must remain byte-for-byte identical, including props.
eq(training.bytes,read('native-prototype/bin/world-assets/training1-contact.bin'));
// Shared original shape/sector tables and surface coefficients, not map data.
eq(bytes.subarray(p,p+47*1024*4),training.bytes.subarray(32+63*63*32,32+63*63*32+47*1024*4));
const originals=trainingComponents(read('game/data/tankdata.bin'),read('game/tanktics.exe'));
let compared=0;for(const part of report.parts){const ref=originals.find(t=>t.modelId===part.model);if(ref){eq(part.bounds,ref.collision);compared++;}const sourcePart=source.entities[part.entity];eq([part.parent,part.owner,part.state,part.flags,part.offset],[sourcePart.parent,sourcePart.owner,sourcePart.state,sourcePart.flags,sourcePart.offset]);}
eq(compared,19);eq(report.parts.filter(p=>p.parent>=0).length,52);eq(report.parts.filter(p=>p.owner===0).length,6);eq(report.parts.filter(p=>p.owner===1).length,8);
eq(report.parts[0].bounds,[-55705,55705,-28160,28160,-48896,53248]);eq(report.parts[0].mass,327680);
const counts=rawWater.reduce((n,w)=>(n[w[1]]=(n[w[1]]||0)+1,n),{});
console.log(checks+' source level-contact checks passed; water cells '+JSON.stringify(counts));
