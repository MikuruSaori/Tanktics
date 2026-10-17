'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareTrainingFont,decodeTrainingFont}=require('./prepare-training-font.cjs');
const {parse}=require('../extract_tankdata_fallback.cjs'),{parseTextTable}=require('../scripts/inspect-mission-briefing.cjs');
function readCapture(file){
 const bmp=fs.readFileSync(file),start=bmp.readUInt32LE(10),width=bmp.readInt32LE(18),height=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(width*bpp/32)*4;
 assert(width===640&&Math.abs(height)===480&&[24,32].includes(bpp),'Invalid Training text capture dimensions');assert(start+stride*480<=bmp.length,'Truncated Training text capture');
 const rgb=Buffer.alloc(640*480*3);for(let y=0;y<480;y++)for(let x=0;x<640;x++){const p=start+(height>0?479-y:y)*stride+x*(bpp/8),q=(y*640+x)*3;rgb[q]=bmp[p+2];rgb[q+1]=bmp[p+1];rgb[q+2]=bmp[p];}return rgb;
}
function captureTests(font,messages){
 const app=path.join(__dirname,'bin/tanktics-world.exe'),output=path.join(__dirname,'world-research');fs.mkdirSync(output,{recursive:true});let captures=0,comparedPixels=0,fontPixels=0;
 function capture(message,visible,panel=false){const file=path.join(output,`training-font-validation-${panel?'panel-':''}${message}-${visible??'full'}.bmp`),args=['--capture-training-text',file,String(message)];if(panel){args.splice(0,args.length,'--capture-gameplay-sidebar',file);if(message>=0)args.push(String(message),String(visible===undefined?99:visible/2));}else if(visible!==undefined)args.push(String(visible));const run=cp.spawnSync(app,args,{encoding:'utf8',timeout:30000,windowsHide:true});assert.equal(run.status,0,run.stderr||run.error?.message);captures++;return readCapture(file);}
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),palette=require('../decode_graphics.cjs').enginePalette(data,parse(data)).rgb;
 for(const leftEdge of [10,170]){const panel=leftEdge===170,baseline=capture(-1,undefined,panel);for(const id of [0,1]){
  const lines=[];let line='',width=0;
  const measure=s=>[...s].reduce((n,c)=>n+font.glyphs[c.charCodeAt(0)].width,0);
  for(const word of messages[id].text.trim().split(/ +/)){const advance=measure(word),gap=line?font.glyphs[32].width:0;if(line&&width+gap+advance>630-leftEdge){lines.push(line);line=word;width=advance;}else{line+=(line?' ':'')+word;width+=gap+advance;}}if(line)lines.push(line);
  const top=10;
  for(const visible of id===1?[undefined,0,2]:[undefined]){
   const expected=Buffer.from(baseline);let position=0;
   for(let row=0;row<lines.length;row++){let left=leftEdge;for(const c of lines[row]){position=messages[id].text.indexOf(c,position);assert(position>=0,'Missing source character');const cursor=position===visible,g=(cursor?font.cursor:font).glyphs[c.charCodeAt(0)],shown=visible===undefined||position<=visible;position++;if(shown)for(let y=0;y<g.height;y++)for(let x=0;x<g.width;x++){const index=g.pixels[y*g.width+x];if(!index)continue;const p=((top+row*21+y)*640+left+x)*3;palette.copy(expected,p,index*3,index*3+3);fontPixels++;}if(cursor){const underscore=font.cursor.glyphs[95];for(let y=0;y<underscore.height;y++)for(let x=0;x<underscore.width;x++){const index=underscore.pixels[y*underscore.width+x];if(!index)continue;const p=((top+row*21+y)*640+left+g.width+x)*3;palette.copy(expected,p,index*3,index*3+3);fontPixels++;}}left+=font.glyphs[c.charCodeAt(0)].width;}}
   const actual=capture(id,visible,panel);if(!actual.equals(expected)){const q=actual.findIndex((v,i)=>v!==expected[i]),pixel=Math.floor(q/3);assert.fail(`Training text${id} visible${visible??'full'}: pixel${pixel%640},${Math.floor(pixel/640)}, channel${q%3}: ${actual[q]} != ${expected[q]}`);}comparedPixels+=640*480;
  }
 }
 }
 return {captures,comparedPixels,fontPixels};
}
function test(){
 let checks=0;const check=(v,m)=>{assert(v,m);checks++;},font=prepareTrainingFont({write:false,quiet:true});
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),entries=parse(data).entries,e=entries.find(e=>e.selector==='33:24'),messages=parseTextTable(data.subarray(e.offset,e.offset+e.size)).strings;
 check(font.lineHeight===21,'Original maximum glyph height');check(font.bytes.length===81778,'Bounded font cache');
 const cache=fs.readFileSync(path.join(__dirname,'world-assets/training1-font.bin'));check(cache.equals(font.bytes),'Prepared cache preserves source font');
 for(let i=0;i<256;i++){const g=font.glyphs[i];check(g.offset+g.width*g.height<=font.pixels.length,'Source glyph bounds');check(g.pixels.equals(font.pixels.subarray(g.offset,g.offset+g.width*g.height)),'Exact source glyph pixels');}
 for(let i=0;i<256;i++){const g=font.cursor.glyphs[i];check(g.offset+g.width*g.height<=font.cursor.pixels.length,'Cursor glyph bounds');check(g.pixels.equals(font.cursor.pixels.subarray(g.offset,g.offset+g.width*g.height)),'Exact cursor glyph pixels');}
 for(const message of messages){check(/^[\x20-\x7e]*$/.test(message.text),'All Training messages use recovered ASCII glyphs');for(const c of message.text)check(font.glyphs[c.charCodeAt(0)].width>0,'Message character metric available');}
 for(const [metadata,pixels] of [[font.metadata.subarray(1),font.pixels],[font.metadata,font.pixels.subarray(1)]]){assert.throws(()=>decodeTrainingFont(metadata,pixels));checks++;}
 const malformed=Buffer.from(font.metadata);malformed.writeUInt32LE(font.pixels.length,65*8+4);assert.throws(()=>decodeTrainingFont(malformed,font.pixels));checks++;
 const captures=process.argv.includes('--assets-only')?{}:captureTests(font,messages);
 console.log(JSON.stringify({trainingFontChecks:checks,glyphs:256,messages:messages.length,lineHeight:font.lineHeight,...captures}));return checks;
}
if(require.main===module)test();module.exports={test};
