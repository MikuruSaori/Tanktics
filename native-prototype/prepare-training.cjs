'use strict';
const fs=require('fs'),path=require('path'),archive=require('../extract_tankdata_fallback.cjs');
const {program,verifyHandlers}=require('../scripts/training-triggers.cjs');
const {parseTextTable}=require('../scripts/inspect-mission-briefing.cjs');
function prepareTraining(){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
 verifyHandlers(fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')));
 const p=program(data),entry=archive.parse(data).entries.find(e=>e.selector==='33:24');
 const strings=parseTextTable(data.subarray(entry.offset,entry.offset+entry.size)).strings;
 const chunks=[Buffer.from('TNTR')];const word=n=>{const b=Buffer.alloc(4);b.writeInt32LE(n);chunks.push(b);};
 word(1);word(p.records.length);word(strings.length);
 for(const r of p.records){word(r.mode);for(const list of [r.conditions,r.yes,r.no]){word(list.length);for(const c of list){word(c.opcode);word(c.inverted?1:0);word(c.args.length);for(const a of c.args)word(a.value);}}}
 for(const s of strings){const b=Buffer.from(s.text,'utf8');word(b.length);chunks.push(b);}
 const bytes=Buffer.concat(chunks);fs.writeFileSync(path.join(__dirname,'world-assets/training1-triggers.bin'),bytes);
 console.log(JSON.stringify({trainingTriggers:p.records.length,messages:strings.length,bytes:bytes.length}));return bytes;
}
// Source mission text remains a separate companion so version4 mission/legacy
// Training caches retain their exact layouts and original payloads.
function prepareMissionText({level='L:0',write=true,quiet=false}={}){
 const assert=require('assert'),data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),{sha}=require('../decode_graphics.cjs');assert.equal(sha(data),require('../scripts/inspect-world-terrain.cjs').ARCHIVE_SHA);const def=require('./original-level.cjs').definition(level),entry=archive.parse(data).entries.find(e=>e.selector===def.text);assert(entry,'Missing original mission text table');const strings=parseTextTable(data.subarray(entry.offset,entry.offset+entry.size)).strings.map(s=>s.text),chunks=[];
 for(const text of strings){assert(!/[^\x09\x0a\x0d\x20-\x7e]/.test(text),'Unsupported original mission text glyph encoding');const bytes=Buffer.from(text,'ascii'),length=Buffer.alloc(4);assert(bytes.length<=16384);length.writeUInt32LE(bytes.length);chunks.push(length,bytes);}const header=Buffer.alloc(20),total=20+chunks.reduce((n,b)=>n+b.length,0);header.write('TNMT');[1,def.index,strings.length,total].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));const bytes=Buffer.concat([header,...chunks]);assert(bytes.length<=1024*1024);if(write){fs.mkdirSync(path.join(__dirname,'world-assets'),{recursive:true});fs.writeFileSync(path.join(__dirname,'world-assets',def.name+'-mission-text.bin'),bytes);}if(!quiet)console.log(JSON.stringify({level,messages:strings.length,bytes:bytes.length,sha256:sha(bytes)}));return {bytes,strings,def};
}
if(require.main===module)(process.argv.includes('--mission-text')?prepareMissionText({level:process.argv[2]||'L:0'}):prepareTraining());module.exports={prepareTraining,prepareMissionText};
