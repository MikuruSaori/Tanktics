'use strict';
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const {spawnSync}=require('node:child_process');
const source=path.resolve(__dirname,'..'),root=path.resolve(process.argv[2]);
const exe=path.resolve(process.argv[3]);
const expected='efb9650fa28756d04a8d6cbbbd6844c5ad6b32b4dfffb8af6672aa96e83d4d10';
if(crypto.createHash('sha256').update(fs.readFileSync(exe)).digest('hex')!==expected)throw Error('Original PE identity mismatch');
const mode=process.argv[4]||'grid';
const entries={grid:'4a26b0,4a5010',route:'4a3a70',kernel:'4a50b0,4a3dc0,4a44b0,4a4ae0,4a4c90,4a3c30,4a3ba0'};
if(!entries[mode])throw Error('Expected grid, route or kernel mode');
const evidence=path.join(root,'world-research/static-recomp-trial'),symbols=path.join(evidence,'symbols');
fs.mkdirSync(symbols,{recursive:true});
let functions='entry\tmin\tmax\tchunks\tthunk\tnoreturn\tcallconv\tname\n',count=0;
for(const line of fs.readFileSync(path.join(source,'functions.csv'),'utf8').split(/\r?\n/).slice(1)){
 const m=line.match(/^"(0x[0-9a-fA-F]+)","([^"]*)","([^"]*)","([^"]*)"/);
 if(!m||m[3]==='true')continue;
 functions+=[m[1],'','','',m[4]==='true'?'1':'','','',m[2]].join('\t')+'\n';count++;
}
fs.writeFileSync(path.join(symbols,'functions.tsv'),functions);
// These facets have NOT been exported from Ghidra. Empty input means unknown;
// it does not assert that the original program has no exports/switches.
fs.writeFileSync(path.join(symbols,'exports.tsv'),'address\tkind\tordinal\tname\n');
fs.writeFileSync(path.join(symbols,'jumptables.tsv'),'address\ttargets\n');
const manifest=path.join(evidence,'no-overrides.manifest');fs.writeFileSync(manifest,'');
const out=path.join(evidence,mode==='grid'?'lift-grid-init':mode==='route'?'lift-route':'lift-route-kernel');
const tool=path.join(root,'native-prototype/deps/static-recomp-trial/SwARc-lifter-build/recomp_lift.exe');
const result=spawnSync(tool,['--exe',exe,'--symbols',symbols,'--manifest',manifest,'--out',out,'--only',entries[mode]],{encoding:'utf8',windowsHide:true});
fs.writeFileSync(path.join(evidence,mode+'-lift.stdout'),result.stdout||'');
fs.writeFileSync(path.join(evidence,mode+'-lift.stderr'),result.stderr||'');
console.log(JSON.stringify({mode,entries:count,status:result.status,metadataCoverage:'function entries only; other symbol facets incomplete'}));
if(result.error)throw result.error;process.exitCode=result.status||0;
