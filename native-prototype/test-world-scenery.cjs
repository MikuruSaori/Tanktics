'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareScenery}=require('./prepare-scenery.cjs'),{prepare}=require('./prepare-world.cjs');
const {centerHeight,placement,renderScenery}=require('./world-scenery.cjs'),{renderWater}=require('./world-water.cjs');
let checks=0;const check=f=>{f();checks++;};
const scene=prepareScenery({write:false,quiet:true}),world=prepare({write:false,quiet:true});
check(()=>assert.equal(scene.instances.length,200));check(()=>assert.equal(scene.sprites.length,11));
check(()=>assert.equal(new Set(scene.instances.map(o=>o.index)).size,200));
check(()=>assert(scene.instances.every((o,i)=>!i||scene.instances[i-1].depth<=o.depth)));
check(()=>assert.equal(scene.instances.filter(o=>o.shape===0).length,192));
check(()=>assert.equal(centerHeight(7,0,scene.report.lookup),7*0x3144));
check(()=>assert.equal(centerHeight(7,2,scene.report.lookup),Math.floor((8*32-15)*0x3144/32)));
check(()=>assert.equal(centerHeight(7,4,scene.report.lookup),Math.floor((7*32-16)*0x3144/32)));
check(()=>assert.throws(()=>centerHeight(7,47,scene.report.lookup)));
check(()=>{const a=placement(10,10,7*0x3144,scene.sprites[0],63),b=placement(11,11,7*0x3144,scene.sprites[0],63);assert.equal(a.centerX,b.centerX);assert.equal(b.centerY-a.centerY,24);});
check(()=>{const a=placement(10,10,7*0x3144,scene.sprites[0],63),b=placement(10,10,8*0x3144,scene.sprites[0],63);assert(Math.abs(a.centerY-b.centerY-6)<=1);});
// Transparency and clipping are independent of original artwork and preparation.
const sample={sprites:[{width:2,height:2,pixels:Buffer.from([7,0,0,9])}],instances:[{x:-1,y:-1,sprite:0}]};
check(()=>assert.deepEqual([...renderScenery(Buffer.alloc(4,3),sample,[0,0],{width:2,height:2}).view],[9,3,3,3]));
check(()=>{sample.instances=[{x:1,y:1,sprite:0}];assert.deepEqual([...renderScenery(Buffer.alloc(4,3),sample,[0,0],{width:2,height:2}).view],[3,3,3,7]);});
check(()=>{sample.instances=[{x:2,y:2,sprite:0}];assert.deepEqual([...renderScenery(Buffer.alloc(4,3),sample,[0,0],{width:2,height:2}).view],[3,3,3,3]);});
check(()=>{const s={sprites:[{width:1,height:1,pixels:Buffer.from([7])},{width:1,height:1,pixels:Buffer.from([9])}],instances:[{x:0,y:0,sprite:0},{x:0,y:0,sprite:1}]};assert.equal(renderScenery(Buffer.alloc(1),s,[0,0],{width:1,height:1}).view[0],9);});
const asset=world.waterAsset.bytes,texture=asset.subarray(asset.length-16384),waveOffset=32+world.waterAsset.focus.length*8+world.waterAsset.polygons.length*16,profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>asset.readFloatLE(waveOffset+i*32+j*4)));
const dir=path.join(__dirname,'world-assets'),app=path.join(__dirname,'bin/tanktics-world.exe');fs.mkdirSync(dir,{recursive:true});
let pixels=0,changed=0;const captures=[];
function capture(type,tick){
 let camera=[world.report.camera.startX,world.report.camera.startY],args;
 const file=path.join(dir,`scenery-${type}-${tick}.bmp`);
 if(type<0)args=['--capture-scene',file];else {const o=scene.instances.find(o=>o.sprite===type),s=scene.sprites[type];camera=[Math.max(0,Math.min(world.report.width-640,o.x+Math.floor(s.width/2)-320)),Math.max(0,Math.min(world.report.height-480,o.y+Math.floor(s.height/2)-240))];args=['--capture-scenery',file,String(type),String(tick)];}
 const r=cp.spawnSync(app,args,{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,0,r.stderr||r.error?.message));
 const ref=renderWater({pixels:world.pixels,width:world.report.width,camera,polygons:world.waterAsset.polygons,dimension:world.t.outer,profiles,texture,tick}),paint=renderScenery(ref.view,scene,camera),bmp=fs.readFileSync(file),start=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp));
 for(let y=0;y<480;y++)for(let x=0;x<640;x++){const at=y*640+x,q=start+(h>0?479-y:y)*stride+x*bpp/8;for(let c=0;c<3;c++)assert.equal(bmp[q+2-c],world.palette[paint.view[at]*3+c],`Scenery ${type}, tick ${tick}: ${x},${y},${c}`);pixels++;changed+=paint.changed[at];}
 check(()=>assert(paint.changed.some(v=>v),'Scenery visible in inspection crop'));captures.push({type,tick,camera,writes:paint.writes,file:path.basename(file)});
}
capture(-1,0);for(let i=0;i<scene.sprites.length;i++)for(const tick of [0,37])capture(i,tick);
fs.writeFileSync(path.join(dir,'scenery-validation.json'),JSON.stringify({checks,pixels,sceneryPixels:changed,mismatches:0,captures,originalRuntimeComparison:false},null,2)+'\n');
console.log(`${checks} scenery checks passed; ${pixels} SDL pixels matched across ${captures.length} captures.`);
