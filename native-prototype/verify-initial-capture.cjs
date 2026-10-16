'use strict';
const fs=require('fs'),path=require('path'),zlib=require('zlib'),assert=require('assert');
const g=require('../decode_graphics.cjs'),root=__dirname;
const source=fs.readFileSync(path.join(root,'screenshots/verify_0.png'));
let p=8,w,h,bpp,compressed=[];
while(p<source.length){const n=source.readUInt32BE(p),tag=source.toString('ascii',p+4,p+8),b=source.subarray(p+8,p+8+n);if(tag==='IHDR'){w=b.readUInt32BE(0);h=b.readUInt32BE(4);assert.equal(b[8],8);assert([2,6].includes(b[9]));bpp=b[9]===6?4:3;assert.equal(b[12],0);}if(tag==='IDAT')compressed.push(b);p+=n+12;}
assert.equal(w,640);assert.equal(h,480);
const raw=zlib.inflateSync(Buffer.concat(compressed)),decoded=Buffer.alloc(w*h*bpp),stride=w*bpp;
function paeth(a,b,c){let p=a+b-c,pa=Math.abs(p-a),pb=Math.abs(p-b),pc=Math.abs(p-c);return pa<=pb&&pa<=pc?a:pb<=pc?b:c;}
for(let y=0;y<h;y++){const f=raw[y*(stride+1)];assert(f<=4);for(let x=0;x<stride;x++){let i=y*stride+x,a=x>=bpp?decoded[i-bpp]:0,b=y?decoded[i-stride]:0,c=y&&x>=bpp?decoded[i-stride-bpp]:0;decoded[i]=(raw[y*(stride+1)+1+x]+[0,a,b,Math.floor((a+b)/2),paeth(a,b,c)][f])&255;}}
const structure=JSON.parse(fs.readFileSync(path.join(root,'../main-menu-structure.json'))),expected=Buffer.from(fs.readFileSync(path.join(root,'assets/base.idx'))),pal=fs.readFileSync(path.join(root,'assets/palette.rgb'));
function blit(src,x,y,width,height){for(let yy=0;yy<height;yy++)for(let xx=0;xx<width;xx++){let v=src[yy*width+xx];if(v)expected[(y+yy)*640+x+xx]=v;}}
for(const id of structure.initial_draw_order){const d=structure.widgets.find(w=>w.id===id);blit(fs.readFileSync(path.join(root,`assets/widget_${id}_0.idx`)),d.x,d.y,d.width,d.height);}
blit(fs.readFileSync(path.join(root,'assets/cursor_0.idx')),320,240,36,36);
let mismatches=0;for(let i=0;i<w*h;i++)for(let c=0;c<3;c++)if(decoded[i*bpp+c]!==pal[expected[i]*3+c]){mismatches++;break;}
const result={capture:'screenshots/verify_0.png',pixelsCompared:w*h,mismatchedPixels:mismatches,expectedRGBSha256:g.sha(g.indexedRGB(expected,pal)),note:'Independent original indexed asset composition, recovered order, index-zero transparency and cursor; no help text in initial frame.'};
fs.writeFileSync(path.join(root,'initial-render-pixel-validation.json'),JSON.stringify(result,null,2));console.log(result);assert.equal(mismatches,0);
