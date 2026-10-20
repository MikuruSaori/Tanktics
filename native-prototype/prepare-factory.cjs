'use strict';
// 430820 preserves four-byte queue records, byte3 flags, owner and factory era.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),assert=require('assert');
const {decodeLevel}=require('./original-level.cjs');
function prepareFactory({level='L:0',write=true,quiet=false,source=null}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'));
 assert.equal(crypto.createHash('sha256').update(data).digest('hex'),'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f','Unsupported original archive');
 source=source||decodeLevel(data,level);assert.equal(source.def.level,level);const factories=source.entities.flatMap((e,entity)=>e.role===5?[{entity,offset:e.offset,owner:e.owner,era:e.subtype,flags:e.productionFlags,orders:e.productionEntries}]:[]);
 const bytes=Buffer.alloc(20+factories.reduce((n,f)=>n+24+f.orders.length*4,0));bytes.write('TNFP');[1,source.def.index,source.terrain.outer,factories.length].forEach((v,i)=>bytes.writeUInt32LE(v,4+i*4));let p=20;
 for(const f of factories){assert(f.owner>=0&&f.owner<source.players.length&&f.era>=0&&f.era<=4&&f.flags>=0&&f.flags<=255&&f.orders.length<=128);for(const v of [f.entity,f.offset,f.owner,f.era,f.flags,f.orders.length]){bytes.writeUInt32LE(v,p);p+=4;}for(const order of f.orders){assert.equal(order.length,4);for(const v of order)bytes[p++]=v;}}
 assert.equal(p,bytes.length);if(write)fs.writeFileSync(path.join(__dirname,'world-assets',source.def.name+'-factory.bin'),bytes);
 if(!quiet)console.log(JSON.stringify({level,factories:factories.length,orders:factories.reduce((n,f)=>n+f.orders.length,0),bytes:bytes.length}));return {bytes,factories,source};
}
if(require.main===module)prepareFactory({level:process.argv[2]||'L:0'});
module.exports={prepareFactory};
