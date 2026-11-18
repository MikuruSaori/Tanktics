'use strict';
// Stage only local runtime assets. Commercial assets and generated headers stay untracked.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const source=path.resolve(__dirname,'..');
const runtime=path.resolve(process.argv[2]||path.join(source,'../..'));
const output=path.join(source,'android/app/build/runtime-assets/runtime');
let bytes=0,count=0;const manifest=[];
function copy(from,to){
  const stat=fs.statSync(from);
  if(stat.isDirectory()){fs.mkdirSync(to,{recursive:true});for(const child of fs.readdirSync(from))copy(path.join(from,child),path.join(to,child));return;}
  fs.mkdirSync(path.dirname(to),{recursive:true});
  const hash=crypto.createHash('sha256').update(fs.readFileSync(from)).digest('hex');
  let same=false;if(fs.existsSync(to)&&fs.statSync(to).size===stat.size)same=crypto.createHash('sha256').update(fs.readFileSync(to)).digest('hex')===hash;
  if(!same)fs.copyFileSync(from,to);
  manifest.push({path:path.relative(output,to).split(path.sep).join('/'),bytes:stat.size,sha256:hash});bytes+=stat.size;count++;
}
for(const [from,to]of [
 ['native-prototype/assets','native-prototype/assets'],
 ['native-prototype/bin/world-assets','native-prototype/bin/world-assets'],
 ['game/data/audio/music','game/data/audio/music']
])copy(path.join(runtime,from),path.join(output,to));
require(path.join(source,"native-prototype/prepare-campaign-credits.cjs")).prepare({sourceRoot:runtime,outputRoot:path.join(source,"native-prototype")});
copy(path.join(source,"native-prototype/assets"),path.join(output,"native-prototype/assets"));
for(const name of fs.readdirSync(path.join(runtime,'native-prototype')).filter(n=>/^generated-.*\.h$/.test(n)&&n!=="generated-campaign-credits.h"))
 fs.copyFileSync(path.join(runtime,'native-prototype',name),path.join(source,'native-prototype',name));
const unique=[...new Map(manifest.map(f=>[f.path,f])).values()].sort((a,b)=>a.path.localeCompare(b.path));bytes=unique.reduce((n,f)=>n+f.bytes,0);count=unique.length;
const version=crypto.createHash('sha256').update(JSON.stringify(unique)).digest('hex');
fs.writeFileSync(path.join(output,'version.txt'),version+'\n');
fs.writeFileSync(path.join(source,'android/app/build/asset-manifest.json'),JSON.stringify({schema:1,version,count,bytes,files:unique},null,2));
console.log(JSON.stringify(require("./prepare-android-media.cjs").prepare(runtime,source)));
