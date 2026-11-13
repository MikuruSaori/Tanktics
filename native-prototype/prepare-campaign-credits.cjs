'use strict';
// Derive menu artwork and localized text only from the owner's verified archive.
const fs=require('fs'),path=require('path'),assert=require('assert');
const root=path.dirname(__dirname),a=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const screens=[1,2,3,4,5,6,8,9,10,20,21,24];
function prepareLoading({sourceRoot=root,outputRoot=__dirname}={}){const data=fs.readFileSync(path.join(sourceRoot,'game/data/tankdata.bin')),archive=a.parse(data);assert.equal(archive.archive_sha256,'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');const entry=archive.entries.find(e=>e.selector==='35:2');assert(entry&&entry.size===640*480,'Missing original loading panel');const bytes=data.subarray(entry.offset,entry.offset+entry.size);assert.equal(g.sha(bytes),'35947e39b2f6f224eebe7d0c6a7b85aaf6c9dfb5a20a74759be4b89357116563');const folder=path.join(outputRoot,'assets');fs.mkdirSync(folder,{recursive:true});const file=path.join(folder,'gallery-loading.idx');if(fs.existsSync(file))assert(fs.readFileSync(file).equals(bytes),'Conflicting original loading panel');else fs.writeFileSync(file,bytes,{flag:'wx'});return {resource:'35:2',width:640,height:480,sha256:g.sha(bytes)};}
//412500 ->431d20(0): the original FE_TRAIL image is one6x18 meter cell.
function prepareStatisticsMeter({sourceRoot=root,outputRoot=__dirname}={}){
 const data=fs.readFileSync(path.join(sourceRoot,'game/data/tankdata.bin')),archive=a.parse(data);assert.equal(archive.archive_sha256,'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');const entry=archive.entries.find(e=>e.selector==='35:0');assert(entry&&entry.size===108,'Missing original result meter');const bytes=data.subarray(entry.offset,entry.offset+entry.size),folder=path.join(outputRoot,'assets');fs.mkdirSync(folder,{recursive:true});const file=path.join(folder,'statistics-meter.idx');if(fs.existsSync(file))assert(fs.readFileSync(file).equals(bytes),'Conflicting original result meter');else fs.writeFileSync(file,bytes,{flag:'wx'});return {resource:'35:0',width:6,height:18,sha256:g.sha(bytes)};
}
function prepare({sourceRoot=root,outputRoot=__dirname}={}){prepareLoading({sourceRoot,outputRoot});prepareStatisticsMeter({sourceRoot,outputRoot});
 const data=fs.readFileSync(path.join(sourceRoot,'game/data/tankdata.bin')),archive=a.parse(data);
 assert.equal(archive.archive_sha256,'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');
 const palette=archive.entries.find(e=>e.selector==='25:0'),rgb=g.rgb6(data.subarray(palette.offset,palette.offset+palette.size));
 const text=require('../read_tankdata_localization.cjs').readLocalization(data,archive).strings;
 // Original412740 binds font0=FENDFNT1 and font1=FENDFNT2 for credits.
 for(let font=0;font<2;font++){
  const get=group=>{const e=archive.entries.find(e=>e.selector===group+':'+font);assert(e,'Missing credits font');return data.subarray(e.offset,e.offset+e.size);};
  const glyphs=get(14),pixels=get(15);assert.equal(glyphs.length,257*8);assert.equal(pixels.length,45954);
  let maxHeight=0;for(let c=0;c<257;c++){const w=glyphs.readUInt16LE(c*8),h=glyphs.readUInt16LE(c*8+2),at=glyphs.readUInt32LE(c*8+4);assert(w>0&&w<=64&&h>0&&h<=64&&at+w*h<=pixels.length);maxHeight=Math.max(maxHeight,h);}assert.equal(maxHeight,18);
  const folder=path.join(outputRoot,'assets');fs.mkdirSync(folder,{recursive:true});for(const [suffix,bytes] of [['glyphs.bin',glyphs],['pixels.idx',pixels]]){const file=path.join(folder,'credits-font-'+font+'-'+suffix);if(fs.existsSync(file))assert(fs.readFileSync(file).equals(bytes),'Conflicting original credits font');else fs.writeFileSync(file,bytes,{flag:'wx'});}
 }
 const records=[];
 const header=['// Generated from locally owned archive; never commit this file.','#pragma once'];
 const textIds=new Set([324,325,326,327,328,329,334,349]);
 for(const screen of screens){
  const e=archive.entries.find(e=>e.selector==='28:'+screen),b=data.subarray(e.offset,e.offset+e.size),out=path.join(outputRoot,'assets','screen-'+screen);
  fs.mkdirSync(out,{recursive:true});
  function write(name,bytes){const p=path.join(out,name);if(fs.existsSync(p))assert(fs.readFileSync(p).equals(bytes),'Conflicting menu asset '+name);else fs.writeFileSync(p,bytes,{flag:'wx'});}
  const panel=g.decodePanel(data,archive,screen);assert.equal(panel.width,640);assert.equal(panel.height,480);write('base.idx',panel.indices);
  const widgets=[];
  for(const n of g.chunks(b)[0].children.filter(n=>n.tag==='FEND'||n.tag==='NEND')){
   const children=n.children||g.chunks(b,n.data_offset,n.end_exclusive),d=children.find(c=>c.tag==='DATA');assert.equal(d.length,20);
   const words=Array.from({length:10},(_,i)=>b.readUInt16BE(d.data_offset+2*i)),[type,id,x,y,w,h]=words;
   assert(w>0&&h>0&&x+w<=640&&y+h<=480);textIds.add(id);
   const frames=children.filter(c=>c.tag==='BODY'&&c.length).map((c,i)=>{assert.equal(c.length,(w*h+3)&~3);const pixels=b.subarray(c.data_offset,c.data_offset+w*h);write(`widget_${id}_${i}.idx`,pixels);return {frame:i,offset:e.offset+c.data_offset,bytes:w*h,padding:c.length-w*h,sha256:g.sha(pixels)};});
   assert(frames.length>=(type===8?1:2));widgets.push({list:n.tag,id,type,x,y,w,h,words,frames});
  }
  const ordered=widgets.filter(w=>w.list==='NEND').reverse().concat(widgets.filter(w=>w.list==='FEND').reverse());
  header.push(`constexpr Def screen${screen}Defs[] = {`,...ordered.map(w=>`{${w.id},${w.type},${w.x},${w.y},${w.w},${w.h},${w.frames.length}},`),'};');
  records.push({screen,resource:e.selector,resourceOffset:e.offset,resourceBytes:e.size,baseOffset:panel.provenance.body_absolute_offset,baseSha256:g.sha(panel.indices),widgets,drawOrder:ordered.map(w=>w.id)});
 }
 header.push('inline const char* campaignCreditsText(int id){switch(id){',...text.filter(s=>textIds.has(s.id)||(s.id>=352&&s.id<546)).map(s=>`case ${s.id}:return ${JSON.stringify(s.text)};`),'default:return "";}}');
 fs.writeFileSync(path.join(outputRoot,'generated-campaign-credits.h'),header.join('\n')+'\n');
 fs.writeFileSync(path.join(outputRoot,'campaign-credits-structure.json'),JSON.stringify({archive_sha256:archive.archive_sha256,screens:records},null,2)+'\n');
 console.log(`Campaign/Credits: ${records.length} screens, ${records.reduce((n,s)=>n+s.widgets.length,0)} widgets`);
 return records;
}
if(require.main===module){if(process.argv.includes('--gallery-loading'))console.log(prepareLoading());else prepare();}
module.exports={prepare,prepareLoading,prepareStatisticsMeter};
