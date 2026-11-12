'use strict';
// Build-specific original four-era gameplay frame and widget artwork (0:0).
const fs=require('fs'),path=require('path'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs');
const {ARCHIVE_SHA}=require('../scripts/inspect-world-terrain.cjs'),{EXE_SHA}=require('../scripts/scene-sprites.cjs'),{offset}=require('./prepare-world.cjs');
const sidebarEras=['STON','MEDI','MODN','FUTU'],sidebarPrefixes=['training1','medieval','industrial','future'];
function sidebarRecords(resource,eraIndex=0){
 const root=g.chunks(resource),era=root[0].children.find(n=>n.tag===sidebarEras[eraIndex]);assert(era,'Missing original era interface');
 const records=[];let border=0;
 for(const node of era.children[0].children[0].children){
  if(['IVER','BRDN','WINS','LOSE','TBGC'].includes(node.tag))continue;
  const children=node.children||g.chunks(resource,node.data_offset,node.end_exclusive),data=children.find(n=>n.tag==='DATA');assert(data,'Missing widget DATA');
  const words=Array.from({length:data.length/2},(_,i)=>resource.readUInt16BE(data.data_offset+i*2)),frame=node.tag==='PANL'||node.tag==='BRDP';assert.equal(data.length,frame?8:node.tag==='HLTK'?36:24);
  const [x,y,width,height]=words.slice(frame?0:3,frame?4:7),id=frame?(node.tag==='PANL'?-1:-2-border++):words[0];
  assert(width>0&&height>0&&x+width<=640&&y+height<=480,'Unsupported sidebar rectangle');
  const states=children.filter(n=>n.tag==='BODY').map(n=>{if(!n.length)return Buffer.alloc(0);assert.equal(n.length,(width*height+3)&~3,'Unexpected widget BODY extent');return Buffer.from(resource.subarray(n.data_offset,n.data_offset+width*height));});
  assert.equal(states.length,frame?1:node.tag==='HLTK'?0:6);records.push({tag:node.tag,id,x,y,width,height,states});
 }
 assert.deepEqual(records.slice(0,4).map(r=>[r.id,r.x,r.y,r.width,r.height]),[[-1,0,0,168,480],[-2,168,0,472,8],[-3,168,472,472,8],[-4,632,8,8,464]]);
 assert.equal(new Set(records.map(r=>r.id)).size,records.length);return records;
}
//41caad/41cab8/41cac3 read the LOW byte of three DATA words.
//The high bytes and fourth word are not interpreted by the native loader.
function sidebarMiniatureStyle(resource,eraIndex=0){
 const root=g.chunks(resource),era=root[0].children.find(n=>n.tag===sidebarEras[eraIndex]);assert(era,'Missing original era interface');
 const nodes=era.children[0].children[0].children.filter(n=>n.tag==='TBGC');assert.equal(nodes.length,1,'Missing/duplicate miniature style');
 const node=nodes[0],children=node.children||g.chunks(resource,node.data_offset,node.end_exclusive),data=children.find(n=>n.tag==='DATA');assert(data&&data.length===8,'Invalid miniature style DATA');
 return {shadowColor:resource[data.data_offset+1],offsetX:resource[data.data_offset+3],offsetY:resource[data.data_offset+5]};
}
function encodeSidebarMiniatureStyle(style){
 const bytes=Buffer.alloc(20);bytes.write('TNMS');bytes.writeUInt32LE(1,4);
 ['shadowColor','offsetX','offsetY'].forEach((field,i)=>{assert(Number.isInteger(style[field])&&style[field]>=0&&style[field]<=255,'Invalid miniature style byte');bytes.writeUInt32LE(style[field],8+i*4);});return bytes;
}
//419490/4194c0 narrow the relative index to one byte, then read at
//624580+i and624588+i without an eight-entry bound. Preserve the exact
//overlapping264-byte readable window, including adjacent shipped data.
//This is the original lookup, not a fabricated256-entry color design.
function encodeSidebarHealthLookup(exe){
 assert.equal(g.sha(exe),EXE_SHA,'Unsupported executable identity');const start=offset(exe,0x624580),end=offset(exe,0x624687);assert.equal(end-start,263,'Noncontiguous native HEALTH lookup');
 const bytes=Buffer.alloc(272);bytes.write('TNHC');bytes.writeUInt32LE(1,4);exe.copy(bytes,8,start,end+1);return bytes;
}
function encodeGameplaySidebar(records,eraIndex=0){
 const ints=values=>{const b=Buffer.alloc(values.length*4);values.forEach((v,i)=>b.writeInt32LE(v,i*4));return b;},header=Buffer.alloc(16);header.write('TNSB');header.writeUInt32LE(eraIndex?2:1,4);header.writeUInt32LE(records.length,8);header.writeUInt32LE(eraIndex,12);
 return Buffer.concat([header,...records.flatMap(r=>[Buffer.from(r.tag),ints([r.id,r.x,r.y,r.width,r.height,r.states.length]),...r.states.flatMap(b=>[ints([b.length]),b])])]);
}
//BRDN is the separate panel-hidden frame, not the left slice of PANL.
//Keep it in a companion so the installed TNSBv1/v2 caches remain compatible.
function sidebarHiddenBorders(resource,eraIndex=0){
 const era=g.chunks(resource)[0].children.find(n=>n.tag===sidebarEras[eraIndex]);assert(era,'Missing original era interface');
 const records=era.children[0].children[0].children.filter(n=>n.tag==='BRDN').map(node=>{const children=node.children||g.chunks(resource,node.data_offset,node.end_exclusive),data=children.find(n=>n.tag==='DATA'),body=children.find(n=>n.tag==='BODY');assert(data&&data.length===8&&body,'Missing original hidden border');const rectangle=Array.from({length:4},(_,i)=>resource.readUInt16BE(data.data_offset+i*2));assert.equal(body.length,rectangle[2]*rectangle[3]);return {rectangle,pixels:Buffer.from(resource.subarray(body.data_offset,body.data_offset+body.length))};});
 assert.deepEqual(records.map(r=>r.rectangle),[[0,0,640,8],[0,472,640,8],[0,8,8,464],[632,8,8,464]]);return records;
}
function encodeSidebarHiddenBorders(records,eraIndex){
 const header=Buffer.alloc(16);header.write('TNBR');header.writeUInt32LE(1,4);header.writeUInt32LE(eraIndex,8);header.writeUInt32LE(records.length,12);return Buffer.concat([header,...records.flatMap(r=>{const rectangle=Buffer.alloc(16);r.rectangle.forEach((v,i)=>rectangle.writeUInt32LE(v,i*4));return [rectangle,r.pixels];})]);
}
function validateSidebarSources(source,exe){assert.equal(g.sha(source),ARCHIVE_SHA,'Unsupported archive identity');assert.equal(g.sha(exe),EXE_SHA,'Unsupported executable identity');}
function prepareGameplaySidebar({write=true,quiet=false,eraIndex=0}={}){
 assert(Number.isInteger(eraIndex)&&eraIndex>=0&&eraIndex<4);
 const source=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe'));validateSidebarSources(source,exe);
 const manifest=archive.parse(source),entry=manifest.entries.find(e=>e.selector==='0:0');assert(entry);const resource=source.subarray(entry.offset,entry.offset+entry.size),records=sidebarRecords(resource,eraIndex),bytes=encodeGameplaySidebar(records,eraIndex),miniatureStyle=sidebarMiniatureStyle(resource,eraIndex),miniatureBytes=encodeSidebarMiniatureStyle(miniatureStyle),healthLookupBytes=encodeSidebarHealthLookup(exe),palette=g.enginePalette(source,manifest).rgb;
 const report={healthLookupBytes:healthLookupBytes.length,healthLookupSHA256:g.sha(healthLookupBytes),miniatureStyle,miniatureStyleSHA256:g.sha(miniatureBytes),resource:'0:0',era:sidebarEras[eraIndex],records:records.length,frames:4,widgets:records.length-4,bytes:bytes.length,sha256:g.sha(bytes),minimap:'unimplemented',dynamicHealth:'explicit inputs only; original gameplay damage systems remain absent'};
 const hiddenBorders=sidebarHiddenBorders(resource,eraIndex),hiddenBorderBytes=encodeSidebarHiddenBorders(hiddenBorders,eraIndex);report.hiddenBorderBytes=hiddenBorderBytes.length;report.hiddenBorderSHA256=g.sha(hiddenBorderBytes);
 if(write){const dir=path.join(__dirname,'world-assets');fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,sidebarPrefixes[eraIndex]+'-gameplay-sidebar.bin'),bytes);fs.writeFileSync(path.join(dir,sidebarPrefixes[eraIndex]+'-gameplay-border.bin'),hiddenBorderBytes);fs.writeFileSync(path.join(dir,sidebarPrefixes[eraIndex]+'-sidebar-miniature.bin'),miniatureBytes);fs.writeFileSync(path.join(dir,'training1-sidebar-health-lookup.bin'),healthLookupBytes);}if(!quiet)console.log(JSON.stringify(report));return {bytes,records,hiddenBorders,hiddenBorderBytes,miniatureStyle,miniatureBytes,healthLookupBytes,palette,resource,report};
}
if(require.main===module)for(let eraIndex=0;eraIndex<4;eraIndex++)prepareGameplaySidebar({eraIndex});
module.exports={sidebarRecords,sidebarMiniatureStyle,encodeSidebarMiniatureStyle,encodeSidebarHealthLookup,encodeGameplaySidebar,sidebarHiddenBorders,encodeSidebarHiddenBorders,validateSidebarSources,prepareGameplaySidebar};
