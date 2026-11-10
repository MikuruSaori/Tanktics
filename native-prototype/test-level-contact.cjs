'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const {prepareLevelContact}=require('./prepare-level-contact.cjs');
const {prepareContact}=require('./prepare-contact.cjs');
const {trainingComponents}=require('../scripts/tank-components.cjs');
const {prepareLevelActivation}=require('./prepare-level-activation.cjs');
const {prepareFactory}=require('./prepare-factory.cjs');
const {rollEnvelope,sceneEnvelope,entityTemplateFlags,componentRuntimeFlags}=require('./level-contact-constructors.cjs');
const root=process.env.TANKTICS_TEST_ROOT?path.resolve(process.env.TANKTICS_TEST_ROOT):path.dirname(__dirname),read=p=>fs.readFileSync(path.join(root,p));
if(process.argv.includes("--industrial1-assets")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};const {prepareMedievalCrane,prepareIndustrialCrane}=require('./prepare-crane.cjs');const old=prepareMedievalCrane({write:false,quiet:true});for(const [suffix,bytes] of [['-crane.bin',old.bytes],['-carrier-contact.bin',old.rigBytes],['-bird-meshes.bin',old.birdBytes]])eq(bytes.equals(read('native-prototype/bin/world-assets/shared-medieval'+suffix)),true);const r=prepareIndustrialCrane({write:false,quiet:true});eq([r.program.selector,r.program.flags,r.program.frames.length],[0x2000,17,8]);eq(r.program.frames,Array.from({length:8},(_,i)=>[349+i,1]));eq(r.parts.map(p=>p.modelId),Array.from({length:9},(_,i)=>348+i));eq([r.mass,...r.bounds],[65536,-27136,26880,-50176,0,-6656,5888]);eq([r.bytes.toString('ascii',0,4),r.bytes.readInt32LE(28),r.rigBytes.readInt32LE(8),r.birdBytes.readUInt32LE(8)],['TNCR',348,65536,9]);eq([r.bytes.length,r.birdBytes.length],[1780,187176]);console.log(checks+' original Industrial crane geometry animation mass and unchanged Medieval asset checks passed');process.exit(0);
}
if(process.argv.includes("--industrial2")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;},r=require('./prepare-level.cjs').prepareLevelFoundation({level:'L:13',write:false,quiet:true}),source=r.pack.source;
 eq([source.def.index,source.def.campaign,source.def.mission,source.def.text],[13,2,1,'33:13']);eq(r.summary,{level:'L:13',entities:142,parts:69,contacts:606,gates:4,actors:204,missionRecords:128,messages:7,playable:false});eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[31,29,true]);eq(r.contact.report.missingObstacleRecords,0);for(const item of source.mission.named)eq(source.mission.bindings.named[item.reference].binding.runtime,item.entity);eq(source.players.map(p=>[p.owner,p.era]),[[0,2],[1,3]]);
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,11);for(const e of switches)eq([e.era,e.modelId,e.sprite],[2,347,2]);eq([...new Set(source.entities.filter(p=>p.kind===2).map(p=>p.subtype))].sort((a,b)=>a-b),[34,36,38,51,54,55]);eq([...new Set(source.mission.catalog.templates.flatMap(t=>t.parts).filter(p=>p.kind===2).map(p=>p.subtype))].sort((a,b)=>a-b),[34,36,38,51,54,55]);
 const factory=r.pack.entities.find(e=>e.role===5),index=r.pack.entities.indexOf(factory),binding=r.contact.report.obstacleBindings.findIndex(b=>b[0]===1&&b[1]===index);eq([factory.owner,factory.subtype,...factory.angles],[0,2,0,0,0]);eq(r.contact.report.obstacles[binding].position,factory.position);console.log(checks+' actual Industrial2 source data contacts identity gate and weapon inventory checks passed; not playable');process.exit(0);
}
if(process.argv.includes("--industrial1")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;},tools=require('./prepare-level.cjs'),r=tools.prepareLevelFoundation({level:'L:12',write:false,quiet:true}),source=r.pack.source;
 eq(r.summary,{level:'L:12',entities:134,parts:58,contacts:507,gates:1,actors:172,missionRecords:114,messages:7,playable:false});eq(r.contact.report.missingObstacleRecords,0);eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[25,22,true]);eq(source.players.map(p=>[p.owner,p.era]),[[0,2],[1,3]]);
 const factory=r.pack.entities.find(e=>e.role===5),satellite=r.pack.entities.find(e=>e.role===8);eq([factory.subtype,...factory.position,...factory.angles],[2,7864320,154604,7602176,0,-1017,0]);eq([satellite.modelId,...satellite.position],[340,7340064,315116,7607800]);const side=r.contact.report.obstacles[r.contact.report.obstacleBindings.findIndex(b=>b[0]===3&&b[1]===r.pack.entities.indexOf(factory))];eq(side.position,satellite.position);eq(side.yaw,3079);const wrapper=r.contact.report.obstacles[r.contact.report.obstacleBindings.findIndex(b=>b[0]===1&&b[1]===r.pack.entities.indexOf(factory))];eq([wrapper.bounds[0],wrapper.bounds[1],wrapper.bounds[4],wrapper.bounds[5]],[-245745,245745,-245745,245745]);
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,8);for(const e of switches)eq([e.era,e.modelId,e.sprite],[2,347,2]);const art=tools.prepareSwitchArtwork({style:2,write:false,quiet:true});eq([art.bytes.toString('ascii',0,4),art.bytes.length,art.sprites.length],['TNSW',6222,3]);eq([art.timing.sequence,art.timing.first,art.timing.frames,art.timing.frameTicks,art.timing.loop],[87,612,2,3,true]);
 for(const [style,name] of [[0,'shared-switch-art.bin'],[1,'shared-medieval-switch-art.bin']])eq(tools.prepareSwitchArtwork({style,write:false,quiet:true}).bytes.equals(read('native-prototype/bin/world-assets/'+name)),true);
 console.log(checks+' actual Industrial1 data,original angled factory,subcell terrain and switch art checks passed; not playable');process.exit(0);
}
if(process.argv.includes("--existing-export-byte-identity")){
 const cp=require('child_process'),crypto=require('crypto'),hash=b=>crypto.createHash('sha256').update(b).digest('hex'),levels=[...Array.from({length:12},(_,i)=>i),...Array.from({length:8},(_,i)=>24+i)],collect=()=>levels.map(i=>{const level='L:'+i,r=require('./prepare-level.cjs').prepareLevel({level,write:false,quiet:true}),c=prepareLevelContact({level,write:false,quiet:true,world:r.world});return [level,...[r.bytes,r.spriteBytes,c.bytes].map(hash)];});
 //Compare the unchanged source baseline, not historical cache formats that
 //may intentionally predate the current exporter. No temporary source copy.
 const program="const fs=require('fs'),path=require('path'),cp=require('child_process'),Module=require('module'),crypto=require('crypto'),load=Module._extensions['.cjs']||Module._extensions['.js'],base=process.cwd(),files=new Set(['native-prototype/prepare-level.cjs','native-prototype/prepare-level-contact.cjs','native-prototype/contact-terrain.cjs','native-prototype/level-contact-constructors.cjs','scripts/scene-sprites.cjs']);Module._extensions['.cjs']=(m,f)=>{const r=path.relative(base,f).split(path.sep).join('/');if(files.has(r))m._compile(cp.execFileSync('git',['show','a07b82b7:'+r],{encoding:'utf8'}),f);else load(m,f);};const hash=b=>crypto.createHash('sha256').update(b).digest('hex'),out=[];for(const i of "+JSON.stringify(levels)+"){const level='L:'+i,r=require('./native-prototype/prepare-level.cjs').prepareLevel({level,write:false,quiet:true}),c=require('./native-prototype/prepare-level-contact.cjs').prepareLevelContact({level,write:false,quiet:true,world:r.world});out.push([level,...[r.bytes,r.spriteBytes,c.bytes].map(hash)]);}console.log(JSON.stringify(out));";
 const expected=JSON.parse(cp.execFileSync(process.execPath,['-e',program],{cwd:path.dirname(__dirname),encoding:'utf8',timeout:180000}));assert.deepEqual(collect(),expected);console.log('60 existing level/sprite/contact export byte identities against source a07b82b7 passed');process.exit(0);
}
if(process.argv.includes("--industrial2-models")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;},prepare=require('./prepare-source-combat.cjs').prepareMedievalWeaponModels;
 for(const [suffix,options]of [['-medieval-models',{}],['-medieval-models-v2',{extended:true}],['-medieval-models-v3',{extended:true,heavy:true}],['-medieval-models-v4',{extended:true,heavy:true,weapon41:true}],['-industrial-models',{extended:true,heavy:true,weapon41:true,industrial:true}]])eq(prepare({...options,write:false,quiet:true}).bytes.equals(read('native-prototype/bin/world-assets/shared-source-combat'+suffix+'.bin')),true);
 const r=prepare({extended:true,heavy:true,weapon41:true,industrial:true,weapon51:true,write:false,quiet:true});eq([r.programs[7].selector,r.programs[7].flags,r.programs[7].frames.length],[0x3010,14,7]);eq(r.programs[7].frames,Array.from({length:7},(_,i)=>[i===6?442:442+i,1]));eq(r.parts.slice(40).map(p=>p.modelId),Array.from({length:6},(_,i)=>442+i));eq([r.bytes.toString('ascii',0,4),r.bytes.readUInt32LE(4),r.bytes.readUInt32LE(8),r.bytes.readUInt32LE(12),r.bytes.readUInt32LE(16),r.bytes.length-r.meshes.length],['TNMW',6,8,46,147,1884]);console.log(checks+' original weapon51 model program and unchanged V1-V5 catalogue checks passed; bytes='+r.bytes.length);process.exit(0);
}
if(process.argv.includes("--industrial1-models")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;},prepare=require('./prepare-source-combat.cjs').prepareMedievalWeaponModels;for(const [suffix,options]of [['',{}],['-v2',{extended:true}],['-v3',{extended:true,heavy:true}],['-v4',{extended:true,heavy:true,weapon41:true}]])eq(prepare({...options,write:false,quiet:true}).bytes.equals(read('native-prototype/bin/world-assets/shared-source-combat-medieval-models'+suffix+'.bin')),true);
 const r=prepare({extended:true,heavy:true,weapon41:true,industrial:true,write:false,quiet:true});eq(r.programs.slice(5).map(p=>[p.selector,p.flags,p.frames.length]),[[0x300e,10,5],[0x300f,16,8]]);eq(r.programs[5].frames,Array.from({length:5},(_,i)=>[452+i,1]));eq(r.programs[6].frames,Array.from({length:8},(_,i)=>[i===7?457:457+i,3]));eq(r.parts.slice(28).map(p=>p.modelId),Array.from({length:12},(_,i)=>452+i));eq([r.bytes.toString('ascii',0,4),r.bytes.readUInt32LE(4),r.bytes.readUInt32LE(8),r.bytes.readUInt32LE(12),r.bytes.readUInt32LE(16),r.bytes.length-r.meshes.length,r.bytes.length],['TNMW',5,7,40,140,1788,326800]);console.log(checks+' original Industrial54/55 model programs and unchanged MedievalV1-V4 checks passed');process.exit(0);
}
if(process.argv.includes("--medieval6-models")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};const {prepareMedievalWeaponModels}=require('./prepare-source-combat.cjs');
 for(const [suffix,options] of [['',{}],['-v2',{extended:true}],['-v3',{extended:true,heavy:true}]]){const generated=prepareMedievalWeaponModels({...options,write:false,quiet:true});eq(generated.bytes.equals(read('native-prototype/bin/world-assets/shared-source-combat-medieval-models'+suffix+'.bin')),true);}
 const r=prepareMedievalWeaponModels({extended:true,heavy:true,weapon41:true,write:false,quiet:true});eq(r.programs.map(p=>[p.selector,p.flags,p.frames.length]),[[0x200e,62,31],[0x2012,10,5],[0x200f,14,7],[0x2011,14,7],[0x2013,154,77]]);eq(r.programs[4].frames,Array.from({length:77},(_,i)=>[i===0?321:322+(i-1)%4,1]));eq(r.parts.map(p=>p.modelId),Array.from({length:28},(_,i)=>298+i));eq([r.bytes.toString('ascii',0,4),r.bytes.readUInt32LE(4),r.bytes.readUInt32LE(16),r.bytes.length-r.meshes.length,r.bytes.length],['TNMW',4,127,1608,233856]);
 console.log(checks+' original Medieval weapon41 model catalogue and byte-identical V1-V3 checks passed');process.exit(0);
}
if(process.argv.includes("--medieval4")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};const r=require("./prepare-level.cjs").prepareLevelFoundation({level:"L:9",write:false,quiet:true}),source=r.pack.source;
 eq([source.def.index,source.def.campaign,source.def.mission,source.def.text],[9,1,3,"33:9"]);eq(r.summary,{level:"L:9",entities:111,parts:49,contacts:591,gates:0,actors:150,missionRecords:118,messages:7,playable:false});eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[26,12,true]);
 for(const item of source.mission.named){const binding=source.mission.bindings.named[item.reference].binding;eq(binding.runtime,item.entity);eq(binding.source>=-1,true);}
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,10);for(const item of switches)eq([item.era,item.modelId,item.sprite],[1,223,2]);eq(r.contact.report.missingObstacleRecords,0);
 const production=prepareFactory({level:"L:9",write:false,quiet:true,source});eq(production.factories.length,1);const definition=source.entities.find(e=>e.role===5),raw=Buffer.from(source.scene.objectGroups.groups.find(g=>g.reader===definition.reader).records.find(r=>r.offset===definition.offset).bytes,"hex");eq([definition.owner,definition.subtype],[0,1]);for(let index=0;index<definition.productionCount;++index)eq(production.factories[0].orders[index],Array.from(raw.subarray(32+index*4,36+index*4)));eq(production.factories[0].orders.length,definition.productionCount);
 eq([...new Set(source.mission.catalog.templates.flatMap(t=>t.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[16,18,20,32,34,36,38,39]);eq(source.players[0],{owner:0,era:1,control:0,color:0,team:0});
 const tilted=source.entities.find(e=>e.role===6&&e.angles[2]!==0);eq([tilted.kind,tilted.subtype,...tilted.angles],[1,2,0,0,15]);const binding=r.contact.report.obstacleBindings.findIndex(b=>b[0]===1&&b[1]===source.entities.indexOf(tilted));eq(binding>=0,true);eq(r.contact.report.obstacles[binding].yaw,0);
 console.log(checks+" actual Medieval4 original assets,contacts,named identity,production and template checks passed; data foundation only");process.exit(0);
}
if(process.argv.includes("--medieval5")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};const r=require("./prepare-level.cjs").prepareLevelFoundation({level:"L:10",write:false,quiet:true}),source=r.pack.source;
 eq([source.def.index,source.def.campaign,source.def.mission,source.def.text],[10,1,4,"33:10"]);eq(r.summary,{level:"L:10",entities:120,parts:54,contacts:527,gates:4,actors:147,missionRecords:126,messages:7,playable:false});eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[26,13,true]);
 for(const item of source.mission.named){const binding=source.mission.bindings.named[item.reference].binding;eq(binding.runtime,item.entity);eq(binding.source>=-1,true);}
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,8);for(const item of switches)eq([item.era,item.modelId,item.sprite],[1,223,2]);eq(r.contact.report.missingObstacleRecords,0);
 const production=prepareFactory({level:"L:10",write:false,quiet:true,source});eq(production.factories.length,1);const definition=source.entities.find(e=>e.role===5),raw=Buffer.from(source.scene.objectGroups.groups.find(g=>g.reader===definition.reader).records.find(r=>r.offset===definition.offset).bytes,"hex");eq([definition.owner,definition.subtype],[0,1]);for(let index=0;index<definition.productionCount;++index)eq(production.factories[0].orders[index],Array.from(raw.subarray(32+index*4,36+index*4)));eq(production.factories[0].orders.length,definition.productionCount);
 eq([...new Set(source.mission.catalog.templates.flatMap(t=>t.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[18,21,22,34,36,37,38,39]);eq(source.players[0],{owner:0,era:1,control:0,color:0,team:0});
 console.log(checks+" actual Medieval5 original assets,contacts,named identity,production and template checks passed; data foundation only");process.exit(0);
}
if(process.argv.includes("--medieval6")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};const r=require("./prepare-level.cjs").prepareLevelFoundation({level:"L:11",write:false,quiet:true}),source=r.pack.source;
 eq([source.def.index,source.def.campaign,source.def.mission,source.def.text],[11,1,5,"33:11"]);eq(r.summary,{level:"L:11",entities:161,parts:89,contacts:672,gates:13,actors:319,missionRecords:154,messages:8,playable:false});eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[51,21,true]);
 for(const item of source.mission.named){const binding=source.mission.bindings.named[item.reference].binding;eq(binding.runtime,item.entity);eq(binding.source>=-1,true);}
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,17);eq([...new Set(switches.map(e=>e.era))],[1,4]);for(const item of switches)eq([item.modelId,item.sprite],item.era===1?[223,2]:[895,4]);eq(r.contact.report.missingObstacleRecords,0);
 const production=prepareFactory({level:"L:11",write:false,quiet:true,source});eq(production.factories.length,1);const definition=source.entities.find(e=>e.role===5),raw=Buffer.from(source.scene.objectGroups.groups.find(g=>g.reader===definition.reader).records.find(r=>r.offset===definition.offset).bytes,"hex");eq([definition.owner,definition.subtype],[0,1]);for(let index=0;index<definition.productionCount;++index)eq(production.factories[0].orders[index],Array.from(raw.subarray(32+index*4,36+index*4)));eq(production.factories[0].orders.length,definition.productionCount);
 eq([...new Set(source.mission.catalog.templates.flatMap(t=>t.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[20,22,27,32,34,36,37,38,39,41]);eq(source.players[0],{owner:0,era:1,control:0,color:0,team:0});
 eq(source.players[1],{owner:1,era:2,control:2,color:1,team:1});eq([...new Set(source.entities.filter(e=>(e.role===1||e.role===3)&&e.kind===2).map(e=>e.subtype))].sort((a,b)=>a-b),[16,18,20,21,22,34,36,39,41,64,68]);eq(source.mission.triggers.records.filter(r=>r.conditions.some(c=>c.opcode===65)).map(r=>r.index),[97,98,99]);eq(source.mission.triggers.records.filter(r=>r.conditions.some(c=>c.opcode===78)).map(r=>r.index),[11,12]);
 console.log(checks+" actual Medieval6 original assets,contacts,named identity,production and template checks passed; data foundation only");process.exit(0);
}
if(process.argv.includes("--medieval3")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};const r=require("./prepare-level.cjs").prepareLevelFoundation({level:"L:8",write:false,quiet:true}),source=r.pack.source;
 eq([source.def.index,source.def.campaign,source.def.mission,source.def.text],[8,1,2,"33:8"]);eq(r.summary,{level:"L:8",entities:141,parts:60,contacts:578,gates:0,actors:148,missionRecords:117,messages:7,playable:false});eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[27,23,true]);
 for(const item of source.mission.named){const binding=source.mission.bindings.named[item.reference].binding;eq(binding.runtime,item.entity);eq(binding.source>=-1,true);}
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,9);for(const item of switches)eq([item.era,item.modelId,item.sprite],[1,223,2]);eq(r.contact.report.missingObstacleRecords,0);
 const production=prepareFactory({level:"L:8",write:false,quiet:true,source});eq(production.factories.length,1);const definition=source.entities.find(e=>e.role===5),raw=Buffer.from(source.scene.objectGroups.groups.find(g=>g.reader===definition.reader).records.find(r=>r.offset===definition.offset).bytes,"hex");eq([definition.owner,definition.subtype],[0,1]);for(let index=0;index<definition.productionCount;++index)eq(production.factories[0].orders[index],Array.from(raw.subarray(32+index*4,36+index*4)));eq(production.factories[0].orders.length,definition.productionCount);
 eq([...new Set(source.mission.catalog.templates.flatMap(t=>t.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[16,18,21,32,34,36,38]);eq(source.players[0],{owner:0,era:1,control:0,color:0,team:0});
 console.log(checks+" actual Medieval3 original assets,contacts,named identity,production and template checks passed; data foundation only");process.exit(0);
}
if(process.argv.includes("--medieval2")){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};const r=require("./prepare-level.cjs").prepareLevelFoundation({level:"L:7",write:false,quiet:true}),source=r.pack.source;
 eq([source.def.index,source.def.campaign,source.def.mission,source.def.text],[7,1,1,"33:7"]);eq(r.summary,{level:"L:7",entities:128,parts:59,contacts:510,gates:0,actors:134,missionRecords:117,messages:7,playable:false});eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[32,22,true]);
 for(const item of source.mission.named){const binding=source.mission.bindings.named[item.reference].binding;eq(binding.runtime,item.entity);eq(binding.source>=-1,true);}
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,8);for(const item of switches)eq([item.era,item.modelId,item.sprite],[1,223,2]);eq(r.contact.report.missingObstacleRecords,0);
 const production=prepareFactory({level:"L:7",write:false,quiet:true,source});eq(production.factories.length,1);const definition=source.entities.find(e=>e.role===5),raw=Buffer.from(source.scene.objectGroups.groups.find(g=>g.reader===definition.reader).records.find(r=>r.offset===definition.offset).bytes,"hex");eq([definition.owner,definition.subtype],[0,1]);for(let index=0;index<definition.productionCount;++index)eq(production.factories[0].orders[index],Array.from(raw.subarray(32+index*4,36+index*4)));eq(production.factories[0].orders.length,definition.productionCount);
 eq([...new Set(source.mission.catalog.templates.flatMap(t=>t.parts.filter(p=>p.kind===2).map(p=>p.subtype)))].sort((a,b)=>a-b),[16,18,21,32,34,36]);eq(source.players[0],{owner:0,era:1,control:0,color:0,team:0});
 console.log(checks+" actual Medieval2 original assets,contacts,named identity,production and template checks passed; data foundation only");process.exit(0);
}
if(process.argv.includes('--medieval1')){
 let checks=0;const eq=(a,b)=>{assert.deepEqual(a,b);++checks;};
 const {prepareLevelFoundation,prepareSwitchArtwork}=require('./prepare-level.cjs'),r=prepareLevelFoundation({level:'L:6',write:false,quiet:true}),source=r.pack.source;
 eq([source.def.index,source.def.campaign,source.def.mission,source.def.text],[6,1,0,'33:6']);
 eq(r.summary,{level:'L:6',entities:132,parts:69,contacts:615,gates:1,actors:194,missionRecords:118,messages:7,playable:false});
 eq([source.mission.named.length,source.mission.catalog.templates.length,source.mission.bindings.complete],[24,13,true]);
 const factory=source.entities.findIndex(e=>e.role===5),definition=source.entities[factory];eq([definition.owner,definition.subtype,definition.productionFlags,definition.productionCount],[0,1,1,54]);
 eq(r.pack.entities.filter(e=>e.role===7&&e.parent===factory).map(e=>e.modelId),[215,214]);eq(r.pack.entities.filter(e=>e.role===8).map(e=>e.modelId),[216]);
 const contacts=r.contact.report.obstacleBindings.flatMap((binding,index)=>binding[1]===factory&&[1,3].includes(binding[0])?[{binding,obstacle:r.contact.report.obstacles[index]}]:[]);eq(contacts.map(c=>c.binding[3]),[215,216]);
 const archive=require('../extract_tankdata_fallback.cjs'),data=read('game/data/tankdata.bin'),entries=archive.parse(data).entries,massEntry=entries.find(e=>e.selector==='4:0'),mass=data.subarray(massEntry.offset,massEntry.offset+massEntry.size);eq(contacts[1].obstacle.mass,mass.readInt32LE(216*4));eq(contacts[0].obstacle.mass,mass.readInt32LE(981*4));
 const switches=r.pack.entities.filter(e=>e.role===11);eq(switches.length,9);for(const item of switches)eq([item.era,item.modelId,item.sprite],[1,223,2]);
 const art=prepareSwitchArtwork({style:1,write:false,quiet:true}),sprites=require('../scripts/scene-sprites.cjs');eq([art.timing.sequence,art.timing.first,art.timing.frames,art.timing.frameTicks,art.timing.loop],[85,609,2,3,true]);eq(art.sprites.map(s=>[s.width,s.height]),[[62,32],[62,32],[62,32]]);
 const exe=read('game/tanktics.exe'),aliases=sprites.spriteAliases(exe),tableEntry=entries.find(e=>e.selector==='21:0'),table=sprites.parseSpriteTable(data.subarray(tableEntry.offset,tableEntry.offset+tableEntry.size));eq(aliases[223],190);eq([table[190].page,table[190].x,table[190].y,table[190].width,table[190].height],[4,62,0,62,32]);
 const production=prepareFactory({level:'L:6',write:false,quiet:true,source});eq(production.factories.length,1);const raw=Buffer.from(source.scene.objectGroups.groups.find(g=>g.reader===definition.reader).records.find(r=>r.offset===definition.offset).bytes,'hex');for(let i=0;i<54;++i)eq(production.factories[0].orders[i],Array.from(raw.subarray(32+i*4,36+i*4)));eq(production.definitions.filter(d=>d.type===0&&d.kind===2).map(d=>d.variant),[16,21]);eq(r.contact.report.missingObstacleRecords,0);
 const carrier=require('./prepare-crane.cjs').prepareMedievalCrane({write:false,quiet:true});eq(carrier.parts.map(p=>p.modelId),Array.from({length:14},(_,i)=>200+i));eq([carrier.program.selector,carrier.program.flags,carrier.program.frames.length],[4096,27,13]);eq(carrier.bytes.readInt32LE(28),200);eq(carrier.rigBytes.readInt32LE(8),mass.readInt32LE(200*4));eq(carrier.bounds,[-27136,26880,-50176,0,-6656,5888]);eq(carrier.birdBytes.readUInt32LE(8),14);eq(source.players[0],{owner:0,era:1,control:0,color:0,team:0});
 const models=require('./prepare-source-combat.cjs').prepareMedievalWeaponModels({write:false,quiet:true});eq(models.programs.map(p=>[p.selector,p.flags,p.frames.length]),[[0x200e,62,31],[0x2012,10,5]]);eq(models.parts.map(p=>p.modelId),[298,299,300,301,302,303,304,305]);eq([models.bytes.toString('ascii',0,4),models.bytes.readUInt32LE(12),models.bytes.readUInt32LE(16),models.bytes.length-models.meshes.length],['TNMW',8,36,480]);
 console.log(checks+' actual Medieval1 original assets, contact, actor identity, production, switch and carrier-asset checks passed; test-only foundation');process.exit(0);
}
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
