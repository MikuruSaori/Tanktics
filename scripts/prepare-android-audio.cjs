'use strict';
const fs=require('node:fs');
const path=require('node:path');
const crypto=require('node:crypto');
function patchAAudioResume(input){
 const source=input.replace(/\r\n/g,'\n');
 const start=source.indexOf('static bool ResumeOneDevice(');
 const end=source.indexOf('\nvoid AAUDIO_ResumeDevices(',start);
 if(start<0||end<start)throw Error('Unsupported SDL AAudio resume implementation; original file preserved');
 const before=source.slice(start,end);
 const marker='// Tanktics: synchronous resume errors must wake the existing audio-thread recovery.';
 const hook='                AAUDIO_errorCallback(hidden->stream, device, res);';
 if(before.includes(marker)){
  if(!before.includes(marker+'\n'+hook))throw Error('Incomplete Tanktics AAudio recovery patch');
  return {source,changed:false};
 }
 const line='                SDL_SetError("%s : %s", SDL_FUNCTION, ctx.AAudio_convertResultToText(res));';
 if(before.split(line).length!==2||!before.includes('if (res != AAUDIO_OK)'))throw Error('Unexpected SDL AAudio error branch; original file preserved');
 const after=before.replace(line,line+'\n                '+marker+'\n'+hook);
 return {source:source.slice(0,start)+after+source.slice(end),changed:true};
}
function prepare(root){
 const file=path.join(root,'src/audio/aaudio/SDL_aaudio.c');
 const original=fs.readFileSync(file,'utf8'),result=patchAAudioResume(original);
 if(result.changed){
  const backup=file+'.tanktics-original';
  if(!fs.existsSync(backup))fs.writeFileSync(backup,original,{flag:'wx'});
  fs.writeFileSync(file,result.source);
 }
 console.log(JSON.stringify({androidAudioResumePatch:result.changed?'applied':'already applied',sha256:crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex')}));
}
if(require.main===module){if(!process.argv[2])throw Error('Supply the extracted SDL source directory');prepare(path.resolve(process.argv[2]));}
module.exports={patchAAudioResume};
