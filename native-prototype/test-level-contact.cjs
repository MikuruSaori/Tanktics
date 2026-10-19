'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const {prepareLevelContact}=require('./prepare-level-contact.cjs');
const {prepareContact}=require('./prepare-contact.cjs');
const {trainingComponents}=require('../scripts/tank-components.cjs');
const root=path.dirname(__dirname),read=p=>fs.readFileSync(path.join(root,p));
const result=prepareLevelContact({write:false,quiet:true}),{bytes,world,source,report}=result;
let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);checks++;};
eq(bytes,read('native-prototype/bin/world-assets/stoneage1-content-contact.bin'));
eq(report.simulationReady,false);eq(report.missingObstacleRecords,557);eq(report.parts.length,72);
const rawWater=Array.from({length:127*127},()=>[0,7]);for(const r of source.water.regions)for(const cell of [...r.cells,...r.outline])rawWater[cell.x*127+cell.y]=[r.height*0x3144,r.type];
eq(source.water.regions.length,16);eq([...new Set(source.water.regions.map(r=>r.type))].sort(),[1,3,4,5]);
let p=48;for(let q=0;q<127*127;q++,p+=32){eq(bytes.readInt32LE(p),world.t.heights[q]);eq(bytes.readInt32LE(p+4),world.codes[q]);for(let s=0;s<4;s++)eq(bytes.readInt32LE(p+8+s*4),world.materials.material(Math.floor(q/127),q%127,s)>>2);eq([bytes.readInt32LE(p+24),bytes.readInt32LE(p+28)],rawWater[q]);}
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
