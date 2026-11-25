'use strict';
// Exercise the actual shipped SDL resume/error functions with a failing OS start
// and real SDL atomics/semaphores. No Android device or user session is touched.
const fs=require('node:fs'),path=require('node:path'),cp=require('node:child_process'),assert=require('node:assert/strict');
const {patchAAudioResume}=require('../../scripts/prepare-android-audio.cjs');
const project=path.resolve(__dirname,'../..'),runtime=process.env.TANKTICS_RUNTIME_HOME?path.resolve(process.env.TANKTICS_RUNTIME_HOME):path.resolve(project,'../..');
const sourceFile=path.join(runtime,'native-prototype/deps/android/SDL3-3.4.18/src/audio/aaudio/SDL_aaudio.c');
const baseline=process.argv.includes('--baseline');
const raw=fs.readFileSync(baseline&&fs.existsSync(sourceFile+'.tanktics-original')?sourceFile+'.tanktics-original':sourceFile,'utf8');
const patched=patchAAudioResume(raw).source;
assert.equal(patchAAudioResume(patched).changed,false,'Patch must be idempotent');
assert.throws(()=>patchAAudioResume('unknown backend'),'Unknown source must be rejected');
function block(source,name){
 const start=source.indexOf('static '+name),first=source.indexOf('{',start);if(start<0||first<0)throw Error('Missing original backend function');
 const tokens=/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\/\/[^\n]*|\/\*[\s\S]*?\*\/|[{}]/g;tokens.lastIndex=first;let depth=0;
 for(let m;(m=tokens.exec(source));){if(m[0]==='{')++depth;else if(m[0]==='}'&&!--depth)return source.slice(start,tokens.lastIndex);}
 throw Error('Unclosed original backend function');
}
const tested=baseline?raw:patched;
const functions=block(tested,'void AAUDIO_errorCallback(')+'\n'+block(tested,'bool ResumeOneDevice(');
const out=path.join(project,'android/app/build'),cpp=path.join(out,baseline?'audio-resume-baseline.cpp':'audio-resume-native.cpp'),exe=path.join(out,baseline?'audio-resume-baseline.exe':'audio-resume-native.exe');
fs.mkdirSync(out,{recursive:true});
fs.writeFileSync(cpp,String.raw`
#include <SDL3/SDL.h>
#include <iostream>
#include <stdexcept>
using aaudio_result_t=int;
struct AAudioStream{};
struct SDL_PrivateAudioData{AAudioStream* stream;SDL_AtomicInt error_callback_triggered{};SDL_Semaphore* semaphore;};
struct SDL_AudioDevice{SDL_PrivateAudioData* hidden;};
static constexpr int AAUDIO_OK=0;
static int result=0,calls=0;
static int requestStart(AAudioStream*){++calls;return result;}
static const char* resultText(int){return "test OS start failure";}
static struct {int(*AAudioStream_requestStart)(AAudioStream*);const char*(*AAudio_convertResultToText)(int);}ctx{requestStart,resultText};
#define LOGI(...) ((void)0)
#define SDL_FUNCTION "ResumeOneDevice"
`+functions+String.raw`
int main(){try{int checks=0;auto check=[&](bool ok){++checks;if(!ok)throw std::runtime_error("Actual SDL resume error handoff failed");};
 SDL_Init(0);AAudioStream stream;SDL_PrivateAudioData hidden{&stream,{},SDL_CreateSemaphore(0)};SDL_AudioDevice device{&hidden};check(hidden.semaphore!=nullptr);
 result=0;check(!ResumeOneDevice(&device,nullptr));check(calls==1&&SDL_GetAtomicInt(&hidden.error_callback_triggered)==0&&!SDL_WaitSemaphoreTimeout(hidden.semaphore,0));
 for(int error:{-899,-895}){result=error;check(!ResumeOneDevice(&device,nullptr));check(SDL_GetAtomicInt(&hidden.error_callback_triggered)==error);check(SDL_WaitSemaphoreTimeout(hidden.semaphore,0));check(!SDL_WaitSemaphoreTimeout(hidden.semaphore,0));SDL_SetAtomicInt(&hidden.error_callback_triggered,0);}
 result=0;AAUDIO_errorCallback(&stream,&device,-892);ResumeOneDevice(&device,nullptr);check(SDL_GetAtomicInt(&hidden.error_callback_triggered)==-892&&SDL_WaitSemaphoreTimeout(hidden.semaphore,0));
 const int before=calls;hidden.stream=nullptr;ResumeOneDevice(&device,nullptr);check(calls==before);device.hidden=nullptr;ResumeOneDevice(&device,nullptr);check(calls==before);
 SDL_DestroySemaphore(hidden.semaphore);SDL_Quit();std::cout<<checks<<" actual SDL AAudio resume handoff checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
`);
const compiler=path.join(runtime,'native-prototype/deps/llvm/llvm-mingw-20261006-ucrt-x86_64/bin/clang++.exe');
const sdl=path.join(runtime,'native-prototype/deps/sdl/SDL3-3.4.18/x86_64-w64-mingw32');
cp.execFileSync(compiler,['-std=c++17','-O2','-w',cpp,'-I',path.join(sdl,'include'),'-L',path.join(sdl,'lib'),'-lSDL3','-o',exe],{stdio:'inherit',windowsHide:true});
const r=cp.spawnSync(exe,[],{cwd:out,encoding:'utf8',windowsHide:true});process.stdout.write(r.stdout||'');process.stderr.write(r.stderr||'');if(r.error)throw r.error;if(r.status!==0)process.exit(r.status||1);
console.log('AAudio patch idempotence and unknown-source guards passed');
