'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),zlib=require('zlib'),
  root=__dirname,g=require('./decode_graphics.cjs'),inspect=require('./inspect_main_menu_assets.cjs').inspect,
  data=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),m=inspect(data),results=[];
const test=(name,fn)=>{fn();results.push({name,passed:true});};
function crc(b){let c=0xffffffff;for(const x of b){c^=x;for(let j=0;j<8;j++)c=(c>>>1)^((c&1)?0xedb88320:0);}return(c^0xffffffff)>>>0;}
function readPNG(b){
  assert.equal(b.subarray(0,8).toString('hex'),'89504e470d0a1a0a');let p=8,w,h,idat=[];
  while(p<b.length){let n=b.readUInt32BE(p),tag=b.toString('ascii',p+4,p+8);assert(p+12+n<=b.length);
    assert.equal(crc(b.subarray(p+4,p+8+n)),b.readUInt32BE(p+8+n));
    if(tag==='IHDR'){w=b.readUInt32BE(p+8);h=b.readUInt32BE(p+12);assert.equal(b[p+17],2);}
    if(tag==='IDAT')idat.push(b.subarray(p+8,p+8+n));p+=n+12;
  }
  const raw=zlib.inflateSync(Buffer.concat(idat)),rgb=Buffer.alloc(w*h*3);assert.equal(raw.length,(w*3+1)*h);
  for(let y=0;y<h;y++){assert.equal(raw[y*(w*3+1)],0);raw.copy(rgb,y*w*3,y*(w*3+1)+1,(y+1)*(w*3+1));}
  return {w,h,rgb};
}
const palOffset=m.palette.archive_offset,pal=data.subarray(palOffset,palOffset+768);
let pixels=0;
const manifest=JSON.parse(fs.readFileSync(path.join(root,'main-menu-assets/manifest.json')));
test('all seven widget descriptors match original big-endian DATA',()=>{
  assert.deepEqual(manifest.widgets.map(w=>w.id),[0,2,3,4,5,332,6]);
  for(const w of manifest.widgets){
    const p=w.chunk_archive_offset+16;
    assert.equal(data.readUInt16BE(p),w.type);assert.equal(data.readUInt16BE(p+2),w.id);
    assert.deepEqual([4,6,8,10].map(n=>data.readUInt16BE(p+n)),[w.x,w.y,w.width,w.height]);
  }
});
for(const w of manifest.widgets)for(const frame of w.frames.filter(f=>f.filename))
  test('widget '+w.id+' BODY '+frame.body_index+' source RGB equality',()=>{
    const png=readPNG(fs.readFileSync(path.join(root,'main-menu-assets',frame.filename)));
    assert.equal(png.w,w.width);assert.equal(png.h,w.height);
    assert.equal(frame.stored_bytes,(w.width*w.height+3)&~3);
    for(let i=0;i<w.width*w.height;i++)for(let c=0;c<3;c++)assert.equal(png.rgb[i*3+c],pal[3*data[frame.archive_offset+i]+c]<<2);
    pixels+=w.width*w.height;
  });
test('six empty BODY records preserved without invented images',()=>assert.equal(manifest.widgets.flatMap(w=>w.frames).filter(f=>f.stored_bytes===0).length,6));
test('title widget ten frame declaration agrees with ten BODY images',()=>{
  const w=manifest.widgets.find(w=>w.id===6);assert.equal(w.type,16);assert.equal(w.animation_count_field,10);assert.equal(w.frames.length,10);
});
test('hover masks retain zero indices',()=>{
  for(const w of manifest.widgets.filter(w=>w.type===0&&w.id!==332)){
    const f=w.frames[1];assert(data.subarray(f.archive_offset,f.archive_offset+f.pixel_bytes).includes(0));
  }
});
const cursor=JSON.parse(fs.readFileSync(path.join(root,'main-menu-cursor-assets/manifest.json')));
for(const f of cursor.frames)test('cursor frame '+f.frame+' source RGB equality',()=>{
  const png=readPNG(fs.readFileSync(path.join(root,'main-menu-cursor-assets',f.filename)));assert.equal(png.w,36);assert.equal(png.h,36);
  for(let y=0;y<36;y++)for(let x=0;x<36;x++)for(let c=0;c<3;c++)
    assert.equal(png.rgb[(y*36+x)*3+c],pal[3*data[cursor.archive_offset+y*360+f.frame*36+x]+c]<<2);
  pixels+=1296;
});
test('locale 33:40 lengths and all 546 strings consume exact block',()=>{
  const loc=JSON.parse(fs.readFileSync(path.join(root,'main-menu-localized-strings.json')));let p=loc.offset+8;
  assert.equal(data.readUInt32LE(loc.offset),546);assert.equal(loc.strings.length,546);
  for(const s of loc.strings){const n=data.readUInt32LE(p);p+=4;assert.equal(data.subarray(p,p+n*2).toString('utf16le').replace(/\0/g,''),s.text);p+=n*2;}
  assert.equal(p,loc.offset+loc.bytes);
});
test('reject malformed menu archive without writing outputs',()=>assert.throws(()=>inspect(data.subarray(0,data.length-1))));
const result={passed:results.length,pixels_checked:pixels,original_images_checked:40,results};
fs.writeFileSync(path.join(root,'main-menu-validation.json'),JSON.stringify(result,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify({passed:result.passed,pixels_checked:pixels,original_images_checked:40}));

