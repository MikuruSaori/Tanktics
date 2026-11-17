'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {inspect,modelLocation}=require('../scripts/inspect-scene-models.cjs'),{EXE_SHA}=require('../scripts/scene-sprites.cjs');
const {ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs'),{offset}=require('./prepare-world.cjs');
const {encodeScenery}=require('./world-scenery.cjs');
const {parseSpriteTable,spriteAliases,spriteTexture,extractSprite}=require('../scripts/scene-sprites.cjs');
const MODEL_IDS=[...Array.from({length:13},(_,i)=>663+i),979];
function commandSequences(exe){
 const expected=[[[663,1]],[[663,1]],[[664,1]],[[664,1]],[[670,4],[671,1],[672,1],[673,1],[674,1],[675,6],[674,1],[673,1],[672,1],[671,1]],[[673,250]],[[669,1],[668,1],[667,1],[666,1],[665,1],[666,1],[667,1],[668,1]],[[669,1],[668,1],[667,1],[666,1],[665,1],[666,1],[667,1],[668,1]]];
 return expected.map((frames,index)=>{const selector=0x400e+index,p=offset(exe,0x6253b0+(14+index)*5),flags=exe[p],address=exe.readUInt32LE(p+1);
  assert.equal(flags,frames.length*2+1,'Unsupported command marker descriptor');const original=Array.from({length:flags>>1},(_,i)=>{const p=offset(exe,address+i*3);return [exe.readUInt16LE(p),exe[p+2]];});assert.deepEqual(original,frames,'Unsupported command marker animation');return {selector,flags,frames:original};
 });
}
// 4719b0 uses squared RGB distance, keeping the first tie. Its runtime
// exclusion mask is not modeled; all Training engine-palette entries participate.
function commandPaletteColor(palette,rgb){assert(palette.length===768&&rgb.length===3);let best=Infinity,index=0;for(let i=0;i<256;i++){const distance=rgb.reduce((n,value,k)=>n+(value-palette[i*3+k])**2,0);if(distance<best){best=distance;index=i;}}return index;}
//43edd0 calls4719b0 with two base RGBs and twelve shared click-flash RGBs.
//Read its bounded literal push sequences; EBX is explicitly zeroed at43edd1.
function commandCursorColors(exe,palette){
 const start=offset(exe,0x43edd0),end=offset(exe,0x43efd3);assert(exe.subarray(start,start+3).equals(Buffer.from([0x53,0x33,0xdb])),'Mixed cursor initializer zero register');const rgbs=[];
 for(let at=start;at+5<=end;at++){if(exe[at]!==0xe8||0x43edd0+at-start+5+exe.readInt32LE(at+1)!==0x4719b0)continue;const matches=[];
  for(let from=Math.max(start,at-15);from<=at-3;from++){let cursor=from;const values=[];while(cursor<at&&values.length<3){if(exe[cursor]===0x6a&&cursor+2<=at){values.push(exe.readInt8(cursor+1));cursor+=2;}else if(exe[cursor]===0x68&&cursor+5<=at){values.push(exe.readInt32LE(cursor+1));cursor+=5;}else if(exe[cursor]===0x53){values.push(0);cursor++;}else break;}if(cursor===at&&values.length===3&&values.every(n=>n>=0&&n<=255))matches.push(values.reverse());}
  assert.equal(matches.length,1,'Ambiguous original cursor palette call');rgbs.push(matches[0]);
 }
 assert.equal(rgbs.length,14,'Missing original cursor palette calls');return Buffer.from(rgbs.map(rgb=>commandPaletteColor(palette,rgb)));
}
function encodeCommandMeshes(models,angles){
 assert.equal(angles.length,1024);assert.deepEqual(models.map(m=>m.index),[...Array.from({length:13},(_,i)=>104+i),420]);
 const integers=values=>{const b=Buffer.alloc(values.length*4);values.forEach((n,i)=>b.writeInt32LE(n,i*4));return b;},head=Buffer.alloc(20);head.write('TNPM');[1,models.length,0,512].forEach((v,i)=>head.writeUInt32LE(v,4+i*4));const chunks=[head,angles];
 models.forEach((m,index)=>{chunks.push(integers([MODEL_IDS[index],m.vertices.length,m.faces.length,0]));m.vertices.forEach(v=>chunks.push(integers(v)));for(const face of m.faces){assert.equal(face.flags,0,'Unexpected textured command marker');chunks.push(integers([face.flags,face.color,-1,face.indices.length]));for(let i=0;i<4;i++)chunks.push(integers(i<face.indices.length?[face.indices[i],...face.uv[i]]:[0,0,0]));}});
 return Buffer.concat(chunks);
}
//43f020 creates model979, whose467040 alias is sprite214, not its fallback triangle.
function rangeIndicatorArtwork(data,exe,resource){
 const alias=spriteAliases(exe)[979],sprite=parseSpriteTable(resource('21:0'))[alias];
 assert.equal(alias,214);assert.deepEqual(sprite,{index:214,name:'SPRITE_TYPE_GENERIC_TANK_RANGE_INDICATOR',page:6,x:139,y:157,width:64,height:57});
 const art=extractSprite(resource('11:'+spriteTexture(sprite)),sprite),header=Buffer.alloc(32);header.write('TNRL');
 [1,979,214,64,57,6,0x6009].forEach((value,i)=>header.writeUInt32LE(value,4+i*4));
 return {bytes:Buffer.concat([header,encodeScenery([art],[])]),art,sprite};
}
//431960/4158d0 load the four era weapon banks and the shared object-name bank.
function hoverNameArtwork(resource){
 const banks=Array.from({length:5},(_,bank)=>resource('33:'+(42+bank)).toString('utf16le').split('*')[0].split('\n').map(row=>row.replace(/[\r\u0a0d\u0d00]/g,'')).filter(Boolean));
 assert.deepEqual(banks.map(bank=>bank.length),[7,7,7,7,46]);const header=Buffer.alloc(32);header.write('TNHN');[1,5,74,40,180,420,0].forEach((n,i)=>header.writeUInt32LE(n,4+i*4));
 const chunks=[header];for(const bank of banks){const count=Buffer.alloc(4);count.writeUInt32LE(bank.length);chunks.push(count);for(const name of bank){assert(/^[\x20-\x7e]{1,64}$/.test(name),'Unsupported original object-name encoding');const text=Buffer.from(name,'ascii'),length=Buffer.alloc(4);length.writeUInt32LE(text.length);chunks.push(length,text);}}
 return {bytes:Buffer.concat(chunks),banks};
}
//48c900 initializes local group palette indices;4a03b0 resolves player RGBs.
function prepareTankGroups({write=true,quiet=false,data,exe,inventory}={}){
 data??=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));exe??=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));assert.equal(g.sha(data),ARCHIVE_SHA);assert.equal(g.sha(exe),EXE_SHA);inventory??=inspect(data);
 const manifest=archive.parse(data),resource=id=>{const entry=manifest.entries.find(e=>e.selector===id);assert(entry);return data.subarray(entry.offset,entry.offset+entry.size);},palette=g.enginePalette(data,manifest).rgb,groupColors=Buffer.alloc(7);
 for(let i=0;i<7;i++){const p=offset(exe,0x48c900+i*7);assert.equal(exe.readUInt16LE(p),0x05c6);assert.equal(exe.readUInt32LE(p+2),0x5a7d78+i);groupColors[i]=exe[p+6];}assert.deepEqual([...groupColors],[54,103,114,66,138,78,0]);
 const ownerColors=Buffer.from([[255,32,32],[32,255,32],[32,32,255],[255,255,32]].map(rgb=>commandPaletteColor(palette,rgb))),prefix=Buffer.alloc(980*2);
 for(let model=0;model<980;model++){const loc=modelLocation(model),mesh=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];let count=0;while(count<mesh.faces.length&&mesh.faces[count].color===102&&!(mesh.faces[count].flags&2))count++;prefix.writeUInt16LE(count,model*2);}
 const rows=resource('19:0').toString('ascii').split('*',1)[0].split(/\r?\n/).filter(s=>s.trim()),atlas=resource('11:16'),sprites=[];
 for(let group=0;group<6;group++)for(let rank=0;rank<6;rank++){const name='SELECT_G'+group+'_R'+rank,row=rows.find(line=>line.startsWith(name+','));assert(row,'Missing original group/rank descriptor');const fields=row.split(',').map(s=>s.trim()),x=rank*32,y=42+group*32;assert.deepEqual(fields,[name,'O',String(x),String(y),'32','32']);const pixels=Buffer.alloc(1024);for(let dy=0;dy<32;dy++)atlas.copy(pixels,dy*32,(y+dy)*256+x,(y+dy)*256+x+32);sprites.push({width:32,height:32,pixels});}
 const selection=encodeScenery(sprites,[]),header=Buffer.alloc(32);header.write('TNGG');[1,6,6,980,selection.length,11,0].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));const bytes=Buffer.concat([header,groupColors,ownerColors,prefix,selection]);if(write)fs.writeFileSync(path.join(__dirname,'world-assets/shared-tank-groups.bin'),bytes);if(!quiet)console.log(JSON.stringify({groupMarkers:36,modelPrefixCount:980,bytes:bytes.length,sha256:g.sha(bytes)}));return {bytes,groupColors,ownerColors,prefix,selection,sprites};
}
function prepareCommandMarkers({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));assert.equal(g.sha(data),ARCHIVE_SHA);assert.equal(g.sha(exe),EXE_SHA);
 const manifest=archive.parse(data),resource=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e,'Missing command marker resource');return data.subarray(e.offset,e.offset+e.size);};
 // 43f020 creates forty 979 nodes; 47aba0/41e360 use the 400e..4015 table.
 assert.equal(exe.readUInt32LE(offset(exe,0x43f037)+1),979);
 const inventory=inspect(data),bank=inventory.banks.find(b=>b.selector==='12:0'),models=MODEL_IDS.map(id=>bank.models[id-559]),angles=resource('1:0'),meshes=encodeCommandMeshes(models,angles.subarray(0x5000,0x5400)),sequences=commandSequences(exe),sine=angles.subarray(0,16384),shade=resource('16:0'),blend=resource('17:2'),weapons=resource('7:0');
 assert.equal(sine.length,16384);assert.equal(shade.length,8192);assert.equal(blend.length,65536);assert.equal(weapons.length,1920);
 const palette=g.enginePalette(data,manifest).rgb,colors=commandCursorColors(exe,palette);
 const integers=values=>{const b=Buffer.alloc(values.length*4);values.forEach((n,i)=>b.writeInt32LE(n,i*4));return b;},head=Buffer.alloc(32);head.write('TNCM');[1,meshes.length,8,4096,8192,65536,14].forEach((n,i)=>head.writeUInt32LE(n,4+i*4));
 const sequencesBytes=Buffer.concat(sequences.flatMap(s=>[integers([s.selector,s.flags,s.frames.length]),...s.frames.map(integers)]));
 //41a690/41a730 reserve group6 for ungrouped tanks. Its original rank icons
 //are gray; colored G0..G5 banks belong to assigned control groups.
 const selectionRows=resource('19:0').toString('ascii').split('*',1)[0].split(/\r?\n/).filter(s=>s.trim()).filter(line=>/^SELECT_G6_R[0-5],/.test(line)),atlas=resource('11:16');
 //Original117..122 reuse111..116 pixels with caret blend, not a different rank bank.
 const enemyRows=resource('19:0').toString('ascii').split('*',1)[0].split(/\r?\n/).filter(line=>/^ENEMYSELECT_G6_R[0-5],/.test(line));assert.equal(enemyRows.length,6);enemyRows.forEach((line,i)=>assert.deepEqual(line.split(',').map(s=>s.trim()),[`ENEMYSELECT_G6_R${i}`,'^','192',String(42+i*32),'32','32']));
 const selectionSprites=selectionRows.map((line,i)=>{assert.deepEqual(line.split(',').map(s=>s.trim()),[`SELECT_G6_R${i}`,'O','192',String(42+i*32),'32','32']);const pixels=Buffer.alloc(1024);for(let y=0;y<32;y++)atlas.copy(pixels,y*32,(42+i*32+y)*256+192,(42+i*32+y)*256+224);return {width:32,height:32,pixels};});assert.equal(selectionSprites.length,6);
 const selection=encodeScenery(selectionSprites,[]),bytes=Buffer.concat([head,meshes,sequencesBytes,colors,sine,shade,blend,weapons,integers([selection.length]),selection]),report={models:MODEL_IDS,meshBytes:meshes.length,bytes:bytes.length,sequences:sequences.map(s=>({selector:s.selector,frames:s.frames.length})),colors:[...colors],selectionStyles:6,resources:['12:0','1:0','16:0','17:2','7:0','19:0','11:16'],sha256:g.sha(bytes)};
 if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'training1-command-markers.bin'),bytes);}
 const groups=prepareTankGroups({write,quiet:true,data,exe,inventory}),rangeLight=rangeIndicatorArtwork(data,exe,resource),hoverNames=hoverNameArtwork(resource);if(write){fs.writeFileSync(path.join(__dirname,'world-assets/shared-range-indicator.bin'),rangeLight.bytes);fs.writeFileSync(path.join(__dirname,'world-assets/shared-hover-names.bin'),hoverNames.bytes);}if(!quiet)console.log(JSON.stringify({...report,rangeLightBytes:rangeLight.bytes.length,hoverNameBytes:hoverNames.bytes.length}));return {bytes,meshes,models,sequences,colors,sine,shade,blend,weapons,palette,selection,selectionSprites,report,groups,rangeLight,hoverNames};
}
if(require.main===module)prepareCommandMarkers();
module.exports={MODEL_IDS,commandSequences,commandCursorColors,commandPaletteColor,encodeCommandMeshes,prepareCommandMarkers,prepareTankGroups};
