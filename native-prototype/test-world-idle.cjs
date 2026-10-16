'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareIdle}=require('./prepare-idle.cjs'),{prepare}=require('./prepare-world.cjs'),{prepareScenery}=require('./prepare-scenery.cjs');
const {project,rotate,meshImage,switchBlinkFrame}=require('./world-idle.cjs'),{renderScenery,encodeScenery}=require('./world-scenery.cjs'),{renderWater}=require('./world-water.cjs');
const {candidates}=require('../scripts/training-idle-assets.cjs'),g=require('../decode_graphics.cjs');
let checks=0,pixels=0;const check=f=>{f();checks++;};
check(()=>assert.deepEqual(project([1,0,0],63),{x:1560,y:246,depth:156}));
check(()=>assert(Math.abs(rotate([1,2,3],1024)[0]-3)<1e-12));
check(()=>assert(Math.abs(rotate([1,2,3],1024)[2]+1)<1e-12));
check(()=>assert.deepEqual(rotate([1,2,3],4096),[1,2,3]));
check(()=>assert.throws(()=>candidates({objectGroups:{groups:[]}})));
const idle=prepareIdle({write:false,quiet:true}),trees=prepareScenery({write:false,quiet:true}),world=prepare({write:false,quiet:true}),placements=idle.report.placements;
check(()=>assert.equal(placements.length,29));check(()=>assert.equal(idle.front.length,220));check(()=>assert.equal(idle.back.length,9));
check(()=>assert.equal(placements.filter(o=>o.modelId===64).length,12));
for(const id of [66,67,68,69])check(()=>assert.equal(placements.filter(o=>o.modelId===id).length,2));
check(()=>assert(placements.filter(o=>o.modelId===70).every(o=>idle.sprites[o.sprite].name==='SPRITE_TYPE_SWITCH_STONEAGE')));
for(const layer of ['front','back','blink'])check(()=>assert(fs.readFileSync(path.join(__dirname,`bin/world-assets/training1-idle-${layer}.bin`)).equals(idle[layer+'Bytes'])));
for(const o of idle.back){const red=idle.sprites[o.sprite],orange=idle.blinkSprites[o.sprite];
 check(()=>assert.equal(red.pixels.reduce((n,v,i)=>n+(v!==orange.pixels[i]),0),108));
 check(()=>assert(red.pixels.every((v,i)=>!!v===!!orange.pixels[i]),'Switch blink preserves transparency'));
}
check(()=>assert.equal(g.sha(trees.bytes),'0e2d2c06718840f077f8c90eb21a92b9965c556e7b21d550f2eb1a7262036b5d'));
for(const o of trees.instances)check(()=>assert(idle.front.some(p=>p.sprite===o.sprite&&p.x===o.x&&p.y===o.y)));
for(const o of placements){check(()=>assert(idle.sprites[o.sprite].pixels.some(n=>n)));if(o.kind==='gate-post'||o.kind==='gate-leaf')check(()=>{assert.equal(o.gridPosition[0],58);assert([33,42].includes(o.gridPosition[2]));assert.equal(o.position[2],o.gridPosition[2]);});}
// Account for final visibility, including occlusion by the retained tree layer.
const owner=new Int16Array(world.report.width*world.report.height).fill(-1);
for(const o of [...idle.back,...idle.front]){const s=idle.sprites[o.sprite];for(let y=0;y<s.height;y++)for(let x=0;x<s.width;x++)if(s.coverage?s.coverage[y*s.width+x]:s.pixels[y*s.width+x]){const dx=o.x+x,dy=o.y+y;assert(dx>=0&&dy>=0&&dx<world.report.width&&dy<world.report.height);owner[dy*world.report.width+dx]=o.sprite;}}
const visible=new Set(owner);for(const o of placements)check(()=>assert(visible.has(o.sprite),'Idle object fully hidden: '+o.kind+' '+o.index));
// A synthetic mesh must be independent of face enumeration and reject bad spans.
const fixture={vertices:[[0,0,0],[256,0,0],[0,256,0],[0,0,256]],faces:[{indices:[0,1,2],uv:[[0,0],[0,0],[0,0]],color:7,flags:0},{indices:[0,2,3],uv:[[0,0],[0,0],[0,0]],color:9,flags:0}]};
check(()=>assert(meshImage(fixture,{},[3,2,3],0,63).pixels.equals(meshImage({...fixture,faces:fixture.faces.slice().reverse()},{},[3,2,3],0,63).pixels)));
check(()=>assert.throws(()=>meshImage(fixture,{},[NaN,0,0],0)));
check(()=>assert.throws(()=>meshImage({...fixture,vertices:fixture.vertices.map(v=>v.map(n=>n*100))},{},[0,0,0],0)));
// Black mesh faces must occlude a colored background; empty bounds must not.
for(const textured of [false,true]){
 const black=meshImage({...fixture,faces:fixture.faces.map(f=>({...f,color:0,flags:textured?2:0,texturePage:0}))},{0:Buffer.alloc(65536)},[3,2,3],0,63);
 check(()=>assert(black.coverage.some(v=>v===1)&&black.coverage.some(v=>v===0)));
 const view=Buffer.alloc(black.width*black.height,7);renderScenery(view,{sprites:[black],instances:[{x:0,y:0,sprite:0}]},[0,0],{width:black.width,height:black.height});
 check(()=>assert(view.every((v,i)=>v===(black.coverage[i]?0:7))));
 check(()=>assert.equal(encodeScenery([black],[{x:0,y:0,sprite:0}]).readUInt32LE(4),2));
}
check(()=>assert(placements.some(o=>{const s=idle.sprites[o.sprite];return s.coverage&&s.pixels.some((v,i)=>v===0&&s.coverage[i]===1);}),'Original idle meshes contain solid black pixels'));
check(()=>assert.throws(()=>encodeScenery([{width:1,height:1,pixels:Buffer.from([0]),coverage:Buffer.from([2])}],[])));
for(const [time,frame] of [[0,0],[48,0],[146,0],[147,1],[293,1],[294,0],[441,1],[1470000,0]])check(()=>assert.equal(switchBlinkFrame(time),frame));
check(()=>assert.throws(()=>switchBlinkFrame(-1)));check(()=>assert.throws(()=>switchBlinkFrame(NaN)));
check(()=>assert.deepEqual(idle.report.switchFrames,{resource:'11:25',animation:'stoneswoff',sequence:83,first:606,frames:2,frameTicks:3,loop:true,nominalTickMs:49}));
const bytes=world.waterAsset.bytes,texture=bytes.subarray(bytes.length-16384),wave=32+world.waterAsset.focus.length*8+world.waterAsset.polygons.length*16,profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>bytes.readFloatLE(wave+i*32+j*4)));
const out=path.join(__dirname,'world-research'),app=path.join(__dirname,'bin/tanktics-world.exe'),captures=[];
const cameras=[[world.report.camera.startX,world.report.camera.startY],...placements.map(o=>{const s=idle.sprites[o.sprite];return [Math.max(0,Math.min(world.report.width-640,o.x+Math.floor(s.width/2)-320)),Math.max(0,Math.min(world.report.height-480,o.y+Math.floor(s.height/2)-240))];})];
const samples=cameras.map((camera,index)=>({camera,tick:index%2?37:0}));for(const tick of [4,5,8,9,10000])samples.push({camera:[1800,1040],tick});
for(const [index,{camera,tick}] of samples.entries()){
 const file=path.join(out,`idle-test-${index}.bmp`),r=cp.spawnSync(app,['--capture-idle',file,...camera.map(String),String(tick)],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,0,r.stderr||r.error?.message));
 const ref=renderWater({pixels:world.pixels,width:world.report.width,camera,polygons:world.waterAsset.polygons,dimension:world.t.outer,profiles,texture,tick}).view;
 renderScenery(ref,{sprites:switchBlinkFrame(tick*33)?idle.blinkSprites:idle.sprites,instances:idle.back},camera);renderScenery(ref,{sprites:idle.sprites,instances:idle.front},camera);
 const bmp=fs.readFileSync(file),offset=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp));
 for(let y=0;y<480;y++)for(let x=0;x<640;x++){const q=offset+(h>0?479-y:y)*stride+x*bpp/8;for(let c=0;c<3;c++)assert.equal(bmp[q+2-c],world.palette[ref[y*640+x]*3+c],`Idle capture ${index}: ${x},${y},${c}`);pixels++;}
 captures.push({file:path.basename(file),camera,tick});
}
for(const args of [['-1','0','0'],['0','0','-1'],['0','0','10001'],[String(world.report.width-639),'0','0']]){const r=cp.spawnSync(app,['--capture-idle',path.join(out,'idle-invalid.bmp'),...args],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,1));}
fs.writeFileSync(path.join(out,'idle-validation.json'),JSON.stringify({checks,pixels,captures,mismatches:0,originalRuntimeComparison:false},null,2)+'\n');
console.log(`${checks} idle-object checks passed; ${pixels} native pixels matched in ${captures.length} captures.`);
