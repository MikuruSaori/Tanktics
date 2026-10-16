'use strict';
// Recover build-local text from a user-owned archive; do not vendor game text.
const assert=require('assert');
function readLocalization(data,manifest){const e=manifest.entries.find(e=>e.selector==='33:40');assert(e,'missing locale 33:40');const b=data.subarray(e.offset,e.offset+e.size);assert(b.length>=8);const count=b.readUInt32LE(0),bytes=b.readUInt32LE(4);assert.equal(count,546);assert.equal(bytes+8,b.length);let p=8;const strings=[];for(let id=0;id<count;id++){assert(p+4<=b.length);const units=b.readUInt32LE(p);p+=4;assert(p+units*2<=b.length);strings.push({id,code:'0x'+id.toString(16),text:b.subarray(p,p+units*2).toString('utf16le').replace(/\0/g,'')});p+=units*2;}assert.equal(p,b.length);return {resource:'33:40',offset:e.offset,bytes:e.size,count,strings};}
module.exports={readLocalization};
