'use strict';
// Local-only reconstruction of the recovered high-resolution terrain blitters.
const fs=require('fs'),path=require('path'),assert=require('assert');
const a=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {parseTerrain,ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs');
const {buildMaterials,tileSelection}=require('./terrain-materials.cjs');
const {initialView}=require('./world-camera.cjs');
const {parseWater,initialWaterRegions,animationProfiles,encodeWater}=require('./world-water.cjs');
const root=path.dirname(__dirname),EXE_SHA='efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10';
// The nine fragments in each quadrant, identified by 0x4bd500 dispatch.
const routines=[0x42adb0,0x42ae80,0x42af10,0x42af60,0x42b020,0x42b0e0,0x42b190,0x42b220,0x42b290,
 0x42b320,0x42b3f0,0x42b480,0x42b4d0,0x42b590,0x42b650,0x42b700,0x42b790,0x42b800,
 0x42b890,0x42b960,0x42b9f0,0x42ba40,0x42bb00,0x42bbc0,0x42bc70,0x42bd00,0x42bd70,
 0x42be00,0x42bed0,0x42bf60,0x42bfb0,0x42c070,0x42c130,0x42c1e0,0x42c260,0x42c2d0];
const sourceOffsets=[0,216,360,432,615,765,942,1053,1158,1296,1512,1656,1728,1911,2061,2238,2349,2454,2592,2808,2952,3024,3207,3357,3534,3645,3750,3888,4104,4248,4320,4503,4653,4830,4941,5046];
// Each entry is fragment index / vertical displacement, four quadrants per cell.
const shapes=[
 [[1,0],[10,0],[19,12],[28,12]],[[2,0],[11,0],[20,6],[29,6]],[[6,0],[16,0],[24,6],[34,9]],
 [[4,0],[17,0],[22,6],[35,12]],[[3,0],[14,0],[21,12],[32,15]],[[0,0],[9,0],[18,18],[27,18]],
 [[5,0],[12,0],[23,15],[30,12]],[[8,0],[13,0],[26,12],[31,6]],[[7,0],[15,0],[25,9],[33,6]],
];
// Shape codes 9..26 reuse geometry; later codes choose alternate seams.
for(let i=9;i<27;i++)shapes[i]=shapes[i%9];
shapes.push([[6,0],[16,0],[21,6],[32,9]],[[7,0],[15,0],[23,9],[30,6]],
 [[3,0],[14,0],[24,12],[34,15]],[[5,0],[12,0],[25,15],[33,12]],
 [[1,0],[17,0],[22,6],[28,12]],[[8,0],[10,0],[19,12],[31,6]],
 [[4,0],[10,0],[19,12],[35,12]],[[1,0],[13,0],[26,12],[28,12]],
 [[1,0],[10,0],[20,12],[29,12]],[[6,0],[15,0],[25,9],[34,9]],
 [[2,0],[11,0],[19,6],[28,6]],[[7,0],[16,0],[24,6],[33,6]],
 [[0,0],[9,0],[19,18],[28,18]],[[3,0],[12,0],[23,15],[32,15]],
 [[1,0],[10,0],[18,12],[27,12]],[[5,0],[14,0],[21,12],[30,12]],
 [[4,0],[13,0],[26,12],[35,12]],[[0,0],[9,0],[20,18],[29,18]],
 [[8,0],[17,0],[22,6],[31,6]],[[2,0],[11,0],[18,6],[27,6]]);
assert.equal(shapes.length,47);
function offset(exe,va){const pe=exe.readUInt32LE(0x3c),count=exe.readUInt16LE(pe+6),table=pe+24+exe.readUInt16LE(pe+20),rva=va-0x400000;for(let i=0;i<count;i++){const p=table+i*40,base=exe.readUInt32LE(p+12),size=exe.readUInt32LE(p+16);if(rva>=base&&rva<base+size)return exe.readUInt32LE(p+20)+rva-base;}throw Error('Unmapped executable address');}
function decodeBlitter(exe,va){
 // Decode only the pinned program's straight-line MOVS/ADD routines, never execute them.
 let p=offset(exe,va);assert(exe.subarray(p,p+11).equals(Buffer.from('558bec56578b7d0c8b7508','hex')),'Unknown blitter prologue');p+=11;
 let dst=0,src=0;const points=[];
 for(let steps=0;steps<1024;steps++){
  if(exe[p]===0x5f){assert(exe.subarray(p,p+4).equals(Buffer.from('5f5e5dc3','hex')),'Unknown blitter epilogue');return {points,bytes:src};}
  if(exe[p]===0x83&&exe[p+1]===0xc7){dst+=exe.readInt8(p+2);p+=3;continue;}
  if(exe[p]===0x81&&exe[p+1]===0xc7){dst+=exe.readInt32LE(p+2);p+=6;continue;}
  if(exe[p]===0x47){dst++;p++;continue;}
  let bytes=0;
  if(exe[p]===0xa4){bytes=1;p++;}else if(exe[p]===0xa5){bytes=4;p++;}else if(exe[p]===0x66&&exe[p+1]===0xa5){bytes=2;p+=2;}else throw Error('Unsupported blitter opcode at '+p.toString(16));
  for(let i=0;i<bytes;i++){points.push({x:dst%736,y:Math.floor(dst/736),source:src});dst++;src++;}
 }
 throw Error('Unterminated blitter');
}
function terrainShapes(t){
 const n=t.outer,m=t.inner,h=(x,y)=>x<0||y<0||x>=n||y>=m?0:t.heights[x*m+y],out=new Uint8Array(n*m);
 const inSet=(v,values)=>values.includes(v);
 // Original iteration is inner axis first, needed by ambiguous seam decisions.
 for(let y=0;y<m-1;y++)for(let x=0;x<n-1;x++){
  const q=x*m+y,H=h(x,y),left=x?out[(x-1)*m+y]:0,up=y?out[x*m+y-1]:0,diag=x&&y?out[(x-1)*m+y-1]:0;
  let code=0;
  if(H===h(x+1,y+1)+2)code=67;
  else{const d=H-h(x+1,y),e=H-h(x+1,y+1),f=H-h(x,y+1);code=(d===1?48:d===-1?16:0)|(e===1?12:e===-1?4:e===-2?8:0)|(f===1?3:f===-1?1:0);}
  const direct={0:0,1:32,3:33,5:8,15:4,16:31,19:3,20:2,25:1,48:34,49:7,60:6,63:39,67:5};
  if(Object.hasOwn(direct,code)){out[q]=direct[code];continue;}
  if(code===4){out[q]=H===0||x===0||inSet(left,[0,29,28,32,33,39,37,40,38,6])||inSet(up,[0,27,29,30,31,34,39,37,40,38,4])?35:36;continue;}
  if(code===12){out[q]=left===6&&up===4?42:41;continue;}
  if(code===17){
   let result=45;
   if(x&&((left===44&&up===44)||((left===43&&up===44)||(left===44&&up===43))&&diag!==46||(left===34&&up===33&&diag===46)))result=46;
   else if(x&&!((left===34&&up===3)||(left===7&&up===33)||(left===34&&up===33)||(left===43&&up===3)||(left===7&&up===43)||(left===43&&up===33)||(left===34&&up===43)||(left===43&&up===43&&diag===45))){
    if((inSet(left,[30,34,37,35,43,36,1,8])&&up!==44)||(!inSet(left,[30,34,37,35,43,36,1,8])&&inSet(up,[29,33,35,38,43,36,1,2])&&left!==44))result=46;
   }
   out[q]=result;continue;
  }
  if(code===21){out[q]=!x||(left===7&&up===3)||(left===8&&up===2)||inSet(left,[30,34,35,43,44,36,1,7])||inSet(up,[29,33,35,43,44,36,1,3])?37:38;continue;}
  if(code===51){
   let result=43;
   if(!x||(left===46&&up===46))result=44;
   else if(!(((left===45&&up===46)||(left===46&&up===45))&&diag!==43)){
    if(inSet(left,[45,46,31])&&up===32||left===31&&inSet(up,[45,46])||up===2&&inSet(left,[45,46]))result=43;
    else if(left===45&&up===45){result=diag===44||out[(x+1)*m+y]!==1?44:43;}
    else if(inSet(left,[27,31,41,45,42,4,5]))result=up===6||up===7?43:44;
    else if(inSet(up,[28,32,41,45,42,5,6]))result=left===3||left===31?43:44;
   }
   out[q]=result;continue;
  }
  throw Error(`Unsupported height neighborhood ${code} at ${x},${y}`);
 }
 return out;
}
function prepare({blend=true,write=true,quiet=false,level='L:24'}={}){
 const def=require('./original-level.cjs').definition(level);
 const training=level==='L:24',name=def.name;
 const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),exe=fs.readFileSync(path.join(root,'game/tanktics.exe'));
 assert.equal(g.sha(data),ARCHIVE_SHA);assert.equal(g.sha(exe),EXE_SHA);
 const manifest=a.parse(data),entry=manifest.entries.find(e=>e.selector===level);assert(entry,'Missing level');const b=data.subarray(entry.offset,entry.offset+entry.size),t=parseTerrain(b),codes=terrainShapes(t);
 const tileEntry=manifest.entries.find(e=>e.selector==='29:0'),tileData=data.subarray(tileEntry.offset,tileEntry.offset+tileEntry.size),tree=g.chunks(tileData);
 const era=['STON','MEDI','MODN','FUTU'][b[1]];assert(era,'Unknown era');
 const eraNode=g.flatten(tree).find(n=>n.tag===era),bodies=g.flatten(eraNode.children).filter(n=>n.tag==='TILE').map(n=>n.children.find(c=>c.tag==='BODY'));
 assert.equal(bodies.length,13);const tiles=bodies.map(n=>tileData.subarray(n.data_offset,n.end_exclusive));
 const blitters=routines.map(va=>decodeBlitter(exe,va));
 const width=t.outer*48+96,height=(t.outer+t.inner)*12+31*6+96,pixels=Buffer.alloc(width*height),coverage=new Uint8Array(width*height);
 // 0x4310c0 reads eight bytes after the grid; threshold slots 1/2 swap.
 assert(t.end+8<=b.length,'Truncated terrain thresholds');
 const thresholds=[b[t.end],b[t.end+2],b[t.end+1],b[t.end+3],b[t.end+4]],materials=buildMaterials(t,thresholds,{blend});let writes=0,cells=0;
 for(let sum=0;sum<t.outer+t.inner-2;sum++)for(let x=0;x<t.outer-1;x++){
  const y=sum-x;if(y<0||y>=t.inner-1)continue;
  const q=x*t.inner+y,px=(x-y-1)*24+(t.inner-1)*24+48,py=sum*12+(31-t.heights[q])*6+48;
  for(let quadrant=0;quadrant<4;quadrant++){
   const [fragment,dy]=shapes[codes[q]][quadrant],selection=tileSelection(materials.material(x,y,quadrant),materials.edge(x,y,quadrant));assert(selection);
   const source=tiles[selection.tile];assert(source);
   for(const point of blitters[fragment].points){
   const dx=px+point.x,yy=py+dy+point.y,index=yy*width+dx,si=selection.variant*5184+sourceOffsets[fragment]+point.source;
   assert(dx>=0&&dx<width&&yy>=0&&yy<height,'Terrain write outside image');assert(si<source.length,'Tile read outside source');
   pixels[index]=source[si];coverage[index]=1;writes++;
   }
  }
  cells++;
 }
 const palette=g.enginePalette(data,manifest).rgb,out=path.join(__dirname,'world-assets');if(write)fs.mkdirSync(out,{recursive:true});
 let water=null,waterAsset=null;
 if(training){const waterTexture=manifest.entries.find(e=>e.selector==='10:1'),waterAnimation=manifest.entries.find(e=>e.selector==='22:0');
 water=parseWater(b,t);waterAsset=encodeWater(water,t,data.subarray(waterTexture.offset,waterTexture.offset+waterTexture.size),animationProfiles(data.subarray(waterAnimation.offset,waterAnimation.offset+waterAnimation.size)));
 assert.equal(waterAsset.polygons.length,b.readUInt32LE(water.start+16),'Training water polygon count mismatch');
 if(write)fs.writeFileSync(path.join(out,'training1-water.bin'),waterAsset.bytes);}
 assert.equal(t.outer,t.inner,'Original setup expects a square map');
 const camera=initialView(t.outer);
 assert(camera.startX>=0&&camera.startX<=width-640&&camera.startY>=0&&camera.startY<=height-480,'Startup viewport exceeds raster');
 const header=Buffer.alloc(24);header.write('TNKW');header.writeUInt32LE(2,4);header.writeUInt32LE(width,8);header.writeUInt32LE(height,12);header.writeUInt32LE(camera.startX,16);header.writeUInt32LE(camera.startY,20);
 if(write)fs.writeFileSync(path.join(out,name+'.bin'),Buffer.concat([header,palette,pixels]));
 const report={level,era,outer:t.outer,inner:t.inner,width,height,cells,writes,coveredPixels:coverage.reduce((s,v)=>s+v,0),imageSha256:g.sha(pixels),camera,shapeCounts:Array.from(codes).reduce((s,v)=>(s[v]=(s[v]||0)+1,s),{}),blending:{enabled:blend,...materials.stats,seed:materials.seed},limitations:[training?'Terrain and Training type-1 water preview; entities and player/script camera tracking are pending.':'Terrain-only Stone Age 1 foundation; water, scenery, entities, player/script camera and mission rules are pending.','Startup framing is recovered from setup; the original sidebar is not drawn.','Recovered transition rules use deterministic preview seed 0; original runtime RNG state and terrain edits are not reconstructed.'],blitters:blitters.map((v,i)=>({address:routines[i],bytes:v.bytes}))};
 if(training){report.water={regions:water.regions.length,polygons:waterAsset.polygons.length,focus:waterAsset.focus,assetSha256:g.sha(waterAsset.bytes),texture:'10:1',animation:'22:0'};
 report.limitations.push('Water uses a portable affine triangle rasterizer and quantized sine approximation; original x86 edge rounding, wave lookup and runtime timing are not yet compared.');}
 if(write){fs.writeFileSync(path.join(out,training?'manifest.json':name+'-manifest.json'),JSON.stringify(report,null,2)+'\n');fs.writeFileSync(path.join(out,name+'.png'),g.png(width,height,g.indexedRGB(pixels,palette)));}
 if(!quiet)console.log(JSON.stringify({...report,blitters:blitters.length}));return {report,pixels,palette,coverage,t,codes,blitters,tiles,materials,water,waterAsset};
}
//Original packed terrain resources plus decoded fixed-pitch pixel addresses.
//All commercial pixels and instruction-derived placements remain local assets.
function prepareNativeTerrainPixels({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),exe=fs.readFileSync(path.join(root,'game/tanktics.exe'));assert.equal(g.sha(data),ARCHIVE_SHA);assert.equal(g.sha(exe),EXE_SHA);const manifest=a.parse(data),entry=manifest.entries.find(e=>e.selector==='29:0'),raw=data.subarray(entry.offset,entry.offset+entry.size),tree=g.chunks(raw),tiles=[];
 for(const tag of ['STON','MEDI','MODN','FUTU']){const era=g.flatten(tree).find(node=>node.tag===tag),bodies=g.flatten(era.children).filter(node=>node.tag==='TILE').map(node=>node.children.find(child=>child.tag==='BODY'));assert.equal(bodies.length,13);bodies.forEach((body,id)=>{const pixels=raw.subarray(body.data_offset,body.end_exclusive);assert.equal(pixels.length,id%3===0?10368:20736);tiles.push(pixels);});}
 const fragments=routines.map(address=>decodeBlitter(exe,address));assert.equal(fragments.reduce((sum,fragment)=>sum+fragment.points.length,0),5184);const payload=tiles.reduce((sum,tile)=>sum+tile.length,0),start=32+52*8+36*8+47*8+5184*2,bytes=Buffer.alloc(start+payload);bytes.write('TNGP');[1,4,13,36,47,5184,payload].forEach((value,id)=>bytes.writeUInt32LE(value,4+id*4));let pixelOffset=0,point=0;tiles.forEach((tile,id)=>{bytes.writeUInt32LE(pixelOffset,32+id*8);bytes.writeUInt32LE(tile.length,36+id*8);tile.copy(bytes,start+pixelOffset);pixelOffset+=tile.length;});fragments.forEach((fragment,id)=>{const at=32+52*8+id*8;bytes.writeUInt16LE(sourceOffsets[id],at);bytes.writeUInt16LE(fragment.points.length,at+2);bytes.writeUInt32LE(point,at+4);fragment.points.forEach((pixel,index)=>{assert.equal(pixel.source,index);assert(pixel.x>=0&&pixel.x<48&&pixel.y>=0&&pixel.y<18);bytes.writeUInt16LE(pixel.y*736+pixel.x,32+52*8+36*8+47*8+point++*2);});});shapes.forEach((shape,id)=>shape.forEach(([fragment,dy],quadrant)=>{bytes[32+52*8+36*8+id*8+quadrant*2]=fragment;bytes[33+52*8+36*8+id*8+quadrant*2]=dy;}));
 if(write)for(const folder of ['world-assets','bin/world-assets'])fs.writeFileSync(path.join(__dirname,folder,'shared-native-terrain-pixels.bin'),bytes);if(!quiet)console.log(JSON.stringify({eras:4,tiles:52,fragments:36,shapes:47,points:point,bytes:bytes.length,sha256:g.sha(bytes)}));return {bytes,tiles,fragments};
}
//4ab1f0 reads these eight512-byte tables directly from the pinned image.
//445c00 preserves original state headers/point order; only each group's
//first record is active initially. Raw alternate headers remain available.
function prepareNativeLiquidRegions({write=true,quiet=false}={}){const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin'));assert.equal(g.sha(data),ARCHIVE_SHA);const manifest=a.parse(data),levels=Array.from({length:40},(_,id)=>{const entry=manifest.entries.find(e=>e.selector==='L:'+id);assert(entry);const raw=data.subarray(entry.offset,entry.offset+entry.size),terrain=parseTerrain(raw),water=parseWater(raw,terrain);assert.equal(initialWaterRegions(water).length,water.groups,'Unsupported empty native liquid group');const parts=water.regions.map(region=>{const prefix=Buffer.alloc(4);prefix.writeUInt32LE(region.group);return Buffer.concat([prefix,raw.subarray(region.offset,region.offset+16+(region.outline.length+region.cells.length)*4)]);});return {terrain,water,raw,payload:Buffer.concat(parts)};}),header=816,payload=levels.reduce((sum,l)=>sum+l.payload.length,0),bytes=Buffer.alloc(header+payload);bytes.write('TNLT');[1,40,payload].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));let at=header;levels.forEach((l,id)=>{[l.terrain.outer,l.terrain.inner,l.water.groups,l.water.regions.length,at].forEach((v,i)=>bytes.writeUInt32LE(v,16+id*20+i*4));l.payload.copy(bytes,at);at+=l.payload.length;});if(write)for(const folder of ['world-assets','bin/world-assets']){const directory=path.join(__dirname,folder);fs.mkdirSync(directory,{recursive:true});fs.writeFileSync(path.join(directory,'shared-native-liquid-regions.bin'),bytes);}if(!quiet)console.log(JSON.stringify({bytes:bytes.length,sha256:g.sha(bytes),levels:40,groups:levels.reduce((n,l)=>n+l.water.groups,0),regions:levels.reduce((n,l)=>n+l.water.regions.length,0)}));return {bytes,levels};}
function prepareNativeTerrainLookup({write=true,quiet=false}={}){const exe=fs.readFileSync(path.join(root,'game/tanktics.exe'));assert.equal(g.sha(exe),EXE_SHA);const start=offset(exe,0x68c018),lookup=exe.subarray(start,start+4096);assert.equal(lookup.length,4096);const bytes=Buffer.alloc(12+lookup.length);bytes.write('TNTQ');bytes.writeUInt32LE(1,4);bytes.writeUInt32LE(4096,8);lookup.copy(bytes,12);if(write)for(const folder of ['world-assets','bin/world-assets']){const directory=path.join(__dirname,folder);fs.mkdirSync(directory,{recursive:true});fs.writeFileSync(path.join(directory,'shared-native-terrain-lookup.bin'),bytes);}if(!quiet)console.log(JSON.stringify({bytes:bytes.length,sha256:g.sha(bytes),lookupSha256:g.sha(lookup)}));return {bytes,lookup};}
//430fc0/4311d0 consume raw signed-low6 bytes; rendering uses a separate
//absolute field. Preserve the complete original map bytes in this local cache.
function prepareNativeTerrainStartup({write=true,quiet=false}={}){const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin'));assert.equal(g.sha(data),ARCHIVE_SHA);const manifest=a.parse(data),levels=Array.from({length:40},(_,id)=>{const entry=manifest.entries.find(e=>e.selector==='L:'+id);assert(entry);return parseTerrain(data.subarray(entry.offset,entry.offset+entry.size));}),payload=levels.reduce((sum,t)=>sum+t.raw.length,0),bytes=Buffer.alloc(656+payload);bytes.write('TNTI');[1,40,payload].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));let at=656;levels.forEach((t,id)=>{[t.outer,t.inner,at,t.raw.length].forEach((v,i)=>bytes.writeUInt32LE(v,16+id*16+i*4));t.raw.copy(bytes,at);at+=t.raw.length;});if(write)for(const folder of ['world-assets','bin/world-assets'])fs.writeFileSync(path.join(__dirname,folder,'shared-native-terrain-startup.bin'),bytes);if(!quiet)console.log(JSON.stringify({levels:40,bytes:bytes.length,sha256:g.sha(bytes),negative:levels.reduce((sum,t)=>sum+[...t.raw].filter(v=>v&32).length,0)}));return {bytes,levels};}
//437640/4310c0 preserve five threshold slots in order0,2,1,3,4.
//430da0 preserves source resource profile and seven material-presence bytes.
//4333c0 selects archive10:(profile*7+material), not one shared era0 page.
function prepareNativeLiquidMaterials({write=true,quiet=false}={}){const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin'));assert.equal(g.sha(data),ARCHIVE_SHA);const manifest=a.parse(data),bytes=Buffer.alloc(340+28*16384);bytes.write('TNLM');[1,40,28,16384].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));for(let level=0;level<40;level++){const entry=manifest.entries.find(e=>e.selector==='L:'+level);assert(entry&&entry.size>=15);const raw=data.subarray(entry.offset,entry.offset+entry.size);assert(raw[0]<4);bytes[20+level*8]=raw[0];raw.copy(bytes,21+level*8,3,10);}for(let id=0;id<28;id++){const entry=manifest.entries.find(e=>e.selector==='10:'+id);assert(entry&&entry.size===16384);data.copy(bytes,340+id*16384,entry.offset,entry.offset+entry.size);}if(write)for(const folder of ['world-assets','bin/world-assets'])fs.writeFileSync(path.join(__dirname,folder,'shared-native-liquid-materials.bin'),bytes);if(!quiet)console.log(JSON.stringify({bytes:bytes.length,levels:40,pages:28,sha256:g.sha(bytes)}));return {bytes};}
function prepareNativeTerrainThresholds({write=true,quiet=false}={}){const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin'));assert.equal(g.sha(data),ARCHIVE_SHA);const manifest=a.parse(data),bytes=Buffer.alloc(12+40*8);bytes.write('TNTM');bytes.writeUInt32LE(1,4);bytes.writeUInt32LE(40,8);for(let level=0;level<40;level++){const entry=manifest.entries.find(e=>e.selector==='L:'+level);assert(entry);const raw=data.subarray(entry.offset,entry.offset+entry.size),terrain=parseTerrain(raw),at=12+level*8;assert(terrain.end+8<=raw.length);bytes[at]=terrain.outer;bytes[at+1]=terrain.inner;[0,2,1,3,4].forEach((slot,id)=>bytes[at+2+id]=raw[terrain.end+slot]);}if(write)for(const folder of ['world-assets','bin/world-assets'])fs.writeFileSync(path.join(__dirname,folder,'shared-native-terrain-thresholds.bin'),bytes);if(!quiet)console.log(JSON.stringify({levels:40,bytes:bytes.length,sha256:g.sha(bytes)}));return {bytes};}
function prepareSkyCoverage({level='L:0',write=true,terrainFile=null,prepared=null}={}){
 const {report,pixels,coverage}=prepared||prepare({level,write:false,quiet:true});
 let terrain=pixels;if(terrainFile){const cached=fs.readFileSync(terrainFile),offset=cached.readUInt32LE(4)===2?792:784;assert.equal(cached.toString('ascii',0,4),'TNKW');assert.equal(cached.readUInt32LE(8),report.width);assert.equal(cached.readUInt32LE(12),report.height);terrain=cached.subarray(offset);assert.equal(terrain.length,pixels.length);for(let i=0;i<terrain.length;i++)assert(coverage[i]||terrain[i]===0,'Cached terrain extends beyond original blitter coverage');}
 const bytes=Buffer.alloc(20+Math.ceil(coverage.length/8));bytes.write('TNSK');bytes.writeUInt32LE(1,4);bytes.writeUInt32LE(report.width,8);bytes.writeUInt32LE(report.height,12);
 let hash=2166136261;for(let i=0;i<pixels.length;i++){hash=Math.imul(hash^terrain[i],16777619)>>>0;if(coverage[i])bytes[20+(i>>3)]|=1<<(i&7);}bytes.writeUInt32LE(hash,16);
 if(write){const dir=terrainFile?path.dirname(path.resolve(terrainFile)):path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,(terrainFile?path.basename(terrainFile,'.bin'):require('./original-level.cjs').definition(level).name)+'-sky-coverage.bin'),bytes);}
 return {bytes,report,coverage,pixels};
}
// Bind optional masks to the final cached terrain, including the playable L0 alias.
function prepareSkyCoverageAll(directory){
 const result={checked:0,generated:0};
 for(let id=0;id<32;id++){
  const name=require('./original-level.cjs').definition('L:'+id).name;
  for(const base of id===0?[name,'stoneage1-content']:[name]){
   const terrainFile=path.join(directory,base+'.bin');if(!fs.existsSync(terrainFile))continue;
   const terrain=fs.readFileSync(terrainFile);assert.equal(terrain.toString('ascii',0,4),'TNKW');const version=terrain.readUInt32LE(4);assert(version===1||version===2);const offset=version===2?792:784,width=terrain.readUInt32LE(8),height=terrain.readUInt32LE(12);assert.equal(terrain.length-offset,width*height);
   let hash=2166136261;for(let i=offset;i<terrain.length;i++)hash=Math.imul(hash^terrain[i],16777619)>>>0;
   const maskFile=path.join(directory,base+'-sky-coverage.bin');const mask=fs.existsSync(maskFile)?fs.readFileSync(maskFile):null;++result.checked;
   if(mask&&mask.length===20+Math.ceil(width*height/8)&&mask.toString('ascii',0,4)==='TNSK'&&mask.readUInt32LE(4)===1&&mask.readUInt32LE(8)===width&&mask.readUInt32LE(12)===height&&mask.readUInt32LE(16)===hash)continue;
   prepareSkyCoverage({level:'L:'+id,terrainFile});++result.generated;
  }
 }
 return result;
}
if(require.main===module){if(process.argv.includes('--sky-coverage-all')){assert(process.argv[3],'Expected final world-assets directory');console.log(JSON.stringify(prepareSkyCoverageAll(path.resolve(process.argv[3]))));}else if(process.argv.includes('--sky-coverage')){const r=prepareSkyCoverage({level:process.argv[3]||'L:0',terrainFile:process.argv[4]||null});console.log(JSON.stringify({width:r.report.width,height:r.report.height,bytes:r.bytes.length}));}else if(process.argv.includes('--native-liquid-materials'))prepareNativeLiquidMaterials();else if(process.argv.includes('--native-liquid-regions'))prepareNativeLiquidRegions();else if(process.argv.includes('--native-terrain-lookup'))prepareNativeTerrainLookup();else if(process.argv.includes('--native-terrain-startup'))prepareNativeTerrainStartup();else if(process.argv.includes('--native-terrain-thresholds'))prepareNativeTerrainThresholds();else if(process.argv.includes('--native-terrain-pixels'))prepareNativeTerrainPixels();else prepare({level:process.argv[2]||'L:24'});}
module.exports={prepareSkyCoverageAll,prepareSkyCoverage,prepareNativeLiquidMaterials,prepareNativeLiquidRegions,prepareNativeTerrainLookup,prepareNativeTerrainStartup,prepareNativeTerrainThresholds,prepareNativeTerrainPixels,prepare,decodeBlitter,terrainShapes,shapes,routines,sourceOffsets,offset};
