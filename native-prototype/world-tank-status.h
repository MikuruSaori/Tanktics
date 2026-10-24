#pragma once
// Type2 private state. 485730 zeroes it; 485ab0 initializes rank through4b5060.
// Rendering/effect handles belong to their adapters.
struct TankStatus {
 uint8_t rank=0,kills=0,flags=0;uint16_t experience=0;
 std::array<uint16_t,3> remaining{}; // C5, C7, C9; status bits1,2,4.
 struct Update {int modelMode=-1;uint8_t expired=0;bool restoreComponentRate=false;};
 void setRank(uint8_t value){rank=value;kills=0;experience=0;}
 //48aa20/4b5090 starts100; native4b1a56..4b1a88 counts down only
 //while unowned, then clears rank/progress on the exact zero transition.
 void radarRemoved(){experience=100;}
 bool stepUnownedRank(bool owned){if(owned||int16_t(experience)<=0)return false;if(--experience)return false;setRank(0);return true;}
 bool promote(){if(rank>=5)return false;setRank(rank+1);return true;}
 bool demote(){if(!rank)return false;setRank(rank-1);return true;}
 // 4b51f0 increments the byte even at the cap; only equality with4 promotes.
 bool creditKill(){kills=uint8_t(kills+1);return kills==4&&promote();}
 // 4b5220: undo progress first; crossing zero demotes and leaves three kills.
 bool creditFriendlyKill(){if(kills){--kills;return false;}if(!demote())return false;kills=3;return true;}
 // 489ec0/489f10 reset nonzero rank when adding an engine or a weapon.
 void attached(int kind){if(rank&&(kind==1||kind==2))setRank(0);}
 bool apply(int subtype){
  const int slot=subtype==4?0:subtype==0?1:subtype==8?2:-1;if(slot<0)return false;
  flags|=uint8_t(1u<<slot);remaining[slot]=400;return true;
 }
 // 40d760 order is2,1,4, then cancellation8. A zero reached this tick
 // remains active until the next tick. Model-mode writes intentionally
 // preserve that order even when one effect expires over another.
 Update step(){
  Update out;
  for(int slot:{1,0,2}){const uint8_t bit=uint8_t(1u<<slot);if(!(flags&bit))continue;
   if(remaining[slot]){--remaining[slot];out.modelMode=slot==1?4:3;}
   else{flags&=uint8_t(~bit);out.expired|=bit;out.modelMode=0;out.restoreComponentRate|=slot==1;}
  }
  // 40d7a0 schedules bits2/4 expiry; it does not cancel bit1 or remove
  // other effects early in the current tick.
  if(flags&8){remaining[1]=remaining[2]=0;flags&=uint8_t(~0x18);out.modelMode=0;}
  return out;
 }
 // 4b5260/488360: any nonzero status byte affects newly created projectiles.
 // Do not apply this multiplier to movement, health, or existing projectiles.
 int projectileStatusMultiplier()const{return flags?3:1;}
 int projectileFactor()const{
  // Original initialized68f000 table; the final rank has a larger step.
  constexpr int factors[]={65536,68812,72089,75366,78643,85196};
  if(rank>5)throw std::runtime_error("Unsupported projectile rank");
  return int(float(factors[rank])*float(projectileStatusMultiplier()));
 }
};
