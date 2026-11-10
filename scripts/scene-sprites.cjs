'use strict';
const assert=require('assert'),g=require('../decode_graphics.cjs');
const {offset}=require('../native-prototype/prepare-world.cjs');
const EXE_SHA='efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10';
function parseSpriteTable(bytes){
 const rows=bytes.toString('ascii').split('*')[0].trim().split(/\r?\n/);assert.equal(rows.length,215,'Unsupported sprite table');
 return rows.map((row,index)=>{
  const [name,...fields]=row.split(',').map(s=>s.trim()),[page,x,y,width,height]=fields.map(Number);
  assert(fields.length===5&&fields.every(s=>/^\d+$/.test(s)),'Invalid sprite fields');
  assert(width>0&&height>0&&x+width<=256&&y+height<=256,'Sprite rectangle outside texture');
  return {index,name,page,x,y,width,height};
 });
}
function spriteAliases(exe,count=980){
 assert.equal(g.sha(exe),EXE_SHA,'Unsupported executable');assert(Number.isInteger(count)&&count>=0&&count<=982,'Unsupported native sprite alias count');
 // 0x467040 has a two-stage byte-selector -> code-target dispatch. Decode only
 // its pinned MOV AX,imm16 / RET leaves; never execute code or normalize cases
 // using the decompiler's ambiguous switch labels.
 const byteTable=offset(exe,0x4677ec),jumpTable=offset(exe,0x4674f4);
 return Array.from({length:count},(_,id)=>{
  if(id>=224){const selector=exe[byteTable+id-224];assert(selector<190,'Invalid sprite selector');const p=offset(exe,exe.readUInt32LE(jumpTable+selector*4));if(exe.subarray(p,p+5).equals(Buffer.from('660dffffc3','hex')))return 65535;assert(exe[p]===0x66&&exe[p+1]===0xb8&&exe[p+4]===0xc3,'Unsupported sprite dispatch leaf');return exe.readUInt16LE(p+2);}
  if(id===56)return 0;if(id===70)return 189;if(id>=85&&id<=99)return id-85+72;
  return ({193:1,194:2,223:190})[id]??65535;
 });
}
function spriteTexture(sprite){
 const id=sprite.index;
 if(id===0||id===189||id>=72&&id<=86)return 21+sprite.page;
 if(id===1||id===2||id===190||id>=94&&id<=109)return 27+sprite.page;
 if(id===3||id===4||id===191||id===113||id>=117&&id<=137)return 34+sprite.page;
 if(id>=5&&id<=7||id===192||id>=140&&id<=164)return 41+sprite.page;
 return sprite.page;
}
function extractSprite(texture,sprite){
 assert.equal(texture.length,65536,'Invalid sprite texture page');const {x,y,width,height}=sprite,pixels=Buffer.alloc(width*height);
 // A top-down diagnostic crop of atlas rows. The native sampler decrements V
 // in its own screen/scanline coordinate system; do not transplant that alone
 // into a top-down PNG (it turns the artwork upside down).
 for(let row=0;row<height;row++)texture.copy(pixels,row*width,(y+row)*256+x,(y+row)*256+x+width);
 return {width,height,pixels};
}
function switchIdleFrames(data,manifest,style=0){
 // Named off-state sequences; model70 uses Stoneage page4,223 Medieval page4.
 assert(style>=0&&style<=3,'Unreviewed switch artwork style');const name=['stoneswoff','mediswoff','modswoff','futswoff'][style],page=[25,31,37,45][style],width=style?62:63,height=style===1?32:33,table=style>=2?3:4;
 const bytes=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e,'Missing switch resource');return data.subarray(e.offset,e.offset+e.size);};
 const row=bytes('20:0').toString('ascii').split(/\r?\n/).find(s=>new RegExp('^'+name+'\\s').test(s));assert(row,'Missing original switch animation');
 const fields=row.split(',').map(s=>s.trim());assert(new RegExp('^'+name+'\\s+fr=2\\s+tb='+table+'\\s+opac stoneage$').test(fields.shift()),'Unsupported switch animation descriptor');
 assert.equal(fields.length,10,'Unsupported switch frame count');
 return [0,5].map(i=>{assert.equal(fields[i],'O');const [x,y,w,h]=fields.slice(i+1,i+5).map(Number);assert([x,y,w,h].every(Number.isInteger)&&y===0&&w===width&&h===height&&x===(i?2*width:width),'Unsupported switch frame bounds');return {...extractSprite(bytes('11:'+page),{x,y,width:w,height:h}),atlasX:x,atlasY:y};});
}
//486b80/4808e0 style4 is the generic transmitter delivery socket, model895.
function socketSwitchArtwork(data,manifest,exe){
 assert.equal(g.sha(exe),EXE_SHA);const bytes=selector=>{const e=manifest.entries.find(e=>e.selector===selector);assert(e);return data.subarray(e.offset,e.offset+e.size);};const rows=bytes("20:0").toString("ascii").split(/\r?\n/),sprites=[];for(const [name,xs] of [["genswon",[0]],["genswoff",[66,132]]]){const row=rows.find(r=>r.startsWith(name+" "));assert(row,"Missing original socket animation");const fields=row.split(",").map(v=>v.trim());assert(new RegExp("^"+name+"\\s+fr="+(name==="genswon"?1:2)+"\\s+tb=13 opac stoneage$").test(fields.shift()));assert.equal(fields.length,xs.length*5);for(let i=0;i<xs.length;i++){assert.equal(fields[i*5],"O");const [x,y,width,height]=fields.slice(i*5+1,i*5+5).map(Number);assert.deepEqual([x,y,width,height],[xs[i],219,66,37]);sprites.push(extractSprite(bytes("11:13"),{x,y,width,height}));}}
 const table=parseSpriteTable(bytes("21:0")),alias=spriteAliases(exe)[895];assert.equal(alias,194);assert.deepEqual([table[alias].page,table[alias].x,table[alias].y,table[alias].width,table[alias].height],[13,66,219,66,37]);for(const [sequence,frames] of [[91,2],[92,1]]){const at=offset(exe,0x686000+sequence*3),word=exe.readUInt16LE(at);assert.equal((word>>>11)+1,frames);assert.equal(exe[at+2]&31,frames===2?3:1);assert(exe[at+2]&128);}return {sprites,frameTicks:3};
}
function switchIdleTiming(exe,style=0){
 assert(style>=0&&style<=3,'Unreviewed switch timing style');assert.equal(g.sha(exe),EXE_SHA,'Unsupported executable');const sequence=83+2*style,p=offset(exe,0x686000+sequence*3),word=exe.readUInt16LE(p),flags=exe[p+2];
 const first=word&2047,frames=(word>>>11)+1,frameTicks=flags&31,loop=!!(flags&128);
 assert(first===606+3*style&&frames===2&&frameTicks===3&&loop,'Unsupported switch timing');
 // 0x446ed0 waits until 0x31 milliseconds have elapsed per game update.
 return {sequence,first,frames,frameTicks,loop,nominalTickMs:49};
}
module.exports={EXE_SHA,parseSpriteTable,spriteAliases,spriteTexture,extractSprite,switchIdleFrames,switchIdleTiming,socketSwitchArtwork};
