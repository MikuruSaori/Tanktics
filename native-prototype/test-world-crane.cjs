'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareCrane}=require('./prepare-crane.cjs'),{prepareComponents}=require('./prepare-components.cjs'),{prepareIdle}=require('./prepare-idle.cjs'),{prepare}=require('./prepare-world.cjs');
const {renderScenery}=require('./world-scenery.cjs'),{renderWater,textureBytes}=require('./world-water.cjs'),{project,rotate}=require('./world-idle.cjs');
// Match the established mesh raster in local coordinates. The older meshImage
// adds the world origin before triangle evaluation, changing exact edge ties
// through floating-point cancellation at some headings.
function localMesh(model,texture,yaw){
 const vertices=model.vertices.map(v=>{const [x,y,z]=rotate(v.map(n=>n/256),yaw);return {x:(x-z)*24,y:(x+z)*12-y*(6*7.9289566e-05*65536),depth:(x+z)*156+y*128};});
 const x=Math.floor(Math.min(...vertices.map(v=>v.x))),y=Math.floor(Math.min(...vertices.map(v=>v.y))),width=Math.ceil(Math.max(...vertices.map(v=>v.x)))-x+1,height=Math.ceil(Math.max(...vertices.map(v=>v.y)))-y+1,pixels=Buffer.alloc(width*height),coverage=Buffer.alloc(width*height),depth=new Float64Array(width*height).fill(-Infinity),edge=(a,b,px,py)=>(b.x-a.x)*(py-a.y)-(b.y-a.y)*(px-a.x);
 function triangle(a,b,c,face){let area=edge(a,b,c.x,c.y);if(!area)return;if(area<0){[b,c]=[c,b];area=-area;}for(let py=Math.max(y,Math.floor(Math.min(a.y,b.y,c.y)));py<=Math.min(y+height-1,Math.ceil(Math.max(a.y,b.y,c.y)));py++)for(let px=Math.max(x,Math.floor(Math.min(a.x,b.x,c.x)));px<=Math.min(x+width-1,Math.ceil(Math.max(a.x,b.x,c.x)));px++){const wa=edge(b,c,px+.5,py+.5),wb=edge(c,a,px+.5,py+.5),wc=edge(a,b,px+.5,py+.5);if(wa<0||wb<0||wc<0)continue;const at=(py-y)*width+px-x,z=(wa*a.depth+wb*b.depth+wc*c.depth)/area;if(z<depth[at])continue;pixels[at]=face.flags&2?texture[(Math.floor((wa*a.v+wb*b.v+wc*c.v)/area)&255)*256+(Math.floor((wa*a.u+wb*b.u+wc*c.u)/area)&255)]:face.color;coverage[at]=1;depth[at]=z;}}
 for(const face of model.faces){const v=face.indices.map((n,i)=>({...vertices[n],u:face.uv[i][0],v:face.uv[i][1]}));triangle(v[0],v[1],v[2],face);if(v.length===4)triangle(v[0],v[2],v[3],face);}return {x,y,width,height,pixels,coverage};
}
let checks=0,pixels=0;const check=f=>{f();checks++;},v=prepareCrane({write:false,quiet:true}),c=prepareComponents({write:false,quiet:true}),idle=prepareIdle({write:false,quiet:true}),world=prepare({write:false,quiet:true});
check(()=>{assert.equal(v.playerColor,66);assert.deepEqual([...world.palette.subarray(66*3,66*3+3)],[252,0,0]);});
const rawBirds=require('../scripts/inspect-scene-models.cjs').inspect(fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'))).banks.find(b=>b.selector==='12:1').models;
for(const model of v.birdModels.slice(1))check(()=>{const source=rawBirds[model.index];let prefix=0;while(prefix<source.faces.length&&source.faces[prefix].color===102&&!(source.faces[prefix].flags&2))prefix++;assert.equal(prefix,3);assert.deepEqual(model.vertices,source.vertices);for(let i=0;i<source.faces.length;i++)assert.deepEqual(model.faces[i],i<prefix?{...source.faces[i],color:66}:source.faces[i]);});
check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-crane.bin')).equals(v.bytes)));
check(()=>assert.equal(v.model.index,71));check(()=>assert(v.image.coverage.includes(0)&&v.image.coverage.includes(1)));
// Companion meshes preserve every source position, polygon and UV. Different
// topology between poses rules out treating these as a single vertex skeleton.
check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-bird-meshes.bin')).equals(v.birdBytes)));
check(()=>assert.deepEqual(v.birdModels.map(m=>m.index),Array.from({length:14},(_,i)=>71+i)));
check(()=>assert.equal(v.birdBytes.toString('ascii',0,4),'TNPM'));
check(()=>assert.deepEqual([4,8,12,16].map(p=>v.birdBytes.readUInt32LE(p)),[1,14,1,512]));
let birdPos=20+1024+65536;const birdInteger=()=>{assert(birdPos+4<=v.birdBytes.length);const n=v.birdBytes.readInt32LE(birdPos);birdPos+=4;return n;};
for(const model of v.birdModels)check(()=>{assert.deepEqual(Array.from({length:4},birdInteger),[model.index,model.vertices.length,model.faces.length,0]);for(const vertex of model.vertices)assert.deepEqual(Array.from({length:3},birdInteger),vertex);for(const face of model.faces){assert.deepEqual(Array.from({length:4},birdInteger),[face.flags,face.color,face.flags&2?0:-1,face.indices.length]);for(let i=0;i<4;i++)assert.deepEqual(Array.from({length:3},birdInteger),i<face.indices.length?[face.indices[i],...face.uv[i]]:[0,0,0]);}});
check(()=>assert.equal(birdPos,v.birdBytes.length));
check(()=>assert(new Set(v.birdModels.slice(1).map(m=>m.positionCount)).size>1));
check(()=>assert.equal(v.animation.birdDescriptor,27));
check(()=>assert.deepEqual(v.animation.birdFrames,Array.from({length:13},(_,i)=>({model:72+i,dwell:1}))));
check(()=>assert.deepEqual(v.animation.magnetDescriptor,[0,7,129]));
check(()=>assert.deepEqual(v.animation.magnetMatrices.map(m=>[m[0],m[5],m[10]]),[[65536,65536,65536],[72089,65536,52428],[65536,65536,65536],[58982,65536,78643],[65536,65536,65536],[63897,67174,63897],[62259,68812,62259]]));
const app=path.join(__dirname,'bin/tanktics-world.exe'),out=path.join(__dirname,'world-research');
const water=world.waterAsset,b=water.bytes,texture=textureBytes(b),wave=32+water.focus.length*8+water.polygons.length*16,profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>b.readFloatLE(wave+i*32+j*4)));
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
// Stationary captures compare every covered source bird/magnet pixel directly
// with SDL output. Root transforms and camera truncation match the established
// scene adapter; source mesh topology, UVs and animated scale come from files.
const birdCases=[...Array.from({length:13},(_,tick)=>[tick,0,0]),...[1024,2048,3072].map(yaw=>[0,yaw,0]),...Array.from({length:7},(_,tick)=>[tick+1,1024,1])],birdTexture=v.birdBytes.subarray(20+1024,20+1024+65536);let birdPixels=0,magnetPixels=0;
for(const [tick,yaw,carrying] of birdCases){
 const file=path.join(out,`bird-validation-${tick}-${yaw}-${carrying}.bmp`),r=cp.spawnSync(app,['--capture-bird',file,String(tick),String(yaw),...(carrying?['1']:[])],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,0,r.stderr||r.error?.message));
 const capture=JSON.parse(r.stdout.split(/\r?\n/).find(line=>line.startsWith('{"frame"')));check(()=>assert.equal(capture.frame,tick%13));
 check(()=>assert.equal(capture.magnetFrame,carrying?(tick-1)%7:0));
 const bmp=fs.readFileSync(file),start=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;check(()=>assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp)));
 const matrix=v.animation.magnetMatrices[capture.magnetFrame],magnet=carrying?{...v.model,vertices:v.model.vertices.map(vertex=>vertex.map((n,i)=>n*matrix[[0,5,10][i]]/65536))}:v.model;
 const composite=new Map();
 for(const [kind,model,heading,height] of [['magnet',magnet,(yaw+2048)&4095,capture.root[1]],['bird',v.birdModels[1+tick%13],yaw,capture.bodyY]]){
  const image=localMesh(model,birdTexture,heading),dx=image.x,dy=image.y,root=project([capture.root[0],height,capture.root[2]],c.dimension),rootX=round(root.x)-Math.trunc(capture.camera[0]),rootY=round(root.y)-Math.trunc(capture.camera[1]);
  for(let y=0;y<image.height;y++)for(let x=0;x<image.width;x++){const at=y*image.width+x;if(image.coverage[at])composite.set((rootY+dy+y)*640+rootX+dx+x,{color:image.pixels[at],kind});}
 }
 check(()=>{for(const [at,{color,kind}] of composite){const sx=at%640,sy=Math.floor(at/640);assert(sx>=0&&sx<640&&sy>=90&&sy<480);const q=start+(h>0?479-sy:sy)*stride+sx*bpp/8;for(let channel=0;channel<3;channel++)assert.equal(bmp[q+2-channel],world.palette[color*3+channel],`${kind} source/native tick ${tick}, yaw ${yaw}, carry ${carrying}, pixel ${sx},${sy}`);if(kind==='bird')birdPixels++;else magnetPixels++;}});
}
const input=cp.spawnSync(app,['--crane-input-test'],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(input.status,0,input.stderr||input.error?.message));check(()=>assert.match(input.stdout,/42 native SDL crane input checks passed/));
fs.writeFileSync(path.join(out,'crane-validation.json'),JSON.stringify({checks,pixels,captures:5,sceneRows:[90,479],birdCaptures:birdCases.length,birdPixels,magnetPixels,mismatches:0,originalRuntimeComparison:false},null,2)+'\n');
console.log(`${checks} crane asset/render checks passed; ${pixels} scene pixels matched across five captures; ${birdPixels} bird and ${magnetPixels} magnet pixels matched across ${birdCases.length} captures; 42 SDL input checks passed.`);
