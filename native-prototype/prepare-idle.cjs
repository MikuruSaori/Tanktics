'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs'),{candidates}=require('../scripts/training-idle-assets.cjs');
const {spriteAliases,parseSpriteTable,spriteTexture,extractSprite,switchIdleFrames,switchIdleTiming}=require('../scripts/scene-sprites.cjs');
const {prepare}=require('./prepare-world.cjs'),{prepareScenery}=require('./prepare-scenery.cjs'),{encodeScenery}=require('./world-scenery.cjs'),{rotate,meshImage}=require('./world-idle.cjs');
function prepareIdle({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),manifest=archive.parse(data),inventory=inspect(data),scene=inventory.levels.find(l=>l.selector==='L:24'),records=candidates(scene),world=prepare({write:false,quiet:true}),trees=prepareScenery({write:false,quiet:true});
 const entry=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e,'Missing resource '+selector);return data.subarray(e.offset,e.offset+e.size);};
 const model=id=>{const m=modelLocation(id);return inventory.banks.find(b=>b.selector===m.selector).models[m.index];};
 const aliases=spriteAliases(exe),table=parseSpriteTable(entry('21:0')),objects=[];
 for(const record of records){const b=Buffer.from(record.orientationBytes,'hex'),mode=b.readUInt32LE(0),yaw=b.readInt16LE(6);assert([0,2].includes(mode)&&b.readInt16LE(4)===0&&b.readInt16LE(8)===0,'Unsupported idle orientation');
  if(record.reader==='0x437230'){assert(record.type===0&&record.variant===0,'Unsupported Training panel');objects.push({...record,modelId:64,position:record.gridPosition,yaw,kind:'wooden-panel',queue:3});}
  else if(record.reader==='0x4372e0'){assert(record.type===0,'Unsupported Training switch era');objects.push({...record,modelId:70,position:record.gridPosition,yaw,kind:'switch',queue:1});}
  else {assert(record.type===0&&yaw===0,'Unsupported compound gate');const [x,,z]=record.gridPosition,q=x*world.t.inner+z;assert(Number.isInteger(q)&&world.codes[q]===0,'Compound gate needs supported flat integer anchor');const height=world.t.heights[q]*0x3144/65536;
   // 0x486600: towers at +/-0x31999/65536, leaves at +/-0x1e666/65536;
   // each component origin is ground minus its own minimum Y bound.
   for(const [modelId,distance,kind] of [[67,-0x31999/65536,'gate-post'],[66,3.0999908,'gate-post'],[68,-0x1e666/65536,'gate-leaf'],[69,1.8999939,'gate-leaf']]){const m=model(modelId),v=rotate([distance,0,0],yaw),minimumY=Math.min(...m.vertices.map(v=>v[1]))/256;objects.push({...record,modelId,position:[x+v[0],height-minimumY,z+v[2]],yaw,kind,queue:3});}
  }
 }
 const sprites=trees.sprites.slice(),front=trees.instances.map(o=>({...o,depth:o.depth/65536})),back=[],placements=[];
 for(const o of objects){let im;
  if(aliases[o.modelId]!==65535){const s=table[aliases[o.modelId]],cut=extractSprite(entry('11:'+spriteTexture(s)),s); // Serialized Y is already the sprite origin, not ground.
   const center=require('./world-idle.cjs').project(o.position,world.t.outer);im={...s,...cut,x:Math.trunc(center.x)-Math.floor(cut.width/2),y:Math.trunc(center.y)-Math.ceil(cut.height/2),depth:center.depth};
  }else{const m=model(o.modelId),textures={};for(const f of m.faces)if(f.flags&2)textures[f.texturePage]=entry('11:'+(21+f.texturePage));im=meshImage(m,textures,o.position,o.yaw,world.t.outer);}
  const sprite=sprites.length;sprites.push(im);const placed={...o,x:im.x,y:im.y,sprite,depth:im.depth};placements.push(placed);(o.queue===1?back:front).push(placed);
 }
 front.sort((a,b)=>a.depth-b.depth);
 const frames=switchIdleFrames(data,manifest),blinkSprites=sprites.slice();for(const o of back){assert(sprites[o.sprite].pixels.equals(frames[0].pixels),'Switch startup frame mismatch');blinkSprites[o.sprite]={...sprites[o.sprite],pixels:frames[1].pixels};}
 const frontBytes=encodeScenery(sprites,front),backBytes=encodeScenery(sprites,back),blinkBytes=encodeScenery(blinkSprites,back),report={level:'L:24',sourceRecords:records.length,renderedObjects:objects.length,panels:12,compoundGates:2,gateComponents:8,switches:9,retainedTrees:200,placements,switchFrames:{resource:'11:25',animation:'stoneswoff',...switchIdleTiming(exe)},limitations:['Idle appearance only; gates, switches, collision, scripts and dynamic entities do not operate.','Recovered model selection, serialized transforms, compound offsets, texture relocation and queue classes; mesh rasterization uses affine sampling, a per-object Z buffer and no original lighting or shadows.','Mesh projection uses the accepted terrain scale; exact original matrix rounding, clipping, face ordering and shading remain unverified.','Queue-1 switches are drawn after water; exact interleaving within unsorted queue 1 is unverified. Queue-3 uses portable object-center sorting, not original per-face sorting.']};
 if(write){const out=path.join(__dirname,'world-assets');fs.writeFileSync(path.join(out,'training1-idle-front.bin'),frontBytes);fs.writeFileSync(path.join(out,'training1-idle-back.bin'),backBytes);fs.writeFileSync(path.join(out,'training1-idle-blink.bin'),blinkBytes);fs.writeFileSync(path.join(out,'idle-manifest.json'),JSON.stringify(report,null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify({...report,placements:placements.length}));return {sprites,blinkSprites,front,back,frontBytes,backBytes,blinkBytes,report};
}
if(require.main===module)prepareIdle();module.exports={prepareIdle};
