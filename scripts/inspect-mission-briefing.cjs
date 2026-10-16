'use strict';
// Read-only inspection of the owner's build. Generated reports/text remain local.
const fs=require('fs'),path=require('path'),assert=require('assert');
const archiveTools=require('../extract_tankdata_fallback.cjs'),graphics=require('../decode_graphics.cjs');
const root=path.dirname(__dirname);
const ARCHIVE_SHA='65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f';
const EXE_SHA='efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10';
const CAMPAIGNS=[{name:'Stoneage',count:6,base:0},{name:'Medieval',count:6,base:6},{name:'Modern',count:6,base:12},{name:'Future',count:6,base:18},{name:'Training',count:8,base:24},{name:'Time Trial',count:8,base:32}];
function missionIndex(campaign,level){assert(Number.isInteger(campaign)&&campaign>=0&&campaign<CAMPAIGNS.length,'Invalid campaign');const c=CAMPAIGNS[campaign];assert(Number.isInteger(level)&&level>=0&&level<c.count,'Invalid level');return c.base+level;}
function parseTextTable(b){
 assert(b.length>=8,'Truncated message header');const count=b.readUInt32LE(0),bytes=b.readUInt32LE(4);
 assert(count<=1024,'Message count exceeds original table capacity');assert.equal(bytes,b.length-8,'Message byte count mismatch');
 let p=8;const strings=[];
 for(let id=0;id<count;id++){assert(p+4<=b.length,'Truncated string length');const units=b.readUInt32LE(p);p+=4;assert(units<=(b.length-p)/2,'String exceeds message payload');const raw=b.subarray(p,p+units*2);strings.push({id,units,relativeOffset:p,sha256:graphics.sha(raw),text:raw.toString('utf16le').replace(/\0+$/,'')});p+=units*2;}
 assert.equal(p,b.length,'Trailing message bytes');return {count,payloadBytes:bytes,strings};
}
function inspect(data,exe){
 assert.equal(graphics.sha(data),ARCHIVE_SHA,'Unsupported archive');assert.equal(graphics.sha(exe),EXE_SHA,'Unsupported executable');
 const manifest=archiveTools.parse(data),screens=[];
 for(const e of manifest.entries.filter(e=>e.group===28)){
  const b=data.subarray(e.offset,e.offset+e.size);const record={resource:e.selector,offset:e.offset,bytes:e.size,sha256:e.sha256,widgets:[]};
  if(b.toString('ascii',0,4)==='FORM'){
   for(const n of graphics.chunks(b)[0].children.filter(n=>n.tag==='FEND'||n.tag==='NEND')){const ch=n.children||graphics.chunks(b,n.data_offset,n.end_exclusive),d=ch.find(c=>c.tag==='DATA');assert.equal(d.length,20);record.widgets.push({type:b.readUInt16BE(d.data_offset),id:b.readUInt16BE(d.data_offset+2)});}
   record.kind='CDAT';
  }else{assert(b.equals(Buffer.from('\r\n')),'Unknown non-CDAT screen');record.kind='CRLF placeholder';}
  screens.push(record);
 }
 const missions=[];
 for(let campaign=0;campaign<CAMPAIGNS.length;campaign++)for(let level=0;level<CAMPAIGNS[campaign].count;level++){
  const index=missionIndex(campaign,level),e=manifest.entries.find(e=>e.selector==='33:'+index);assert(e,'Missing mission text');
  const table=parseTextTable(data.subarray(e.offset,e.offset+e.size));
  missions.push({campaign,level,index,campaignName:CAMPAIGNS[campaign].name,resource:e.selector,offset:e.offset,bytes:e.size,sha256:e.sha256,...table});
 }
 const localization=require('../read_tankdata_localization.cjs').readLocalization(data,manifest);
 const briefingWidgets=screens.flatMap(s=>s.widgets.filter(w=>w.id>=81&&w.id<=90).map(w=>({resource:s.resource,...w})));
 return {archive_sha256:ARCHIVE_SHA,executable_sha256:EXE_SHA,screens,briefingWidgets,briefingLabels:localization.strings.filter(s=>s.id>=81&&s.id<=90),missions,limitations:['Static, build-specific asset and code research; no original runtime was observed.','Absent widgets and placeholder data alone do not prove every possible runtime path is unreachable.','Scenario text order is not sufficient to establish trigger timing, objective logic or display layout.']};
}
function main(){const report=inspect(fs.readFileSync(path.join(root,'game/data/tankdata.bin')),fs.readFileSync(path.join(root,'game/tanktics.exe'))),out=path.join(root,'native-prototype/briefing-research');fs.mkdirSync(out,{recursive:true});fs.writeFileSync(path.join(out,'mission-briefing-inventory.json'),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify({screens:report.screens.length,briefingSlot:report.screens.find(s=>s.resource==='28:7').kind,briefingWidgets:report.briefingWidgets.length,missionTables:report.missions.length,missionStrings:report.missions.reduce((n,m)=>n+m.count,0),trainingFirst:report.missions.find(m=>m.campaign===4&&m.level===0).resource,report:'native-prototype/briefing-research/mission-briefing-inventory.json'}));return report;}
if(require.main===module)main();
module.exports={parseTextTable,missionIndex,inspect,main,CAMPAIGNS};
