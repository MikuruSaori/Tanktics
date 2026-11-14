'use strict';
// Authored semantic adapter over the retained version-14 group readers.
const assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs');
const {inspect}=require('../scripts/inspect-scene-models.cjs');
const {parseTerrain}=require('../scripts/inspect-world-terrain.cjs');
const {parseWater}=require('./world-water.cjs');
const definitions={ 'L:1':{index:1,campaign:0,mission:1,name:'stoneage2',text:'33:1'},'L:2':{index:2,campaign:0,mission:2,name:'stoneage3',text:'33:2'},'L:3':{index:3,campaign:0,mission:3,name:'stoneage4',text:'33:3'},'L:4':{index:4,campaign:0,mission:4,name:'stoneage5',text:'33:4'},'L:5':{index:5,campaign:0,mission:5,name:'stoneage6',text:'33:5'},'L:0':{index:0,campaign:0,mission:0,name:'stoneage1',text:'33:0'},'L:24':{index:24,campaign:4,mission:0,name:'training1',text:'33:24'},'L:25':{index:25,campaign:4,mission:1,name:'training2',text:'33:25'},'L:26':{index:26,campaign:4,mission:2,name:'training3',text:'33:26'},'L:27':{index:27,campaign:4,mission:3,name:'training4',text:'33:27'},'L:28':{index:28,campaign:4,mission:4,name:'training5',text:'33:28'},'L:29':{index:29,campaign:4,mission:5,name:'training6',text:'33:29'},'L:30':{index:30,campaign:4,mission:6,name:'training7',text:'33:30'},'L:31':{index:31,campaign:4,mission:7,name:'training8',text:'33:31'} };
// Original campaign index6 is Medieval mission1 (33:6 is its text table).
definitions['L:6']={index:6,campaign:1,mission:0,name:'medieval1',text:'33:6'};
definitions['L:7']={index:7,campaign:1,mission:1,name:'medieval2',text:'33:7'};
definitions['L:8']={index:8,campaign:1,mission:2,name:'medieval3',text:'33:8'};
definitions['L:9']={index:9,campaign:1,mission:3,name:'medieval4',text:'33:9'};
definitions['L:10']={index:10,campaign:1,mission:4,name:'medieval5',text:'33:10'};
definitions['L:11']={index:11,campaign:1,mission:5,name:'medieval6',text:'33:11'};
definitions['L:12']={index:12,campaign:2,mission:0,name:'industrial1',text:'33:12'};
definitions['L:13']={index:13,campaign:2,mission:1,name:'industrial2',text:'33:13'};
definitions['L:14']={index:14,campaign:2,mission:2,name:'industrial3',text:'33:14'};
definitions['L:15']={index:15,campaign:2,mission:3,name:'industrial4',text:'33:15'};
definitions['L:16']={index:16,campaign:2,mission:4,name:'industrial5',text:'33:16'};
definitions['L:17']={index:17,campaign:2,mission:5,name:'industrial6',text:'33:17'};
definitions['L:18']={index:18,campaign:3,mission:0,name:'future1',text:'33:18'};
definitions['L:19']={index:19,campaign:3,mission:1,name:'future2',text:'33:19'};
definitions['L:20']={index:20,campaign:3,mission:2,name:'future3',text:'33:20'};
definitions['L:21']={index:21,campaign:3,mission:3,name:'future4',text:'33:21'};
definitions['L:22']={index:22,campaign:3,mission:4,name:'future5',text:'33:22'};
// Archive level identifier23 and native campaign3 slot5; retain its own text33:23.
definitions['L:23']={index:23,campaign:3,mission:5,name:'future6',text:'33:23'};
// Original Time Trial slot0 is archive level32 and text table33:32.
definitions['L:32']={index:32,campaign:5,mission:0,name:'timetrial1',text:'33:32'};
// Original Time Trial slot1 is archive33, with its own text table33:33.
definitions['L:33']={index:33,campaign:5,mission:1,name:'timetrial2',text:'33:33'};
// Original third time trial: twelve sheep, one boulder and its own45-second script.
definitions['L:34']={index:34,campaign:5,mission:2,name:'timetrial3',text:'33:34'};
// Original fourth time trial sorts the named objects into their authored areas.
definitions['L:35']={index:35,campaign:5,mission:3,name:'timetrial4',text:'33:35'};
// Original fifth time trial: four-minute combat and resource course.
definitions['L:36']={index:36,campaign:5,mission:4,name:'timetrial5',text:'33:36'};
// Original sixth time trial: sheep against eight tanks within90seconds.
definitions['L:37']={index:37,campaign:5,mission:5,name:'timetrial6',text:'33:37'};
// Original seventh time trial: resource switches and timed factory defense.
definitions['L:38']={index:38,campaign:5,mission:6,name:'timetrial7',text:'33:38'};
// Original eighth time trial: deliver four resource blocks to central switches.
definitions['L:39']={index:39,campaign:5,mission:7,name:'timetrial8',text:'33:39'};
function definition(level){assert(Object.hasOwn(definitions,level),'Unsupported original level');return {...definitions[level],level};}
function transform(b,p,o){return {position:[0,1,2].map(i=>b.readInt32LE(p+i*4)),mode:b.readUInt32LE(o),angles:[4,6,8].map(i=>b.readInt16LE(o+i))};}
//431780 ->4b7c00/4b7c40: count byte, then member-count byte and
// little-endian words whose high byte is component kind and low byte subtype.
function parseTankTemplates(b,start){assert(Buffer.isBuffer(b)&&Number.isInteger(start)&&start>=0&&start<b.length,'Invalid tank template catalog offset');let p=start;const count=b[p++];assert(count<=64,'Tank template catalog exceeds native64 slots');const templates=[];for(let index=0;index<count;index++){assert(p<b.length,'Truncated tank template count');const offset=p,members=b[p++];assert(members<=10,'Tank template exceeds native ten-component buffer');assert(members*2<=b.length-p,'Truncated tank template members');const parts=[];for(let member=0;member<members;member++){const word=b.readUInt16LE(p);p+=2;const kind=word>>>8,subtype=word&255;assert(kind<=3,'Unsupported tank template component kind');parts.push({kind,subtype});}templates.push({index,offset,parts});}return {offset:start,end:p,templates};}
// Parse source mission data without interpreting unknown predicates or equating
// saved runtime object references with the port's semantic entity indices.
function parseMission(b,start){
 assert(Buffer.isBuffer(b)&&Number.isInteger(start)&&start>=0&&start+4<=b.length,'Invalid mission section');const count=b.readUInt32LE(start);assert(count<=1024&&count*44<=b.length-start-4,'Truncated named-object table');
 const named=Array.from({length:count},(_,reference)=>{const p=start+4+reference*44,bytes=b.subarray(p,p+40),end=bytes.indexOf(0),text=bytes.subarray(0,end<0?40:end);assert([...text].every(c=>c>=32&&c<=126),'Invalid named-object text');return {reference,name:text.toString('ascii'),entity:b.readUInt32LE(p+40)};});
 const tableEnd=start+4+count*44,catalog=parseTankTemplates(b,tableEnd);const {parseTriggers}=require('../scripts/inspect-starting-camera.cjs');
 const triggers=parseTriggers(b,catalog.end);return {offset:start,named,tableEnd,catalog,triggers};
}
// Reproduce the recovered successful startup allocation prefix (42fe00).
// Stop before an unsupported constructor; never shift later identities by guess.
function missionBindings(source){
 const objects=[],groups=source.scene.objectGroups.groups,group=id=>groups.find(g=>g.reader===id),byOffset=(offset,role)=>source.entities.findIndex(e=>e.offset===offset&&e.role===role);
 const add=(type,reader,record,entity,subobject='')=>objects.push({runtime:objects.length,type,reader,offset:record.offset,source:entity,subobject});
 const finish=reason=>({objects,covered:objects.length,complete:false,reason,named:source.mission.named.map(n=>({reference:n.reference,binding:objects[n.entity]||null}))});
 for(const r of group('0x436ab0').records){const id=byOffset(r.offset,1);if(id<0)return finish('Unsupported independent component');add('component','0x436ab0',r,id);}
 for(const r of group('0x436b60').records){const id=byOffset(r.offset,9),e=source.entities[id];if(!e||![0,4].includes(e.subtype))return finish('Unsupported resource allocation');add('resource','0x436b60',r,id);}
 for(const r of group('0x436c10').records){const id=byOffset(r.offset,4);if(id<0)return finish('Unsupported carrier');add('carrier','0x436c10',r,id,'wrapper');add('carrier','0x436c10',r,id,'bird');objects.push(null); //477000 calls485590: move the free head after slot511; it remains available.
  add('carrier','0x436c10',r,id,'magnet');}
 if(group('0x436cc0').count)return finish('Earlier compound constructor requires allocation coverage');
 for(const r of group('0x436e00').records){const id=byOffset(r.offset,2);if(id<0)return finish('Unsupported tank wrapper');add('tank','0x436e00',r,id);const members=source.entities.map((e,i)=>({e,i})).filter(x=>x.e.role===3&&x.e.parent===id);if(members.length!==source.entities[id].memberCount)return finish('Missing tank member identities');for(const {e,i} of members)add('component','0x436eb0',{offset:e.offset},i);}
 for(const r of group('0x436f60').records)add('powerup','0x436f60',r,-1);
 for(const r of group('0x437180').records)for(const subobject of ['wrapper','post1','post2','leaf1','leaf2'])add('object','0x437180',r,-1,subobject);
 for(const r of group('0x437230').records)add('object','0x437230',r,-1);
 for(const r of group('0x4372e0').records){const id=byOffset(r.offset,11);if(id<0)return finish('Missing switch source identity');add('object','0x4372e0',r,id);}
 //4305b0 dispatches the serialized50 record to4a1710: one class1 actor.
 for(const r of group('0x437390').records){const id=byOffset(r.offset,13);if(id<0||source.entities[id].subtype!==50)return finish('Unsupported miscellaneous actor allocation');add('projectile','0x437390',r,id);}
 for(const r of group('0x4370d0').records){const id=byOffset(r.offset,10);if(id<0)return finish('Missing crate source identity');add('object','0x4370d0',r,id);}
 for(const reader of ['0x436d80','0x436dc0'])for(const r of group(reader).records){const id=byOffset(r.offset,5);if(id<0)return finish('Missing factory source identity');for(const subobject of ['intake','base','satellite','wrapper'])add('object',reader,r,id,subobject);}
 for(const r of group('0x437480').records){const id=byOffset(r.offset,6);if(id<0)return finish('Missing receiver source identity');if(source.entities[id].kind===0)add('object','0x437480',r,id);else for(const subobject of ['base','core','shell','wrapper'])add('object','0x437480',r,id,subobject);}
 //430a60 ->409ad0 allocates root34 then children35,36,37.409540 only draws RNG.
 for(const r of group('0x4374c0').records){const id=byOffset(r.offset,14);if(id<0)return finish('Missing finale compound source identity');for(const subobject of ['wrapper','base','middle','top'])add('object','0x4374c0',r,id,subobject);}
 if(group('0x437590').count)return finish('Later mission protection allocations require coverage');
 const out=finish('Recovered supported startup constructors');out.complete=true;return out;
}
function decodeLevel(data,level,inventory=inspect(data)){
 const def=definition(level),entry=archive.parse(data).entries.find(e=>e.selector===level);assert(entry,'Missing level');
 const b=data.subarray(entry.offset,entry.offset+entry.size),terrain=parseTerrain(b),water=parseWater(b,terrain),scene=inventory.levels.find(s=>s.selector===level);
 const groups=scene.objectGroups.groups,records=id=>groups.find(g=>g.reader===id).records,entities=[];
 const add=(r,role,fields)=>{const e={role,parent:-1,owner:-2,modelId:-1,flags:0,state:0,kind:-1,subtype:-1,...fields,offset:r.offset};entities.push(e);return entities.length-1;};
 const part=(r,parent=-1)=>{const v=Buffer.from(r.bytes,'hex'),kind=v[32],subtype=v[33];assert(kind<=3,'Unsupported part kind');return add(r,parent<0?1:3,{...transform(v,8,20),flags:v.readUInt32LE(0),state:v[4],kind,subtype,parent,owner:kind===3?subtype:-1});};
 for(const r of records('0x436ab0'))part(r);
 // 0x4301f0 consumes a sequential member stream, attaches each via 0x4897e0,
 // then applies the ROOT transform. Member saved transforms are retained only.
 const members=records('0x436eb0');let cursor=0;
 for(const r of records('0x436e00')){const v=Buffer.from(r.bytes,'hex'),count=v[33];assert(count>0&&count<=10&&cursor+count<=members.length,'Invalid tank member span');
  const id=add(r,2,{...transform(v,8,20),flags:v.readUInt32LE(0),memberCount:count});
  for(let i=0;i<count;i++){const child=part(members[cursor++],id);if(entities[child].kind===3)entities[id].owner=entities[child].owner;}
 }
 assert.equal(cursor,members.length,'Unconsumed tank members');
 // 0x4300e0 -> 0x477000, one carrier rig per record; not a tank part.
 for(const r of records('0x436c10')){const v=Buffer.from(r.bytes,'hex');add(r,4,{...transform(v,0,12),owner:v[25]});}
 // 0x430820 -> 0x43cc30: owner byte0, era byte1, production list count byte2.
 for(const reader of ['0x436cc0','0x436d80','0x436dc0'])for(const r of records(reader)){const v=Buffer.from(r.bytes,'hex'),p=reader==='0x436cc0'?12:8,o=reader==='0x436cc0'?24:20;
  assert(v[2]<=128&&32+v[2]*4<=v.length,'Invalid original production queue');
  add(r,5,{...transform(v,p,o),owner:v[0],subtype:v[1],productionCount:v[2],productionFlags:v[3],productionEntries:Array.from({length:v[2]},(_,i)=>Array.from(v.subarray(32+i*4,36+i*4))),reader});}
 // 0x430990 branches to single class17 or compound classes31/32/33.
 // Their receiver identity is inferred from the mission/layout, not proven here.
 for(const r of records('0x437480')){const v=Buffer.from(r.bytes,'hex');add(r,6,{...transform(v,0,12),owner:-1,kind:v[24],subtype:v[26],state:v[25]});}
 // 0x42ff50 -> 0x488d40/0x488f80: resource family0; subtype0 boulders, 4 sheep.
 // Family1 is unsupported by the recovered shipped loader; do not substitute.
 const undecodedResources=[];
 for(const r of records('0x436b60')){const v=Buffer.from(r.bytes,'hex');if(v[28]!==0){undecodedResources.push(r);continue;}add(r,9,{...transform(v,4,16),flags:v.readUInt32LE(0),state:v.readUInt16LE(30),kind:9,subtype:v[29],owner:-1,identity:v[29]===0?'boulder':v[29]===4?'sheep':'resource'});}
 // 0x430670 -> 0x488e70 -> 0x480930, class28 wooden crates (model691).
 for(const r of records('0x4370d0')){const v=Buffer.from(r.bytes,'hex');add(r,10,{...transform(v,4,16),flags:v.readUInt32LE(0),kind:28,subtype:v[28],owner:-1,identity:'crate'});}
 // 0x4304f0 creates switches OFF, then copies flags and the serialized timer.
 for(const r of records('0x4372e0')){const v=Buffer.from(r.bytes,'hex');add(r,11,{...transform(v,4,16),flags:v.readUInt32LE(0),kind:25,subtype:v[29],state:0,era:v[28],timer:v.readUInt16LE(32),owner:-1});}
 //4305b0 reads flags,position,orientation then type byte29. Only the demonstrated
 //4a1710 owner-marked type50 startup is admitted;49/51 retain their unknown guard.
 const undecodedProjectiles=[];
 for(const r of records('0x437390')){const v=Buffer.from(r.bytes,'hex');if(v[29]!==50){undecodedProjectiles.push(r);continue;}add(r,13,{...transform(v,4,16),flags:v.readUInt32LE(0),kind:1,subtype:50,owner:v[28],state:1,identity:'loaded-projectile',reader:'0x437390'});}
 //430a60 places the409ad0 compound from position0/orientation12; wrapper has no mesh.
 for(const r of records('0x4374c0')){const v=Buffer.from(r.bytes,'hex');add(r,14,{...transform(v,0,12),kind:34,subtype:0,owner:-1,identity:'finale-compound',reader:'0x4374c0'});}
 const represented=new Set(['0x436ab0','0x436b60','0x436c10','0x436e00','0x436eb0','0x436cc0','0x436d80','0x436dc0','0x437480','0x437440','0x4370d0','0x4372e0','0x437390','0x4374c0']);
 const unresolved=groups.filter(g=>g.count&&!represented.has(g.reader)).map(g=>({reader:g.reader,count:g.count,stride:g.stride,records:g.records}));
 if(undecodedProjectiles.length)unresolved.push({reader:'0x437390',count:undecodedProjectiles.length,stride:32,records:undecodedProjectiles});
 if(undecodedResources.length)unresolved.push({reader:'0x436b60',count:undecodedResources.length,stride:32,records:undecodedResources});
 // Version14 0x4344b0 passes bytes36..39 to 0x4a0040, which stores era at+5.
 const players=Array.from({length:b[13]},(_,i)=>{const p=15+i*44;return {owner:i,era:b[p+36],control:b[p+37],color:b[p+38],team:b[p+39]};});
 const mission=parseMission(b,scene.objectGroups.end);
 const source={def,resourceProfile:b[0],terrain,water,scene,entities,unresolved,players,mission,playerRecords:Array.from({length:b[13]},(_,i)=>b.subarray(15+i*44,59+i*44).toString('hex'))};
 mission.bindings=missionBindings(source);return source;
}
module.exports={definition,decodeLevel,parseMission,parseTankTemplates,missionBindings};
