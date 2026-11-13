'use strict';
// Copies the proposed source plus owned DATA only into a new local review folder.
const fs=require('fs'),path=require('path'),cp=require('child_process'),assert=require('assert');
const root=path.dirname(__dirname),out=path.join(root,'repository-review/source-build-check'),policy=require('./repository-policy.json');
assert(!fs.existsSync(out),'Source build check already exists; preserve it and select a new folder for a new independent run.');fs.mkdirSync(out,{recursive:true});
for(const file of policy.files){const target=path.join(out,file);fs.mkdirSync(path.dirname(target),{recursive:true});fs.copyFileSync(path.join(root,file),target,fs.constants.COPYFILE_EXCL);}
function copyDir(src,dst){fs.mkdirSync(dst,{recursive:true});for(const ent of fs.readdirSync(src,{withFileTypes:true})){assert(!ent.isSymbolicLink());const s=path.join(src,ent.name),d=path.join(dst,ent.name);if(ent.isDirectory())copyDir(s,d);else fs.copyFileSync(s,d,fs.constants.COPYFILE_EXCL);}}
fs.mkdirSync(path.join(out,'game/data'),{recursive:true});fs.copyFileSync(path.join(root,'game/data/tankdata.bin'),path.join(out,'game/data/tankdata.bin'));copyDir(path.join(root,'game/data/audio'),path.join(out,'game/data/audio'));fs.copyFileSync(path.join(root,'game/data/hstable'),path.join(out,'game/data/hstable'));
const compiler=process.env.TANKTICS_CXX||path.join(root,'native-prototype/deps/llvm/llvm-mingw-20261006-ucrt-x86_64/bin/clang++.exe'),sdl=process.env.TANKTICS_SDL_ROOT||path.join(root,'native-prototype/deps/sdl/SDL3-3.4.18/x86_64-w64-mingw32');
let records=[];function run(exe,args){const r=cp.spawnSync(exe,args,{cwd:out,encoding:'utf8',timeout:60000});records.push({exe,args,exit:r.status,stdout:r.stdout,stderr:r.stderr,error:r.error?.message});fs.writeFileSync(path.join(root,'repository-review/source-build-results.json'),JSON.stringify(records,null,2));assert.equal(r.status,0,r.stderr||r.stdout);}
run('node',[path.join(out,'test_localization.cjs')]);
run('powershell.exe',['-NoProfile','-ExecutionPolicy','Bypass','-File',path.join(out,'native-prototype/build.ps1'),'-Compiler',compiler,'-SDLRoot',sdl]);
const exe=path.join(out,'native-prototype/bin/tanktics-menu.exe');run(exe,['--sound-options-test']);run(exe,['--audio-test']);
console.log('Proposed source + owned archive/audio builds and passes native tests without original executable, extracted assets, saved localization JSON or REA evidence.');
