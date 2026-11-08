#pragma once
#include <chrono>

inline void nativeCampaignSaveTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};NativeCampaignSave fresh;const auto initial=fresh.encode();
 check(initial.size()==72&&initial[0]==0&&initial[31]==4,"Native fresh save has exact length, standard difficulty and Training selection");
 for(size_t i=0;i<6;i++)check(initial[1+i*5]==99&&fresh.progress[i]==(i==4?8u:0u),"Native fresh five-byte campaign rows preserve source437980 defaults");
 NativeCampaignSave record;record.difficulty=1;record.campaign=3;record.campaignBytes={{1,2,3,4,5,6}};record.progress={{0x04030201u,6,0x80000000u,0xffffffffu,0x10101011u,0x01010101u}};record.label(u"A\u03a9");const auto encoded=record.encode();
 check(encoded[0]==1&&encoded[1]==1&&encoded[2]==1&&encoded[3]==2&&encoded[4]==3&&encoded[5]==4&&encoded[6]==2&&encoded[7]==6,"Native writer puts the preserved byte before each explicit little-endian progression word");
 check(encoded[31]==3&&encoded[32]==65&&encoded[33]==0&&encoded[34]==0xa9&&encoded[35]==3&&encoded[36]==0,"Native slot metadata ends at32 and its forty-byte name is UTF16LE");
 const std::vector<uint8_t> data(encoded.begin(),encoded.end());for(size_t size=0;size<72;size++){NativeCampaignSave unchanged;const auto before=unchanged.encode();check(!NativeCampaignSave::decode({data.begin(),data.begin()+size},unchanged)&&unchanged.encode()==before,"Truncated slot cannot partially mutate loaded campaign state");}
 NativeCampaignSave decoded;check(NativeCampaignSave::decode(data,decoded)&&decoded.encode()==encoded&&decoded.label()==u"A\u03a9","All native fields and high progression bits survive an exact byte-level decode");
 auto extended=data;extended.push_back(0xff);check(NativeCampaignSave::decode(extended,decoded)&&decoded.encode()==encoded,"Native fixed-field reader ignores trailing bytes rather than inventing a version header");
 record.label(std::u16string(25,u'W'));check(record.label()==std::u16string(19,u'W')&&record.name[19]==0,"Native editor label capacity leaves a real UTF16 terminator");
 auto full=data;for(size_t i=0;i<20;i++){full[32+i*2]=uint8_t('A'+i);full[33+i*2]=0;}check(NativeCampaignSave::decode(full,decoded)&&decoded.label().size()==20,"Imported full-width native labels are bounded by the forty-byte field");
 namespace fs=std::filesystem;const auto folder=fs::temp_directory_path()/("tanktics-campaign-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));check(fs::create_directory(folder),"File regression owns a fresh temporary directory");
 struct Cleanup {fs::path folder;~Cleanup(){std::error_code error;for(int i=0;i<10;i++)fs::remove(folder/("SAVE.00"+std::to_string(i)),error);fs::remove(folder,error);}} cleanup{folder};NativeCampaignSaveStore store(folder);
 check(store.path(0).filename()=="SAVE.000"&&store.path(9).filename()=="SAVE.009","Native ten-slot filenames match actual active frontend paths");
 for(int slot=0;slot<10;slot++){NativeCampaignSave value;value.label(u"Campaign");value.campaign=uint8_t(slot%6);value.progress[0]=uint32_t(slot%7);check(store.write(slot,value)&&fs::file_size(store.path(slot))==72,"Actual slot write emits precisely72 bytes");NativeCampaignSave loaded;check(store.read(slot,loaded)&&loaded.encode()==value.encode(),"Each actual native slot independently restores its own fields");}
 check(!store.write(-1,record)&&!store.write(10,record)&&!store.read(-1,decoded)&&!store.read(10,decoded),"Only the original ten slot IDs can access the store");
 check(store.write(3,record)&&store.read(3,decoded)&&decoded.encode()==record.encode(),"An explicit slot overwrite replaces its complete native record");
 const auto before=decoded.encode();{std::ofstream bad(store.path(8),std::ios::binary|std::ios::trunc);bad.put('x');}check(!store.read(8,decoded)&&decoded.encode()==before,"A short file refuses before replacing live state");
 fs::remove(store.path(9));check(!store.read(9,decoded)&&decoded.encode()==before,"Missing slots leave the live campaign untouched");
 std::cout<<checks<<" original campaign save byte-layout, Unicode, slot and file checks passed\n";
}
