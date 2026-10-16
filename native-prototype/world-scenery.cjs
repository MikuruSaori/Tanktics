'use strict';
const assert=require('assert');
// Only the exact cell-center branch of 0x4ae290 is needed for grid scenery.
const centerRules=[
 [0,0],[1,3],[1,2],[1,7],[0,6],[-1,8],[-1,1],[-1,4],[0,5],
 [0,0],[1,3],[1,2],[1,7],[0,6],[-1,8],[-1,1],[-1,4],[0,5],
 [0,0],[1,3],[1,2],[1,7],[0,6],[-1,8],[-1,1],[-1,4],[0,5],
 [1,6],[0,1],[0,2],[-1,5],[1,7],[0,0],[0,0],[-1,4],[0,3],
 [0,5],[1,0],[1,2],[-1,0],[-1,1],[0,8],[0,6],[-1,4],[-1,3],[1,7],[1,8]];
function centerHeight(base,shape,lookup){
 assert(Number.isInteger(shape)&&shape>=0&&shape<centerRules.length,'Unsupported scenery slope');
 const [add,table]=centerRules[shape],fraction=table?lookup[table-1]:0;
 // 0x4ab1f0(16,15,table), followed by signed arithmetic shift.
 return Math.floor(((base+add)*32+fraction)*0x3144/32);
}
function placement(x,y,height,sprite,dimension){
 // 0x476000 sprite bounds: half of the inclusive-coordinate difference.
 // 0x4227b0 uses x87 rounding; the portable reconstruction uses nearest-even
 // after float32 stores. Original intermediate x87 precision remains a limit.
 const round=v=>{const f=Math.floor(v),d=v-f;return d===.5?(f%2?f+1:f):Math.round(v);};
 const scale=0x21f0ed,minimumY=round(Math.fround(Math.fround(-Math.floor((sprite.height-1)/2)*65536)/scale)*65536);
 const worldY=height-minimumY;
 const elevation=round(Math.fround(Math.fround(worldY)*Math.fround(7.9289566e-05))*65536);
 const vertical=round(Math.fround(6*elevation));
 const cy=Math.trunc(((x+y+1)*12*65536-vertical)/65536)+31*6+48;
 const cx=(x-y)*24+(dimension-1)*24+48;
 return {x:cx-Math.floor(sprite.width/2),y:cy-Math.ceil(sprite.height/2),centerX:cx,centerY:cy,worldY,
  // Relative view-Z direction from 0x405310, eye-target=(10,8.24,10).
  // Translation is common to all objects; retain fractional depth for sorting.
  depth:(x+y+1)*65536*156+worldY*128};
}
function encodeScenery(sprites,instances){
 assert(sprites.length>0&&sprites.length<=215&&instances.length<=512,'Invalid scenery counts');
 const masked=sprites.some(s=>s.coverage),h=Buffer.alloc(16);h.write('TNSC');h.writeUInt32LE(masked?2:1,4);h.writeUInt32LE(sprites.length,8);h.writeUInt32LE(instances.length,12);
 const descriptors=Buffer.alloc(sprites.length*16),pixels=[];let offset=0;
 sprites.forEach((s,i)=>{assert.equal(s.pixels.length,s.width*s.height);const coverage=masked?(s.coverage||Buffer.from(Array.from(s.pixels,v=>v?1:0))):null;if(coverage)assert(coverage.length===s.pixels.length&&coverage.every(v=>v===0||v===1),'Invalid scenery coverage');const length=s.pixels.length*(masked?2:1);[s.width,s.height,offset,length].forEach((v,j)=>descriptors.writeUInt32LE(v,i*16+j*4));pixels.push(s.pixels);if(masked)pixels.push(coverage);offset+=length;});
 const records=Buffer.alloc(instances.length*12);instances.forEach((o,i)=>{records.writeInt32LE(o.x,i*12);records.writeInt32LE(o.y,i*12+4);records.writeUInt32LE(o.sprite,i*12+8);});
 return Buffer.concat([h,descriptors,records,...pixels]);
}
function renderScenery(view,scene,camera,{width=640,height=480}={}){
 assert.equal(view.length,width*height,'Invalid scenery viewport');let writes=0;const changed=new Uint8Array(view.length);
 for(const o of scene.instances){const s=scene.sprites[o.sprite],dx=o.x-camera[0],dy=o.y-camera[1];
  for(let y=Math.max(0,-dy);y<Math.min(s.height,height-dy);y++)for(let x=Math.max(0,-dx);x<Math.min(s.width,width-dx);x++){
   const k=y*s.width+x,value=s.pixels[k];if(!(s.coverage?s.coverage[k]:value))continue;const at=(y+dy)*width+x+dx;view[at]=value;changed[at]=1;writes++;
  }
 }return {view,changed,writes};
}
module.exports={centerRules,centerHeight,placement,encodeScenery,renderScenery};
