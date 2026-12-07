#pragma once
#include <array>
#include <algorithm>
#include <iterator>
#include <cstdint>
#include <cstddef>
#include <utility>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

// Active frontend 4146fb -> 42e090 / 4141ea -> 42df20, not legacy TANKSAVE.
// Each native campaign row is one preserved byte followed by a LE32 value.
struct NativeCampaignSave {
 static constexpr size_t bytes=72,slots=10,nameUnits=20;
 uint8_t difficulty=0,campaign=4;
 std::array<uint8_t,6> campaignBytes{{99,99,99,99,99,99}};
 std::array<uint32_t,6> progress{{0,0,0,0,8,0}};
 std::array<char16_t,nameUnits> name{};
 // Built-in completion modernization; native prefix/unlock counts stay intact.
 std::array<uint8_t,4> standardWins{},toughWins{};
 uint8_t completed(int era)const{return uint8_t(standardWins.at(era)|toughWins.at(era)|((1u<<std::min(6u,progress.at(era)))-1u));}
 int completionColor(int era,int level=-1)const{const unsigned mask=level<0?63u:1u<<level;return (toughWins.at(era)&mask)==mask?2:(completed(era)&mask)==mask?1:0;}
 std::vector<uint8_t> fileBytes()const{const auto prefix=encode();std::vector<uint8_t> out(prefix.begin(),prefix.end());if(std::any_of(standardWins.begin(),standardWins.end(),[](auto n){return n!=0;})||std::any_of(toughWins.begin(),toughWins.end(),[](auto n){return n!=0;})){const char magic[]="TTKDIFF1";out.insert(out.end(),magic,magic+8);out.insert(out.end(),standardWins.begin(),standardWins.end());out.insert(out.end(),toughWins.begin(),toughWins.end());}return out;}
 std::array<uint8_t,bytes> encode()const{
  std::array<uint8_t,bytes> out{};out[0]=difficulty;
  for(size_t i=0;i<progress.size();i++){out[1+i*5]=campaignBytes[i];for(size_t j=0;j<4;j++)out[2+i*5+j]=uint8_t(progress[i]>>(j*8));}
  out[31]=campaign;for(size_t i=0;i<name.size();i++){out[32+i*2]=uint8_t(name[i]);out[33+i*2]=uint8_t(uint16_t(name[i])>>8);}return out;
 }
 static bool decode(const std::vector<uint8_t>& data,NativeCampaignSave& out){
  if(data.size()<bytes)return false;NativeCampaignSave next;next.difficulty=data[0];next.campaign=data[31];
  for(size_t i=0;i<next.progress.size();i++){next.campaignBytes[i]=data[1+i*5];next.progress[i]=0;for(size_t j=0;j<4;j++)next.progress[i]|=uint32_t(data[2+i*5+j])<<(j*8);}
  for(size_t i=0;i<next.name.size();i++)next.name[i]=char16_t(uint16_t(data[32+i*2])|(uint16_t(data[33+i*2])<<8));if(data.size()>=bytes+8&&std::equal(data.begin()+bytes,data.begin()+bytes+8,"TTKDIFF1")){if(data.size()<bytes+16)return false;for(size_t i=0;i<4;i++){next.standardWins[i]=data[bytes+8+i]&63;next.toughWins[i]=data[bytes+12+i]&63;}}out=next;return true;
 }
 std::u16string label()const{size_t count=0;while(count<name.size()&&name[count])++count;return {name.data(),count};}
 // The native editor reserves its last UTF16 unit for the terminator/cursor.
 void label(const std::u16string& text){name.fill(0);for(size_t i=0;i<text.size()&&i+1<name.size();i++)name[i]=text[i];}
};

struct NativeCampaignSaveStore {
 std::filesystem::path directory;
 explicit NativeCampaignSaveStore(std::filesystem::path folder):directory(std::move(folder)){}
 std::filesystem::path path(int slot)const{return directory/("SAVE.00"+std::to_string(slot));}
 bool read(int slot,NativeCampaignSave& out)const{
  if(slot<0||slot>=int(NativeCampaignSave::slots))return false;std::ifstream file(path(slot),std::ios::binary);if(!file)return false;
  std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),{});return NativeCampaignSave::decode(data,out);
 }
 bool write(int slot,const NativeCampaignSave& record)const{
  if(slot<0||slot>=int(NativeCampaignSave::slots))return false;std::error_code error;std::filesystem::create_directories(directory,error);if(error)return false;
  std::ofstream file(path(slot),std::ios::binary|std::ios::trunc);if(!file)return false;const auto data=record.fileBytes();file.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));file.close();return bool(file);
 }
};
