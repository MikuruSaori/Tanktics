'use strict';
const {test} = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const os = require('node:os');
const path = require('node:path');
const {createTracker} = require('./server.cjs');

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
    assert.equal(result.status,201);const id=result.body.id;
    result=await call('/api/items/'+id,'PATCH',{revision:1,status:'resolved'});assert.equal(result.status,200);
    let state=(await call('/api/state')).body;assert.equal(state.items.filter(i=>i.status!=='resolved').length,0);assert.equal(state.items.length,1);assert.equal(state.items[0].notes,'Keep this note');
    result=await call('/api/items/'+id,'PATCH',{revision:1,status:'open'});assert.equal(result.status,409);
    await new Promise(resolve=>app.server.close(resolve));await start();
    state=(await call('/api/state')).body;assert.equal(state.items[0].status,'resolved');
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
    result=await call('/api/items/'+id,'PATCH',{revision:6,status:'open'});assert.equal(result.status,200);assert.equal(result.body.history.at(-1).action,'resumed');assert.equal(result.body.history.at(-2).note,'Native effect owner is missing.');
    const image=await fetch(app.origin+shot.url);assert.equal(image.headers.get('content-type'),'image/png');assert.equal(Buffer.from(await image.arrayBuffer()).toString('base64'),png);
    result=await call('/api/attachments','POST',{name:'bad.svg',data:Buffer.from('<svg/>').toString('base64')});assert.equal(result.status,400);
    result=await call('/api/items','POST',{title:'',details:'',level:'',notes:'',status:'open',priority:'normal'});assert.equal(result.status,400);
    const before=(await call('/api/state')).body.items.length;
    await Promise.all(Array.from({length:5},(_,i)=>call('/api/items','POST',{title:'Concurrent '+i,details:'',level:'',notes:'',status:'open',priority:'normal'})));
    state=(await call('/api/state')).body;assert.equal(state.items.length,before+5);assert.equal(new Set(state.items.map(i=>i.id)).size,state.items.length);
    assert.ok(JSON.parse(await fs.readFile(path.join(dir,'issues.json.previous'),'utf8')).items.length>=before);
  } finally {if(app?.server.listening)await new Promise(resolve=>app.server.close(resolve));assert.equal(path.dirname(path.resolve(dir)),path.resolve(os.tmpdir()));assert.ok(path.basename(dir).startsWith('tanktics-tracker-'));await fs.rm(dir,{recursive:true,force:true});}
});
