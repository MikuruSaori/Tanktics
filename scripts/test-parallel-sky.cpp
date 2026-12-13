// Independent reference preserves the serial installed indexed sky renderer.
#define TANKTICS_WORLD_LIBRARY
#include "../native-prototype/world-preview.cpp"

bool indexedWorldFrameBeforeRowCopies(const World& world,const Camera& camera,std::vector<uint8_t>& pixels,int width,int height,int pitch,const WorldSky::View* skyView=nullptr,bool skyEnabled=true,int skySampleX=0,int skySampleY=0,const std::array<int,4>* clip=nullptr){
 if(width<=0||height<=0||pitch<width||pixels.size()!=size_t(pitch)*height||world.w<1||world.h<1||world.indexed.size()!=size_t(world.w)*world.h||world.palette.size()!=256||world.palette[0]!=0xff000000u)return false;
 const bool storm=skyView&&skyView->storm;const bool sky=(skyEnabled||storm)&&!world.skyCoverage.empty();if(sky&&world.skyCoverage.size()!=world.indexed.size())return false;const auto* colors=sky&&(!storm||(skyEnabled&&skyView->stormBlend<1))?&WorldSky::indexedTextureIndices(world.palette,world.skyLevel):nullptr;const bool nightStorm=WorldSky::profile(world.skyLevel).night();const auto* stormColors=sky&&storm&&nightStorm?&WorldSky::stormTones(world.palette,world.skyLevel):nullptr;const auto* dayStormSource=sky&&storm&&!nightStorm?&WorldSky::texture(WorldSky::dayStormLevel):nullptr;const auto* stormBlend=sky&&storm?&WorldSky::stormBlendTable(world.palette,skyView->stormBlend):nullptr;const bool softClouds=sky&&skyEnabled&&(!storm||skyView->stormBlend<1);const auto* softLookup=(softClouds||dayStormSource)?&WorldSky::softCloudLookup(world.palette):nullptr;const auto* softSource=softClouds?&WorldSky::cloudTexture(world.skyLevel):nullptr;const auto* stars=softClouds&&WorldSky::profile(world.skyLevel).night()?&WorldSky::starMask(world.skyLevel):nullptr;WorldSky::View view;if(skyView)view=*skyView;else{view.motionX=camera.x;view.motionY=camera.y;}const bool fixed=false;const int x=int(camera.x),y=int(camera.y);
 const int left=clip?std::max(0,(*clip)[0]):0,top=clip?std::max(0,(*clip)[1]):0,right=clip?std::min(width,(*clip)[2]):width,bottom=clip?std::min(height,(*clip)[3]):height;
 if(left>=right||top>=bottom)return true;
 const int groundLeft=int(std::clamp<int64_t>(-int64_t(x),left,right)),groundRight=int(std::clamp<int64_t>(int64_t(world.w)-x,groundLeft,right));
 std::vector<uint16_t> skyColumns;std::vector<int> skyPhases,skyAliases;std::vector<WorldSky::CloudAxis> cloudColumns;std::vector<uint8_t> skyCache,skyKnown;int cachedSkyY=0;bool cachedSkyYKnown=false;const bool reuseClouds=softLookup&&(view.sourceWidth>view.width||view.sourceHeight>view.height);
 for(int row=top;row<bottom;++row){auto* target=pixels.data()+size_t(row)*pitch;const int64_t sy=int64_t(y)+row;size_t skyRow=0;int skyPhaseY=0;bool skyRowKnown=false;WorldSky::CloudAxis cloudRow;
  const auto skySpan=[&](int from,int to){if(from>=to)return;if(!sky){std::fill(target+from,target+to,uint8_t(0));return;}
   // The existing texel mapping separates X and Y. Evaluate each displayed
   // column once per frame and each exposed row once, retaining its exact rounding.
   if(skyColumns.empty()){skyColumns.resize(size_t(right-left));if(storm)skyPhases.resize(size_t(right-left));if(softLookup)cloudColumns.resize(size_t(right-left));if(reuseClouds){skyAliases.resize(size_t(right-left));skyCache.resize(size_t(right-left));skyKnown.resize(size_t(right-left));}int previousPx=0;for(int col=left;col<right;++col){const int px=view.displayX(col+skySampleX);skyColumns[col-left]=uint16_t(WorldSky::texel(px,0,view.motionX,0,fixed));if(storm)skyPhases[col-left]=int(std::floor(px+view.motionX*.08));if(softLookup)cloudColumns[col-left]=WorldSky::cloudAxis(px,view.motionX,.08);if(reuseClouds)skyAliases[col-left]=col>left&&px==previousPx?skyAliases[col-left-1]:col-left;previousPx=px;}}
   if(!skyRowKnown){const int py=view.displayY(row+skySampleY);skyRow=WorldSky::texel(0,py,0,view.motionY,fixed);skyPhaseY=int(std::floor(py+view.motionY*.04));if(softLookup)cloudRow=WorldSky::cloudAxis(py,view.motionY,.04);if(reuseClouds&&(!cachedSkyYKnown||cachedSkyY!=py)){std::fill(skyKnown.begin(),skyKnown.end(),uint8_t(0));cachedSkyY=py;cachedSkyYKnown=true;}skyRowKnown=true;}for(int col=from;col<to;++col){const int alias=reuseClouds?skyAliases[col-left]:0;if(reuseClouds&&skyKnown[alias]){target[col]=skyCache[alias];continue;}const auto index=skyRow+skyColumns[col-left];const auto original=softClouds?(stars&&(*stars)[index]?(*colors)[index]:WorldSky::softCloudIndex(cloudColumns[col-left],cloudRow,*softSource,*softLookup)):colors?(*colors)[index]:0;target[col]=storm?(*stormBlend)[size_t(original)*256+(dayStormSource?WorldSky::softCloudIndex(cloudColumns[col-left],cloudRow,*dayStormSource,*softLookup):WorldSky::stormIndex((*stormColors)[index],skyPhases[col-left],skyPhaseY))]:original;if(reuseClouds){skyCache[alias]=target[col];skyKnown[alias]=1;}}};
  if(sy<0||sy>=world.h){skySpan(left,right);continue;}skySpan(left,groundLeft);skySpan(groundRight,right);if(groundLeft==groundRight)continue;
  const size_t source=size_t(sy)*world.w+size_t(int64_t(x)+groundLeft);const int count=groundRight-groundLeft;const auto* ground=world.indexed.data()+source;
  if(!sky){std::copy_n(ground,count,target+groundLeft);continue;}
  // Preserve original indexed bytes, sampling sky only where the authored
  // coverage says it is exposed. Contiguous opaque ground needs no per-pixel projection.
  const auto* coverage=world.skyCoverage.data()+source;int col=0;while(col<count){if(coverage[col]){const int end=int(std::find(coverage+col,coverage+count,uint8_t(0))-coverage);std::copy_n(ground+col,end-col,target+groundLeft+col);col=end;}else{const int start=col;do{++col;}while(col<count&&!coverage[col]);skySpan(groundLeft+start,groundLeft+col);}}
 }return true;
}

int main(){try{
 size_t checks=0;double beforeMs[2]{},afterMs[2]{};uint32_t random=1234567;
 for(auto selector:{"L:0","L:2","L:6","L:12","L:18","L:23"}){
  auto level=std::make_unique<LoadedLevel>(selector);auto& world=level->world;
  for(bool large:{false,true})for(int weather:{0,1,2,3})for(int position=0;position<3;position++){
   const int width=large?1903:1064,height=large?944:480;Camera camera;camera.reset(world);
   camera.x=position==0?-width*.7:position==1?world.w-width*.3:-48;camera.y=position==0?-height*.7:position==1?world.h-height*.3:-36;
   WorldSky::View sky{168,8,872,464,width-176,height-16};sky.motionX=camera.x+.125;sky.motionY=camera.y-.25;sky.storm=weather!=0;sky.stormBlend=weather==1?0:weather==2?.5:1;
   std::vector<uint8_t> original(size_t(width)*height,73),prior=original,candidate=original;const std::array<int,4> clip{3,2,width-5,height-4};
   if(!indexedWorldFrameBeforeRowCopies(world,camera,original,width,height,width,&sky,true,-48,-36,&clip))throw std::runtime_error("Reference refused");
   if(!indexedWorldFrameBeforeRowCopies(world,camera,prior,width,height,width,&sky,true,-48,-36,&clip)||prior!=original)throw std::runtime_error("Prior baseline differs from original");
   if(!indexedWorldFrame(world,camera,candidate,width,height,width,&sky,true,-48,-36,&clip)||candidate!=original)throw std::runtime_error("Row copies changed actual level sky pixels");
   ++checks;
   for(bool fast:{false,true,true,false}){
    auto started=std::chrono::steady_clock::now();
    for(int repeat=0;repeat<3;repeat++){
     if(fast)indexedWorldFrame(world,camera,candidate,width,height,width,&sky,true,-48,-36,&clip);
     else indexedWorldFrameBeforeRowCopies(world,camera,prior,width,height,width,&sky,true,-48,-36,&clip);
    }
    (fast?afterMs:beforeMs)[large]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
   }
  }
  // Interior holes, nonaligned clipping and repeated output rows can leave a
  // cache partly populated. Check arbitrary coverage on original level pixels.
  const auto coverage=world.skyCoverage;
  for(int mode=0;mode<3;mode++){
   for(size_t p=0;p<world.skyCoverage.size();p++){random=random*1664525u+1013904223u;world.skyCoverage[p]=mode==0?uint8_t((p%13)<6):mode==1?uint8_t(random>>31):uint8_t((p/world.w)%3==0);}
   const int width=1903,height=944;Camera camera;camera.reset(world);camera.x=world.w/2-width/2;camera.y=world.h/2-height/2;
   WorldSky::View sky{168,8,872,464,width-176,height-16};sky.motionX=-123.125;sky.motionY=55.75;sky.storm=true;sky.stormBlend=.5;
   for(int inset:{0,1,2,7}){
    std::array<int,4> clip{inset,2,width-5,height-4};std::vector<uint8_t> a(size_t(width)*height,73),b=a;
    if(!indexedWorldFrameBeforeRowCopies(world,camera,a,width,height,width,&sky,true,-48,-36,&clip)||!indexedWorldFrame(world,camera,b,width,height,width,&sky,true,-48,-36,&clip)||a!=b)throw std::runtime_error("Sparse span/alias/clip cache changed pixels");++checks;
   }
  }
    world.skyCoverage=coverage;
  const int beforeRounding=std::fegetround();
  for(int rounding:{FE_TONEAREST,FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO}){
   std::fesetround(rounding);const int width=1903,height=944;Camera camera;camera.x=-100.25;camera.y=-50.125;WorldSky::View sky{168,8,872,464,width-176,height-16};sky.motionX=-123.125;sky.motionY=55.75;sky.storm=true;sky.stormBlend=.5;std::vector<uint8_t>a(size_t(width)*height,73),b=a;
   if(!indexedWorldFrameBeforeRowCopies(world,camera,a,width,height,width,&sky,true)||!indexedWorldFrame(world,camera,b,width,height,width,&sky,true)||a!=b||std::fegetround()!=rounding)throw std::runtime_error("Parallel sky changed caller rounding or pixels");++checks;
  }
  std::fesetround(beforeRounding);std::cout<<selector<<" actual fragmented sky spans and rounding modes PASS\n";
 }
 for(int large=0;large<2;large++)std::cout<<(large?"wide":"normal")<<" paired prior_ms="<<beforeMs[large]<<" candidate_ms="<<afterMs[large]<<"\n";
 std::cout<<checks<<" actual original-level and adversarial span/clip frame comparisons passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}}
