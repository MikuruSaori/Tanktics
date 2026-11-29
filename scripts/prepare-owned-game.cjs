'use strict';
// Import only the owner's original runtime inputs; never run the original EXE.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),cp=require('node:child_process');
const root=path.resolve(__dirname,'..'),proto=path.join(root,'native-prototype');
const expected={
 'tanktics.exe':'efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10',
 'data/tankdata.bin':'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f'
};
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
function copy(from,to){
 if(fs.existsSync(to)){if(hash(from)!==hash(to))throw Error('Existing input differs; preserve it and use a fresh checkout: '+path.relative(root,to));return;}
 fs.mkdirSync(path.dirname(to),{recursive:true});fs.copyFileSync(from,to,fs.constants.COPYFILE_EXCL);
}
function importGame(original,media){
 original=path.resolve(original);media=path.resolve(media);
 for(const [file,sha]of Object.entries(expected))if(!fs.existsSync(path.join(original,file))||hash(path.join(original,file))!==sha)throw Error('Unsupported or missing original '+file+'; see docs/BUILD.md for the supported English edition');
 const files=['tanktics.exe','data/tankdata.bin','data/hstable',...['stn','med','mod','fut'].flatMap(age=>['win','lose'].map(result=>'data/audio/'+age+result+'.wav'))];
 for(const file of files)if(!fs.existsSync(path.join(original,file)))throw Error('Original game file missing: '+file);
 const manifest=JSON.parse(fs.readFileSync(path.join(media,'media-manifest.json'),'utf8'));
 const wanted=[...['inter','dmaman','intro','dragon','heli','saucer','exit'].map(n=>'game/media-enhanced/real-esrgan-1280x960/'+n+'.mp4'),...Array.from({length:11},(_,i)=>'game/data/audio/music/track'+String(i+2).padStart(2,'0')+'.wav')];
 if(manifest.schema!==1||manifest.files.length!==wanted.length)throw Error('Unsupported media pack');
 for(const file of wanted){const entry=manifest.files.find(f=>f.path===file),source=path.join(media,file);if(!entry||!fs.existsSync(source)||fs.statSync(source).size!==entry.bytes||hash(source)!==entry.sha256)throw Error('Media pack verification failed: '+file);}
 for(const file of files)copy(path.join(original,file),path.join(root,'game',file));
 // The native menu also inventories original loose effects, when supplied.
 for(const file of fs.readdirSync(path.join(original,'data/audio')).filter(n=>/\.wav$/i.test(n)))copy(path.join(original,'data/audio',file),path.join(root,'game/data/audio',file));
 for(const file of wanted)copy(path.join(media,file),path.join(root,file));
 console.log('Original game and all 18 media files verified and imported; saves/settings were not imported');
}
function prepare(){
 fs.mkdirSync(path.join(proto,'world-assets'),{recursive:true});fs.mkdirSync(path.join(proto,'bin/world-assets'),{recursive:true});
 const logPath=path.join(proto,'setup-assets.log'),log=fs.openSync(logPath,'a');
 function run(file,args=[]){console.log('Preparing '+file+' '+args.join(' '));const result=cp.spawnSync(process.execPath,[path.join(proto,file),...args],{cwd:proto,stdio:['ignore',log,log]});if(result.status!==0)throw Error('Asset preparation failed: '+file+'; see '+logPath);}
 function publish(){for(const file of fs.readdirSync(path.join(proto,'world-assets')).filter(n=>n.endsWith('.bin')))fs.copyFileSync(path.join(proto,'world-assets',file),path.join(proto,'bin/world-assets',file));}
 try{
  for(const name of ['assets','audio','sound-options','campaign-credits','training','world-drive','world-audio','idle','components','part-meshes','interactions','contact','health','highlights','native-shading','gameplay-sidebar'])run('prepare-'+name+'.cjs');
  for(const era of ['medieval','industrial','future'])run('prepare-crane.cjs',['--'+era]);
  for(const option of ['--native-model-banks','--native-model-clocks','--native-sprite-clocks'])run('prepare-destruction-effects.cjs',[option]);
  const combat=require('../native-prototype/prepare-source-combat.cjs');
  const medievalOptions={quiet:true};
  for(const option of ['extended','heavy','weapon41','industrial','weapon51','weapon50','weapon52','weapon59']){medievalOptions[option]=true;combat.prepareMedievalWeaponModels(medievalOptions);}
  for(const option of ['', 'weapon65','weapon67','weapon69','weapon70'])combat.prepareFutureWeaponModels({quiet:true,...(option?{[option]:true}:{})});
  publish();
  const shellEnvironment={...process.env};delete shellEnvironment.PSModulePath;
  const levels=cp.spawnSync('powershell.exe',['-NoProfile','-ExecutionPolicy','Bypass','-File',path.join(proto,'build-level-review.ps1'),'-PrepareOnly'],{cwd:proto,env:shellEnvironment,stdio:['ignore',log,log]});if(levels.status!==0)throw Error('Level preparation failed; see '+logPath);
  // The historical review builder covers training/Stone Age/time trials.
  // Complete the same original-data foundation for the later campaigns.
  for(let id=6;id<24;id++){const name=require('../native-prototype/original-level.cjs').definition('L:'+id).name;if(!fs.existsSync(path.join(proto,'bin/world-assets',name+'-level.bin')))run('prepare-level.cjs',['L:'+id,'--foundation']);}
  publish();run('prepare-world.cjs',['--sky-coverage-all',path.join(proto,'bin/world-assets')]);
 }finally{fs.closeSync(log);}
 console.log('Original-data preparation completed');
}
if(require.main===module){try{const [mode,a,b]=process.argv.slice(2);if(mode==='import'&&a&&b)importGame(a,b);else if(mode==='prepare')prepare();else throw Error('Usage: node scripts/prepare-owned-game.cjs import GAME_FOLDER MEDIA_FOLDER | prepare');}catch(e){console.error(e.message);process.exitCode=1;}}
module.exports={importGame,prepare};
