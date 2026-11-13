#pragma once
#include <array>
#include <cstdint>
#include <cmath>
#include <stdexcept>
#include <iostream>

// Original process-global WORD66cb3c:43c010 increments before output allocation.
// Its lifetime is distinct from the per-world score reset at427110.
inline uint16_t tankticsNativeProductionAttempts=0;

// Original48cfb0 result words, collected before the world is destroyed.
// This is a snapshot contract, not a replacement gameplay counter system.
struct NativeMissionResults {
 uint16_t factoryHealth=0,initialSheep=0,sheepBonus=0,tankBonus=0;
 uint32_t productionBonus=0,gameScore=0,elapsedTicks=0;
 //410630 ->4227b0: preserve both float argument spills and nearest-even
 //integer conversions before the final signed fixed-point rounding.
 static int32_t rounded(float value){return int32_t(std::nearbyint(double(value)));}
 static uint16_t healthBonus(uint16_t health){
  const uint32_t bits=uint32_t(health)<<16;
  const int32_t fixed=int32_t(bits<0x80000000u?int64_t(bits):int64_t(bits)-0x100000000LL);
  const int32_t fraction=rounded(float(double(float(fixed))*double(2.483527e-9f)*65536.0));
  const int32_t points=rounded(float(double(float(fraction))*5000.0));
  const int64_t shifted=int64_t(points)+0x8000;
  return uint16_t(shifted<0?-((-shifted)>>16):shifted>>16);
 }
 std::array<uint32_t,4> bonuses()const{return {healthBonus(factoryHealth),tankBonus,sheepBonus,productionBonus};}
 //410630/4103f0/410500/410300: only the first three meters clamp.
 //A zero sheep denominator is an original zero-length meter, not a division.
 std::array<uint32_t,4> bars(const std::array<uint16_t,4>& widths)const{
  const auto points=bonuses();std::array<uint32_t,4> out{};
  for(int n=0;n<4;++n){const uint32_t slots=widths[n]/6;if(!slots)throw std::runtime_error("Original result meter has no six-pixel slots");const uint32_t scale=n==0?5000:n==1?4800:n==2?uint16_t(uint32_t(initialSheep)*100):50000;const uint32_t divisor=scale/slots;if(!divisor){if(n==2){out[n]=0;continue;}throw std::runtime_error("Original result meter denominator is unresolved");}const uint32_t count=points[n]/divisor;out[n]=n==3?count:uint16_t(count)>uint16_t(slots)?slots:count;}
  return out;
 }
};

//4101b0 runs the four source counters together. The source draws position0
//through the target inclusively and uses BYTE cursors; do not sanitize the
//production meter into a capped or instantaneous presentation.
struct NativeMissionResultTally {
 NativeMissionResults result;std::array<uint32_t,4> targets{},values{};
 std::array<uint8_t,4> cursors{};std::array<bool,4> done{};
 uint32_t total=0;
 explicit NativeMissionResultTally(const NativeMissionResults& source,const std::array<uint16_t,4>& widths):result(source),targets(source.bars(widths)),total(source.gameScore){}
 //410820 divides the unsigned source amount, multiplies by cursor, adds
 //one half (FSUB -0.5), then truncates. Integer arithmetic preserves ties.
 static uint32_t displayed(uint32_t target,uint32_t points,uint8_t cursor){return target&&points?uint32_t((uint64_t(points)*cursor*2+target)/(uint64_t(target)*2)):points;}
 bool complete()const{for(bool value:done)if(!value)return false;return true;}
 template<class Draw> void step(Draw draw){
  const auto points=result.bonuses();for(int n=0;n<4;++n){if(done[n])continue;if(!targets[n]){values[n]=points[n];done[n]=true;}else if(cursors[n]<=targets[n]){draw(n,cursors[n]);values[n]=displayed(targets[n],points[n],cursors[n]);cursors[n]=uint8_t(cursors[n]+1);}else done[n]=true;}
  total=result.gameScore;for(uint32_t value:values)total+=value;
 }
};

inline void nativeMissionResultTests(){
 int checks=0;const auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};
 check(NativeMissionResults::healthBonus(0)==0&&NativeMissionResults::healthBonus(3072)==2500&&NativeMissionResults::healthBonus(6144)==5000,"Original health bonus retains the6144-health to5000-score conversion");
 NativeMissionResults result;result.factoryHealth=6144;result.initialSheep=10;result.sheepBonus=1000;result.tankBonus=50;result.productionBonus=250;result.gameScore=123;
 const std::array<uint16_t,4> widths{275,275,275,275};check(result.bonuses()==std::array<uint32_t,4>{5000,50,1000,250},"Result contract keeps actual source point units rather than inventing object counts");check(result.bars(widths)==std::array<uint32_t,4>{45,0,45,0},"Original meter integer divisions differ from proportional UI widths");
 NativeMissionResultTally tally(result,widths);std::array<int,4> draws{};for(int tick=0;tick<47;++tick)tally.step([&](int row,uint8_t cursor){check(cursor==draws[row],"Original bars advance from zero in source order");++draws[row];});check(tally.complete()&&draws==std::array<int,4>{46,0,46,0}&&tally.values==result.bonuses()&&tally.total==6423,"Original inclusive meter draws finish with exact bonuses and game-score sum");
 check(NativeMissionResultTally::displayed(8,100,1)==13&&NativeMissionResultTally::displayed(8,100,7)==88,"Original result numerals round positive half ties upward");
 result.initialSheep=0;result.sheepBonus=700;check(result.bars(widths)[2]==0,"No initial sheep produces the original zero meter without division");NativeMissionResultTally noSheep(result,widths);noSheep.step([](int,uint8_t){});check(noSheep.values[2]==700&&noSheep.done[2],"A zero meter still displays its actual original point value");
 result.tankBonus=65500;result.initialSheep=1;result.sheepBonus=200;result.productionBonus=100000;check(result.bars(widths)==std::array<uint32_t,4>{45,45,45,90},"Original production meter alone extends beyond its nominal width");
 result.productionBonus=uint32_t(1111)*256;NativeMissionResultTally wrapped(result,widths);for(int tick=0;tick<256;++tick)wrapped.step([](int,uint8_t){});check(!wrapped.done[3]&&wrapped.cursors[3]==0,"Original BYTE production cursor wrap remains explicit instead of guessed completion");
 result={};result.gameScore=0xffffffffu;result.tankBonus=50;NativeMissionResultTally overflow(result,widths);overflow.step([](int,uint8_t){});check(overflow.complete()&&overflow.total==49,"Native total score preserves DWORD wrap");
 std::cout<<checks<<" original result bonus conversion meter arithmetic animation and score checks passed\n";
}
