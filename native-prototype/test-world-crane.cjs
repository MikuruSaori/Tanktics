'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareCrane}=require('./prepare-crane.cjs'),{prepareComponents}=require('./prepare-components.cjs'),{prepareIdle}=require('./prepare-idle.cjs'),{prepare}=require('./prepare-world.cjs');
const {renderScenery}=require('./world-scenery.cjs'),{renderWater}=require('./world-water.cjs'),{project}=require('./world-idle.cjs');
let checks=0,pixels=0;const check=f=>{f();checks++;},v=prepareCrane({write:false,quiet:true}),c=prepareComponents({write:false,quiet:true}),idle=prepareIdle({write:false,quiet:true}),world=prepare({write:false,quiet:true});
check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-crane.bin')).equals(v.bytes)));
check(()=>assert.equal(v.model.index,71));check(()=>assert(v.image.coverage.includes(0)&&v.image.coverage.includes(1)));
const app=path.join(__dirname,'bin/tanktics-world.exe'),out=path.join(__dirname,'world-research');
const water=world.waterAsset,b=water.bytes,texture=b.subarray(b.length-16384),wave=32+water.focus.length*8+water.polygons.length*16,profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>b.readFloatLE(wave+i*32+j*4)));
const round=v=>v<0?-Math.round(-v):Math.round(v),minY=v.bytes.readInt32LE(20)/65536;
for(let stage=0;stage<5;stage++){
 const poses=c.parts.map(p=>({x:p.gridPosition[0],y:p.gridPosition[1],z:p.gridPosition[2]})),tracks=poses[0],top=id=>poses[id].y+c.parts[id].bounds[3]/65536;
 let claw={x:tracks.x,y:top(0)-minY+0.1,z:tracks.z};
 if(stage>=1){poses[1]={...tracks,y:top(0)-c.parts[1].bounds[2]/65536+0.8};claw={...tracks,y:top(1)-minY};}
 if(stage>=2)poses[1].y-=0.8;
 if(stage>=3){poses[2]={...tracks,y:top(1)-c.parts[2].bounds[2]/65536+0.8};claw={...tracks,y:top(2)-minY};poses[2].y-=0.8;}
 if(stage===4){poses[2].y+=0.5;claw={...tracks,y:top(2)-minY};}
 const focus=project([tracks.x,tracks.y,tracks.z],c.dimension),camera=[Math.max(0,Math.min(world.report.width-640,Math.trunc(focus.x)-320)),Math.max(0,Math.min(world.report.height-480,Math.trunc(focus.y)-240))],instances=[...c.staticInstances];
 for(const [id,p] of c.parts.entries()){const pose=poses[id],f=p.frames[0],dx=pose.x-p.gridPosition[0],dz=pose.z-p.gridPosition[2],dy=pose.y-p.gridPosition[1];instances.push({sprite:f.sprite,x:f.x+round((dx-dz)*24),y:f.y+round((dx+dz)*12-dy*(6*7.9289566e-05*65536)),depth:(pose.x+pose.z)*156+pose.y*128});}
 const q=project([claw.x,claw.y,claw.z],c.dimension),origin=project([0,0,0],c.dimension);instances.push({sprite:c.sprites.length,x:round(q.x)+v.image.x-origin.x,y:round(q.y)+v.image.y-origin.y,depth:q.depth});instances.sort((a,b)=>a.depth-b.depth);
 const file=path.join(out,`crane-validation-${stage}.bmp`),r=cp.spawnSync(app,['--capture-crane',file,String(stage)],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,0,r.stderr||r.error?.message));
 const ref=renderWater({pixels:world.pixels,width:world.report.width,camera,polygons:water.polygons,dimension:world.t.outer,profiles,texture,tick:0}).view;renderScenery(ref,{sprites:idle.sprites,instances:idle.back},camera);renderScenery(ref,{sprites:[...c.sprites,v.image],instances},camera);
 const bmp=fs.readFileSync(file),offset=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;check(()=>assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp)));
 // SDL diagnostic text occupies the upper90 rows; compare every remaining scene pixel.
 for(let y=90;y<480;y++)for(let x=0;x<640;x++){const q=offset+(h>0?479-y:y)*stride+x*bpp/8;for(let channel=0;channel<3;channel++)assert.equal(bmp[q+2-channel],world.palette[ref[y*640+x]*3+channel],`Crane ${stage}: ${x},${y},${channel}`);pixels++;}
}
for(const stage of ['-1','5']){const r=cp.spawnSync(app,['--capture-crane',path.join(out,'crane-invalid.bmp'),stage],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,1));}
const input=cp.spawnSync(app,['--crane-input-test'],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(input.status,0,input.stderr||input.error?.message));check(()=>assert.match(input.stdout,/42 native SDL crane input checks passed/));
fs.writeFileSync(path.join(out,'crane-validation.json'),JSON.stringify({checks,pixels,captures:5,sceneRows:[90,479],mismatches:0,originalRuntimeComparison:false},null,2)+'\n');
console.log(`${checks} crane asset/render checks passed; ${pixels} scene pixels matched across five captures; 42 SDL input checks passed.`);
