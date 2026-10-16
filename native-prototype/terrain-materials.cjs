'use strict';
// Reconstructed terrain edge rules. See docs/TERRAIN-BLENDING.md for REA evidence.
const assert=require('assert');
const straight=n=>n===2||n===5;
function adjacent(a,b){a>>=2;b>>=2;return Math.abs(a-b)===1&&Math.max(a,b)<=4||a===5&&b===0||a===0&&b===5;}
function uniqueJoin(a,b,ring){
 a>>=2;b>>=2;const c=ring.map(v=>v>>2);
 if(c[1]===a&&c[2]===b||c[3]===a&&c[4]===b)return -1;
 const matches=[0,2,4].filter(i=>c[i]===a&&c[i+1]===b);
 return matches.length===1?matches[0]:-1;
}
class Random {
 constructor(seed=0){this.state=seed>>>0;this.calls=0;}
 bit(){this.state=(Math.imul(this.state,0x41c64e6b)+0x3039)>>>0;this.calls++;return (this.state>>>16&0x7fff)%2;}
}
function changeNibble(s,key,high,delta){const shift=high?4:0;s[key]=(s[key]&~(15<<shift))|(((s[key]>>>shift)+delta&15)<<shift);}
function mark(s,which,high,reverse=false){
 const flags=which==='main'?'flags':which+'Flags',edge=which==='main'?'edge':which+'Edge';
 s[flags]|=high?16:1;const larger=s.a>s.b;
 const delta=high?(larger?2:1):(larger?1:2);changeNibble(s,edge,high,reverse?3-delta:delta);
}
function both(s,variant){s.a=(s.a+variant)&255;s.b=(s.b+variant)&255;mark(s,'main',false);mark(s,'main',true);}
function horizontalNext(s){
 if(!straight(s.nextEdge>>>4))return false;
 if(straight(s.nextEdge&15))mark(s,'next',false);
 return true;
}
function verticalNext(s){
 if(!straight(s.nextEdge&15))return true;
 if(!straight(s.nextEdge>>>4))return false;
 mark(s,'next',false,true);return true;
}
function verticalMain(s){
 if(!straight(s.edge&15))return false;
 if(!straight(s.edge>>>4))s.edge=((~s.edge&15)^((s.edge&240)-(s.a>s.b?17:1)))&255;
 return true;
}
function horizontalCorner(s){
 s.prevB=(s.prevB+2)&255;s.prevA=(s.prevA-1)&255;s.flags|=16;s.prevFlags=17;s.b=(s.b+3)&255;
 const larger=s.a>s.b;changeNibble(s,'prevEdge',false,larger?-1:-2);changeNibble(s,'edge',true,larger?2:1);
}
function verticalCorner(s){
 s.prevB=(s.prevB-2)&255;s.prevA=(s.prevA+1)&255;s.flags|=1;s.prevFlags=17;s.a=(s.a+3)&255;
 const larger=s.a>s.b;s.prevEdge=((~s.prevEdge&15)^((s.prevEdge&240)-(larger?17:1)))&255;changeNibble(s,'edge',false,larger?1:2);
}
function chooseHorizontal(s,rng){
 s.flags=0;s.prevFlags=0;s.nextFlags=0;
 const low=straight(s.prevEdge&15),high=straight(s.prevEdge>>>4),code=s.prevDir*8+s.nextDir;
 switch(code){
 case 0:case 6:mark(s,'main',true);return true;
 case 4:if(horizontalNext(s)){both(s,1);return true;}break;
 case 16:
  if(low){if(!high){both(s,2);return true;}mark(s,'prev',false);mark(s,'main',true);return true;}
  if(high){mark(s,'main',true);return true;}break;
 case 20:
  if(!low&&high&&horizontalNext(s)){both(s,1);return true;}
  if(low&&horizontalNext(s)){if(high)mark(s,'prev',true);mark(s,'main',false);return true;}break;
 case 22:
  if(low){if(high){if(rng.bit())mark(s,'prev',true);else{mark(s,'prev',false);mark(s,'main',true);return true;}}mark(s,'main',false);return true;}
  if(high){mark(s,'main',true);return true;}break;
 case 32:
  if(!low){if(high)both(s,2);else horizontalCorner(s);return true;}
  if(high){mark(s,'prev',false);both(s,2);return true;}break;
 case 36:
  if(!low&&horizontalNext(s)){mark(s,'main',false);return true;}
  if(low&&high&&horizontalNext(s)){mark(s,'prev',false);mark(s,'main',false);return true;}break;
 case 38:
  if(!low){mark(s,'main',false);return true;}
  if(high){mark(s,'prev',false);mark(s,'main',false);return true;}break;
 }
 return false;
}
function chooseVertical(s,rng){
 s.flags=0;s.prevFlags=0;s.nextFlags=0;
 const low=straight(s.prevEdge&15),high=straight(s.prevEdge>>>4),code=s.prevDir*8+s.nextDir;
 const guards=()=>verticalNext(s)&&verticalMain(s);
 switch(code){
 case 16:
  if(!low&&high)return false;
  if(low&&high)mark(s,'prev',true);mark(s,'main',true);return true;
 case 18:
  if(!low&&high)return false;
  if(guards()){if(low&&high)mark(s,'prev',true);mark(s,'main',true);return true;}break;
 case 22:
  if(low){if(high)mark(s,'prev',true);both(s,1);return true;}
  if(!high){verticalCorner(s);return true;}break;
 case 32:
  if(!low){if(high){mark(s,'main',true);return true;}return false;}
  if(high){if(!rng.bit()){mark(s,'prev',false);mark(s,'main',true);return true;}mark(s,'prev',true);}
  mark(s,'main',false);return true;
 case 48:case 54:mark(s,'main',false);return true;
 case 34:
  if(!low&&high&&guards()){mark(s,'main',true);return true;}
  if(low&&guards()){if(high){mark(s,'prev',false);mark(s,'main',true);}else both(s,2);return true;}break;
 case 38:
  if(!low){if(high){both(s,1);return true;}return false;}
  if(high)mark(s,'prev',true);mark(s,'main',false);return true;
 case 50:if(guards()){both(s,2);return true;}break;
 }
 return false;
}
function buildMaterials(t,thresholds,{blend=true,seed=0}={}){
 const n=t.outer,m=t.inner;assert(n<=128&&m<=128&&thresholds.length===5);
 // A cell owns four fragment material bytes followed by two packed edge bytes.
 const cells=new Uint8Array(128*128*6),rng=new Random(seed),stats={eligible:0,applied:0,rejected:0,changedQuadrants:0,randomCalls:0};
 const cell=(x,y)=>{assert(x>=0&&x<128&&y>=0&&y<128,'Material cell outside original 128-cell grid');return (x*128+y)*6;};
 const ref=(x,y,q)=>[x,y,q];
 const value=r=>cells[cell(r[0],r[1])+r[2]]&31;
 const nibble=r=>{const p=cell(r[0],r[1])+4+(r[2]>>1);return cells[p]>>((r[2]&1)*4)&15;};
 const put=(r,v,nib)=>{const p=cell(r[0],r[1]),shift=(r[2]&1)*4,e=p+4+(r[2]>>1);cells[p+r[2]]=(cells[p+r[2]]&224)|(v&31);cells[e]=(cells[e]&~(15<<shift))|((nib&15)<<shift);};
 for(let x=0;x<n-1;x++)for(let y=0;y<m-1;y++){
  const p=cell(x,y),q=x*m+y,average=(t.heights[q]+t.heights[q+1]+t.heights[q+m]+t.heights[q+m+1])>>2;
  let category=0;for(let k=0;k<5;k++)if(average>=thresholds[k])category=k;
  cells.fill(category*4,p,p+4);cells[p+4]=cells[p+5]=category===4?0x55:0x22;
 }
 const base=Buffer.from(cells);
 function process(x,y,vertical){
  const r=vertical?[ref(x,y-1,3),ref(x,y,1)]:[ref(x,y,0),ref(x-1,y,2)];
  const a=value(r[0]),b=value(r[1]);if(!adjacent(a,b))return;stats.eligible++;
  const before=vertical?
   [ref(x,y-1,0),ref(x-1,y-1,2),ref(x-1,y-1,3),ref(x-1,y,1),ref(x-1,y,2),ref(x,y,0)]:
   [ref(x,y,1),ref(x,y-1,3),ref(x,y-1,0),ref(x-1,y-1,2),ref(x-1,y-1,3),ref(x-1,y,1)];
  const after=vertical?
   [ref(x,y,2),ref(x+1,y,0),ref(x+1,y,1),ref(x+1,y-1,3),ref(x+1,y-1,0),ref(x,y-1,2)]:
   [ref(x-1,y,3),ref(x-1,y+1,1),ref(x-1,y+1,2),ref(x,y+1,0),ref(x,y+1,1),ref(x,y,3)];
  const pi=uniqueJoin(a,b,before.map(value)),ni=uniqueJoin(b,a,after.map(value));
  if(pi<0||ni<0){stats.rejected++;return;}
  const prev=before.slice(pi,pi+2),next=after.slice(ni,ni+2);
  const s={a,b,edge:nibble(r[0])|(nibble(r[1])<<4),flags:0,
   prevDir:pi+(vertical?2:0),prevA:value(prev[0]),prevB:value(prev[1]),prevEdge:nibble(prev[0])|(nibble(prev[1])<<4),prevFlags:0,
   nextDir:(ni+(vertical?6:4))%8,nextA:value(next[0]),nextB:value(next[1]),nextEdge:vertical?nibble(next[0])|(nibble(next[1])<<4):nibble(next[1])|(nibble(next[0])<<4),nextFlags:0};
  if(!(vertical?chooseVertical(s,rng):chooseHorizontal(s,rng))){stats.rejected++;return;}
  const apply=(refs,vals,edge,flags)=>{if((flags&15)===1)put(refs[0],vals[0],edge&15);if((flags&240)===16)put(refs[1],vals[1],edge>>4);};
  apply(r,[s.a,s.b],s.edge,s.flags);apply(prev,[s.prevA,s.prevB],s.prevEdge,s.prevFlags);
  if((s.nextFlags&15)===1){if(!vertical&&s.nextDir===4)put(next[1],s.nextB,s.nextEdge&15);if(vertical&&s.nextDir===2)put(next[0],s.nextA,s.nextEdge&15);}
  stats.applied++;
 }
 if(blend)for(let y=1;y<m-1;y++)for(let x=1;x<n-1;x++){process(x,y,false);process(x,y,true);}
 for(let i=0;i<cells.length;i++)if(i%6<4&&cells[i]!==base[i])stats.changedQuadrants++;
 stats.randomCalls=rng.calls;
 return {cells,base,stats,seed:seed>>>0,material:(x,y,q)=>value(ref(x,y,q)),edge:(x,y,q)=>nibble(ref(x,y,q))};
}
function tileSelection(material,edge){
 if(material&32)return null;
 const category=material>>2,variant=material&3;
 assert(category>=0&&category<=4&&edge>=2&&edge<=6,'Unsupported material/edge selector');
 const table=[[0,0,2,12,11],[3,1,5,12,10],[6,4,8,12,10],[9,7,11,12,10],[10,10,10,12,10]];
 return {tile:table[category][edge-2],variant};
}
module.exports={buildMaterials,tileSelection,adjacent,uniqueJoin,Random,chooseHorizontal,chooseVertical};
