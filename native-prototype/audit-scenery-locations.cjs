'use strict';
// Read source records and the installed cache, then sweep the actual native viewer.
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepare}=require('./prepare-world.cjs'),{prepareScenery}=require('./prepare-scenery.cjs');
const {renderWater}=require('./world-water.cjs'),{renderScenery}=require('./world-scenery.cjs');
const g=require('../decode_graphics.cjs');
function audit(){
 const world=prepare({write:false,quiet:true}),scene=prepareScenery({write:false,quiet:true}),installed=fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-scenery.bin'));
 assert(installed.equals(scene.bytes),'Installed scenery cache differs from source-derived data');
 const dir=path.join(__dirname,'world-research'),app=path.join(__dirname,'bin/tanktics-world.exe');fs.mkdirSync(dir,{recursive:true});
 const {width,height}=world.report,full=Buffer.alloc(width*height*3),owner=new Int32Array(width*height).fill(-1),owners=new Uint32Array(scene.instances.length);
 for(const o of scene.instances){const s=scene.sprites[o.sprite];for(let y=0;y<s.height;y++)for(let x=0;x<s.width;x++)if(s.pixels[y*s.width+x]){const dx=o.x+x,dy=o.y+y;assert(dx>=0&&dx<width&&dy>=0&&dy<height);owner[dy*width+dx]=o.index;}}
 for(const id of owner)if(id>=0)owners[id]++;
 assert(owners.every(n=>n>0),'Some source scenery records have no final visible pixels');
 const bytes=world.waterAsset.bytes,texture=bytes.subarray(bytes.length-16384),wave=32+world.waterAsset.focus.length*8+world.waterAsset.polygons.length*16,profiles=Array.from({length:12},(_,i)=>Array.from({length:8},(_,j)=>bytes.readFloatLE(wave+i*32+j*4)));
 let invalidCamerasRejected=0;for(const [x,y,tick] of [[-1,0,0],[width-639,0,0],[0,-1,0],[0,height-479,0],[0,0,-1],[0,0,10001]]){const r=cp.spawnSync(app,['--capture-at',path.join(dir,'invalid-location.bmp'),String(x),String(y),String(tick)],{encoding:'utf8',timeout:30000,windowsHide:true});assert.equal(r.status,1,r.stderr);assert(/outside world bounds|Invalid inspection water tick/.test(r.stderr));invalidCamerasRejected++;}
 let compared=0;const captures=[];
 function capture(camera,name,copy=true){
  const file=path.join(dir,name+'.bmp'),args=['--capture-at',file,String(camera[0]),String(camera[1]),'0'],run=cp.spawnSync(app,args,{encoding:'utf8',timeout:30000,windowsHide:true});assert.equal(run.status,0,run.stderr||run.error?.message);
  const b=fs.readFileSync(file),offset=b.readUInt32LE(10),w=b.readInt32LE(18),h=b.readInt32LE(22),bits=b.readUInt16LE(28),stride=Math.ceil(w*bits/32)*4;assert(w===640&&Math.abs(h)===480&&[24,32].includes(bits));
  const ref=renderWater({pixels:world.pixels,width,camera,polygons:world.waterAsset.polygons,dimension:world.t.outer,profiles,texture}),paint=renderScenery(ref.view,scene,camera),rgb=Buffer.alloc(640*480*3);
  for(let y=0;y<480;y++)for(let x=0;x<640;x++){const at=y*640+x,q=offset+(h>0?479-y:y)*stride+x*bits/8;for(let c=0;c<3;c++){const value=b[q+2-c];assert.equal(value,world.palette[paint.view[at]*3+c],`Native location audit ${name} ${x},${y},${c}`);rgb[at*3+c]=value;if(copy)full[((camera[1]+y)*width+camera[0]+x)*3+c]=value;}compared++;}
  fs.writeFileSync(path.join(dir,name+'.png'),g.png(640,480,rgb));captures.push({camera,file:name+'.png'});
 }
 const xs=[0,640,1280,1920,width-640],ys=[0,480,960,height-480];for(const y of ys)for(const x of xs)capture([x,y],`scenery-audit-${x}-${y}`);
 // This bounds a real source-record grove, not newly invented placements.
 const grove=scene.instances.filter(o=>o.type===62&&o.gridX>=50&&o.gridX<=54&&o.gridY>=34&&o.gridY<=40);
 assert(grove.length>=16,'Expected source-record grove not found');const groveCamera=[1560,1000];capture(groveCamera,'scenery-lower-right-grove',false);
 fs.writeFileSync(path.join(dir,'scenery-full-map.png'),g.png(width,height,full));
 const marked=Buffer.from(full);function rectangle(x,y,w,h,color){for(let row=y;row<y+h;row++)for(let col=x;col<x+w;col++)if(row===y||row===y+h-1||col===x||col===x+w-1)for(let c=0;c<3;c++)marked[(row*width+col)*3+c]=color[c];}
 rectangle(world.report.camera.startX,world.report.camera.startY,640,480,[255,210,0]);rectangle(...groveCamera,640,480,[0,220,255]);fs.writeFileSync(path.join(dir,'scenery-full-map-marked.png'),g.png(width,height,marked));
 const result={level:'L:24',sourceAndInstalledInstances:scene.instances.length,visibleInstances:owners.filter(n=>n>0).length,comparedPixels:compared,invalidCamerasRejected,captures,grove:{count:grove.length,camera:groveCamera,records:grove.map(o=>({sourceIndex:o.index,sourceOffset:o.offset,grid:[o.gridX,o.gridY],type:o.type,modelId:o.modelId,screen:[o.x,o.y],visiblePixels:owners[o.index]}))},markers:{yellow:'Startup viewport',cyan:'Lower-right grove inspection viewport'},limitations:['All current 200 serialized grid-scenery records are accounted for; this is not proof that the original runtime never adds scenery.','Native captures agree with the source-derived compositor, not independently observed original-game coordinates.','The user-reported original-game missing-tree discrepancy remains open until the same area is compared.']};
 fs.writeFileSync(path.join(dir,'scenery-location-audit.json'),JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify({sourceInstances:result.sourceAndInstalledInstances,visibleInstances:result.visibleInstances,comparedPixels:compared,grove:grove.length,groveCamera,report:'native-prototype/world-research/scenery-location-audit.json'}));return result;
}
if(require.main===module)audit();module.exports={audit};
