#pragma once

// Portable reference path for recovered Training water geometry and UVs.
struct WaterPolygon {int x,y,height,shape,pins;int group=-1;};
struct Water {
 int dimension=0,type=1,groupCount=0;std::vector<uint8_t> focusGroups;std::vector<WaterPolygon> polygons;
 std::vector<std::array<int,2>> focus;
 std::vector<std::array<float,8>> profiles;
 std::vector<uint8_t> texture,blend;
};
Water decodeWater(const std::vector<uint8_t>& b,int worldWidth,int worldHeight){
 if(b.size()<32||std::memcmp(b.data(),"TNWW",4)||(le32(b.data()+4)<1||le32(b.data()+4)>4))throw std::runtime_error("Invalid water header");
 const uint32_t version=le32(b.data()+4);const bool identified=version>=3,blended=version==2||(identified&&le32(b.data()+28)==3);
 const uint32_t count=le32(b.data()+8),regions=le32(b.data()+12),tex=le32(b.data()+16),dim=le32(b.data()+20),profiles=le32(b.data()+24);
 if(count>65535||regions>255||!regions||dim<2||dim>128||profiles!=12||tex!=16384||b.size()!=32+size_t(regions)*8+size_t(count)*16+size_t(profiles)*32+tex+(blended?65536:0)+(identified?4+size_t(regions)+size_t(count):0))throw std::runtime_error("Invalid water dimensions or length");
 Water w;w.dimension=int(dim);w.type=int(le32(b.data()+28));if(w.type==0&&version<4)w.type=1;if(w.type<0||w.type>6)throw std::runtime_error("Unsupported water material");size_t p=32;
 for(uint32_t i=0;i<regions;i++,p+=8){const uint32_t x=le32(b.data()+p),y=le32(b.data()+p+4);if(x>=uint32_t(worldWidth)||y>=uint32_t(worldHeight))throw std::runtime_error("Invalid water focus");w.focus.push_back({int(x),int(y)});}
 for(uint32_t i=0;i<count;i++,p+=16){const uint32_t x=le32(b.data()+p),y=le32(b.data()+p+4),height=le32(b.data()+p+8),flags=le32(b.data()+p+12);if(x>=dim-1||y>=dim-1||height>31||(flags&255)<1||(flags&255)>5||(flags&~0xf0ffu))throw std::runtime_error("Invalid water polygon");w.polygons.push_back({int(x),int(y),int(height),int(flags&255),int(flags>>8)});}
 for(uint32_t i=0;i<profiles;i++){std::array<float,8> a{};for(int j=0;j<8;j++,p+=4){uint32_t bits=le32(b.data()+p);std::memcpy(&a[j],&bits,4);if(!std::isfinite(a[j])||std::abs(a[j])>10000)throw std::runtime_error("Invalid water animation value");}if(a[4]<1||a[4]>20||a[5]<1||a[5]>20)throw std::runtime_error("Invalid water animation period");w.profiles.push_back(a);}
 if(blended&&w.type!=3)throw std::runtime_error("Mixed water blending material");w.texture.assign(b.begin()+p,b.begin()+p+tex);p+=tex;if(blended){w.blend.assign(b.begin()+p,b.begin()+p+65536);p+=65536;}
 // TNWW3/4 retain original pool IDs even after material filtering. Older caches
 // remain explicitly unbound; their record indices cannot stand in for groups.
 if(identified){const uint32_t groups=le32(b.data()+p);p+=4;if(!groups||groups>255)throw std::runtime_error("Invalid water group count");w.groupCount=int(groups);for(uint32_t i=0;i<regions;i++){const uint8_t group=b[p++];if(group>=groups)throw std::runtime_error("Invalid water focus group");w.focusGroups.push_back(group);}for(auto& polygon:w.polygons){const uint8_t group=b[p++];if(group>=groups||std::find(w.focusGroups.begin(),w.focusGroups.end(),group)==w.focusGroups.end())throw std::runtime_error("Invalid water polygon group");polygon.group=int(group);}}
 return w;
}
struct WaterVertex {double x,y,u,v;};
double waterSine(double degrees){const int angle=int(degrees*4096/360);return std::sin((angle&4095)*(6.2831853071795864769/4096));}
int waterWave(const Water& w,int x,int y,int tick,int selectedProfile=-1){
 // 0x40beb0 / 0x40b6e0: counter20 for type1, counter80 for type4, counter100 for types3/5.
 const int interval=w.type==4?81:w.type==1?21:101,profile=selectedProfile>=0?selectedProfile:tick?std::max(0,7-(tick-1)/interval):11;const auto& a=w.profiles[profile];
 if(a[6]==0&&a[7]==0)return 0;
 const int nx=int(a[4]),ny=int(a[5]);
 const double sx=waterSine(a[0]+a[2]*tick+(nx-1-x%nx)*(360/ny));
 const double sy=waterSine(a[1]+a[3]*tick+(ny-1-y%ny)*(360/nx));
 return (int(sx*a[6])+int(sy*a[7]))>>1;
}
std::array<WaterVertex,4> waterVertices(const Water& w,const WaterPolygon& p,int tick,int selectedProfile=-1,int selectedBand=-1){
 const int cycle[]={2,3,4,5,6,7,10,11,12,13,14,15};const int band=selectedBand>=0?selectedBand:cycle[tick%12];
 // 0x40a820 normal path: the 14-step counter is used only for rotated UVs.
 const int u=(p.x&1)*16+band*32,v=(p.y&1)*16+(band>=8?32:0);
 const int cx=(p.x-p.y)*24+(w.dimension-1)*24+48,cy=(p.x+p.y+1)*12+(31-p.height)*6+48;
 const int dx[]={0,1,1,0},dy[]={0,0,1,1},px[]={0,24,0,-24},py[]={-12,0,12,0},tu[]={u,u+15,u+15,u},tv[]={v,v,v+15,v+15};
 std::array<WaterVertex,4> out{};
 for(int i=0;i<4;i++)out[i]={double(cx+px[i]),double(cy+py[i]-((p.pins&(16<<i))?0:waterWave(w,p.x+dx[i],p.y+dy[i],tick,selectedProfile))),double(tu[i]),double(tv[i])};
 return out;
}
double waterEdge(const WaterVertex& a,const WaterVertex& b,double x,double y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
bool waterTopLeft(const WaterVertex& a,const WaterVertex& b){return b.y<a.y||(b.y==a.y&&b.x>a.x);}
using WaterRasterExecutor=std::function<void(size_t,const std::function<void(size_t)>&)>;
// Optional presentation-only recording. Each band owns its append buffer; no
// actor, clock, callback or background value is retained in these pixel jobs.
// Per-band append cursors must not share cache lines while workers record.
struct alignas(64) WaterRasterBand {
 std::vector<uint32_t> jobs;size_t limit=0,used=0;bool usable=true;
 void begin(size_t count){used=0;limit=count;usable=count>0;if(jobs.capacity()>limit)std::vector<uint32_t>().swap(jobs);}
 bool grow(){if(used>=limit){usable=false;used=0;return false;}try{const auto next=std::min(limit,std::max(size_t(256),jobs.size()*2));jobs.reserve(next);jobs.resize(next);return true;}catch(const std::bad_alloc&){usable=false;used=0;return false;}}
 void append(size_t destination,uint8_t color){if(!usable)return;if(used==jobs.size()&&!grow())return;jobs[used++]=(uint32_t(destination)<<8)|color;}
};
struct WaterRasterPlan {
 std::array<WaterRasterBand,4> bands;std::vector<int> observations;size_t observationLimit=0;bool observationUsable=true;
 void begin(size_t bytes,size_t polygons){for(auto& band:bands)band.begin(bytes/(4*sizeof(uint32_t)));observations.clear();observationLimit=polygons;observationUsable=true;if(observations.capacity()>polygons)std::vector<int>().swap(observations);}
 void remember(int group){if(!observationUsable)return;if(observations.size()>=observationLimit){observationUsable=false;observations.clear();return;}try{observations.push_back(group);}catch(const std::bad_alloc&){observationUsable=false;observations.clear();}}
 bool ready()const{return observationUsable&&std::all_of(bands.begin(),bands.end(),[](const auto& band){return band.usable;});}
 size_t bytes()const{size_t total=observations.capacity()*sizeof(int);for(const auto& band:bands)total+=band.jobs.capacity()*sizeof(uint32_t);return total;}
 void apply(const Water& water,uint8_t* indexed,std::vector<uint8_t>* emission,const std::function<void(int)>* observe,const WaterRasterExecutor* execute=nullptr)const{const auto draw=[&](size_t index){const auto& band=bands[index];for(size_t i=0;i<band.used;++i){const uint32_t job=band.jobs[i];const size_t at=job>>8;const uint8_t source=uint8_t(job);indexed[at]=water.blend.empty()?source:water.blend[(size_t(source)<<8)|indexed[at]];if(emission)(*emission)[at]=uint8_t(water.type==0);}};size_t used=0,nonempty=0;for(const auto& band:bands){used+=band.used;nonempty+=band.used!=0;}if(execute&&nonempty>1&&used>=65536)(*execute)(bands.size(),draw);else for(size_t band=0;band<bands.size();++band)draw(band);if(observe)for(int group:observations)(*observe)(group);}
};
template<bool Record=false>
bool waterTriangle(const Water& w,const std::vector<uint32_t>& palette,WaterVertex a,WaterVertex b,WaterVertex c,int cameraX,int cameraY,void* pixels,int pitch,const std::unordered_map<uint32_t,uint8_t>* indices=nullptr,uint8_t* indexed=nullptr,int indexedPitch=0,const std::array<int,4>* clip=nullptr,std::vector<uint8_t>* emission=nullptr,WaterRasterBand* recording=nullptr){
 a.x-=cameraX;a.y-=cameraY;b.x-=cameraX;b.y-=cameraY;c.x-=cameraX;c.y-=cameraY;
 double area=waterEdge(a,b,c.x,c.y);if(area==0)return false;if(area<0){std::swap(b,c);area=-area;}
 const int xmin=std::max(clip?std::max(0,(*clip)[0]):0,int(std::floor(std::min({a.x,b.x,c.x})))),xmax=std::min(clip?std::min(W,(*clip)[2])-1:W-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
 const int ymin=std::max(clip?std::max(0,(*clip)[1]):0,int(std::floor(std::min({a.y,b.y,c.y})))),ymax=std::min(clip?std::min(H,(*clip)[3])-1:H-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
 bool visible=false;for(int y=ymin;y<=ymax;y++){auto row=pixels?reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(y)*pitch):nullptr;auto indexRow=indexed?indexed+size_t(y)*indexedPitch:nullptr;for(int x=xmin;x<=xmax;x++){
  const double e0=waterEdge(b,c,x+0.5,y+0.5),e1=waterEdge(c,a,x+0.5,y+0.5),e2=waterEdge(a,b,x+0.5,y+0.5);
  if((e0<0||(e0==0&&!waterTopLeft(b,c)))||(e1<0||(e1==0&&!waterTopLeft(c,a)))||(e2<0||(e2==0&&!waterTopLeft(a,b))))continue;
  if(x>=168&&x<W-8&&y>=8&&y<H-8)visible=true; // Current STON gameplay interior, excluding opaque sidebar/borders.
  if(emission)(*emission)[size_t(y)*indexedPitch+x]=uint8_t(w.type==0);const int u=int(std::floor((e0*a.u+e1*b.u+e2*c.u)/area)),v=int(std::floor((e0*a.v+e1*b.v+e2*c.v)/area));const uint8_t source=w.texture[(v&63)*256+(u&255)];if constexpr(Record)recording->append(size_t(y)*indexedPitch+x,source);if(indexRow){indexRow[x]=w.blend.empty()?source:w.blend[(size_t(source)<<8)|indexRow[x]];}else if(indices){const auto background=indices->find(row[x]);if(background==indices->end())throw std::runtime_error("Non-indexed water blend background");row[x]=palette[w.blend[(size_t(source)<<8)|background->second]];}else row[x]=palette[source];
 }}
 return visible;
}

template<bool Record>
void waterFrameImpl(const Water& w,const std::vector<uint32_t>& palette,int cameraX,int cameraY,int tick,void* pixels,int pitch,const std::function<std::array<int,2>(int)>* poolStyle=nullptr,const std::function<void(int)>* observe=nullptr,uint8_t* indexed=nullptr,int indexedPitch=0,const std::array<int,4>* clip=nullptr,std::vector<uint8_t>* emission=nullptr,const WaterRasterExecutor* execute=nullptr,WaterRasterPlan* recording=nullptr){
 if(emission&&(!indexed||emission->size()!=size_t(indexedPitch)*H))throw std::runtime_error("Invalid weather liquid emission surface");
 if((indexed&&indexedPitch<W)||(!indexed&&!pixels)||palette.size()!=256||(!w.blend.empty()&&w.blend.size()!=65536))throw std::runtime_error("Invalid water raster destination");
 const int shapes[][4]={{0,0,0,0},{3,0,2,0},{1,2,0,0},{0,1,3,0},{2,3,1,0},{0,1,2,3}};
 std::unordered_map<uint32_t,uint8_t> indices;if(!indexed&&!w.blend.empty()){if(w.blend.size()!=65536)throw std::runtime_error("Invalid water blend table");for(size_t i=0;i<palette.size();i++)indices.emplace(palette[i],uint8_t(i));}
 // Reject only polygons whose entire possible animated footprint is outside
 // the current raster. Include every profile and round outward, including the
 // negative arithmetic shift in waterWave. Visible pixels and pool observation
 // retain the same triangle path; offscreen waves need no trigonometry.
 int waveBound=0;for(const auto& profile:w.profiles)waveBound=std::max(waveBound,int(std::ceil((std::abs(profile[6])+std::abs(profile[7]))*.5))+1);
  // Normal host may supply a bounded executor. Plan immutable geometry on the
 // caller; preserve polygon order within each disjoint band, then publish pool
 // observations on the caller in original polygon order. Style is readonly.
 const int rasterWidth=clip?std::max(0,std::min(W,(*clip)[2])-std::max(0,(*clip)[0])):W,rasterHeight=clip?std::max(0,std::min(H,(*clip)[3])-std::max(0,(*clip)[1])):H;
 if(execute&&indexed&&int64_t(rasterWidth)*rasterHeight>=262144&&w.polygons.size()>=64){
  struct Prepared{std::array<WaterVertex,4> vertices;int shape,group;};std::vector<Prepared> prepared;prepared.reserve(std::min(size_t(512),w.polygons.size()));
  for(const auto& p:w.polygons){const auto style=poolStyle?(*poolStyle)(p.group):std::array<int,2>{-1,-1};const int cx=(p.x-p.y)*24+(w.dimension-1)*24+48,cy=(p.x+p.y+1)*12+(31-p.height)*6+48;if(cx+24<cameraX||cx-24>cameraX+W||cy+12+waveBound<cameraY||cy-12-waveBound>cameraY+H)continue;if(clip&&(cx+24<cameraX+(*clip)[0]||cx-24>cameraX+(*clip)[2]||cy+12+waveBound<cameraY+(*clip)[1]||cy-12-waveBound>cameraY+(*clip)[3]))continue;prepared.push_back({waterVertices(w,p,tick,style[0],style[1]),p.shape,p.group});}
  const auto draw=[&](const Prepared& p,const std::array<int,4>* bounds,size_t band){const auto& v=p.vertices;const auto* s=shapes[p.shape];bool visible=waterTriangle<Record>(w,palette,v[s[0]],v[s[1]],v[s[2]],cameraX,cameraY,pixels,pitch,nullptr,indexed,indexedPitch,bounds,emission,recording?&recording->bands[band]:nullptr);if(p.shape==5)visible=waterTriangle<Record>(w,palette,v[0],v[2],v[3],cameraX,cameraY,pixels,pitch,nullptr,indexed,indexedPitch,bounds,emission,recording?&recording->bands[band]:nullptr)||visible;return visible;};
  if(prepared.size()<64){for(const auto& p:prepared)if(draw(p,clip,0)&&observe)(*observe)(p.group);return;}
  const int bands=4,top=clip?std::max(0,(*clip)[1]):0,bottom=clip?std::min(H,(*clip)[3]):H;std::vector<uint8_t> visible(observe?size_t(bands)*prepared.size():0);
  (*execute)(bands,[&](size_t band){const std::array<int,4> bounds{clip?(*clip)[0]:0,top+(bottom-top)*int(band)/bands,clip?(*clip)[2]:W,top+(bottom-top)*int(band+1)/bands};for(size_t i=0;i<prepared.size();i++)if(draw(prepared[i],&bounds,band)&&observe)visible[band*prepared.size()+i]=1;});
  if(observe)for(size_t i=0;i<prepared.size();i++){bool seen=false;for(int band=0;band<bands;band++)seen=seen||visible[size_t(band)*prepared.size()+i];if(seen)(*observe)(prepared[i].group);}
  return;
 }
 for(const auto& p:w.polygons){const auto style=poolStyle?(*poolStyle)(p.group):std::array<int,2>{-1,-1};const int cx=(p.x-p.y)*24+(w.dimension-1)*24+48,cy=(p.x+p.y+1)*12+(31-p.height)*6+48;if(cx+24<cameraX||cx-24>cameraX+W||cy+12+waveBound<cameraY||cy-12-waveBound>cameraY+H)continue;if(clip&&(cx+24<cameraX+(*clip)[0]||cx-24>cameraX+(*clip)[2]||cy+12+waveBound<cameraY+(*clip)[1]||cy-12-waveBound>cameraY+(*clip)[3]))continue;const auto v=waterVertices(w,p,tick,style[0],style[1]);const int* s=shapes[p.shape];bool visible=waterTriangle<Record>(w,palette,v[s[0]],v[s[1]],v[s[2]],cameraX,cameraY,pixels,pitch,w.blend.empty()||indexed?nullptr:&indices,indexed,indexedPitch,clip,emission,recording?&recording->bands[0]:nullptr);if(p.shape==5)visible=waterTriangle<Record>(w,palette,v[0],v[2],v[3],cameraX,cameraY,pixels,pitch,w.blend.empty()||indexed?nullptr:&indices,indexed,indexedPitch,clip,emission,recording?&recording->bands[0]:nullptr)||visible;if(visible&&observe)(*observe)(p.group);}
}

// Default callers retain the original callback count/order and scalar/ARGB path.
void waterFrame(const Water& w,const std::vector<uint32_t>& palette,int cameraX,int cameraY,int tick,void* pixels,int pitch,const std::function<std::array<int,2>(int)>* style=nullptr,const std::function<void(int)>* observe=nullptr,uint8_t* indexed=nullptr,int indexedPitch=0,const std::array<int,4>* clip=nullptr,std::vector<uint8_t>* emission=nullptr,const WaterRasterExecutor* execute=nullptr){waterFrameImpl<false>(w,palette,cameraX,cameraY,tick,pixels,pitch,style,observe,indexed,indexedPitch,clip,emission,execute);}
void recordWaterFrame(WaterRasterPlan& plan,size_t byteBudget,const Water& w,const std::vector<uint32_t>& palette,int cameraX,int cameraY,int tick,const std::function<std::array<int,2>(int)>* style,const std::function<void(int)>* observe,uint8_t* indexed,int indexedPitch,const std::array<int,4>* clip,std::vector<uint8_t>* emission,const WaterRasterExecutor* execute){plan.begin(byteBudget,w.polygons.size());if(indexedPitch<=0||H<=0||uint64_t(indexedPitch)*unsigned(H)>0x1000000ull)for(auto& band:plan.bands)band.usable=false;const std::function<void(int)> remember=[&](int group){plan.remember(group);if(observe)(*observe)(group);};waterFrameImpl<true>(w,palette,cameraX,cameraY,tick,nullptr,0,style,&remember,indexed,indexedPitch,clip,emission,execute,&plan);}
