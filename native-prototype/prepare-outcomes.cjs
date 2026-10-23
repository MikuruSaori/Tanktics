'use strict';
//417a10 selects common strings1/2 and font5;43e6e0 selects age win/loss WAVs.
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs');
const {parseTextTable}=require('../scripts/inspect-mission-briefing.cjs');
const {decodeTrainingFont}=require('./prepare-training-font.cjs'),{encodeScenery}=require('./world-scenery.cjs');
function prepareOutcomes({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));assert.equal(g.sha(data),ARCHIVE_SHA);const manifest=archive.parse(data),resource=id=>{const e=manifest.entries.find(e=>e.selector===id);assert(e);return data.subarray(e.offset,e.offset+e.size);};
 const metadata=resource('14:5').subarray(0,2048),pixels=resource('15:5'),font=decodeTrainingFont(metadata,pixels,pixels.length),strings=parseTextTable(resource('33:41')).strings;
 const sprites=[1,2].map(id=>{const text=strings[id].text;assert(text.length&&/^[ -~]+$/.test(text));const width=[...text].reduce((n,c)=>n+font.glyphs[c.charCodeAt(0)].width,0),out=Buffer.alloc(width*font.lineHeight);let left=0;for(const c of text){const glyph=font.glyphs[c.charCodeAt(0)];for(let y=0;y<glyph.height;y++)glyph.pixels.copy(out,y*width+left,y*glyph.width,(y+1)*glyph.width);left+=glyph.width;}return {width,height:font.lineHeight,pixels:out};});
 const bytes=encodeScenery(sprites,[]),audio=[];for(const age of ['stn','med','mod','fut'])for(const result of ['win','lose']){const name=age+result+'.wav',source=path.join(__dirname,'../game/data/audio',name),wav=fs.readFileSync(source);assert.equal(wav.toString('ascii',0,4),'RIFF');assert.equal(wav.toString('ascii',8,12),'WAVE');audio.push({name,bytes:wav.length,sha256:g.sha(wav)});if(write){fs.mkdirSync(path.join(__dirname,'bin/world-assets/outcomes'),{recursive:true});fs.writeFileSync(path.join(__dirname,'bin/world-assets/outcomes',name),wav);}}
 if(write){fs.mkdirSync(path.join(__dirname,'world-assets'),{recursive:true});fs.writeFileSync(path.join(__dirname,'world-assets/shared-outcomes.bin'),bytes);fs.copyFileSync(path.join(__dirname,'world-assets/shared-outcomes.bin'),path.join(__dirname,'bin/world-assets/shared-outcomes.bin'));}const report={font:5,strings:[strings[1].text,strings[2].text],sprites:sprites.map(s=>({width:s.width,height:s.height})),bytes:bytes.length,sha256:g.sha(bytes),audio};if(!quiet)console.log(JSON.stringify(report));return {bytes,sprites,font,strings,audio,report};
}
if(require.main===module)prepareOutcomes();
module.exports={prepareOutcomes};
