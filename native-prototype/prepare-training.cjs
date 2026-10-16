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
if(require.main===module)prepareTraining();module.exports={prepareTraining};
