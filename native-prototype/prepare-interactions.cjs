'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {prepareIdle}=require('./prepare-idle.cjs'),{inspect}=require('../scripts/inspect-scene-models.cjs'),{trainingComponents}=require('../scripts/tank-components.cjs');
const {meshImage}=require('./world-idle.cjs'),{extractSprite}=require('../scripts/scene-sprites.cjs'),{encodeScenery}=require('./world-scenery.cjs');
const {inspect:triggers}=require('../scripts/inspect-starting-camera.cjs');
function prepareInteractions({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),manifest=archive.parse(data),idle=prepareIdle({write:false,quiet:true}),inventory=inspect(data),parts=trainingComponents(data,exe);
 const entry=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e,'Missing interaction resource');return data.subarray(e.offset,e.offset+e.size);};
 // Source named-object table follows the complete object-array span for this pinned level.
 const level=entry('L:24');assert.equal(level.readUInt32LE(8888),19);const named=Array.from({length:19},(_,i)=>{const p=8892+i*44;return {name:level.subarray(p,p+40).toString('ascii').split('\0')[0],entity:level.readUInt32LE(p+40)};});
 assert.deepEqual(named.slice(10).map(o=>o.entity),[33,34,35,36,37,38,39,40,41]);assert.equal(named[7].name,'gate1');assert.equal(named[7].entity,11);
 const records=triggers(data).triggers.records;
 for(const [index,state,inverted,opcode] of [[251,1,0,48],[252,0,1,49]]){const r=records[index];assert(r.conditions.some(c=>c.opcode===46&&c.inverted===inverted&&c.args[0].value===18));assert(r.yes.some(c=>c.opcode===opcode&&c.args[0].value===7));}
 const rows=entry('20:0').toString('ascii').split(/\r?\n/),row=rows.find(l=>/^stoneswon\s/.test(l));assert(row&&/O,000,000,63,33/.test(row),'Unsupported switch on artwork');
 const sprites=[extractSprite(entry('11:25'),{x:0,y:0,width:63,height:33})];
 const switches=idle.back.map(o=>({x:o.position[0],z:o.position[2],variant:o.variant,duration:Buffer.from(o.extra,'hex').readUInt16LE(0),sprite:o.sprite,gate:o.index===8?0:-1}));
 const leaves=idle.report.placements.filter(o=>o.kind==='gate-leaf').map(o=>{const model=inventory.banks.find(b=>b.selector==='12:1').models[o.modelId],textures={};for(const f of model.faces)if(f.flags&2)textures[f.texturePage]=entry('11:'+(21+f.texturePage));const frames=Array.from({length:19},(_,step)=>{const im=meshImage(model,textures,o.position,o.yaw+(o.modelId===68?-1:1)*step*56,63),sprite=sprites.length;sprites.push(im);return {sprite,x:im.x,y:im.y};});return {sourceSprite:o.sprite,gate:o.index,frames};});
 const scene=encodeScenery(sprites,[]),header=Buffer.alloc(32);header.write('TNPI');[1,scene.length,9,4,19,7,0].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));
 const sw=Buffer.alloc(9*24);switches.forEach((o,i)=>[o.x,o.z,o.variant,o.duration,o.sprite,o.gate].forEach((v,j)=>sw.writeInt32LE(v,i*24+j*4)));
 const bounds=Buffer.alloc(7*16);parts.forEach((p,i)=>[p.collision[0],p.collision[1],p.collision[4],p.collision[5]].forEach((v,j)=>bounds.writeInt32LE(v,i*16+j*4)));
 const leaf=Buffer.alloc(4*(8+19*12));leaves.forEach((l,i)=>{const p=i*236;leaf.writeInt32LE(l.sourceSprite,p);leaf.writeInt32LE(l.gate,p+4);l.frames.forEach((f,k)=>[f.sprite,f.x,f.y].forEach((v,j)=>leaf.writeInt32LE(v,p+8+k*12+j*4)));});
 const bytes=Buffer.concat([header,sw,bounds,leaf,scene]),report={switches,leaves,named,frames:sprites.length,limits:['Isolated Training switch/gate inspection bypasses tutorial progression prerequisites.','Player0 tank bucket occupancy uses component collision X/Z bounds; full spatial-link, transform, contact and pathfinding simulation remain unported.','Only timed switch reference18 controls gate reference7 through recovered repeatable triggers250-252; other gate commands require tutorial progression.','Original switch/gate audio and per-part material animations remain unported.']};
 if(write){fs.writeFileSync(path.join(__dirname,'world-assets/training1-interactions.bin'),bytes);fs.writeFileSync(path.join(__dirname,'world-assets/interactions-manifest.json'),JSON.stringify(report,null,2)+'\n');}if(!quiet)console.log(JSON.stringify({switches:9,leaves:4,poses:19,sprites:sprites.length,bytes:bytes.length}));return {bytes,sprites,switches,leaves,parts,report};
}
if(require.main===module)prepareInteractions();module.exports={prepareInteractions};
