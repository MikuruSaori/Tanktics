'use strict';
const assert=require('assert');
// Fixed Training setup projection; mesh vectors are signed 8.8 coordinates.
// Affine triangle sampling and a per-object Z buffer are portable approximations.
const vertical=6*7.9289566e-05*65536;
function project([x,y,z],dimension=64){return {x:(x-z)*24+(dimension-1)*24+48,y:(x+z)*12+234-y*vertical,depth:(x+z)*156+y*128};}
function rotate([x,y,z],yaw){const angle=(yaw&4095)*Math.PI/2048,c=Math.cos(angle),s=Math.sin(angle);return [x*c+z*s,y,z*c-x*s];}
function meshImage(model,textures,position,yaw,dimension=64){
 assert(position.length===3&&position.every(Number.isFinite),'Invalid mesh position');assert(Number.isInteger(yaw),'Invalid mesh rotation');
 const vertices=model.vertices.map(v=>{const r=rotate(v.map(n=>n/256),yaw);return project(r.map((n,i)=>n+position[i]),dimension);});
 const x=Math.floor(Math.min(...vertices.map(v=>v.x))),y=Math.floor(Math.min(...vertices.map(v=>v.y))),width=Math.ceil(Math.max(...vertices.map(v=>v.x)))-x+1,height=Math.ceil(Math.max(...vertices.map(v=>v.y)))-y+1;
 assert(width>0&&width<=256&&height>0&&height<=256,'Unsupported idle mesh bounds');
 const pixels=Buffer.alloc(width*height),depth=new Float64Array(width*height).fill(-Infinity);
 const edge=(a,b,x,y)=>(b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
 function triangle(a,b,c,face){let area=edge(a,b,c.x,c.y);if(!area)return;if(area<0){[b,c]=[c,b];area=-area;}
  const texture=face.flags&2?textures[face.texturePage]:null;if(face.flags&2)assert(texture?.length===65536,'Missing idle texture');
  for(let py=Math.max(y,Math.floor(Math.min(a.y,b.y,c.y)));py<=Math.min(y+height-1,Math.ceil(Math.max(a.y,b.y,c.y)));py++)for(let px=Math.max(x,Math.floor(Math.min(a.x,b.x,c.x)));px<=Math.min(x+width-1,Math.ceil(Math.max(a.x,b.x,c.x)));px++){
   const weights=[edge(b,c,px+.5,py+.5),edge(c,a,px+.5,py+.5),edge(a,b,px+.5,py+.5)];if(weights.some(n=>n<0))continue;
   const k=(py-y)*width+px-x,z=(weights[0]*a.depth+weights[1]*b.depth+weights[2]*c.depth)/area;if(z<depth[k])continue;
   const u=Math.floor((weights[0]*a.u+weights[1]*b.u+weights[2]*c.u)/area)&255,v=Math.floor((weights[0]*a.v+weights[1]*b.v+weights[2]*c.v)/area)&255;
   pixels[k]=texture?texture[v*256+u]:face.color;depth[k]=z;
  }
 }
 for(const face of model.faces){assert(face.indices.length===3||face.indices.length===4,'Unsupported idle face');const v=face.indices.map((n,i)=>({...vertices[n],u:face.uv[i][0],v:face.uv[i][1]}));triangle(v[0],v[1],v[2],face);if(v.length===4)triangle(v[0],v[2],v[3],face);}
 const coverage=Buffer.from(Array.from(depth,d=>Number.isFinite(d)?1:0));
 return {x,y,width,height,pixels,coverage,depth:project(position,dimension).depth};
}
// 0x47f000: descriptor83 holds each of two frames for three updates.
// 0x446ed0: nominal minimum game-update interval is 49ms.
function switchBlinkFrame(elapsedMs){assert(Number.isFinite(elapsedMs)&&elapsedMs>=0,'Invalid switch animation time');return Math.floor(elapsedMs/(3*49))%2;}
module.exports={project,rotate,meshImage,switchBlinkFrame};
