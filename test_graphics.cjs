'use strict';
const fs=require('fs'),path=require('path'),zlib=require('zlib'),assert=require('assert');
const d=require('./decode_graphics.cjs'),root=__dirname,out=path.join(root,'graphics-decoded-final'),
  archive=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),results=[];
const test=(name,fn)=>{fn();results.push({name,passed:true});};
// Independent index traversal for reference slices; does not call the extractor.
function ref(group,item){
  const base=16+group*12,block=archive.readUInt32LE(base),count=archive.readUInt32LE(block);
  assert(item>=0&&item<count);let off=block+4+count*4;
  for(let j=0;j<item;j++)off+=archive.readUInt32LE(block+4+j*4);
  const size=archive.readUInt32LE(block+4+item*4);return {offset:off,bytes:archive.subarray(off,off+size)};
}
function bitCRC(b){let c=0xffffffff;for(const v of b){c^=v;for(let k=0;k<8;k++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (c^0xffffffff)>>>0;}
function readPNG(b){
  assert.equal(b.subarray(0,8).toString('hex'),'89504e470d0a1a0a');
  let p=8,width,height,idat=[],tags=[];
  while(p<b.length){const n=b.readUInt32BE(p),tag=b.toString('ascii',p+4,p+8),data=b.subarray(p+8,p+8+n);
    assert(p+n+12<=b.length);assert.equal(bitCRC(b.subarray(p+4,p+8+n)),b.readUInt32BE(p+8+n));tags.push(tag);
    if(tag==='IHDR'){width=data.readUInt32BE(0);height=data.readUInt32BE(4);assert.equal(data[8],8);assert.equal(data[9],2);assert(data.subarray(10).equals(Buffer.alloc(3)));}
    if(tag==='IDAT')idat.push(data);p+=n+12;
  }
  assert.deepEqual(tags,['IHDR','IDAT','IEND']);assert.equal(p,b.length);
  const scan=zlib.inflateSync(Buffer.concat(idat)),rgb=Buffer.alloc(width*height*3);
  assert.equal(scan.length,height*(1+width*3));
  for(let y=0;y<height;y++){assert.equal(scan[y*(1+width*3)],0);scan.copy(rgb,y*width*3,y*(1+width*3)+1,(y+1)*(1+width*3));}
  return {width,height,rgb};
}
const paletteSource=ref(29,0);
assert.equal(paletteSource.bytes.toString('ascii',217976,217980),'CPAL');
assert.equal(paletteSource.bytes.toString('ascii',217984,217988),'BODY');
const palette=paletteSource.bytes.subarray(217992,217992+768);
function expected(indices,pal){const out=Buffer.alloc(indices.length*3);for(let i=0;i<indices.length;i++)for(let c=0;c<3;c++)out[i*3+c]=pal[indices[i]*3+c]*4;return out;}
test('CRC32 known vector',()=>assert.equal(d.crc32(Buffer.from('123456789')),0xcbf43926));
test('PNG writer 2x2 orientation and channels',()=>{let rgb=Buffer.from([255,0,0,0,255,0,0,0,255,12,34,56]);let decoded=readPNG(d.png(2,2,rgb));assert.equal(decoded.width,2);assert.equal(decoded.height,2);assert(decoded.rgb.equals(rgb));});
test('six-bit conversion is shift, not full-range expansion',()=>{const p=Buffer.alloc(768);p[0]=1;p[1]=63;assert.equal(d.rgb6(p)[0],4);assert.equal(d.rgb6(p)[1],252);});
test('reject invalid palette length and components',()=>{assert.throws(()=>d.rgb6(Buffer.alloc(3)));assert.throws(()=>d.rgb6(Buffer.alloc(768,64)));});
let pixelCount=0;
const decoded=new Map();
for(const [g,i] of [[11,21],[11,22],[11,23],[11,24],[10,0],[10,1],[10,2]]){
  test('source-byte RGB equality '+g+':'+i,()=>{
    const r=ref(g,i),png=readPNG(fs.readFileSync(path.join(out,'resource_'+g+'_'+i+'.png')));
    assert.equal(png.width,256);assert.equal(png.height,g===11?256:64);
    assert(png.rgb.equals(expected(r.bytes,palette)));pixelCount+=png.width*png.height;decoded.set(g+':'+i,png);
  });
}
test('PANL source-byte RGB equality with separate FE palette',()=>{
  const p=ref(28,0),pal=ref(25,0).bytes;
  assert.equal(p.bytes.readUInt16BE(32),640);assert.equal(p.bytes.readUInt16BE(34),480);
  assert.equal(p.bytes.readUInt32BE(40),640*480);
  const png=readPNG(fs.readFileSync(path.join(out,'resource_28_0_base_panel.png')));
  assert.equal(png.width,640);assert.equal(png.height,480);
  assert(png.rgb.equals(expected(p.bytes.subarray(44,44+640*480),pal)));pixelCount+=640*480;
});
test('all four era CPAL palettes equal',()=>{
  for(const off of [217992,436740,655488,874236])
    assert(paletteSource.bytes.subarray(off,off+768).equals(palette));
});
test('contact sheet cells preserve every pixel',()=>{
  const manifest=JSON.parse(fs.readFileSync(path.join(out,'manifest.json'))),
    png=readPNG(fs.readFileSync(path.join(out,'texture_contact_sheet.png')));
  for(const cell of manifest.contact_cells){let src=decoded.get(cell.resource);
    for(let y=0;y<src.height;y++)assert(png.rgb.subarray(((cell.y+y)*png.width+cell.x)*3,((cell.y+y)*png.width+cell.x+cell.width)*3).equals(src.rgb.subarray(y*cell.width*3,(y+1)*cell.width*3)));
  }
});
test('all sampled CDAT chunk boundaries validated',()=>{
  const samples=JSON.parse(fs.readFileSync(path.join(out,'cdat-chunks.json')));
  for(const s of Object.values(samples)){const flat=d.flatten(s.chunks);assert(flat.length>0);assert.equal(s.chunks.length,1);for(const n of flat)assert(n.end_exclusive<=s.chunks[0].end_exclusive);}
});
test('reject truncated and out-of-bounds CDAT',()=>{
  assert.throws(()=>d.chunks(Buffer.from('FORM')));
  const bad=Buffer.from('464f524dffffffff43444154','hex');assert.throws(()=>d.chunks(bad));
});
test('reject other FORM types',()=>assert.throws(()=>d.chunks(Buffer.from('464f524d0000000454455354','hex'))));
test('reject invalid PNG dimensions and RGB span',()=>{assert.throws(()=>d.png(0,1,Buffer.alloc(0)));assert.throws(()=>d.png(1,1,Buffer.alloc(2)));});
test('reject existing output and do not overwrite',()=>assert.throws(()=>d.main(path.join(root,'game/data/tankdata.bin'),out)));
test('all output digests match saved provenance',()=>{
  const m=JSON.parse(fs.readFileSync(path.join(out,'manifest.json')));
  for(const item of m.outputs)assert.equal(d.sha(fs.readFileSync(path.join(out,item.filename))),item.png_sha256);
});
const result={runner:process.version,passed:results.length,source_pixels_checked:pixelCount,
  archive_sha256:d.sha(archive),palette_reference_absolute_offset:paletteSource.offset+217992,results};
fs.writeFileSync(path.join(root,'graphics-validation-tests.json'),JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify(result,null,2));

