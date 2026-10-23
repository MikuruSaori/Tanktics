'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {inspect}=require('../scripts/inspect-scene-models.cjs');
const {parseSpriteTable,spriteAliases,spriteTexture,extractSprite}=require('../scripts/scene-sprites.cjs');
const {prepare,offset}=require('./prepare-world.cjs');
const {centerHeight,placement,encodeScenery}=require('./world-scenery.cjs');
function prepareScenery({write=true,quiet=false,level='L:24',world=null}={}){
 const def=require('./original-level.cjs').definition(level);
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),manifest=archive.parse(data),scene=inspect(data).levels.find(l=>l.selector===level);world=world||prepare({write:false,quiet:true,level});
 assert.equal(world.report.level,level,'Scenery/terrain level mismatch');
 const aliases=spriteAliases(exe),e=manifest.entries.find(e=>e.selector==='21:0'),table=parseSpriteTable(data.subarray(e.offset,e.offset+e.size)),ids=[...new Set(scene.scenery.map(o=>aliases[o.modelId]))].sort((a,b)=>a-b);
 const sprites=ids.map(id=>{const s=table[id];assert(s,'Missing scenery sprite');const resource='11:'+spriteTexture(s),e=manifest.entries.find(e=>e.selector===resource);assert(e,'Missing scenery texture');return {...s,...extractSprite(data.subarray(e.offset,e.offset+e.size),s),resource};});
 const lookup=Array.from({length:8},(_,i)=>exe.readInt8(offset(exe,0x68c018+i*512)+255));assert.deepEqual(lookup,[15,-15,1,31,16,-16,-31,-1],'Unsupported cell-center slope lookup');
 const instances=scene.scenery.map((o,index)=>{assert(o.x<world.t.outer-1&&o.y<world.t.inner-1,'Scenery outside valid cells');const q=o.x*world.t.inner+o.y,height=centerHeight(world.t.heights[q],world.codes[q],lookup),sprite=ids.indexOf(aliases[o.modelId]);return {...o,gridX:o.x,gridY:o.y,index,sprite,shape:world.codes[q],height,...placement(o.x,o.y,height,sprites[sprite],world.t.outer)};});
 // Renderer list insertion is at the head: reverse serialized creation order.
 instances.reverse();instances.sort((a,b)=>a.depth-b.depth);
 const stateBytes=Buffer.alloc(24+instances.length*24);stateBytes.write('TNSS');[1,def.index,world.t.outer,instances.length,stateBytes.length].forEach((v,i)=>stateBytes.writeUInt32LE(v,4+i*4));instances.forEach((o,i)=>[o.index,o.gridX,o.gridY,o.type,o.modelId,o.sprite].forEach((v,j)=>stateBytes.writeUInt32LE(v,24+i*24+j*4)));
 const bytes=encodeScenery(sprites,instances),report={level,instances:instances.length,sprites:sprites.length,assetSha256:g.sha(bytes),lookup,limitations:['Original grid scenery only; dynamic entities and other mesh objects are separate.','Portable float32/nearest-even anchoring and fractional view-Z sort; exact original x87 precision, integer depth quantization and equal-key quicksort ordering remain unverified.','Terrain is precomposed before water and queue-3 scenery, following the recovered frame order; no invented terrain Z buffer.']};
 if(write){const dir=path.join(__dirname,'world-assets'),name=def.name;fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,name+'-scenery.bin'),bytes);fs.writeFileSync(path.join(dir,name+'-scenery-state.bin'),stateBytes);fs.writeFileSync(path.join(dir,level==='L:24'?'scenery-manifest.json':name+'-scenery-manifest.json'),JSON.stringify({...report,placements:instances,sprites:sprites.map(({pixels,...s})=>s)},null,2)+'\n');}
 if(!quiet)console.log(JSON.stringify(report));return {sprites,instances,bytes,stateBytes,report};
}
if(require.main===module)prepareScenery();
module.exports={prepareScenery};
