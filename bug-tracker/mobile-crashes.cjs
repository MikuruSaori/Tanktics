'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const crypto=require('node:crypto');
const fail=(status,message)=>Object.assign(new Error(message),{status});
const MAX_REPORT=2*1024*1024;
function validateMobileReport(report){
 if(!report||report.schema!==1||typeof report.id!=='string'||!/^\d{10,}-\d+$/.test(report.id)||!Number.isSafeInteger(report.timestampMs)||Math.abs(report.timestampMs)>8640000000000000||!['level','error','build','diagnostics'].every(k=>typeof report[k]==='string')||!report.error.trim()||report.error.length>8000||report.level.length>120||report.build.length>200)throw fail(400,'Invalid Android crash report.');
 if(report.platform&&report.platform!=='android')throw fail(400,'Only Android reports are accepted here.');
 const normalized={...report,platform:'android'};
 if(Buffer.byteLength(JSON.stringify(normalized))>MAX_REPORT)throw fail(413,'Crash report is too large.');
 return normalized;
}
async function createMobileCrashInbox({directory,dataDir,read,importCrashes}){
 const keyFile=path.join(dataDir,'mobile-crash-key.json');let config;
 try{config=JSON.parse(await fs.readFile(keyFile,'utf8'));}catch(error){if(error.code!=='ENOENT')throw error;config={schema:1,token:crypto.randomBytes(32).toString('hex')};try{await fs.writeFile(keyFile,JSON.stringify(config)+'\n',{flag:'wx'});}catch(race){if(race.code!=='EEXIST')throw race;config=JSON.parse(await fs.readFile(keyFile,'utf8'));}}
 if(config.schema!==1||!(/^[a-f0-9]{64}$/).test(config.token))throw Error('Invalid mobile pairing key; existing data preserved.');
 const authorized=token=>typeof token==='string'&&/^[a-f0-9]{64}$/.test(token)&&crypto.timingSafeEqual(Buffer.from(token),Buffer.from(config.token));
 async function receive(req){
  if(!authorized(req.headers['x-tanktics-mobile-key']))throw fail(401,'Mobile pairing is required.');
  if(Number(req.headers['content-length'])>MAX_REPORT){req.resume();throw fail(413,'Crash report is too large.');}
  let size=0;const chunks=[];for await(const chunk of req){size+=chunk.length;if(size>MAX_REPORT)throw fail(413,'Crash report is too large.');chunks.push(chunk);}
  let parsed;try{parsed=JSON.parse(Buffer.concat(chunks).toString('utf8'));}catch{throw fail(400,'Invalid JSON crash report.');}
  const report=validateMobileReport(parsed),key='android:'+report.id;
  let state=await read();if(state.crashImports?.[key])return {received:true,id:report.id,ticketId:state.crashImports[key],duplicate:true};
  await fs.mkdir(directory,{recursive:true});const name='android-'+report.id+'.json',target=path.join(directory,name),raw=JSON.stringify(report)+'\n';
  // A complete outbox record is durable before asking the normal importer to publish it.
  const temp=target+'.'+crypto.randomUUID()+'.tmp';
  try{await fs.writeFile(temp,raw,{flag:'wx'});try{await fs.link(temp,target);}catch(error){if(error.code!=='EEXIST')throw error;const existing=JSON.parse(await fs.readFile(target,'utf8'));if(JSON.stringify(existing)!==JSON.stringify(report))throw fail(409,'Report ID already contains different data.');}}finally{await fs.unlink(temp).catch(()=>{});}
  await importCrashes();state=await read();const ticketId=state.crashImports?.[key];
  if(!ticketId)throw fail(503,'Report saved; retry until the tracker confirms import.');
  return {received:true,id:report.id,ticketId};
 }
 return {receive,authorized,configuration:baseUrl=>({schema:1,baseUrl,token:config.token})};
}
module.exports={createMobileCrashInbox,validateMobileReport,MAX_REPORT};
