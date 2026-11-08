#pragma once
#include <array>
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
 std::array<uint8_t,bytes> encode()const{
  std::array<uint8_t,bytes> out{};out[0]=difficulty;
  for(size_t i=0;i<progress.size();i++){out[1+i*5]=campaignBytes[i];for(size_t j=0;j<4;j++)out[2+i*5+j]=uint8_t(progress[i]>>(j*8));}
  out[31]=campaign;for(size_t i=0;i<name.size();i++){out[32+i*2]=uint8_t(name[i]);out[33+i*2]=uint8_t(uint16_t(name[i])>>8);}return out;
 }
 static bool decode(const std::vector<uint8_t>& data,NativeCampaignSave& out){
  if(data.size()<bytes)return false;NativeCampaignSave next;next.difficulty=data[0];next.campaign=data[31];
  for(size_t i=0;i<next.progress.size();i++){next.campaignBytes[i]=data[1+i*5];next.progress[i]=0;for(size_t j=0;j<4;j++)next.progress[i]|=uint32_t(data[2+i*5+j])<<(j*8);}
  for(size_t i=0;i<next.name.size();i++)next.name[i]=char16_t(uint16_t(data[32+i*2])|(uint16_t(data[33+i*2])<<8));out=next;return true;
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
  std::vector<uint8_t> data(NativeCampaignSave::bytes);if(!file.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size())))return false;return NativeCampaignSave::decode(data,out);
 }
 bool write(int slot,const NativeCampaignSave& record)const{
  if(slot<0||slot>=int(NativeCampaignSave::slots))return false;std::error_code error;std::filesystem::create_directories(directory,error);if(error)return false;
  std::ofstream file(path(slot),std::ios::binary|std::ios::trunc);if(!file)return false;const auto data=record.encode();file.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));file.close();return bool(file);
 }
};
