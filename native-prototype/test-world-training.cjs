'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {program,TriggerReplay}=require('../scripts/training-triggers.cjs');
const {prepareTraining}=require('./prepare-training.cjs');
const root=path.join(__dirname,'world-research'),app=path.join(__dirname,'bin/tanktics-world.exe');
const p=program(fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin'))),rows=[];
// Observations drive both implementations, including pauses, skips and prerequisite failures.
const stay=(ticks,count,x,z,input=0,gate=0,sw=0,gone=0)=>{for(let i=0;i<ticks;i++)rows.push([count,x,z,input,gate,sw,gone]);};
stay(30,0,0,0);stay(1,0,1,24);stay(1,1,0,0);stay(5,1,1,24);stay(1,1,2,14);
stay(1,1,15,16);stay(1,1,11,15);stay(1,1,15,16);stay(1,1,1,1);stay(1,1,4,3);stay(1,1,1,1);
stay(1,1,25,1);stay(1,1,29,9);stay(50,1,29,9,2);stay(750,1,29,9,0,1,1);
stay(1,1,29,16,0,1,1);stay(1,1,29,18,0,1,1);stay(1,1,28,28);stay(2200,1,28,28,2);
for(const z of [25,26,27,28])stay(1,1,17,z);stay(2,1,17,29);
// Deterministic changing observations continue to exercise the retained enabled records.
let seed=1234567;for(let i=0;i<1000;i++){seed=(Math.imul(seed,1664525)+1013904223)>>>0;rows.push([1,seed%31,(seed>>>8)%31,seed&6,seed&1,(seed>>>2)&1,0]);}
const input=path.join(root,'training-trace-input.txt'),output=path.join(root,'training-trace-native.jsonl');fs.writeFileSync(input,rows.map(r=>r.join(' ')).join('\n')+'\n');
assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-triggers.bin')).equals(prepareTraining()),'Built trigger cache is current');
cp.execFileSync(app,['--training-trace',input,output],{stdio:'pipe'});
const native=fs.readFileSync(output,'utf8').trim().split(/\r?\n/).map(JSON.parse);assert.equal(native.length,rows.length);
const vm=new TriggerReplay(p.records);let checks=2;
for(let i=0;i<rows.length;i++){
 const [count,x,z,inputFlags,gate,sw,gone]=rows[i],effects=[];
 vm.step({tankCount:player=>player===0?count:0,occupied:(player,bx,bz)=>player===0&&count>0&&bx===x&&bz===z,inputFlags,gateNotClosed:()=>!!gate,switchActive:()=>!!sw,gone:ref=>!!(gone&(1<<ref)),effect:(op,a,trigger)=>effects.push([trigger,op,...a])});
 assert.deepStrictEqual(native[i],{flags:[...vm.flags],integers:[...vm.integers],timers:[...vm.timers],running:[...vm.running],enabled:vm.enabled.map(Number),clock:vm.levelClock,clockRunning:Number(vm.clockRunning),effects},'Native/replay mismatch at tick '+i);checks++;
 vm.events.length=0;
}
assert(vm.flags[13]&&vm.flags[19],'Trace reached second-gate and final-route prerequisites');checks++;
console.log(`${checks} Training cache/replay checks passed; ${rows.length} native ticks compared (all variables, timers, enablement and external actions)`);
