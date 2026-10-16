'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareInteractions}=require('./prepare-interactions.cjs'),{prepareComponents}=require('./prepare-components.cjs'),{prepareIdle}=require('./prepare-idle.cjs'),{prepare}=require('./prepare-world.cjs');
const {stackOffsets}=require('../scripts/tank-components.cjs'),{renderScenery}=require('./world-scenery.cjs'),{renderWater}=require('./world-water.cjs');
let checks=0,pixels=0;const check=f=>{f();checks++;};const v=prepareInteractions({write:false,quiet:true}),c=prepareComponents({write:false,quiet:true}),idle=prepareIdle({write:false,quiet:true}),world=prepare({write:false,quiet:true});
check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-interactions.bin')).equals(v.bytes)));
check(()=>assert.deepEqual(v.switches.map(s=>s.variant),[1,1,1,0,1,1,1,1,2]));
check(()=>assert.equal(v.switches[8].duration,240));check(()=>assert.equal(v.switches[8].gate,0));
check(()=>assert.equal(v.report.named[18].name,'swithch6'));
for(const l of v.leaves){const original=idle.sprites[l.sourceSprite],frame=v.sprites[l.frames[0].sprite];check(()=>assert(frame.pixels.equals(original.pixels)&&frame.coverage.equals(original.coverage),'Zero-angle gate matches accepted closed artwork'));check(()=>assert.equal(l.frames.length,19));}
const water=world.waterAsset,bytes=water.bytes,texture=bytes.subarray(bytes.length-16384),wave=32+water.focus.length*8+water.polygons.length*16,profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>bytes.readFloatLE(wave+i*32+j*4)));
const out=path.join(__dirname,'world-research'),app=path.join(__dirname,'bin/tanktics-world.exe'),samples=[];
for(let id=0;id<9;id++){samples.push({id,on:0,off:0,view:0});samples.push({id,on:1,off:0,view:0});samples.push({id,on:1,off:260,view:0});}
for(const [on,off] of [[1,0],[9,0],[10,0],[18,0],[19,0],[1,239],[1,240],[1,241],[1,248],[1,249],[1,258],[1,259],[241,0],[242,0]])samples.push({id:8,on,off,view:1});
const round=v=>v<0?-Math.round(-v):Math.round(v);
for(const [index,sample] of samples.entries()){
 const {id,on,off,view}=sample,sw=v.switches[id];let active=false,count=0,gatePosition=0,opening=false,closing=false,closed=true;
 for(let tick=0;tick<on+off;tick++){
  const pulse=tick<on&&(sw.variant===2||tick===0);
  if(sw.variant===2){if(pulse&&!active){active=true;count=sw.duration;}if(active){if(count)count--;else active=false;}}
  else if(pulse)active=true;
  if(id===8){if(active&&closed&&!opening){opening=true;closing=false;}if(opening){if(gatePosition===18){opening=false;closed=false;}else gatePosition++;}if(!active&&!closed&&!closing){opening=false;closing=true;}if(closing){if(gatePosition===0){closing=false;closed=true;}else gatePosition--;}}
 }
 const poses=c.parts.map(p=>({x:p.gridPosition[0],y:p.gridPosition[1],z:p.gridPosition[2]})),ids=[0,1,5,2],offsets=stackOffsets(ids.map(i=>c.parts[i])),x=sw.x+(off?(sw.x>56?-4:4):0),z=sw.z,baseY=(c.ground[x*c.dimension+z]-c.parts[0].collision[2])/65536;
 ids.forEach((i,k)=>poses[i]={x,y:baseY+offsets[k]/65536,z});
 const sprites=[...c.sprites,...v.sprites],instances=c.staticInstances.map(o=>({...o}));
 for(const l of v.leaves){const target=instances.find(o=>o.sprite===l.sourceSprite),f=l.frames[l.gate===0?gatePosition:0];Object.assign(target,{sprite:c.sprites.length+f.sprite,x:f.x,y:f.y});}
 for(const [i,p] of c.parts.entries()){const pose=poses[i],f=p.frames[0],dx=pose.x-p.gridPosition[0],dz=pose.z-p.gridPosition[2],dy=pose.y-p.gridPosition[1];instances.push({sprite:f.sprite,x:f.x+round((dx-dz)*24),y:f.y+round((dx+dz)*12-dy*(6*7.9289566e-05*65536)),depth:(pose.x+pose.z)*156+pose.y*128});}instances.sort((a,b)=>a.depth-b.depth);
 const back=idle.back.map(o=>({...o})),backSprites=[...idle.sprites,v.sprites[0]];if(active)back[id].sprite=idle.sprites.length;
 const target=idle.back[id],camera=view?[1900,900]:[Math.max(0,Math.min(world.report.width-640,target.x+31-320)),Math.max(0,Math.min(world.report.height-480,target.y+17-240))];
 const file=path.join(out,`interaction-test-${index}.bmp`),r=cp.spawnSync(app,['--capture-interaction',file,...[id,on,off,view].map(String)],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,0,r.stderr||r.error?.message));
 const ref=renderWater({pixels:world.pixels,width:world.report.width,camera,polygons:water.polygons,dimension:world.t.outer,profiles,texture,tick:0}).view;renderScenery(ref,{sprites:backSprites,instances:back},camera);renderScenery(ref,{sprites,instances},camera);
 const bmp=fs.readFileSync(file),offset=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp));
 for(let y=0;y<480;y++)for(let x=0;x<640;x++){const q=offset+(h>0?479-y:y)*stride+x*bpp/8;for(let channel=0;channel<3;channel++)assert.equal(bmp[q+2-channel],world.palette[ref[y*640+x]*3+channel],`Interaction ${index}: ${x},${y},${channel}`);pixels++;}
}
for(const values of [[-1,1,0,0],[9,1,0,0],[8,-1,0,0],[8,1,1001,0],[8,1,0,2]]){const r=cp.spawnSync(app,['--capture-interaction',path.join(out,'invalid-interaction.bmp'),...values.map(String)],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(r.status,1));}
fs.writeFileSync(path.join(out,'interaction-validation.json'),JSON.stringify({checks,pixels,captures:samples.length,mismatches:0,originalRuntimeComparison:false},null,2)+'\n');console.log(`${checks} switch/gate checks passed; ${pixels} native pixels matched across ${samples.length} captures.`);
