#include "route-api.h"
#include "runtime/guest_memory.h"
#include "win32/pe_image.h"
#include "x86/ctx.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <mutex>
#include <stdexcept>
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
namespace recomp_trial {
namespace {
constexpr uint32_t descriptor=0x1020000,valid=0x1021000,nodes=0x1032000,guard=0xb7e2c149;
std::mutex mutex;
uint64_t queries=0;
struct Kernel {
 recomp::GuestMemory mem;recomp::Ctx context{};
 explicit Kernel(const char* imagePath){
  if(!mem.Reserve())throw std::runtime_error("Original route guest reserve failed");
  recomp::PeImage image;std::string error;
  if(!image.Load(imagePath,mem,&error))throw std::runtime_error(error);
  if(image.image_base!=0x400000||!mem.Commit(0x1000000,0x40000,recomp::Prot::RW))
   throw std::runtime_error("Unsupported original route image or guest storage");
  recomp::g_guest_base=mem.base();recomp::x87::g_softfloat_only=true;recomp::x87::run::g_enabled=false;
  recomp::x87::Init(context.fpu);recomp::x87::SetControlWord(context.fpu,0x027f);
  call(recomp::gen::f_004A50B0,{});
 }
 uint32_t call(void(*fn)(recomp::Ctx&),std::initializer_list<uint32_t> args){
  auto& c=context;c.esp=0x1008000;c.ebx=0x12345678;c.esi=0x23456789;c.edi=0x3456789a;c.ebp=0x456789ab;
  mem.write<uint32_t>(c.esp,0xfefefefe);int i=1;for(auto arg:args)mem.write<uint32_t>(c.esp+4*i++,arg);
  fn(c);
  if(c.esp!=0x1008004||c.ebx!=0x12345678||c.esi!=0x23456789||c.edi!=0x3456789a||c.ebp!=0x456789ab||c.fpu.unmasked_fault)
   throw std::runtime_error("Original route ABI or floating-point contract failed");
  return c.eax;
 }
 RouteResult solve(const RouteQuery& q){
  const auto n=q.dimension;
  if(!q.masks||n<3||n>127||q.start[0]<1||q.start[1]<1||q.start[0]>=n||q.start[1]>=n||q.goal[0]>=n||q.goal[1]>=n||q.avoidCount>64||q.minimumSquared<0||q.maximumSquared<0)
   throw std::runtime_error("Unsupported original route query");
  std::memset(mem.ptr(descriptor),0,0xa1);
  mem.write<uint32_t>(0x66ae88,0x1010000);mem.write<uint16_t>(0x1010000,uint16_t(n));mem.write<uint16_t>(0x1010002,uint16_t(n));
  std::memcpy(mem.ptr(0x5b0ef8),q.masks,128*128*4);
  for(unsigned i=0;i<128*128;i++)mem.write<int16_t>(0x5c0f08+i*2,q.admitted[i]?-1:-2);
  for(int i=0;i<q.avoidCount;i++){
   if(q.avoid[i][0]>127||q.avoid[i][1]>127)throw std::runtime_error("Invalid original avoidance cell");
   mem.write<int16_t>(0x5c0f08+(q.avoid[i][1]*128+q.avoid[i][0])*2,-2);
  }
  mem.write<uint32_t>(0x609000,q.seed);mem.write<uint32_t>(0x5c8f08,0);
  mem.write<uint32_t>(0x5c8f10,0x1030000);mem.write<uint32_t>(0x5c8f14,0x1031000);mem.write<uint32_t>(0x5c8f18,0);
  mem.write<uint32_t>(descriptor+0xc,nodes);mem.write<uint8_t>(valid,0);
  mem.write<uint32_t>(descriptor+0x91,uint32_t(q.minimumSquared));mem.write<uint32_t>(descriptor+0x95,uint32_t(q.maximumSquared));
  mem.write<uint8_t>(descriptor+0x9d,q.start[0]);mem.write<uint8_t>(descriptor+0x9e,q.start[1]);
  mem.write<uint8_t>(descriptor+0x9f,q.goal[0]);mem.write<uint8_t>(descriptor+0xa0,q.goal[1]);
  for(auto at:{0x1030400u,0x1031400u,0x1032400u})mem.write<uint32_t>(at,guard);
  RouteResult out;out.status=RouteStatus::EndpointsBlocked;
  if(call(recomp::gen::f_004A4AE0,{descriptor})&255){
   call(recomp::gen::f_004A4C90,{descriptor});
   call(recomp::gen::f_004A3BA0,{mem.read<uint8_t>(descriptor+0x9d),mem.read<uint8_t>(descriptor+0x9e),descriptor,0,valid});
   out.status=RouteStatus::FrontierCapacity;
   if(mem.read<uint8_t>(valid)){
    call(recomp::gen::f_004A3C30,{});
    const bool found=(call(recomp::gen::f_004A3DC0,{descriptor,valid})&255)!=0;
    out.status=mem.read<uint8_t>(valid)?RouteStatus::NoRoute:RouteStatus::FrontierCapacity;
    if(found){
     const bool traced=(call(recomp::gen::f_004A44B0,{descriptor})&255)!=0;
     out.status=traced?RouteStatus::Ready:mem.read<uint16_t>(descriptor+0x99)>=512?RouteStatus::PathCapacity:RouteStatus::TraceFailed;
    }
   }
  }
  out.count=mem.read<uint16_t>(descriptor+0x99);
  if(out.count>512)throw std::runtime_error("Original route node capacity exceeded");
  std::memcpy(out.nodes,mem.ptr(nodes),out.count*2);
  out.start[0]=mem.read<uint8_t>(descriptor+0x9d);out.start[1]=mem.read<uint8_t>(descriptor+0x9e);
  out.goal[0]=mem.read<uint8_t>(descriptor+0x9f);out.goal[1]=mem.read<uint8_t>(descriptor+0xa0);out.seed=mem.read<uint32_t>(0x609000);
  for(auto at:{0x1030400u,0x1031400u,0x1032400u})if(mem.read<uint32_t>(at)!=guard)throw std::runtime_error("Original route buffer guard changed");
  ++queries;return out;
 }
};
std::unique_ptr<Kernel> kernel;
}
bool solveRoute(const RouteQuery& q,RouteResult& out,const char* image,char* error,size_t size){
 std::lock_guard<std::mutex> lock(mutex);
 try{if(!kernel)kernel=std::make_unique<Kernel>(image);out=kernel->solve(q);return true;}
 catch(const std::exception& e){if(error&&size)std::snprintf(error,size,"%s",e.what());return false;}
}
uint64_t routeQueryCount(){std::lock_guard<std::mutex> lock(mutex);return queries;}
}
