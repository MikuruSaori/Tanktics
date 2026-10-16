'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const p=require('./prepare-world.cjs'),g=require('../decode_graphics.cjs');
const {renderWater}=require('./world-water.cjs');
let checks=0;function check(fn){fn();checks++;}
const world=p.prepare(),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));
const sizes=[216,144,72,183,150,177,111,105,138];
for(let i=0;i<36;i++){
 const b=world.blitters[i];
 check(()=>assert.equal(b.bytes,sizes[i%9]));
 check(()=>assert.equal(new Set(b.points.map(v=>v.y*736+v.x)).size,b.bytes,'No duplicate fragment pixels'));
 check(()=>assert(b.points.every(v=>v.x>=0&&v.x<48&&v.y>=0&&v.y<24)));
 check(()=>assert.equal(b.points.length,b.bytes));
}
check(()=>{const changed=Buffer.from(exe);changed[p.offset(exe,p.routines[0])+11]=0xff;assert.throws(()=>p.decodeBlitter(changed,p.routines[0]),/Unsupported/);});
check(()=>assert.equal(world.report.cells,62*62));
check(()=>assert.equal(world.report.coveredPixels,world.report.writes,'Training cells tile without overwrites'));
check(()=>assert.equal(world.report.imageSha256,'1dd481c6f4f291e0288144bef96ff13f62f85a4a9dcebef5e85cf0b331156630','Local blended preview regression, not an original screenshot'));
// The known first Training scene exercises 17 slope/seam codes.
check(()=>assert.equal(Object.keys(world.report.shapeCounts).length,17));
const app=path.join(__dirname,'bin/tanktics-world.exe'),capture=path.join(__dirname,'world-assets/native-center.bmp');
for(const args of [['--self-test'],['--smoke'],['--capture',capture]]){
 const r=cp.spawnSync(app,args,{encoding:'utf8',timeout:30000,windowsHide:true});
 check(()=>assert.equal(r.status,0,r.stderr||r.error?.message));if(r.stdout.trim())console.log(r.stdout.trim());
}
const bmp=fs.readFileSync(capture),start=bmp.readUInt32LE(10),width=bmp.readInt32LE(18),height=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(width*bpp/32)*4;
check(()=>assert.equal(width,640));check(()=>assert.equal(Math.abs(height),480));check(()=>assert([24,32].includes(bpp)));
const x=world.report.camera.startX,y=world.report.camera.startY;
const waterBytes=world.waterAsset.bytes,waterTexture=waterBytes.subarray(waterBytes.length-16384),waveOffset=32+world.waterAsset.focus.length*8+world.waterAsset.polygons.length*16;
const profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>waterBytes.readFloatLE(waveOffset+i*32+j*4)));
const reference=renderWater({pixels:world.pixels,width:world.report.width,camera:[x,y],polygons:world.waterAsset.polygons,dimension:world.t.outer,profiles,texture:waterTexture});
let compared=0;
for(let row=0;row<480;row++)for(let col=0;col<640;col++){
 const pixel=reference.view[row*640+col],q=start+(height>0?479-row:row)*stride+col*bpp/8;
 for(let c=0;c<3;c++)assert.equal(bmp[q+2-c],world.palette[pixel*3+c],`Streaming output pixel ${col},${row},${c}`);
 compared++;
}
check(()=>assert.equal(compared,307200));
fs.writeFileSync(path.join(__dirname,'world-assets/validation.json'),JSON.stringify({checks,nativeChecks:20,nativeWaterChecks:12,renderedPixels:compared,mismatches:0,previewSha256:g.sha(world.pixels),originalRuntimeComparison:false},null,2)+'\n');
console.log(`${checks} world-preview checks passed; ${compared} SDL readback pixels match terrain and water`);
