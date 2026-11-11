'use strict';
// Build the isolated OFFLINE lifter with existing project LLVM and pinned
// third-party source checkouts. No original-game payload enters source control.
const fs=require('node:fs');
const path=require('node:path');
const {spawnSync}=require('node:child_process');
const sourceRoot=path.resolve(__dirname,'..');
const projectRoot=path.resolve(process.argv[2]||sourceRoot);
const deps=path.join(projectRoot,'native-prototype/deps');
const trial=path.join(deps,'static-recomp-trial');
const sw=path.join(trial,'SwARc'),zy=path.join(trial,'zydis');
const build=path.join(trial,'SwARc-lifter-build');
const llvm=path.join(deps,'llvm/llvm-mingw-20261006-ucrt-x86_64/bin');
fs.mkdirSync(build,{recursive:true});
const walk=(dir,ext,recursive=false)=>fs.readdirSync(dir,{withFileTypes:true}).flatMap(e=>
  e.isDirectory()?(recursive?walk(path.join(dir,e.name),ext,true):[]):e.name.endsWith(ext)?[path.join(dir,e.name)]:[]);
const sources=[...walk(path.join(zy,'src'),'.c',true),...walk(path.join(zy,'dependencies/zycore/src'),'.c',true),
  ...walk(path.join(sw,'tools/lifter_x86'),'.cpp'),path.join(sw,'platforms/win32/lifter/pe_reader.cpp'),
  path.join(sw,'platforms/win32/src/win32/pe_image.cpp'),
  path.join(sw,'platforms/win32/src/win32/unwind.cpp'),
  path.join(sourceRoot,'native-prototype/recomp-trial/guest-memory-windows.cpp')];
const includes=[zy+'/include',zy+'/src',zy+'/dependencies/zycore/include',sw+'/src',sw+'/platforms/win32/src',sw+'/tools/lifter_x86'].map(x=>'-I'+x);
const log=path.join(build,'build.log');fs.writeFileSync(log,'');
const patch=path.join(sourceRoot,'native-prototype/recomp-trial/swarc-pe-sections.patch');
const check=spawnSync('git',['apply','--check',patch],{cwd:sw,windowsHide:true});
if(check.status===0){const applied=spawnSync('git',['apply',patch],{cwd:sw,windowsHide:true});
  if(applied.status!==0)throw Error('Cannot apply executable-section patch');}
else if(spawnSync('git',['apply','--reverse','--check',patch],{cwd:sw,windowsHide:true}).status!==0)
  throw Error('SwARc executable-section patch does not match this checkout');
function run(exe,args){const r=spawnSync(exe,args,{encoding:'utf8',windowsHide:true,maxBuffer:16*1024*1024});
  fs.appendFileSync(log,(r.stdout||'')+(r.stderr||''));
  if(r.error||r.status!==0){console.error(r.error?.message||r.stderr);process.exit(r.status||1);}}
const objects=sources.map((source,i)=>{const object=path.join(build,i+'.o');
  run(path.join(llvm,source.endsWith('.cpp')?'clang++.exe':'clang.exe'),[
    source.endsWith('.cpp')?'-std=c++20':'-std=c11','-O1','-ffunction-sections',
    '-DZYDIS_STATIC_BUILD','-DZYCORE_STATIC_BUILD',...includes,'-c',source,'-o',object]);return object;});
const output=path.join(build,'recomp_lift.exe');
run(path.join(llvm,'clang++.exe'),['-static','-Wl,--gc-sections',...objects,'-o',output]);
console.log(JSON.stringify({offlineLifter:output,objects:objects.length}));
