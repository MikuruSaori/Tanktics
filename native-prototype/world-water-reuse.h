#pragma once
#include "world-water.h"

// Only for a simulation's immutable source layers and read-only clock styles.
// Call invalidate() after arbitrary in-place source edits. Profile contents are
// included explicitly because existing native-clock tests edit them in place.
class WaterPresentationReuse {
 struct Key {
  const Water* source=nullptr;std::array<const void*,4> storage{};std::array<size_t,4> sizes{};
  int x=0,y=0,width=0,height=0,pitch=0,tick=0,rounding=0,dimension=0,type=0,groups=0;
  bool clipped=false;std::array<int,4> clip{};std::vector<std::array<int,2>> styles;std::vector<std::array<float,8>> profiles;
  bool sameView(const Key& other)const{return std::tie(source,storage,sizes,x,y,width,height,pitch,rounding,dimension,type,groups,clipped,clip)==std::tie(other.source,other.storage,other.sizes,other.x,other.y,other.width,other.height,other.pitch,other.rounding,other.dimension,other.type,other.groups,other.clipped,other.clip)&&profiles.size()==other.profiles.size()&&(profiles.empty()||std::memcmp(profiles.data(),other.profiles.data(),profiles.size()*sizeof(profiles[0]))==0);}
  bool operator==(const Key& other)const{return tick==other.tick&&sameView(other)&&styles==other.styles;}
 };
 struct Entry {Key previous,cached;WaterRasterPlan plan;bool seen=false,ready=false,declined=false;};
 std::vector<Entry> entries;std::vector<std::array<int,2>> styles;Key current;size_t budget;bool disabled=false,viewKnown=false;std::array<int,11> previousView{};int cadenceTick=0;unsigned presentations=0;uint8_t recentThirds=0;
 void allocationFailure(){std::vector<Entry>().swap(entries);std::vector<std::array<int,2>>().swap(styles);current={};disabled=true;}
public:
 enum class Result {Uncached,Recorded,Replayed,Refused};
 explicit WaterPresentationReuse(size_t bytes=8u*1024u*1024u):budget(std::min(bytes,size_t(8u*1024u*1024u))){}
 void invalidate(){std::vector<Entry>().swap(entries);current={};disabled=false;viewKnown=false;presentations=0;recentThirds=0;}
 // A low presentation rate has no third frame to reuse. Admit after observing
 // a three-presentation native tick within the last eight ticks, or a paused
 // tick held for four presentations. Camera changes reset that evidence.
 // Keep camera changes on the original raster without constructing style or
 // profile snapshots. Buffers survive so a later idle view need not reallocate.
 bool viewportStable(int x,int y,int pitch,const std::array<int,4>* clip,int tick){
  if(disabled)return false;const std::array<int,11> view{x,y,W,H,pitch,clip?1:0,clip?(*clip)[0]:0,clip?(*clip)[1]:0,clip?(*clip)[2]:0,clip?(*clip)[3]:0,std::fegetround()};
  if(viewKnown&&view==previousView){if(tick==cadenceTick){if(presentations<4)++presentations;}else{recentThirds=uint8_t((recentThirds<<1)|(presentations>=3));cadenceTick=tick;presentations=1;}return recentThirds!=0||presentations>=4;}previousView=view;viewKnown=true;cadenceTick=tick;presentations=1;recentThirds=0;for(auto& entry:entries){entry.ready=entry.seen=entry.declined=false;}return false;
 }
 template<class Style> bool prepare(size_t layers,size_t groups,const Style& style){
  if(disabled||!layers||!budget)return false;
  try{if(entries.size()!=layers){std::vector<Entry> next(layers);entries.swap(next);}styles.resize(groups);}catch(const std::bad_alloc&){allocationFailure();return false;}
  for(size_t group=0;group<groups;++group)styles[group]=style(int(group));return true;
 }
 Result draw(size_t layer,const Water& water,const std::vector<uint32_t>& palette,int x,int y,int tick,const std::function<std::array<int,2>(int)>& style,const std::function<void(int)>* observe,uint8_t* indexed,int pitch,const std::array<int,4>* clip,std::vector<uint8_t>* emission,const WaterRasterExecutor* execute){
  const auto original=[&](){waterFrame(water,palette,x,y,tick,nullptr,0,&style,observe,indexed,pitch,clip,emission,execute);return Result::Uncached;};
  if(disabled||layer>=entries.size()||!indexed||W<=0||H<=0||pitch<W||uint64_t(pitch)*unsigned(H)>0x1000000ull||palette.size()!=256||(!water.blend.empty()&&water.blend.size()!=65536)||(emission&&emission->size()!=size_t(pitch)*H))return original();
  auto& entry=entries[layer];bool repeated=false;
  // Only cache-owned allocation is optional. Never catch renderer, style or
  // gameplay-observer errors and redraw/replay a partially published frame.
  try{
   current.source=&water;current.storage={water.polygons.data(),water.texture.data(),water.blend.data(),water.profiles.data()};current.sizes={water.polygons.size(),water.texture.size(),water.blend.size(),water.profiles.size()};current.x=x;current.y=y;current.width=W;current.height=H;current.pitch=pitch;current.tick=tick;current.rounding=std::fegetround();current.dimension=water.dimension;current.type=water.type;current.groups=water.groupCount;current.clipped=clip!=nullptr;current.clip=clip?*clip:std::array<int,4>{};current.styles=styles;current.profiles=water.profiles;
   if(entry.ready&&current==entry.cached){/* replay below, outside this catch */}
   else{repeated=entry.seen&&current==entry.previous;if(!entry.seen||!current.sameView(entry.previous))entry.declined=false;entry.ready=false;entry.seen=true;entry.previous=current;if(repeated&&!entry.declined)entry.cached=current;}
  }catch(const std::bad_alloc&){allocationFailure();return original();}
  if(entry.ready){entry.plan.apply(water,indexed,emission,observe,execute);return Result::Replayed;}
  // First/new/moving view remains the original raster. Record only after an
  // identical presentation, keeping recording off the first native-step frame.
  if(!repeated||entry.declined)return original();
  recordWaterFrame(entry.plan,budget/entries.size(),water,palette,x,y,tick,&style,observe,indexed,pitch,clip,emission,execute);
  entry.ready=entry.plan.ready();entry.declined=!entry.ready;return entry.ready?Result::Recorded:Result::Refused;
 }
 size_t readyLayers()const{return size_t(std::count_if(entries.begin(),entries.end(),[](const auto& entry){return entry.ready;}));}
 size_t pixelCapacityBytes()const{size_t total=0;for(const auto& entry:entries)for(const auto& band:entry.plan.bands)total+=band.jobs.capacity()*sizeof(uint32_t);return total;}
};
