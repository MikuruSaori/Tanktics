'use strict';
// Local-only tracker. User data stays outside the source allowlist.
const http = require('node:http');
const fs = require('node:fs/promises');
const path = require('node:path');
const crypto = require('node:crypto');
const {execFile} = require('node:child_process');
const STATUSES = new Set(['open', 'in_progress', 'compare', 'ready', 'deferred', 'resolved']);
const PRIORITIES = new Set(['normal', 'high', 'low']);
const MARKER = 'tanktics-local-bug-tracker-v1';

function failure(status, message) { return Object.assign(new Error(message), {status}); }
function string(value, max, required = false) {
  if (typeof value !== 'string' || value.length > max || (required && !value.trim())) throw failure(400, 'Please check the text fields.');
  return value.trim();
}
function validateState(state) {
  if (state.schema !== 1 || !Number.isInteger(state.version) || !Array.isArray(state.items)) throw new Error('Invalid tracker data; original file left untouched.');
  const ids = new Set();
  for (const item of state.items) {
    if (!item || !/^[A-Za-z0-9-]+$/.test(item.id) || ids.has(item.id) || !STATUSES.has(item.status) || !Number.isInteger(item.revision)) throw new Error('Invalid tracker item; original file left untouched.');
    ids.add(item.id);
  }
  return state;
}
async function atomicWrite(file, value) {
  const temp = file + '.' + crypto.randomUUID() + '.tmp';
  try { await fs.writeFile(temp, JSON.stringify(value, null, 2) + '\n', {flag: 'wx'}); await fs.rename(temp, file); }
  finally { await fs.unlink(temp).catch(() => {}); }
}
async function createTracker({projectRoot = path.resolve(__dirname, '..'), port = 43179, dataDir = path.join(projectRoot, 'bug-tracker-data')} = {}) {
  await fs.mkdir(path.join(dataDir, 'attachments'), {recursive: true});
  const file = path.join(dataDir, 'issues.json');
  try { await fs.writeFile(file, JSON.stringify({schema: 1, version: 1, nextId: 1, items: []}, null, 2) + '\n', {flag: 'wx'}); }
  catch (error) { if (error.code !== 'EEXIST') throw error; }
  const read = async () => validateState(JSON.parse(await fs.readFile(file, 'utf8')));
  await read();
  let queue = Promise.resolve();
  const change = operation => {
    const run = queue.then(async () => {
      const state = await read();
      const result = await operation(state);
      state.version++;
      // Retain the immediately preceding complete state, including user notes.
      await fs.copyFile(file, file + '.previous');
      await atomicWrite(file, state);
      return result;
    });
    queue = run.catch(() => {});
    return run;
  };
  // Assign public numbers once; preserve old internal IDs and never reuse a number.
  const initial=await read();
  const numbered=initial.items.filter(item=>/^TKT-\d{3,}$/.test(item.ticketId||''));
  const maxNumber=Math.max(0,...numbered.map(item=>Number(item.ticketId.slice(4))));
  if(new Set(numbered.map(item=>item.ticketId)).size!==numbered.length)throw new Error('Duplicate ticket numbers; data left untouched.');
  if(numbered.length!==initial.items.length||!Number.isSafeInteger(initial.nextTicketNumber)||initial.nextTicketNumber<=maxNumber){
    await change(state=>{
      let next=Math.max(maxNumber+1,Number.isSafeInteger(state.nextTicketNumber)?state.nextTicketNumber:1);
      for(const item of state.items)if(!/^TKT-\d{3,}$/.test(item.ticketId||'')){item.ticketId='TKT-'+String(next++).padStart(3,'0');}
      state.nextTicketNumber=next;
    });
  }
  let origin;
  function send(res, status, value, type = 'application/json; charset=utf-8') {
    res.writeHead(status, {'Content-Type': type, 'Cache-Control': 'no-store', 'X-Content-Type-Options': 'nosniff', 'Referrer-Policy': 'no-referrer', 'Cross-Origin-Resource-Policy': 'same-origin', 'Content-Security-Policy': "default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; img-src 'self' blob:; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'self'"});
    res.end(type.startsWith('application/json') ? JSON.stringify(value) : value);
  }
  async function body(req) {
    if (!(req.headers['content-type'] || '').startsWith('application/json')) throw failure(415, 'Use JSON for tracker changes.');
    let size = 0; const chunks = [];
    for await (const chunk of req) { size += chunk.length; if (size > 17 * 1024 * 1024) throw failure(413, 'This image is too large. Maximum 12 MB.'); chunks.push(chunk); }
    try { return JSON.parse(Buffer.concat(chunks).toString('utf8')); } catch { throw failure(400, 'Could not read this change.'); }
  }
  function fields(input) {
    if (!STATUSES.has(input.status) || !PRIORITIES.has(input.priority)) throw failure(400, 'Unknown status or priority.');
    return {title: string(input.title, 200, true), details: string(input.details, 20000), level: string(input.level, 120), notes: string(input.notes, 20000), status: input.status, priority: input.priority};
  }
  function deferral(input) {
    return {reason: string(input.deferralReason, 4000, true), revisit: string(input.revisit, 2000, true)};
  }
  async function attachments(ids) {
    if (!Array.isArray(ids) || ids.length > 15) throw failure(400, 'Maximum 15 screenshots per report.');
    const out = [];
    for (const id of ids) {
      if (!/^[a-f0-9-]{36}\.(png|jpg|webp)$/.test(id)) throw failure(400, 'Invalid screenshot.');
      const info = JSON.parse(await fs.readFile(path.join(dataDir, 'attachments', id + '.json'), 'utf8').catch(() => {throw failure(400, 'Screenshot is missing.');}));
      out.push(info);
    }
    return out;
  }
  const server = http.createServer(async (req, res) => {
    try {
      if (req.headers.host !== new URL(origin).host || (req.headers.origin && req.headers.origin !== origin)) throw failure(403, 'Only this local tracker can make requests.');
      const url = new URL(req.url, origin);
      if (req.method === 'GET' && url.pathname === '/api/health') return send(res, 200, {app: MARKER});
      if (req.method === 'GET' && url.pathname === '/') return send(res, 200, await fs.readFile(path.join(__dirname, 'index.html')), 'text/html; charset=utf-8');
      if (req.method === 'GET' && url.pathname === '/api/state') return send(res, 200, await read());
      if (req.method === 'GET' && url.pathname.startsWith('/attachments/')) {
        const id = url.pathname.slice('/attachments/'.length);
        if (!/^[a-f0-9-]{36}\.(png|jpg|webp)$/.test(id)) throw failure(404, 'Screenshot not found.');
        const mime = {png: 'image/png', jpg: 'image/jpeg', webp: 'image/webp'}[id.split('.').pop()];
        return send(res, 200, await fs.readFile(path.join(dataDir, 'attachments', id)), mime);
      }
      if (req.method === 'POST' && url.pathname === '/api/attachments') {
        const input = await body(req);
        const bytes = Buffer.from(string(input.data, 17 * 1024 * 1024), 'base64');
        if (!bytes.length || bytes.length > 12 * 1024 * 1024) throw failure(413, 'Maximum screenshot size is 12 MB.');
        let ext;
        if (bytes.subarray(0, 8).equals(Buffer.from([137,80,78,71,13,10,26,10]))) ext = 'png';
        else if (bytes[0] === 255 && bytes[1] === 216 && bytes[2] === 255) ext = 'jpg';
        else if (bytes.toString('ascii', 0, 4) === 'RIFF' && bytes.toString('ascii', 8, 12) === 'WEBP') ext = 'webp';
        else throw failure(400, 'Please use a PNG, JPEG or WebP screenshot.');
        const id = crypto.randomUUID() + '.' + ext;
        const info = {id, name: string(input.name, 200) || 'Screenshot', size: bytes.length, url: '/attachments/' + id};
        await fs.writeFile(path.join(dataDir, 'attachments', id), bytes, {flag: 'wx'});
        await atomicWrite(path.join(dataDir, 'attachments', id + '.json'), info);
        return send(res, 201, info);
      }
      if (req.method === 'POST' && url.pathname === '/api/items') {
        const input = await body(req); const values = fields(input); const images = await attachments(input.attachments || []);
        const item = await change(state => {
          const now = new Date().toISOString();
          let id; do { id = String(state.nextId++); } while (state.items.some(i => i.id === id));
          const item = {id, ticketId: 'TKT-'+String(state.nextTicketNumber++).padStart(3,'0'), kind: 'bug', ...values, ...(values.status==='deferred'?{deferral:deferral(input)}:{}), attachments: images, createdAt: now, updatedAt: now, revision: 1, history: [{at: now, status: values.status, action: 'created', ...(values.status==='deferred'?{note:deferral(input).reason,revisit:deferral(input).revisit}:{})}]};
          state.items.push(item); return item;
        });
        return send(res, 201, item);
      }
      const match = url.pathname.match(/^\/api\/items\/([A-Za-z0-9-]+)$/);
      if (req.method === 'DELETE' && match) {
        const input=await body(req);
        const deleted=await change(state=>{
          const index=state.items.findIndex(item=>item.id===match[1]);
          if(index<0)throw failure(404,'Ticket not found.');
          const item=state.items[index];
          if(input.revision!==item.revision)throw failure(409,'This ticket changed elsewhere. Reopen it before deleting.');
          if(input.confirmTicketId!==item.ticketId)throw failure(400,'Confirm the exact ticket before deleting.');
          state.items.splice(index,1);
          return {deleted:true,ticketId:item.ticketId};
        });
        return send(res,200,deleted);
      }
      if (req.method === 'PATCH' && match) {
        const input = await body(req);
        const updated = await change(async state => {
          const item = state.items.find(i => i.id === match[1]);
          if (!item) throw failure(404, 'Report not found.');
          if (input.revision !== item.revision) throw failure(409, 'This report changed elsewhere. Reload it before saving, so no notes are overwritten.');
          const previous = item.status;
          if(input.editDetails===true){
            item.title=string(input.title,200,true);item.details=string(input.details,20000);item.level=string(input.level,120);item.attachments=await attachments(input.attachments||[]);
          }
          else if (input.title !== undefined) { Object.assign(item, fields(input)); item.attachments = await attachments(input.attachments || []); }
          else { if (!STATUSES.has(input.status)) throw failure(400, 'Unknown status.'); item.status = input.status; }
          if(item.status==='deferred'&&input.editDetails!==true)item.deferral=deferral(input);
          item.updatedAt = new Date().toISOString(); item.revision++;
          const returned = previous === 'ready' && item.status === 'open';
          const entry = {at: item.updatedAt, action: input.editDetails===true ? 'updated' : item.status==='deferred' ? 'deferred' : previous==='deferred' ? 'resumed' : returned ? 'returned' : 'updated', previousStatus: previous, status: item.status};
          if (input.reason !== undefined) entry.note = string(input.reason, 4000);
          if(item.status==='deferred'&&input.editDetails!==true){entry.note=item.deferral.reason;entry.revisit=item.deferral.revisit;}
          item.history ||= []; item.history.push(entry);
          return item;
        });
        return send(res, 200, updated);
      }
      throw failure(404, 'Not found.');
    } catch (error) { send(res, error.status || 500, {error: error.status ? error.message : 'Could not save or read tracker data. Your existing file has been preserved.'}); }
  });
  await new Promise((resolve, reject) => {server.once('error', reject); server.listen(port, '127.0.0.1', resolve);});
  origin = 'http://127.0.0.1:' + server.address().port;
  return {server, origin, file};
}
function openBrowser(url) {
  if (process.platform === 'win32') execFile('rundll32.exe', ['url.dll,FileProtocolHandler', url], {windowsHide: true}, () => {});
  else execFile(process.platform === 'darwin' ? 'open' : 'xdg-open', [url], () => {});
}
if (require.main === module) {
  const args = process.argv.slice(2); const rootAt = args.indexOf('--project-root'); const projectRoot = rootAt >= 0 ? path.resolve(args[rootAt + 1]) : path.resolve(__dirname, '..');
  createTracker({projectRoot}).then(app => {console.log('Tanktics Bug Tracker: ' + app.origin); if (args.includes('--open')) openBrowser(app.origin);}).catch(async error => {
    if (error.code === 'EADDRINUSE') {
      try { const response = await fetch('http://127.0.0.1:43179/api/health'); const health = await response.json(); if (health.app === MARKER) {if (args.includes('--open')) openBrowser('http://127.0.0.1:43179'); return;} } catch {}
    }
    console.error(error.message); process.exitCode = 1;
  });
}
module.exports = {createTracker};
