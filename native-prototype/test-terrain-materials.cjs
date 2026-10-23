'use strict';
const assert=require('assert'),fs=require('fs'),path=require('path');
const {buildMaterials,tileSelection,adjacent,uniqueJoin,Random}=require('./terrain-materials.cjs');
const {prepare,shapes,sourceOffsets}=require('./prepare-world.cjs');
let checks=0;function check(fn){fn();checks++;}
// A uniform surface must remain identical, regardless of its material/height.
for(const height of [0,6,8,12,16,24,31]){
 const t={outer:7,inner:7,heights:Array(49).fill(height)},m=buildMaterials(t,[0,6,12,16,24]);
 check(()=>assert(Buffer.from(m.cells).equals(m.base)));
 check(()=>assert.equal(m.stats.eligible,0));
}
check(()=>assert(adjacent(4,0)&&adjacent(0,4)&&adjacent(16,12)));
check(()=>assert(!adjacent(0,8)&&!adjacent(12,12)));
check(()=>assert.equal(uniqueJoin(0,4,[0,4,4,4,4,4]),0));
check(()=>assert.equal(uniqueJoin(0,4,[4,4,0,4,4,4]),2));
check(()=>assert.equal(uniqueJoin(0,4,[4,4,4,4,0,4]),4));
check(()=>assert.equal(uniqueJoin(0,4,[0,4,0,4,4,4]),-1,'Ambiguous branch is rejected'));
check(()=>assert.equal(uniqueJoin(0,4,[4,0,4,4,4,4]),-1,'Odd-position continuation is rejected'));
const rng=new Random(1);let referenceSeed=1n;
const referenceBits=Array.from({length:8},()=>{referenceSeed=(referenceSeed*0x41c64e6bn+12345n)&0xffffffffn;return Number(referenceSeed>>16n&1n);});
check(()=>assert.deepEqual(Array.from({length:8},()=>rng.bit()),referenceBits,'Original 32-bit wraparound checked with independent BigInt arithmetic'));
const old=prepare({blend:false,write:false,quiet:true}),world=prepare({write:false,quiet:true});
check(()=>assert.equal(old.report.imageSha256,'4124c8c4ef733842e0a0e47ea2485e012a12f1d9ef3e4165f68a9d7a126fda65','Unblended path reproduces accepted v0.3.0 pixels'));
check(()=>assert.deepEqual(world.t.heights,old.t.heights));
check(()=>assert(Buffer.from(world.codes).equals(Buffer.from(old.codes))));
check(()=>assert(world.palette.equals(old.palette)));
check(()=>assert.equal(world.report.writes,old.report.writes));
check(()=>assert.equal(world.report.coveredPixels,old.report.coveredPixels));
check(()=>assert.equal(world.materials.stats.eligible,384));
check(()=>assert.equal(world.materials.stats.applied,384));
check(()=>assert.equal(world.materials.stats.rejected,0));
check(()=>assert.equal(world.materials.stats.randomCalls,0,'First Training does not depend on unknown original RNG state'));
let selectors=0;const transitionPixels=new Uint8Array(world.pixels.length);
for(let x=0;x<62;x++)for(let y=0;y<62;y++)for(let q=0;q<4;q++){
 const s=tileSelection(world.materials.material(x,y,q),world.materials.edge(x,y,q)),fragment=shapes[world.codes[x*63+y]][q][0];
 assert(s&&s.tile<world.tiles.length);
 assert(s.variant*5184+sourceOffsets[fragment]+world.blitters[fragment].bytes<=world.tiles[s.tile].length,'Selected fragment stays inside original TILE payload');selectors++;
 if(world.materials.material(x,y,q)!==old.materials.material(x,y,q)||world.materials.edge(x,y,q)!==old.materials.edge(x,y,q)){
  const dy=shapes[world.codes[x*63+y]][q][1],px=(x-y-1)*24+62*24+48,py=(x+y)*12+(31-world.t.heights[x*63+y])*6+48;
  for(const p of world.blitters[fragment].points)transitionPixels[(py+dy+p.y)*world.report.width+px+p.x]=1;
 }
}
check(()=>assert.equal(selectors,15376));
let changed=0;for(let i=0;i<old.pixels.length;i++)if(old.pixels[i]!==world.pixels[i]){assert(transitionPixels[i],'Changed pixel outside a transition quadrant');changed++;}
check(()=>assert.equal(changed,25001,'Expected boundary-art changes only'));
check(()=>assert(changed>0&&changed<world.report.coveredPixels/10,'Only transition regions change'));
// Disabling transitions must be repeatable and leave the base world intact.
check(()=>assert.equal(prepare({blend:false,write:false,quiet:true}).report.imageSha256,old.report.imageSha256));
for(const seed of [1,0xffffffff]){
 const m=buildMaterials(world.t,[0,7,8,9,10],{seed});
 check(()=>assert(Buffer.from(m.cells).equals(Buffer.from(world.materials.cells))));
}
// Reported Stone Age shoreline wedges: these were uncovered black pixels.
const stoneage=prepare({level:'L:0',write:false,quiet:true});
for(const [x,y] of [[3518,834],[3518,858],[3518,882]])check(()=>assert.equal(stoneage.pixels[y*stoneage.report.width+x],9,'Original shoreline fragments cover the reported black wedge'));
check(()=>assert.equal(stoneage.report.imageSha256,'3568b190f079181d2d03e81ab7b2aad013a64fd3b16d08e6f38673cebf57cc07','Audited original47-shape Stone Age raster regression'));
fs.mkdirSync(path.join(__dirname,'world-assets'),{recursive:true});
const result={checks,quadrantSelectorsChecked:selectors,changedPixels:changed,blending:world.report.blending,baselineUnchanged:true,originalRuntimeComparison:false};
fs.writeFileSync(path.join(__dirname,'world-assets/terrain-material-validation.json'),JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify(result));
