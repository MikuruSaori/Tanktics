 'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const crypto=require('node:crypto');
function createCrashImporter({directory,dataDir,change,executable}){
 let scanning=false;
 async function scan(){
  if(scanning)return;scanning=true;
  try{
   const files=await fs.readdir(directory).catch(e=>{if(e.code==='ENOENT')return [];throw e;});
   for(const name of files.filter(n=>/^(?:android-)?\d{10,}-\d+\.json$/.test(n)).sort().slice(0,100)){
    const file=path.join(directory,name);const stat=await fs.lstat(file);if(!stat.isFile()||stat.isSymbolicLink()||stat.size>2*1024*1024)continue;
    let report;const raw=await fs.readFile(file);try{report=JSON.parse(raw);}catch{continue;}
    if(report.schema!==1||report.id!==name.replace(/^android-/, '').slice(0,-5)||(!Number.isSafeInteger(report.timestampMs)||Math.abs(report.timestampMs)>8640000000000000)||!['level','error','build','diagnostics'].every(k=>typeof report[k]==='string')||report.error.length>8000||!report.error.trim()||report.level.length>120||report.build.length>200)continue;
    const platform=report.platform==='android'?'android':'windows',importKey=platform==='android'?'android:'+report.id:report.id;
    const recovered=report.recoveredCosmetic===true,signature=(recovered?'cosmetic\n':'')+report.level+'\n'+report.error;
    const fingerprint=crypto.createHash('sha256').update(JSON.stringify(recovered?['cosmetic',report.level,report.error]:[report.level,report.error])).digest('hex');
    const platformFingerprint=platform==='android'?crypto.createHash('sha256').update('android\n'+fingerprint).digest('hex'):fingerprint;
    const id=crypto.randomUUID()+'.json',attachment={id,name:(recovered?'Cosmetic omission report ':'Crash report ')+report.id+'.json',size:raw.length,type:'application/json',url:'/attachments/'+id};
    // Persist the complete report before publishing a ticket that references it.
    await fs.writeFile(path.join(dataDir,'attachments',id),raw,{flag:'wx'});
    await fs.writeFile(path.join(dataDir,'attachments',id+'.json'),JSON.stringify(attachment));
    let buildIdentity='Compiled '+report.build;
    try{if(platform==='android')throw Error('Phone build is independent of installed PC executable');const bytes=await fs.readFile(executable);if(bytes.length===report.executableBytes)buildIdentity+='; executable SHA256 '+crypto.createHash('sha256').update(bytes).digest('hex')+' (installed executable at import)';}catch{}
    if(platform==='android'){buildIdentity+='; Android';if(/^[a-f0-9]{64}$/i.test(report.appBuild?.sha256||''))buildIdentity+='; APK SHA256 '+report.appBuild.sha256;if(typeof report.appBuild?.sourceRevision==='string')buildIdentity+='; source '+report.appBuild.sourceRevision.slice(0,64);}
    const ticket=await change(state=>{
     state.crashImports||={};if(state.crashImports[importKey])return {duplicate:true,ticketId:state.crashImports[importKey]};
     const now=new Date().toISOString();let item=state.items.find(i=>(i.platform||'windows')===platform&&(i.recoveredCosmetic===true)===recovered&&(i.crashFingerprint===platformFingerprint||i.crashSignature===report.level+'\n'+report.error||i.level===report.level&&i.details?.includes('\nError: '+report.error+'\nBuild: '))&&i.status!=='resolved');
     if(item){const previous=item.status;item.crashSignature=signature;if(item.status==='monitoring'){item.status='open';item.assignee='development';}item.attachments=[...(item.attachments||[]),attachment].slice(-15);item.updatedAt=now;item.revision++;item.history||=[];item.history.push({at:now,action:recovered?'cosmetic_omission_repeated':'crash_repeated',previousStatus:previous,status:item.status,note:(recovered?'Cosmetic omission recurred; game continued at ':'Automatically captured recurrence at ')+new Date(report.timestampMs).toISOString()+'. Full report attached.'});}
     else{let internal;do{internal=String(state.nextId++);}while(state.items.some(i=>i.id===internal));item={id:internal,ticketId:'TKT-'+String(state.nextTicketNumber++).padStart(3,'0'),kind:'bug',platform,assignee:'development',title:((recovered?'Cosmetic omission (game continued): ':(platform==='android'?'Android crash: ':'Automatic crash: '))+report.error).slice(0,200),details:(recovered?'Automatically captured cosmetic omission. Game continued; gameplay state was preserved.':'Automatically captured gameplay failure.')+'\nLevel: '+report.level+'\nTime: '+new Date(report.timestampMs).toISOString()+'\nError: '+report.error+'\nBuild: '+buildIdentity+'\n\nThe attached report contains the live actor, tank, projectile and movement state. No manual reproduction description was supplied.',level:report.level,notes:recovered?'Optional presentation was skipped safely; game continued. Correct the omission.':'Local automatic report; investigate before requesting user reproduction.',priority:recovered?'normal':'high',status:'open',attachments:[attachment],createdAt:now,updatedAt:now,revision:1,recoveredCosmetic:recovered,crashFingerprint:platformFingerprint,crashSignature:signature,history:[{at:now,status:'open',action:recovered?'cosmetic_omission_detected':'crash_detected'}]};state.items.push(item);}
     state.crashImports[importKey]=item.ticketId;return {ticketId:item.ticketId};
    });
    if(ticket.duplicate){await fs.unlink(path.join(dataDir,'attachments',id));await fs.unlink(path.join(dataDir,'attachments',id+'.json'));}
    // Keep original evidence locally, but remove it from the incoming scan.
    await fs.rename(file,file+'.imported');
   }
  }finally{scanning=false;}
 }
 return {scan};
}
module.exports={createCrashImporter};
