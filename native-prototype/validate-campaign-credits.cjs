'use strict';
// Independently compare source bytes and indexed composition with SDL captures.
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const g=require('../decode_graphics.cjs'),a=require('../extract_tankdata_fallback.cjs');
const home=path.resolve(process.env.TANKTICS_RUNTIME_HOME||__dirname),root=path.dirname(home),exe=path.resolve(process.env.TANKTICS_TEST_EXE||path.join(home,'bin/tanktics-world.exe'));
const captures=path.resolve(process.env.TANKTICS_VALIDATION_OUTPUT||path.join(home,'campaign-credits-screenshots'));fs.mkdirSync(captures,{recursive:true});
const records=[];
function run(args){const r=cp.spawnSync(exe,args,{encoding:'utf8',timeout:30000,env:{...process.env,SDL_VIDEO_DRIVER:'dummy',SDL_RENDER_DRIVER:'software',SDL_AUDIO_DRIVER:'dummy'}});records.push({args,exit:r.status,stdout:r.stdout,stderr:r.stderr,error:r.error?.message});fs.writeFileSync(path.join(captures,'campaign-credits-test-results.json'),JSON.stringify(records,null,2));assert.equal(r.status,0,r.stderr||r.error?.message);}
run(['--menus-test','--lock-campaign']);run(['--verify-menus','--lock-campaign','--capture-dir',captures]);
const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),archive=a.parse(data),report=JSON.parse(fs.readFileSync(path.join(home,'campaign-credits-structure.json')));
assert.equal(report.archive_sha256,archive.archive_sha256);
const palEntry=archive.entries.find(e=>e.selector==='25:0'),palette=g.rgb6(data.subarray(palEntry.offset,palEntry.offset+palEntry.size));
let images=0,bytes=0,pixels=0;const order=[1,2,3,4,5,6,21,24,21,8,9];
for(const screen of report.screens){
 const dir=path.join(home,'assets','screen-'+screen.screen),expected=Buffer.from(g.decodePanel(data,archive,screen.screen).indices);
 assert(fs.readFileSync(path.join(dir,'base.idx')).equals(expected));
 for(const w of screen.widgets)for(const f of w.frames){const b=fs.readFileSync(path.join(dir,`widget_${w.id}_${f.frame}.idx`));assert(b.equals(data.subarray(f.offset,f.offset+f.bytes)));assert.equal(g.sha(b),f.sha256);images++;bytes+=b.length;}
 const first=screen.screen===2?21:screen.screen===24?315:41+(screen.screen-3)*10;
 for(const id of screen.drawOrder){const w=screen.widgets.find(w=>w.id===id);let frame=0;if(screen.screen===1&&[12,13,14].includes(id))frame=3;if(w.type===12)frame=screen.screen===2||screen.screen===24||id===first?4:3;const b=data.subarray(w.frames[frame].offset,w.frames[frame].offset+w.w*w.h);for(let y=0;y<w.h;y++)for(let x=0;x<w.w;x++){const v=b[y*w.w+x];if(v)expected[(w.y+y)*640+w.x+x]=v;}}
 // Save/load hover and help are composed independently from original archive bytes.
 if(screen.screen===8||screen.screen===9){const hover=screen.widgets.find(w=>(w.type===14||w.type===15)&&320>=w.x&&320<=w.x+w.w&&240>=w.y&&240<=w.y+w.h);if(hover){const b=data.subarray(hover.frames[1].offset,hover.frames[1].offset+hover.w*hover.h);for(let y=0;y<hover.h;y++)for(let x=0;x<hover.w;x++)if(b[y*hover.w+x])expected[(hover.y+y)*640+hover.x+x]=b[y*hover.w+x];const label=screen.screen===8?'LOAD GAME':'SAVE GAME',strip=screen.widgets.find(w=>w.id===332),fontEntry=archive.entries.find(e=>e.selector==='14:2'),pixelEntry=archive.entries.find(e=>e.selector==='15:2'),glyphs=data.subarray(fontEntry.offset,fontEntry.offset+fontEntry.size),fontPixels=data.subarray(pixelEntry.offset,pixelEntry.offset+pixelEntry.size);let height=0,width=0;for(let c=0;c<256;c++)height=Math.max(height,glyphs.readUInt16LE(c*8+2));for(const c of label)width+=glyphs.readUInt16LE(c.charCodeAt(0)*8);let left=strip.x+(strip.w>>1)-(width>>1),top=strip.y+(strip.h>>1)-(height>>1);for(const c of label){const at=c.charCodeAt(0)*8,w=glyphs.readUInt16LE(at),h=glyphs.readUInt16LE(at+2),offset=glyphs.readUInt32LE(at+4);for(let y=0;y<h;y++)for(let x=0;x<w;x++){const color=fontPixels[offset+y*w+x],dx=left+x,dy=top+y;if(color&&dx>=strip.x&&dx<strip.x+strip.w&&dy>=strip.y&&dy<strip.y+strip.h)expected[dy*640+dx]=color;}left+=w;}}}
 // Cursor is independently extracted from its original 360-byte-stride strip.
 const cursor=archive.entries.find(e=>e.selector==='35:1');for(let y=0;y<36;y++)for(let x=0;x<36;x++){const v=data[cursor.offset+y*360+x];if(v)expected[(240+y)*640+320+x]=v;}
 const bmp=fs.readFileSync(path.join(captures,`menu_${order.indexOf(screen.screen)}.bmp`)),start=bmp.readUInt32LE(10),width=bmp.readInt32LE(18),height=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28);assert.equal(width,640);assert.equal(Math.abs(height),480);assert([24,32].includes(bpp));const stride=Math.ceil(width*bpp/32)*4;
 for(let y=0;y<480;y++)for(let x=0;x<640;x++){
  // Credits scroll dynamically; compare original artwork outside its text/help.
  if(screen.screen===21&&((x>=55&&x<339&&y>=191&&y<350)||(x>=90&&x<556&&y>=424&&y<464)))continue;
  const p=start+(height>0?479-y:y)*stride+x*bpp/8,index=expected[y*640+x];for(let c=0;c<3;c++)assert.equal(bmp[p+2-c],palette[index*3+c],`Screen ${screen.screen} pixel ${x},${y},${c}`);pixels++;
 }
}
const before=fs.readFileSync(path.join(captures,'menu_6.bmp')),after=fs.readFileSync(path.join(captures,'menu_8.bmp'));assert(!before.equals(after),'Credits must scroll during elapsed time');
const summary={executableSha256:g.sha(fs.readFileSync(exe)),screens:report.screens.length,imagesChecked:images,sourcePixelBytesChecked:bytes,renderedPixelsCompared:pixels,mismatchedPixels:0,creditsScrolled:true,creditsTextFont:'Original indexed FENDFNT1/FENDFNT2; dynamic text/help excluded from static artwork comparison'};
fs.writeFileSync(path.join(captures,'campaign-credits-asset-validation.json'),JSON.stringify(summary,null,2)+'\n');console.log(records[0].stdout.split(/\r?\n/).filter(line=>line.includes('checks passed')).join('\n'));console.log(JSON.stringify(summary));
