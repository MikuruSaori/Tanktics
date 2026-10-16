'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto'),{spawnSync}=require('child_process');
const root=__dirname,exe=path.join(root,'bin/tanktics-menu.exe');
const records=[];function run(name,args,env={}){const r=spawnSync(exe,args,{cwd:root,encoding:'utf8',timeout:30000,env:{...process.env,...env}});const record={name,args,exit:r.status,error:r.error?.message,stdout:r.stdout,stderr:r.stderr};records.push(record);fs.writeFileSync(path.join(root,'audio-validation-results.json'),JSON.stringify(records,null,2));assert.equal(r.status,0,name+': '+r.stderr);return record;}
run('menu behavior and sound event hooks',['--self-test']);
run('audio load, byte roundtrip, policy, actual device drain, missing-file behavior',['--audio-test']);
run('menu visual regression with real audio',['--verify','--capture-dir',path.join(root,'audio-screenshots')]);
run('graceful unavailable audio device',['--verify','--capture-dir',path.join(root,'audio-disabled-screenshots')],{SDL_AUDIO_DRIVER:'deliberately-unavailable',SDL_AUDIODRIVER:'deliberately-unavailable'});
assert(records[3].stderr.includes('Audio disabled:'));
let visuals=[];for(let i=0;i<5;i++){const original=fs.readFileSync(path.join(root,`screenshots/verify_${i}.bmp`));for(const dir of ['audio-screenshots','audio-disabled-screenshots']){const actual=fs.readFileSync(path.join(root,dir,`verify_${i}.bmp`));assert(original.equals(actual),`Visual change in ${dir}/${i}`);visuals.push({capture:dir+`/verify_${i}.bmp`,identicalToKnownGood:true,sha256:crypto.createHash('sha256').update(actual).digest('hex')});}}
fs.writeFileSync(path.join(root,'audio-visual-regression.json'),JSON.stringify(visuals,null,2));console.log('All four native runs exit 0; all ten captures byte-identical to previous known-good captures.');
