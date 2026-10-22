'use strict';
// 41eba0/4330b0: OBJHITS and OBJARM, independently of artwork preparation.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),assert=require('assert');
const archive=require('../extract_tankdata_fallback.cjs');
function prepareHealth({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
 assert.equal(crypto.createHash('sha256').update(data).digest('hex'),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');
 const entries=archive.parse(data).entries,h=entries.find(e=>e.selector==='2:0'),a=entries.find(e=>e.selector==='3:0');assert(h&&h.size===982*2&&a&&a.size===982*8);
 const bytes=Buffer.alloc(12+982*12);bytes.write('TNHD');bytes.writeUInt32LE(1,4);bytes.writeUInt32LE(982,8);
 for(let i=0;i<982;i++){const health=data.readInt16LE(h.offset+i*2),armor=data.readInt32LE(a.offset+i*8),kind=data.readInt32LE(a.offset+i*8+4);assert(health>0&&armor>=0&&armor<=65536&&kind>=0&&kind<7);[health,armor,kind].forEach((v,j)=>bytes.writeInt32LE(v,12+i*12+j*4));}
 if(write)fs.writeFileSync(path.join(__dirname,'world-assets/shared-health.bin'),bytes);if(!quiet)console.log(JSON.stringify({models:982,healthResource:'2:0',armorResource:'3:0',bytes:bytes.length}));return bytes;
}
function prepareDamageShade({write=true,quiet=false}={}){const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));assert.equal(crypto.createHash('sha256').update(data).digest('hex'),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');const e=archive.parse(data).entries.find(e=>e.selector==='16:6');assert(e&&e.size===8192);const header=Buffer.alloc(16);header.write('TNHF');[1,6,8192].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));const bytes=Buffer.concat([header,data.subarray(e.offset,e.offset+e.size)]);if(write)for(const folder of ['world-assets','bin/world-assets'])fs.writeFileSync(path.join(__dirname,folder,'shared-damage-shade.bin'),bytes);if(!quiet)console.log(JSON.stringify({damageShadeBytes:bytes.length,resource:'16:6'}));return bytes;}
if(require.main===module){prepareHealth();prepareDamageShade();}module.exports={prepareHealth,prepareDamageShade};
