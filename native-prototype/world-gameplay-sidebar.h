#pragma once
// Original 0:0 four-era interface artwork. Widgets use the zero-key path observed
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
//416ec0/4170e0: transient draw commands, never a second actor-health owner.
//Part presence and foreignStyle are results of the original UID and
//!437920 && 482fc0(part)!=player+5 queries, supplied by the caller.
struct NativeInspectionHealthReadout {
 struct Part {bool present=true;int16_t health=0;bool foreignStyle=false;};
 struct Span {int left=0,top=0,right=0,bottom=0;uint8_t color=0;};
 int members=0;std::vector<Span> spans;
};
//Original TBGC/41b470 parameters. A separate companion retains TNSBv1
//compatibility for the existing installed executable and its shared cache.
struct NativeSidebarMiniatureStyle {bool known=false;uint8_t shadowColor=0,offsetX=0,offsetY=0;static constexpr int pitch=736,rows=552;};
NativeSidebarMiniatureStyle decodeSidebarMiniatureStyle(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=20||std::memcmp(bytes.data(),"TNMS",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)>255||le32(bytes.data()+12)>255||le32(bytes.data()+16)>255)throw std::runtime_error("Invalid original sidebar miniature style");
 return {true,uint8_t(le32(bytes.data()+8)),uint8_t(le32(bytes.data()+12)),uint8_t(le32(bytes.data()+16))};
}
//4194c0 reads two overlapping byte-indexed windows in the pinned image.
//All256 source indices are meaningful reads, not eight-entry clamping.
struct NativeSidebarHealthLookup {bool known=false;std::array<uint8_t,264> bytes{};};
NativeSidebarHealthLookup decodeSidebarHealthLookup(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=272||std::memcmp(bytes.data(),"TNHC",4)||le32(bytes.data()+4)!=1)throw std::runtime_error("Invalid original sidebar HEALTH lookup");
 NativeSidebarHealthLookup out;std::copy(bytes.begin()+8,bytes.end(),out.bytes.begin());out.known=true;return out;
}
struct SidebarReadouts {
 // Unknown/absent is -1. No damage, bird-health or Partomatic simulation is
 // invented by this artwork layer. Original carried-object health max is1024;
 // Partomatic max6144 is recovered at419d8f. Bird health is not bound here.
 int carriedHealth=-1,partomaticHealth=-1;
 int stock=-1,production=-1,controlGroup=-1,inspectionBackground=0;
 const NativeCarriedHealthReadout* nativeCarried=nullptr;
};
struct GameplaySidebar {
 int era=0;std::vector<SidebarImage> images,hiddenBorders;NativeSidebarMiniatureStyle miniatureStyle;NativeSidebarHealthLookup healthLookup;
 const SidebarImage& image(int id)const{for(const auto& i:images)if(i.id==id)return i;throw std::runtime_error("Missing gameplay sidebar image");}
 void blit(const SidebarImage& i,const std::vector<uint32_t>& palette,void* pixels,int pitch,int state=0,int skip=0,int rows=-1,int destinationY=-1)const{
  if(state<0||state>=int(i.states.size())||i.states[state].empty())return;
  const int count=rows<0?i.height-skip:rows,dy=destinationY<0?i.y+skip:destinationY;
  if(i.x<0||i.width<1||i.x>640-i.width||skip<0||count<0||skip+count>i.height||dy<0||dy+count>480||palette.size()!=256||pitch<640*4)throw std::runtime_error("Invalid sidebar draw span");
  for(int y=0;y<count;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+(dy+y)*pitch);for(int x=0;x<i.width;x++){const uint8_t index=i.states[state][(y+skip)*i.width+x];if(i.id<0||index)row[i.x+x]=palette[index];}}
 }
 int swatchAt(int x,int y)const{for(int group=0;group<6;group++){const auto& swatch=image(group);if(x>=swatch.x&&x<swatch.x+swatch.width&&y>=swatch.y&&y<swatch.y+swatch.height)return group;}return -1;}
 int swatchEvent(SDL_Renderer* renderer,const SDL_Event& event,int xOffset=0)const{if(event.type!=SDL_EVENT_MOUSE_BUTTON_DOWN||event.button.button!=SDL_BUTTON_LEFT)return -1;auto logical=event;if(!SDL_ConvertEventToRenderCoordinates(renderer,&logical))throw std::runtime_error(SDL_GetError());return swatchAt(int(logical.button.x)-xOffset,int(logical.button.y));}
 void swatches(const std::vector<uint32_t>& palette,void* pixels,int pitch,int selected=-1)const{for(int group=0;group<6;group++)blit(image(group),palette,pixels,pitch,group==selected?2:0);}
 void drawFrame(const std::vector<uint32_t>& palette,void* pixels,int pitch,bool sidebarVisible=true)const{
  if(!sidebarVisible){
   if(hiddenBorders.size()!=4||palette.size()!=256||pitch<W*4)throw std::runtime_error("Missing original panel-hidden border artwork");
   if(W==640){for(const auto& border:hiddenBorders)blit(border,palette,pixels,pitch);return;}
   //Retain both original corner caps and repeat only the interior for the
   //existing widescreen modernization. The source strips stay unmodified.
   for(int n:{0,1}){const auto& strip=hiddenBorders[n];for(int y=0;y<strip.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(strip.y+y)*pitch);for(int x=0;x<W;x++){const int source=x<8?x:x>=W-8?640-(W-x):8+(x-8)%624;row[x]=palette[strip.states[0][size_t(y)*640+source]];}}}
   for(int n:{2,3}){const auto& edge=hiddenBorders[n];for(int y=0;y<edge.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(edge.y+y)*pitch);for(int x=0;x<8;x++)row[(n==2?0:W-8)+x]=palette[edge.states[0][size_t(y)*8+x]];}}return;
  }
  if(W==640)for(int id=-2;id>=-4;id--)blit(image(id),palette,pixels,pitch);
  else{
   if(palette.size()!=256||pitch<W*4)throw std::runtime_error("Invalid widescreen sidebar target");
   for(int id:{-2,-3}){const auto& strip=image(id);for(int y=0;y<strip.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(strip.y+y)*pitch);for(int x=strip.x;x<W;x++){const int source=x>=W-8?strip.width-(W-x):(x-strip.x)%(strip.width-8);row[x]=palette[strip.states[0][size_t(y)*strip.width+source]];}}}
   const auto& edge=image(-4);for(int y=0;y<edge.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(edge.y+y)*pitch);for(int x=0;x<edge.width;x++)row[W-8+x]=palette[edge.states[0][size_t(y)*edge.width+x]];}
  }
  blit(image(-1),palette,pixels,pitch);
 }
 void draw(const std::vector<uint32_t>& palette,void* pixels,int pitch,SidebarReadouts readouts={})const{
  drawFrame(palette,pixels,pitch);
  // The menu/zoom controls and empty inspection backgrounds are original
  // artwork only. They do not expose unimplemented gameplay commands.
  //41a210 changes the background pointer only when that artwork state exists.
  //The shipped TABG has no alternate state: retain its original parchment.
  const auto& background=image(12);int state=readouts.inspectionBackground;if(state<0||state>=int(background.states.size())||background.states[state].empty())state=0;
  blit(background,palette,pixels,pitch,state);for(int id:{16,6,49})if(id!=6||!readouts.nativeCarried)blit(image(id),palette,pixels,pitch);swatches(palette,pixels,pitch,readouts.controlGroup);
  if(readouts.production<0)blit(image(51),palette,pixels,pitch);else production(readouts.production,palette,pixels,pitch);
  if(readouts.stock>=0){blit(image(57),palette,pixels,pitch);const auto& fill=image(56);const int count=std::min(fill.height,int(uint16_t(readouts.stock))*fill.height/20);blit(fill,palette,pixels,pitch,0,fill.height-count,count);}
  if(readouts.nativeCarried){if(!drawNativeCarriedHealth(*readouts.nativeCarried,palette,pixels,pitch))throw std::runtime_error("Unknown native carried-health draw state fill="+std::to_string(readouts.nativeCarried->fill)+" skip="+std::to_string(readouts.nativeCarried->skip)+" markerY="+std::to_string(readouts.nativeCarried->markerY)+" fillHeight="+std::to_string(image(readouts.nativeCarried->fill).height)+" markerHeight="+std::to_string(image(18).height));}
  else if(readouts.carriedHealth>=0){blit(image(15),palette,pixels,pitch);bar(17,18,readouts.carriedHealth,1024,palette,pixels,pitch);}
  if(readouts.partomaticHealth>=0){blit(image(45),palette,pixels,pitch);bar(46,47,readouts.partomaticHealth,6144,palette,pixels,pitch);}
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
 // Native map rendering is followed by sidebar controls. Restore the
 // original panel outside the diamond, then its two corner-widget layers.
 void minimapTrim(const std::vector<uint32_t>& palette,void* pixels,int pitch)const{if(palette.size()!=256||pitch<640*4)throw std::runtime_error("Invalid minimap trim target");const auto& panel=image(-1);for(int y=8;y<152;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+y*pitch);for(int x=8;x<152;x++)if(x+y<87||x+y>=231||y-x< -72||y-x>=72)row[x]=palette[panel.states[0][size_t(y)*panel.width+x]];}for(int id:{24,25,26,27,52,53,54,55})blit(image(id),palette,pixels,pitch);}
 //41b470: copy the top-left source framebuffer region, preserve its
 //zero/ff distinction, then cast the source's in-place x-major shadow.
 bool composeNativeMiniature(const std::vector<uint8_t>& framebuffer,ScenerySprite& output)const{
  const auto& window=image(13);const int width=window.width,height=window.height;
  if(!miniatureStyle.known||width<1||width>255||height<1||height>255||framebuffer.size()!=size_t(NativeSidebarMiniatureStyle::pitch)*NativeSidebarMiniatureStyle::rows)return false;
  ScenerySprite next{width,height,std::vector<uint8_t>(size_t(width)*height),std::vector<uint8_t>(size_t(width)*height)};
  for(int x=0;x<width;x++)for(int y=0;y<height;y++){const uint8_t color=framebuffer[size_t(y)*NativeSidebarMiniatureStyle::pitch+x];next.pixels[size_t(y)*width+x]=color==0?0x71:color==255?0:color;}
  const int dx=miniatureStyle.offsetX,dy=miniatureStyle.offsetY;const uint8_t shadow=miniatureStyle.shadowColor;
  for(int x=0;x<width-dx;x++)for(int y=0;y<height-dy;y++){const uint8_t color=next.pixels[size_t(y)*width+x];auto& target=next.pixels[size_t(y+dy)*width+x+dx];if(color&&color!=shadow&&!target)target=shadow;}
  for(size_t i=0;i<next.pixels.size();i++)next.coverage[i]=uint8_t(next.pixels[i]!=0);
  output=std::move(next);return true;
 }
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
 //419e20/60/e0/fa0 divide positive signed health by1024;419f20
 //uses direct child health (class30 resolves first child)/2048.419ea0 multiplies by
 //the shipped double at61f530 then __ftol (truncate, not nearest-even).
 bool inspectionHealthWidth(int actorClass,int resourceVariant,int16_t health,int& result)const{
  const int width=image(23).width;result=0;if(health<=0)return actorClass==0||actorClass==2||actorClass==9||(actorClass>=30&&actorClass<=34);
  switch(actorClass){case 0:case 2:result=width*int(health)/1024;return true;
   case 9:if(resourceVariant==0||resourceVariant==4)result=width*int(health)/1024;return true;
   case 30:case 31:case 32:case 33:result=width*int(health)/2048;return true;
   case 34:result=int(static_cast<long double>(width*int(health))*0.00009765625);return true;
   default:return false;}
 }
 //Both calls to41aae0 in each rectangle return TWND height; they are
 //not rectangle clamps. Preserve source overflow and empty-span behavior.
 bool prepareNativeSingleHealth(int actorClass,int resourceVariant,int16_t resolvedHealth,bool highResolution,NativeInspectionHealthReadout& state)const{
  int width=0;if(actorClass==2||!inspectionHealthWidth(actorClass,resourceVariant,resolvedHealth,width))return false;
  const auto& bar=image(23);const int top=bar.y+image(13).height-(highResolution?20:10)-(highResolution?5:2);
  NativeInspectionHealthReadout next;next.spans={{bar.x,top,bar.x+width,top+bar.height,0xc1},{bar.x+width,top,bar.x+bar.width,top+bar.height,0x66}};state=std::move(next);return true;
 }
 bool prepareNativeTankHealth(const std::vector<NativeInspectionHealthReadout::Part>& parts,bool neutralOwner,uint8_t relativeSwatch,bool highResolution,NativeInspectionHealthReadout& state)const{
  //419490/4194c0 use an unsigned-byte relative index into actual image
  //bytes. Neutral ownership retains its separate4e/55 pair.
  if(parts.size()>127||(!neutralOwner&&!healthLookup.known))return false;
  const auto& bar=image(23);const uint8_t a=neutralOwner?0x4e:healthLookup.bytes[relativeSwatch],b=neutralOwner?0x55:healthLookup.bytes[size_t(relativeSwatch)+8];
  NativeInspectionHealthReadout next;next.members=int(parts.size());int width=0;
  for(size_t i=0;i<parts.size();i++){
   const auto& part=parts[i];if(part.present&&!inspectionHealthWidth(2,0,part.health,width))return false;
   const int top=bar.y+image(13).height-int(i+1)*(highResolution?18:10)-(highResolution?5:2);
   next.spans.push_back({bar.x,top,bar.x+width,top+bar.height,b});
   const int end=part.present&&part.foreignStyle?bar.width/2:bar.width;
   next.spans.push_back({bar.x+width,top,bar.x+end,top+bar.height,a});
  }
  state=std::move(next);return true;
 }
 bool drawNativeInspectionHealth(const NativeInspectionHealthReadout& state,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  if(!pixels||palette.size()!=256||pitch<W*4)return false;
  //41b230 ignores reversed/empty spans. Validate every nonempty span before
  //drawing so malformed providers cannot leave a half-written inspection.
  for(const auto& r:state.spans)if(r.left<r.right&&r.top<r.bottom&&(r.left<0||r.top<0||r.right>W||r.bottom>480))return false;
  for(const auto& r:state.spans){if(r.left<r.right&&r.top<r.bottom){for(int y=r.top;y<r.bottom;y++){
   auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(y)*pitch);
   std::fill(row+r.left,row+r.right,palette[r.color]);
  }}}
  return true;
 }
 void bar(int fillId,int markerId,int value,int maximum,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  const auto& fill=image(fillId);const auto& marker=image(markerId);const int skip=fill.height-(fill.height*std::clamp(value,0,maximum))/maximum;
  blit(fill,palette,pixels,pitch,0,skip);blit(marker,palette,pixels,pitch,0,0,marker.height,fill.y+skip-marker.height/2);
 }
 static bool worldPoint(int x,int y,bool sidebarVisible=true){return x>=(sidebarVisible?168:8)&&x<W-8&&y>=8&&y<472;}
};
GameplaySidebar decodeGameplaySidebar(const std::vector<uint8_t>& bytes){
 if(bytes.size()<16||bytes.size()>512*1024||std::memcmp(bytes.data(),"TNSB",4)||!((le32(bytes.data()+4)==1&&le32(bytes.data()+12)==0)||(le32(bytes.data()+4)==2&&le32(bytes.data()+12)>=1&&le32(bytes.data()+12)<=3)))throw std::runtime_error("Invalid gameplay sidebar header");
 const int count=le32(bytes.data()+8);if(count!=(le32(bytes.data()+12)==1?42:37))throw std::runtime_error("Invalid gameplay sidebar image count");size_t p=16;GameplaySidebar out;out.era=int(le32(bytes.data()+12));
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
std::vector<SidebarImage> decodeSidebarHiddenBorders(const std::vector<uint8_t>& bytes,int era){
 if(bytes.size()!=17744||std::memcmp(bytes.data(),"TNBR",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=uint32_t(era)||le32(bytes.data()+12)!=4)throw std::runtime_error("Invalid original panel-hidden border cache");const std::array<std::array<int,4>,4> rectangles{{{{0,0,640,8}},{{0,472,640,8}},{{0,8,8,464}},{{632,8,8,464}}}};size_t p=16;std::vector<SidebarImage> out;for(int n=0;n<4;n++){for(int field=0;field<4;field++)if(le32(bytes.data()+p+field*4)!=uint32_t(rectangles[n][field]))throw std::runtime_error("Unsupported original panel-hidden border geometry");p+=16;const auto& r=rectangles[n];SidebarImage image;image.tag="BRDN";image.id=-5-n;image.x=r[0];image.y=r[1];image.width=r[2];image.height=r[3];image.states.emplace_back(bytes.begin()+p,bytes.begin()+p+r[2]*r[3]);p+=size_t(r[2])*r[3];out.push_back(std::move(image));}return out;
}
GameplaySidebar loadGameplaySidebar(int era=0){if(era<0||era>3)throw std::runtime_error("Unsupported local-player interface era");const std::string prefix=std::array<const char*,4>{{"training1","medieval","industrial","future"}}[era];std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/"+prefix+"-gameplay-sidebar.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing gameplay sidebar cache; run build-world.ps1");auto out=decodeGameplaySidebar(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));std::ifstream borders(std::string(SDL_GetBasePath())+"world-assets/"+prefix+"-gameplay-border.bin",std::ios::binary);if(!borders)throw std::runtime_error("Missing original panel-hidden border cache; run build-world.ps1");out.hiddenBorders=decodeSidebarHiddenBorders(std::vector<uint8_t>((std::istreambuf_iterator<char>(borders)),{}),era);if(out.era!=era)throw std::runtime_error("Mismatched gameplay interface era");std::ifstream style(std::string(SDL_GetBasePath())+"world-assets/"+prefix+"-sidebar-miniature.bin",std::ios::binary);if(style)out.miniatureStyle=decodeSidebarMiniatureStyle(std::vector<uint8_t>((std::istreambuf_iterator<char>(style)),{}));std::ifstream health(std::string(SDL_GetBasePath())+"world-assets/training1-sidebar-health-lookup.bin",std::ios::binary);if(health)out.healthLookup=decodeSidebarHealthLookup(std::vector<uint8_t>((std::istreambuf_iterator<char>(health)),{}));return out;}
const GameplaySidebar& sharedGameplaySidebar(int era){if(era<0||era>3)throw std::runtime_error("Unsupported local-player interface era");static const std::array<GameplaySidebar,4> art{{loadGameplaySidebar(0),loadGameplaySidebar(1),loadGameplaySidebar(2),loadGameplaySidebar(3)}};return art[era];}

void sidebarMinimapTrimTests(const GameplaySidebar& sidebar){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i)*0x010101;const int pitch=640*4+16;const uint32_t sentinel=0xff12ab9e;std::vector<uint32_t> actual((pitch/4)*480,sentinel),expected=actual;sidebar.minimapTrim(palette,actual.data(),pitch);const auto& panel=sidebar.image(-1);for(int y=8;y<152;y++)for(int x=8;x<152;x++){const double a=(x+.5-80)/72,b=(y+.5-8)/72,wx=(b+a)/2,wz=(b-a)/2;if(!(wx>=0&&wz>=0&&wx<1&&wz<1))expected[y*(pitch/4)+x]=palette[panel.states[0][y*panel.width+x]];}for(int id:{24,25,26,27,52,53,54,55}){const auto& image=sidebar.image(id);for(int y=0;y<image.height;y++)for(int x=0;x<image.width;x++){const auto color=image.states[0][y*image.width+x];if(color)expected[(image.y+y)*(pitch/4)+image.x+x]=palette[color];}}check(actual==expected,"Minimap trim restores original panel outside independently projected diamond and both source corner-art layers");check(actual[80*(pitch/4)+80]==sentinel&&actual[16*(pitch/4)+80]==sentinel,"Trim preserves the live map center and north interior rather than redrawing a replacement map");check(actual[8*(pitch/4)+8]==palette[panel.states[0][8*168+8]]&&actual[151*(pitch/4)+151]==palette[panel.states[0][151*168+151]],"Original stone corners survive the map's prior black rectangle");auto saved=actual;sidebar.minimapTrim(palette,actual.data(),pitch);check(actual==saved,"Repeated map presentation does not accumulate or mutate original trim");bool outside=true;for(int y=0;y<480;y++)for(int x=0;x<pitch/4;x++)if(x<8||x>=155||y<8||y>=152)outside&=actual[y*(pitch/4)+x]==sentinel;check(outside,"Decorative trim preserves the gameplay aperture, other sidebar controls and padded pitch");std::cout<<checks<<" original minimap panel-trim and corner-art checks passed\n";}
void sidebarGroupPointerTests(SDL_Window* window,SDL_Renderer* renderer){const auto sidebar=loadGameplaySidebar();int checks=0;for(int group=0;group<6;group++){const auto& swatch=sidebar.image(group);SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.windowID=SDL_GetWindowID(window);event.button.button=SDL_BUTTON_LEFT;if(!SDL_RenderCoordinatesToWindow(renderer,swatch.x+swatch.width/2.0f,swatch.y+swatch.height/2.0f,&event.button.x,&event.button.y)||sidebar.swatchEvent(renderer,event)!=group)throw std::runtime_error("Scaled sidebar click must recall the corresponding native swatch");++checks;event.button.button=SDL_BUTTON_RIGHT;if(sidebar.swatchEvent(renderer,event)!=-1)throw std::runtime_error("Magnet button must not recall a sidebar group");++checks;}std::cout<<checks<<" native sidebar group pointer transform checks passed\n";}
void sidebarMiniatureCompositionTests(const GameplaySidebar& sidebar){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 check(sidebar.miniatureStyle.known&&sidebar.miniatureStyle.shadowColor==92&&sidebar.miniatureStyle.offsetX==5&&sidebar.miniatureStyle.offsetY==3,"Prepared STON TBGC style retains original low-byte color and offsets");
 std::vector<uint8_t> frame(size_t(736)*552,255);frame[0]=0;frame[1]=7;frame[2]=92;frame[3]=8;frame[3*736+6]=9;frame[736]=35;frame[736+48]=200;frame[199*736+47]=31;
 const auto original=frame;ScenerySprite out{1,1,{23},{1}};
 check(sidebar.composeNativeMiniature(frame,out)&&out.width==48&&out.height==200&&frame==original,"Native composition reads the source pitch without changing framebuffer or TWND size");
 //Independent golden pixels: raw0 is opaque71; ff is keyed0. Existing
 //opaque pixels block shadow, existing92 pixels do not cast another one.
 std::vector<uint8_t> expected(48*200);expected[0]=0x71;expected[1]=7;expected[2]=92;expected[3]=8;expected[3*48+6]=9;expected[48]=35;expected[199*48+47]=31;expected[3*48+5]=92;expected[3*48+8]=92;expected[6*48+11]=92;expected[4*48+5]=92;
 check(out.pixels==expected,"Source copy and shadow produce exact keyed golden pixels without recursive shadow casting or reading row padding");
 bool coverage=true;for(size_t i=0;i<expected.size();i++)coverage&=out.coverage[i]==uint8_t(expected[i]!=0);check(coverage,"Coverage is derived after native zero/ff conversion and shadow composition");
 const auto saved=out;check(sidebar.composeNativeMiniature(frame,out)&&out.pixels==saved.pixels&&out.coverage==saved.coverage,"Repeated native composition cannot accumulate shadows");
 auto unknown=sidebar;unknown.miniatureStyle.known=false;check(!unknown.composeNativeMiniature(frame,out)&&out.pixels==saved.pixels,"Missing metadata refuses rather than inventing style defaults");
 auto shortFrame=frame;shortFrame.pop_back();check(!sidebar.composeNativeMiniature(shortFrame,out)&&out.pixels==saved.pixels,"Truncated native framebuffer refuses before replacing output");
 auto badWindow=sidebar;for(auto& image:badWindow.images)if(image.id==13)image.height=256;check(!badWindow.composeNativeMiniature(frame,out)&&out.pixels==saved.pixels,"Out-of-domain byte-counter dimensions refuse without a native wraparound loop");
 auto zeroOffset=sidebar;zeroOffset.miniatureStyle.offsetX=zeroOffset.miniatureStyle.offsetY=0;check(zeroOffset.composeNativeMiniature(frame,out)&&out.pixels[3*48+5]==0&&out.pixels[0]==0x71,"Zero native offsets retain opaque pixels and do not fabricate shadows");
 auto noShadow=sidebar;noShadow.miniatureStyle.offsetX=255;check(noShadow.composeNativeMiniature(frame,out)&&out.pixels[3*48+5]==0,"Source negative loop extent draws no shadow rather than underflowing allocation");
 const std::vector<uint8_t> good={'T','N','M','S',1,0,0,0,92,0,0,0,5,0,0,0,3,0,0,0};
 check(decodeSidebarMiniatureStyle(good).shadowColor==92,"Companion style uses bounded original bytes");
 for(int mode=0;mode<5;mode++){auto bad=good;if(mode==0)bad.pop_back();else if(mode==1)bad.push_back(0);else if(mode==2)bad[0]^=1;else if(mode==3)bad[4]=2;else bad[9]=1;bool refused=false;try{decodeSidebarMiniatureStyle(bad);}catch(const std::exception&){refused=true;}check(refused,"Malformed style companion refuses instead of reading past the original field contract");}
 std::cout<<checks<<" original sidebar miniature pixel/composition checks passed\n";
}
void sidebarInspectionHealthTests(const GameplaySidebar& sidebar){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 const int pitch=W*4+16;constexpr uint32_t sentinel=0xff123456;std::vector<uint32_t> palette(256),pixels(size_t(pitch/4)*480,sentinel);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i);
 NativeInspectionHealthReadout bars;
 check(sidebar.image(23).x==88&&sidebar.image(23).y==251&&sidebar.image(23).width==32&&sidebar.image(23).height==3&&sidebar.image(13).height==200,"Inspection uses actual STON HLTK and TWND geometry");
 for(const auto& v:std::vector<std::array<int,4>>{{0,0,1024,32},{0,0,511,15},{0,0,-1,0},{9,0,1024,32},{9,4,512,16},{9,1,1024,0},{30,0,2048,32},{31,0,1024,16},{32,0,1023,15},{33,0,4096,64},{34,0,10240,32},{34,0,10239,31}}){int width=-1;check(sidebar.inspectionHealthWidth(v[0],v[1],int16_t(v[2]),width)&&width==v[3],"Original inspected-object widths preserve class-specific divisor and truncation");}
 {int width=-1;check(!sidebar.inspectionHealthWidth(17,0,0,width)&&!sidebar.inspectionHealthWidth(17,0,1024,width),"Unrecovered actor classes cannot fabricate a zero-health inspection");}
 check(!sidebar.prepareNativeSingleHealth(2,0,1024,true,bars),"Tanks use the per-component traversal instead of a fabricated aggregate bar");
 check(sidebar.prepareNativeTankHealth({{true,512,false},{true,1024,false},{false,0,false}},false,0,true,bars)&&bars.members==3,"Tank bar traversal includes source missing-component slots");
 check(sidebar.drawNativeInspectionHealth(bars,palette,pixels.data(),pitch),"Actual inspection rectangles render to padded target");
 bool golden=true;for(int y=0;y<480;y++){for(int x=0;x<pitch/4;x++){
  uint32_t wanted=sentinel;if(x>=88&&x<120&&((y>=428&&y<431)||(y>=410&&y<413)||(y>=392&&y<395)))wanted=palette[(y>=428&&x>=104)?0x3e:0x36];
  golden&=pixels[size_t(y)*(pitch/4)+x]==wanted;
 }}
 check(golden,"Golden tank pixels retain per-part18-row spacing, three-row bars, previous width for missing UID and untouched world/padding");
 check(sidebar.prepareNativeTankHealth({{true,256,true}},true,255,true,bars)&&bars.spans[0].right==96&&bars.spans[0].color==0x55&&bars.spans[1].right==104&&bars.spans[1].color==0x4e,"Foreign part style halves only trailing endpoint; neutral color bypasses swatch index");
 const auto saved=bars.spans;auto unknown=sidebar;unknown.healthLookup.known=false;check(!unknown.prepareNativeTankHealth({{true,512,false}},false,8,true,bars)&&bars.spans.size()==saved.size()&&bars.spans[0].right==saved[0].right,"Unknown source lookup refuses without changing cached draw commands");
 check(unknown.prepareNativeTankHealth({{true,512,false}},true,255,true,bars)&&bars.spans[0].color==0x55&&bars.spans[1].color==0x4e,"Neutral owner uses original fixed colors even when the indexed lookup is unavailable");
 check(sidebar.healthLookup.known&&sidebar.healthLookup.bytes[0]==0x3e&&sidebar.healthLookup.bytes[8]==0x36&&sidebar.healthLookup.bytes[263]==110,"Prepared original HEALTH lookup retains its first overlapping source rows and full byte-indexed extent");
 check(sidebar.prepareNativeTankHealth({{true,512,false}},false,13,true,bars)&&bars.spans[0].color==0x55&&bars.spans[1].color==0x4e,"Actual owner1 default relative bucket13 reads original adjacent HEALTH colors rather than clamping to local swatches");
 for(int index=0;index<256;index++)check(sidebar.prepareNativeTankHealth({{true,512,false}},false,uint8_t(index),true,bars)&&bars.spans[0].color==sidebar.healthLookup.bytes[index+8]&&bars.spans[1].color==sidebar.healthLookup.bytes[index],"Every original unsigned-byte relative index reaches its source lookup bytes in real health draw commands");
 std::vector<uint8_t> encoded(272);std::memcpy(encoded.data(),"TNHC",4);encoded[4]=1;std::copy(sidebar.healthLookup.bytes.begin(),sidebar.healthLookup.bytes.end(),encoded.begin()+8);check(decodeSidebarHealthLookup(encoded).bytes==sidebar.healthLookup.bytes,"HEALTH lookup decoder retains the complete original byte windows");
 for(int mutation=0;mutation<3;mutation++){auto damaged=encoded;if(mutation==0)damaged.pop_back();else damaged[mutation==1?0:4]=0;bool refused=false;try{decodeSidebarHealthLookup(damaged);}catch(const std::exception&){refused=true;}check(refused,"Truncated or incompatible original HEALTH lookup refuses before use");}
 check(sidebar.prepareNativeSingleHealth(34,0,5120,true,bars)&&bars.members==0&&bars.spans[0].top==426&&bars.spans[0].right==104&&bars.spans[1].color==0x66,"Single class34 display uses20-row offset and its own palette/divisor");
 check(sidebar.prepareNativeTankHealth({{true,2048,true}},false,1,false,bars)&&bars.spans[0].top==439&&bars.spans[0].right==152&&bars.spans[1].right==104,"Source non-high-resolution spacing, overfull health and reversed remainder are preserved");
 check(sidebar.drawNativeInspectionHealth(bars,palette,pixels.data(),pitch),"Reversed source remainder is an empty draw, not a negative allocation");
 bars.spans.push_back({0,479,W+1,480,0});const auto before=pixels;check(!sidebar.drawNativeInspectionHealth(bars,palette,pixels.data(),pitch)&&pixels==before,"Invalid geometry refuses before writing any pixels");
 std::cout<<checks<<" original HEALTH inspection bar checks passed\n";
}
int sidebarTests(const GameplaySidebar& sidebar){
 sidebarMinimapTrimTests(sidebar);sidebarInspectionHealthTests(sidebar);sidebarMiniatureCompositionTests(sidebar);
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
 {std::fill(pixels.begin(),pixels.end(),sentinel);sidebar.drawFrame(palette,pixels.data(),pitch,false);bool aperture=true,sourceMatches=true,padding=true;size_t written=0;for(int y=0;y<480;y++)for(int x=0;x<pitch/4;x++){const auto v=pixels[size_t(y)*(pitch/4)+x];if(x>=W){padding=padding&&v==sentinel;continue;}if(GameplaySidebar::worldPoint(x,y,false))aperture=aperture&&v==sentinel;else ++written;}if(W==640)for(const auto& border:sidebar.hiddenBorders)for(int y=0;y<border.height;y++)for(int x=0;x<border.width;x++)sourceMatches&=pixels[size_t(border.y+y)*(pitch/4)+border.x+x]==palette[border.states[0][size_t(y)*border.width+x]];check(aperture&&sourceMatches&&padding&&written==size_t(16*W+7424));check(pixels[250*(pitch/4)+100]==sentinel&&!GameplaySidebar::worldPoint(100,250)&&GameplaySidebar::worldPoint(100,250,false));}

 for(int x:{167,168,W-9,W-8})for(int y:{7,8,471,472})check(GameplaySidebar::worldPoint(x,y)==(x>=168&&x<W-8&&y>=8&&y<472));return checks;
}
