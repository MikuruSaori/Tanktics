'use strict';
// Inputs bridge retained normal-host contact caches to fields read by the
// original grid constructor. This is not an original-runtime memory capture.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert');
const root=path.resolve(process.argv[2]),out=path.resolve(process.argv[3]);
const assets=path.join(root,'native-prototype/bin/world-assets');
const drive=fs.readFileSync(path.join(assets,'training1-drive.bin'));
assert.equal(drive.toString('ascii',0,4),'TNDV');assert.equal(drive.readUInt32LE(4),1);
fs.mkdirSync(out,{recursive:true});
for(const name of ['stoneage1-content','stoneage2','stoneage3','stoneage4','training1','medieval1','industrial1','future1']){
 const contact=fs.readFileSync(path.join(assets,name+'-contact.bin'));
 assert.equal(contact.toString('ascii',0,4),'TNCT');const version=contact.readUInt32LE(4),n=contact.readUInt32LE(8);
 assert(n>0&&n<=127&&version>=2&&version<=7);const start=version>=3?48:32;
 const bytes=Buffer.alloc(16+128*128*16+128*128*4+1000);bytes.write('TNGI');bytes.writeUInt32LE(2,4);bytes.writeUInt32LE(n,8);
 // Original resource6:0, retained byte-for-byte in the driving cache.
 drive.copy(bytes,16+128*128*20,20,1020);
 for(let x=0;x<n;x++)for(let z=0;z<n;z++){
  const src=start+(x*n+z)*32,dst=16+(x*128+z)*16;
  const shape=contact.readInt32LE(src+4);assert(shape>=0&&shape<47);bytes[dst+6]=shape;
  for(let q=0;q<4;q++){const material=contact.readInt32LE(src+8+q*4);assert(material>=0&&material<=4);bytes[dst+10+q]=material<<2;}
  // Existing ContactWorld::material(integer,integer) selects sector3.
  const material=contact.readInt32LE(src+20);let mask=0;
  for(let c=0;c<6;c++)if(drive.readInt32LE(20+(9+c)*40+8+material*4)===0)mask|=1<<c;
  bytes.writeUInt32LE(mask,16+128*128*16+(z*128+x)*4);
 }
 const file=path.join(out,name+'.bin');fs.writeFileSync(file,bytes);console.log(JSON.stringify({name,dimension:n,bytes:bytes.length}));
}
