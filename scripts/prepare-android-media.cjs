'use strict';
// Add the approved seven MP4s to retained Android staging without resyncing core caches.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
function wavInfo(file){
 const fd=fs.openSync(file,'r');try{const head=Buffer.alloc(12);if(fs.readSync(fd,head,0,12,0)!==12||head.toString('ascii',0,4)!=='RIFF'||head.toString('ascii',8,12)!=='WAVE')throw Error('Invalid soundtrack '+file);let at=12,format=false;for(let i=0;i<64;i++){const chunk=Buffer.alloc(8);if(fs.readSync(fd,chunk,0,8,at)!==8)break;const size=chunk.readUInt32LE(4);at+=8;if(chunk.toString('ascii',0,4)==='fmt '){const fmt=Buffer.alloc(16);if(size<16||fs.readSync(fd,fmt,0,16,at)!==16||fmt.readUInt16LE(0)!==1||fmt.readUInt16LE(2)!==2||fmt.readUInt32LE(4)!==44100||fmt.readUInt16LE(14)!==16)throw Error('Unsupported soundtrack '+file);format=true;}else if(chunk.toString('ascii',0,4)==='data'){if(!format||!size||size%4||at+size>fs.fstatSync(fd).size)throw Error('Incomplete soundtrack '+file);return {dataBytes:size,seconds:size/176400};}at+=size+(size&1);}throw Error('Missing soundtrack PCM '+file);}finally{fs.closeSync(fd);}
}
function prepare(runtimeRoot,sourceRoot=path.resolve(__dirname,'..')){
 const runtime=path.resolve(runtimeRoot||path.join(sourceRoot,'../..')),output=path.join(sourceRoot,'android/app/build/runtime-assets/runtime'),manifestPath=path.join(sourceRoot,'android/app/build/asset-manifest.json');
 const old=JSON.parse(fs.readFileSync(manifestPath,'utf8'));if(old.schema!==1||!Array.isArray(old.files))throw Error('Android base asset staging is missing');
 const prefix='game/media-enhanced/real-esrgan-1280x960/',names=['inter','dmaman','intro','dragon','heli','saucer','exit'];
 const files=old.files.filter(f=>!f.path.startsWith(prefix));
 for(const name of names){const relative=prefix+name+'.mp4',from=path.join(runtime,relative),to=path.join(output,relative);const bytes=fs.readFileSync(from),hash=crypto.createHash('sha256').update(bytes).digest('hex');if(bytes.length<1024)throw Error('Empty supplied movie '+name);fs.mkdirSync(path.dirname(to),{recursive:true});if(!fs.existsSync(to)||fs.statSync(to).size!==bytes.length||crypto.createHash('sha256').update(fs.readFileSync(to)).digest('hex')!==hash)fs.writeFileSync(to,bytes);files.push({path:relative,bytes:bytes.length,sha256:hash});}
 const soundtrack=[];for(let physical=2;physical<=12;physical++){const name='track'+String(physical).padStart(2,'0')+'.wav',relative='game/data/audio/music/'+name;if(!files.some(f=>f.path===relative))throw Error('Soundtrack absent from Android manifest: '+name);soundtrack.push({name,...wavInfo(path.join(output,relative))});}
 files.sort((a,b)=>a.path.localeCompare(b.path));if(new Set(files.map(f=>f.path)).size!==files.length)throw Error('Duplicate staged asset');
 const version=crypto.createHash('sha256').update(JSON.stringify(files)).digest('hex'),bytes=files.reduce((n,f)=>n+f.bytes,0),result={schema:1,version,count:files.length,bytes,files};
 fs.writeFileSync(path.join(output,'version.txt'),version+'\n');fs.writeFileSync(manifestPath,JSON.stringify(result,null,2));fs.writeFileSync(path.join(sourceRoot,'android/app/build/media-audit.json'),JSON.stringify({movies:names,soundtrack,version},null,2));
 return {count:files.length,bytes,version,movies:names.length,soundtrack:soundtrack.length};
}
module.exports={prepare,wavInfo};if(require.main===module)console.log(JSON.stringify(prepare(process.argv[2])));
