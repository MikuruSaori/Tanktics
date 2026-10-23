'use strict';
const assert=require('assert');
// Version-14 Water.c readers 0x4457f0/0x445c00 and 0x436490/540/5f0.
function parseWater(b,t){
 let p=t.end+8;
 const need=n=>assert(p+n<=b.length,'Truncated water data');need(36);
 const start=p,groups=b.readUInt32LE(p),declaredRegions=b.readUInt32LE(p+4),declaredOutline=b.readUInt32LE(p+8),declaredCells=b.readUInt32LE(p+12);
 assert(groups<=255&&declaredRegions<=255&&declaredOutline<=65535&&declaredCells<=65535,'Invalid water counts');
 assert.equal(b[p+32],14,'Unsupported water version');p+=36;
 const regions=[];let outlineCount=0,cellCount=0;
 for(let group=0;group<groups;group++){
  for(let n=0;;n++){
   assert(n<=declaredRegions,'Missing water group sentinel');need(16);
   const offset=p,previous=b.readInt16LE(p),lines=b.readUInt16LE(p+2),cells=b.readUInt16LE(p+4),height=b[p+6],bounds=Array.from(b.subarray(p+8,p+12)),type=b[p+12];p+=16;
   if(!lines)break;
   assert(regions.length<declaredRegions&&outlineCount+lines<=declaredOutline&&cellCount+cells<=declaredCells,'Water counts exceed header');
   assert(height<=31&&bounds[0]<=bounds[1]&&bounds[2]<=bounds[3],'Invalid water height/bounds');need((lines+cells)*4);
   const points=Array.from({length:lines+cells},()=>{const x=b.readInt16LE(p),y=b.readInt16LE(p+2);p+=4;assert(x>=0&&x<t.outer&&y>=0&&y<t.inner,'Water point outside terrain');return {x,y};});
   regions.push({group,offset,previous,height,bounds,type,outline:points.slice(0,lines),cells:points.slice(lines)});outlineCount+=lines;cellCount+=cells;
  }
 }
 assert.equal(regions.length,declaredRegions,'Water region count mismatch');assert.equal(outlineCount,declaredOutline,'Water outline count mismatch');assert.equal(cellCount,declaredCells,'Water cell count mismatch');
 return {start,end:p,groups,regions,outlineCount,cellCount};
}
function direction(a,b){return {'-1,0':1,'-1,-1':2,'0,-1':3,'1,-1':4,'1,0':5,'1,1':6,'0,1':7,'-1,1':8}[[b.x-a.x,b.y-a.y].join(',')]||0;}
// 445c00 makes the first record each group's active head. Later records are
// linked alternate states, not simultaneously visible lower surfaces.
function initialWaterRegions(w){const seen=new Set();return w.regions.filter(r=>{assert(Number.isInteger(r.group)&&r.group>=0,'Invalid water group');if(seen.has(r.group))return false;seen.add(r.group);assert.equal(r.previous,-1,'Unsupported initial water sibling chain');return true;});}
function buildPolygons(w,t,{allStates=false,activeRegions=null}={}){
 const polygons=[];
 const active=new Set(allStates?w.regions:activeRegions||initialWaterRegions(w));
 for(let region=0;region<w.regions.length;region++){
  const r=w.regions[region];if(!active.has(r))continue;const map=new Uint8Array(t.outer*t.inner),at=(x,y)=>x*t.inner+y;
  const mark=(x,y,v,onlyEmpty=false)=>{if(x<0||y<0||x>=t.outer||y>=t.inner)return;const q=at(x,y);if(!onlyEmpty||!(map[q]&7))map[q]=(map[q]&8)|v;};
  // 0x445440: mark all quads adjacent to an interior water sample.
  for(const {x,y} of r.cells)for(const [dx,dy] of [[0,0],[-1,-1],[-1,0],[0,-1]])if(x+dx<t.outer-1&&y+dy<t.inner-1)mark(x+dx,y+dy,5);
  // 0x445550: directed shoreline edges choose clipped triangles.
  for(let i=0;i<r.outline.length;i++){
   const a=r.outline[i],b=r.outline[(i+1)%r.outline.length],d=direction(a,b);assert(d,'Non-adjacent water outline');map[at(b.x,b.y)]|=8;
   switch(d){case 1:mark(b.x,b.y-1,5,true);break;case 2:mark(b.x,b.y,2);break;case 3:mark(b.x,b.y,5,true);break;case 4:mark(b.x-1,b.y,4);break;case 5:mark(a.x,a.y,5,true);break;case 6:mark(a.x,a.y,1);break;case 7:mark(a.x-1,a.y,5,true);break;case 8:mark(a.x-1,a.y,3);break;}
  }
  const [xmin,xmax,ymin,ymax]=r.bounds;
  for(let y=ymin;y<=ymax;y++)for(let x=xmin;x<=xmax;x++){
   let shape=map[at(x,y)]&7;if(!shape)continue;let pins=shape===1||shape===2?0x50:shape===3||shape===4?0xa0:0;
   if(shape===1&&(x===0||y+1===t.inner-1))pins=0xd0;
   if(shape===2&&(x+1===t.outer-1||y===0))pins=0x70;
   if(shape===3&&(x===0||y===0))pins=0xb0;
   if(shape===4&&(x+1===t.outer-1||y+1===t.inner-1))pins=0xe0;
   if(shape===5){let count=0,last=0;for(const [i,dx,dy] of [[0,0,0],[1,1,0],[2,1,1],[3,0,1]])if(x+dx<t.outer&&y+dy<t.inner&&(map[at(x+dx,y+dy)]&8)){pins|=16<<i;count++;last=i;}
    if(count===1){shape=[3,2,4,1][last];polygons.push({x,y,height:r.height,shape,pins,region});polygons.push({x,y,height:r.height,shape:[4,1,3,2][last],pins:0,region});continue;}
   }
   polygons.push({x,y,height:r.height,shape,pins,region});
  }
 }
 return polygons;
}
function animationProfiles(bytes){
 const lines=bytes.toString('ascii').split('*')[0].trim().split(/\r?\n/);assert.equal(lines.length,12,'Unsupported water animation profiles');
 return lines.map(line=>{const values=line.slice(line.indexOf(',')+1).split(',').map(Number);assert(values.length===8&&values.every(Number.isFinite),'Invalid water animation profile');assert(values[4]>0&&values[4]<=20&&values[5]>0&&values[5]<=20,'Invalid water wave period');return values;});
}
function encodeWater(w,t,texture,profiles,{type=1,blend=null,activeRegions=null}={}){
 assert.equal(texture.length,16384,'Unsupported water texture');assert(Number.isInteger(type)&&type>=0&&type<=6&&w.regions.every(r=>r.type===type),'Unsupported water material');
 assert(type===3?blend&&blend.length===65536:!blend,'Unsupported water blend table');
 const polygons=buildPolygons(w,t,{activeRegions}),header=Buffer.alloc(32);header.write('TNWW');[4,polygons.length,w.regions.length,texture.length,t.outer,profiles.length,type].forEach((v,i)=>header.writeUInt32LE(v,4+i*4));
 const focus=Buffer.alloc(w.regions.length*8);w.regions.forEach((r,i)=>{const x=(r.bounds[0]+r.bounds[1])/2,y=(r.bounds[2]+r.bounds[3])/2;focus.writeUInt32LE(Math.round((x-y)*24+(t.inner-1)*24+48),i*8);focus.writeUInt32LE(Math.round((x+y+1)*12+(31-r.height)*6+48),i*8+4);});
 const records=Buffer.alloc(polygons.length*16);polygons.forEach((p,i)=>[p.x,p.y,p.height,p.shape|(p.pins<<8)].forEach((v,j)=>records.writeUInt32LE(v,i*16+j*4)));
 const waves=Buffer.alloc(profiles.length*32);profiles.forEach((p,i)=>p.forEach((v,j)=>waves.writeFloatLE(v,i*32+j*4)));
 const identity=Buffer.alloc(4+w.regions.length+polygons.length);assert(Number.isInteger(w.groups)&&w.groups>=1&&w.groups<=255,'Invalid water group count');identity.writeUInt32LE(w.groups);w.regions.forEach((r,i)=>{assert(Number.isInteger(r.group)&&r.group>=0&&r.group<w.groups,'Invalid water group identity');identity[4+i]=r.group;});polygons.forEach((p,i)=>identity[4+w.regions.length+i]=w.regions[p.region].group);
 return {bytes:Buffer.concat([header,focus,records,waves,texture,...(blend?[blend]:[]),identity]),polygons,focus:Array.from({length:w.regions.length},(_,i)=>[focus.readUInt32LE(i*8),focus.readUInt32LE(i*8+4)])};
}
// Texture precedes optional blend and pool metadata; it is not a file tail.
function textureBytes(bytes){assert(bytes.length>=32&&bytes.toString('ascii',0,4)==='TNWW','Invalid water texture header');const at=32+bytes.readUInt32LE(12)*8+bytes.readUInt32LE(8)*16+bytes.readUInt32LE(24)*32,length=bytes.readUInt32LE(16);assert(length===16384&&at+length<=bytes.length,'Invalid water texture extent');return bytes.subarray(at,at+length);}
function vertices(p,dimension,profiles,tick,type=1){
 // The separate 14-step rotation counter is absent from this ordinary UV path.
 const band=[2,3,4,5,6,7,10,11,12,13,14,15][tick%12],u=(p.x&1)*16+band*32,v=(p.y&1)*16+(band>=8?32:0);
 const interval=type===4?81:type===1?21:101,a=profiles[tick?Math.max(0,7-Math.floor((tick-1)/interval)):11],nx=a[4],ny=a[5];
 const sine=degrees=>Math.sin((Math.trunc(degrees*4096/360)&4095)*2*Math.PI/4096);
 const wave=(x,y)=>(Math.trunc(sine(a[0]+a[2]*tick+(nx-1-x%nx)*Math.trunc(360/ny))*a[6])+Math.trunc(sine(a[1]+a[3]*tick+(ny-1-y%ny)*Math.trunc(360/nx))*a[7]))>>1;
 const cx=(p.x-p.y)*24+(dimension-1)*24+48,cy=(p.x+p.y+1)*12+(31-p.height)*6+48;
 return [[0,-12,0,0,u,v],[24,0,1,0,u+15,v],[0,12,1,1,u+15,v+15],[-24,0,0,1,u,v+15]].map(([dx,dy,x,y,u,v],i)=>({x:cx+dx,y:cy+dy-((p.pins&(16<<i))?0:wave(p.x+x,p.y+y)),u,v}));
}
// Reference indexed rasterizer for fixed-tick comparisons against actual SDL captures.
function renderWater({pixels,width,camera,polygons,dimension,profiles,texture,tick=0,type=1,blend=null}){
 const view=Buffer.alloc(640*480);for(let y=0;y<480;y++)pixels.copy(view,y*640,(camera[1]+y)*width+camera[0],(camera[1]+y)*width+camera[0]+640);
 const changed=new Uint8Array(view.length),shapes=[[],[3,0,2],[1,2,0],[0,1,3],[2,3,1],[0,1,2,3]];
 const edge=(a,b,x,y)=>(b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x),top=(a,b)=>b.y<a.y||b.y===a.y&&b.x>a.x;
 function triangle(a,b,c){let area=edge(a,b,c.x,c.y);if(!area)return;if(area<0){[b,c]=[c,b];area=-area;}
  const x0=Math.max(0,Math.floor(Math.min(a.x,b.x,c.x))),x1=Math.min(639,Math.ceil(Math.max(a.x,b.x,c.x))),y0=Math.max(0,Math.floor(Math.min(a.y,b.y,c.y))),y1=Math.min(479,Math.ceil(Math.max(a.y,b.y,c.y)));
  for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++){
   const e=[edge(b,c,x+.5,y+.5),edge(c,a,x+.5,y+.5),edge(a,b,x+.5,y+.5)];if(e.some((v,i)=>v<0||v===0&&![top(b,c),top(c,a),top(a,b)][i]))continue;
   const u=Math.floor((e[0]*a.u+e[1]*b.u+e[2]*c.u)/area),v=Math.floor((e[0]*a.v+e[1]*b.v+e[2]*c.v)/area),source=texture[(v&63)*256+(u&255)],at=y*640+x;view[at]=blend?blend[(source<<8)|view[at]]:source;changed[at]=1;
  }
 }
 for(const p of polygons){const v=vertices(p,dimension,profiles,tick,type).map(q=>({...q,x:q.x-camera[0],y:q.y-camera[1]})),s=shapes[p.shape];triangle(v[s[0]],v[s[1]],v[s[2]]);if(p.shape===5)triangle(v[0],v[2],v[3]);}
 return {view,changed};
}
module.exports={parseWater,direction,initialWaterRegions,buildPolygons,animationProfiles,encodeWater,textureBytes,vertices,renderWater};
