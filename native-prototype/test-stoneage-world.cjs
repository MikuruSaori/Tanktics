'use strict';
// Focused preparation gate; no accepted terrain/art caches need rebuilding.
function receiverAnimationChecks(){
 const assert=require('assert'),fs=require('fs'),path=require('path'),pack=require('./prepare-level.cjs').prepareReceiverAnimations({write:false,quiet:true});
 assert.equal(pack.bytes.toString('ascii',0,4),'TNRA');assert.deepEqual(pack.bindings,[{era:1,open:0,close:1,sound:11}]);assert.deepEqual(pack.programs.map(p=>[p.selector,p.flags,p.frames.length]),[[0x1005,20,10],[0x1006,20,10]]);assert.deepEqual(pack.parts.map(p=>p.modelId),Array.from({length:10},(_,i)=>256+i));
 for(let i=0;i<10;i++){assert.deepEqual(pack.programs[0].frames[i],{model:256+i,dwell:1,mesh:i});assert.deepEqual(pack.programs[1].frames[i],{model:265-i,dwell:1,mesh:9-i});}
 assert.equal(pack.bytes.readUInt32LE(20),pack.meshes.length);assert(pack.bytes.subarray(-pack.meshes.length).equals(pack.meshes));assert.equal(pack.meshes.toString('ascii',0,4),'TNPM');assert.equal(pack.bytes.length,24+16+2*(12+10*12)+pack.meshes.length);
 const file=path.join(__dirname,'world-assets/stoneage1-receiver-models.bin');if(fs.existsSync(file))assert(pack.bytes.equals(fs.readFileSync(file)),'Prepared receiver companion preserves all original frame geometry');console.log('Original receiver era, opening/closing programs, ten mesh identities, dwell and companion checks passed');
}
function tankTemplateChecks(){const assert=require('assert'),fs=require('fs'),path=require('path'),prep=require('./prepare-factory.cjs');const factory=prep.prepareFactory({write:false,quiet:true});for(const [suffix,bytes] of [['-factory.bin',factory.bytes],['-factory-outputs.bin',factory.outputBytes],['-factory-meshes.bin',factory.meshBytes]])assert(bytes.equals(fs.readFileSync(path.join(__dirname,'bin/world-assets/stoneage1-content'+suffix))),'Shared asset helper preserves original factory companion '+suffix);for(const [level,name] of [['L:0','stoneage1-content'],['L:24','training1']]){const pack=prep.prepareTankTemplates({level,write:false,quiet:true});for(const [suffix,bytes] of [['-tank-templates.bin',pack.bytes],['-tank-template-components.bin',pack.outputBytes],['-tank-template-meshes.bin',pack.meshBytes]])assert(bytes.equals(fs.readFileSync(path.join(__dirname,'bin/world-assets',name+suffix))),'Installed native template companion matches original preparation '+name+suffix);for(const template of pack.templates)for(const part of template.parts)for(const owner of part.kind===3?pack.source.players.map(p=>p.owner):[part.subtype])assert(pack.definitions.some(d=>d.kind===part.kind&&d.variant===owner),'Every original recipe resolves its constructor component');assert.equal(pack.bytes.readUInt32LE(16),pack.templates.length);assert.equal(pack.bytes.readUInt32LE(20),pack.definitions.length);}console.log('Native source/Training template companion and unchanged factory preparation checks passed');}
function training2FoundationChecks(){
 const assert=require('assert'),fs=require('fs'),path=require('path');const {prepareLevel,prepareLevelStructures}=require('./prepare-level.cjs'),{prepareLevelActivation,prepareMission,prepareActorLedger}=require('./prepare-level-activation.cjs');const pack=prepareLevel({level:'L:25',write:false,quiet:true}),source=pack.source;
 assert.equal(source.def.name,'training2');assert.equal(source.def.text,'33:25');assert.equal(source.terrain.outer,95);assert.equal(pack.entities.length,74);assert.equal(pack.scenery.instances.length,215);assert.equal(source.mission.triggers.records.length,303);assert.equal(source.mission.named.length,31);assert(source.mission.bindings.complete);assert.equal(source.mission.bindings.covered,232);assert(source.mission.bindings.named.every(n=>n.binding&&n.binding.runtime===source.mission.named[n.reference].entity));
 assert.deepEqual(pack.layers.map(l=>l.type).sort(),[0,1,3]);assert.equal(pack.report.water.omitted.length,0);const structures=prepareLevelStructures({level:'L:25',write:false,quiet:true});assert.equal(structures.gates.length,6);assert.equal(structures.items.length,149);assert.equal(structures.items.filter(i=>i.gate<0).length,125);const contact=require('./prepare-level-contact.cjs').prepareLevelContact({level:'L:25',write:false,quiet:true});assert.equal(contact.report.parts.length,55);assert.equal(contact.report.obstacles.length,360);assert.equal(contact.report.missingObstacleRecords,0);assert.equal(contact.report.unresolved.length,0);assert.deepEqual([...new Set(contact.water.map(v=>v[1]))].sort(),[0,1,3,7]);const activation=prepareLevelActivation({level:'L:25',write:false,quiet:true,source});assert.equal(activation.parts.length,55);const mission=prepareMission({level:'L:25',write:false,quiet:true,source}),ledger=prepareActorLedger({level:'L:25',write:false,quiet:true,source});assert.equal(ledger.events.length,232);assert.equal(ledger.occupied,231);assert.equal(ledger.events.filter(e=>e.kind===0).length,1);
 for(const [level,name] of [['L:0','stoneage1']]){const baseline=prepareLevel({level,write:false,quiet:true});for(const [suffix,bytes] of [['-level.bin',baseline.bytes],['-meshes.bin',baseline.meshCache.bytes],['-sprites.bin',baseline.spriteBytes],['-water-layers.bin',baseline.layerBytes]])assert(bytes.equals(fs.readFileSync(path.join(__dirname,'world-assets',name+suffix))),'Existing level source companion remains byte-identical '+name+suffix);}
 const training=require('./prepare-world.cjs').prepare({level:'L:24',write:false,quiet:true}),scenery=require('./prepare-scenery.cjs').prepareScenery({level:'L:24',world:training,write:false,quiet:true});assert(scenery.bytes.equals(fs.readFileSync(path.join(__dirname,'world-assets/training1-scenery.bin'))));assert.equal(training.report.imageSha256,JSON.parse(fs.readFileSync(path.join(__dirname,'world-assets/manifest.json'),'utf8')).imageSha256);
 console.log(JSON.stringify({training2:true,entities:pack.entities.length,scenery:215,triggers:303,named:31,actors:ledger.occupied,gates:6,wallPanels:125,liquids:pack.layers.map(l=>l.type),missionBytes:mission.bytes.length,playable:false}));
}
if(process.argv.includes('--training2')){training2FoundationChecks();process.exit(0);}
if(process.argv.includes('--templates')){tankTemplateChecks();process.exit(0);}
if(process.argv.includes('--receivers')){receiverAnimationChecks();process.exit(0);}
const assert=require('assert');
const {prepare}=require('./prepare-world.cjs');
const fs=require('fs'),path=require('path');
const {prepareLevel}=require('./prepare-level.cjs'),{decodeLevel,definition}=require('./original-level.cjs');
const {preparePartMeshes}=require('./prepare-part-meshes.cjs');
const {textureBytes}=require('./world-water.cjs');

const pack=prepareLevel({level:'L:0',write:false,quiet:true}),stone=pack.world;
assert.equal(stone.report.level,'L:0');
assert.equal(stone.report.era,'STON');
assert.deepEqual([stone.t.outer,stone.t.inner],[127,127]);
assert.deepEqual([stone.report.width,stone.report.height],[6192,3330]);
assert.deepEqual([stone.report.camera.startX,stone.report.camera.startY],[2844,1425]);
assert.equal(stone.report.cells,126*126);
assert.equal(stone.report.imageSha256,'3568b190f079181d2d03e81ab7b2aad013a64fd3b16d08e6f38673cebf57cc07');
assert.equal(stone.waterAsset,null);
assert.equal(pack.scenery.instances.length,491);
assert.equal(new Set(pack.scenery.instances.map(o=>o.index)).size,491);
assert(pack.scenery.instances.every(o=>o.gridX>=0&&o.gridX<126&&o.gridY>=0&&o.gridY<126));
assert.equal(pack.source.entities.filter(e=>e.role===1).length,20);
const tanks=pack.source.entities.filter(e=>e.role===2),members=pack.source.entities.filter(e=>e.role===3);
assert.equal(tanks.length,10);assert.equal(members.length,52);
assert.equal(tanks.reduce((n,e)=>n+e.memberCount,0),52);
assert.equal(tanks.filter(e=>e.owner===0).length,2);assert.equal(tanks.filter(e=>e.owner===1).length,8);
assert(members.every(e=>pack.source.entities[e.parent].role===2));
assert.deepEqual(pack.source.entities[0].position,[327680,53384,7929856]);
assert.deepEqual(pack.source.entities.find(e=>e.role===4).position,[106*65536,655616,106*65536]);
const factory=pack.source.entities.find(e=>e.role===5);assert.equal(factory.owner,0);assert.equal(factory.productionCount,59);assert.equal(factory.position[0],110*65536);assert.equal(factory.position[2],112*65536);
assert.equal(pack.source.entities.filter(e=>e.role===6).length,4);
assert.deepEqual(pack.source.players,[{owner:0,era:0,control:0,color:0,team:0},{owner:1,era:1,control:2,color:1,team:1}]);
assert.equal(pack.report.water.supported,16);assert.equal(pack.report.water.omitted.length,0);
assert.deepEqual([...new Set(pack.report.water.omitted.map(r=>r.type))],[]);
assert.deepEqual(pack.report.water.layers,[{type:1,resource:'10:1',regions:7,polygons:372},{type:3,resource:'10:3',regions:3,polygons:257},{type:4,resource:'10:4',regions:4,polygons:97},{type:5,resource:'10:5',regions:2,polygons:784}]);
assert.equal(require('../decode_graphics.cjs').sha(textureBytes(pack.layers.find(l=>l.type===4).bytes)),'3073e4262009e2af608657e66c5e98d65579f92edaee956dfa486dab0cb0f4c2');
const enemyRadars=pack.entities.filter(e=>e.role===3&&e.kind===3&&e.owner===1);
assert.equal(enemyRadars.length,8);assert(enemyRadars.every(e=>e.modelId===199&&e.mesh>=0&&pack.entities[e.parent].owner===1));
const crates=pack.entities.filter(e=>e.role===10),sheep=pack.entities.filter(e=>e.role===9&&e.subtype===4),rocks=pack.entities.filter(e=>e.role===9&&e.subtype===0),switches=pack.entities.filter(e=>e.role===11);
assert.equal(crates.length,11);assert(crates.every(e=>e.modelId===691&&e.kind===28&&e.parent===-1&&e.owner===-1));
assert.deepEqual(rocks[0].position,[74*65536,130712,65536]);
assert.equal(sheep.length,15);assert(sheep.every(e=>e.modelId===593&&e.parent===-1&&e.owner===-1));assert.equal(sheep.filter(e=>e.state===4).length,3);
assert.equal(rocks.length,14);assert(rocks.every(e=>e.modelId===575&&e.kind===9));
assert.equal(switches.length,11);assert(switches.every(e=>e.modelId===70&&e.mesh===-1&&e.sprite===0&&e.state===0));
assert.deepEqual(switches[0].position,[9*65536,25224,121*65536]);assert.equal(switches.filter(e=>e.timer===25).length,6);assert.equal(switches.filter(e=>e.timer===40).length,5);
assert.equal(pack.source.unresolved.reduce((n,g)=>n+g.count,0),10);
const baseline=path.join(__dirname,'world-research/stoneage-placements-baseline.json');
if(fs.existsSync(baseline)){const old=JSON.parse(fs.readFileSync(baseline));for(const e of old.entities){if(e.role===3&&e.kind===3&&e.owner===1)continue;const same=pack.entities.find(n=>n.role===e.role&&n.offset===e.offset&&n.modelId===e.modelId&&n.parent===e.parent);assert(same,'Lost verified source entity');for(const k of ['position','angles','owner','flags','state'])assert.deepEqual(same[k],e[k],'Changed verified '+k);}}
assert.throws(()=>definition('../training1'));
assert.throws(()=>prepareLevel({level:'L:1',write:false,quiet:true}));

const training=prepare({write:false,quiet:true});
assert.equal(training.report.level,'L:24');
assert.equal(training.report.imageSha256,'1dd481c6f4f291e0288144bef96ff13f62f85a4a9dcebef5e85cf0b331156630');
assert(training.waterAsset);
assert(training.waterAsset.bytes.equals(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-water.bin'))),'Accepted Training water cache must remain byte-identical');
const original=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
const levelEntry=require('../extract_tankdata_fallback.cjs').parse(original).entries.find(e=>e.selector==='L:0'),levelData=original.subarray(levelEntry.offset,levelEntry.offset+levelEntry.size);assert.equal(pack.layers.reduce((n,l)=>n+l.polygons.length,0),levelData.readUInt32LE(pack.source.water.start+16),'Initially active water polygons match independent original serialized count');
assert.equal(decodeLevel(original,'L:24').entities.length,17);
assert(preparePartMeshes({write:false,quiet:true}).bytes.equals(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-part-meshes.bin'))),'Accepted Training mesh cache must remain byte-identical');
const {vertices,renderWater}=require('./world-water.cjs');
const green=pack.layers.find(l=>l.type===4),waveOffset=32+green.focus.length*8+green.polygons.length*16,texture=textureBytes(green.bytes),profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>green.bytes.readFloatLE(waveOffset+i*32+j*4)));
for(let tick=0;tick<168;tick++)for(let x=0;x<2;x++)for(let y=0;y<2;y++){
 const vs=vertices({x,y,height:4,shape:5,pins:0},127,profiles,tick,4),us=vs.map(v=>v.u),ys=vs.map(v=>v.v);
 for(let v=Math.min(...ys);v<=Math.max(...ys);v++)for(let u=Math.min(...us);u<=Math.max(...us);u++)assert.notEqual(texture[(v&63)*256+(u&255)],0,'Green water sampled an unused atlas texel');
}
if(process.argv.includes('--review-capture')){
 const focus=green.focus[0],camera=[Math.max(0,Math.min(stone.report.width-640,focus[0]-320)),Math.max(0,Math.min(stone.report.height-480,focus[1]-240))],ref=renderWater({pixels:stone.pixels,width:stone.report.width,camera,polygons:green.polygons,dimension:127,profiles,texture,tick:0,type:4});
 const bmp=fs.readFileSync(path.join(__dirname,'screenshots/stoneage-content-goo.bmp')),start=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp));let compared=0;
 for(let y=52;y<480;y++)for(let x=0;x<640;x++){const i=y*640+x;if(!ref.changed[i])continue;const q=start+(h>0?479-y:y)*stride+x*bpp/8;for(let c=0;c<3;c++)assert.equal(bmp[q+2-c],stone.palette[ref.view[i]*3+c],`Native green-water pixel ${x},${y}`);compared++;}
 assert(compared>1000,'Insufficient native green-water coverage');console.log(compared+' native green-water pixels match the original-texture reference');
}
console.log('Stone Age world/entity grouping, ownership, scenery/water and Training compatibility passed');

const structures=require('./prepare-level.cjs').prepareLevelStructures({write:false,quiet:true});assert.deepEqual(structures.gates.map(g=>[g.runtime,g.offset,g.era,g.yaw]),[[121,29812,1,1024],[126,29844,1,0]]);assert.equal(structures.items.length,10);assert.deepEqual(structures.bank.bytes.subarray(0,4).toString(),'TNPM');assert.deepEqual([...new Set(structures.items.map(i=>i.model))].sort((a,b)=>a-b),[217,219,220,221,222]);for(let gate=0;gate<2;gate++){const root=structures.gates[gate],children=structures.items.filter(i=>i.gate===gate);assert.deepEqual(children.map(i=>i.runtime),[1,2,3,4].map(i=>root.runtime+i));assert.deepEqual(children.map(i=>i.model),[219,220,221,222]);const [axis,sign]=root.yaw?[2,-1]:[0,1];assert.deepEqual(children.map(i=>i.position[axis]-root.position[axis]),[-203161,203161,-124518,124518].map(i=>i*sign));assert(children.every(i=>i.offset===root.offset&&i.angles[1]===root.yaw));}assert.deepEqual(structures.items.filter(i=>i.gate<0).map(i=>[i.runtime,i.model,i.offset]),[[131,217,29876],[132,217,29908]]);assert(structures.bytes.equals(fs.readFileSync(path.join(__dirname,'bin/world-assets/stoneage1-content-structures.bin'))),'Installed source structures match original preparation');console.log('Original castle gate/wall identity, ten placements, mesh and installed companion checks passed');

tankTemplateChecks();
