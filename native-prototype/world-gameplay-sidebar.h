#pragma once
// Original 0:0 STON interface artwork. Widgets use the zero-key path observed
// in 41ae80 -> 4bd310(mode1) -> 42aa10; panel/border artwork is opaque.
struct SidebarImage {std::string tag;int id=0,x=0,y=0,width=0,height=0;std::vector<std::vector<uint8_t>> states;};
//419a80 owns presentation geometry, not a second actor-health value.
struct NativeCarriedHealthReadout {
 bool known=false;uint8_t redraw=0;int icon=6,fill=19,skip=0,retainedOffset=0,markerY=0;
 std::array<int,4> dirty{};
 static int sourceOffset(int16_t health,int height){
  if(health<1)return height;
  const int ratio=nativeFloatCallInteger((static_cast<long double>(int32_t(uint32_t(uint16_t(health))<<16))/int32_t(1024u<<16))*65536.0L);
  const int rows=nativeFloatCallInteger(static_cast<long double>(int32_t(uint32_t(height)<<16))*float(ratio)*static_cast<long double>(float(1.0/65536)));
  const int whole=rows>=0?rows/65536:-int(uint32_t(0u-uint32_t(rows))/65536u);
  return height-whole;
 }
};
//419c60 owns cached stock-fill geometry and masked redraw writes, not stock.
struct NativeFactoryStockReadout {bool known=false,fillKnown=false;uint8_t redraw=0,redrawMask=0,backgroundFlags=0,backgroundMask=0;int skip=0,rows=0,sourceOffset=0,reserved=0;std::array<int,4> dirty{};};
//419030 initializes cached652820 to0;419640 changes only an altered
//meter offset, then dirties49/51 and moves51 by the signed-word delta.
struct NativeFactoryProductionReadout {bool known=false;int position=0,markerX=0;uint8_t redraw=0,backgroundFlags=0,markerFlags=0;};
struct SidebarReadouts {
 // Unknown/absent is -1. No damage, bird-health or Partomatic simulation is
 // invented by this artwork layer. Original carried-object health max is1024;
 // Partomatic max6144 is recovered at419d8f. Bird health is not bound here.
 int carriedHealth=-1,partomaticHealth=-1;const NativeCarriedHealthReadout* nativeCarried=nullptr;
 int stock=-1,production=-1,controlGroup=-1;const NativeFactoryStockReadout* nativeStock=nullptr;const NativeFactoryProductionReadout* nativeProduction=nullptr;
};
struct GameplaySidebar {
 std::vector<SidebarImage> images;
 const SidebarImage& image(int id)const{for(const auto& i:images)if(i.id==id)return i;throw std::runtime_error("Missing gameplay sidebar image");}
 void blit(const SidebarImage& i,const std::vector<uint32_t>& palette,void* pixels,int pitch,int state=0,int skip=0,int rows=-1,int destinationY=-1)const{
  if(state<0||state>=int(i.states.size())||i.states[state].empty())return;
  const int count=rows<0?i.height-skip:rows,dy=destinationY<0?i.y+skip:destinationY;
  if(i.x<0||i.width<1||i.x>640-i.width||skip<0||count<0||skip+count>i.height||dy<0||dy+count>480||palette.size()!=256||pitch<640*4)throw std::runtime_error("Invalid sidebar draw span");
  for(int y=0;y<count;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+(dy+y)*pitch);for(int x=0;x<i.width;x++){const uint8_t index=i.states[state][(y+skip)*i.width+x];if(i.id<0||index)row[i.x+x]=palette[index];}}
 }
 int swatchAt(int x,int y)const{for(int group=0;group<6;group++){const auto& swatch=image(group);if(x>=swatch.x&&x<swatch.x+swatch.width&&y>=swatch.y&&y<swatch.y+swatch.height)return group;}return -1;}
 int swatchEvent(SDL_Renderer* renderer,const SDL_Event& event)const{if(event.type!=SDL_EVENT_MOUSE_BUTTON_DOWN||event.button.button!=SDL_BUTTON_LEFT)return -1;auto logical=event;if(!SDL_ConvertEventToRenderCoordinates(renderer,&logical))throw std::runtime_error(SDL_GetError());return swatchAt(int(logical.button.x),int(logical.button.y));}
 void swatches(const std::vector<uint32_t>& palette,void* pixels,int pitch,int selected=-1)const{for(int group=0;group<6;group++)blit(image(group),palette,pixels,pitch,group==selected?2:0);}
 void drawFrame(const std::vector<uint32_t>& palette,void* pixels,int pitch,bool sidebarVisible=true)const{
  if(W==640)for(int id=-2;id>=-4;id--)blit(image(id),palette,pixels,pitch);
  else{
   if(palette.size()!=256||pitch<W*4)throw std::runtime_error("Invalid widescreen sidebar target");
   for(int id:{-2,-3}){const auto& strip=image(id);for(int y=0;y<strip.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(strip.y+y)*pitch);for(int x=strip.x;x<W;x++){const int source=x>=W-8?strip.width-(W-x):(x-strip.x)%(strip.width-8);row[x]=palette[strip.states[0][size_t(y)*strip.width+source]];}}}
   const auto& edge=image(-4);for(int y=0;y<edge.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(edge.y+y)*pitch);for(int x=0;x<edge.width;x++)row[W-8+x]=palette[edge.states[0][size_t(y)*edge.width+x]];}
  }
  const auto& panel=image(-1);if(sidebarVisible){blit(panel,palette,pixels,pitch);return;}
  //447f20 retains border8 while removing the160-pixel sidebar aperture.
  for(int y=0;y<panel.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(y)*pitch);for(int x=0;x<panel.width;x++)if(x<8||y<8||y>=472)row[x]=palette[panel.states[0][size_t(y)*panel.width+x]];}
 }
 void draw(const std::vector<uint32_t>& palette,void* pixels,int pitch,SidebarReadouts readouts={})const{
  drawFrame(palette,pixels,pitch);
  // The menu/zoom controls and empty inspection backgrounds are original
  // artwork only. They do not expose unimplemented gameplay commands.
  for(int id:{12,16,6,49})blit(image(id),palette,pixels,pitch);swatches(palette,pixels,pitch,readouts.controlGroup);
  if(readouts.nativeProduction){if(!drawNativeFactoryProduction(*readouts.nativeProduction,palette,pixels,pitch))throw std::runtime_error("Native factory production display unavailable");}else if(readouts.production<0)blit(image(51),palette,pixels,pitch);else production(readouts.production,palette,pixels,pitch);
  if(readouts.nativeStock){if(!drawNativeFactoryStock(*readouts.nativeStock,palette,pixels,pitch))throw std::runtime_error("Native factory stock display unavailable");}else if(readouts.stock>=0){blit(image(57),palette,pixels,pitch);const auto& fill=image(56);const int count=std::min(fill.height,int(uint16_t(readouts.stock))*fill.height/20);blit(fill,palette,pixels,pitch,0,fill.height-count,count);}
  if(readouts.nativeCarried){if(!drawNativeCarriedHealth(*readouts.nativeCarried,palette,pixels,pitch))throw std::runtime_error("Native carried-health display geometry unavailable");}else if(readouts.carriedHealth>=0){blit(image(15),palette,pixels,pitch);bar(17,18,readouts.carriedHealth,1024,palette,pixels,pitch);}
  if(readouts.partomaticHealth>=0){blit(image(45),palette,pixels,pitch);bar(46,47,readouts.partomaticHealth,6144,palette,pixels,pitch);}
 }
 // Native map rendering is followed by sidebar controls. Restore the
 // original panel outside the diamond, then its two corner-widget layers.
 void minimapTrim(const std::vector<uint32_t>& palette,void* pixels,int pitch)const{if(palette.size()!=256||pitch<640*4)throw std::runtime_error("Invalid minimap trim target");const auto& panel=image(-1);for(int y=8;y<152;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+y*pitch);for(int x=8;x<152;x++)if(x+y<87||x+y>=231||y-x< -72||y-x>=72)row[x]=palette[panel.states[0][size_t(y)*panel.width+x]];}for(int id:{24,25,26,27,52,53,54,55})blit(image(id),palette,pixels,pitch);}
 void production(int value,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  const auto& marker=image(51);const auto& fill=image(50);
  // 4196b0 performs two single-precision fixed conversions before truncating.
  const int gain=int(float(fill.width*65536)*3.8146972e-08f*65536.0f);
  const int position=int(float(gain)*float(std::clamp(value,0,400)*65536)*1.5258789e-05f)/65536;
  // Recolor only the original keyed fill silhouette. Transparent texels retain
  // the carved panel underneath; widget51 remains the moving pointer.
  for(int y=0;y<fill.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+(fill.y+y)*pitch);for(int x=0;x<fill.width;x++)if(fill.states[0][y*fill.width+x])row[fill.x+x]=0xff000000u;}
  auto moved=marker;moved.x+=position;blit(moved,palette,pixels,pitch);
 }
 //419640/4196b0; absent window50 is a known no-op. The two helper
 //arguments spill to single precision, with no new progress clamp.
 bool prepareNativeFactoryProduction(uint16_t progress,NativeFactoryProductionReadout& state,bool fillPresent=true,bool backgroundPresent=true,bool markerPresent=true)const{
  if(!fillPresent)return true;const SidebarImage* fill=nullptr;const SidebarImage* marker=nullptr;const SidebarImage* background=nullptr;for(const auto& item:images){if(item.id==50)fill=&item;if(item.id==51)marker=&item;if(item.id==49)background=&item;}
  if(!fill||fill->width<0||fill->width>32767)return false;auto next=state;
  const int32_t gain=nativeFloatCallInteger(static_cast<long double>(float(int32_t(uint32_t(fill->width)<<16)))*float(3.8146972e-08)*65536.0L);
  const int32_t fixed=nativeFloatCallInteger(static_cast<long double>(float(gain))*float(int32_t(uint32_t(progress)<<16))*float(1.5258789e-05));
  const int position=fixed/65536;
  if(!next.known){if(!marker)return false;next.known=true;next.position=0;next.markerX=marker->x;}
  if(position!=next.position){if(!backgroundPresent||!markerPresent||!background||!marker)return false;next.redraw|=2u;next.backgroundFlags|=1u;next.markerFlags|=1u;next.markerX=healthShort(next.markerX+healthShort(position-next.position));next.position=position;}state=next;return true;
 }
 bool drawNativeFactoryProduction(const NativeFactoryProductionReadout& state,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  if(!state.known||palette.size()!=256||pitch<640*4)return false;const auto& fill=image(50);auto marker=image(51);marker.x=state.markerX;if(marker.x<0||marker.x+marker.width>640)return false;
  for(int y=0;y<fill.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+(fill.y+y)*pitch);for(int x=0;x<fill.width;x++)if(fill.states[0][y*fill.width+x])row[fill.x+x]=0xff000000u;}blit(marker,palette,pixels,pitch);return true;
 }
 //419a80 reads widget17/19 geometry;18 is centered at the new boundary.
 bool prepareNativeCarriedHealth(bool present,int16_t health,NativeCarriedHealthReadout& state)const{
  auto find=[&](int id)->const SidebarImage*{for(const auto& item:images)if(item.id==id)return &item;return nullptr;};const auto* filled=find(17);const auto* empty=find(19);const auto* marker=find(18);const auto* icon=find(present?15:6);
  if(!filled||!empty||!marker||!icon||filled->height<1||filled->height>32767||filled->states.empty()||empty->states.empty()||marker->states.empty()||icon->states.empty())return false;
  const auto& fill=present?*filled:*empty;auto next=state;const int offset=present?NativeCarriedHealthReadout::sourceOffset(health,filled->height):state.retainedOffset;
  next.known=true;next.redraw|=0x20;next.icon=present?15:6;next.fill=present?17:19;next.skip=offset;next.retainedOffset=present?offset:0;next.markerY=fill.y+offset-(marker->height>>1);next.dirty={fill.x,fill.y+offset,fill.width,fill.height-offset};state=next;return true;
 }
 bool drawNativeCarriedHealth(const NativeCarriedHealthReadout& state,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  if(!state.known)return false;const auto& fill=image(state.fill);const auto& marker=image(18);if(state.skip<0||state.skip>fill.height||state.markerY<0||state.markerY+marker.height>480)return false;
  blit(image(state.icon),palette,pixels,pitch);blit(fill,palette,pixels,pitch,0,state.skip);blit(marker,palette,pixels,pitch,0,0,marker.height,state.markerY);return true;
 }
 //419c60: present-window booleans are explicit source41a820 lookup results.
 //Absent windows retain old cached geometry; unknown providers refuse before here.
 bool prepareNativeFactoryStock(uint32_t stock,uint8_t interfaceEnabled,NativeFactoryStockReadout& state,bool fillPresent=true,bool backgroundPresent=true)const{
  const auto find=[&](int id)->const SidebarImage*{for(const auto& item:images)if(item.id==id)return &item;return nullptr;};const auto* fill=fillPresent?find(56):nullptr;const auto* background=backgroundPresent?find(57):nullptr;if((fillPresent&&(!fill||fill->width<1||fill->height<1||fill->width>640||fill->height>480||fill->states.empty()||fill->states[0].size()!=size_t(fill->width)*fill->height))||(backgroundPresent&&(!background||background->states.empty()||background->states[0].size()!=size_t(background->width)*background->height)))return false;auto next=state;next.known=true;next.redraw|=0x14;next.redrawMask|=0x14;if(background&&interfaceEnabled){next.backgroundFlags|=1;next.backgroundMask|=1;}if(fill){next.rows=std::min(fill->height,int((stock&65535u)*uint32_t(fill->height))/20);next.skip=fill->height-next.rows;next.sourceOffset=next.skip*fill->width;next.reserved=0;next.dirty={fill->x,fill->y+next.skip,fill->width,next.rows};next.fillKnown=true;}state=next;return true;
 }
 bool drawNativeFactoryStock(const NativeFactoryStockReadout& state,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{if(!state.known)return false;if(state.fillKnown){const auto& fill=image(56);if(state.skip<0||state.rows<0||state.skip+state.rows!=fill.height||state.sourceOffset!=state.skip*fill.width||state.dirty!=std::array<int,4>{fill.x,fill.y+state.skip,fill.width,state.rows})return false;}if((state.backgroundMask&state.backgroundFlags&1u)!=0)blit(image(57),palette,pixels,pitch);if(state.fillKnown)blit(image(56),palette,pixels,pitch,0,state.skip,state.rows);return true;}
 void bar(int fillId,int markerId,int value,int maximum,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  const auto& fill=image(fillId);const auto& marker=image(markerId);const int skip=fill.height-(fill.height*std::clamp(value,0,maximum))/maximum;
  blit(fill,palette,pixels,pitch,0,skip);blit(marker,palette,pixels,pitch,0,0,marker.height,fill.y+skip-marker.height/2);
 }
 static bool worldPoint(int x,int y,bool sidebarVisible=true){return x>=(sidebarVisible?168:8)&&x<W-8&&y>=8&&y<472;}
};
GameplaySidebar decodeGameplaySidebar(const std::vector<uint8_t>& bytes){
 if(bytes.size()<16||bytes.size()>512*1024||std::memcmp(bytes.data(),"TNSB",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+12)!=0)throw std::runtime_error("Invalid gameplay sidebar header");
 const int count=le32(bytes.data()+8);if(count!=37)throw std::runtime_error("Invalid gameplay sidebar image count");size_t p=16;GameplaySidebar out;
 auto integer=[&](){if(p>bytes.size()||bytes.size()-p<4)throw std::runtime_error("Truncated gameplay sidebar record");const int v=int32_t(le32(bytes.data()+p));p+=4;return v;};
 for(int n=0;n<count;n++){
  if(bytes.size()-p<4)throw std::runtime_error("Truncated gameplay sidebar tag");SidebarImage i;i.tag=std::string(reinterpret_cast<const char*>(bytes.data()+p),4);p+=4;i.id=integer();i.x=integer();i.y=integer();i.width=integer();i.height=integer();const int states=integer();
  if(i.id< -4||i.id>57||i.x<0||i.y<0||i.width<1||i.height<1||i.width>640||i.height>480||i.x>640-i.width||i.y>480-i.height||states!=(i.id<0?1:i.id==23?0:6))throw std::runtime_error("Invalid gameplay sidebar rectangle/state");
  for(const auto& previous:out.images)if(previous.id==i.id)throw std::runtime_error("Duplicate gameplay sidebar id");
  for(int s=0;s<states;s++){const int length=integer();if(length<0||(length&&length!=i.width*i.height)||size_t(length)>bytes.size()-p)throw std::runtime_error("Invalid gameplay sidebar pixel extent");i.states.emplace_back(bytes.begin()+p,bytes.begin()+p+length);p+=length;}
  if(i.id<0&&i.states[0].empty())throw std::runtime_error("Missing gameplay sidebar frame pixels");out.images.push_back(std::move(i));
 }
 if(p!=bytes.size())throw std::runtime_error("Trailing gameplay sidebar bytes");
 const std::array<std::array<int,5>,4> frame{{{{-1,0,0,168,480}},{{-2,168,0,472,8}},{{-3,168,472,472,8}},{{-4,632,8,8,464}}}};
 for(const auto& r:frame){const auto& i=out.image(r[0]);if(i.x!=r[1]||i.y!=r[2]||i.width!=r[3]||i.height!=r[4])throw std::runtime_error("Unsupported gameplay sidebar frame layout");}return out;
}
GameplaySidebar loadGameplaySidebar(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-gameplay-sidebar.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing gameplay sidebar cache; run build-world.ps1");return decodeGameplaySidebar(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
void sidebarMinimapTrimTests(const GameplaySidebar& sidebar){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i)*0x010101;const int pitch=640*4+16;const uint32_t sentinel=0xff12ab9e;std::vector<uint32_t> actual((pitch/4)*480,sentinel),expected=actual;sidebar.minimapTrim(palette,actual.data(),pitch);const auto& panel=sidebar.image(-1);for(int y=8;y<152;y++)for(int x=8;x<152;x++){const double a=(x+.5-80)/72,b=(y+.5-8)/72,wx=(b+a)/2,wz=(b-a)/2;if(!(wx>=0&&wz>=0&&wx<1&&wz<1))expected[y*(pitch/4)+x]=palette[panel.states[0][y*panel.width+x]];}for(int id:{24,25,26,27,52,53,54,55}){const auto& image=sidebar.image(id);for(int y=0;y<image.height;y++)for(int x=0;x<image.width;x++){const auto color=image.states[0][y*image.width+x];if(color)expected[(image.y+y)*(pitch/4)+image.x+x]=palette[color];}}check(actual==expected,"Minimap trim restores original panel outside independently projected diamond and both source corner-art layers");check(actual[80*(pitch/4)+80]==sentinel&&actual[16*(pitch/4)+80]==sentinel,"Trim preserves the live map center and north interior rather than redrawing a replacement map");check(actual[8*(pitch/4)+8]==palette[panel.states[0][8*168+8]]&&actual[151*(pitch/4)+151]==palette[panel.states[0][151*168+151]],"Original stone corners survive the map's prior black rectangle");auto saved=actual;sidebar.minimapTrim(palette,actual.data(),pitch);check(actual==saved,"Repeated map presentation does not accumulate or mutate original trim");bool outside=true;for(int y=0;y<480;y++)for(int x=0;x<pitch/4;x++)if(x<8||x>=155||y<8||y>=152)outside&=actual[y*(pitch/4)+x]==sentinel;check(outside,"Decorative trim preserves the gameplay aperture, other sidebar controls and padded pitch");std::cout<<checks<<" original minimap panel-trim and corner-art checks passed\n";}
void sidebarGroupPointerTests(SDL_Window* window,SDL_Renderer* renderer){const auto sidebar=loadGameplaySidebar();int checks=0;for(int group=0;group<6;group++){const auto& swatch=sidebar.image(group);SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.windowID=SDL_GetWindowID(window);event.button.button=SDL_BUTTON_LEFT;if(!SDL_RenderCoordinatesToWindow(renderer,swatch.x+swatch.width/2.0f,swatch.y+swatch.height/2.0f,&event.button.x,&event.button.y)||sidebar.swatchEvent(renderer,event)!=group)throw std::runtime_error("Scaled sidebar click must recall the corresponding native swatch");++checks;event.button.button=SDL_BUTTON_RIGHT;if(sidebar.swatchEvent(renderer,event)!=-1)throw std::runtime_error("Magnet button must not recall a sidebar group");++checks;}std::cout<<checks<<" native sidebar group pointer transform checks passed\n";}
int sidebarTests(const GameplaySidebar& sidebar){
 sidebarMinimapTrimTests(sidebar);
 int checks=0;auto check=[&](bool ok){checks++;if(!ok)throw std::runtime_error("Gameplay sidebar regression");};
 std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i)*0x010101u;
 constexpr uint32_t sentinel=0xfffe12a9u;const int pitch=W*4+16;std::vector<uint32_t> pixels((pitch/4)*480,sentinel);sidebar.draw(palette,pixels.data(),pitch);
 for(int y=0;y<480;y++)for(int x=0;x<W;x++){if(GameplaySidebar::worldPoint(x,y))check(pixels[y*(pitch/4)+x]==sentinel);else check(pixels[y*(pitch/4)+x]!=sentinel);}
 for(int y=0;y<480;y++)for(int x=W;x<pitch/4;x++)check(pixels[y*(pitch/4)+x]==sentinel);
 for(const auto& image:sidebar.images){check(image.states.size()==size_t(image.id<0?1:image.id==23?0:6));for(const auto& state:image.states)check(state.empty()||state.size()==size_t(image.width*image.height));}
 // Selected swatches use recovered BODY2; all other swatches retain BODY0.
 for(int selected=-1;selected<6;selected++){std::fill(pixels.begin(),pixels.end(),sentinel);sidebar.swatches(palette,pixels.data(),pitch,selected);bool matches=true;for(int group=0;group<6;group++){const auto& swatch=sidebar.image(group);const auto& state=swatch.states[group==selected?2:0];for(int y=0;y<swatch.height;y++)for(int x=0;x<swatch.width;x++){const auto color=state[y*swatch.width+x];matches&=pixels[(swatch.y+y)*(pitch/4)+swatch.x+x]==(color?palette[color]:sentinel);}check(sidebar.swatchAt(swatch.x+swatch.width/2,swatch.y+swatch.height/2)==group);}check(matches);check(sidebar.swatchAt(80,80)==-1&&sidebar.swatchAt(300,200)==-1);}
 // Keyed widgets leave their zero pixels untouched, including padded pitch.
 for(const auto& i:sidebar.images)if(i.id>=0&&!i.states.empty()&&!i.states[0].empty()){
  std::fill(pixels.begin(),pixels.end(),sentinel);sidebar.blit(i,palette,pixels.data(),pitch);for(int y=0;y<i.height;y++)for(int x=0;x<i.width;x++){const int index=i.states[0][y*i.width+x];check(pixels[(i.y+y)*(pitch/4)+i.x+x]==(index?palette[index]:sentinel));}
 }
 for(int value:{0,512,1024}){std::fill(pixels.begin(),pixels.end(),sentinel);sidebar.bar(17,18,value,1024,palette,pixels.data(),pitch);const auto& fill=sidebar.image(17);const int skip=fill.height-fill.height*value/1024;check(skip>=0&&skip<=175);}
 // Known source fixed-point results differ from rounding a width percentage.
 for(const auto value: {std::array<int,2>{0,0},{200,63},{399,127}}){std::fill(pixels.begin(),pixels.end(),sentinel);SidebarReadouts r;r.production=value[0];sidebar.draw(palette,pixels.data(),pitch,r);const auto& marker=sidebar.image(51);bool matches=true;for(int y=0;y<marker.height;y++)for(int x=0;x<marker.width;x++){const auto color=marker.states[0][y*marker.width+x];if(color)matches&=pixels[(marker.y+y)*(pitch/4)+marker.x+value[1]+x]==palette[color];}check(matches);}
 auto outside=sidebar.image(51);outside.x=640;bool rejected=false;try{sidebar.blit(outside,palette,pixels.data(),pitch);}catch(const std::exception&){rejected=true;}check(rejected);
 {const auto previous=pixels;std::fill(pixels.begin(),pixels.end(),sentinel);sidebar.production(200,palette,pixels.data(),pitch);const auto& fill=sidebar.image(50);const auto& marker=sidebar.image(51);bool black=true;int checked=0;for(int y=0;y<fill.height;y++)for(int x=0;x<fill.width;x++){const int px=fill.x+x,py=fill.y+y,mx=px-marker.x-63,my=py-marker.y;if(mx>=0&&mx<marker.width&&my>=0&&my<marker.height&&marker.states[0][my*marker.width+mx])continue;const bool covered=fill.states[0][y*fill.width+x]!=0;black&=pixels[py*(pitch/4)+px]==(covered?0xff000000u:sentinel);if(covered)++checked;}check(black&&checked>500);pixels=previous;}
 {const auto full=pixels;std::fill(pixels.begin(),pixels.end(),sentinel);sidebar.drawFrame(palette,pixels.data(),pitch,false);bool aperture=true,frameSame=true,padding=true;size_t written=0;for(int y=0;y<480;y++)for(int x=0;x<pitch/4;x++){const auto v=pixels[size_t(y)*(pitch/4)+x];if(x>=W){padding=padding&&v==sentinel;continue;}if(GameplaySidebar::worldPoint(x,y,false))aperture=aperture&&v==sentinel;else{frameSame=frameSame&&v==full[size_t(y)*(pitch/4)+x];++written;}}check(aperture&&frameSame&&padding&&written==size_t(16*W+7424));check(pixels[250*(pitch/4)+100]==sentinel&&!GameplaySidebar::worldPoint(100,250)&&GameplaySidebar::worldPoint(100,250,false));}
 for(int x:{167,168,W-9,W-8})for(int y:{7,8,471,472})check(GameplaySidebar::worldPoint(x,y)==(x>=168&&x<W-8&&y>=8&&y<472));return checks;
}
