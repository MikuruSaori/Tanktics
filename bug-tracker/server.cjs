'use strict';
// Local-only tracker. User data stays outside the source allowlist.
const http = require('node:http');
const {createReadStream} = require('node:fs');
const fs = require('node:fs/promises');
const path = require('node:path');
const crypto = require('node:crypto');
const zlib = require('node:zlib');
const os = require('node:os');
const {createCrashImporter}=require('./crash-import.cjs');
const {createMobileCrashInbox}=require('./mobile-crashes.cjs');
const {createVideoUploader}=require('./video-upload.cjs');
const {execFile} = require('node:child_process');
const STATUSES = new Set(['open', 'in_progress', 'compare', 'ready', 'deferred', 'monitoring', 'resolved']);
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
function accessPolicy(port,lan,interfaces=os.networkInterfaces()){
  const ipv4=address=>{if(!/^\d+\.\d+\.\d+\.\d+$/.test(address))return null;const bytes=address.split('.').map(Number);return bytes.every(b=>b>=0&&b<=255)?bytes.reduce((v,b)=>(v*256+b)>>>0,0):null;};
  const privateIp=address=>{const p=address.split('.').map(Number);return p[0]===10||p[0]===192&&p[1]===168||p[0]===172&&p[1]>=16&&p[1]<=31;};
  const nets=lan?Object.values(interfaces).flat().filter(i=>i.family==='IPv4'&&!i.internal&&privateIp(i.address)&&ipv4(i.address)!==null&&ipv4(i.netmask)!==null):[];
  const hosts=new Set(['127.0.0.1:'+port,'localhost:'+port,...nets.map(i=>i.address+':'+port)]);
  return {lanUrls:nets.map(i=>'http://'+i.address+':'+port),allows(host,origin,peer){peer=peer.replace(/^::ffff:/,'');const n=ipv4(peer);const local=peer==='127.0.0.1'||peer==='::1';const allowed=local||(n!==null&&privateIp(peer)&&nets.some(i=>(n&ipv4(i.netmask))===(ipv4(i.address)&ipv4(i.netmask))));return allowed&&hosts.has(host)&&(!origin||origin==='http://'+host);}};
}

async function captureInstalledBuild(executable){
 const capturedAt=new Date().toISOString();
 try{const before=await fs.stat(executable),bytes=await fs.readFile(executable),after=await fs.stat(executable);if(before.size!==after.size||before.mtimeMs!==after.mtimeMs||bytes.length!==after.size)return {scope:'installed-at-result',status:'changed',capturedAt};return {scope:'installed-at-result',status:'identified',sha256:crypto.createHash('sha256').update(bytes).digest('hex'),bytes:bytes.length,modifiedAt:after.mtime.toISOString(),capturedAt};}catch{return {scope:'installed-at-result',status:'unavailable',capturedAt};}
}
async function createPhoneAlerts({dataDir,read,publish=async payload=>{const response=await fetch('https://ntfy.sh',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload),signal:AbortSignal.timeout(15000)});if(!response.ok)throw Error('Phone service returned '+response.status);}}){
 const file=path.join(dataDir,'phone-alerts.json');let config;
 try{config=JSON.parse(await fs.readFile(file,'utf8'));}catch(error){if(error.code!=='ENOENT')throw error;config={enabled:false,topic:'tanktics-'+crypto.randomBytes(24).toString('hex'),sent:[]};await atomicWrite(file,config);}
 if(typeof config.enabled!=='boolean'||!/^tanktics-[a-f0-9]{48}$/.test(config.topic)||!Array.isArray(config.sent))throw Error('Invalid phone preferences; preserved for recovery.');
 let running=false,lastError='',lastSentAt=null,retryAfter=0;
 const pending=state=>state.items.filter(i=>i.status==='ready'&&i.validation?.outcome==='pending'&&!i.crashFingerprint);
 const key=i=>i.id+':'+i.validation.requestedAt;
 const status=()=>({enabled:config.enabled,topic:config.topic,lastError,lastSentAt});
 async function configure(enabled){if(typeof enabled!=='boolean')throw failure(400,'Choose on or off.');if(enabled&&!config.enabled)config.sent=[...new Set([...config.sent,...pending(await read()).map(key)])];config.enabled=enabled;await atomicWrite(file,config);return status();}
 async function deliver(items,test=false){await publish({topic:config.topic,title:test?'Tanktics - phone connected':'Tanktics - ready to check',message:test?'Test alert. New check requests will ping this phone.':items.map(i=>i.ticketId).join(', ')+' ready in Waiting on you.',tags:['video_game']});lastSentAt=new Date().toISOString();lastError='';}
 async function scan(){if(running||!config.enabled||Date.now()<retryAfter)return;running=true;try{const items=pending(await read()).filter(i=>!config.sent.includes(key(i)));if(items.length){await deliver(items);config.sent.push(...items.map(key));await atomicWrite(file,config);}}catch(error){lastError=error.message;retryAfter=Date.now()+60000;}finally{running=false;}}
 async function test(){try{await deliver([],true);return status();}catch(error){lastError=error.message;throw failure(502,'Could not send phone alert. Check the internet connection and try again.');}}
 return {status,configure,scan,test};
}

async function createTracker({projectRoot = path.resolve(__dirname, '..'), port = 43179, dataDir = path.join(projectRoot, 'bug-tracker-data'), crashDir = path.join(projectRoot, 'crash-reports'), lan = false} = {}) {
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
  let trackerIcon;
  async function originalTrackerIcon(){
    if(trackerIcon)return trackerIcon;
    const exe=await fs.readFile(path.join(projectRoot,'game','tanktics.exe')),dib=exe.subarray(788512,789256);
    if(crypto.createHash('sha256').update(dib).digest('hex')!=='10ae9cfc61994849272bad9cecb3b0b1b82765050fe5bf929dab5b07469560c5')throw new Error('Original Tanktics icon resource differs.');
    const pixels=Buffer.alloc(40*40*4);
    const inside=(x,y,inset,r)=>{const lo=inset+r,hi=39-inset-r,cx=Math.max(lo,Math.min(hi,x)),cy=Math.max(lo,Math.min(hi,y));return x>=inset&&y>=inset&&x<=39-inset&&y<=39-inset&&(x-cx)**2+(y-cy)**2<=r*r;};
    for(let y=0;y<40;y++)for(let x=0;x<40;x++){let c=inside(x,y,1,6)?(inside(x,y,2,5)?[120,32,28,255]:[225,191,91,255]):[0,0,0,0];if(x>=4&&x<36&&y>=4&&y<36){const sx=x-4,sy=35-y,mask=(dib[616+sy*4+(sx>>3)]>>(7-sx%8))&1,index=(dib[104+sy*16+(sx>>1)]>>(sx%2?0:4))&15;if(!mask)c=[dib[42+index*4],dib[41+index*4],dib[40+index*4],255];}pixels.set(c,(y*40+x)*4);}
    function png(size){const raw=Buffer.alloc((size*4+1)*size);for(let y=0;y<size;y++)for(let x=0;x<size;x++)pixels.copy(raw,y*(size*4+1)+1+x*4,(Math.floor(y*40/size)*40+Math.floor(x*40/size))*4,(Math.floor(y*40/size)*40+Math.floor(x*40/size))*4+4);const crc=data=>{let c=0xffffffff;for(const byte of data){c^=byte;for(let k=0;k<8;k++)c=(c>>>1)^((c&1)?0xedb88320:0);}return(c^0xffffffff)>>>0;};const chunk=(name,data)=>{const type=Buffer.from(name),out=Buffer.alloc(data.length+12);out.writeUInt32BE(data.length);type.copy(out,4);data.copy(out,8);out.writeUInt32BE(crc(Buffer.concat([type,data])),data.length+8);return out;};const ihdr=Buffer.alloc(13);ihdr.writeUInt32BE(size);ihdr.writeUInt32BE(size,4);ihdr[8]=8;ihdr[9]=6;return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',ihdr),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]);}
    const sizes=[16,32,48,64,128],images=sizes.map(png),header=Buffer.alloc(6+16*sizes.length);header.writeUInt16LE(1,2);header.writeUInt16LE(sizes.length,4);let offset=header.length;for(let i=0;i<sizes.length;i++){const at=6+i*16;header[at]=header[at+1]=sizes[i];header.writeUInt16LE(1,at+4);header.writeUInt16LE(32,at+6);header.writeUInt32LE(images[i].length,at+8);header.writeUInt32LE(offset,at+12);offset+=images[i].length;}
    trackerIcon={png:images[4],ico:Buffer.concat([header,...images])};await fs.writeFile(path.join(dataDir,'tracker-icon.ico'),trackerIcon.ico);return trackerIcon;
  }
  let menuTitleSvg;
  async function originalMenuTitle(){
    if(menuTitleSvg)return menuTitleSvg;
    const assetRoot=path.join(projectRoot,'native-prototype','assets');
    const [glyphs,pixels,palette]=await Promise.all(['newhead-glyphs.bin','newhead-pixels.idx','palette.rgb'].map(name=>fs.readFile(path.join(assetRoot,name))));
    if(glyphs.length!==2048||pixels.length!==97604||palette.length!==768)throw new Error('Original menu font unavailable.');
    const text='BUG TRACKER';let width=0,height=0;const runs=[];
    for(const char of text){const at=char.charCodeAt(0)*8,w=glyphs.readUInt16LE(at),h=glyphs.readUInt16LE(at+2),offset=glyphs.readUInt32LE(at+4);if(!w||!h||offset+w*h>pixels.length)throw new Error('Invalid original menu glyph.');
      for(let y=0;y<h;y++)for(let x=0;x<w;){const index=pixels[offset+y*w+x];let end=x+1;while(end<w&&pixels[offset+y*w+end]===index)end++;if(index){const color='#'+palette.subarray(index*3,index*3+3).toString('hex');runs.push('<path fill="'+color+'" d="M'+(width+x)+' '+y+'h'+(end-x)+'v1h-'+(end-x)+'z"/>');}x=end;}
      width+=w;height=Math.max(height,h);
    }
    menuTitleSvg='<svg xmlns="http://www.w3.org/2000/svg" width="'+width+'" height="'+height+'" viewBox="0 0 '+width+' '+height+'" shape-rendering="crispEdges">'+runs.join('')+'</svg>';return menuTitleSvg;
  }
  let origin, access;
  function responseHeaders(type){return {'Content-Type': type, 'Cache-Control': 'no-store', 'X-Content-Type-Options': 'nosniff', 'Referrer-Policy': 'no-referrer', 'Cross-Origin-Resource-Policy': 'same-origin', 'Content-Security-Policy': "default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; img-src 'self' blob:; media-src 'self' blob:; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'self'"};}
  function send(res, status, value, type = 'application/json; charset=utf-8') {
    res.writeHead(status,responseHeaders(type));
    res.end(type.startsWith('application/json')&&!Buffer.isBuffer(value) ? JSON.stringify(value) : value);
  }
  async function body(req) {
    if (!(req.headers['content-type'] || '').startsWith('application/json')) throw failure(415, 'Use JSON for tracker changes.');
    let size = 0; const chunks = [];
    for await (const chunk of req) { size += chunk.length; if (size > 140 * 1024 * 1024) throw failure(413, 'Attachment too large. Maximum video size is 100 MB.'); chunks.push(chunk); }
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
    if (!Array.isArray(ids) || ids.length > 15) throw failure(400, 'Maximum 15 attachments per report.');
    const out = [];
    for (const id of ids) {
      if (!/^[a-f0-9-]{36}\.(png|jpg|webp|mp4|json)$/.test(id)) throw failure(400, 'Invalid attachment.');
      const info = JSON.parse(await fs.readFile(path.join(dataDir, 'attachments', id + '.json'), 'utf8').catch(() => {throw failure(400, 'Attachment is missing.');}));
      out.push(info);
    }
    return out;
  }
  let mobileImport;
  const mobile=await createMobileCrashInbox({directory:crashDir,dataDir,read,importCrashes:async()=>{if(!mobileImport)throw failure(503,'Tracker is starting. Retry shortly.');return mobileImport();}});
  const phone=await createPhoneAlerts({dataDir,read});
  const uploadVideo=createVideoUploader({dataDir,projectRoot});
  const server = http.createServer(async (req, res) => {
    try {
      if(!access.allows(req.headers.host,req.headers.origin,req.socket.remoteAddress))throw failure(403,'Only this tracker on the local computer or enabled home network can make requests.');
      const requestOrigin='http://'+req.headers.host;
      const url = new URL(req.url, requestOrigin);if(url.origin!==requestOrigin)throw failure(403,'Invalid tracker address.');
      if (req.method === 'GET' && url.pathname === '/api/health') return send(res, 200, {app: MARKER,lanUrls:access.lanUrls});
      if (req.method === 'GET' && url.pathname === '/') return send(res, 200, await fs.readFile(path.join(__dirname, 'index.html')), 'text/html; charset=utf-8');
      if(req.method==='GET'&&url.pathname==='/branding/icon.png')return send(res,200,(await originalTrackerIcon()).png,'image/png');
      if(req.method==='GET'&&(url.pathname==='/branding/icon.ico'||url.pathname==='/favicon.ico'))return send(res,200,(await originalTrackerIcon()).ico,'image/x-icon');
      if(req.method==='GET'&&url.pathname==='/branding/title.svg')return send(res,200,await originalMenuTitle(),'image/svg+xml; charset=utf-8');
      if(url.pathname.startsWith('/api/phone')){if(!['127.0.0.1','::1','::ffff:127.0.0.1'].includes(req.socket.remoteAddress))throw failure(403,'Set up phone alerts on this computer.');
        if(req.method==='GET'&&url.pathname==='/api/phone')return send(res,200,phone.status());
        if(req.method==='POST'&&url.pathname==='/api/phone')return send(res,200,await phone.configure((await body(req)).enabled));
        if(req.method==='POST'&&url.pathname==='/api/phone/test')return send(res,200,await phone.test());
      }
      if(req.method==='GET'&&url.pathname==='/api/mobile/config'){if(!['127.0.0.1','::1','::ffff:127.0.0.1'].includes(req.socket.remoteAddress))throw failure(403,'Pair mobile reporting on this computer.');return send(res,200,mobile.configuration(access.lanUrls[0]||origin));}
      if(req.method==='GET'&&url.pathname==='/api/mobile/health'){if(!mobile.authorized(req.headers['x-tanktics-mobile-key']))throw failure(401,'Mobile pairing is required.');return send(res,200,{app:MARKER,mobileCrashUpload:true});}
      if(req.method==='POST'&&url.pathname==='/api/mobile/crashes')return send(res,201,await mobile.receive(req));
      if (req.method === 'GET' && url.pathname === '/api/state') return send(res, 200, await read());
      if (['GET','HEAD'].includes(req.method) && url.pathname.startsWith('/attachments/')) {
        const id = url.pathname.slice('/attachments/'.length);
        if (!/^[a-f0-9-]{36}\.(png|jpg|webp|mp4|json)$/.test(id)) throw failure(404, 'Attachment not found.');
        const mime = {png: 'image/png', jpg: 'image/jpeg', webp: 'image/webp', mp4: 'video/mp4', json: 'application/json'}[id.split('.').pop()];
        if(mime==='video/mp4'){
          const file=path.join(dataDir,'attachments',id),size=(await fs.stat(file)).size;
          let start=0,end=size-1,status=200;
          const headers={...responseHeaders(mime),'Accept-Ranges':'bytes'};
          if(req.headers.range){
            const range=/^bytes=(\d*)-(\d*)$/.exec(req.headers.range);
            if(!range||(!range[1]&&!range[2])){res.writeHead(416,{...headers,'Content-Range':'bytes */'+size});return res.end();}
            if(!range[1])start=Math.max(0,size-Number(range[2]));else{start=Number(range[1]);if(range[2])end=Math.min(end,Number(range[2]));}
            if(!Number.isSafeInteger(start)||!Number.isSafeInteger(end)||start<0||start>=size||end<start){res.writeHead(416,{...headers,'Content-Range':'bytes */'+size});return res.end();}
            status=206;headers['Content-Range']='bytes '+start+'-'+end+'/'+size;
          }
          headers['Content-Length']=end-start+1;res.writeHead(status,headers);
          if(req.method==='HEAD')return res.end();
          const stream=createReadStream(file,{start,end});stream.on('error',()=>res.destroy());res.on('close',()=>stream.destroy());return stream.pipe(res);
        }
        return send(res, 200, await fs.readFile(path.join(dataDir, 'attachments', id)), mime);
      }
      if(req.method==='POST'&&url.pathname==='/api/videos'){if(req.headers['content-type']!=='video/mp4')throw failure(415,'Choose an MP4 recording.');return send(res,201,await uploadVideo(req,string(url.searchParams.get('name'),200,true)));}
      if (req.method === 'POST' && url.pathname === '/api/attachments') {
        const input = await body(req);
        const bytes = Buffer.from(string(input.data, 136 * 1024 * 1024), 'base64');
        if (!bytes.length || bytes.length > 100 * 1024 * 1024) throw failure(413, 'Maximum video size is 100 MB.');
        let ext;
        if (bytes.subarray(0, 8).equals(Buffer.from([137,80,78,71,13,10,26,10]))) ext = 'png';
        else if (bytes[0] === 255 && bytes[1] === 216 && bytes[2] === 255) ext = 'jpg';
        else if (bytes.toString('ascii', 0, 4) === 'RIFF' && bytes.toString('ascii', 8, 12) === 'WEBP') ext = 'webp';
        else if(bytes.length>=16&&bytes.toString('ascii',4,8)==='ftyp'&&['isom','iso2','iso4','iso5','iso6','mp41','mp42','avc1','M4V ','MSNV'].some(brand=>{for(let at=8;at<Math.min(bytes.readUInt32BE(0),bytes.length,128);at+=4)if(at!==12&&bytes.toString('ascii',at,at+4)===brand)return true;return false;}))ext='mp4';
        else throw failure(400, 'Please use a PNG, JPEG, WebP image or MP4 video.');
        if(ext!=='mp4'&&bytes.length>12*1024*1024)throw failure(413,'Maximum image size is 12 MB.');
        const id = crypto.randomUUID() + '.' + ext;
        const info = {id, name: string(input.name, 200) || 'Screenshot', size: bytes.length, type: ext==='mp4'?'video/mp4':{png:'image/png',jpg:'image/jpeg',webp:'image/webp'}[ext], url: '/attachments/' + id};
        await fs.writeFile(path.join(dataDir, 'attachments', id), bytes, {flag: 'wx'});
        await atomicWrite(path.join(dataDir, 'attachments', id + '.json'), info);
        return send(res, 201, info);
      }
      if (req.method === 'POST' && url.pathname === '/api/items') {
        const input = await body(req); const values = fields(input); const images = await attachments(input.attachments || []);
        const item = await change(state => {
          const now = new Date().toISOString();
          let id; do { id = String(state.nextId++); } while (state.items.some(i => i.id === id));
          if(input.kind!==undefined&&!['bug','validation'].includes(input.kind))throw failure(400,'Unknown ticket type.');
          const item = {id, ticketId: 'TKT-'+String(state.nextTicketNumber++).padStart(3,'0'), kind: input.kind||'bug', assignee:'development', ...values, ...(values.status==='deferred'?{deferral:deferral(input)}:{}), attachments: images, createdAt: now, updatedAt: now, revision: 1, history: [{at: now, status: values.status, action: 'created', ...(values.status==='deferred'?{note:deferral(input).reason,revisit:deferral(input).revisit}:{})}]};
          state.items.push(item); return item;
        });
        return send(res, 201, item);
      }
      const validationMatch=url.pathname.match(/^\/api\/items\/([A-Za-z0-9-]+)\/validation$/);
      if(req.method==='POST'&&validationMatch){
        const input=await body(req);
        const purpose=input.purpose||'fix';if(!['fix','comparison'].includes(purpose))throw failure(400,'Unknown validation purpose.');
        const request={purpose,steps:string(input.steps,6000,true),expected:string(input.expected,6000,true),build:string(input.build,1200,true)};
        const updated=await change(state=>{
          const item=state.items.find(i=>i.id===validationMatch[1]);if(!item)throw failure(404,'Ticket not found.');
          if(input.revision!==item.revision)throw failure(409,'This ticket changed elsewhere. Reload before requesting a check.');
          if(item.status==='resolved')throw failure(400,'Reopen the ticket before requesting a new check.');
          const now=new Date().toISOString(),previous=item.status;
          if(item.crashFingerprint&&purpose==='fix'){item.status='monitoring';item.assignee='development';if(item.validation?.outcome==='pending'){item.validation.outcome='withdrawn';item.validation.closedAt=now;}item.monitoring={at:now,build:request.build,note:request.expected};item.updatedAt=now;item.revision++;item.history||=[];item.history.push({at:now,action:'monitoring',previousStatus:previous,status:'monitoring',note:'Fix installed; watch for recurrence. '+request.expected,build:request.build});return item;}
          item.validation={...request,requestedAt:now,outcome:'pending'};item.assignee='user';item.status='ready';item.updatedAt=now;item.revision++;
          item.history||=[];item.history.push({at:now,action:'validation_requested',previousStatus:previous,status:'ready',validation:{...item.validation}});return item;
        });return send(res,200,updated);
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
          if(input.submitFindings===true&&(previous!=='ready'||item.validation?.purpose!=='comparison'||item.validation?.outcome!=='pending'||input.status!=='open'))throw failure(400,'This ticket is not waiting for comparison findings.');
          if(input.editDetails===true){
            item.title=string(input.title,200,true);item.details=string(input.details,20000);item.level=string(input.level,120);item.attachments=await attachments(input.attachments||[]);
          }
          else if (input.title !== undefined) { Object.assign(item, fields(input)); item.attachments = await attachments(input.attachments || []); }
          else { if (!STATUSES.has(input.status)) throw failure(400, 'Unknown status.'); item.status = input.status; }
          if(item.crashFingerprint&&item.status==='ready'){item.status='monitoring';item.assignee='development';item.monitoring={at:new Date().toISOString(),note:'Fix addressed; watch for automatic recurrence.'};}
          if(item.status==='deferred'&&input.editDetails!==true)item.deferral=deferral(input);
          if(item.validation){
            if(input.restoreValidation===true){if(previous!=='resolved'||item.status!=='ready'||!['passed','completed'].includes(item.validation.outcome))throw failure(400,'This validation cannot be restored.');item.validation.outcome='pending';item.assignee='user';delete item.validation.closedAt;delete item.validation.buildRecord;}
            else if(item.validation.outcome==='pending'&&item.status!=='ready'){if(['resolved','open'].includes(item.status)){item.validation.buildRecord=item.validation.purpose==='comparison'?{scope:'original-reference',label:item.validation.build,capturedAt:new Date().toISOString()}:{...await captureInstalledBuild(path.join(projectRoot,'native-prototype','bin','tanktics.exe')),launchReference:'Tanktics.lnk',launchBasis:'user-confirmed-normal-shortcut'};}if(item.validation.purpose==='comparison'&&(item.status==='resolved'||input.submitFindings===true)){item.validation.findings=string(input.reason,4000,true);item.validation.outcome='completed';item.status='open';}else item.validation.outcome=item.status==='resolved'?'passed':item.status==='open'?'failed':'withdrawn';item.assignee=item.status==='resolved'?'user':'development';item.validation.closedAt=new Date().toISOString();}
          }
          item.updatedAt = new Date().toISOString(); item.revision++;
          const returned = previous === 'ready' && item.status === 'open';
          const entry = {at: item.updatedAt, action: item.validation?.purpose==='comparison'&&item.validation.outcome==='completed'&&previous==='ready'&&item.status==='open' ? 'findings_received' : input.editDetails===true ? 'updated' : item.status==='deferred' ? 'deferred' : previous==='deferred' ? 'resumed' : returned ? 'returned' : 'updated', previousStatus: previous, status: item.status};
          if(previous==='ready'&&['open','resolved'].includes(item.status)&&item.validation?.buildRecord)entry.buildRecord={...item.validation.buildRecord};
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
  await new Promise((resolve, reject) => {server.once('error', reject); server.listen(port, lan?'0.0.0.0':'127.0.0.1', resolve);});
  origin = 'http://127.0.0.1:' + server.address().port;
  access=accessPolicy(server.address().port,lan);
  const crashImporter=createCrashImporter({directory:crashDir,dataDir,change,executable:path.join(projectRoot,'native-prototype','bin','tanktics.exe')});
  const importCrashes=()=>crashImporter.scan().catch(error=>console.error('Crash report import deferred:',error.message));
  mobileImport=()=>crashImporter.scan();
  await importCrashes();const crashTimer=setInterval(importCrashes,2000);crashTimer.unref();server.once('close',()=>clearInterval(crashTimer));
  const phoneTimer=setInterval(()=>phone.scan(),5000);phoneTimer.unref();server.once('close',()=>clearInterval(phoneTimer));
  return {server, origin, file, lanUrls:access.lanUrls, importCrashes};
}
function openBrowser(url) {
  if (process.platform === 'win32') execFile('rundll32.exe', ['url.dll,FileProtocolHandler', url], {windowsHide: true}, () => {});
  else execFile(process.platform === 'darwin' ? 'open' : 'xdg-open', [url], () => {});
}
if (require.main === module) {
  const args = process.argv.slice(2); const rootAt = args.indexOf('--project-root'); const projectRoot = rootAt >= 0 ? path.resolve(args[rootAt + 1]) : path.resolve(__dirname, '..');
  createTracker({projectRoot,lan:args.includes('--lan')}).then(app => {console.log('Tanktics Bug Tracker: ' + app.origin);for(const url of app.lanUrls)console.log('Home Wi-Fi: '+url); if (args.includes('--open')) openBrowser(app.origin);}).catch(async error => {
    if (error.code === 'EADDRINUSE') {
      try { const response = await fetch('http://127.0.0.1:43179/api/health'); const health = await response.json(); if (health.app === MARKER) {if (args.includes('--open')) openBrowser('http://127.0.0.1:43179'); return;} } catch {}
    }
    console.error(error.message); process.exitCode = 1;
  });
}
module.exports = {createTracker,accessPolicy,createPhoneAlerts,captureInstalledBuild};
