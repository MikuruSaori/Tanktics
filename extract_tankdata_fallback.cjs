/* Read-only fallback runner: Node.js stdlib, no external packages.
 * Python extractor is the primary portable implementation; this runner is used
 * here because no working Python runtime is available. Never executes assets.
 */
const fs = require('fs'), path = require('path'), crypto = require('crypto');
const sha = b => crypto.createHash('sha256').update(b).digest('hex');
function sniff(b) {
  if (b.length >= 12 && b.toString('ascii',0,4) === 'FORM')
    return {kind:'iff-like',form_type:b.toString('ascii',8,12),
      declared_bytes:b.readUInt32BE(4)+8,root_size_matches:b.readUInt32BE(4)+8===b.length};
  if (b.subarray(0,4).toString('ascii') === '3DE0')
    return {kind:'3DE0-custom',role:'model/engine-data candidate'};
  let text=0;for(const c of b) if(c===9||c===10||c===13||(c>=32&&c<127)) text++;
  return {kind:b.length && text/b.length>.95?'text':'unknown-binary'};
}
function parse(b) {
  const check=(ok,msg)=>{if(!ok)throw Error(msg);};
  const u=o=>{check(Number.isSafeInteger(o)&&o>=0&&o<=b.length-4,'truncated uint32');return b.readUInt32LE(o);};
  check(b.length>=16,'truncated header');check(b.subarray(0,4).equals(Buffer.from('KALI')),'expected KALI magic');
  const groups=u(4),levels=u(8),table=u(12),indexEnd=16+table;
  check(groups<=37,'resource group count exceeds observed game table capacity');
  check(table===12*(groups+levels),'index byte count mismatch');
  check(indexEnd<=b.length,'truncated index');
  let cursor=indexEnd, records=[],entries=[];
  for(let i=0;i<groups+levels;i++){
    let p=16+i*12,offset=u(p),identifier=u(p+4),size=u(p+8),group=i<groups,ordinal=group?i:i-groups;
    check(offset===cursor,'record gap, overlap, or unordered offset at record '+i);
    check(offset<=b.length&&size<=b.length-offset,'record outside file');
    let r={record:i,kind:group?'group':'level',ordinal,identifier,offset,payload_bytes:size,index_offset:p};
    if(group){
      let count=u(offset);check(count<=50,'group count exceeds game row stride');
      let payload=offset+4+count*4;check(payload<=b.length,'truncated group size table');
      let sizes=Array.from({length:count},(_,j)=>u(offset+4+4*j));
      check(sizes.reduce((a,b)=>a+b,0)===size,'group payload sum mismatch');
      check(size<=b.length-payload,'group payload outside file');
      Object.assign(r,{count,size_table_bytes:4+count*4});
      sizes.forEach((length,item)=>{entries.push({selector:ordinal+':'+item,kind:'resource',group:ordinal,item,identifier,offset:payload,size:length});payload+=length;});
      cursor=payload;
    }else{
      entries.push({selector:'L:'+ordinal,kind:'level',level:ordinal,identifier,offset,size});
      cursor=offset+size;
    }
    r.end_exclusive=cursor;records.push(r);
  }
  check(cursor===b.length,'unaccounted trailing bytes');
  for(let e of entries){
    let p=b.subarray(e.offset,e.offset+e.size);
    Object.assign(e,{sha256:sha(p),format:sniff(p),head_hex:p.subarray(0,32).toString('hex'),
      ascii_preview:[...p.subarray(0,100)].map(c=>c>=32&&c<127?String.fromCharCode(c):'.').join('')});
  }
  return {format:'KALI',archive_bytes:b.length,archive_sha256:sha(b),group_count:groups,
    level_count:levels,index_bytes:table,index_end:indexEnd,logical_entry_count:entries.length,
    validated:['magic','index length','all record and entry bounds','group size sums',
      'contiguous complete file coverage','game group and row capacities'],records,entries};
}
const SAMPLE=['0:0','10:0','11:0','12:0','18:0','19:0','20:0','21:0','22:0','25:0','26:0','28:0','33:0','L:0'];
function run(source,output,selectors=SAMPLE){
  source=path.resolve(source);output=path.resolve(output);
  const isWithin=(parent,child)=>{const r=path.relative(parent,child);return r===''||(!r.startsWith('..'+path.sep)&&r!=='..'&&!path.isAbsolute(r));};
  if(isWithin(path.dirname(source),output)||isWithin(output,source))throw Error('output must be separate from archive directory and its ancestors');
  const data=fs.readFileSync(source),m=parse(data),lookup=new Map(m.entries.map(e=>[e.selector,e]));
  for(let s of selectors)if(!lookup.has(s))throw Error('unknown selector: '+s);
  if(fs.existsSync(output))throw Error('output already exists');
  fs.mkdirSync(output,{recursive:true});
  let files=[];
  for(let selector of new Set(selectors)){
    const e=lookup.get(selector),ext={'iff-like':'.iff','3DE0-custom':'.3de',text:'.txt'}[e.format.kind]||'.bin';
    const filename=(e.kind==='level'?'level_'+String(e.level).padStart(3,'0'):
      'group_'+String(e.group).padStart(2,'0')+'_item_'+String(e.item).padStart(2,'0'))+ext;
    fs.writeFileSync(path.join(output,filename),data.subarray(e.offset,e.offset+e.size),{flag:'wx'});
    if(sha(fs.readFileSync(path.join(output,filename)))!==e.sha256)throw Error('output verification failed');
    files.push({...e,filename});
  }
  m.source=source;m.extraction={runner:'Node.js fallback',files,count:files.length,bytes:files.reduce((n,e)=>n+e.size,0)};
  fs.writeFileSync(path.join(output,'manifest.json'),JSON.stringify(m,null,2)+'\n',{flag:'wx'});
  if(sha(fs.readFileSync(source))!==m.archive_sha256)throw Error('source changed during extraction');
  return m;
}
module.exports={parse,run,SAMPLE};
if(require.main===module){
  try{
    if(process.argv.length!==4)throw Error('Usage: node extract_tankdata_fallback.cjs ARCHIVE NEW_OUTPUT_DIRECTORY');
    const m=run(process.argv[2],process.argv[3]);console.log(JSON.stringify({sha256:m.archive_sha256,
      groups:m.group_count,levels:m.level_count,logical_entries:m.logical_entry_count,
      extracted:m.extraction.count,extracted_bytes:m.extraction.bytes},null,2));
  }catch(e){console.error(e.message);process.exitCode=1;}
}

