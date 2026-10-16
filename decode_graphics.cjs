'use strict';
// Tanktics build-specific read-only graphics decoder, Node.js stdlib only.
// Source: graphics-format-findings.md. No generated or substituted graphics.
const fs=require('fs'),path=require('path'),zlib=require('zlib'),crypto=require('crypto');
const {parse:parseArchive}=require('./extract_tankdata_fallback.cjs');
const ARCHIVE_SHA='65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f';
const sha=b=>crypto.createHash('sha256').update(b).digest('hex');
const check=(v,m)=>{if(!v)throw Error(m);};
function chunks(b,start=0,end=b.length,depth=0){
  check(depth<12,'chunk nesting too deep');check(start>=0&&end<=b.length&&start<=end,'invalid chunk range');
  const out=[];
  for(let p=start;p<end;){
    check(p+8<=end,'truncated chunk header');
    const tag=b.toString('ascii',p,p+4),length=b.readUInt32BE(p+4),stop=p+8+length;
    check(/^[A-Z0-9 ]{4}$/.test(tag),'invalid chunk tag');
    check(stop<=end,'chunk exceeds parent');
    const node={tag,offset:p,data_offset:p+8,length,end_exclusive:stop};
    if(tag==='FORM'){
      check(length>=4&&b.toString('ascii',p+8,p+12)==='CDAT','unsupported FORM type');
      node.type='CDAT';node.children=chunks(b,p+12,stop,depth+1);
    }else if(['STON','MEDI','MODN','FUTU','PANL','FEND','CPAL','TILE','IVER'].includes(tag)){
      node.children=chunks(b,p+8,stop,depth+1);
    }else if(tag==='BODY'&&length>=12&&b.toString('ascii',p+8,p+12)==='FORM'){
      node.children=chunks(b,p+8,stop,depth+1);
    }
    out.push(node);p=stop; // Game increments exact lengths, no assumed IFF padding.
  }
  return out;
}
function flatten(nodes){return nodes.flatMap(n=>[n,...flatten(n.children||[])]);}
function entry(archive,manifest,selector){
  const e=manifest.entries.find(x=>x.selector===selector);check(e,'unknown resource '+selector);
  const bytes=archive.subarray(e.offset,e.offset+e.size);
  check(sha(bytes)===e.sha256,'resource digest mismatch');return {entry:e,bytes};
}
function rgb6(pal){
  check(pal.length===768,'expected 256 RGB triples');
  check(pal.every(c=>c<=63),'palette exceeds six-bit component range');
  return Buffer.from(pal.map(c=>c<<2));
}
function enginePalette(archive,manifest){
  const source=entry(archive,manifest,'29:0'),tree=chunks(source.bytes);
  const cpals=flatten(tree).filter(n=>n.tag==='CPAL');
  check(cpals.length===4,'expected four era CPAL chunks');
  const pals=cpals.map(n=>{
    const bodies=n.children.filter(c=>c.tag==='BODY');
    check(bodies.length===1&&bodies[0].length===768,'unsupported CPAL structure');
    return {node:bodies[0],bytes:source.bytes.subarray(bodies[0].data_offset,bodies[0].end_exclusive)};
  });
  check(pals.every(p=>p.bytes.equals(pals[0].bytes)),'era palettes differ; select era explicitly');
  return {rgb:rgb6(pals[0].bytes),source:{resource:'29:0',resource_offset:source.entry.offset,
    palette_relative_offset:pals[0].node.data_offset,
    palette_absolute_offset:source.entry.offset+pals[0].node.data_offset,
    bytes:768,sha256:sha(pals[0].bytes),conversion:'RGB6 -> RGB8 by left shift 2',
    matching_era_palettes:4},tree};
}
function indexedRGB(indices,palette){
  check(palette.length===768,'invalid RGB palette');
  const rgb=Buffer.alloc(indices.length*3);
  for(let i=0;i<indices.length;i++)palette.copy(rgb,i*3,indices[i]*3,indices[i]*3+3);
  return rgb;
}
function decodeTexture(archive,manifest,group,item,palette){
  check(Number.isInteger(item)&&item>=0,'invalid item');
  check(group===10||group===11,'only groups 10 and 11 are supported');
  const s=entry(archive,manifest,group+':'+item),width=256,height=group===11?256:64;
  check(s.bytes.length===width*height,'unexpected raw texture span');
  return {width,height,rgb:indexedRGB(s.bytes,palette.rgb),indices:s.bytes,
    provenance:{resource:group+':'+item,offset:s.entry.offset,bytes:s.entry.size,
      sha256:s.entry.sha256,pixel_format:'8-bit indices, row-major, 256-byte stride',
      dimensions_evidence:group===11?'64 KiB page plus BL/BH sampler at 0x45fb00':
        '16 KiB copy into 256-byte-stride texture pages; 64-row slot offsets at 0x40a360',
      interpretation:group===11?'full texture page':'runtime water texture strip; not asserted to be 128x128',
      palette:palette.source,alpha:'opaque asset view; no in-game blending or shading applied'}};
}
function decodePanel(archive,manifest,item){
  const s=entry(archive,manifest,'28:'+item),tree=chunks(s.bytes);
  const panels=tree[0]?.children?.filter(n=>n.tag==='PANL')||[];
  check(panels.length===1,'expected one PANL');
  const d=panels[0].children.filter(n=>n.tag==='DATA'),body=panels[0].children.filter(n=>n.tag==='BODY');
  check(d.length===1&&d[0].length===8&&body.length===1,'unsupported PANL');
  const p=d[0].data_offset,x=s.bytes.readUInt16BE(p),y=s.bytes.readUInt16BE(p+2),
    width=s.bytes.readUInt16BE(p+4),height=s.bytes.readUInt16BE(p+6);
  check(width>0&&height>0&&body[0].length===width*height,'PANL size mismatch');
  const indices=s.bytes.subarray(body[0].data_offset,body[0].end_exclusive),
    pal=entry(archive,manifest,'25:0');
  return {width,height,rgb:indexedRGB(indices,rgb6(pal.bytes)),indices,tree,
    provenance:{resource:'28:'+item,offset:s.entry.offset,bytes:s.entry.size,sha256:s.entry.sha256,
      pixel_format:'8-bit indices, row-major PANL BODY',x,y,
      body_relative_offset:body[0].data_offset,
      body_absolute_offset:s.entry.offset+body[0].data_offset,
      palette:{resource:'25:0',offset:pal.entry.offset,sha256:pal.entry.sha256,conversion:'RGB6 << 2'},
      alpha:'opaque base panel only; FEND widgets and palette animation are not composited'}};
}
const crcTable=Uint32Array.from({length:256},(_,i)=>{for(let j=0;j<8;j++)i=(i>>>1)^((i&1)?0xedb88320:0);return i>>>0;});
function crc32(b){let c=0xffffffff;for(const x of b)c=crcTable[(c^x)&255]^(c>>>8);return (c^0xffffffff)>>>0;}
function pngChunk(tag,data){const t=Buffer.from(tag),out=Buffer.alloc(data.length+12);out.writeUInt32BE(data.length);t.copy(out,4);data.copy(out,8);out.writeUInt32BE(crc32(Buffer.concat([t,data])),out.length-4);return out;}
function png(width,height,rgb){
  check(Number.isInteger(width)&&width>0&&width<=8192&&Number.isInteger(height)&&height>0&&height<=8192,'invalid dimensions');
  check(rgb.length===width*height*3,'RGB length mismatch');
  const h=Buffer.alloc(13);h.writeUInt32BE(width);h.writeUInt32BE(height,4);h[8]=8;h[9]=2;
  const scan=Buffer.alloc(height*(1+width*3));
  for(let y=0;y<height;y++)rgb.copy(scan,y*(1+width*3)+1,y*width*3,(y+1)*width*3);
  return Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),pngChunk('IHDR',h),
    pngChunk('IDAT',zlib.deflateSync(scan)),pngChunk('IEND',Buffer.alloc(0))]);
}
function sheet(images){
  const columns=4,cellW=272,cellH=288,width=columns*cellW,height=Math.ceil(images.length/columns)*cellH,
    rgb=Buffer.alloc(width*height*3,24),cells=[];
  images.forEach((im,i)=>{
    const x=(i%columns)*cellW+8,y=Math.floor(i/columns)*cellH+8;
    for(let row=0;row<im.height;row++)im.rgb.copy(rgb,((y+row)*width+x)*3,row*im.width*3,(row+1)*im.width*3);
    const glyphs={'0':['111','101','101','101','111'],'1':['010','110','010','010','111'],
      '2':['111','001','111','100','111'],'3':['111','001','111','001','111'],
      '4':['101','101','111','001','001'],'5':['111','100','111','001','111'],
      '6':['111','100','111','101','111'],'7':['111','001','001','001','001'],
      '8':['111','101','111','101','111'],'9':['111','101','111','001','111'],
      ':':['000','010','000','010','000']};
    [...im.provenance.resource].forEach((c,k)=>{glyphs[c].forEach((line,gy)=>{
      [...line].forEach((on,gx)=>{if(on==='1')for(let dy=0;dy<2;dy++)for(let dx=0;dx<2;dx++){
        const p=((Math.floor(i/columns)*cellH+cellH-16+gy*2+dy)*width+x+k*8+gx*2+dx)*3;
        rgb[p]=rgb[p+1]=rgb[p+2]=224;
      }});
    });});
    cells.push({column:i%columns,row:Math.floor(i/columns),x,y,width:im.width,height:im.height,resource:im.provenance.resource});
  });return {width,height,rgb,cells};
}
function main(source,output){
  const real=fs.realpathSync(source);output=path.resolve(output);
  const rel=path.relative(path.dirname(real),output);
  check(rel!==''&&rel!=='..'&&!path.isAbsolute(rel),'output must be separate from source directory');
  check(!(!rel.startsWith('..'+path.sep)&&rel!=='..'),'output cannot be inside source directory');
  check(!fs.existsSync(output),'output already exists');
  const archive=fs.readFileSync(real);check(sha(archive)===ARCHIVE_SHA,'unsupported archive build');
  const manifest=parseArchive(archive),palette=enginePalette(archive,manifest);
  const textures=[[11,21],[11,22],[11,23],[11,24],[10,0],[10,1],[10,2]].map(([g,i])=>decodeTexture(archive,manifest,g,i,palette));
  const panel=decodePanel(archive,manifest,0);
  // Only create output after all requested formats have validated.
  fs.mkdirSync(output,{recursive:true});
  const outputs=[];
  function save(name,im){const data=png(im.width,im.height,im.rgb);fs.writeFileSync(path.join(output,name),data,{flag:'wx'});
    outputs.push({filename:name,width:im.width,height:im.height,rgb_sha256:sha(im.rgb),png_sha256:sha(data),...im.provenance});}
  for(const im of textures)save('resource_'+im.provenance.resource.replace(':','_')+'.png',im);
  save('resource_28_0_base_panel.png',panel);
  const contact=sheet(textures);save('texture_contact_sheet.png',contact);
  fs.writeFileSync(path.join(output,'manifest.json'),JSON.stringify({archive_sha256:sha(archive),outputs,contact_cells:contact.cells,
    notes:['Asset-space views, not in-game screenshots.','Water images use confirmed runtime strip layout.','No dynamic palette cycling, lighting or geometry transforms.']},null,2)+'\n',{flag:'wx'});
  const samples={};
  for(const name of ['group_00_item_00.iff','group_28_item_00.iff']){
    const b=fs.readFileSync(path.join(__dirname,'archive-samples',name));samples[name]={sha256:sha(b),bytes:b.length,chunks:chunks(b)};
  }
  samples['resource_29_0']={sha256:manifest.entries.find(e=>e.selector==='29:0').sha256,chunks:palette.tree};
  fs.writeFileSync(path.join(output,'cdat-chunks.json'),JSON.stringify(samples,null,2)+'\n',{flag:'wx'});
  check(sha(fs.readFileSync(real))===ARCHIVE_SHA,'source changed during decode');
  return outputs.map(x=>({file:x.filename,width:x.width,height:x.height,resource:x.resource}));
}
module.exports={chunks,flatten,rgb6,enginePalette,indexedRGB,decodeTexture,decodePanel,png,crc32,sheet,sha,main};
if(require.main===module){try{check(process.argv.length===4,'Usage: node decode_graphics.cjs ARCHIVE NEW_OUTPUT_DIR');console.log(JSON.stringify(main(process.argv[2],process.argv[3]),null,2));}catch(e){console.error(e.message);process.exitCode=1;}}

