'use strict';
// Follow the pinned tool's own SoftFloat source selection and configuration.
const fs=require('node:fs'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const root=path.resolve(process.argv[2]);
const deps=path.join(root,'native-prototype/deps'),trial=path.join(deps,'static-recomp-trial');
const sw=path.join(trial,'SwARc'),soft=path.join(trial,'softfloat/source');
const build=path.join(trial,'float-build'),llvm=path.join(deps,'llvm/llvm-mingw-20261006-ucrt-x86_64/bin');
fs.mkdirSync(build,{recursive:true});
const cmake=fs.readFileSync(path.join(sw,'cmake/softfloat.cmake'),'utf8');
const platform=cmake.match(/file\(WRITE[^\[]*\[=\[([\s\S]*?)\]=\]/);
if(!platform)throw Error('Pinned SoftFloat platform configuration not found');
fs.writeFileSync(path.join(build,'platform.h'),platform[1]);
function list(name){const match=cmake.match(new RegExp('set\\('+name+'\\s+([\\s\\S]*?)\\)'));
 if(!match)throw Error('Missing upstream source list '+name);return match[1].replace(/#[^\n]*/g,'').trim().split(/\s+/);}
const sources=[...list('SOFTFLOAT_PRIMITIVES'),...list('SOFTFLOAT_OTHERS')].map(n=>path.join(soft,n+'.c'));
sources.push(...list('SOFTFLOAT_SPECIALIZE_OBJS').map(n=>path.join(soft,'8086',n+'.c')));
const log=path.join(build,'build.log');fs.writeFileSync(log,'');
function run(exe,args){const r=spawnSync(path.join(llvm,exe),args,{windowsHide:true,encoding:'utf8',maxBuffer:8*1024*1024});
 fs.appendFileSync(log,(r.stdout||'')+(r.stderr||''));if(r.error||r.status!==0){console.error(r.error?.message||r.stderr);process.exit(r.status||1);}}
const common=['-O1','-ffunction-sections','-fno-fast-math','-ffp-contract=off','-DLITTLEENDIAN=1','-DSOFTFLOAT_FAST_INT64'];
const includes=['-I'+build,'-I'+path.join(soft,'8086'),'-I'+path.join(soft,'include')];
const objects=sources.map((source,i)=>{const object=path.join(build,i+'.o');if(process.argv.includes('--link-only')){
 if(!fs.existsSync(object))throw Error('Missing previously compiled object '+object);return object;}run('clang.exe',['-std=c11',...common,
 '-DTHREAD_LOCAL=_Thread_local','-DSOFTFLOAT_ROUND_ODD','-DINLINE_LEVEL=5','-DSOFTFLOAT_FAST_DIV32TO16','-DSOFTFLOAT_FAST_DIV64TO32',
 ...includes,'-c',source,'-o',object]);return object;});
const library=path.join(build,'softfloat.a'),response=path.join(build,'archive.rsp');
fs.writeFileSync(response,objects.map(x=>JSON.stringify(x)).join('\n'));
run('llvm-ar.exe',['rcs',library,'@'+response]);
run('clang++.exe',['-std=c++20',...common,'-DTHREAD_LOCAL=__thread',...includes,'-I'+path.join(sw,'src'),
 '-c',path.join(sw,'src/x86/x87.cpp'),'-o',path.join(build,'x87.o')]);
console.log(JSON.stringify({softfloatObjects:objects.length,library,x87:path.join(build,'x87.o')}));
