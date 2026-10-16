'use strict';
// Extract original mouse cursor frames only. No menu rendering or input handling.
const fs=require('fs'),path=require('path'),g=require('./decode_graphics.cjs'),a=require('./extract_tankdata_fallback.cjs');
function main(source,out){
  if(fs.existsSync(out))throw Error('output exists');
  source=fs.realpathSync(source);out=path.resolve(out);
  if(!path.relative(path.dirname(source),out).startsWith('..'+path.sep))throw Error('output must be separate');
  const data=fs.readFileSync(source),m=a.parse(data);
  if(m.archive_sha256!=='65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f')throw Error('unsupported build');
  const get=s=>{const e=m.entries.find(e=>e.selector===s);return {e,b:data.subarray(e.offset,e.offset+e.size)};},
    p=get('25:0'),s=get('35:1');
  if(s.b.length!==360*36)throw Error('cursor span');
  fs.mkdirSync(out,{recursive:true});const frames=[];
  for(let f=0;f<10;f++){
    const b=Buffer.alloc(36*36);for(let y=0;y<36;y++)s.b.copy(b,y*36,y*360+f*36,y*360+(f+1)*36);
    const filename='cursor_frame_'+String(f).padStart(2,'0')+'.png';
    fs.writeFileSync(path.join(out,filename),g.png(36,36,g.indexedRGB(b,g.rgb6(p.b))),{flag:'wx'});
    frames.push({frame:f,filename,width:36,height:36,source_x:f*36,source_y:0,source_stride:360,index_sha256:g.sha(b)});
  }
  fs.writeFileSync(path.join(out,'cursor-strip.png'),g.png(360,36,g.indexedRGB(s.b,g.rgb6(p.b))),{flag:'wx'});
  fs.writeFileSync(path.join(out,'manifest.json'),JSON.stringify({resource:'35:1',archive_offset:s.e.offset,size:s.e.size,
    sha256:s.e.sha256,palette:'25:0',frames},null,2)+'\n',{flag:'wx'});
  if(g.sha(fs.readFileSync(source))!==m.archive_sha256)throw Error('source changed');
  return frames.length;
}
module.exports={main};
if(require.main===module){try{if(process.argv.length!==4)throw Error('Usage: node inspect_main_menu_cursor.cjs ARCHIVE NEW_OUT');console.log(main(process.argv[2],process.argv[3]));}catch(e){console.error(e.message);process.exitCode=1;}}

