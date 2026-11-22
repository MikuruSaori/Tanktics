#pragma once
#include "world-actor-ledger.h"
// Original type20 private+4 is armed by magnet selection/carrying, not spawn.
//40c990/430350 private bytes:flags0,remaining1..2,subtype3,armed4.
//The body is an optional view of the same original actor,not a new private owner.
// Approved modernization state: valid only during an explicit magnet drop,
// cleared on selection or the first non-tank landing; original byte4 is unchanged.
struct PowerupRuntime {bool magnetDropPending=false;int piece=-1;uint8_t armed=0;WorldActorLedger::Handle actor;bool nativeKnown=false;uint8_t flags=0,subtype=0;uint16_t remaining=0;PowerupRuntime(int body=-1,uint8_t ready=0):piece(body),armed(ready){} };
//40cf30: five allocation attempts; heading advances only after success.
struct NativePowerupDelivery {
 static constexpr int count=5,headingStep=0x333;static constexpr uint16_t life=12;
 static constexpr std::array<int32_t,3> velocity(){return {0,65536,8192};}
 static constexpr PartRotation increment(){return {{{{0xcccc,0,0}},{{0,0xcccc,0}},{{0,0,0xcccc}}}};}
};
// 40d0e0 restores model maxima for every member, including off-era components.
bool repairableAssembly(const Components& c,int group,bool allowSingleton=false){return group>=0&&group<int(c.stacks.size())&&c.stacks[group].size()>(allowSingleton?0u:1u)&&std::all_of(c.stacks[group].begin(),c.stacks[group].end(),[&](int id){const auto& p=c.pieces[id];return p.active&&p.entityType==0&&p.health.known&&p.health.maximum>0;});}
void repairAssemblyHealth(Components& c,int group){for(int id:c.stacks.at(group)){auto& h=c.pieces[id].health;h.value=h.maximum;}}
// 408c80: staged fixed XZ squares, integer square root, strict radius gates.
int powerupDistance(ContactVector delta){
 int x=0,z=0;const float dx=float(std::llround(delta.x*65536)),dz=float(std::llround(delta.z*65536));
 if(!CarrierInputFilter::integer(dx*dx/65536.0f,x)||!CarrierInputFilter::integer(dz*dz/65536.0f,z)||int64_t(x)+z>=INT32_MAX)return INT32_MAX;
 return int(std::sqrt(double(x+z)))*256;
}
