'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareCommandMarkers,commandSequences,commandCursorColors,encodeCommandMeshes,commandPaletteColor,MODEL_IDS}=require('./prepare-command-markers.cjs');
const {offset}=require('./prepare-world.cjs'),archive=require('../extract_tankdata_fallback.cjs'),{inspect}=require('../scripts/inspect-scene-models.cjs');
let checks=0;const check=f=>{f();checks++;},actual=prepareCommandMarkers({write:false,quiet:true}),data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),entries=archive.parse(data).entries;
const resource=selector=>{const e=entries.find(e=>e.selector===selector);assert(e);return data.subarray(e.offset,e.offset+e.size);},models=inspect(data).banks.find(b=>b.selector==='12:0').models;
check(()=>assert.deepEqual([4,8,12,16,20,24,28].map(p=>actual.rangeLight.bytes.readUInt32LE(p)),[1,979,214,64,57,6,0x6009]));
check(()=>{const {art,sprite}=actual.rangeLight,texture=resource('11:6');for(let y=0;y<57;y++)for(let x=0;x<64;x++)assert.equal(art.pixels[y*64+x],texture[(sprite.y+y)*256+sprite.x+x]);assert.equal([...art.pixels].filter(Boolean).length,669);});
check(()=>assert(fs.readFileSync(path.join(__dirname,'world-assets/shared-range-indicator.bin')).equals(actual.rangeLight.bytes)));
check(()=>assert.deepEqual(actual.hoverNames.banks.map(bank=>bank.length),[7,7,7,7,46]));
check(()=>assert.deepEqual([11,12,13,14,15,30,33,34].map(i=>actual.hoverNames.banks[4][i]),['FLOSSY','FLOSSY (TIRED)','FLOSSY (INFECTED)','BLACK SHEEP','BOULDER','PART-O-MATIC','TANK (YOURS)','TANK (ENEMY)']));
check(()=>assert(fs.readFileSync(path.join(__dirname,'world-assets/shared-hover-names.bin')).equals(actual.hoverNames.bytes)));
check(()=>assert.equal(exe.readUInt16LE(offset(exe,0x47b457)),136));check(()=>assert.equal(exe.readUInt16LE(offset(exe,0x47b547)),113));check(()=>assert.equal(exe.readFloatLE(offset(exe,0x61f4cc)),22.5));check(()=>assert.equal(exe.readUInt32LE(offset(exe,0x47ae81)),0x47b250));
check(()=>assert.equal(actual.bytes.toString('ascii',0,4),'TNCM'));check(()=>assert.deepEqual([4,8,12,16,20,24,28].map(p=>actual.bytes.readUInt32LE(p)),[1,actual.meshes.length,8,4096,8192,65536,14]));
check(()=>assert.equal(actual.meshes.toString('ascii',0,4),'TNPM'));check(()=>assert.deepEqual([4,8,12,16].map(p=>actual.meshes.readUInt32LE(p)),[1,14,0,512]));
check(()=>assert(actual.meshes.subarray(20,1044).equals(resource('1:0').subarray(0x5000,0x5400))));
let p=1044;const integer=()=>{assert(p+4<=actual.meshes.length);const n=actual.meshes.readInt32LE(p);p+=4;return n;};
for(const id of MODEL_IDS){const original=models[id-559];check(()=>assert.deepEqual(Array.from({length:4},integer),[id,original.vertices.length,original.faces.length,0]));for(const vertex of original.vertices)check(()=>assert.deepEqual(Array.from({length:3},integer),vertex));for(const face of original.faces)check(()=>{assert.deepEqual(Array.from({length:4},integer),[face.flags,face.color,-1,face.indices.length]);for(let i=0;i<4;i++)assert.deepEqual(Array.from({length:3},integer),i<face.indices.length?[face.indices[i],...face.uv[i]]:[0,0,0]);});}
check(()=>assert.equal(p,actual.meshes.length));
for(const seq of actual.sequences){const descriptor=offset(exe,0x6253b0+(seq.selector&0xfff)*5),frames=exe.readUInt32LE(descriptor+1);check(()=>assert.equal(seq.flags,exe[descriptor]));for(let i=0;i<seq.frames.length;i++){const at=offset(exe,frames+i*3);check(()=>assert.deepEqual(seq.frames[i],[exe.readUInt16LE(at),exe[at+2]]));}}
check(()=>assert(actual.sine.equals(resource('1:0').subarray(0,16384))));check(()=>assert(actual.shade.equals(resource('16:0'))));check(()=>assert(actual.blend.equals(resource('17:2'))));check(()=>assert(actual.weapons.equals(resource('7:0'))));
check(()=>assert.deepEqual([0,1024,2048,3072].map(i=>actual.sine.readInt32LE(i*4)),[0,65536,0,-65536]));
for(let i=0;i<80;i++)check(()=>{assert.equal(actual.weapons.readInt32LE(i*24),resource('7:0').readInt32LE(i*24));assert.equal(actual.weapons.readInt32LE(i*24+4),resource('7:0').readInt32LE(i*24+4));});
check(()=>assert(commandCursorColors(exe,actual.palette).equals(actual.colors)));
for(const address of [0x43edd1,0x43ee46,0x43ee64])check(()=>{const bad=Buffer.from(exe);bad[offset(bad,address)]^=1;assert.throws(()=>commandCursorColors(bad,actual.palette));});
check(()=>assert.equal(commandPaletteColor(actual.palette,[32,255,32]),79));check(()=>assert.equal(commandPaletteColor(actual.palette,[255,0,0]),66));check(()=>assert.deepEqual([...actual.colors],[79,66,79,128,127,102,102,102,102,102,102,127,128,79]));
const corrupt=Buffer.from(exe);corrupt[offset(exe,0x6253b0+14*5)]=0;check(()=>assert.throws(()=>commandSequences(corrupt)));check(()=>assert.throws(()=>encodeCommandMeshes(actual.models.slice(1),Buffer.alloc(1024))));check(()=>assert.throws(()=>encodeCommandMeshes(actual.models,Buffer.alloc(1023))));
check(()=>assert.equal(actual.selection.toString('ascii',0,4),'TNSC'));check(()=>assert.deepEqual([4,8,12].map(p=>actual.selection.readUInt32LE(p)),[1,6,0]));
const texture=resource('11:16');let selectionPixels=0;for(let style=0;style<6;style++){const body=112+style*1024;for(let y=0;y<32;y++)for(let x=0;x<32;x++){check(()=>assert.equal(actual.selection[body+y*32+x],texture[(42+style*32+y)*256+192+x]));selectionPixels++;}}
check(()=>assert(fs.readFileSync(path.join(__dirname,'world-assets/training1-command-markers.bin')).equals(actual.bytes)));
const groups=actual.groups;check(()=>assert.deepEqual([4,8,12,16,20,24,28].map(p=>groups.bytes.readUInt32LE(p)),[1,6,6,980,groups.selection.length,11,0]));for(let group=0;group<7;group++)check(()=>assert.equal(groups.groupColors[group],exe[offset(exe,0x48c900+group*7)+6]));let groupPixels=0;for(let group=0;group<6;group++)for(let rank=0;rank<6;rank++){const sprite=groups.sprites[group*6+rank];for(let y=0;y<32;y++)for(let x=0;x<32;x++){check(()=>assert.equal(sprite.pixels[y*32+x],texture[(42+group*32+y)*256+rank*32+x]));groupPixels++;}}check(()=>assert.equal(groupPixels,36864));check(()=>assert(fs.readFileSync(path.join(__dirname,'world-assets/shared-tank-groups.bin')).equals(groups.bytes)));
const sourceCursorPhaseLiteral=exe.readFloatLE(offset(exe,0x47b2d7)),sourceCursorPhaseFactor=Math.round(sourceCursorPhaseLiteral),sourceCursorPhaseProduct=Math.round(Math.fround(sourceCursorPhaseFactor*exe.readFloatLE(offset(exe,0x61f4cc)))),sourceCursorPhaseStep=sourceCursorPhaseProduct>>16;
check(()=>assert.equal(exe.readUInt32LE(offset(exe,0x47b2d7)),0x49360b61));check(()=>assert.deepEqual([sourceCursorPhaseFactor,sourceCursorPhaseProduct,sourceCursorPhaseStep],[745654,16777215,255]));
let captures=0,cursorPixels=0,selectedPixels=0;
if(!process.argv.includes('--assets-only')){
 check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-command-markers.bin')).equals(actual.bytes)));
 const output=path.join(__dirname,'world-research'),app=path.join(__dirname,'bin/tanktics-world.exe');fs.mkdirSync(output,{recursive:true});
 // Independent affine raster of flat source polygons, using local coordinates
 // before adding the shared world anchor, as in the accepted mesh renderer.
 function flatMesh(model,color,tick){
  const yaw=(tick*136)&4095,phase=tick?((tick-1)*sourceCursorPhaseStep-2048*Math.max(0,Math.ceil(((tick-1)*256-2048)/2048))):0,scale=tick?32768+Math.abs(actual.sine.readInt32LE(phase*4)>>1):65536,sine=actual.sine.readInt32LE(yaw*4),cosine=actual.sine.readInt32LE(((yaw+1024)&4095)*4),coefficient=n=>(n>>8)*(scale>>8),cc=coefficient(cosine),ss=coefficient(sine),ns=coefficient(-sine),yy=coefficient(65536);
  const v=model.vertices.map(([ix,iy,iz])=>{const x=(cc*ix+ss*iz)/65536,y=yy*iy/65536,z=(ns*ix+cc*iz)/65536;return {x:(x-z)*24/256,y:(x+z)*12/256-y/256*(6*7.9289566e-05*65536),z:(x+z)*156/256+y/256*128};});
  const left=Math.floor(Math.min(...v.map(p=>p.x))),top=Math.floor(Math.min(...v.map(p=>p.y))),width=Math.ceil(Math.max(...v.map(p=>p.x)))-left+1,height=Math.ceil(Math.max(...v.map(p=>p.y)))-top+1,pixels=Buffer.alloc(width*height),coverage=Buffer.alloc(width*height),depth=new Float64Array(width*height).fill(-Infinity),edge=(a,b,x,y)=>(b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
  const triangle=(a,b,c,value)=>{let area=edge(a,b,c.x,c.y);if(!area)return;if(area<0){[b,c]=[c,b];area=-area;}for(let y=Math.max(top,Math.floor(Math.min(a.y,b.y,c.y)));y<=Math.min(top+height-1,Math.ceil(Math.max(a.y,b.y,c.y)));y++)for(let x=Math.max(left,Math.floor(Math.min(a.x,b.x,c.x)));x<=Math.min(left+width-1,Math.ceil(Math.max(a.x,b.x,c.x)));x++){const aa=edge(b,c,x+.5,y+.5),bb=edge(c,a,x+.5,y+.5),cc=edge(a,b,x+.5,y+.5);if(aa<0||bb<0||cc<0)continue;const q=(y-top)*width+x-left,z=(aa*a.z+bb*b.z+cc*c.z)/area;if(z<depth[q])continue;depth[q]=z;pixels[q]=value;coverage[q]=1;}};
  for(const f of model.faces){const q=f.indices.map(i=>v[i]),value=f.color===102?color:f.color;triangle(q[0],q[1],q[2],value);if(q.length===4)triangle(q[0],q[2],q[3],value);}return {left,top,width,height,pixels,coverage};
 }
 const cases=[[0,0],[1,0],...Array.from({length:13},(_,i)=>[2,i]),[3,1],[3,7],[3,16]];
 for(const [mode,tick] of cases){
  const file=path.join(output,`command-marker-validation-${mode}-${tick}.bmp`),run=cp.spawnSync(app,['--capture-command-marker',file,String(mode),String(tick)],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(run.status,0,run.stderr||run.error?.message));captures++;
  const metadata=JSON.parse(run.stdout.split(/\r?\n/).find(s=>s.startsWith('{"mode"')));check(()=>assert(metadata.mode===mode&&metadata.tick===tick&&metadata.model===(mode===0?663:664)));check(()=>assert.equal(metadata.ringCount,mode===3?40:0));check(()=>assert.equal(metadata.color,mode===2&&tick<12?actual.colors[2+tick]:actual.colors[0]));
  const bmp=fs.readFileSync(file),start=bmp.readUInt32LE(10),w=bmp.readInt32LE(18),h=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(w*bpp/32)*4;check(()=>assert(w===640&&Math.abs(h)===480&&[24,32].includes(bpp)));
  const pixel=(x,y)=>{const q=start+(h>0?479-y:y)*stride+x*(bpp/8);return [bmp[q+2],bmp[q+1],bmp[q]];},rgb=index=>Array.from(actual.palette.subarray(index*3,index*3+3)),selection=actual.selectionSprites[0],sx=metadata.selection[0]-metadata.camera[0],sy=metadata.selection[1]-metadata.camera[1];
  for(let y=0;y<32;y++)for(let x=0;x<32;x++){const value=selection.pixels[y*32+x],px=sx+x,py=sy+y;if(!value||px<0||px>=640||py<0||py>=480)continue;assert.deepEqual(pixel(px,py),rgb(value),`Selected marker ${mode}/${tick}: ${px},${py}`);selectedPixels++;}
  const im=flatMesh(models[metadata.model-559],metadata.color,tick),[x,y,z]=metadata.point,anchorX=Math.round((x-z)*24+62*24+48),anchorY=Math.round((x+z)*12+234-y*(6*7.9289566e-05*65536));
  // Range lights have their own terrain-dependent depth, verified by native
  // policy checks; avoid treating their blended overlap as cursor corruption.
  if(mode!==3)for(let row=0;row<im.height;row++)for(let col=0;col<im.width;col++){const q=row*im.width+col,px=anchorX+im.left+col-metadata.camera[0],py=anchorY+im.top+row-metadata.camera[1];if(!im.coverage[q]||px<0||px>=640||py<0||py>=480)continue;const ox=px-sx,oy=py-sy;if(ox>=0&&ox<32&&oy>=0&&oy<32&&selection.pixels[oy*32+ox])continue;assert.deepEqual(pixel(px,py),rgb(im.pixels[q]),`3D cursor ${mode}/${tick}: ${px},${py}`);cursorPixels++;}
 }
 check(()=>assert(cursorPixels>0&&selectedPixels>0,'Native captures must exercise visible source artwork'));
}
console.log(JSON.stringify({commandMarkerAssetChecks:checks,models:14,sequences:8,selectionPixels,bytes:actual.bytes.length,runtimeCacheChecked:!process.argv.includes('--assets-only'),captures,cursorPixels,selectedPixels}));
