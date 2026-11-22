// Execute the original flood/endpoint/trace kernel. Admission is an explicit
// input from the existing actor-aware policy; no original call is stubbed.
#include "runtime/guest_memory.h"
#include "win32/pe_image.h"
#include "x86/ctx.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>
namespace recomp {
uint8_t* g_guest_base=nullptr;
[[noreturn]] void BadJump(Ctx&,uint32_t va,uint32_t target){
 throw std::runtime_error("Unresolved original route jump "+std::to_string(va)+" -> "+std::to_string(target));
}
namespace gen {
void f_004A50B0(Ctx&);void f_004A4AE0(Ctx&);void f_004A4C90(Ctx&);
void f_004A3BA0(Ctx&);void f_004A3C30(Ctx&);void f_004A3DC0(Ctx&);void f_004A44B0(Ctx&);
}
}
int main(int argc,char** argv){try{
 if(argc!=3)throw std::runtime_error("Usage: route-runner original.exe input.bin");
 std::ifstream input(argv[2],std::ios::binary);std::vector<uint8_t> data((std::istreambuf_iterator<char>(input)),{});
 if(data.size()<64+128*128*5||std::memcmp(data.data(),"TRPI",4))throw std::runtime_error("Invalid route input");
 auto word=[&](size_t i){uint32_t v=0;std::memcpy(&v,data.data()+4+i*4,4);return v;};
 const auto version=word(0),n=word(1),expectedCount=word(10);const size_t header=version==2?80:64;const uint32_t avoid=version==2?word(17):0;
 if((version!=1&&version!=2)||n<3||n>127||expectedCount>512||avoid>64||data.size()!=header+128*128*5+avoid*2+expectedCount*2)
  throw std::runtime_error("Invalid route dimensions or node count");
 if(version==2&&(int32_t(word(15))<0||int32_t(word(16))<0||word(18)>5||word(2)<1||word(3)<1||word(2)>=n||word(3)>=n||word(4)>=n||word(5)>=n))throw std::runtime_error("Unsupported captured native range request");
 recomp::GuestMemory mem;if(!mem.Reserve())throw std::runtime_error("Guest reserve failed");
 recomp::PeImage image;std::string error;if(!image.Load(argv[1],mem,&error))throw std::runtime_error(error);
 if(!mem.Commit(0x1000000,0x40000,recomp::Prot::RW))throw std::runtime_error("Guest trial storage allocation failed");
 recomp::g_guest_base=mem.base();recomp::x87::g_softfloat_only=true;recomp::x87::run::g_enabled=false;
 constexpr uint32_t descriptor=0x1020000,valid=0x1021000,nodes=0x1032000;
 mem.write<uint32_t>(0x66ae88,0x1010000);mem.write<uint16_t>(0x1010000,uint16_t(n));mem.write<uint16_t>(0x1010002,uint16_t(n));
 std::memcpy(mem.ptr(0x5b0ef8),data.data()+header,128*128*4);
 for(unsigned i=0;i<128*128;i++)mem.write<int16_t>(0x5c0f08+i*2,data[header+128*128*4+i]?-1:-2);
 if(version==2){for(unsigned i=0;i<avoid;++i){const auto x=data[header+128*128*5+i*2],z=data[header+128*128*5+i*2+1];if(x>127||z>127)throw std::runtime_error("Invalid captured avoidance cell");mem.write<int16_t>(0x5c0f08+(z*128+x)*2,-2);}}
 mem.write<uint32_t>(descriptor+0x91,version==2?word(15):0);mem.write<uint32_t>(descriptor+0x95,version==2?word(16):0);
 mem.write<uint32_t>(0x609000,word(6));mem.write<uint32_t>(0x5c8f10,0x1030000);mem.write<uint32_t>(0x5c8f14,0x1031000);
 mem.write<uint32_t>(descriptor+0xc,nodes);
 for(int i=0;i<4;i++)mem.write<uint8_t>(descriptor+0x9d+i,uint8_t(word(2+i)));
 constexpr uint32_t guard=0xb7e2c149;
 for(auto at:{0x1030400u,0x1031400u,0x1032400u})mem.write<uint32_t>(at,guard);
 recomp::Ctx c{};recomp::x87::Init(c.fpu);recomp::x87::SetControlWord(c.fpu,0x027f);
 auto call=[&](auto fn,std::initializer_list<uint32_t> args){
  c.esp=0x1008000;c.ebx=0x12345678;c.esi=0x23456789;c.edi=0x3456789a;c.ebp=0x456789ab;
  mem.write<uint32_t>(c.esp,0xfefefefe);int i=1;for(auto arg:args)mem.write<uint32_t>(c.esp+4*i++,arg);
  fn(c);
  if(c.esp!=0x1008004||c.ebx!=0x12345678||c.esi!=0x23456789||c.edi!=0x3456789a||c.ebp!=0x456789ab||c.fpu.unmasked_fault)
   throw std::runtime_error("Original route ABI or floating-point exception contract failed");
  return c.eax;
 };
 call(recomp::gen::f_004A50B0,{});bool ready=false;unsigned status=2;
 if(call(recomp::gen::f_004A4AE0,{descriptor})&255){
  call(recomp::gen::f_004A4C90,{descriptor});
  call(recomp::gen::f_004A3BA0,{mem.read<uint8_t>(descriptor+0x9d),mem.read<uint8_t>(descriptor+0x9e),descriptor,0,valid});status=3;
  if(mem.read<uint8_t>(valid)){
   call(recomp::gen::f_004A3C30,{});
   const bool found=(call(recomp::gen::f_004A3DC0,{descriptor,valid})&255)!=0;status=mem.read<uint8_t>(valid)?1:3;if(found){ready=(call(recomp::gen::f_004A44B0,{descriptor})&255)!=0;status=ready?0:mem.read<uint16_t>(descriptor+0x99)>=512?4:5;}
  }
 }
 const auto count=mem.read<uint16_t>(descriptor+0x99);unsigned nodeDifferences=0,guardErrors=0;
 for(unsigned i=0;i<std::min<unsigned>(count,expectedCount);i++)
  if(mem.read<uint16_t>(nodes+i*2)!=(uint16_t(data[header+128*128*5+avoid*2+i*2])|(uint16_t(data[header+128*128*5+avoid*2+i*2+1])<<8)))++nodeDifferences;
 for(auto at:{0x1030400u,0x1031400u,0x1032400u})guardErrors+=mem.read<uint32_t>(at)!=guard;
 const bool endpoints=mem.read<uint8_t>(descriptor+0x9d)==word(11)&&mem.read<uint8_t>(descriptor+0x9e)==word(12)&&mem.read<uint8_t>(descriptor+0x9f)==word(13)&&mem.read<uint8_t>(descriptor+0xa0)==word(14);
 const auto seed=mem.read<uint32_t>(0x609000);const bool match=ready==bool(word(7))&&count==expectedCount&&!nodeDifferences&&endpoints&&seed==word(9)&&!guardErrors&&(version!=2||status==word(18));
 std::cout<<"ready="<<ready<<" referenceReady="<<word(7)<<" nodes="<<count<<" referenceNodes="<<expectedCount<<" nodeDifferences="<<nodeDifferences<<" endpoints="<<endpoints<<" seed="<<seed<<" referenceSeed="<<word(9)<<" status="<<status<<" referenceStatus="<<(version==2?int(word(18)):-1)<<" guardErrors="<<guardErrors<<" ABI=pass\n";
 return match?0:1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 3;}}
