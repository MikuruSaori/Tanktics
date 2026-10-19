'use strict';
const assert=require('assert');
const {modelLocation}=require('../scripts/inspect-scene-models.cjs');
function rollEnvelope(bounds,roll){
 if(!(roll&4095))return bounds.slice();const angle=(roll&4095)*Math.PI/2048,[c,s]=(roll&1023)?[Math.cos(angle),Math.sin(angle)]:[[1,0],[0,1],[-1,0],[0,-1]][(roll&4095)/1024],points=[];
 for(const x of [bounds[0],bounds[1]])for(const y of [bounds[2],bounds[3]])points.push([x*c-y*s,x*s+y*c]);
 return [Math.floor(Math.min(...points.map(p=>p[0]))),Math.ceil(Math.max(...points.map(p=>p[0]))),Math.floor(Math.min(...points.map(p=>p[1]))),Math.ceil(Math.max(...points.map(p=>p[1]))),bounds[4],bounds[5]];
}
// The retained scenery radius/canopy adapter is shared with Training. The grid
// query is recovered; canopy geometry and response remain portable approximations.
function sceneryContacts(instances){return instances.map(t=>({kind:4,gate:-1,position:[t.gridX*65536+32768,t.height,t.gridY*65536+32768],yaw:0,bounds:[-32768,32768,0,t.worldY+Math.trunc(2*(t.worldY-t.height)/3)-t.height,-32768,32768],flags:1,mass:65536}));}
function levelSceneContacts(source,inventory,mass,scenery){
 const obstacles=sceneryContacts(scenery.instances),bindings=scenery.instances.map(t=>[0,t.index,-1,t.modelId]),covered=[];
 const bounds=id=>{const loc=modelLocation(id),model=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];return [0,1,2].flatMap(a=>[Math.min(...model.vertices.map(v=>v[a]))*256,Math.max(...model.vertices.map(v=>v[a]))*256]);};
 source.entities.forEach((e,entity)=>{
  // 42ff50 copies boulder flags after488d40;4304f0 does the same for
  // switches. Sheep and crates use other flag paths and are not substituted.
  const rock=e.role===9&&e.subtype===0,sensor=e.role===11;if(!rock&&!sensor)return;
  assert(e.angles[0]===0&&(!e.angles[2]||e.angles[1]===0),'Unsupported combined scene contact tilt');
  const model=rock?575:70,original=bounds(model);if(sensor)original[2]=0;
  // The shared narrow phase currently uses vertical boxes. Enclose the exact
  // roll-transformed constructor box rather than ignoring saved rock rotation.
  // This is an explicit conservative envelope, not original narrow-phase shape.
  const box=rollEnvelope(original,e.angles[2]);
  obstacles.push({kind:rock?5:3,gate:-1,position:e.position.slice(),yaw:e.angles[1]&4095,bounds:box,flags:e.flags,mass:mass.readInt32LE(model*4)});
  bindings.push([1,entity,e.offset,model]);covered.push(entity);
 });
 const unresolved=source.entities.map((e,index)=>({...e,index})).filter(e=>![1,2,3,4].includes(e.role)&&!covered.includes(e.index));
 const missing=unresolved.length+source.unresolved.reduce((n,g)=>n+g.count,0);
 return {obstacles,bindings,covered,missing,unresolved:unresolved.map(e=>({entity:e.index,role:e.role,subtype:e.subtype,offset:e.offset}))};
}
module.exports={sceneryContacts,levelSceneContacts,rollEnvelope};
