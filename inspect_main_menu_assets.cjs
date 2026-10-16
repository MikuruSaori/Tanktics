'use strict';
// Asset inspection only: exports original widget images, never assembles a menu.
const fs=require('fs'),path=require('path');
const a=require('./extract_tankdata_fallback.cjs'),g=require('./decode_graphics.cjs');
function inspect(data){
  const m=a.parse(data);if(m.archive_sha256!=='65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f')throw Error('unsupported build');
  const slice=s=>{const e=m.entries.find(e=>e.selector===s);if(!e)throw Error('missing resource');return {entry:e,bytes:data.subarray(e.offset,e.offset+e.size)};};
  const r=slice('28:0'),palette=slice('25:0'),rgb=g.rgb6(palette.bytes),tree=g.chunks(r.bytes);
  const nodes=tree[0].children.filter(n=>n.tag==='FEND');
  if(nodes.length!==7)throw Error('expected seven FEND records');
  const widgets=nodes.map((n,ordinal)=>{
    const d=n.children.filter(c=>c.tag==='DATA');if(d.length!==1||d[0].length!==20)throw Error('unsupported DATA');
    const p=d[0].data_offset,words=Array.from({length:10},(_,i)=>r.bytes.readUInt16BE(p+i*2)),
      [type,id,x,y,width,height]=words;
    if(!width||!height||x+width>640||y+height>480)throw Error('bad rectangle');
    let frames=n.children.filter(c=>c.tag==='BODY').map((b,index)=>{
      if(b.length!==0&&b.length!==((width*height+3)&~3))throw Error('unexpected BODY size');
      return {body_index:index,relative_offset:b.data_offset,archive_offset:r.entry.offset+b.data_offset,
        stored_bytes:b.length,pixel_bytes:b.length?width*height:0,padding_bytes:b.length?b.length-width*height:0,
        sha256:g.sha(r.bytes.subarray(b.data_offset,b.end_exclusive)),
        indices:b.length?r.bytes.subarray(b.data_offset,b.data_offset+width*height):null};
    });
    return {resource:'28:0',file_ordinal:ordinal,chunk_relative_offset:n.offset,chunk_archive_offset:r.entry.offset+n.offset,
      data_words_be:words,type,id,x,y,width,height,hitbox_inclusive:{left:x,top:y,right:x+width,bottom:y+height},
      animation_count_field:r.bytes[p+13],frames};
  });
  return {archive_sha256:m.archive_sha256,palette:{resource:'25:0',archive_offset:palette.entry.offset,sha256:palette.entry.sha256,rgb},
    widgets,menu_resource_offset:r.entry.offset};
}
function main(archive,out){
  if(fs.existsSync(out))throw Error('output exists');
  const source=fs.realpathSync(archive),target=path.resolve(out),rel=path.relative(path.dirname(source),target);
  if(rel===''||!rel.startsWith('..'+path.sep))throw Error('output must be separate from archive folder');
  const data=fs.readFileSync(source),result=inspect(data);fs.mkdirSync(target,{recursive:true});
  const manifest={archive_sha256:result.archive_sha256,menu_resource_offset:result.menu_resource_offset,
    palette:{...result.palette,rgb:undefined},widgets:[]};
  const contactWidth=1280,contactHeight=7*160,contact=Buffer.alloc(contactWidth*contactHeight*3,24),contactCells=[];
  for(const w of result.widgets){
    const frames=[];
    let column=0;
    for(const f of w.frames){
      const meta={...f,indices:undefined};
      if(f.indices){
        const rgb=g.indexedRGB(f.indices,result.palette.rgb),filename='widget_'+w.id+'_body_'+f.body_index+'.png';
        fs.writeFileSync(path.join(target,filename),g.png(w.width,w.height,rgb),{flag:'wx'});
        Object.assign(meta,{filename,rgb_sha256:g.sha(rgb)});
        // Up to ten frames: fixed 120px-wide cells. Large buttons shrink by nearest-neighbor;
        // original PNGs retain native dimensions. This is an asset sheet, not the menu layout.
        const scale=Math.min(1,112/w.width,140/w.height),cw=Math.max(1,Math.floor(w.width*scale)),ch=Math.max(1,Math.floor(w.height*scale)),
          x=column*128,y=w.file_ordinal*160;
        for(let yy=0;yy<ch;yy++)for(let xx=0;xx<cw;xx++){
          const sp=(Math.min(w.height-1,Math.floor(yy/scale))*w.width+Math.min(w.width-1,Math.floor(xx/scale)))*3;
          rgb.copy(contact,((y+yy)*contactWidth+x+xx)*3,sp,sp+3);
        }
        contactCells.push({id:w.id,body_index:f.body_index,x,y,width:cw,height:ch,filename});
        column++;
      }
      frames.push(meta);
    }
    manifest.widgets.push({...w,frames});
  }
  fs.writeFileSync(path.join(target,'widget-contact-sheet.png'),g.png(contactWidth,contactHeight,contact),{flag:'wx'});
  manifest.contact_cells=contactCells;
  manifest.draw_order_initial=result.widgets.map(w=>w.id).reverse();
  manifest.notes=['Individual source images only; no menu rebuilt.','Opaque palette views; compositing/transparency semantics documented separately.',
    'Contact sheet rows follow file order; columns follow nonempty BODY order.'];
  fs.writeFileSync(path.join(target,'manifest.json'),JSON.stringify(manifest,null,2)+'\n',{flag:'wx'});
  if(g.sha(fs.readFileSync(source))!==result.archive_sha256)throw Error('source changed');
  return {widgets:manifest.widgets.length,images:contactCells.length,output:target};
}
module.exports={inspect,main};
if(require.main===module){try{if(process.argv.length!==4)throw Error('Usage: node inspect_main_menu_assets.cjs ARCHIVE NEW_OUT');console.log(main(process.argv[2],process.argv[3]));}catch(e){console.error(e.message);process.exitCode=1;}}

