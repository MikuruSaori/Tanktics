'use strict';
const assert=require('assert');
const {prepareProjectiles}=require('./prepare-projectiles.cjs');
const result=prepareProjectiles({write:false,quiet:true});let checks=0;
const check=(a,b)=>{assert.deepStrictEqual(a,b);++checks;};
check(result.bytes.toString('ascii',0,4),'TNPJ');check(result.bytes.readUInt32LE(4),1);check(result.bytes.readUInt32LE(8),61);check(result.bytes.readUInt32LE(12),24);check(result.bytes.length,1480);
for(let i=0;i<61;i++)check(result.bytes.subarray(16+i*24,16+(i+1)*24),result.original.subarray(i*24,(i+1)*24));
console.log(checks+' original projectile-table preparation/provenance checks passed');
