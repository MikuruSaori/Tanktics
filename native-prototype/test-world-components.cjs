'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareComponents}=require('./prepare-components.cjs'),{prepare}=require('./prepare-world.cjs'),{prepareIdle}=require('./prepare-idle.cjs');
const {stackAllowed,stackOffsets,integerGroundHeight,componentModel,instanceColors}=require('../scripts/tank-components.cjs');
const {renderScenery}=require('./world-scenery.cjs'),{renderWater}=require('./world-water.cjs'),{switchBlinkFrame,project}=require('./world-idle.cjs');
let checks=0,pixels=0;const check=f=>{f();checks++;};
const c=prepareComponents({write:false,quiet:true}),world=prepare({write:false,quiet:true}),idle=prepareIdle({write:false,quiet:true});
check(()=>assert.deepEqual(c.parts.map(p=>p.modelId),[0,8,60,2,4,37,6]));
check(()=>assert.equal(c.sprites.length,152));
check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-components.bin')).equals(c.bytes)));
check(()=>assert.equal(c.parts[5].collision[2],-72*256));
check(()=>assert.throws(()=>componentModel(Buffer.alloc(8),0,0)));
for(const p of c.parts){check(()=>assert.equal(p.position[1]+p.collision[2],c.ground[p.gridPosition[0]*c.dimension+p.gridPosition[2]]));check(()=>assert.equal(p.frames.length,16));}
const [tracks,engine,radar,,,weapon]=c.parts;
const recolored=instanceColors(radar.model,0);
check(()=>assert(recolored.faces.slice(0,4).every(f=>f.color===0)));
check(()=>assert.deepEqual(recolored.faces.slice(4),radar.model.faces.slice(4)));
check(()=>assert(radar.model.faces.slice(0,4).every(f=>f.color===102),'Original shared model stays immutable'));
check(()=>assert.throws(()=>instanceColors(radar.model,256)));
const fixture={faces:[{color:102,flags:0},{color:102,flags:2},{color:102,flags:0}]};
check(()=>assert.deepEqual(instanceColors(fixture,7).faces.map(f=>f.color),[7,102,102],'Stop at textured or non-placeholder face'));
for(const [lower,upper,expected] of [[[tracks],engine,true],[[engine],weapon,true],[[tracks],weapon,false],[[tracks],radar,false],[[tracks,engine],weapon,true],[[tracks,engine,weapon],radar,true],[[tracks,engine,weapon,radar],engine,false],[[tracks,engine,weapon],engine,false],[[tracks,engine],tracks,false],[[tracks],{...engine,era:1},false],[[tracks],{...engine,era:5},true],[[tracks],{...engine,state:1},false],[[tracks],{...engine,attached:true},false],[Array(10).fill(engine),weapon,false]])check(()=>assert.equal(stackAllowed(lower,upper),expected));
check(()=>assert.deepEqual(stackOffsets([tracks,engine,weapon,radar]),[0,25856,66048,118528]));
for(let shape=0;shape<47;shape++)check(()=>assert(Number.isInteger(integerGroundHeight(7,shape,[0,0,31,31,31,-31,-31,-31]))));
check(()=>assert.equal(integerGroundHeight(7,0,[0,0,31,31,31,-31,-31,-31]),7*0x3144));
const bytes=world.waterAsset.bytes,texture=bytes.subarray(bytes.length-16384),wave=32+world.waterAsset.focus.length*8+world.waterAsset.polygons.length*16,profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>bytes.readFloatLE(wave+i*32+j*4)));
const app=path.join(__dirname,'bin/tanktics-world.exe'),out=path.join(__dirname,'world-research'),samples=[];
for(let id=0;id<7;id++)for(const [dx,dz,turn] of [[0,0,0],[1,0,0],[0,1,4]])samples.push({id,dx,dz,turn,tick:37});
for(let turn=1;turn<16;turn++)samples.push({id:0,dx:0,dz:0,turn,tick:0});
samples.push({assembly:true,id:0,dx:0,dz:0,turn:0,tick:37});
const round=v=>v<0?-Math.round(-v):Math.round(v);
for(const [index,s] of samples.entries()){
 const poses=c.parts.map(p=>({x:p.gridPosition[0],y:p.gridPosition[1],z:p.gridPosition[2],turn:0}));
 if(s.assembly){const ids=[0,1,5,2],offsets=stackOffsets(ids.map(id=>c.parts[id]));ids.forEach((id,i)=>{poses[id]={...poses[0],y:poses[0].y+offsets[i]/65536};});}
 else {const p=c.parts[s.id],pose=poses[s.id];pose.x+=s.dx;pose.z+=s.dz;if(s.dx||s.dz)pose.y=(c.ground[pose.x*c.dimension+pose.z]-p.collision[2])/65536;pose.turn=s.turn;}
 const selected=poses[s.id],focus=project([selected.x,selected.y,selected.z],c.dimension),camera=[Math.max(0,Math.min(world.report.width-640,Math.trunc(focus.x)-320)),Math.max(0,Math.min(world.report.height-480,Math.trunc(focus.y)-240))];
 const instances=[...c.staticInstances];
 for(const [id,p] of c.parts.entries()){const pose=poses[id],f=p.frames[pose.turn],dx=pose.x-p.gridPosition[0],dz=pose.z-p.gridPosition[2],dy=pose.y-p.gridPosition[1];instances.push({sprite:f.sprite,x:f.x+round((dx-dz)*24),y:f.y+round((dx+dz)*12-dy*(6*7.9289566e-05*65536)),depth:(pose.x+pose.z)*156+pose.y*128});}
 instances.sort((a,b)=>a.depth-b.depth);
 const file=path.join(out,`components-test-${index}.bmp`),args=s.assembly?['--capture-assembly',file,String(s.tick)]:['--capture-components',file,...[s.id,s.dx,s.dz,s.turn,s.tick].map(String)],r=cp.spawnSync(app,args,{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,0,r.stderr||r.error?.message));
 const ref=renderWater({pixels:world.pixels,width:world.report.width,camera,polygons:world.waterAsset.polygons,dimension:world.t.outer,profiles,texture,tick:s.tick}).view;
 renderScenery(ref,{sprites:switchBlinkFrame(s.tick*33)?idle.blinkSprites:idle.sprites,instances:idle.back},camera);renderScenery(ref,{sprites:c.sprites,instances},camera);
 const bmp=fs.readFileSync(file),offset=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp));
 for(let y=0;y<480;y++)for(let x=0;x<640;x++){const q=offset+(h>0?479-y:y)*stride+x*bpp/8;for(let channel=0;channel<3;channel++)assert.equal(bmp[q+2-channel],world.palette[ref[y*640+x]*3+channel],`Component capture ${index}: ${x},${y},${channel}`);pixels++;}
}
for(const args of [[-1,0,0,0,0],[7,0,0,0,0],[0,-128,0,0,0],[0,0,0,16,0],[0,0,0,0,-1]]){const r=cp.spawnSync(app,['--capture-components',path.join(out,'component-invalid.bmp'),...args.map(String)],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,1));}
fs.writeFileSync(path.join(out,'components-validation.json'),JSON.stringify({checks,pixels,captures:samples.length,mismatches:0,originalRuntimeComparison:false},null,2)+'\n');
console.log(`${checks} component checks passed; ${pixels} native pixels matched in ${samples.length} captures.`);
