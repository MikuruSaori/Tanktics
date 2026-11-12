'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),cp=require('child_process');
const {prepareGameplaySidebar,sidebarRecords,sidebarMiniatureStyle,encodeSidebarMiniatureStyle,encodeSidebarHealthLookup,validateSidebarSources}=require('./prepare-gameplay-sidebar.cjs');
const archive=require('../extract_tankdata_fallback.cjs');
let checks=0,sourcePixels=0,widgetZeros=0;const check=f=>{f();checks++;},actual=prepareGameplaySidebar({write:false,quiet:true});
const source=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),exe=fs.readFileSync(path.join(__dirname,'../game/tanktics.exe')),entry=archive.parse(source).entries.find(e=>e.selector==='0:0'),resource=source.subarray(entry.offset,entry.offset+entry.size);
// Independent pinned offsets, rectangles and source-state spans. Do not ask
// the preparer's chunk parser for expected pixels or widget coordinates.
const fixed=[[-1,0,0,168,480,92],[-2,168,0,472,8,80764],[-3,168,472,472,8,84572],[-4,632,8,8,464,88380]];
const widgets=[[0,109884],[1,110852],[2,111860],[3,112964],[4,113812],[5,114588],[57,115476],[12,117964],[13,134052],[23,143740],[18,143792],[19,144108],[17,145248],[15,146388],[6,149344],[21,152300],[20,152616],[47,153756],[46,154072],[16,155212],[45,158588],[51,161964],[50,162340],[49,163964],[56,166520],[52,169008],[53,170152],[54,171440],[55,172632],[24,173872],[25,178864],[26,183856],[27,187904]];
check(()=>assert.equal(actual.records.length,37));check(()=>assert.equal(actual.bytes.toString('ascii',0,4),'TNSB'));check(()=>assert.equal(actual.bytes.readUInt32LE(8),37));
//Independent original STON TBGC location and LOW-byte loader contract.
check(()=>assert.equal(resource.toString('ascii',226552,226556),'TBGC'));
check(()=>assert.equal(resource.toString('ascii',226560,226564),'DATA'));
check(()=>assert.equal(resource.readUInt32BE(226564),8));
check(()=>assert.deepEqual(actual.miniatureStyle,{shadowColor:resource[226569],offsetX:resource[226571],offsetY:resource[226573]}));
check(()=>assert.deepEqual(actual.miniatureStyle,{shadowColor:92,offsetX:5,offsetY:3}));
check(()=>assert.equal(actual.miniatureBytes.toString('ascii',0,4),'TNMS'));
check(()=>assert.deepEqual([4,8,12,16].map(q=>actual.miniatureBytes.readUInt32LE(q)),[1,92,5,3]));
{const altered=Buffer.from(resource);for(const at of [226568,226570,226572,226574,226575])altered[at]=255;check(()=>assert.deepEqual(sidebarMiniatureStyle(altered),actual.miniatureStyle));}
{const missing=Buffer.from(resource);missing.write('VOID',226552);check(()=>assert.throws(()=>sidebarMiniatureStyle(missing),/miniature style/));}
for(const field of ['shadowColor','offsetX','offsetY'])for(const invalid of [-1,256,NaN,1.5])check(()=>assert.throws(()=>encodeSidebarMiniatureStyle({...actual.miniatureStyle,[field]:invalid}),/style byte/));
for(const folder of ['world-assets','bin/world-assets'])check(()=>assert(fs.readFileSync(path.join(__dirname,folder,'training1-sidebar-miniature.bin')).equals(actual.miniatureBytes)));
//Independent PE-derived pinned raw offset for4194c0's byte lookups.
check(()=>assert.equal(actual.healthLookupBytes.length,272));check(()=>assert.equal(actual.healthLookupBytes.toString('ascii',0,4),'TNHC'));check(()=>assert.equal(actual.healthLookupBytes.readUInt32LE(4),1));
check(()=>assert(actual.healthLookupBytes.subarray(8).equals(exe.subarray(0xb3180,0xb3288))));
check(()=>assert.equal(actual.healthLookupBytes.subarray(8,40).toString('hex'),'3e6c7c4a93556ec1366672428a4e69c13e6c7c4a935569c1366672428a4e6ec1'));
for(let i=0;i<256;i++)check(()=>assert.deepEqual([actual.healthLookupBytes[8+i],actual.healthLookupBytes[16+i]],[exe[0xb3180+i],exe[0xb3188+i]]));
for(const folder of ['world-assets','bin/world-assets'])check(()=>assert(fs.readFileSync(path.join(__dirname,folder,'training1-sidebar-health-lookup.bin')).equals(actual.healthLookupBytes)));
{const changed=Buffer.from(exe);changed[0]^=1;check(()=>assert.throws(()=>encodeSidebarHealthLookup(changed),/executable identity/));}
const expected=[];
for(const [id,x,y,width,height,p] of fixed)expected.push({id,x,y,width,height,states:[resource.subarray(p,p+width*height)]});
for(const [id,p] of widgets){
 const data=p+16,x=resource.readUInt16BE(data+6),y=resource.readUInt16BE(data+8),width=resource.readUInt16BE(data+10),height=resource.readUInt16BE(data+12),states=[];check(()=>assert.equal(resource.readUInt16BE(data),id));
 if(id!==23){let q=p+40;for(let s=0;s<6;s++){check(()=>assert.equal(resource.toString('ascii',q,q+4),'BODY'));const n=resource.readUInt32BE(q+4);states.push(resource.subarray(q+8,q+8+(n?width*height:0)));q+=8+n;}}
 expected.push({id,x,y,width,height,states});
}
let p=16;for(const wanted of expected){const got=actual.records.find(r=>r.id===wanted.id);check(()=>assert.deepEqual([got.x,got.y,got.width,got.height],[wanted.x,wanted.y,wanted.width,wanted.height]));check(()=>assert.equal(got.states.length,wanted.states.length));const header=actual.bytes.subarray(p,p+28);check(()=>assert.deepEqual([4,8,12,16,20,24].map(q=>header.readInt32LE(q)),[wanted.id,wanted.x,wanted.y,wanted.width,wanted.height,wanted.states.length]));p+=28;
 for(let s=0;s<wanted.states.length;s++){const pixels=wanted.states[s],n=actual.bytes.readUInt32LE(p);p+=4;check(()=>assert.equal(n,pixels.length));check(()=>assert(actual.bytes.subarray(p,p+n).equals(pixels)));check(()=>assert(got.states[s].equals(pixels)));sourcePixels+=n;if(wanted.id>=0)for(const v of pixels)if(v===0)widgetZeros++;p+=n;}
}
check(()=>assert.equal(p,actual.bytes.length));
check(()=>assert.throws(()=>validateSidebarSources(Buffer.from([0]),exe),/archive identity/));check(()=>assert.throws(()=>validateSidebarSources(source,Buffer.from([0])),/executable identity/));
for(const malformed of [resource.subarray(0,64),Buffer.from(resource)]){if(malformed.length>64)malformed.writeUInt16BE(641,76);check(()=>assert.throws(()=>sidebarRecords(malformed)));}
check(()=>assert(fs.readFileSync(path.join(__dirname,'world-assets/training1-gameplay-sidebar.bin')).equals(actual.bytes)));
check(()=>assert(fs.readFileSync(path.join(__dirname,'bin/world-assets/training1-gameplay-sidebar.bin')).equals(actual.bytes)));
//The combined frontend no longer forwards the old standalone capture flag.
//Native pixel/composition regressions run through --world-self-test; retain
//the historical independent BMP comparison only for an explicit capture-capable
//executable, rather than silently opening the normal interactive menu.
// Pinned original era geometry and complete cache identities retain independent
// expectations for the additional interfaces, not recolored STON frames.
const eraGoldens=[
 [1,42,150,248,175,94,'7bb64b6ecadf02a3ef3569f0e92cc8acea09ee81dbebd36fe035d43575dbdb47'],
 [2,37,143,254,175,186,'c84b40f637db168cff69c68d916764983e26e7a470008525987734b0df15b230'],
 [3,37,143,249,185,133,'d957288f12de346e2d581174027a7a7806789ce896a0c6b4d32da42f1816f38a']
];
for(const [eraIndex,count,x,y,height,shadow,sha] of eraGoldens){
 const era=prepareGameplaySidebar({write:false,quiet:true,eraIndex}),fill=era.records.find(r=>r.id===17);
 check(()=>assert.deepEqual([era.records.length,fill.x,fill.y,fill.height,era.miniatureStyle.shadowColor],[count,x,y,height,shadow]));
 check(()=>assert.equal(require('../decode_graphics.cjs').sha(era.bytes),sha));
 check(()=>assert.deepEqual([era.bytes.readUInt32LE(4),era.bytes.readUInt32LE(12)],[2,eraIndex]));
 check(()=>assert(!era.records.find(r=>r.id===-1).states[0].equals(actual.records[0].states[0])));
}
check(()=>assert.throws(()=>prepareGameplaySidebar({write:false,quiet:true,eraIndex:4})));
//Independent source offsets for the four original BRDN strips in each era.
for(const [eraIndex,offsets] of [[0,[92124,97276,102428,106172]],[1,[318688,323840,328992,332736]],[2,[557752,562904,568056,571800]],[3,[788396,793548,798700,802444]]]){
 const art=prepareGameplaySidebar({write:false,quiet:true,eraIndex}),bytes=art.hiddenBorderBytes;check(()=>assert.equal(bytes.length,17744));check(()=>assert.equal(bytes.toString('ascii',0,4),'TNBR'));check(()=>assert.deepEqual([4,8,12].map(q=>bytes.readUInt32LE(q)),[1,eraIndex,4]));let at=16;
 for(let n=0;n<4;n++){const rectangle=[[0,0,640,8],[0,472,640,8],[0,8,8,464],[632,8,8,464]][n];check(()=>assert.deepEqual([0,4,8,12].map(q=>bytes.readUInt32LE(at+q)),rectangle));at+=16;const size=rectangle[2]*rectangle[3];check(()=>assert(bytes.subarray(at,at+size).equals(resource.subarray(offsets[n],offsets[n]+size))));at+=size;}check(()=>assert.equal(at,bytes.length));
}
const captureAt=process.argv.indexOf('--capture-executable');
if(captureAt<0){console.log(JSON.stringify({sidebarSourceChecks:checks,sourcePixels,widgetZeros,captures:0,records:37,bytes:actual.bytes.length,miniatureStyle:actual.miniatureStyle,nativePixelValidation:'--world-self-test'}));process.exit(0);}
assert(captureAt+1<process.argv.length,'Expected capture executable path');const captureExecutable=path.resolve(process.argv[captureAt+1]);
const out=path.join(__dirname,'world-research/sidebar-validation.bmp');fs.mkdirSync(path.dirname(out),{recursive:true});const run=cp.spawnSync(captureExecutable,['--capture-gameplay-sidebar',out],{encoding:'utf8',timeout:30000,windowsHide:true});check(()=>assert.equal(run.status,0,run.stderr||run.error?.message));
const bmp=fs.readFileSync(out),start=bmp.readUInt32LE(10),width=bmp.readInt32LE(18),height=bmp.readInt32LE(22),bpp=bmp.readUInt16LE(28),stride=Math.ceil(width*bpp/32)*4;check(()=>assert(width===640&&Math.abs(height)===480&&[24,32].includes(bpp)));check(()=>assert(start+stride*480<=bmp.length));
// Recompose source frame and the original idle widgets independently. -1
// means outside this bounded panel; world pixels are not covered by this test.
const indices=new Int16Array(640*480);indices.fill(-1);let comparedPixels=0;
for(const id of [-1,-2,-3,-4,0,1,2,3,4,5,12,16,6,49,51]){const i=expected.find(r=>r.id===id);for(let y=0;y<i.height;y++)for(let x=0;x<i.width;x++){const v=i.states[0][y*i.width+x];if(id<0||v)indices[(i.y+y)*640+i.x+x]=v;}}
for(let y=0;y<480;y++)for(let x=0;x<640;x++){const index=indices[y*640+x];if(index<0)continue;const q=start+(height>0?479-y:y)*stride+x*(bpp/8);for(let c=0;c<3;c++)if(bmp[q+2-c]!==actual.palette[index*3+c])assert.fail(`Sidebar pixel${x},${y}, channel${c}: ${bmp[q+2-c]} != ${actual.palette[index*3+c]}`);comparedPixels++;}
checks++;console.log(JSON.stringify({sidebarChecks:checks,sourcePixels,widgetZeros,captures:1,comparedPixels,records:37,bytes:actual.bytes.length,minimap:'not implemented',health:'unbound'}));
