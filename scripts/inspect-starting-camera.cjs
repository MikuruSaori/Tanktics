'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {ARCHIVE_SHA,parseTerrain}=require('./inspect-world-terrain.cjs');
const {initialView}=require('../native-prototype/world-camera.cjs');
// Build-specific Training section boundary, verified against its declared extent.
const TRAINING_SHA='9d7fc96cea114ddb740dd73e503a361e3922d1c7e49017ae0dcfc84a94666c41',TRIGGERS=9747;
function parseTriggers(b,start){
 assert(Number.isInteger(start)&&start>=0&&start+8<=b.length,'Invalid trigger offset');let p=start;
 const u=()=>{assert(p+4<=b.length,'Truncated trigger data');const v=b.readUInt32LE(p);p+=4;return v;};
 const count=u(),bytes=u();assert(count>0&&count<=1024,'Unsupported trigger count');assert.equal(bytes,b.length-start,'Trigger block extent mismatch');
 function argument(){const type=u(),width=u(),extra=u(),value=u();assert(type>=1&&type<=7,'Invalid argument type');assert(type===2||width===4,'Invalid scalar width');assert(extra<=b.length-p,'Truncated argument annotation');p+=extra;return {type,width,value};}
 function commands(n){assert(n<=4,'Action count exceeds runtime capacity');return Array.from({length:n},()=>{const opcode=u(),argc=u();assert(opcode<=255&&argc<=8,'Invalid action/argument count');return {opcode,args:Array.from({length:argc},argument)};});}
 const records=[];
 for(let i=0;i<count;i++){
  const offset=p,id=u(),size=u(),unused=u(),conditions=u(),mode=u();assert(conditions<=3,'Condition count exceeds runtime capacity');
  const tests=Array.from({length:conditions},()=>{const inverted=u(),opcode=u(),argc=u();assert(opcode<=255&&argc<=8,'Invalid condition/argument count');return {inverted,opcode,args:Array.from({length:argc},argument)};});
  const yes=commands(u()),no=commands(u());assert.equal(p-offset,size+4,'Trigger record extent mismatch');records.push({index:i,id,offset,bytes:size+4,unused,mode,conditions:tests,yes,no});
 }
 assert.equal(p,b.length,'Trailing trigger bytes');return {offset:start,count,bytes,records};
}
function inspect(data){
 assert.equal(g.sha(data),ARCHIVE_SHA,'Unsupported archive');const e=archive.parse(data).entries.find(e=>e.selector==='L:24'),b=data.subarray(e.offset,e.offset+e.size);assert.equal(g.sha(b),TRAINING_SHA,'Unsupported Training level');
 const terrain=parseTerrain(b),triggers=parseTriggers(b,TRIGGERS);
 const cameraCommands=triggers.records.flatMap(r=>r.yes.filter(c=>[24,25,26].includes(c.opcode)).map(c=>({trigger:r.index,id:r.id,conditions:r.conditions,...c})));
 return {level:'L:24',levelSha256:TRAINING_SHA,setup:initialView(terrain.outer),triggers,cameraCommands,limitations:['Setup framing is separate from later dynamic player/object tracking.','Trigger data is decoded, not executed; a complete briefing/timing reconstruction is pending.','Trigger offset is pinned for this exact first Training level, not a general scenario parser.']};
}
function main(){const root=path.dirname(__dirname),report=inspect(fs.readFileSync(path.join(root,'game/data/tankdata.bin'))),dir=path.join(root,'native-prototype/world-research');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'starting-camera-inventory.json'),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify({setup:report.setup,triggers:report.triggers.count,cameraCommands:report.cameraCommands.length,report:'native-prototype/world-research/starting-camera-inventory.json'}));return report;}
if(require.main===module)main();
module.exports={parseTriggers,inspect,main,TRIGGERS};
