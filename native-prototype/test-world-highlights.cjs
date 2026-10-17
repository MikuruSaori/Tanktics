'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const archive=require('../extract_tankdata_fallback.cjs');
const {highlightDescriptors,extractHighlights,validateHighlightSources,prepareHighlights}=require('./prepare-highlights.cjs');
let checks=0;const check=f=>{f();checks++;};
const source=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),entries=archive.parse(source).entries;
const entry=entries.find(e=>e.selector==='11:16'),texture=source.subarray(entry.offset,entry.offset+entry.size),actual=prepareHighlights({write:false,quiet:true});
check(()=>assert.equal(actual.bytes.toString('ascii',0,4),'TNSC'));
check(()=>assert.deepEqual([4,8,12].map(p=>actual.bytes.readUInt32LE(p)),[1,6,0]));
check(()=>assert.equal(actual.bytes.length,6256));
for(let i=0;i<6;i++){
 const descriptor=actual.bytes.subarray(16+i*16,32+i*16),pixels=actual.bytes.subarray(112+i*1024,112+(i+1)*1024);
 check(()=>assert.deepEqual([0,4,8,12].map(p=>descriptor.readUInt32LE(p)),[32,32,i*1024,1024]));
 let opaque=0,transparent=0;for(let y=0;y<32;y++)for(let x=0;x<32;x++){
  const expected=texture[(42+32*i+y)*256+224+x],value=pixels[y*32+x];
  check(()=>assert.equal(value,expected));check(()=>assert.equal(value!==0,expected!==0));if(value)opaque++;else transparent++;
 }
 check(()=>assert(opaque>0&&transparent>0,'Arrow must contain opaque art and transparent surrounding pixels'));
 check(()=>assert(actual.sprites[i].pixels.equals(pixels)));
}
const textEntry=entries.find(e=>e.selector==='19:0'),text=source.subarray(textEntry.offset,textEntry.offset+textEntry.size).toString('ascii');
check(()=>assert.equal(highlightDescriptors(text+'*\nBAD').length,6));
for(const invalid of ['',text.replace('SKULL_0','OTHER'),text.replace('224','223'),text.replace('42','41'),text.replace(',O,',',D,'),text.replace(',32,32',',31,32'),null])check(()=>assert.throws(()=>highlightDescriptors(invalid)));
check(()=>assert.throws(()=>extractHighlights(Buffer.alloc(65535),actual.descriptors)));
check(()=>assert.throws(()=>extractHighlights(texture,actual.descriptors.slice(1))));
check(()=>assert.throws(()=>extractHighlights(texture,actual.descriptors.map((s,i)=>i? s:{...s,v:43}))));
check(()=>assert.throws(()=>validateHighlightSources(Buffer.from([0]),exe),/Unsupported highlight archive/));
check(()=>assert.throws(()=>validateHighlightSources(source,Buffer.from([0])),/Unsupported highlight executable/));
check(()=>assert(fs.readFileSync(path.join(__dirname,'world-assets/training1-highlights.bin')).equals(actual.bytes)));
check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-highlights.bin')).equals(actual.bytes)));
const world=require('./prepare-world.cjs').prepare({write:false,quiet:true}),app=path.join(__dirname,'bin/tanktics-world.exe'),output=path.join(__dirname,'world-research');
fs.mkdirSync(output,{recursive:true});let captures=0,comparedPixels=0,arrowPixels=0;
function capture(ref,phase){
 const file=path.join(output,`highlight-validation-${ref}-${phase}.bmp`),run=cp.spawnSync(app,['--capture-highlight',file,String(ref),String(phase)],{encoding:'utf8',timeout:30000,windowsHide:true});
 check(()=>assert.equal(run.status,0,run.stderr||run.error?.message));captures++;
 const line=run.stdout.split(/\r?\n/).find(line=>line.startsWith('{"ref"'));check(()=>assert(line,'Missing highlight capture metadata'));
 const metadata=JSON.parse(line);check(()=>assert.equal(metadata.ref,ref));check(()=>assert.equal(metadata.phase,phase));
 check(()=>assert(metadata.arrow.length===2&&metadata.camera.length===2&&[...metadata.arrow,...metadata.camera].every(Number.isInteger)));
 const bmp=fs.readFileSync(file),start=bmp.readUInt32LE(10),width=bmp.readInt32LE(18),height=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(width*bpp/32)*4;
 check(()=>assert(width===640&&Math.abs(height)===480&&[24,32].includes(bpp),'Invalid highlight capture dimensions'));
 check(()=>assert(start+stride*480<=bmp.length,'Truncated highlight capture'));
 const rgb=Buffer.alloc(640*480*3);for(let y=0;y<480;y++)for(let x=0;x<640;x++){const p=start+(height>0?479-y:y)*stride+x*(bpp/8),q=(y*640+x)*3;rgb[q]=bmp[p+2];rgb[q+1]=bmp[p+1];rgb[q+2]=bmp[p];}
 return {metadata,rgb};
}
for(const ref of [0,10]){
 const baseline=capture(ref,-1);
 for(let phase=0;phase<6;phase++){
  const rendered=capture(ref,phase),expected=Buffer.from(baseline.rgb);
  check(()=>assert.deepEqual(rendered.metadata.arrow,baseline.metadata.arrow));check(()=>assert.deepEqual(rendered.metadata.camera,baseline.metadata.camera));
  const left=rendered.metadata.arrow[0]-rendered.metadata.camera[0],top=rendered.metadata.arrow[1]-rendered.metadata.camera[1];
  // Read each source atlas texel independently of the preparer's output.
  for(let y=0;y<32;y++)for(let x=0;x<32;x++){
   const value=texture[(42+32*phase+y)*256+224+x],px=left+x,py=top+y;if(!value||px<0||px>=640||py<0||py>=480)continue;
   const q=(py*640+px)*3;for(let channel=0;channel<3;channel++)expected[q+channel]=world.palette[value*3+channel];arrowPixels++;
  }
  check(()=>{if(rendered.rgb.equals(expected))return;const q=rendered.rgb.findIndex((value,i)=>value!==expected[i]),pixel=Math.floor(q/3);assert.fail(`Highlight ref${ref} phase${phase}: pixel${pixel%640},${Math.floor(pixel/640)}, channel${q%3}: ${rendered.rgb[q]} != ${expected[q]}`);});
  comparedPixels+=640*480;
 }
}
console.log(JSON.stringify({highlightChecks:checks,sourcePixels:6144,zeroMasks:6144,captures,comparedPixels,arrowPixels,bytes:actual.bytes.length,texture:'11:16'}));
