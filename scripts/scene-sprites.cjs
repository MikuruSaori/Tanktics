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
function spriteAliases(exe){
 assert.equal(g.sha(exe),EXE_SHA,'Unsupported executable');
 // 0x467040 has a two-stage byte-selector -> code-target dispatch. Decode only
 // its pinned MOV AX,imm16 / RET leaves; never execute code or normalize cases
 // using the decompiler's ambiguous switch labels.
 const byteTable=offset(exe,0x4677ec),jumpTable=offset(exe,0x4674f4);
 return Array.from({length:980},(_,id)=>{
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
module.exports={EXE_SHA,parseSpriteTable,spriteAliases,spriteTexture,extractSprite};
