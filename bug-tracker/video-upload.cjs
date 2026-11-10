'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const crypto=require('node:crypto');
const {execFile}=require('node:child_process');
const {createWriteStream}=require('node:fs');
const {Transform}=require('node:stream');
const {pipeline}=require('node:stream/promises');
const INPUT_LIMIT=1024*1024*1024, OUTPUT_LIMIT=100*1024*1024;
function problem(status,message){return Object.assign(new Error(message),{status});}
function run(exe,args){return new Promise((resolve,reject)=>execFile(exe,args,{windowsHide:true,timeout:15*60*1000,maxBuffer:1024*1024},(error,stdout,stderr)=>error?reject(Object.assign(error,{stderr})):resolve({stdout,stderr})));}
async function compressVideo({input,output,ffmpeg}){
 let metadata='';try{await run(ffmpeg,['-hide_banner','-nostdin','-protocol_whitelist','file,pipe','-i',input]);}catch(error){if(error.code==='ENOENT')throw problem(503,'Video compression tool is missing. Your original file is unchanged.');metadata=error.stderr||'';}
 const duration=metadata.match(/Duration:\s*(\d+):(\d+):([\d.]+)/);
 if(!duration)throw problem(400,'Could not read this recording. Please choose a playable MP4.');
 const seconds=Number(duration[1])*3600+Number(duration[2])*60+Number(duration[3]);
 const bitrate=Math.min(2500000,Math.floor(90*1024*1024*8/seconds)-96000);
 if(!Number.isFinite(bitrate)||bitrate<64000)throw problem(413,'This recording is too long to compress clearly. Please use a shorter clip.');
 try{await run(ffmpeg,['-hide_banner','-loglevel','error','-nostdin','-y','-protocol_whitelist','file,pipe','-i',input,'-map','0:v:0','-map','0:a:0?','-vf',"scale=w='min(1280,iw)':h='min(720,ih)':force_original_aspect_ratio=decrease:force_divisible_by=2",'-fpsmax','30','-c:v','libx264','-threads','2','-preset','veryfast','-b:v',String(bitrate),'-maxrate',String(bitrate),'-bufsize',String(bitrate*2),'-pix_fmt','yuv420p','-c:a','aac','-b:a','96k','-movflags','+faststart',output]);}
 catch{throw problem(422,'Could not compress this recording. Your original file is unchanged; try a shorter MP4.');}
 if((await fs.stat(output)).size>OUTPUT_LIMIT)throw problem(413,'The compressed recording is still too large. Please use a shorter clip.');
}
function createVideoUploader({dataDir,projectRoot,compress=compressVideo}){
 let active=false;
 return async function upload(req,name){
  if(active)throw problem(429,'Another recording is being processed. Please try again when it finishes.');
  if(!name||name.length>200)throw problem(400,'Please check the recording filename.');
  if(Number(req.headers['content-length'])>INPUT_LIMIT)throw problem(413,'Choose a recording up to 1 GB.');
  active=true;const id=crypto.randomUUID()+'.mp4',dest=path.join(dataDir,'attachments',id);
  const input=dest+'.upload',output=dest+'.compressed.mp4';let size=0,prefix=Buffer.alloc(0),saved=false;
  try{
   const limit=new Transform({transform(chunk,encoding,callback){size+=chunk.length;if(size>INPUT_LIMIT)return callback(problem(413,'Choose a recording up to 1 GB.'));if(prefix.length<128)prefix=Buffer.concat([prefix,chunk.subarray(0,128-prefix.length)]);callback(null,chunk);}});
   await pipeline(req,limit,createWriteStream(input,{flags:'wx'}));
   if(size<16||prefix.toString('ascii',4,8)!=='ftyp'||!['isom','iso2','iso4','iso5','iso6','mp41','mp42','avc1','M4V ','MSNV'].some(brand=>{for(let at=8;at<Math.min(prefix.readUInt32BE(0),prefix.length);at+=4)if(at!==12&&prefix.toString('ascii',at,at+4)===brand)return true;return false;}))throw problem(400,'Please choose an MP4 recording.');
   const compressed=size>OUTPUT_LIMIT;
   if(compressed)await compress({input,output,ffmpeg:path.join(projectRoot,'tools','bug-tracker-video','ffmpeg.exe')});
   await fs.rename(compressed?output:input,dest);
   const info={id,name,size:(await fs.stat(dest)).size,type:'video/mp4',url:'/attachments/'+id,originalSize:size,compressed};
   await fs.writeFile(dest+'.json',JSON.stringify(info));saved=true;return info;
  }finally{active=false;await Promise.all([input,output,...(saved?[]:[dest,dest+'.json'])].map(file=>fs.unlink(file).catch(()=>{})));}
 };
}
module.exports={createVideoUploader,compressVideo,INPUT_LIMIT,OUTPUT_LIMIT};
