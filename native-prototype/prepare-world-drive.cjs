'use strict';
const fs=require('fs'),path=require('path'),{driveFromArchive,driveTests}=require('./world-drive.cjs');
function prepareWorldDrive({write=true,quiet=false,selfTest=false}={}){
 const data=fs.readFileSync(path.join(__dirname,'../game/data/tankdata.bin')),tested=selfTest?driveTests(data):null,result=tested?tested.result:driveFromArchive(data);
 if(write)for(const folder of ['world-assets','bin/world-assets']){const out=path.join(__dirname,folder);fs.mkdirSync(out,{recursive:true});fs.writeFileSync(path.join(out,'training1-drive.bin'),result.bytes);fs.writeFileSync(path.join(out,'native-engine-info.bin'),result.engineBytes);}
 if(!quiet)console.log(JSON.stringify({driveTracks:result.tracks.length,enginePowers:result.enginePowers.length,nativeEngineRecords:result.engineInfo.records.length,nativeEngineBytes:result.engineBytes.length,weaponLoads:result.weaponLoads.length,bytes:result.bytes.length,...(tested?{checks:tested.checks}:{})}));return result;
}
if(require.main===module)prepareWorldDrive({selfTest:process.argv.includes('--self-test')});
module.exports={prepareWorldDrive};
