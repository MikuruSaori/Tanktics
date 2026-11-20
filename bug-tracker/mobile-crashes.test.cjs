'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),os=require('node:os'),path=require('node:path');
const {createTracker}=require('./server.cjs');
const {createMobileCrashInbox,MAX_REPORT}=require('./mobile-crashes.cjs');
const sample=id=>({schema:1,id,timestampMs:1795200000000,level:'L:0',error:'Android transport fixture',build:'fixture native build',diagnostics:'Isolated automated transport test',appBuild:{sourceRevision:'fixture',sha256:'a'.repeat(64)}});
test('paired Android reports import once, retain source, separate PC fingerprints and reopen monitoring',async()=>{
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-mobile-'));let app;
 try{
  app=await createTracker({projectRoot:root,dataDir:path.join(root,'data'),crashDir:path.join(root,'crashes'),port:0});
  const config=await(await fetch(app.origin+'/api/mobile/config')).json();assert.match(config.token,/^[a-f0-9]{64}$/);
  const post=(report,token=config.token)=>fetch(app.origin+'/api/mobile/crashes',{method:'POST',headers:{'Content-Type':'application/json','x-tanktics-mobile-key':token},body:JSON.stringify(report)});
  assert.equal((await post(sample('1795200000000-1'),'wrong')).status,401);
  assert.equal((await post({...sample('1795200000000-1'),id:'../../escape'})).status,400);
  assert.equal((await post({...sample('1795200000000-1'),platform:'windows'})).status,400);
  const first=await post(sample('1795200000000-1'));assert.equal(first.status,201);const receipt=await first.json();assert.equal(receipt.ticketId,'TKT-001');assert.equal(receipt.received,true);
  const state=async()=>await(await fetch(app.origin+'/api/state')).json();let data=await state();assert.equal(data.items.length,1);let phone=data.items[0];assert.equal(phone.platform,'android');assert.match(phone.details,/APK SHA256 a{64}/);assert.doesNotMatch(phone.details,/installed executable at import/);
  assert.equal((await(await post(sample('1795200000000-1'))).json()).duplicate,true);assert.equal((await state()).items[0].attachments.length,1);
  await fs.writeFile(path.join(root,'crashes','1795200000000-2.json'),JSON.stringify(sample('1795200000000-2')));await app.importCrashes();data=await state();assert.equal(data.items.length,2);assert.equal(data.items.find(i=>i.platform!=='android').crashFingerprint===phone.crashFingerprint,false);
  const response=await fetch(app.origin+'/api/items/'+phone.id,{method:'PATCH',headers:{'Content-Type':'application/json'},body:JSON.stringify({revision:phone.revision,status:'monitoring'})});assert.equal(response.status,200);
  assert.equal((await post(sample('1795200000000-3'))).status,201);data=await state();phone=data.items.find(i=>i.platform==='android');assert.equal(phone.status,'open');assert.equal(phone.attachments.length,2);assert.equal(phone.history.at(-1).action,'crash_repeated');
  const large=sample('1795200000000-4');large.diagnostics='x'.repeat(MAX_REPORT);const oversized=await post(large);assert.equal(oversized.status,413);
 }finally{if(app)await new Promise(resolve=>app.server.close(resolve));await fs.rm(root,{recursive:true,force:true});}
});
test('failed import leaves durable Android outbox input and stable pairing for retry',async()=>{
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-mobile-retry-'));const {Readable}=require('node:stream');
 try{
  await fs.mkdir(path.join(root,'data'));const options={dataDir:path.join(root,'data'),directory:path.join(root,'crashes'),read:async()=>({crashImports:{}}),importCrashes:async()=>{throw Error('Importer unavailable');}};
  const inbox=await createMobileCrashInbox(options),config=inbox.configuration('http://192.168.1.2:43179');
  const req=Readable.from([Buffer.from(JSON.stringify(sample('1795200000000-9')))]);req.headers={'x-tanktics-mobile-key':config.token};await assert.rejects(inbox.receive(req),/Importer unavailable/);
  assert.equal(JSON.parse(await fs.readFile(path.join(root,'crashes','android-1795200000000-9.json'),'utf8')).platform,'android');
  const reopened=await createMobileCrashInbox(options);assert.equal(reopened.configuration('http://192.168.1.2:43179').token,config.token);assert.equal(reopened.authorized('é'.repeat(64)),false);
 }finally{await fs.rm(root,{recursive:true,force:true});}
});
