// Execute actual generated original routines against explicit input fields.
// Unexpected guest transfers are fatal. No original call is replaced by success.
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
 throw std::runtime_error("Unresolved original jump "+std::to_string(va)+" -> "+std::to_string(target));
}
namespace gen {void f_004A26B0(Ctx&);void f_004A5010(Ctx&);}
}
int main(int argc,char** argv){try{
 if(argc!=3)throw std::runtime_error("Usage: grid-runner original.exe input.bin");
 std::ifstream file(argv[2],std::ios::binary);std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)),{});
 if(data.size()!=16+128*128*20+1000||std::memcmp(data.data(),"TNGI",4))throw std::runtime_error("Invalid explicit grid input");
 uint32_t version=0,n=0;std::memcpy(&version,data.data()+4,4);std::memcpy(&n,data.data()+8,4);
 if(version!=2||n<1||n>127)throw std::runtime_error("Invalid map dimensions");
 recomp::GuestMemory mem;if(!mem.Reserve())throw std::runtime_error("Guest arena reservation failed");
 recomp::PeImage image;std::string error;if(!image.Load(argv[1],mem,&error))throw std::runtime_error(error);
 if(!mem.Commit(0x1000000,0x20000,recomp::Prot::RW))throw std::runtime_error("Guest input/stack allocation failed");
 recomp::g_guest_base=mem.base();mem.write<uint32_t>(0x66ae88,0x1010000);
 mem.write<uint16_t>(0x1010000,uint16_t(n));mem.write<uint16_t>(0x1010002,uint16_t(n));
 std::memcpy(mem.ptr(0x5c9000),data.data()+16,128*128*16);
 // 4a5010 walks back from the final surface word of the 25th 40-byte
 // TRACKINFO record (0x559b00): 0x559b00-(24*40+24)=0x559728.
 std::memcpy(mem.ptr(0x559728),data.data()+16+128*128*20,1000);
 constexpr uint32_t sentinel=0xa5c37e19;
 for(int i=0;i<128*128;i++)mem.write<uint32_t>(0x5b0ef8+i*4,sentinel);
 auto call=[&](auto fn){recomp::Ctx c{};c.esp=0x100fff0;c.ebx=0x12345678;c.esi=0x23456789;c.edi=0x3456789a;c.ebp=0x456789ab;
  mem.write<uint32_t>(c.esp,0xfefefefe);fn(c);
  if(c.esp!=0x100fff4||c.ebx!=0x12345678||c.esi!=0x23456789||c.edi!=0x3456789a||c.ebp!=0x456789ab)
   throw std::runtime_error("Original stack/callee-saved register contract failed");};
 call(recomp::gen::f_004A5010);call(recomp::gen::f_004A26B0);
 unsigned differences=0,guardErrors=0;
 for(unsigned z=0;z<128;z++)for(unsigned x=0;x<128;x++){
  const uint32_t actual=mem.read<uint32_t>(0x5b0ef8+(z*128+x)*4);
  if(x>=n||z>=n){guardErrors+=actual!=sentinel;continue;}
  uint32_t expected=0;std::memcpy(&expected,data.data()+16+128*128*16+(z*128+x)*4,4);
  if(actual!=expected){if(differences<8)std::cout<<"difference x="<<x<<" z="<<z<<" original="<<actual<<" reconstructed="<<expected<<'\n';++differences;}
 }
 std::cout<<"dimension="<<n<<" compared="<<n*n<<" differences="<<differences<<" guardErrors="<<guardErrors<<" ABI=pass\n";
 return guardErrors?2:differences?1:0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 3;}}
