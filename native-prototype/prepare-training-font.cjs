'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const {parse}=require('../extract_tankdata_fallback.cjs'),{sha}=require('../decode_graphics.cjs');
const {EXE_SHA}=require('../scripts/scene-sprites.cjs'),{ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs');
const {offset}=require('./prepare-world.cjs');
// 41bba0 selects font3, retained at66d428; 4175c0 draws mission messages with it.
// 433d30 loads the matching14/15 resources; 40f1c0 advances by glyph width.
function decodeTrainingFont(metadata,pixels){
 assert(Buffer.isBuffer(metadata)&&metadata.length===2048,'Invalid Training font metadata');
 assert(Buffer.isBuffer(pixels)&&pixels.length===38835,'Invalid Training font pixels');
 const glyphs=Array.from({length:256},(_,i)=>{
  const width=metadata.readUInt16LE(i*8),height=metadata.readUInt16LE(i*8+2),offset=metadata.readUInt32LE(i*8+4);
  assert(width>0&&width<=64&&height>0&&height<=64&&offset+width*height<=pixels.length,'Invalid Training glyph bounds');
  return {width,height,offset,pixels:pixels.subarray(offset,offset+width*height)};
 });
 return {glyphs,lineHeight:Math.max(...glyphs.map(g=>g.height)),pixels};
}
function prepareTrainingFont({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 assert.equal(sha(data),ARCHIVE_SHA,'Unsupported Training font archive');assert.equal(sha(exe),EXE_SHA,'Unsupported Training font executable');
 assert.equal(exe.subarray(offset(exe,0x41bba0),offset(exe,0x41bbaf)).toString('hex'),'6a03e8493effff83c404a328d46600','Unsupported Training font binding');
 const entries=parse(data).entries,resource=s=>{const e=entries.find(e=>e.selector===s);assert(e,'Missing Training font resource');return data.subarray(e.offset,e.offset+e.size);};
 const metadata=resource('14:3'),pixels=resource('15:3'),font=decodeTrainingFont(metadata,pixels),header=Buffer.alloc(20);
 header.write('TNTF');header.writeUInt32LE(1,4);header.writeUInt32LE(256,8);header.writeUInt32LE(font.lineHeight,12);header.writeUInt32LE(pixels.length,16);
 const bytes=Buffer.concat([header,metadata,pixels]),report={font:3,metadata:'14:3',pixels:'15:3',glyphs:256,lineHeight:font.lineHeight,bytes:bytes.length,sha256:sha(bytes)};
 if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'training1-font.bin'),bytes);}
 if(!quiet)console.log(JSON.stringify(report));return {...font,metadata,bytes,report};
}
if(require.main===module)prepareTrainingFont();
module.exports={decodeTrainingFont,prepareTrainingFont};
