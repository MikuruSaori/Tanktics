'use strict';
// Reuse the retained, hash-verified original 32px Tanktics icon. No artwork changes.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),zlib=require('node:zlib');
function prepare(runtime,output){
 const exe=fs.readFileSync(path.join(runtime,'game/tanktics.exe')),dib=exe.subarray(788512,789256);
 if(crypto.createHash('sha256').update(dib).digest('hex')!=='10ae9cfc61994849272bad9cecb3b0b1b82765050fe5bf929dab5b07469560c5')throw Error('Original icon resource differs');
 const pixels=Buffer.alloc(32*32*4);
 for(let y=0;y<32;y++)for(let x=0;x<32;x++){
  const sy=31-y,index=(dib[104+sy*16+(x>>1)]>>(x%2?0:4))&15,transparent=(dib[616+sy*4+(x>>3)]>>(7-x%8))&1;
  pixels.set([dib[42+index*4],dib[41+index*4],dib[40+index*4],transparent?0:255],(y*32+x)*4);
 }
 const crc=bytes=>{let c=0xffffffff;for(const b of bytes){c^=b;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return(c^0xffffffff)>>>0;};
 const chunk=(name,data)=>{const type=Buffer.from(name),out=Buffer.alloc(data.length+12);out.writeUInt32BE(data.length);type.copy(out,4);data.copy(out,8);out.writeUInt32BE(crc(Buffer.concat([type,data])),data.length+8);return out;};
 for(const [density,size]of[['mdpi',48],['hdpi',72],['xhdpi',96],['xxhdpi',144],['xxxhdpi',192]]){
  const raw=Buffer.alloc((size*4+1)*size),header=Buffer.alloc(13);header.writeUInt32BE(size);header.writeUInt32BE(size,4);header[8]=8;header[9]=6;
  for(let y=0;y<size;y++)for(let x=0;x<size;x++){const src=(Math.floor(y*32/size)*32+Math.floor(x*32/size))*4;pixels.copy(raw,y*(size*4+1)+1+x*4,src,src+4);}
  const folder=path.join(output,'mipmap-'+density);fs.mkdirSync(folder,{recursive:true});fs.writeFileSync(path.join(folder,'ic_launcher.png'),Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]));
 }
 return {sourceSha256:'10ae9cfc61994849272bad9cecb3b0b1b82765050fe5bf929dab5b07469560c5',sizes:[48,72,96,144,192]};
}
module.exports={prepare};
if(require.main===module)console.log(prepare(path.resolve(process.argv[2]),path.resolve(process.argv[3])));
