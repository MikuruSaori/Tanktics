'use strict';
// Historical initial review sample (superseded by world-pause-art.h).
// Retained for provenance; current layout is captured by the source UI gate.
// Original NEWHEAD/menu tank assets are read
// locally; generated previews are excluded from Git. Does not change gameplay.
const fs=require('fs'),path=require('path'),assert=require('assert'),zlib=require('zlib');
const {png,indexedRGB,crc32}=require('../decode_graphics.cjs');
function preparePauseMenu({write=true,quiet=false}={}){
 const root=__dirname,assets=path.join(root,'assets'),read=name=>fs.readFileSync(path.join(assets,name));
 const palette=read('palette.rgb'),glyphs=read('newhead-glyphs.bin'),letters=read('newhead-pixels.idx');
 assert.equal(palette.length,768);assert.equal(glyphs.length,2048);assert.equal(letters.length,97604);
 const width=640,height=480,source=fs.readFileSync(path.join(root,'screenshots/stoneage-content-base.bmp'));
 assert.equal(source.toString('ascii',0,2),'BM');assert.equal(source.readInt32LE(18),width);assert.equal(source.readInt32LE(22),height);assert.equal(source.readUInt16LE(28),32);
 const background=Buffer.alloc(width*height*3),offset=source.readUInt32LE(10);
 for(let y=0;y<height;y++)for(let x=0;x<width;x++){const from=offset+((height-1-y)*width+x)*4,to=(y*width+x)*3;for(let c=0;c<3;c++)background[to+c]=Math.round(source[from+2-c]*.34);}
 const textWidth=(text,scale)=>[...text].reduce((n,c)=>n+Math.round(glyphs.readUInt16LE(c.charCodeAt(0)*8)*scale),0);
 function compose(frame){
  const rgb=Buffer.from(background);
  const pixel=(x,y,color)=>{if(x>=0&&y>=0&&x<width&&y<height)for(let c=0;c<3;c++)rgb[(y*width+x)*3+c]=color[c];};
  const rect=(x,y,w,h,color)=>{for(let yy=y;yy<y+h;yy++)for(let xx=x;xx<x+w;xx++)pixel(xx,yy,color);};
  const border=(x,y,w,h,color)=>{rect(x,y,w,1,color);rect(x,y+h-1,w,1,color);rect(x,y,1,h,color);rect(x+w-1,y,1,h,color);};
  function text(label,center,y,scale=1){let left=Math.round(center-textWidth(label,scale)/2);for(const c of label){const at=c.charCodeAt(0)*8,w=glyphs.readUInt16LE(at),h=glyphs.readUInt16LE(at+2),start=glyphs.readUInt32LE(at+4),dw=Math.round(w*scale),dh=Math.round(h*scale);for(let yy=0;yy<dh;yy++)for(let xx=0;xx<dw;xx++){const index=letters[start+Math.min(h-1,Math.floor(yy/scale))*w+Math.min(w-1,Math.floor(xx/scale))];if(index)pixel(left+xx,y+yy,[...palette.subarray(index*3,index*3+3)]);}left+=dw;}}
  rect(130,28,388,434,[0,0,0]);rect(124,22,388,434,[0,68,108]);border(124,22,388,434,[0,164,212]);border(127,25,382,428,[0,36,60]);rect(128,26,380,3,[212,24,8]);
  const tank=read('widget_6_'+frame+'.idx');assert.equal(tank.length,111*127);const art=indexedRGB(tank,palette),scale=.70,dw=Math.round(111*scale),dh=Math.round(127*scale),left=320-Math.floor(dw/2),top=37;
  for(let y=0;y<dh;y++)for(let x=0;x<dw;x++){const sx=Math.floor(x/scale),sy=Math.floor(y/scale),at=sy*111+sx;if(tank[at])pixel(left+x,top+y,[...art.subarray(at*3,at*3+3)]);}
  text('PAUSED',320,130,.92);rect(162,175,316,1,[0,124,172]);
  const labels=['RESUME','MAIN MENU','SMOOTH MOTION: ON'];for(let i=0;i<3;i++){const y=197+i*58;rect(158,y,324,45,i===0?[0,92,140]:[0,28,48]);border(158,y,324,45,i===0?[48,200,236]:[0,124,172]);if(i===0)rect(159,y+1,3,43,[249,191,60]);text(labels[i],320,y+12,i===2?.58:.70);}
  rect(162,388,316,1,[0,124,172]);text('ESC / P TO RESUME',320,410,.48);
  return rgb;
 }
 const frames=Array.from({length:10},(_,i)=>compose(i));
 const chunk=(name,data)=>{const type=Buffer.from(name),out=Buffer.alloc(data.length+12);out.writeUInt32BE(data.length);type.copy(out,4);data.copy(out,8);out.writeUInt32BE(crc32(Buffer.concat([type,data])),out.length-4);return out;};
 const ihdr=Buffer.alloc(13);ihdr.writeUInt32BE(width);ihdr.writeUInt32BE(height,4);ihdr[8]=8;ihdr[9]=2;
 const actl=Buffer.alloc(8);actl.writeUInt32BE(frames.length);let sequence=0;
 const parts=[Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',ihdr),chunk('acTL',actl)];
 frames.forEach((rgb,i)=>{const control=Buffer.alloc(26);control.writeUInt32BE(sequence++);control.writeUInt32BE(width,4);control.writeUInt32BE(height,8);control.writeUInt16BE(110,20);control.writeUInt16BE(1000,22);parts.push(chunk('fcTL',control));const scan=Buffer.alloc(height*(1+width*3));for(let y=0;y<height;y++)rgb.copy(scan,y*(1+width*3)+1,y*width*3,(y+1)*width*3);const compressed=zlib.deflateSync(scan);if(!i)parts.push(chunk('IDAT',compressed));else{const bytes=Buffer.alloc(compressed.length+4);bytes.writeUInt32BE(sequence++);compressed.copy(bytes,4);parts.push(chunk('fdAT',bytes));}});parts.push(chunk('IEND',Buffer.alloc(0)));
 const still=png(width,height,frames[0]),animated=Buffer.concat(parts),out=path.join(root,'screenshots');
 if(write){fs.mkdirSync(out,{recursive:true});fs.writeFileSync(path.join(out,'pause-menu-proposal.png'),still);fs.writeFileSync(path.join(out,'pause-menu-proposal-animated.png'),animated);}
 const report={width,height,frames:frames.length,font:'Original NEWHEAD',tank:'Original main-menu widget6',status:'Historical initial sample; superseded by live pause renderer',stillBytes:still.length,animatedBytes:animated.length};if(!quiet)console.log(JSON.stringify(report));return {report,frames,still,animated};
}
if(require.main===module)preparePauseMenu();
module.exports={preparePauseMenu};
