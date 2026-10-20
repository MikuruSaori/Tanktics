'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),g=require('../decode_graphics.cjs');
const {inspect,modelLocation}=require('./inspect-scene-models.cjs'),{offset}=require('../native-prototype/prepare-world.cjs'),{EXE_SHA}=require('./scene-sprites.cjs');
const names=['tracks','engine','weapon','radar'];
function componentCollision(bounds,kind){
 assert(bounds.length===6&&Number.isInteger(kind)&&kind>=0&&kind<=3,'Invalid component collision input');
 const collision=bounds.slice();if(kind!==3){for(const axis of [0,4]){collision[axis]=Math.max(collision[axis],-55705);collision[axis+1]=Math.min(collision[axis+1],55705);}if(kind===2){collision[2]*=.75;collision[3]*=.75;}}return collision;
}
// 0x46f1f0 counts the leading flat color102 faces; 0x46ac30 recolors that prefix.
// Radar constructor 0x488090 calls 0x46ac60(instance,0).
function instanceColors(model,color){
 assert(Number.isInteger(color)&&color>=0&&color<=255,'Invalid instance color');
 let count=0;while(count<model.faces.length&&model.faces[count].color===102&&!(model.faces[count].flags&2))count++;
 return {...model,faces:model.faces.map((face,i)=>i<count?{...face,color}:face)};
}
function componentModel(exe,kind,subtype,playerEra){
 assert.equal(g.sha(exe),EXE_SHA,'Unsupported executable');assert(Number.isInteger(kind)&&kind>=0&&kind<4&&Number.isInteger(subtype)&&subtype>=0,'Invalid component kind/subtype');
 if(kind===3){assert(Number.isInteger(playerEra)&&playerEra>=0&&playerEra<=4,'Radar requires recovered player era');return [60,199,337,475,566][playerEra];}
 const [address,count]=[[0x687000,25],[0x687038,14],[0x687070,80]][kind];assert(subtype<count,'Unsupported component subtype');const id=exe.readUInt16LE(offset(exe,address)+subtype*2);assert(id!==65535,'Unassigned component model');return id;
}
// Recovered 0x482fc0 scans 119 four-byte kind/subtype/era entries.
function componentEra(table,kind,subtype,players){
 assert.equal(table.length,0x1dc,'Invalid original era table');
 if(kind===3){assert(players[subtype],'Missing radar owner setup');return players[subtype].era;}
 for(let i=0;i<119;i++){const p=i*4;if(table[p]===kind&&table[p+1]===subtype)return table[p+2];}return 4;
}
function trainingComponents(data,exe){
 const inventory=inspect(data),scene=inventory.levels.find(l=>l.selector==='L:24');
 return scene.objects.map((o,index)=>{const modelId=componentModel(exe,o.kind,o.subtype,o.kind===3?0:undefined),location=modelLocation(modelId),model=inventory.banks.find(b=>b.selector===location.selector).models[location.index];
  const b=Buffer.from(o.orientationBytes,'hex');assert(b.readUInt32LE(0)===2&&b.readInt16LE(4)===0&&b.readInt16LE(8)===0,'Unsupported Training component orientation');
  const bounds=[0,1,2].flatMap(axis=>[Math.min(...model.vertices.map(v=>v[axis]))*256,Math.max(...model.vertices.map(v=>v[axis]))*256]);
  const collision=componentCollision(bounds,o.kind);
  // Training's seven records are Stoneage parts plus player0's Stoneage radar.
  assert(location.selector==='12:1','Unsupported Training component bank');
  return {...o,index,name:names[o.kind],modelId,location,gridPosition:o.position.map(v=>v/65536),yaw:b.readInt16LE(6)&4095,bounds,collision,era:0,owner:o.kind===3?o.subtype:-1,model};
 });
}
// Exact integer-coordinate sector3 branch of 0x4ae290; sample(31,0,table).
const cornerTypes=[0,1,2,3,4,5,6,7,8,0,1,2,3,4,5,6,7,8,0,1,2,3,4,5,6,7,8,2,8,4,6,0,7,3,0,0,2,1,8,5,4,0,6,3,5,7,1];
function integerGroundHeight(base,shape,lookup){assert(Number.isInteger(shape)&&shape>=0&&shape<cornerTypes.length,'Unsupported integer ground shape');assert(lookup.length===8,'Invalid corner lookup');const [add,table]=[[0,0],[1,8],[0,1],[-1,4],[-1,5],[1,7],[0,2],[0,3],[1,6]][cornerTypes[shape]];return Math.floor(((base+add)*32+(table?lookup[table-1]:0))*0x3144/32);}
function stackAllowed(lower,upper){
 if(!lower.length||lower.length>=10||upper.state&1||upper.attached)return false;
 const top=lower[lower.length-1];if(top.state&1||lower.some(p=>p.kind===3))return false;
 if(!(upper.era===5||lower.every(p=>p.era===5||p.era===upper.era)))return false;
 if(lower.length===1)return top.kind===0&&upper.kind===1||top.kind===1&&upper.kind===2;
 return upper.kind!==0&&!(top.kind===2&&upper.kind===1);
}
function stackOffsets(parts){assert(parts.length>0&&parts.length<=10,'Invalid component stack size');let y=0;return parts.map((p,i)=>{if(i)y+=parts[i-1].bounds[3]-p.bounds[2];return y;});}
function main(){const root=path.dirname(__dirname),objects=trainingComponents(fs.readFileSync(path.join(root,'game/data/tankdata.bin')),fs.readFileSync(path.join(root,'game/tanktics.exe'))).map(({model,...o})=>o),file=path.join(root,'native-prototype/world-research/tank-components.json');fs.writeFileSync(file,JSON.stringify({level:'L:24',objects,limitations:['Training-only player era and source transforms; no complete crane/physics simulation.','Stack helper recovers type/era/state/order constraints; collision contact geometry and full tank statistics remain separate.']},null,2)+'\n');console.log(JSON.stringify({objects:objects.length,models:objects.map(o=>o.modelId),report:'native-prototype/world-research/tank-components.json'}));}
if(require.main===module)main();module.exports={componentEra,componentModel,componentCollision,trainingComponents,integerGroundHeight,stackAllowed,stackOffsets,instanceColors};
