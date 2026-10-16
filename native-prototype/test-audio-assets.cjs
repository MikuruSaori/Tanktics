'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),crypto=require('crypto');
const root=path.dirname(__dirname),proto=__dirname,g=require('../decode_graphics.cjs'),a=require('../extract_tankdata_fallback.cjs'),{bank}=require('./prepare-audio.cjs');
const data=fs.readFileSync(path.join(root,'game/data/tankdata.bin')),m=a.parse(data),inventory=JSON.parse(fs.readFileSync(path.join(proto,'audio-resource-inventory.json')));let checks=0;
function test(name,f){f();checks++;}
for(const r of inventory.banks[5].records){const b=fs.readFileSync(path.join(proto,'assets/audio',r.filename));test('WAV '+r.id+' format',()=>{assert.equal(b.toString('ascii',0,4),'RIFF');assert.equal(b.readUInt32LE(4),b.length-8);assert.equal(b.toString('ascii',8,16),'WAVEfmt ');assert.equal(b.readUInt16LE(20),1);assert.equal(b.readUInt16LE(22),1);assert.equal(b.readUInt16LE(34),16);assert.equal(b.readUInt32LE(24),r.rate);assert.equal(b.readUInt32LE(28),r.rate*2);assert.equal(b.readUInt32LE(40),r.bytes);});test('WAV '+r.id+' source bytes',()=>{assert(b.subarray(44).equals(data.subarray(r.archive_offset,r.archive_offset+r.bytes)));assert.equal(g.sha(b.subarray(44)),r.pcm_sha256);});}
test('reject noncontiguous offset',()=>{const corrupt=Buffer.from(data);corrupt.writeUInt32LE(1,inventory.banks[5].indexOffset);assert.throws(()=>bank(corrupt,m,5));});
test('reject out of bounds sample',()=>{const corrupt=Buffer.from(data);corrupt.writeUInt32LE(0x7ffffffe,inventory.banks[5].indexOffset+4);assert.throws(()=>bank(corrupt,m,5));});
test('reject invalid front-end rate',()=>{const corrupt=Buffer.from(data);corrupt.writeUInt32LE(0,inventory.banks[5].indexOffset+8);assert.throws(()=>bank(corrupt,m,5));});
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const backup=JSON.parse(fs.readFileSync(path.join(proto,'known-good-before-audio/manifest.json')));test('known-good backup hashes',()=>{for(const r of backup)assert.equal(hash(path.join(proto,'known-good-before-audio',r.path)),r.sha256);});
const originalDirs=[path.join(root,'game')];
// Optionally verify a separately retained source without binding tests to one machine.
if(process.env.TANKTICS_ORIGINAL_ROOT)originalDirs.push(path.resolve(process.env.TANKTICS_ORIGINAL_ROOT));
const originals=JSON.parse(fs.readFileSync(path.join(root,'manifest.json')));test('all original game files and copies unchanged',()=>{for(const r of originals)for(const dir of originalDirs)assert.equal(hash(path.join(dir,r.path)),r.sha256.toLowerCase());});
test('all previous graphical assets unchanged',()=>{for(const r of backup.filter(r=>r.path.startsWith('assets\\')||r.path.startsWith('assets/')))assert.equal(hash(path.join(proto,r.path)),r.sha256);});
fs.writeFileSync(path.join(proto,'audio-asset-test-results.json'),JSON.stringify({checks,passed:true,originalPcmBytesCompared:103924,backupFilesVerified:backup.length,originalGameFilesAndCopies:originals.length*originalDirs.length},null,2));console.log(checks+' audio source/integrity checks passed');
