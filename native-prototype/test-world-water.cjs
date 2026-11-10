'use strict';
const assert=require('assert'),fs=require('fs'),path=require('path');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {parseTerrain,ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs');
const {parseWater,initialWaterRegions,buildPolygons,animationProfiles,encodeWater,textureBytes,vertices,renderWater}=require('./world-water.cjs');
let checks=0;const check=f=>{f();checks++;};
const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));assert.equal(g.sha(data),ARCHIVE_SHA);
const levels=archive.parse(data).entries.filter(e=>e.kind==='level');let regions=0,outlines=0,cells=0;
for(const e of levels){const b=data.subarray(e.offset,e.offset+e.size),t=parseTerrain(b),w=parseWater(b,t);check(()=>assert(w.end<=b.length&&w.start===t.end+8));check(()=>assert.equal(initialWaterRegions(w).length,w.groups,'Each original pool has one initial active state'));check(()=>assert.equal(buildPolygons(w,t).length,b.readUInt32LE(w.start+16),'Active polygons match independently serialized original count for '+e.selector));regions+=w.regions.length;outlines+=w.outlineCount;cells+=w.cellCount;}
check(()=>assert.deepEqual([levels.length,regions,outlines,cells],[40,766,31006,74039]));
const e=levels.find(e=>e.selector==='L:24'),b=data.subarray(e.offset,e.offset+e.size),t=parseTerrain(b),w=parseWater(b,t);
check(()=>assert.deepEqual([w.start,w.end,w.groups,w.outlineCount,w.cellCount],[4084,5388,3,114,179]));
check(()=>assert.deepEqual(w.regions.map(r=>[r.height,r.type,r.outline.length,r.cells.length]),[[5,1,25,33],[6,1,30,44],[6,1,59,102]]));
for(const len of [4084,4119,4128,4300,5387])check(()=>assert.throws(()=>parseWater(b.subarray(0,len),t),/Truncated/));
for(const [offset,value,pattern] of [[4084,256,/counts/],[4116,13,/version/],[4126,32,/height/],[4136,65535,/outside terrain/]])check(()=>{const copy=Buffer.from(b);if(offset===4084)copy.writeUInt32LE(value,offset);else if(offset===4136)copy.writeUInt16LE(value,offset);else copy[offset]=value;assert.throws(()=>parseWater(copy,t),pattern);});
const manifest=archive.parse(data),anim=manifest.entries.find(e=>e.selector==='22:0'),tex=manifest.entries.find(e=>e.selector==='10:1'),texture=data.subarray(tex.offset,tex.offset+tex.size),profiles=animationProfiles(data.subarray(anim.offset,anim.offset+anim.size)),polygons=buildPolygons(w,t);
check(()=>assert.equal(polygons.length,b.readUInt32LE(w.start+16),'Independent serialized polygon count'));
check(()=>assert.deepEqual(w.regions.map((r,i)=>polygons.filter(p=>p.region===i).length),[48,60,167]));
check(()=>assert.deepEqual(polygons.reduce((a,p)=>(a[p.shape]=(a[p.shape]||0)+1,a),{}),{1:39,2:36,3:4,4:5,5:191}));
check(()=>assert(profiles.length===12&&profiles[11][6]===5&&profiles[7][6]===3.5));
// Exhaust the combined 12-band/14-counter cycle, including both tile parities.
// Ordinary Training water must never sample the atlas's unused black corner.
check(()=>{for(let tick=0;tick<168;tick++)for(let x=0;x<2;x++)for(let y=0;y<2;y++){
 const v=vertices({x,y,height:5,shape:5,pins:0},t.outer,profiles,tick),u0=Math.min(...v.map(p=>p.u)),u1=Math.max(...v.map(p=>p.u)),v0=Math.min(...v.map(p=>p.v)),v1=Math.max(...v.map(p=>p.v));
 for(let v=v0;v<=v1;v++)for(let u=u0;u<=u1;u++)assert.notEqual(texture[(v&63)*256+(u&255)],0,`Unused water texel at tick ${tick}, parity ${x},${y}, UV ${u},${v}`);
}});
check(()=>{const p=polygons.find(p=>p.shape===5);assert.deepEqual(vertices(p,t.outer,profiles,200).map(({u,v})=>[u,v]),vertices(p,t.outer,profiles,212).map(({u,v})=>[u,v]),'Normal UVs repeat after the twelve bands, independent of rotation counter');});
for(const p of polygons)for(let tick=0;tick<168;tick+=7){const v=vertices(p,t.outer,profiles,tick),base=vertices(p,t.outer,profiles,200);for(let i=0;i<4;i++)if(p.pins&(16<<i))assert.equal(v[i].y,base[i].y,'Shoreline must not wave away from bank');}checks++;
// Preserve sparse pool identities after material filtering in every original map.
let identityPolygons=0;
for(const entry of levels){const bytes=data.subarray(entry.offset,entry.offset+entry.size),terrain=parseTerrain(bytes),water=parseWater(bytes,terrain),active=initialWaterRegions(water);for(const type of [0,1,2,3,4,5,6]){const records=water.regions.filter(r=>r.type===type);if(!records.length)continue;const resource=manifest.entries.find(e=>e.selector==='10:'+type),originalTexture=data.subarray(resource.offset,resource.offset+resource.size),blend=type===3?Buffer.alloc(65536):null,encoded=encodeWater({...water,regions:records},terrain,originalTexture,profiles,{type,blend,activeRegions:active}),b=encoded.bytes,at=b.length-4-records.length-encoded.polygons.length;check(()=>assert.equal(b.readUInt32LE(4),4));check(()=>assert.equal(b.readUInt32LE(28),type));check(()=>assert(textureBytes(b).equals(originalTexture),'Shared reference reads the original texture before trailing metadata'));check(()=>assert(b.subarray(32+records.length*8+encoded.polygons.length*16+profiles.length*32,32+records.length*8+encoded.polygons.length*16+profiles.length*32+16384).equals(originalTexture),'Original material texture preserved byte-for-byte'));check(()=>assert.equal(b.readUInt32LE(at),water.groups));check(()=>assert.deepEqual(Array.from(b.subarray(at+4,at+4+records.length)),records.map(r=>r.group)));check(()=>assert.deepEqual(Array.from(b.subarray(at+4+records.length)),encoded.polygons.map(p=>records[p.region].group)));identityPolygons+=encoded.polygons.length;}}
//4333c0: compare the ordinary layer builder with independently selected source bytes.
const {buildWaterLayers}=require('./prepare-level.cjs');let eraLayers=0;
for(const entry of levels){const bytes=data.subarray(entry.offset,entry.offset+entry.size),terrain=parseTerrain(bytes),water=parseWater(bytes,terrain),profile=bytes[0],built=buildWaterLayers({terrain,water,resourceProfile:profile},data,manifest),legacy=buildWaterLayers({terrain,water,resourceProfile:0},data,manifest);for(const layer of built.layers){const resource=manifest.entries.find(e=>e.selector==='10:'+(profile*7+layer.type));check(()=>assert(textureBytes(layer.bytes).equals(data.subarray(resource.offset,resource.offset+resource.size)),entry.selector+' material'+layer.type+' must use original resource profile'+profile));const old=legacy.layers.find(x=>x.type===layer.type).bytes,at=32+layer.bytes.readUInt32LE(12)*8+layer.bytes.readUInt32LE(8)*16+layer.bytes.readUInt32LE(24)*32;check(()=>assert(layer.bytes.subarray(0,at).equals(old.subarray(0,at))&&layer.bytes.subarray(at+16384).equals(old.subarray(at+16384)),'Profile changes only texture bytes; geometry profiles focus pool IDs and blend remain exact'));++eraLayers;}}
for(const profile of [undefined,-1,4,1.5])check(()=>assert.throws(()=>buildWaterLayers({terrain:t,water:w,resourceProfile:profile},data,manifest),/resource profile/));
const {decodeLevel}=require('./original-level.cjs');for(const [level,profile] of [['L:0',0],['L:6',1],['L:13',2]])check(()=>assert.equal(decodeLevel(data,level).resourceProfile,profile,'Actual original source decoder retains header resource profile'));
console.log('Ordinary source-profile liquid layers checked: '+eraLayers);
console.log(`${checks} water/package checks passed; ${identityPolygons} original polygon identities verified`);
if(process.argv.includes('--package-only'))process.exit(0);
const world=require('./prepare-world.cjs').prepare({quiet:true,write:false}),cp=require('child_process'),dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});let rendered=0,waterPixels=0;
for(let region=0;region<3;region++)for(const tick of [0,7,11,23,35,200]){
 const focus=world.waterAsset.focus[region],camera=[Math.max(0,Math.min(world.report.width-640,focus[0]-320)),Math.max(0,Math.min(world.report.height-480,focus[1]-240))];
 const r=renderWater({pixels:world.pixels,width:world.report.width,camera,polygons,dimension:t.outer,profiles,texture,tick}),file=path.join(dir,`water-${region}-${tick}.bmp`);
 const run=cp.spawnSync(path.join(__dirname,'bin/tanktics-world.exe'),['--capture-water',file,String(region),String(tick)],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(run.status,0,run.stderr||run.error?.message));
 const bmp=fs.readFileSync(file),start=bmp.readUInt32LE(10),width=bmp.readInt32LE(18),height=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(width*bpp/32)*4;assert(width===640&&Math.abs(height)===480&&[24,32].includes(bpp));
 for(let y=0;y<480;y++)for(let x=0;x<640;x++){const i=y*640+x,q=start+(height>0?479-y:y)*stride+x*bpp/8,index=r.view[i];for(let c=0;c<3;c++)assert.equal(bmp[q+2-c],world.palette[index*3+c],`Water region ${region}, tick ${tick}, pixel ${x},${y}, channel ${c}`);rendered++;waterPixels+=r.changed[i];}
 check(()=>assert(r.changed.some(v=>v),'Water visible in test crop'));
 check(()=>assert(!r.view.some((v,i)=>r.changed[i]&&v===0),'Original Training water samples contain no black holes'));
}
fs.writeFileSync(path.join(dir,'water-validation.json'),JSON.stringify({checks,renderedPixels:rendered,waterPixels,mismatches:0,originalRuntimeComparison:false},null,2)+'\n');
console.log(`${checks} water checks passed; ${rendered} SDL pixels matched across eighteen water captures`);
