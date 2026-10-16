'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert'),archive=require('../extract_tankdata_fallback.cjs'),{bank,wav}=require('./prepare-audio.cjs');
function prepareWorldAudio({write=true,quiet=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),manifest=archive.parse(data);
 // Same pinned archive as the established menu extractor, without changing PCM.
 assert.equal(manifest.archive_sha256,'65e90b5f90706821a297b86010d70d7eabf01b66109f24f3026b83b275ca9f6f');
 const banks=Array.from({length:5},(_,id)=>bank(data,manifest,id));assert.deepEqual(banks.map(b=>b.records.length),[20,21,18,24,99]);const clips=[],chunks=[];let offset=0;
 for(let group=0;group<5;group++)for(const record of banks[group].records){assert(record.rate>=3000&&record.rate<=48000,'Unsupported world sound rate');const pcm=data.subarray(record.archive_offset,record.archive_offset+record.bytes);assert(wav(pcm,record.rate).subarray(44).equals(pcm),'WAV helper changed source PCM');clips.push({bank:group,id:record.id,rate:record.rate,offset,bytes:record.bytes,pcm_sha256:record.pcm_sha256});chunks.push(pcm);offset+=pcm.length;}
 const header=Buffer.alloc(20);header.write('TNWA');[1,5,clips.length,offset].forEach((n,i)=>header.writeUInt32LE(n,4+i*4));const records=Buffer.alloc(clips.length*24);clips.forEach((r,i)=>[r.bank,r.id,r.rate,r.offset,r.bytes,0].forEach((n,j)=>records.writeUInt32LE(n,i*24+j*4)));const bytes=Buffer.concat([header,records,...chunks]);
 const report={archive_sha256:manifest.archive_sha256,format:'Signed 16-bit little-endian mono PCM; unchanged source bytes',banks:banks.map((b,id)=>({id,count:b.records.length,dataResource:b.dataResource,indexResource:b.indexResource})),clips,bytes:bytes.length};
 if(write){const out=path.join(__dirname,'world-assets');fs.mkdirSync(out,{recursive:true});fs.writeFileSync(path.join(out,'training1-audio.bin'),bytes);fs.writeFileSync(path.join(out,'audio-manifest.json'),JSON.stringify(report,null,2)+'\n');}if(!quiet)console.log(JSON.stringify({worldAudioClips:clips.length,pcmBytes:offset,bytes:bytes.length}));return {bytes,clips,banks,report};
}
if(require.main===module)prepareWorldAudio();module.exports={prepareWorldAudio};
