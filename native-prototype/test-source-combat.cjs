'use strict';
const assert=require('assert'),{prepareSourceCombat}=require('./prepare-source-combat.cjs');
const r=prepareSourceCombat({write:false,quiet:true});let checks=0;const check=(a,b)=>{assert.deepStrictEqual(a,b);checks++;};check(r.bytes.length,6889);check(r.bytes.toString('ascii',0,4),'TNWC');
for(let i=0;i<80;i++){check(r.bytes.subarray(28+i*72,28+i*72+24),r.weapons.subarray(i*24,(i+1)*24));check(r.bytes.subarray(28+i*72+24,28+(i+1)*72),r.programs.subarray(i*48,(i+1)*48));}
for(let i=0;i<61;i++){const p=28+80*72+i*17;check(r.bytes.subarray(p,p+15),r.descriptors.subarray(i*15,(i+1)*15));check(r.bytes.readUInt16LE(p+15),r.models.readUInt16LE(i*2));}check(r.visuals.map(v=>v.model),[55,59]);check(r.visuals.map(v=>v.type),[2,8]);console.log(checks+' source weapon/program/projectile descriptor provenance checks passed');
