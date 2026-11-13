'use strict';
const assert=require('assert');
const {modelLocation}=require('../scripts/inspect-scene-models.cjs');
// 48c840 zeroes the template then builds this word (confirmed from instructions;
// decompiler byte/word overlaps obscure the AH writes). 485600 copies it.
const entityTemplateFlags=0x40069c0f;
//4801a0 ->480560/4805b0/480600;43cc30 attaches base then intake.
function factoryModels(era){assert(Number.isInteger(era)&&era>=0&&era<4,'Unsupported original factory era');return {intake:[61,214,338,476][era],base:[62,215,339,477][era],satellite:[63,216,340,478][era]};}
//48c5b0 rotates (0,0,0x80000) with4b8110. Each product is exactly
//eight times an original fixed sine value, so4227b0 adds no rounding.
function factorySatellitePosition(x,z,yaw,sine){assert(sine.length>=5120,'Missing original factory sine table');const a=yaw&4095;return [x+8*sine[a],z+8*sine[a+1024]];}
//43c9f0 unions the four rotated axis endpoints, not the four box corners.
//4227b0 rounds the float argument to the nearest even integer.
function factoryWrapperHorizontalBounds(yaw,sine){assert(sine.length>=5120,'Missing original factory sine table');const a=yaw&4095,round=v=>{const f=Math.fround(v),n=Math.floor(f),d=f-n;return d===0.5?n+(n&1):Math.round(f);},s=round(0x3c000*sine[a]/65536),c=round(0x3c000*sine[a+1024]/65536),extent=Math.max(Math.abs(s),Math.abs(c));return [-extent,extent,-extent,extent];}
function componentRuntimeFlags(e){
 if(e.role===1)return e.flags>>>0; // 42fe60 applies saved loose-part flags.
 assert.equal(e.role,3);let flags=(entityTemplateFlags&0xfff9ffbf)|0x2080;
 flags=e.kind===3?flags&0xfffbffff:flags|0x2000000;
 return flags>>>0;
}
function pitchEnvelope(bounds,pitch){
 if(!(pitch&4095))return bounds.slice();const a=(pitch&4095)*Math.PI/2048,c=Math.cos(a),s=Math.sin(a),points=[];
 for(const y of [bounds[2],bounds[3]])for(const z of [bounds[4],bounds[5]])points.push([y*c-z*s,y*s+z*c]);
 return [bounds[0],bounds[1],Math.floor(Math.min(...points.map(p=>p[0]))),Math.ceil(Math.max(...points.map(p=>p[0]))),Math.floor(Math.min(...points.map(p=>p[1]))),Math.ceil(Math.max(...points.map(p=>p[1])))];
}
function sceneEnvelope(bounds,[pitch,yaw,roll]){
 if(!(pitch&4095)&&!(roll&4095))return bounds.slice();
 const trig=n=>(n&1023)?[Math.cos((n&4095)*Math.PI/2048),Math.sin((n&4095)*Math.PI/2048)]:[[1,0],[0,1],[-1,0],[0,-1]][(n&4095)/1024];
 const [cx,sx]=trig(pitch),[cy,sy]=trig(yaw),[cz,sz]=trig(roll),points=[];
 // Original mode2 is Rz*Rx*Ry. Transform all corners, then remove only
 // heading so the shared vertical OBB can conservatively enclose the tilt.
 for(const x of [bounds[0],bounds[1]])for(const y of [bounds[2],bounds[3]])for(const z of [bounds[4],bounds[5]]){const yx=x*cy+z*sy,yz=z*cy-x*sy,xy=y*cx-yz*sx,xz=y*sx+yz*cx,wx=yx*cz-xy*sz,wy=yx*sz+xy*cz;points.push([wx*cy-xz*sy,wy,wx*sy+xz*cy]);}
 return [0,1,2].flatMap(a=>[Math.floor(Math.min(...points.map(p=>p[a]))),Math.ceil(Math.max(...points.map(p=>p[a])))]);
}
function rollEnvelope(bounds,roll){
 if(!(roll&4095))return bounds.slice();const angle=(roll&4095)*Math.PI/2048,[c,s]=(roll&1023)?[Math.cos(angle),Math.sin(angle)]:[[1,0],[0,1],[-1,0],[0,-1]][(roll&4095)/1024],points=[];
 for(const x of [bounds[0],bounds[1]])for(const y of [bounds[2],bounds[3]])points.push([x*c-y*s,x*s+y*c]);
 return [Math.floor(Math.min(...points.map(p=>p[0]))),Math.ceil(Math.max(...points.map(p=>p[0]))),Math.floor(Math.min(...points.map(p=>p[1]))),Math.ceil(Math.max(...points.map(p=>p[1]))),bounds[4],bounds[5]];
}
// The retained scenery radius/canopy adapter is shared with Training. The grid
// query is recovered; canopy geometry and response remain portable approximations.
function sceneryContacts(instances){return instances.map(t=>({kind:4,gate:-1,position:[t.gridX*65536+32768,t.height,t.gridY*65536+32768],yaw:0,bounds:[-32768,32768,0,t.worldY+Math.trunc(2*(t.worldY-t.height)/3)-t.height,-32768,32768],flags:1,mass:65536}));}
function levelSceneContacts(source,inventory,mass,scenery,ground,sine){
 const obstacles=sceneryContacts(scenery.instances),bindings=scenery.instances.map(t=>[0,t.index,-1,t.modelId]),covered=[],classified=[];
 const bounds=id=>{const loc=modelLocation(id),model=inventory.banks.find(b=>b.selector===loc.selector).models[loc.index];return [0,1,2].flatMap(a=>[Math.min(...model.vertices.map(v=>v[a]))*256,Math.max(...model.vertices.map(v=>v[a]))*256]);};
 source.entities.forEach((e,entity)=>{
  //Saved437390 type50 already owns the genuine native projectile constructor.
  if(e.role===13&&e.kind===1&&e.subtype===50){assert(source.def.index===23&&e.reader==='0x437390'&&e.parent===-1&&e.state===1&&e.mode===2&&e.owner>=0&&e.owner<=5,'Unsupported native saved projectile identity');covered.push(entity);classified.push({entity,offset:e.offset,category:'projectile',policy:'native-loaded-projectile-constructor',nativeClass:1,type:50,portableObstacle:false});return;}
  //4374c0 owns native34 wrapper +35/36/37, constructed with actual shared
  //runtime poses/bounds. It must not acquire a guessed portable obstacle.
  if(e.role===14&&e.kind===34){assert(source.def.index===23&&e.reader==='0x4374c0'&&e.parent===-1&&e.modelId===-1,'Unsupported native finale source identity');covered.push(entity);classified.push({entity,offset:e.offset,category:'finale',policy:'native-compound-constructor',nativeClasses:[34,35,36,37],portableObstacle:false});return;}

  if(e.role===5){const models=factoryModels(e.subtype);assert(e.angles[0]===0&&e.angles[2]===0,'Unsupported factory rotation');const base=bounds(models.base),top=bounds(models.intake),side=bounds(models.satellite),[x,,z]=e.position,y=ground(x,z)-base[2],dy=base[3]-top[2],[minX,maxX,minZ,maxZ]=factoryWrapperHorizontalBounds(e.angles[1],sine);
   obstacles.push({kind:7,gate:-1,position:[x,y,z],yaw:e.angles[1]&4095,bounds:[minX,maxX,base[2],top[3]+dy,minZ,maxZ],flags:((entityTemplateFlags&0xbfff7fff)|0x240300)>>>0,mass:mass.readInt32LE(981*4)});bindings.push([1,entity,e.offset,models.base]);
   const [sx,sz]=factorySatellitePosition(x,z,e.angles[1],sine);
   obstacles.push({kind:7,gate:-1,position:[sx,ground(sx,sz)-side[2],sz],yaw:e.angles[1]&4095,bounds:[-65536,65536,side[2],2*65536,-65536,65536],flags:((entityTemplateFlags&0xbff37fff)|0x302300)>>>0,mass:mass.readInt32LE(models.satellite*4)});bindings.push([3,entity,e.offset,models.satellite]);covered.push(entity);classified.push({entity,offset:e.offset,category:'factory',policy:'anchored-wrapper-and-satellite'});return;
  }
  const rock=e.role===9&&e.subtype===0,sheep=e.role===9&&e.subtype===4,crate=e.role===10,sensor=e.role===11,receiver=e.role===6;if(!rock&&!sensor&&!sheep&&!crate&&!receiver)return;
  if(receiver){
   assert(e.angles[1]===0&&(!e.angles[0]||!e.angles[2]),'Unsupported receiver combined tilt');let model,box,flags;
   if(e.kind===0){model=[100,240,379,513][e.subtype];box=bounds(model);flags=entityTemplateFlags|0x4042300;assert(e.state===0||e.state===1,'Unsupported transmitter initial state');if(e.state){/*430990 ->4871a0/4874c0 ->486e30: final off-model span before deactivation playback.*/box=bounds(model+14);for(const axis of [0,2]){box[axis*2]=Math.max(box[axis*2],-55705);box[axis*2+1]=Math.min(box[axis*2+1],55705);}flags=(flags|0x80000000)&~0x200;}}
   else{assert.equal(e.kind,1);const ids=[[115,116,126],[255,256,266],[394,395,405],[528,529,539],[898,899,909]][e.subtype],boxes=ids.map(bounds),dy=boxes[0][3]-boxes[1][2];model=ids[0];box=[Math.min(...boxes.map(b=>b[0])),Math.max(...boxes.map(b=>b[1])),boxes[0][2],boxes[1][3]+dy,Math.min(...boxes.map(b=>b[4])),Math.max(...boxes.map(b=>b[5]))];flags=((entityTemplateFlags&0xbfff7fff)|0x242300|0x2000);assert.equal(e.state,1,'Unsupported compound receiver shield state');}
   // 488650 uses its children to build the wrapper box. Static vertical
   // enclosure of the saved single-axis tilt remains a conservative portable adapter.
   // Native receiver child contacts retain the full original applied matrix.
   obstacles.push({kind:7,gate:-1,position:e.position.slice(),yaw:0,bounds:e.angles[2]?rollEnvelope(box,e.angles[2]):pitchEnvelope(box,e.angles[0]),flags:(flags|0x4000000)>>>0,mass:mass.readInt32LE(model*4)});bindings.push([1,entity,e.offset,model]);covered.push(entity);classified.push({entity,offset:e.offset,category:'receiver',policy:'anchored-constructor-box'});return;
  }
  const model=rock?575:sheep?593:crate?691+e.subtype:[70,223,347,485,895][e.era],original=bounds(model);if(sensor)original[2]=0;
  // The shared narrow phase currently uses vertical boxes. Enclose the exact
  // roll-transformed constructor box rather than ignoring saved rock rotation.
  // This is an explicit conservative envelope, not original narrow-phase shape.
  const box=sceneEnvelope(original,e.angles);
  let flags=e.flags;if(crate)flags=entityTemplateFlags|0x80062880;
  if(sheep){assert([0,1,2,4].includes(e.state),'Unsupported sheep state');flags=(((entityTemplateFlags&0xfff9f7ff)|0x2080)&0xbff9dfbf)|0x4008902;if(e.state===4)flags|=0x60000;}
  obstacles.push({kind:rock?5:sensor?3:6,gate:-1,position:e.position.slice(),yaw:e.angles[1]&4095,bounds:box,flags:flags>>>0,mass:mass.readInt32LE(model*4)});
  bindings.push([1,entity,e.offset,model]);covered.push(entity);
  classified.push({entity,offset:e.offset,category:rock?'boulder':sheep?'sheep':crate?'crate':'switch',policy:sensor?'sensor':'anchored-constructor-box'});
 });
 const remainingGroups=[];
 for(const group of source.unresolved){if(group.reader==='0x437180'){
  for(const r of group.records){const b=Buffer.from(r.bytes,'hex'),yaw=b.readInt16LE(22)&4095,x=b.readInt32LE(4),z=b.readInt32LE(12);assert(b[28]<=3&&b.readInt16LE(20)===0&&b.readInt16LE(24)===0&&(yaw&1023)===0,'Unsupported gate constructor');const [ax,az]=[[1,0],[0,-1],[-1,0],[0,1]][yaw/1024],postModel=[68,221,345,483][b[28]],leafModel=[67,220,344,482][b[28]],post=bounds(postModel),height=ground(x,z),flags=((entityTemplateFlags&0xbfff57ff)|0x200304)>>>0;
   obstacles.push({kind:9,gate:-1,position:[x,height-post[2],z],yaw:0,bounds:[-Math.abs(ax)*2*65536,Math.abs(ax)*2*65536,post[2],post[3],-Math.abs(az)*65536,Math.abs(az)*65536],flags,mass:0x640000});bindings.push([2,r.offset,parseInt(group.reader,16),postModel]);
   for(const [model,sign] of [[leafModel-1,-1],[leafModel,1]]){const box=bounds(model),distance=203161*sign;obstacles.push({kind:9,gate:-1,position:[x+ax*distance,height-box[2],z+az*distance],yaw,bounds:box,flags:((entityTemplateFlags&0xbfff77ff)|0x202300)>>>0,mass:mass.readInt32LE(model*4)});bindings.push([2,r.offset,parseInt(group.reader,16),model]);}
   classified.push({reader:group.reader,offset:r.offset,category:'gate',policy:'closed-controller-and-leaves',nonSolidPostModels:[postModel,postModel+1]});
  }continue;
 }
 if(!['0x436f60','0x437230'].includes(group.reader)){remainingGroups.push(group);continue;}
  for(const r of group.records){const b=Buffer.from(r.bytes,'hex'),powerup=group.reader==='0x436f60',p=powerup?12:4,o=powerup?24:16,angles=[4,6,8].map(i=>b.readInt16LE(o+i));
   const models=[880,881,882,883,884,885,886,886,887,888,889,890],model=powerup?models[b[0]]:[64,217,341,479][b[28]]+(b[29]!==0?1:0);assert(powerup||b[28]<=3,'Unsupported panel era');assert(Number.isInteger(model));const box=bounds(model);if(!powerup){box[0]=box[4]=-0xf333;box[1]=box[5]=0xf333;}
   const flags=powerup?(entityTemplateFlags&0xfff7ff7f)|0x4a104:(entityTemplateFlags&0xbff77735)|0x302700;
   obstacles.push({kind:powerup?8:0,gate:-1,position:[0,1,2].map(i=>b.readInt32LE(p+i*4)),yaw:angles[1]&4095,bounds:sceneEnvelope(box,angles),flags:flags>>>0,mass:mass.readInt32LE(model*4)});
   // Type2 binds directly to an original reader/record offset. No visual
   // entity is fabricated to add contacts for not-yet-rendered source records.
   bindings.push([2,r.offset,parseInt(group.reader,16),model]);classified.push({reader:group.reader,offset:r.offset,category:powerup?'powerup':'panel',policy:powerup?'anchored-constructor-box':'static-constructor-box'});
  }
 }
 const unresolved=source.entities.map((e,index)=>({...e,index})).filter(e=>![1,2,3,4].includes(e.role)&&!covered.includes(e.index));
 const missing=unresolved.length+remainingGroups.reduce((n,g)=>n+g.count,0);
 return {obstacles,bindings,covered,classified,missing,unresolved:[...unresolved.map(e=>({entity:e.index,role:e.role,subtype:e.subtype,offset:e.offset})),...remainingGroups.map(g=>({reader:g.reader,count:g.count,offsets:g.records.map(r=>r.offset)}))]};
}
module.exports={factoryModels,factorySatellitePosition,factoryWrapperHorizontalBounds,sceneryContacts,levelSceneContacts,rollEnvelope,pitchEnvelope,sceneEnvelope,entityTemplateFlags,componentRuntimeFlags};
