'use strict';
// Read only the verified archive; write exclusively inside this prototype.
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const root=path.dirname(__dirname),out=path.join(__dirname,'assets');
const a=require('../extract_tankdata_fallback.cjs'),g=require('../decode_graphics.cjs'),inspect=require('../inspect_main_menu_assets.cjs').inspect;
const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),m=a.parse(data),r=inspect(data);
fs.mkdirSync(out,{recursive:true});
const records=[];
function write(name,b){const p=path.join(out,name);if(fs.existsSync(p)&&!fs.readFileSync(p).equals(b))throw Error('refusing to change '+name);fs.writeFileSync(p,b);records.push({name,bytes:b.length,sha256:g.sha(b)});}
write('palette.rgb',r.palette.rgb);
//412740/415430 select NEWHEAD2 for the centered help strip.
const fontResource=selector=>{const e=m.entries.find(e=>e.selector===selector);if(!e)throw Error('Missing menu font '+selector);return data.subarray(e.offset,e.offset+e.size);};
const fontMetadata=fontResource('14:2'),fontPixels=fontResource('15:2');
if(fontMetadata.length!==2048||fontPixels.length!==97604)throw Error('Unsupported original NEWHEAD font');
for(let i=0;i<256;i++){const w=fontMetadata.readUInt16LE(i*8),h=fontMetadata.readUInt16LE(i*8+2),at=fontMetadata.readUInt32LE(i*8+4);if(w<1||w>64||h<1||h>64||at+w*h>fontPixels.length)throw Error('Invalid NEWHEAD glyph');}
write('newhead-glyphs.bin',fontMetadata);write('newhead-pixels.idx',fontPixels);
write('base.idx',g.decodePanel(data,m,0).indices);
for(const w of r.widgets)for(const f of w.frames)if(f.indices)write(`widget_${w.id}_${f.body_index}.idx`,f.indices);
const cursor=m.entries.find(e=>e.selector==='35:1');
for(let i=0;i<10;i++){const b=Buffer.alloc(1296);for(let y=0;y<36;y++)data.copy(b,y*36,cursor.offset+y*360+i*36,cursor.offset+y*360+i*36+36);write(`cursor_${i}.idx`,b);}
const strings=require('../read_tankdata_localization.cjs').readLocalization(data,m).strings;
const header=['// Generated from recovered structure and original localization.','#pragma once','struct Def { int id,type,x,y,w,h,count; };','constexpr Def defs[] = {',...r.widgets.slice().reverse().map(w=>`{${w.id},${w.type},${w.x},${w.y},${w.width},${w.height},${w.frames.filter(f=>f.indices).length}},`),'};','inline const char* originalText(int id) { switch(id) {',...[0,2,3,4,5,6,323,346,350].map(id=>`case ${id}: return ${JSON.stringify(strings.find(s=>s.id===id).text)};`),'default: return ""; }}'].join('\n');
fs.writeFileSync(path.join(__dirname,'generated-menu.h'),header);
fs.writeFileSync(path.join(out,'manifest.json'),JSON.stringify({archive_sha256:m.archive_sha256,records},null,2));
console.log(`Prepared ${records.length} original indexed assets; no source files modified.`);
