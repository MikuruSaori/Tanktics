'use strict';
const {test} = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const os = require('node:os');
const path = require('node:path');
const {createTracker,accessPolicy} = require('./server.cjs');

test('reports persist, resolving archives without deleting, stale edits refuse, and screenshots stay local', async () => {
  const dir = await fs.mkdtemp(path.join(os.tmpdir(), 'tanktics-tracker-'));
  let app;
  const start = async () => {app = await createTracker({dataDir: dir, port: 0});};
  const call = async (route, method='GET', data, headers={}) => {
    const result = await fetch(app.origin + route, {method, headers:{...(data?{'Content-Type':'application/json'}:{}),...headers}, body:data?JSON.stringify(data):undefined});
    return {status:result.status, body:await result.json()};
  };
  try {
    await start();
    let result = await call('/api/items','POST',{title:'Test report',details:'Expected and actual',level:'Training 3',notes:'Keep this note',priority:'high',status:'open',attachments:[]});
    assert.equal(result.status,201);const id=result.body.id;const ticketId=result.body.ticketId;assert.equal(ticketId,'TKT-001');
    result=await call('/api/items/'+id,'PATCH',{revision:1,status:'resolved'});assert.equal(result.status,200);
    let state=(await call('/api/state')).body;assert.equal(state.items.filter(i=>i.status!=='resolved').length,0);assert.equal(state.items.length,1);assert.equal(state.items[0].notes,'Keep this note');
    result=await call('/api/items/'+id,'PATCH',{revision:1,status:'open'});assert.equal(result.status,409);
    await new Promise(resolve=>app.server.close(resolve));await start();
    state=(await call('/api/state')).body;assert.equal(state.items[0].status,'resolved');assert.equal(state.items[0].ticketId,ticketId);
    result=await call('/api/items/'+id,'PATCH',{revision:2,status:'open'});assert.equal(result.status,200);assert.equal(result.body.history.length,3);
    const forbidden=await call('/api/items/'+id,'PATCH',{revision:3,status:'resolved'},{Origin:'https://unrelated.example'});assert.equal(forbidden.status,403);
    const png='iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+aK+8AAAAASUVORK5CYII=';
    result=await call('/api/attachments','POST',{name:'tiny.png',data:png});assert.equal(result.status,201);const shot=result.body;
    result=await call('/api/items/'+id,'PATCH',{revision:3,title:'Edited',details:'Preserved',level:'Stone Age 1',notes:'A note',priority:'normal',status:'ready',attachments:[shot.id]});assert.equal(result.status,200);assert.equal(result.body.attachments[0].id,shot.id);
    result=await call('/api/items/'+id,'PATCH',{revision:4,status:'open',reason:'Still fails when returning from Training.'});assert.equal(result.status,200);assert.equal(result.body.history.at(-1).action,'returned');assert.equal(result.body.history.at(-1).note,'Still fails when returning from Training.');assert.equal(result.body.details,'Preserved');assert.equal(result.body.notes,'A note');assert.equal(result.body.attachments[0].id,shot.id);
    const saved=JSON.parse(await fs.readFile(path.join(dir,'issues.json'),'utf8'));assert.equal(saved.items[0].history.at(-1).note,'Still fails when returning from Training.');
    result=await call('/api/items/'+id,'PATCH',{revision:5,status:'deferred'});assert.equal(result.status,400);
    result=await call('/api/items/'+id,'PATCH',{revision:5,status:'deferred',deferralReason:'Native effect owner is missing.',revisit:'When shared transient rendering is connected.'});assert.equal(result.status,200);assert.equal(result.body.history.at(-1).action,'deferred');assert.equal(result.body.history.at(-1).revisit,'When shared transient rendering is connected.');assert.equal(result.body.details,'Preserved');assert.equal(result.body.attachments[0].id,shot.id);
    await new Promise(resolve=>app.server.close(resolve));await start();
    state=(await call('/api/state')).body;assert.equal(state.items.find(i=>i.id===id).deferral.reason,'Native effect owner is missing.');assert.equal(state.items.find(i=>i.id===id).status,'deferred');
    result=await call('/api/items/'+id,'PATCH',{revision:6,status:'open'});assert.equal(result.status,200);assert.equal(result.body.ticketId,ticketId);assert.equal(result.body.history.at(-1).action,'resumed');assert.equal(result.body.history.at(-2).note,'Native effect owner is missing.');
    const image=await fetch(app.origin+shot.url);assert.equal(image.headers.get('content-type'),'image/png');assert.equal(Buffer.from(await image.arrayBuffer()).toString('base64'),png);
    result=await call('/api/attachments','POST',{name:'bad.svg',data:Buffer.from('<svg/>').toString('base64')});assert.equal(result.status,400);
    result=await call('/api/items','POST',{title:'',details:'',level:'',notes:'',status:'open',priority:'normal'});assert.equal(result.status,400);
    const before=(await call('/api/state')).body.items.length;
    await Promise.all(Array.from({length:5},(_,i)=>call('/api/items','POST',{title:'Concurrent '+i,details:'',level:'',notes:'',status:'open',priority:'normal'})));
    state=(await call('/api/state')).body;assert.equal(state.items.length,before+5);assert.equal(new Set(state.items.map(i=>i.id)).size,state.items.length);assert.equal(new Set(state.items.map(i=>i.ticketId)).size,state.items.length);assert.deepEqual(state.items.map(i=>i.ticketId),['TKT-001','TKT-002','TKT-003','TKT-004','TKT-005','TKT-006']);
    assert.ok(JSON.parse(await fs.readFile(path.join(dir,'issues.json.previous'),'utf8')).items.length>=before);
  } finally {if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});

test('legacy reports get unique permanent sequential numbers without changing status or history',async()=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-tracker-'));let app;
 try{
  const original={schema:1,version:1,nextId:8,items:[{id:'2a',status:'deferred',revision:4,history:[{action:'imported'}],notes:'Keep'},{id:'review-7',status:'open',revision:2,history:[]}]};
  await fs.writeFile(path.join(dir,'issues.json'),JSON.stringify(original));app=await createTracker({dataDir:dir,port:0});
  let saved=JSON.parse(await fs.readFile(path.join(dir,'issues.json'),'utf8'));assert.deepEqual(saved.items.map(i=>i.ticketId),['TKT-001','TKT-002']);assert.equal(saved.nextTicketNumber,3);
  for(let i=0;i<original.items.length;i++){const {ticketId,...rest}=saved.items[i];assert.deepEqual(rest,original.items[i]);}
  await new Promise(resolve=>app.server.close(resolve));await fs.writeFile(path.join(dir,'issues.json'),JSON.stringify({...saved,items:[...saved.items].reverse()}));app=await createTracker({dataDir:dir,port:0});
  saved=(await(await fetch(app.origin+'/api/state')).json());assert.equal(saved.items.find(i=>i.id==='2a').ticketId,'TKT-001');assert.equal(saved.items.find(i=>i.id==='review-7').ticketId,'TKT-002');
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});

test('delete requires current revision and exact ticket; persists and never reuses numbers',async()=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-tracker-'));let app;
 try{
  app=await createTracker({dataDir:dir,port:0});
  const call=async(method,route,data,headers={})=>{const r=await fetch(app.origin+route,{method,headers:{'Content-Type':'application/json',...headers},body:JSON.stringify(data)});return {status:r.status,body:await r.json()};};
  let r=await call('POST','/api/items',{title:'Disposable',details:'',level:'',notes:'',priority:'normal',status:'open'});const item=r.body;
  r=await call('DELETE','/api/items/'+item.id,{revision:item.revision,confirmTicketId:item.ticketId},{Origin:'https://unrelated.example'});assert.equal(r.status,403);
  r=await call('DELETE','/api/items/'+item.id,{revision:0,confirmTicketId:item.ticketId});assert.equal(r.status,409);
  r=await call('DELETE','/api/items/'+item.id,{revision:item.revision,confirmTicketId:'wrong'});assert.equal(r.status,400);
  assert.equal((await(await fetch(app.origin+'/api/state')).json()).items.length,1);
  r=await call('DELETE','/api/items/'+item.id,{revision:item.revision,confirmTicketId:item.ticketId});assert.equal(r.status,200);assert.equal(r.body.ticketId,item.ticketId);
  assert.equal(JSON.parse(await fs.readFile(path.join(dir,'issues.json.previous'),'utf8')).items[0].id,item.id);
  await new Promise(resolve=>app.server.close(resolve));app=await createTracker({dataDir:dir,port:0});assert.equal((await(await fetch(app.origin+'/api/state')).json()).items.length,0);
  r=await call('POST','/api/items',{title:'Next',details:'',level:'',notes:'',priority:'normal',status:'open'});assert.equal(r.body.ticketId,'TKT-002');assert.notEqual(r.body.id,item.id);
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});

test('user report edits preserve AI workflow, priority, notes and deferral',async()=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-tracker-'));let app;
 try{app=await createTracker({dataDir:dir,port:0});
  const call=async(method,route,data)=>{const r=await fetch(app.origin+route,{method,headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});return {status:r.status,body:await r.json()};};
  for(const status of ['open','in_progress','compare','ready','deferred','resolved']){
   let r=await call('POST','/api/items',{title:'Original',details:'Original report',level:'Training',notes:'Keep AI notes',priority:'high',status,...(status==='deferred'?{deferralReason:'Real blocker',revisit:'Dependency ready'}:{})});assert.equal(r.status,201);const before=r.body;
   r=await call('PATCH','/api/items/'+before.id,{revision:before.revision,editDetails:true,title:'User correction',details:'Extra observation',level:'Stone Age 1',attachments:[],status:'open',notes:'Do not replace',priority:'low'});assert.equal(r.status,200);assert.equal(r.body.status,status);assert.equal(r.body.priority,'high');assert.equal(r.body.notes,'Keep AI notes');assert.deepEqual(r.body.deferral,before.deferral);assert.equal(r.body.title,'User correction');assert.equal(r.body.details,'Extra observation');assert.equal(r.body.ticketId,before.ticketId);assert.equal(r.body.history.at(-1).action,'updated');
   r=await call('PATCH','/api/items/'+before.id,{revision:before.revision,editDetails:true,title:'Stale',details:'',level:'',attachments:[]});assert.equal(r.status,409);
  }
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});

test('MP4 attachments persist and support video MIME, HEAD, seeking and invalid-range protection',async()=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-tracker-'));let app;
 try{app=await createTracker({dataDir:dir,port:0});const call=async(route,data)=>{const r=await fetch(app.origin+route,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});return {status:r.status,body:await r.json()};};
  const bytes=Buffer.from('000000186674797069736f6d0000000069736f6d6d703432000000086d646174','hex');
  let r=await call('/api/attachments',{name:'clip.mp4',data:bytes.toString('base64')});assert.equal(r.status,201);const clip=r.body;assert.equal(clip.type,'video/mp4');assert.ok(clip.id.endsWith('.mp4'));
  r=await call('/api/items',{title:'Video report',details:'',level:'',notes:'',status:'open',priority:'normal',attachments:[clip.id]});assert.equal(r.status,201);assert.equal(r.body.attachments[0].id,clip.id);
  let media=await fetch(app.origin+clip.url);assert.equal(media.headers.get('content-type'),'video/mp4');assert.equal(media.headers.get('accept-ranges'),'bytes');assert.deepEqual(Buffer.from(await media.arrayBuffer()),bytes);
  media=await fetch(app.origin+clip.url,{method:'HEAD'});assert.equal(media.headers.get('content-length'),String(bytes.length));assert.equal((await media.arrayBuffer()).byteLength,0);
  for(const [range,start,end] of [['bytes=4-7',4,7],['bytes=8-',8,bytes.length-1],['bytes=-4',bytes.length-4,bytes.length-1]]){media=await fetch(app.origin+clip.url,{headers:{Range:range}});assert.equal(media.status,206);assert.equal(media.headers.get('content-range'),'bytes '+start+'-'+end+'/'+bytes.length);assert.deepEqual(Buffer.from(await media.arrayBuffer()),bytes.subarray(start,end+1));}
  for(const range of ['bytes=999-','bytes=9-2','bytes=-0','bytes=0-2,4-6','nonsense']){media=await fetch(app.origin+clip.url,{headers:{Range:range}});assert.equal(media.status,416);assert.equal(media.headers.get('content-range'),'bytes */'+bytes.length);await media.arrayBuffer();}
  const fake=Buffer.from(bytes);fake.write('avif',8,'ascii');fake.write('avif',16,'ascii');fake.write('avif',20,'ascii');r=await call('/api/attachments',{name:'not-mp4.mp4',data:fake.toString('base64')});assert.equal(r.status,400);
  await new Promise(resolve=>app.server.close(resolve));app=await createTracker({dataDir:dir,port:0});const state=await(await fetch(app.origin+'/api/state')).json();assert.equal(state.items[0].attachments[0].type,'video/mp4');
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});

test('LAN policy admits only local interface hosts, same-subnet peers and matching origins',()=>{
 const interfaces={'Wi-Fi':[{family:'IPv4',internal:false,address:'192.168.1.113',netmask:'255.255.255.0'}],Public:[{family:'IPv4',internal:false,address:'203.0.113.4',netmask:'255.255.255.0'}]};
 const local=accessPolicy(43179,false,interfaces),lan=accessPolicy(43179,true,interfaces);
 assert.equal(local.allows('127.0.0.1:43179',undefined,'127.0.0.1'),true);assert.equal(local.allows('192.168.1.113:43179',undefined,'192.168.1.5'),false);
 assert.deepEqual(lan.lanUrls,['http://192.168.1.113:43179']);assert.equal(lan.allows('192.168.1.113:43179','http://192.168.1.113:43179','192.168.1.5'),true);
 for(const [host,origin,peer] of [['evil.example:43179',undefined,'192.168.1.5'],['192.168.1.113:43179','https://evil.example','192.168.1.5'],['192.168.1.113:43179',undefined,'192.168.2.5'],['192.168.1.113:43179',undefined,'203.0.113.5'],['203.0.113.4:43179',undefined,'127.0.0.1'],['192.168.1.113:43179','null','192.168.1.5']])assert.equal(lan.allows(host,origin,peer),false);
});

test('validation handoff requires instructions and records verify, send-back and retest history',async()=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-tracker-'));let app;
 try{app=await createTracker({dataDir:dir,port:0});const call=async(route,method,data)=>{const r=await fetch(app.origin+route,{method,headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});return {status:r.status,body:await r.json()};};
  let r=await call('/api/items','POST',{title:'Coding fix',details:'Problem',level:'Training 1',notes:'Keep evidence',status:'ready',priority:'high'});const id=r.body.id;assert.equal(r.body.validation,undefined);
  r=await call('/api/items/'+id+'/validation','POST',{revision:1,steps:'',expected:'Stop',build:'Normal'});assert.equal(r.status,400);
  const request={revision:1,steps:'Move a tank; remove its radar.',expected:'Motor stops shaking.',build:'Normal playable shortcut'};
  r=await call('/api/items/'+id+'/validation','POST',request);assert.equal(r.status,200);assert.equal(r.body.validation.outcome,'pending');assert.equal(r.body.status,'ready');assert.equal(r.body.kind,'bug');assert.equal(r.body.notes,'Keep evidence');assert.equal(r.body.history.at(-1).action,'validation_requested');const number=r.body.ticketId;
  r=await call('/api/items/'+id+'/validation','POST',request);assert.equal(r.status,409);
  r=await call('/api/items/'+id,'PATCH',{revision:2,status:'open',reason:'Still shaking'});assert.equal(r.body.validation.outcome,'failed');assert.equal(r.body.history.at(-1).note,'Still shaking');
  r=await call('/api/items/'+id,'PATCH',{revision:3,status:'ready'});assert.equal(r.body.validation.outcome,'failed');
  r=await call('/api/items/'+id+'/validation','POST',{...request,revision:4,build:'Updated normal build'});assert.equal(r.body.validation.outcome,'pending');
  r=await call('/api/items/'+id,'PATCH',{revision:5,status:'resolved'});assert.equal(r.body.validation.outcome,'passed');
  r=await call('/api/items/'+id,'PATCH',{revision:6,status:'ready',restoreValidation:true});assert.equal(r.status,200);assert.equal(r.body.validation.outcome,'pending');
  r=await call('/api/items/'+id,'PATCH',{revision:7,editDetails:true,title:'Edited',details:'More context',level:'Training 1',attachments:[]});assert.equal(r.body.validation.steps,request.steps);assert.equal(r.body.validation.outcome,'pending');assert.equal(r.body.ticketId,number);
  await new Promise(resolve=>app.server.close(resolve));app=await createTracker({dataDir:dir,port:0});const saved=(await(await fetch(app.origin+'/api/state')).json()).items[0];assert.equal(saved.validation.outcome,'pending');assert.equal(saved.history.filter(h=>h.action==='validation_requested').length,2);assert.equal(saved.history.find(h=>h.action==='validation_requested').validation.build,'Normal playable shortcut');
  r=await call('/api/items','POST',{title:'New feature check',kind:'validation',details:'',level:'',notes:'',status:'open',priority:'normal'});assert.equal(r.status,201);assert.equal(r.body.kind,'validation');assert.equal(r.body.validation,undefined);
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});

test('original-game comparisons are assigned to the user and completion records findings, not a fix pass',async()=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-tracker-'));let app;
 try{app=await createTracker({dataDir:dir,port:0});const call=async(route,method,data)=>{const r=await fetch(app.origin+route,{method,headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});return {status:r.status,body:await r.json()};};
  let r=await call('/api/items','POST',{title:'Original comparison',details:'Question',level:'Training 4',notes:'Evidence',status:'compare',priority:'normal'});const id=r.body.id;assert.equal(r.body.assignee,'development');
  r=await call('/api/items/'+id+'/validation','POST',{revision:1,purpose:'comparison',steps:'Watch the original patrol.',expected:'Report the boulder placement.',build:'Original game'});assert.equal(r.status,200);assert.equal(r.body.assignee,'user');assert.equal(r.body.status,'ready');assert.equal(r.body.validation.purpose,'comparison');
  r=await call('/api/items/'+id,'PATCH',{revision:2,status:'resolved'});assert.equal(r.status,400);
  r=await call('/api/items/'+id,'PATCH',{revision:2,status:'resolved',reason:'The patrol enters acid after the southern drop.'});assert.equal(r.status,200);assert.equal(r.body.validation.outcome,'completed');assert.equal(r.body.validation.findings,'The patrol enters acid after the southern drop.');assert.equal(r.body.history.at(-1).note,r.body.validation.findings);assert.equal(r.body.assignee,'development');assert.equal(r.body.status,'open');assert.equal(r.body.history.at(-1).action,'findings_received');
  r=await call('/api/items/'+id+'/validation','POST',{revision:3,purpose:'comparison',steps:'Another observation',expected:'Report it',build:'Original game'});assert.equal(r.status,200);assert.equal(r.body.validation.outcome,'pending');assert.equal(r.body.assignee,'user');
  r=await call('/api/items/'+id,'PATCH',{revision:4,status:'open',submitFindings:true,reason:''});assert.equal(r.status,400);
  r=await call('/api/items/'+id,'PATCH',{revision:3,status:'open',submitFindings:true,reason:'Stale'});assert.equal(r.status,409);
  r=await call('/api/items/'+id,'PATCH',{revision:4,status:'open',submitFindings:true,reason:'New details for AI'});assert.equal(r.status,200);assert.equal(r.body.status,'open');assert.equal(r.body.validation.outcome,'completed');assert.equal(r.body.validation.findings,'New details for AI');assert.equal(r.body.assignee,'development');
  r=await call('/api/items/'+id,'PATCH',{revision:5,status:'open',submitFindings:true,reason:'Duplicate'});assert.equal(r.status,400);
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});


test('crash outbox imports offline reports, attaches full evidence, deduplicates, and respects deletion', async()=>{
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-crashes-'));const inbox=path.join(root,'crash-reports');await fs.mkdir(inbox);let app;
 const report=(id,extra={})=>({schema:1,id,timestampMs:1794175200000,level:'L:0',error:'Unknown ordinary independent-body free-mode owner',build:'test-build',diagnostics:'body=73 uid=275:1 mode=0:0\nprojectile emitter=4',...extra});
 const write=async r=>fs.writeFile(path.join(inbox,r.id+'.json'),JSON.stringify(r));
 try{
  await write(report('1794175200000-1'));await fs.writeFile(path.join(inbox,'1794175200000-2.tmp'),'{incomplete');await fs.writeFile(path.join(inbox,'1794175200000-3.json'),'invalid json');
  app=await createTracker({projectRoot:root,dataDir:path.join(root,'data'),crashDir:inbox,port:0});const state=async()=>await(await fetch(app.origin+'/api/state')).json();
  let data=await state();assert.equal(data.items.length,1);const item=data.items[0];assert.equal(item.status,'open');assert.equal(item.priority,'high');assert.match(item.details,/test-build/);assert.equal(item.attachments[0].type,'application/json');
  const attached=await fetch(app.origin+item.attachments[0].url);assert.equal(attached.headers.get('content-type'),'application/json');assert.equal((await attached.json()).diagnostics,report('').diagnostics);
  await write(report('1794175200000-4'));await app.importCrashes();data=await state();assert.equal(data.items.length,1);assert.equal(data.items[0].attachments.length,2);assert.equal(data.items[0].history.at(-1).action,'crash_repeated');
  const check=await fetch(app.origin+'/api/items/'+item.id+'/validation',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({revision:data.items[0].revision,steps:'No manual reproduction',expected:'No recurrence',build:'fixed-build'})});assert.equal(check.status,200);assert.equal((await check.json()).status,'monitoring');
  await write(report('1794175200000-6',{build:'new-build'}));await app.importCrashes();data=await state();assert.equal(data.items.length,1);assert.equal(data.items[0].status,'open');assert.equal(data.items[0].assignee,'development');assert.equal(data.items[0].attachments.length,3);
  // Replaying the same report cannot add an occurrence, including after deletion.
  await write(report('1794175200000-4'));await app.importCrashes();data=await state();assert.equal(data.items[0].attachments.length,3);
  const deleted=await fetch(app.origin+'/api/items/'+item.id,{method:'DELETE',headers:{'Content-Type':'application/json'},body:JSON.stringify({revision:data.items[0].revision,confirmTicketId:item.ticketId})});assert.equal(deleted.status,200);
  await write(report('1794175200000-1'));await app.importCrashes();assert.equal((await state()).items.length,0);
  await write(report('1794175200000-5',{error:'Different failure'}));await app.importCrashes();assert.equal((await state()).items.length,1);
  await new Promise(resolve=>app.server.close(resolve));app=null;
  app=await createTracker({projectRoot:root,dataDir:path.join(root,'data'),crashDir:inbox,port:0});assert.equal((await state()).items.length,1);
 }finally{if(app)await new Promise(resolve=>app.server.close(resolve));await fs.rm(root,{recursive:true,force:true});}
});

test('phone alerts persist deduplication, exclude crashes, batch new requests, and retry failed delivery',async()=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-phone-'));const {createPhoneAlerts}=require('./server.cjs');let items=[],sent=[],fail=false;const read=async()=>({items});const publish=async p=>{if(fail)throw Error('offline');sent.push(p);};
 const ready=(id,at,extra={})=>({id,ticketId:'TKT-'+id,title:'PRIVATE TITLE',status:'ready',validation:{outcome:'pending',requestedAt:at},...extra});
 try{let phone=await createPhoneAlerts({dataDir:dir,read,publish});items=[ready('1','old')];await phone.configure(true);await phone.scan();assert.equal(sent.length,0);items.push(ready('2','new'),ready('3','new',{crashFingerprint:'crash'}));await phone.scan();assert.equal(sent.length,1);assert.match(sent[0].message,/TKT-2/);assert.doesNotMatch(sent[0].message,/TKT-3|PRIVATE/);await phone.scan();assert.equal(sent.length,1);
 phone=await createPhoneAlerts({dataDir:dir,read,publish});await phone.scan();assert.equal(sent.length,1);items[1].validation.requestedAt='again';fail=true;await phone.scan();assert.match(phone.status().lastError,/offline/);fail=false;phone=await createPhoneAlerts({dataDir:dir,read,publish});await phone.scan();assert.equal(sent.length,2);await phone.configure(false);items.push(ready('4','new'));await phone.scan();assert.equal(sent.length,2);
 }finally{await fs.rm(dir,{recursive:true,force:true});}
});

test('check results retain exact installed build snapshots and original comparisons keep reference identity',async()=>{
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-build-record-'));let app;try{
 const executable=path.join(root,'native-prototype','bin','tanktics-world.exe');await fs.mkdir(path.dirname(executable),{recursive:true});await fs.writeFile(executable,'build-one');app=await createTracker({projectRoot:root,dataDir:path.join(root,'data'),port:0});
 const call=async(route,method,data)=>{const r=await fetch(app.origin+route,{method,headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});assert.ok(r.ok);return r.json();};
 let item=await call('/api/items','POST',{title:'Check build',details:'',level:'',notes:'',status:'open',priority:'normal'});const route='/api/items/'+item.id;
 const request=async purpose=>item=await call(route+'/validation','POST',{revision:item.revision,purpose,steps:'Check',expected:'Observe',build:'Original reference or requested port build'});
 await request('fix');item=await call(route,'PATCH',{revision:item.revision,status:'open',reason:'Still wrong'});const first=item.validation.buildRecord;assert.equal(first.status,'identified');assert.equal(first.sha256,require('node:crypto').createHash('sha256').update('build-one').digest('hex'));assert.deepEqual(item.history.at(-1).buildRecord,first);
 await fs.writeFile(executable,'build-two');await request('fix');assert.equal(item.validation.buildRecord,undefined);item=await call(route,'PATCH',{revision:item.revision,status:'resolved'});assert.notEqual(item.validation.buildRecord.sha256,first.sha256);assert.deepEqual(item.history.find(h=>h.buildRecord?.sha256===first.sha256).buildRecord,first);
 item=await call(route,'PATCH',{revision:item.revision,status:'ready',restoreValidation:true});assert.equal(item.validation.buildRecord,undefined);await fs.unlink(executable);item=await call(route,'PATCH',{revision:item.revision,status:'open'});assert.equal(item.validation.buildRecord.status,'unavailable');
 await request('comparison');item=await call(route,'PATCH',{revision:item.revision,status:'resolved',reason:'Original observation'});assert.equal(item.validation.buildRecord.scope,'original-reference');assert.equal(item.validation.buildRecord.label,'Original reference or requested port build');assert.equal(item.validation.buildRecord.sha256,undefined);
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));await fs.rm(root,{recursive:true,force:true});}
});

test('raw MP4 uploads avoid base64 limits and larger recordings compress locally without altering the source',async t=>{
 const ffmpeg=path.resolve(__dirname,'..','tools','bug-tracker-video','ffmpeg.exe');try{await fs.access(ffmpeg);}catch{t.skip('Optional local FFmpeg tool is not installed');return;}
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-video-'));let app;try{
 const source=path.join(root,'recording.mp4');const exec=require('node:util').promisify(require('node:child_process').execFile);
 await exec(ffmpeg,['-hide_banner','-loglevel','error','-nostdin','-y','-f','lavfi','-i','testsrc2=size=320x180:rate=10','-f','lavfi','-i','sine=frequency=440:sample_rate=44100','-t','1','-c:v','libx264','-pix_fmt','yuv420p','-c:a','aac',source],{windowsHide:true});
 const original=await fs.readFile(source);app=await createTracker({dataDir:path.join(root,'data'),projectRoot:path.resolve(__dirname,'..'),crashDir:path.join(root,'none'),port:0});
 const upload=async data=>{const r=await fetch(app.origin+'/api/videos?name=recording.mp4',{method:'POST',headers:{'Content-Type':'video/mp4'},body:data,duplex:'half'});return {status:r.status,body:await r.json()};};
 let r=await upload(original);assert.equal(r.status,201);assert.equal(r.body.compressed,false);assert.equal(r.body.size,original.length);
 const handle=await fs.open(source,'r+');await handle.truncate(101*1024*1024);await handle.close();
 r=await upload(require('node:fs').createReadStream(source));assert.equal(r.status,201);assert.equal(r.body.compressed,true);assert.equal(r.body.originalSize,101*1024*1024);assert.ok(r.body.size<100*1024*1024);assert.equal((await fs.stat(source)).size,101*1024*1024);const unchanged=await fs.open(source,'r');const head=Buffer.alloc(original.length);await unchanged.read(head,0,head.length,0);await unchanged.close();assert.deepEqual(head,original);
 const attached=await fetch(app.origin+r.body.url);assert.equal(attached.headers.get('content-type'),'video/mp4');const output=path.join(root,'output.mp4');await fs.writeFile(output,Buffer.from(await attached.arrayBuffer()));
 let metadata='';try{await exec(ffmpeg,['-hide_banner','-nostdin','-i',output],{windowsHide:true});}catch(error){metadata=error.stderr;}assert.match(metadata,/320x180/);assert.match(metadata,/Audio: aac/);assert.match(metadata,/Duration: 00:00:01/);assert.match(metadata,/10 fps/);
 const remaining=await fs.readdir(path.join(root,'data','attachments'));assert.equal(remaining.some(n=>n.endsWith('.upload')||n.endsWith('.compressed.mp4')),false);
 r=await upload(Buffer.from('invalid'));assert.equal(r.status,400);
 }finally{if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));await fs.rm(root,{recursive:true,force:true});}
});


test('cosmetic omissions identify continued play, deduplicate separately from crashes and reopen monitoring',async()=>{
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'tanktics-cosmetic-import-'));const inbox=path.join(root,'crash-reports');await fs.mkdir(inbox);let app;
 const write=async(id,recovered)=>fs.writeFile(path.join(inbox,id+'.json'),JSON.stringify({schema:1,id,timestampMs:1794175200000,level:'L:0',error:'Invalid displacement sprite',build:'fixture',diagnostics:'cosmetic snapshot',recoveredCosmetic:recovered}));
 try{await write('1794175200000-21',true);app=await createTracker({projectRoot:root,dataDir:path.join(root,'data'),crashDir:inbox,port:0});const state=async()=>await(await fetch(app.origin+'/api/state')).json();let data=await state();let item=data.items[0];assert.equal(item.priority,'normal');assert.equal(item.status,'open');assert.equal(item.recoveredCosmetic,true);assert.match(item.title,/Cosmetic omission.*game continued/);assert.match(item.details,/Game continued/);assert.equal(item.history.at(-1).action,'cosmetic_omission_detected');await write('1794175200000-22',true);await app.importCrashes();data=await state();assert.equal(data.items.length,1);assert.equal(data.items[0].attachments.length,2);assert.equal(data.items[0].history.at(-1).action,'cosmetic_omission_repeated');await write('1794175200000-23',false);await app.importCrashes();data=await state();assert.equal(data.items.length,2);assert.match(data.items[1].title,/Automatic crash:/);assert.equal(data.items[1].priority,'high');item=data.items[0];let response=await fetch(app.origin+'/api/items/'+item.id+'/validation',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({revision:item.revision,steps:'Already checked',expected:'No recurrence',build:'fixture'})});assert.equal((await response.json()).status,'monitoring');await write('1794175200000-24',true);await app.importCrashes();data=await state();assert.equal(data.items.find(i=>i.id===item.id).status,'open');}finally{if(app)await new Promise(resolve=>app.server.close(resolve));await fs.rm(root,{recursive:true,force:true});}
});
