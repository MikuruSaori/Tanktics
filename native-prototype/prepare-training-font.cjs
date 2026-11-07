'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const {parse}=require('../extract_tankdata_fallback.cjs'),{sha}=require('../decode_graphics.cjs');
const {EXE_SHA}=require('../scripts/scene-sprites.cjs'),{ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs');
const {offset}=require('./prepare-world.cjs');
// 41bba0 selects font3, retained at66d428; 4175c0 draws mission messages with it.
// 433d30 loads the matching14/15 resources; 40f1c0 advances by glyph width.
function decodeTrainingFont(metadata,pixels,pixelLength=38835){
 assert(Buffer.isBuffer(metadata)&&metadata.length===2048,'Invalid Training font metadata');
 assert(Buffer.isBuffer(pixels)&&pixels.length===pixelLength,'Invalid Training font pixels');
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
 assert.equal(exe.subarray(offset(exe,0x41bbaf),offset(exe,0x41bbbe)).toString('hex'),'6a07e83a3effff83c404a320d46600','Unsupported typing cursor font binding');
 const metadata=resource('14:3'),pixels=resource('15:3'),font=decodeTrainingFont(metadata,pixels),cursorMetadata=resource('14:7').subarray(0,2048),cursorPixels=resource('15:7'),cursor=decodeTrainingFont(cursorMetadata,cursorPixels,38823),header=Buffer.alloc(24);
 header.write('TNTF');header.writeUInt32LE(2,4);header.writeUInt32LE(256,8);header.writeUInt32LE(font.lineHeight,12);header.writeUInt32LE(pixels.length,16);header.writeUInt32LE(cursorPixels.length,20);
 const bytes=Buffer.concat([header,metadata,cursorMetadata,pixels,cursorPixels]),report={font:3,metadata:'14:3',pixels:'15:3',cursorFont:7,cursorMetadata:'14:7',cursorPixels:'15:7',glyphs:256,lineHeight:font.lineHeight,bytes:bytes.length,sha256:sha(bytes)};
 if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'training1-font.bin'),bytes);}
 if(!quiet)console.log(JSON.stringify(report));return {...font,metadata,cursor,cursorMetadata,bytes,report};
}
// 427830 selects font4;427840 draws the timer at180,440 and score at400,440.
function prepareGameplayHudFont({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
 assert.equal(sha(data),ARCHIVE_SHA,'Unsupported HUD font archive');assert.equal(sha(exe),EXE_SHA,'Unsupported HUD executable');assert.equal(exe.subarray(offset(exe,0x427830),offset(exe,0x427832)).toString('hex'),'6a04','Unsupported native HUD font binding');
 const entries=parse(data).entries,resource=selector=>{const e=entries.find(e=>e.selector===selector);assert(e,'Missing HUD font resource');return data.subarray(e.offset,e.offset+e.size);};
 const metadata=resource('14:4').subarray(0,2048),pixels=resource('15:4'),font=decodeTrainingFont(metadata,pixels,61911),header=Buffer.alloc(20);assert.equal(font.lineHeight,24);header.write('TNGH');header.writeUInt32LE(1,4);header.writeUInt32LE(256,8);header.writeUInt32LE(font.lineHeight,12);header.writeUInt32LE(pixels.length,16);const bytes=Buffer.concat([header,metadata,pixels]);
 const report={font:4,metadata:'14:4',pixels:'15:4',glyphs:256,lineHeight:24,bytes:bytes.length,sha256:sha(bytes)};if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'gameplay-hud-font.bin'),bytes);}if(!quiet)console.log(JSON.stringify(report));return {...font,metadata,bytes,report};
}
// 431d20 loads group35;427350/427270 crop nine row-major indexed frames.
// TNSP is our generated cache, not an original game file format.
function prepareScoreSprites({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
 assert.equal(sha(data),ARCHIVE_SHA,'Unsupported score sprite archive');
 const entries=parse(data).entries,header=Buffer.alloc(40),frames=[];let at=40;
 header.write('TNSP');header.writeUInt32LE(1,4);header.writeUInt32LE(3,8);header.writeUInt32LE(9,12);
 for(let style=0;style<3;style++){
  const e=entries.find(e=>e.selector===`35:${style+3}`);assert(e&&e.size===640*480,'Missing original score sprite sheet');
  const sheet=data.subarray(e.offset,e.offset+e.size),side=(style+1)*32;
  header.writeUInt16LE(side,16+style*8);header.writeUInt16LE(side,18+style*8);header.writeUInt32LE(at,20+style*8);
  for(let frame=0;frame<9;frame++){
   const left=(style===2?frame%5:frame)*side,top=style===2?Math.floor(frame/5)*side:0,bytes=Buffer.alloc(side*side);
   for(let y=0;y<side;y++)sheet.copy(bytes,y*side,(top+y)*640+left,(top+y)*640+left+side);
   // Check every cropped row against its archive location, including row two of the large style.
   for(let y=0;y<side;y++)assert(bytes.subarray(y*side,(y+1)*side).equals(sheet.subarray((top+y)*640+left,(top+y)*640+left+side)));
   frames.push(bytes);at+=bytes.length;
  }
 }
 const bytes=Buffer.concat([header,...frames]);assert.equal(bytes.length,129064);
 const report={resources:['35:3','35:4','35:5'],styles:3,framesPerStyle:9,bytes:bytes.length,sha256:sha(bytes)};
 if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'gameplay-score-sprites.bin'),bytes);}
 if(!quiet)console.log(JSON.stringify(report));return {bytes,report};
}
if(require.main===module){prepareTrainingFont();prepareGameplayHudFont();prepareScoreSprites();}
module.exports={decodeTrainingFont,prepareTrainingFont,prepareGameplayHudFont,prepareScoreSprites};
