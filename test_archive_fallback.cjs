const fs=require('fs'),path=require('path'),assert=require('assert');
const {parse,run}=require('./extract_tankdata_fallback.cjs');
const root=__dirname,source=path.join(root,'game/data/tankdata.bin'),b=fs.readFileSync(source);
const m=parse(b),results=[];
function test(name,fn){fn();results.push({name,passed:true});}
test('complete observed archive',()=>{assert.equal(m.group_count,37);assert.equal(m.level_count,40);assert.equal(m.entries.length,266);assert.equal(m.records.at(-1).end_exclusive,b.length);});
for(const [name,mutate] of [
 ['bad magic',x=>x[0]=0],
 ['bad index length',x=>x.writeUInt32LE(0,12)],
 ['out of bounds record',x=>x.writeUInt32LE(0xffffffff,16)],
 ['overlapping record',x=>x.writeUInt32LE(940,28)],
 ['wrong group payload sum',x=>x.writeUInt32LE(1,944)],
 ['oversized group count',x=>x.writeUInt32LE(51,940)],
 ['oversized group header count',x=>x.writeUInt32LE(38,4)]
])test('reject '+name,()=>{let c=Buffer.from(b);mutate(c);assert.throws(()=>parse(c));});
test('reject truncated header',()=>assert.throws(()=>parse(b.subarray(0,12))));
test('reject truncated payload',()=>assert.throws(()=>parse(b.subarray(0,b.length-1))));
test('reject trailing bytes',()=>assert.throws(()=>parse(Buffer.concat([b,Buffer.from([0])]))));
test('all extracted files byte-exact',()=>{let sample=JSON.parse(fs.readFileSync(path.join(root,'archive-samples/manifest.json')));assert.equal(sample.extraction.count,14);for(const e of sample.extraction.files)assert(fs.readFileSync(path.join(root,'archive-samples',e.filename)).equals(b.subarray(e.offset,e.offset+e.size)));});
test('refuse existing output',()=>assert.throws(()=>run(source,path.join(root,'archive-samples'))));
test('refuse output beside source',()=>assert.throws(()=>run(source,path.dirname(source))));
test('refuse unknown selector before creating output',()=>assert.throws(()=>run(source,path.join(root,'invalid-selector-output'),['999:0'])));
const report={runner:process.version,python_execution:'not available; Python implementation not executed',archive_sha256:m.archive_sha256,passed:results.length,results};
fs.writeFileSync(path.join(root,'archive-validation-tests.json'),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report,null,2));

