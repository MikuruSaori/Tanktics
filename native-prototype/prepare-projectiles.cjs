'use strict';
// Preserve the complete original5:0 projectile table independently of scene art.
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const archive=require('../extract_tankdata_fallback.cjs');
function prepareProjectiles({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
 assert.equal(crypto.createHash('sha256').update(data).digest('hex'),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');
 const entry=archive.parse(data).entries.find(e=>e.selector==='5:0');assert(entry&&entry.size===61*24,'Mixed original projectile table');
 const original=data.subarray(entry.offset,entry.offset+entry.size),header=Buffer.alloc(16);header.write('TNPJ');[1,61,24].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));const bytes=Buffer.concat([header,original]);
 if(write)for(const folder of ['world-assets','bin/world-assets']){const dir=path.join(__dirname,folder);fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(path.join(dir,'shared-projectiles.bin'),bytes);}
 if(!quiet)console.log(JSON.stringify({projectileDefinitions:61,bytes:bytes.length}));return {bytes,original,entry};
}
if(require.main===module)prepareProjectiles();module.exports={prepareProjectiles};
