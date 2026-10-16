'use strict';
// Diagnostic mesh view: fitted orthographic camera, affine UVs and a Z buffer.
// This does not reproduce the game's camera, rasterizer, lighting or draw order.
const fs=require('fs'),path=require('path'),assert=require('assert');
const a=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {inspect}=require('./inspect-scene-models.cjs');
const {parseSpriteTable,spriteAliases,spriteTexture,extractSprite}=require('./scene-sprites.cjs');
function renderModel(model,textures,{width=256,height=256}={}){
 assert(width>16&&height>16,'Invalid diagnostic image size');
 const transformed=model.vertices.map(([x,y,z])=>({x:(x-z)*Math.SQRT1_2,y:y*Math.sqrt(.75)+(x+z)*Math.sqrt(.125),z:(x+z)*Math.sqrt(.375)-y*.5}));
 const xs=transformed.map(v=>v.x),ys=transformed.map(v=>v.y),bounds=[Math.min(...xs),Math.max(...xs),Math.min(...ys),Math.max(...ys)];
 const scale=Math.min((width-24)/Math.max(1,bounds[1]-bounds[0]),(height-24)/Math.max(1,bounds[3]-bounds[2]));
 const vertices=transformed.map(v=>({...v,x:(v.x-(bounds[0]+bounds[1])/2)*scale+width/2,y:(v.y-(bounds[2]+bounds[3])/2)*scale+height/2}));
 const pixels=Buffer.alloc(width*height,16),depth=new Float64Array(width*height).fill(-Infinity),coverage=new Uint8Array(width*height);let writes=0;
 const edge=(a,b,x,y)=>(b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
 function triangle(v){
  let [a,b,c]=v,area=edge(a,b,c.x,c.y);if(!area)return;if(area<0){[b,c]=[c,b];area=-area;}
  const left=Math.max(0,Math.floor(Math.min(a.x,b.x,c.x))),right=Math.min(width-1,Math.ceil(Math.max(a.x,b.x,c.x))),top=Math.max(0,Math.floor(Math.min(a.y,b.y,c.y))),bottom=Math.min(height-1,Math.ceil(Math.max(a.y,b.y,c.y)));
  for(let y=top;y<=bottom;y++)for(let x=left;x<=right;x++){
   const w=[edge(b,c,x+.5,y+.5),edge(c,a,x+.5,y+.5),edge(a,b,x+.5,y+.5)];if(w.some(v=>v<0))continue;
   const at=y*width+x,z=(w[0]*a.z+w[1]*b.z+w[2]*c.z)/area;if(z<depth[at])continue;
   const u=Math.floor((w[0]*a.u+w[1]*b.u+w[2]*c.u)/area)&255,t=Math.floor((w[0]*a.v+w[1]*b.v+w[2]*c.v)/area)&255;
   pixels[at]=a.texture?a.texture[t*256+u]:a.color;depth[at]=z;coverage[at]=1;writes++;
  }
 }
 for(const f of model.faces){
  const texture=f.flags&2?textures[f.texturePage]:null;if(f.flags&2)assert(texture?.length===65536,'Missing diagnostic texture page');
  const v=f.indices.map((id,j)=>({...vertices[id],u:f.uv[j][0],v:f.uv[j][1],color:f.color,texture}));
  triangle(v.slice(0,3));if(v.length===4)triangle([v[0],v[2],v[3]]);
 }
 return {width,height,pixels,coverage,writes};
}
function main(){
 const root=path.dirname(__dirname),data=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),manifest=a.parse(data),r=inspect(data),palette=g.enginePalette(data,manifest).rgb;
 const scenery=r.levels.find(l=>l.selector==='L:24').scenery,ids=[...new Set(scenery.map(o=>o.modelId))].sort((a,b)=>a-b),out=path.join(root,'native-prototype/world-research');fs.mkdirSync(out,{recursive:true});
 const aliases=spriteAliases(fs.readFileSync(path.join(root,'game/tanktics.exe'))),e=manifest.entries.find(e=>e.selector==='21:0'),sprites=parseSpriteTable(data.subarray(e.offset,e.offset+e.size));
 const columns=4,tile=256,width=columns*tile,height=Math.ceil(ids.length/columns)*tile,sheet=Buffer.alloc(width*height*3),items=[];
 for(let i=0;i<ids.length;i++){
  const id=ids[i],o=scenery.find(o=>o.modelId===id),sprite=sprites[aliases[id]];assert(sprite,'Expected Training scenery sprite');
  const resource='11:'+spriteTexture(sprite),entry=manifest.entries.find(e=>e.selector===resource);assert(entry,'Missing sprite texture');
  const im=extractSprite(data.subarray(entry.offset,entry.offset+entry.size),sprite),pixels=Buffer.alloc(tile*tile,16),zoom=Math.max(1,Math.floor(Math.min((tile-24)/im.width,(tile-24)/im.height))),dx=Math.floor((tile-im.width*zoom)/2),dy=Math.floor((tile-im.height*zoom)/2);
  for(let y=0;y<im.height*zoom;y++)for(let x=0;x<im.width*zoom;x++){const v=im.pixels[Math.floor(y/zoom)*im.width+Math.floor(x/zoom)];if(v)pixels[(dy+y)*tile+dx+x]=v;}
  const rgb=g.indexedRGB(pixels,palette),filename='scene-sprite-'+id+'.png';fs.writeFileSync(path.join(out,filename),g.png(tile,tile,rgb));
  const x=i%columns*tile,y=Math.floor(i/columns)*tile;for(let row=0;row<tile;row++)rgb.copy(sheet,((y+row)*width+x)*3,row*tile*3,(row+1)*tile*3);
  items.push({id,...o.model,type:o.type,sprite,resource,instances:scenery.filter(o=>o.modelId===id).length,filename,x,y,rgbSha256:g.sha(rgb)});
 }
 fs.writeFileSync(path.join(out,'scene-sprite-sheet.png'),g.png(width,height,sheet));
 // Independently exercise decoded mesh faces/UVs with a genuine polygon model.
 const model=r.banks.find(b=>b.selector==='12:1').models[0],textures={};for(const f of model.faces)if(f.flags&2){const e=manifest.entries.find(e=>e.selector==='11:'+(21+f.texturePage));textures[f.texturePage]=data.subarray(e.offset,e.offset+e.size);}
 const mesh=renderModel(model,textures);fs.writeFileSync(path.join(out,'scene-mesh-diagnostic.png'),g.png(mesh.width,mesh.height,g.indexedRGB(mesh.pixels,palette)));
 fs.writeFileSync(path.join(out,'scene-model-preview.json'),JSON.stringify({limitations:['Sprite cutouts use recovered atlas rectangles in top-down source order and zero transparency, enlarged by integer nearest-neighbor scaling for inspection.','Mesh diagnostic uses a fitted camera, affine triangles, generic Z buffer and unshaded palette; not an original-runtime comparison.','Scene projection, bounding placement and terrain/water ordering are not implemented.'],items},null,2)+'\n');console.log(JSON.stringify({models:ids.length,instances:scenery.length,report:'native-prototype/world-research/scene-model-preview.json',image:'native-prototype/world-research/scene-sprite-sheet.png'}));
}
if(require.main===module)main();
module.exports={renderModel};
