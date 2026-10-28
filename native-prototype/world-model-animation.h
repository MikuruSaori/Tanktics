#pragma once
struct ModelEffectProgram {int selector=0,flags=0;std::vector<std::array<int,2>> frames;};
//Complete41e230/41e3b0 model descriptor catalog. Geometry readiness remains
//a separate endpoint; the first four banks require the native enabled-bank mask.
//41f7a0 selects requested banks from the scenario header (430da0 byte1),
//not from successful mesh I/O. Mode3/selection5 requests every bank.
struct NativeModelBankStartup {
 std::array<uint8_t,40> era{};
 static uint8_t select(uint8_t era,uint8_t mode,uint8_t selection,uint8_t previous=0){if(mode==3&&selection==5)return 31;const uint8_t masks[]={19,22,28,24};return era<4?masks[era]:uint8_t((previous&15u)|16u);}
 uint8_t banks(int level,uint8_t mode=0,uint8_t selection=0)const{if(level<0||level>=int(era.size()))throw std::runtime_error("Unknown native scenario model-bank header");return select(era[level],mode,selection);}
};
NativeModelBankStartup decodeNativeModelBankStartup(const std::vector<uint8_t>& bytes){
 if(bytes.size()!=332||std::memcmp(bytes.data(),"TNMB",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=40)throw std::runtime_error("Invalid native scenario model-bank catalog");NativeModelBankStartup out;for(int i=0;i<40;i++){const auto* row=bytes.data()+12+i*8;if(le32(row)!=uint32_t(i)||le32(row+4)>3)throw std::runtime_error("Mixed native scenario model-bank header");out.era[i]=uint8_t(le32(row+4));}return out;
}
const NativeModelBankStartup& sharedNativeModelBankStartup(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-model-banks.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native scenario model-bank catalog");return decodeNativeModelBankStartup(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
struct NativeModelGraphicCatalog {
 std::array<ModelEffectProgram,113> programs;
 const ModelEffectProgram* find(uint16_t selector,uint8_t enabledBanks)const{const int bank=selector>>12,index=selector&4095;const int counts[]={15,19,20,20,39},starts[]={0,15,34,54,74};if(bank>4||index>=counts[bank]||(bank<4&&!(enabledBanks&(1u<<bank))))return nullptr;return &programs[starts[bank]+index];}
};
NativeModelGraphicCatalog decodeNativeModelGraphicCatalog(const std::vector<uint8_t>& bytes){
 constexpr size_t start=16+113*16;if(bytes.size()!=start+906*8||std::memcmp(bytes.data(),"TNMC",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=113||le32(bytes.data()+12)!=906)throw std::runtime_error("Invalid native model clock catalog");NativeModelGraphicCatalog out;const int counts[]={15,19,20,20,39};int row=0,frame=0;for(int bank=0;bank<5;bank++)for(int index=0;index<counts[bank];index++,row++){const auto* data=bytes.data()+16+row*16;auto& program=out.programs[row];const auto flags=le32(data+4),count=le32(data+8);if(le32(data)!=uint32_t((bank<<12)|index)||flags>255||count!=(flags>>1)||le32(data+12)!=uint32_t(frame)||count>906u-uint32_t(frame))throw std::runtime_error("Mixed native model clock descriptor");program.selector=(bank<<12)|index;program.flags=int(flags);for(uint32_t i=0;i<count;i++,frame++){const auto* value=bytes.data()+start+frame*8;const int32_t model=int32_t(le32(value));const uint32_t dwell=le32(value+4);if(model<int16_t(-32768)||model>32767||dwell>255)throw std::runtime_error("Mixed native model clock frame");program.frames.push_back({model,int(dwell)});}}if(frame!=906)throw std::runtime_error("Incomplete native model clock frames");return out;
}
const NativeModelGraphicCatalog& sharedNativeModelGraphicCatalog(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-model-clocks.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native model clock catalog");return decodeNativeModelGraphicCatalog(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
//46e060 supplies dynamic texture-family bases, independently of archive
//page numbering or whether a cached primitive is currently drawn.
struct NativeCachedSpriteTextureLayout {
 std::array<uint16_t,5> bases{};int32_t cameraScale=0,geometryScale=0;
 static NativeCachedSpriteTextureLayout fromBanks(uint8_t banks,bool high){NativeCachedSpriteTextureLayout out;const int low[]{2,3,3,3};int total=0;for(int bank=0;bank<4;bank++){out.bases[bank]=uint16_t(total);if(banks&(1u<<bank))total+=high?5:low[bank];}out.bases[4]=uint16_t(total);out.cameraScale=high?0x21f0ed:0x10f876;out.geometryScale=high?65536:32768;return out;}
};
struct NativeCachedSpriteDefinition {
 uint16_t localTexture=0;std::array<uint8_t,4> uv{};uint8_t family=4,extraFlags=0;
 static uint8_t sourceFamily(int id){return id==0||id==189||(id>=72&&id<=86)?0:id==1||id==2||id==190||(id>=94&&id<=109)?1:id==3||id==4||id==191||id==113||(id>=117&&id<=137)?2:(id>=5&&id<=7)||id==192||(id>=140&&id<=164)?3:4;}
 int width()const{return int(uv[2])-int(uv[0])+1;}int height()const{return int(uv[3])-int(uv[1])+1;}
};
struct NativeCachedSpriteResource {
 uint16_t tag=65535,faceCount=1,vectorCount=0,material=0,texture=0,flags=0x12;uint8_t operation=0;std::array<uint8_t,4> uv{};
 int width()const{return int(uv[2])-int(uv[0])+1;}int height()const{return int(uv[3])-int(uv[1])+1;}
};
struct NativeCachedSpriteCatalog {std::array<NativeCachedSpriteDefinition,215> entries;};
NativeCachedSpriteCatalog decodeNativeCachedSprites(const std::vector<uint8_t>& bytes){if(bytes.size()!=12+215*8||std::memcmp(bytes.data(),"TNCS",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=215)throw std::runtime_error("Invalid native cached sprite catalog");NativeCachedSpriteCatalog out;for(int id=0;id<215;id++){const auto* row=bytes.data()+12+id*8;auto& entry=out.entries[id];entry.localTexture=uint16_t(row[0]|(uint16_t(row[1])<<8));std::copy(row+2,row+6,entry.uv.begin());entry.family=row[6];entry.extraFlags=row[7];const bool extra=id==8||id==42||id==43||id==48||id==55||id==63||id==213||id==214;if(entry.uv[2]<entry.uv[0]||entry.uv[3]<entry.uv[1]||entry.family!=NativeCachedSpriteDefinition::sourceFamily(id)||entry.extraFlags!=(extra?8:0))throw std::runtime_error("Mixed native cached sprite entry");}return out;}
const NativeCachedSpriteCatalog& sharedNativeCachedSprites(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-cached-sprites.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native cached sprite catalog");return decodeNativeCachedSprites(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
struct NativeCachedSpriteStorage {
 NativeCachedSpriteTextureLayout layout;std::array<NativeCachedSpriteResource,215> resources;
 NativeCachedSpriteStorage(const NativeCachedSpriteCatalog& catalog,NativeCachedSpriteTextureLayout profile):layout(profile){for(int id=0;id<215;id++){const auto& entry=catalog.entries[id];auto& resource=resources[id];resource.texture=uint16_t(layout.bases[entry.family]+entry.localTexture);resource.flags=uint16_t(0x12u|entry.extraFlags);resource.uv=entry.uv;}}
};
//402000 cached primitive bounds. The distortion path shifts its packet X
//center and requires full containment; normal sprites retain clipped bounds.
struct NativeCachedSpriteClip {
 struct Viewport {int16_t left=0,top=0,right=0,bottom=0;};
 struct Result {bool visible=false,distortion=false;std::array<int16_t,2> packetCenter{};std::array<int16_t,4> raw{},bounds{};};
 static int16_t word(int value){return int16_t(uint16_t(value));}
 static bool prepare(const NativeCachedSpriteResource& primitive,const std::array<int16_t,2>& center,const Viewport& clip,Result& out){if(clip.left>=clip.right||clip.top>=clip.bottom)return false;Result result;result.distortion=(primitive.flags&0x1000u)!=0;auto half=[](int value){return (value>=0?value/2:-((-value+1)/2))&255;};const int halfWidth=half(primitive.width()),halfHeight=half(primitive.height());result.packetCenter=center;if(result.distortion)result.packetCenter[0]=word(int(center[0])+(halfWidth>>1));const int16_t left=word(int(result.packetCenter[0])-halfWidth),right=word(int(result.packetCenter[0])-1+halfWidth),top=word(int(center[1])-halfHeight),bottom=word(int(center[1])-1+halfHeight);result.raw={left,right,top,bottom};
  if(result.distortion){result.visible=left>=clip.left&&right<int(clip.right)-1&&top>=clip.top&&bottom<int(clip.bottom)-1;if(result.visible)result.bounds=result.raw;}else{result.visible=left<clip.right&&right>=clip.left&&top<clip.bottom&&bottom>=clip.top;if(result.visible)result.bounds={std::max(left,clip.left),word(std::min(int(right),int(clip.right)-1)),std::max(top,clip.top),word(std::min(int(bottom),int(clip.bottom)-1))};}out=result;return true;}
};
//4480d0/448340 read the original view bytes; no port camera defaults are
//inferred. Float spills and signed word/byte fields are part of this contract.
struct NativeGraphicProjection {
 std::array<uint8_t,0x42> view{};uint8_t knownProfile=0;
 struct Region {bool visible=false;std::array<int16_t,2> point{};};
 int16_t word(int offset)const{return int16_t(uint16_t(view[offset])|(uint16_t(view[offset+1])<<8));}
 int byte(int offset)const{return int8_t(view[offset]);}
 void putWord(int offset,int value){const uint16_t bits=uint16_t(value);view[offset]=uint8_t(bits);view[offset+1]=uint8_t(bits>>8);}
 //41f070 transfers engine flag40 into view profile bit2; other bits survive.
 void applyEngineProfile(uint8_t engineFlags){view[0x3b]=uint8_t((view[0x3b]&0xfdu)|((engineFlags>>5)&2u));knownProfile|=2u;}
 //447bf0 through448860, with the two explicit4488f0/448930 profiles.
 //Other view bytes retain their caller-owned history.
 void initialize(int16_t rows,bool sidebar,bool high){const int width=high?640:320,height=high?480:240,pane=high?160:80,margin=high?8:4,vertical=high?36:18,diagonal=high?24:12,horizontal=high?48:24;putWord(0,rows);putWord(2,rows);putWord(0x14,width-(sidebar?pane:0));putWord(0x16,height);putWord(8,sidebar?pane:0);putWord(0xa,0);putWord(0x22,-margin-(sidebar?pane:0));putWord(0x24,-margin);view[0x41]=uint8_t(margin);putWord(0x20,pane);putWord(0x18,width);putWord(0x1a,height);putWord(0xc,horizontal*(int(rows)-1));view[0x3c]=uint8_t((vertical-diagonal)/2);putWord(0xe,(int(rows)-1)*diagonal+byte(0x3c)*31);view[0x3e]=uint8_t(vertical);view[0x3f]=uint8_t(diagonal);view[0x40]=uint8_t(horizontal);view[0x3d]=uint8_t(byte(0x3c)*31);putWord(0x14,word(0x14)-2*margin);putWord(0x16,word(0x16)-2*margin);putWord(8,word(8)+margin);putWord(0xa,word(0xa)+margin);putWord(0x1c,0x2e0);putWord(0x1e,0x228);putWord(0x2a,pane+margin+0x30);putWord(0x2c,margin+0x24);putWord(0x26,std::max<int>(NativeCachedSpriteClip::word(word(0xc)+margin),word(0x14)));putWord(0x28,std::max<int>(NativeCachedSpriteClip::word(word(0xe)+margin),word(0x16)));putWord(4,word(0x26)/2-word(0x14)/2);putWord(6,word(0x28)/2-word(0x16)/2);putWord(0x26,word(0x26)-word(0x14));putWord(0x28,word(0x28)-word(0x16));putWord(0x10,word(0xa)+word(0x16)-1+margin);putWord(0x12,word(8)+word(0x14)-1+margin);view[0x3a]=0;}
 //447f20 changes pane framing without rebuilding the map projection.
 void toggleSidebar(bool& sidebar){sidebar=!sidebar;const int margin=byte(0x41),pane=sidebar?word(0x20):0;putWord(0x14,word(0x18)-2*margin-pane);putWord(0x16,word(0x1a)-2*margin);putWord(8,pane+margin);putWord(0xa,margin);putWord(0x22,-pane-margin);putWord(0x24,-margin);if(!sidebar&&word(4)<-margin)putWord(4,-margin);putWord(0x2a,pane+margin+0x30);putWord(0x2c,margin+0x24);}
 static int32_t add(int32_t a,int32_t b){return int32_t(uint32_t(a)+uint32_t(b));}
 static int floorHalf(int value){return value>=0?value/2:-((-value+1)/2);}
 //447410 stages signed32 quarter-distance deltas, then narrows to words.
 //A zero result does not clear either existing dirty flag.
 void stageFollow(const std::array<int32_t,2>& target,bool& outerDirty){for(int axis=0;axis<2;axis++){const int32_t delta=add(target[axis],int32_t(0u-uint32_t(word(4+axis*2))));const int32_t quarter=delta>=0?delta/4:-int32_t((-int64_t(delta)+3)/4);putWord(0x36+axis*2,quarter);}if(word(0x36)||word(0x38)){view[0x3a]=1;outerDirty=true;}}
 //447460 writes camera position before limiting retained framebuffer deltas.
 void prepareUpdate(NativeGraphicProjection& after,bool& scroll)const{after=*this;scroll=false;if(!view[0x3a])return;if(!word(0x36)&&!word(0x38)){after.view[0x3a]=0;return;}scroll=true;for(int axis=0;axis<2;axis++){const int delta=word(0x36+axis*2);after.putWord(4+axis*2,int(word(4+axis*2))+delta);const int limit=word(0x14+axis*2)-byte(axis?0x3e:0x40);if(std::abs(delta)>limit)after.putWord(0x36+axis*2,delta<0?-limit:limit);}}
 //448650 inverts the ground-plane projection with the original word/shift
 //writes and x87 float call spill. Renderer camera Y is separately owned.
 std::array<int32_t,2> inverse(const std::array<int16_t,2>& screen)const{const int difference=NativeCachedSpriteClip::word(int(screen[0])-floorHalf(word(0xc))),sum=NativeCachedSpriteClip::word(int(screen[1])+byte(0x3c)*4*NativeCachedSpriteClip::word(int(word(0))-1)-word(0xe))*2;const int32_t first=int32_t(uint32_t(sum+difference)<<16),second=int32_t(uint32_t(sum-difference)<<16);const long double denominator=byte(0x40)*65536;return {nativeFloatCallInteger(static_cast<long double>(first)/denominator*65536.0L),nativeFloatCallInteger(static_cast<long double>(second)/denominator*65536.0L)};}
 //46a120 refreshes the renderer from view center and adds ten world units.
 std::array<int32_t,2> rendererAnchor()const{const std::array<int16_t,2> center{NativeCachedSpriteClip::word(int(word(4))+floorHalf(int(word(0x1c))-96)),NativeCachedSpriteClip::word(int(word(6))+floorHalf(int(word(0x1e))-72))};auto anchor=inverse(center);for(auto& value:anchor)value=add(value,0xa0000);return anchor;}
 std::array<int16_t,2> project(const std::array<int32_t,3>& point)const{
  const float difference=float(add(point[2],int32_t(0u-uint32_t(point[0])))),sum=float(add(point[2],point[0]));
  const int32_t horizontal=nativeFloatCallInteger(static_cast<long double>((byte(0x40)&~1)*32768)*difference/65536.0L);
  const float height=float(static_cast<long double>(point[1])*0x1.4c9086p-14L*65536.0L);
  const int32_t elevated=nativeFloatCallInteger(static_cast<long double>(byte(0x3c)*65536)*nativeFloatCallInteger(height)/65536.0L);
  const int32_t diagonal=nativeFloatCallInteger(static_cast<long double>((byte(0x3f)&~1)*32768)*sum/65536.0L);
  return {NativeCachedSpriteClip::word(floorHalf(word(0xc))-horizontal/65536),NativeCachedSpriteClip::word(int(word(0xe))-byte(0x3c)*4*NativeCachedSpriteClip::word(int(word(0))-1)+add(diagonal,int32_t(0u-uint32_t(elevated)))/65536)};
 }
 bool region(const std::array<int16_t,2>& center,uint8_t kind,Region& out)const{
  if(kind>7)return false;Region result;const int x=NativeCachedSpriteClip::word(int(center[0])-word(4)),y=NativeCachedSpriteClip::word(int(center[1])-word(6)),margin=byte(0x41),width=word(0x18),height=word(0x1a),sidebar=word(0x20);result.point={int16_t(x),int16_t(y)};
  switch(kind){case 0:result.point={-1,-1};break;case 1:result.visible=x>=0&&y>=0&&x<=word(0x1c)&&y<=word(0x1e);break;case 2:result.visible=x>=0&&y>=0&&x<width&&y<height;break;
   case 3:result.point={NativeCachedSpriteClip::word(x-margin),NativeCachedSpriteClip::word(y-margin)};result.visible=x>=margin&&y>=margin&&x<width-margin&&y<height-margin;break;
   case 4:result.point={NativeCachedSpriteClip::word(x-margin-sidebar),NativeCachedSpriteClip::word(y-margin)};result.visible=x>=sidebar&&y>=margin&&x<width-margin&&y<height-margin;break;
   case 5:result.visible=x>=margin&&y>=margin&&x<sidebar-2*margin&&y<height-margin;break;
   case 6:case 7:{result.point={NativeCachedSpriteClip::word(x-margin-(kind==6?sidebar:0)),NativeCachedSpriteClip::word(y-margin)};const int halfX=floorHalf(byte(0x40)),halfY=floorHalf(byte(0x3e));result.visible=x>=(kind==6?sidebar:0)-halfX&&y>=margin-halfY&&x<width-margin+halfX&&y<height-margin+halfY;break;}
  }out=result;return true;
 }
};
//4ab0c0 updates only projected coordinates and flag40 in the process-owned
//128-stride terrain records. Other bytes and unvisited cells retain history.
struct NativeTerrainProjectedGrid {
 struct Cell {int16_t x=0,y=0;uint8_t flags=0,knownFlags=0;bool projected=false;};
 using Height=std::function<bool(int,int,uint8_t&)>;
 std::vector<Cell> cells=std::vector<Cell>(128*128);std::array<uint32_t,2> maxima{};bool maximaKnown=false;
 explicit NativeTerrainProjectedGrid(bool cold=false){if(cold){for(auto& cell:cells){cell.projected=true;cell.knownFlags=255;}maximaKnown=true;}}
 bool read(int32_t index,Cell& out)const{if(index<0||index>=int(cells.size())||!cells[index].projected)return false;out=cells[index];return true;}
 bool project(const NativeGraphicProjection& view,const Height& height,bool preflight=false){const int rows=view.word(0),columns=view.word(2);if(!maximaKnown||!height||rows<=0||columns<=0||rows>128||columns>128||cells.size()!=128*128)return false;auto prepared=cells;auto maximum=maxima;for(int column=0;column<columns;column++)for(int row=0;row<rows;row++){uint8_t packed;if(!height(row,column,packed))return false;const int h=NativeGraphicProjection::floorHalf(NativeGraphicProjection::floorHalf(int8_t(uint8_t(packed<<2))));auto& cell=prepared[row*128+column];cell.x=NativeCachedSpriteClip::word((row-column-1)*NativeGraphicProjection::floorHalf(view.byte(0x40))+NativeGraphicProjection::floorHalf(view.word(0xc)));const int quarter=NativeGraphicProjection::floorHalf(NativeGraphicProjection::floorHalf(view.byte(0x40)));cell.y=NativeCachedSpriteClip::word((row+column)*quarter+(31-h)*view.byte(0x3c));cell.flags&=0xbfu;cell.knownFlags|=0x40u;cell.projected=true;const int values[]{cell.x,cell.y};for(int axis=0;axis<2;axis++)if(int(maximum[axis]&65535u)<values[axis])maximum[axis]=(maximum[axis]&0xffff0000u)|uint16_t(values[axis]);}if(preflight)return true;cells=std::move(prepared);maxima=maximum;return true;}
};
//4ab5c0 preserves the original diagonal traversal and look-ahead reads.
//An unbound record (including outside the owned array) refuses; no edge
//clamp, fake zero sentinel, cell deduplication or alternate sort is inserted.
struct NativeTerrainStrip {
 using Cell=NativeTerrainProjectedGrid::Cell;using Reader=std::function<bool(int32_t,Cell&)>;
 struct Plan {std::vector<int32_t> cells;};
 static bool prepare(const NativeGraphicProjection& view,const std::array<int,4>& rectangle,const Reader& read,Plan& out){const int rows=view.word(0),columns=view.word(2);if(!read||rows<=0||columns<=0||rows>128||columns>128)return false;const auto word=NativeCachedSpriteClip::word;const int left=word(int(word(rectangle[0]))+view.word(4)-view.byte(0x40)),right=word(int(word(rectangle[2]))+view.word(4)),top=word(int(word(rectangle[1]))-view.byte(0x3e)+view.word(6)),bottom=word(int(word(rectangle[3]))+view.word(6));int row=0,column=0,previous=0;Cell cell;auto at=[&](int r,int c,Cell& result){return read(int(word(r))*128+int(word(c)),result);};if(!at(0,0,cell))return false;
  if(left<NativeGraphicProjection::floorHalf(view.word(0xc))-NativeGraphicProjection::floorHalf(view.byte(0x40))){if(left<cell.x){do{if(column>=columns-1)break;column=word(column+1);if(!at(0,column,cell))return false;}while(left<cell.x);}column=word(column-1);if(!at(row,column,cell))return false;if(cell.y<top){do{if(row>=rows-1)break;if(column<columns-2)column=word(column+1);row=word(row+1);if(!at(row,column,cell))return false;}while(cell.y<top);}}
  else{if(cell.x<left){do{if(row>=rows-1)break;row=word(row+1);if(!at(row,0,cell))return false;}while(cell.x<left);}if(!at(row,column,cell))return false;if(cell.y<top){do{if(row>=rows-1||column>=columns-1)break;column=word(column+1);row=word(row+1);if(!at(row,column,cell))return false;}while(cell.y<top);}}
  Plan plan;for(int pass=0;pass<128*128*2;pass++){if(!at(row,column,cell))return false;if(right<=cell.x||previous>=rows-1){out=std::move(plan);return true;}if(cell.y<=bottom){const int difference=row-column;int along=column,drawRow=row;while(drawRow<rows-1&&along<columns-1){plan.cells.push_back(int(word(along+difference))*128+int(word(along)));along=word(along+1);drawRow=word(along+difference);if(!at(drawRow,along,cell))return false;if(cell.y>bottom)break;}}previous=row;column=word(column-1);if(column<0){column=0;row=word(row+1);}if(!at(row,column,cell))return false;if(cell.y<top){row=word(row+1);if(row>rows-1)row=rows;column=word(column+1);if(column>columns-1)column=columns;}}
  return false;
 }
};
//The original view+2e points at a736x552 indexed framebuffer. Adoption
//requires actual supplied pixels; this does not infer initialized image data.
struct NativeIndexedFramebuffer {
 static constexpr int pitch=736,height=552,padding=36*pitch+48;
 std::vector<uint8_t> pixels;
 explicit NativeIndexedFramebuffer(std::vector<uint8_t> supplied):pixels(std::move(supplied)){if(pixels.size()!=size_t(pitch)*height)throw std::runtime_error("Invalid native indexed framebuffer");}
 bool ready()const{return pixels.size()==size_t(pitch)*height;}
};
//43e8b0's ordered copy/clear/terrain calls. Draw rectangles retain the raw
//4ab5c0 arguments, including the source's direction-specific extra rows.
struct NativeFramebufferScroll {
 enum Kind {Copy,Clear,Terrain};
 struct Command {Kind kind=Copy;int source=0,destination=0,width=0,height=0;bool backward=false;std::array<int,4> rectangle{};};
 struct Plan {std::vector<Command> commands;};
 struct TerrainServices {bool bound=false;std::weak_ptr<void> owner;std::function<bool(const NativeGraphicProjection&,const std::array<int,4>&)> ready;std::function<void(const NativeGraphicProjection&,const std::array<int,4>&)> draw;};
 static bool clearSpan(const std::array<int,4>& rectangle,int& offset,int& width,int& height){const int x=rectangle[0],y=rectangle[1],w=rectangle[2],h=rectangle[3];if(w<=0||h<=0)return false;const uint32_t left=std::min(uint32_t(x),639u),right=std::min(uint32_t(x)+uint32_t(w)-1,639u),top=std::min(uint32_t(y),479u),bottom=std::min(uint32_t(y)+uint32_t(h)-1,479u);if(right<left||bottom<top)return false;offset=int(top)*736+int(left)+NativeIndexedFramebuffer::padding;width=int(right-left+1);height=int(bottom-top+1);return true;}
 static bool span(int offset,int width,int height,size_t size){return offset>=0&&width>0&&width<=736&&height>0&&uint64_t(offset)+uint64_t(height-1)*736+uint64_t(width)<=size;}
 static bool prepare(const NativeGraphicProjection& view,Plan& out){Plan plan;const int dx=view.word(0x36),dy=view.word(0x38);if(!dx&&!dy){out=std::move(plan);return true;}const int x=view.word(8),y=view.word(0xa),w=view.word(0x14),h=view.word(0x16),ax=std::abs(dx),ay=std::abs(dy),cw=w-ax,ch=h-ay;if(w<=0||h<=0||cw<=0||ch<=0)return false;const int base=(y+36)*736+x+48;
  auto copy=[&](int source,int destination,int width,int height,bool backward){Command c;c.kind=Copy;c.source=source;c.destination=destination;c.width=width;c.height=height;c.backward=backward;plan.commands.push_back(c);};auto strip=[&](int left,int top,int width,int height,int right,int bottom){Command clear;clear.kind=Clear;clear.rectangle={left,top,width,height};plan.commands.push_back(clear);Command terrain;terrain.kind=Terrain;terrain.rectangle={left,top,right,bottom};plan.commands.push_back(terrain);};
  if(dx<0){if(!dy){copy(base,base+ax,cw,ch+1,true);strip(x,y,ax,h,x+ax,y+h);}else if(dy>0){copy(base+ay*736,base+ax,cw,ch,false);strip(x,y+h-ay,w,ay,x+w,y+h);strip(x,y,ax,ch,x+ax,y+ch);}else{copy(base,base+ay*736+ax,cw,ch,true);strip(x,y,w,ay,x+w,y+ay+1);strip(x,y+ay,ax,ch,x+ax,y+h);}}
  else if(!dx){if(dy<0){copy(base,base+ay*736,cw,ch,true);strip(x,y,w,ay,x+w,y+ay+1);}else{copy(base+ay*736,base,cw,ch,false);strip(x,y+h-ay,w,ay,x+w,y+h+1);}}
  else if(!dy){copy(base+ax,base,cw,ch+1,false);strip(x+w-ax,y,ax,h+1,x+w,y+h);}else if(dy>0){copy(base+ay*736+ax,base,cw,ch,false);strip(x,y+h-ay,w,ay,x+w,y+h);strip(x+w-ax,y,ax,ch+1,x+w,y+ch+1);}else{copy(base+ax,base+ay*736,cw,ch,true);strip(x,y,w,ay,x+w,y+ay+1);strip(x+w-ax,y+ay,ax,ch,x+w,y+h);}
  out=std::move(plan);return true;
 }
 static bool ready(const NativeGraphicProjection& view,const Plan& plan,const NativeIndexedFramebuffer& buffer,const TerrainServices& terrain){if(!buffer.ready())return false;for(const auto& c:plan.commands){if(c.kind==Copy){if(!span(c.source,c.width,c.height,buffer.pixels.size())||!span(c.destination,c.width,c.height,buffer.pixels.size()))return false;}else if(c.kind==Clear){int offset,width,height;if(!clearSpan(c.rectangle,offset,width,height)||!span(offset,width,height,buffer.pixels.size()))return false;}else if(c.kind==Terrain){if(!terrain.ready||!terrain.draw||!terrain.ready(view,c.rectangle))return false;}else return false;}return true;}
 //42a760/42a820 use explicit dword then byte traversal. Backward widths
 //below4 intentionally copy nothing, matching the original assembly branch.
 static void copy(const Command& c,std::vector<uint8_t>& pixels){const int words=c.width/4,remainder=c.width%4;int source=c.source,destination=c.destination;if(c.backward){if(!words)return;source+=(c.height-1)*736+c.width-4;destination+=(c.height-1)*736+c.width-4;}for(int row=0;row<c.height;row++){for(int word=0;word<words;word++){uint8_t values[4];std::memcpy(values,pixels.data()+source,4);std::memcpy(pixels.data()+destination,values,4);source+=c.backward?-4:4;destination+=c.backward?-4:4;}if(c.backward&&remainder){source+=3;destination+=3;}for(int byte=0;byte<remainder;byte++){pixels[destination]=pixels[source];source+=c.backward?-1:1;destination+=c.backward?-1:1;}if(c.backward&&remainder){source-=3;destination-=3;}source+=c.backward?-(736-c.width):736-c.width;destination+=c.backward?-(736-c.width):736-c.width;}}
 static void apply(const NativeGraphicProjection& view,const Plan& plan,NativeIndexedFramebuffer& buffer,const TerrainServices& terrain){for(const auto& c:plan.commands)if(c.kind==Copy)copy(c,buffer.pixels);else if(c.kind==Clear){int offset,width,height;if(!clearSpan(c.rectangle,offset,width,height))throw std::runtime_error("Unadmitted native clear rectangle");for(int row=0;row<height;row++)std::fill_n(buffer.pixels.begin()+offset+row*736,width,uint8_t(0));}else terrain.draw(view,c.rectangle);}
};
struct NativeTerrainThresholdCatalog {struct Entry {uint8_t rows=0,columns=0;std::array<uint8_t,5> thresholds{};};std::array<Entry,40> levels;};
NativeTerrainThresholdCatalog decodeNativeTerrainThresholds(const std::vector<uint8_t>& bytes){if(bytes.size()!=332||std::memcmp(bytes.data(),"TNTM",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=40)throw std::runtime_error("Invalid native terrain threshold catalog");NativeTerrainThresholdCatalog out;for(int id=0;id<40;id++){const auto* row=bytes.data()+12+id*8;if(!row[0]||row[0]>128||!row[1]||row[1]>128||row[7])throw std::runtime_error("Mixed native terrain threshold record");auto& level=out.levels[id];level.rows=row[0];level.columns=row[1];std::copy(row+2,row+7,level.thresholds.begin());}return out;}
const NativeTerrainThresholdCatalog& sharedNativeTerrainThresholds(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-terrain-thresholds.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native terrain threshold catalog");return decodeNativeTerrainThresholds(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
//4a8140 ->4ab490 ->4aaf80 ->4ab080(no-op) ->4ab9a0. This is the
//base phase before4aba30 transitions; it consumes no random calls.
struct NativeTerrainMaterials {
 struct Cell {std::array<uint8_t,4> material{},knownMaterial{};std::array<uint8_t,2> edge{},knownEdge{};};
 std::vector<Cell> cells=std::vector<Cell>(128*128);std::array<uint8_t,32> lookup{},knownLookup{};
 explicit NativeTerrainMaterials(bool cold=false){if(cold){knownLookup.fill(255);for(auto& cell:cells){cell.knownMaterial.fill(255);cell.knownEdge.fill(255);}}}
 bool initializeBase(const NativeTerrainThresholdCatalog::Entry& entry,const NativeTerrainProjectedGrid::Height& height,bool preflight=false){const int rows=entry.rows,columns=entry.columns;if(rows<=0||columns<=0||rows>128||columns>128||!height||cells.size()!=128*128)return false;auto prepared=cells;auto category=lookup,known=knownLookup;for(int row=0;row<rows;row++)for(int column=0;column<columns;column++){auto& cell=prepared[row*128+column];for(int q=0;q<4;q++){cell.material[q]&=0xe0u;cell.knownMaterial[q]|=0x1fu;}}
  for(int kind=0;kind<5;kind++)for(int value=entry.thresholds[kind];value<32;value++){category[value]=uint8_t(kind);known[value]=255;}
  for(int row=0;row<rows-1;row++)for(int column=0;column<columns-1;column++){int sum=0;for(const auto& delta:std::array<std::array<int,2>,4>{{{{1,1}},{{1,0}},{{0,1}},{{0,0}}}}){uint8_t packed;if(!height(row+delta[0],column+delta[1],packed))return false;sum+=NativeGraphicProjection::floorHalf(NativeGraphicProjection::floorHalf(int8_t(uint8_t(packed<<2))));}const uint8_t average=uint8_t(NativeGraphicProjection::floorHalf(NativeGraphicProjection::floorHalf(sum)));if(average>=32||known[average]!=255)return false;const uint8_t base=uint8_t(category[average]<<2);auto& cell=prepared[row*128+column];for(int q=0;q<4;q++){cell.material[q]=uint8_t((cell.material[q]&0xe0u)|base);cell.knownMaterial[q]=uint8_t((cell.knownMaterial[q]&0xe0u)|0x1fu|base);}}
  for(int column=0;column<columns-1;column++)for(int row=0;row<rows-1;row++){auto& cell=prepared[row*128+column];bool different=false,uncertain=false;for(int q=0;q<4;q++){if(((cell.material[q]^16u)&cell.knownMaterial[q])!=0)different=true;else if(cell.knownMaterial[q]!=255)uncertain=true;}if(!different&&uncertain)return false;cell.edge.fill(different?0x22u:0x55u);cell.knownEdge.fill(255);}if(preflight)return true;cells=std::move(prepared);lookup=category;knownLookup=known;return true;
 }
 bool read(int32_t index,std::array<uint8_t,4>& material,std::array<uint8_t,2>& edge)const{if(index<0||index>=int(cells.size()))return false;const auto& cell=cells[index];if(!std::all_of(cell.knownMaterial.begin(),cell.knownMaterial.end(),[](uint8_t value){return value==255;})||!std::all_of(cell.knownEdge.begin(),cell.knownEdge.end(),[](uint8_t value){return value==255;}))return false;material=cell.material;edge=cell.edge;return true;}
};
//4a8220 counts every bounded call; bound0 does not advance4a8200's stream.
//4a8620: ordered terrain shape writes retain upper bits and unvisited cells.
struct NativeTerrainShapes {
 struct Cell {uint8_t value=0,known=0;};std::vector<Cell> cells=std::vector<Cell>(128*128);
 explicit NativeTerrainShapes(bool cold=false){if(cold)for(auto& cell:cells)cell.known=255;}
 static bool in(int v,std::initializer_list<int> values){return std::find(values.begin(),values.end(),v)!=values.end();}
 bool apply(int rows,int columns,const NativeTerrainProjectedGrid::Height& height,bool preflight=false){if(rows<1||columns<1||rows>128||columns>128||cells.size()!=128*128)return false;if(rows==1||columns==1)return true;if(!height)return false;auto prepared=cells;std::vector<int> heights(128*128);for(int x=0;x<rows;x++)for(int y=0;y<columns;y++){uint8_t h;if(!height(x,y,h))return false;heights[x*128+y]=int(int8_t(uint8_t(h<<2)))/4;}auto h=[&](int x,int y){return heights[x*128+y];};bool ready=true;auto shape=[&](int x,int y){const auto& c=prepared[x*128+y];if((c.known&63)!=63)ready=false;return int(c.value&63);};
 for(int y=0;y<columns-1;y++){for(int x=0;x<rows-1;x++){
  const int q=x*128+y,H=h(x,y),left=x?shape(x-1,y):0,up=y?shape(x,y-1):0,diag=x&&y?shape(x-1,y-1):0;if(!ready)return false;int code=0,result=-1;
  if(H==h(x+1,y+1)+2)code=67;else{const int d=H-h(x+1,y),e=H-h(x+1,y+1),f=H-h(x,y+1);code=(d==1?48:d==-1?16:0)|(e==1?12:e==-1?4:e==-2?8:0)|(f==1?3:f==-1?1:0);}
  switch(code){case 0:result=0;break;case 1:result=32;break;case 3:result=33;break;case 5:result=8;break;case 15:result=4;break;case 16:result=31;break;case 19:result=3;break;case 20:result=2;break;case 25:result=1;break;case 48:result=34;break;case 49:result=7;break;case 60:result=6;break;case 63:result=39;break;case 67:result=5;break;
  case 4:result=H==0||x==0||in(left,{0,29,28,32,33,39,37,40,38,6})||in(up,{0,27,29,30,31,34,39,37,40,38,4})?35:36;break;
  case 12:result=left==6&&up==4?42:41;break;
  case 17:result=45;if(x&&((left==44&&up==44)||(((left==43&&up==44)||(left==44&&up==43))&&diag!=46)||(left==34&&up==33&&diag==46)))result=46;
   else if(x&&!((left==34&&up==3)||(left==7&&up==33)||(left==34&&up==33)||(left==43&&up==3)||(left==7&&up==43)||(left==43&&up==33)||(left==34&&up==43)||(left==43&&up==43&&diag==45))){if((in(left,{30,34,37,35,43,36,1,8})&&up!=44)||(!in(left,{30,34,37,35,43,36,1,8})&&in(up,{29,33,35,38,43,36,1,2})&&left!=44))result=46;}break;
  case 21:result=!x||(left==7&&up==3)||(left==8&&up==2)||in(left,{30,34,35,43,44,36,1,7})||in(up,{29,33,35,43,44,36,1,3})?37:38;break;
  case 51:result=43;if(!x||(left==46&&up==46))result=44;
   else if(!(((left==45&&up==46)||(left==46&&up==45))&&diag!=43)){if((in(left,{45,46,31})&&up==32)||(left==31&&in(up,{45,46}))||(up==2&&in(left,{45,46})))result=43;
    else if(left==45&&up==45){result=diag==44||shape(x+1,y)!=1?44:43;}
    else if(in(left,{27,31,41,45,42,4,5}))result=up==6||up==7?43:44;
    else if(in(up,{28,32,41,45,42,5,6}))result=left==3||left==31?43:44;}break;
  }if(!ready)return false;if(result>=0){prepared[q].value=uint8_t((prepared[q].value&192)|result);prepared[q].known|=63;}
 }}
 if(preflight)return true;
 cells=std::move(prepared);return true;}
};
struct NativeRandomCounter {uint32_t value=0;bool known=false;explicit NativeRandomCounter(bool cold=false):known(cold){}bool draw(uint32_t& state,uint32_t bound,uint32_t& out){if(!known)return false;++value;if(!bound){out=0;return true;}state=state*0x41c64e6bu+0x3039u;out=((state>>16)&0x7fffu)%bound;return true;}};
struct NativeTerrainTransitions {
 struct State {uint8_t a=0,b=0,edge=0,flags=0,prevDir=0,nextDir=0,prevA=0,prevB=0,prevEdge=0,prevFlags=0,nextA=0,nextB=0,nextEdge=0,nextFlags=0;};
 struct Random {uint32_t state=0;NativeRandomCounter counter;bool resolved=true;uint32_t draws=0;Random(uint32_t seed,const NativeRandomCounter& count):state(seed),counter(count){}bool bit(){uint32_t value=0;if(!counter.draw(state,2,value)){resolved=false;return false;}++draws;return value!=0;}};
 struct Stats {uint32_t eligible=0,applied=0,rejected=0,randomCalls=0;};struct Ref {int row=0,column=0,quadrant=0;};
 static bool straight(int value){return value==2||value==5;}
 static bool adjacent(int a,int b){a>>=2;b>>=2;return (std::abs(a-b)==1&&std::max(a,b)<=4)||(a==5&&b==0)||(a==0&&b==5);}
 static int unique(int a,int b,const std::array<uint8_t,6>& values){a>>=2;b>>=2;std::array<int,6> c;for(int i=0;i<6;i++)c[i]=values[i]>>2;if((c[1]==a&&c[2]==b)||(c[3]==a&&c[4]==b))return -1;int found=-1;for(int i:{0,2,4})if(c[i]==a&&c[i+1]==b){if(found>=0)return -1;found=i;}return found;}
 static void nibble(uint8_t& edge,bool high,int delta){const int shift=high?4:0;edge=uint8_t((edge&~(15<<shift))|((((edge>>shift)+delta)&15)<<shift));}
 static void mark(State& s,int which,bool high,bool reverse=false){auto& flags=which==0?s.flags:which==1?s.prevFlags:s.nextFlags;auto& edge=which==0?s.edge:which==1?s.prevEdge:s.nextEdge;flags|=high?16:1;const bool larger=s.a>s.b;const int delta=high?(larger?2:1):(larger?1:2);nibble(edge,high,reverse?3-delta:delta);}
 static void both(State& s,int variant){s.a=uint8_t(s.a+variant);s.b=uint8_t(s.b+variant);mark(s,0,false);mark(s,0,true);}
 static bool horizontalNext(State& s){if(!straight(s.nextEdge>>4))return false;if(straight(s.nextEdge&15))mark(s,2,false);return true;}
 static bool verticalNext(State& s){if(!straight(s.nextEdge&15))return true;if(!straight(s.nextEdge>>4))return false;mark(s,2,false,true);return true;}
 static bool verticalMain(State& s){if(!straight(s.edge&15))return false;if(!straight(s.edge>>4))s.edge=uint8_t((~s.edge&15)^((s.edge&240)-(s.a>s.b?17:1)));return true;}
 static void horizontalCorner(State& s){s.prevB=uint8_t(s.prevB+2);s.prevA=uint8_t(s.prevA-1);s.flags|=16;s.prevFlags=17;s.b=uint8_t(s.b+3);const bool larger=s.a>s.b;nibble(s.prevEdge,false,larger?-1:-2);nibble(s.edge,true,larger?2:1);}
 static void verticalCorner(State& s){s.prevB=uint8_t(s.prevB-2);s.prevA=uint8_t(s.prevA+1);s.flags|=1;s.prevFlags=17;s.a=uint8_t(s.a+3);const bool larger=s.a>s.b;s.prevEdge=uint8_t((~s.prevEdge&15)^((s.prevEdge&240)-(larger?17:1)));nibble(s.edge,false,larger?1:2);}
 static bool horizontal(State& s,Random& random){s.flags=s.prevFlags=0;s.nextFlags&=0xf0u;const bool low=straight(s.prevEdge&15),high=straight(s.prevEdge>>4);switch((int(int8_t(s.prevDir))*8)|int8_t(s.nextDir)){
  case 0:case 6:mark(s,0,true);return true;
  case 4:if(horizontalNext(s)){both(s,1);return true;}break;
  case 16:if(low){if(!high){both(s,2);return true;}mark(s,1,false);mark(s,0,true);return true;}if(high){mark(s,0,true);return true;}break;
  case 20:if(!low&&high&&horizontalNext(s)){both(s,1);return true;}if(low&&horizontalNext(s)){if(high)mark(s,1,true);mark(s,0,false);return true;}break;
  case 22:if(low){if(high){if(random.bit())mark(s,1,true);else{mark(s,1,false);mark(s,0,true);return true;}}mark(s,0,false);return true;}if(high){mark(s,0,true);return true;}break;
  case 32:if(!low){if(high)both(s,2);else horizontalCorner(s);return true;}if(high){mark(s,1,false);both(s,2);return true;}break;
  case 36:if(!low&&horizontalNext(s)){mark(s,0,false);return true;}if(low&&high&&horizontalNext(s)){mark(s,1,false);mark(s,0,false);return true;}break;
  case 38:if(!low){mark(s,0,false);return true;}if(high){mark(s,1,false);mark(s,0,false);return true;}break;
 }return false;}
 static bool vertical(State& s,Random& random){s.flags=s.prevFlags=0;s.nextFlags&=0xf0u;const bool low=straight(s.prevEdge&15),high=straight(s.prevEdge>>4);const auto guards=[&](){return verticalNext(s)&&verticalMain(s);};switch((int(int8_t(s.prevDir))*8)|int8_t(s.nextDir)){
  case 16:if(!low&&high)return false;if(low&&high)mark(s,1,true);mark(s,0,true);return true;
  case 18:if(!low&&high)return false;if(guards()){if(low&&high)mark(s,1,true);mark(s,0,true);return true;}break;
  case 22:if(low){if(high)mark(s,1,true);both(s,1);return true;}if(!high){verticalCorner(s);return true;}break;
  case 32:if(!low){if(high){mark(s,0,true);return true;}return false;}if(high){if(!random.bit()){mark(s,1,false);mark(s,0,true);return true;}mark(s,1,true);}mark(s,0,false);return true;
  case 48:case 54:mark(s,0,false);return true;
  case 34:if(!low&&high&&guards()){mark(s,0,true);return true;}if(low&&guards()){if(high){mark(s,1,false);mark(s,0,true);}else both(s,2);return true;}break;
  case 38:if(!low){if(high){both(s,1);return true;}return false;}if(high)mark(s,1,true);mark(s,0,false);return true;
  case 50:if(guards()){both(s,2);return true;}break;
 }return false;}
 static bool apply(NativeTerrainMaterials& materials,const NativeTerrainThresholdCatalog::Entry& entry,uint32_t& state,NativeRandomCounter& counter,bool preflight=false,Stats* out=nullptr){const int rows=entry.rows,columns=entry.columns;if(rows<=0||columns<=0||rows>128||columns>128||materials.cells.size()!=128*128)return false;auto prepared=materials.cells;Random random(state,counter);Stats stats;
  auto value=[&](Ref r,uint8_t& out){if(r.row<0||r.column<0||r.row>=128||r.column>=128||r.quadrant<0||r.quadrant>=4)return false;const auto& cell=prepared[r.row*128+r.column];if((cell.knownMaterial[r.quadrant]&31u)!=31u)return false;out=cell.material[r.quadrant]&31u;return true;};
  auto edge=[&](Ref r,uint8_t& out){if(r.row<0||r.column<0||r.row>=128||r.column>=128||r.quadrant<0||r.quadrant>=4)return false;const auto& cell=prepared[r.row*128+r.column];const int at=r.quadrant/2,shift=(r.quadrant%2)*4;if((cell.knownEdge[at]&(15<<shift))!=(15<<shift))return false;out=(cell.edge[at]>>shift)&15u;return true;};
  auto put=[&](Ref r,uint8_t material,uint8_t nib){auto& cell=prepared[r.row*128+r.column];cell.material[r.quadrant]=uint8_t((cell.material[r.quadrant]&224u)|(material&31u));cell.knownMaterial[r.quadrant]|=31u;const int at=r.quadrant/2,shift=(r.quadrant%2)*4;cell.edge[at]=uint8_t((cell.edge[at]&~(15<<shift))|((nib&15)<<shift));cell.knownEdge[at]|=uint8_t(15<<shift);};
  auto process=[&](int x,int y,bool v){const std::array<Ref,2> main=v?std::array<Ref,2>{{{x,y-1,3},{x,y,1}}}:std::array<Ref,2>{{{x,y,0},{x-1,y,2}}};State s;if(!value(main[0],s.a)||!value(main[1],s.b))return false;if(!adjacent(s.a,s.b))return true;++stats.eligible;const std::array<Ref,6> before=v?std::array<Ref,6>{{{x,y-1,0},{x-1,y-1,2},{x-1,y-1,3},{x-1,y,1},{x-1,y,2},{x,y,0}}}:std::array<Ref,6>{{{x,y,1},{x,y-1,3},{x,y-1,0},{x-1,y-1,2},{x-1,y-1,3},{x-1,y,1}}};const std::array<Ref,6> after=v?std::array<Ref,6>{{{x,y,2},{x+1,y,0},{x+1,y,1},{x+1,y-1,3},{x+1,y-1,0},{x,y-1,2}}}:std::array<Ref,6>{{{x-1,y,3},{x-1,y+1,1},{x-1,y+1,2},{x,y+1,0},{x,y+1,1},{x,y,3}}};std::array<uint8_t,6> prior,next;for(int i=0;i<6;i++)if(!value(before[i],prior[i]))return false;const int pi=unique(s.a,s.b,prior);if(pi<0){++stats.rejected;return true;}for(int i=0;i<6;i++)if(!value(after[i],next[i]))return false;const int ni=unique(s.b,s.a,next);if(ni<0){++stats.rejected;return true;}const std::array<Ref,2> previous{before[pi],before[pi+1]},following{after[ni],after[ni+1]};s.prevDir=uint8_t(pi+(v?2:0));s.nextDir=uint8_t((ni+(v?6:4))%8);s.prevA=prior[pi];s.prevB=prior[pi+1];s.nextA=next[ni];s.nextB=next[ni+1];uint8_t a,b;if(!edge(main[0],a)||!edge(main[1],b))return false;s.edge=uint8_t(a|(b<<4));if(!edge(previous[0],a)||!edge(previous[1],b))return false;s.prevEdge=uint8_t(a|(b<<4));if(!edge(following[0],a)||!edge(following[1],b))return false;s.nextEdge=v?uint8_t(a|(b<<4)):uint8_t(b|(a<<4));const bool accepted=v?vertical(s,random):horizontal(s,random);if(!random.resolved)return false;if(!accepted){++stats.rejected;return true;}auto commit=[&](const std::array<Ref,2>& refs,uint8_t first,uint8_t second,uint8_t edges,uint8_t flags){if((flags&15u)==1)put(refs[0],first,edges&15u);if((flags&240u)==16)put(refs[1],second,edges>>4);};commit(main,s.a,s.b,s.edge,s.flags);commit(previous,s.prevA,s.prevB,s.prevEdge,s.prevFlags);if((s.nextFlags&15u)==1){if(!v&&s.nextDir==4)put(following[1],s.nextB,s.nextEdge&15u);if(v&&s.nextDir==2)put(following[0],s.nextA,s.nextEdge&15u);}++stats.applied;return true;};
  for(int column=1;column<columns-1;column++)for(int row=1;row<rows-1;row++)if(!process(row,column,false)||!process(row,column,true))return false;stats.randomCalls=random.draws;if(preflight)return true;materials.cells=std::move(prepared);state=random.state;counter.value=random.counter.value;if(out)*out=stats;return true;
 }
};
struct NativeTerrainPixelCatalog {
 struct Fragment {uint16_t source=0,count=0;uint32_t start=0;};struct Quadrant {uint8_t fragment=0,dy=0;};
 std::array<std::vector<uint8_t>,52> tiles;std::array<Fragment,36> fragments;std::array<std::array<Quadrant,4>,47> shapes;std::array<uint16_t,5184> points;
};
NativeTerrainPixelCatalog decodeNativeTerrainPixels(const std::vector<uint8_t>& bytes){constexpr size_t payload=11480;if(bytes.size()!=payload+870912||std::memcmp(bytes.data(),"TNGP",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=4||le32(bytes.data()+12)!=13||le32(bytes.data()+16)!=36||le32(bytes.data()+20)!=47||le32(bytes.data()+24)!=5184||le32(bytes.data()+28)!=870912)throw std::runtime_error("Invalid native terrain pixel catalog");NativeTerrainPixelCatalog out;size_t offset=0;for(int id=0;id<52;id++){const auto* row=bytes.data()+32+id*8;const size_t count=id%13%3==0?10368:20736;if(le32(row)!=offset||le32(row+4)!=count)throw std::runtime_error("Mixed native terrain tile body");out.tiles[id].assign(bytes.begin()+payload+offset,bytes.begin()+payload+offset+count);offset+=count;}const int source[]={0,216,360,432,615,765,942,1053,1158,1296,1512,1656,1728,1911,2061,2238,2349,2454,2592,2808,2952,3024,3207,3357,3534,3645,3750,3888,4104,4248,4320,4503,4653,4830,4941,5046},counts[]={216,144,72,183,150,177,111,105,138};uint32_t point=0;for(int id=0;id<36;id++){const auto* row=bytes.data()+448+id*8;auto& fragment=out.fragments[id];fragment.source=uint16_t(row[0]|uint16_t(row[1])<<8);fragment.count=uint16_t(row[2]|uint16_t(row[3])<<8);fragment.start=le32(row+4);if(fragment.source!=source[id]||fragment.count!=counts[id%9]||fragment.start!=point)throw std::runtime_error("Mixed native terrain fragment");point+=fragment.count;}for(int shape=0;shape<47;shape++)for(int q=0;q<4;q++){const auto* row=bytes.data()+736+shape*8+q*2;auto& value=out.shapes[shape][q];value={row[0],row[1]};if(value.fragment/9!=q||value.fragment>=36||value.dy>18)throw std::runtime_error("Invalid native terrain shape");}for(int i=0;i<5184;i++){const auto* row=bytes.data()+1112+i*2;out.points[i]=uint16_t(row[0]|uint16_t(row[1])<<8);if(out.points[i]/736>=18||out.points[i]%736>=48)throw std::runtime_error("Invalid native terrain fragment destination");}return out;}
const NativeTerrainPixelCatalog& sharedNativeTerrainPixels(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-terrain-pixels.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native terrain pixel catalog");return decodeNativeTerrainPixels(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
//4bd3b0 arithmetic is distinct from4bd500's later pointer/null checks.
struct NativeTerrainTileSelection {
 struct Result {int tile=-1;uint32_t offset=0;bool nativeNull=false;};
 static Result select(uint8_t material,uint8_t edge,bool high){Result out;if(material&32u){out.nativeNull=true;return out;}const int category=NativeGraphicProjection::floorHalf(NativeGraphicProjection::floorHalf(int8_t(material))),adjusted=int8_t(uint8_t(edge-2));static constexpr int table[4][5]={{0,0,2,12,11},{3,1,5,12,10},{6,4,8,12,10},{9,7,11,12,10}};if(category==4)out.tile=adjusted==3?12:10;else if(category>=0&&category<4&&adjusted>=0&&adjusted<5)out.tile=table[category][adjusted];out.offset=(material&3u)*(high?5184u:1296u);out.nativeNull=out.tile<0&&!out.offset;return out;}
};
struct NativeTerrainCellPixels {
 struct Metadata {uint8_t shape=0;std::array<uint8_t,4> materials{};std::array<uint8_t,2> edges{};};
 struct Job {int tile=0,destination=0;uint32_t source=0,point=0,count=0;};struct Plan {std::vector<Job> jobs;};
 static bool prepare(const NativeTerrainPixelCatalog& catalog,const NativeGraphicProjection& view,int era,const NativeTerrainProjectedGrid::Cell& cell,const Metadata& metadata,size_t targetSize,Plan& out){const bool high=(view.view[0x3b]&2u)!=0;std::array<NativeTerrainTileSelection::Result,4> selection;for(int q=0;q<4;q++)selection[q]=NativeTerrainTileSelection::select(metadata.materials[q],uint8_t((metadata.edges[q/2]>>((q%2)*4))&15u),high);Plan plan;if(std::any_of(selection.begin(),selection.end(),[](const auto& tile){return tile.nativeNull;})||(metadata.shape&63u)>=47){out=std::move(plan);return true;}if(!(view.knownProfile&2u))return false;if(!high){out=std::move(plan);return true;}if(era<0||era>=4||!cell.projected)return false;for(int q=0;q<4;q++){const auto& tile=selection[q];if(tile.tile<0)return false;const auto& shape=catalog.shapes[metadata.shape&63u][q];const auto& fragment=catalog.fragments[shape.fragment];Job job;job.tile=era*13+tile.tile;job.destination=NativeIndexedFramebuffer::padding+(int(cell.y)-view.word(6)+shape.dy)*736+int(cell.x)-view.word(4);job.source=tile.offset+fragment.source;job.point=fragment.start;job.count=fragment.count;const auto& pixels=catalog.tiles[job.tile];if(job.source>pixels.size()||job.count>pixels.size()-job.source)return false;for(uint32_t i=0;i<job.count;i++){const int64_t destination=int64_t(job.destination)+catalog.points[job.point+i];if(destination<0||uint64_t(destination)>=targetSize)return false;}plan.jobs.push_back(job);}out=std::move(plan);return true;}
 static void apply(const NativeTerrainPixelCatalog& catalog,const Plan& plan,NativeIndexedFramebuffer& target){for(const auto& job:plan.jobs){const auto& source=catalog.tiles[job.tile];for(uint32_t i=0;i<job.count;i++)target.pixels[job.destination+catalog.points[job.point+i]]=source[job.source+i];}}
};
//466150/4662a0: six-byte animated frames live at5282e8. Animation changes
//only primitive flags and UVs, retaining the cached model's texture/material.
struct NativeSpriteFrameCatalog {
 struct Frame {std::array<uint8_t,4> uv{};uint8_t operation=0;};std::array<Frame,631> frames;
 static uint16_t primitiveFlags(uint8_t operation){const uint16_t flags[]{0x10,0x2018,0x4018,0x1010,0x6018,0x8018};return operation<6?flags[operation]:0;}
 bool apply(int image,NativeCachedSpriteResource& resource)const{if(image<0||image>=int(frames.size())||frames[image].operation>=6)return false;resource.flags=primitiveFlags(frames[image].operation);resource.uv=frames[image].uv;return true;}
};
NativeSpriteFrameCatalog decodeNativeSpriteFrames(const std::vector<uint8_t>& bytes){if(bytes.size()!=12+631*6||std::memcmp(bytes.data(),"TNSF",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=631)throw std::runtime_error("Invalid native sprite frame catalog");NativeSpriteFrameCatalog out;for(int image=0;image<631;image++){const auto* row=bytes.data()+12+image*6;auto& frame=out.frames[image];std::copy(row,row+4,frame.uv.begin());frame.operation=row[4];if(frame.uv[2]<frame.uv[0]||frame.uv[3]<frame.uv[1]||frame.operation>=6||row[5])throw std::runtime_error("Mixed native sprite frame entry");}return out;}
const NativeSpriteFrameCatalog& sharedNativeSpriteFrames(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-sprite-frames.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native sprite frame catalog");return decodeNativeSpriteFrames(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
//467000/473620/46ade0 keep geometry selection separate from native model
//metadata and sprite/proxy draw flags. Resource readiness is never inferred.
struct NativeGraphicModelCatalog {
 struct Entry {uint16_t cached=65535,index=65535;uint8_t bank=255;};std::array<Entry,982> entries;
 struct Selection {uint16_t model=0,index=0;uint8_t bank=255;bool cached=false;};
 struct Services {std::function<bool(uint16_t)> cachedReady,metadataReady;std::function<bool(uint16_t,uint8_t,uint16_t)> geometryReady;};
 bool bind(uint16_t model,uint8_t enabledBanks,const Services& services,Selection& out)const{if(model>=entries.size())return false;const auto& entry=entries[model];Selection selection;selection.model=model;selection.cached=entry.cached!=65535;selection.bank=entry.bank;selection.index=selection.cached?entry.cached:entry.index;if(selection.cached){if(!services.cachedReady||!services.cachedReady(entry.cached))return false;}else{if(entry.bank>=5||(entry.bank<4&&!(enabledBanks&(1u<<entry.bank)))||!services.geometryReady||!services.geometryReady(model,entry.bank,entry.index))return false;}if(!services.metadataReady||!services.metadataReady(model))return false;out=selection;return true;}
};
NativeGraphicModelCatalog decodeNativeGraphicModels(const std::vector<uint8_t>& bytes){if(bytes.size()!=12+982*8||std::memcmp(bytes.data(),"TNGR",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=982)throw std::runtime_error("Invalid native graphic model catalog");NativeGraphicModelCatalog out;const int bases[]{0,134,283,422,559},counts[]{134,149,139,137,421};for(int model=0;model<982;model++){const auto* row=bytes.data()+12+model*8;auto& entry=out.entries[model];entry.cached=uint16_t(row[0]|(uint16_t(row[1])<<8));entry.bank=row[2];entry.index=uint16_t(row[4]|(uint16_t(row[5])<<8));int bank=255,index=65535;for(int i=0;i<5;i++)if(model>=bases[i]&&model<bases[i]+counts[i]){bank=i;index=model-bases[i];break;}if((entry.cached!=65535&&entry.cached>=215)||row[3]||row[6]||row[7]||entry.bank!=bank||entry.index!=index)throw std::runtime_error("Mixed native graphic model entry");}return out;}
const NativeGraphicModelCatalog& sharedNativeGraphicModels(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-graphic-models.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native graphic model catalog");return decodeNativeGraphicModels(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
//476000 polygon extrema from native signed16 position vectors; normals
//and gameplay collider modifications are deliberately absent.
struct NativeGraphicBoundsCatalog {
 std::array<std::array<int32_t,6>,980> models{};
 bool bind(uint16_t model,uint8_t enabled,const NativeGraphicModelCatalog& routes,std::array<int32_t,6>& out)const{if(model>=models.size())return false;const auto& entry=routes.entries[model];if(entry.bank>=5||(entry.bank<4&&!(enabled&(1u<<entry.bank))))return false;out=models[model];return true;}
};
NativeGraphicBoundsCatalog decodeNativeGraphicBounds(const std::vector<uint8_t>& bytes){if(bytes.size()!=12+980*24||std::memcmp(bytes.data(),"TNGB",4)||le32(bytes.data()+4)!=1||le32(bytes.data()+8)!=980)throw std::runtime_error("Invalid native graphic bounds catalog");NativeGraphicBoundsCatalog out;for(int model=0;model<980;model++)for(int axis=0;axis<3;axis++){const auto* row=bytes.data()+12+model*24+axis*8;const int32_t low=int32_t(le32(row)),high=int32_t(le32(row+4));if(low>high||low<-8388608||high>8388352||uint32_t(low)%256||uint32_t(high)%256)throw std::runtime_error("Mixed native graphic position bounds");out.models[model][axis*2]=low;out.models[model][axis*2+1]=high;}return out;}
const NativeGraphicBoundsCatalog& sharedNativeGraphicBounds(){static const auto catalog=[](){std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-native-graphic-bounds.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing native graphic bounds catalog");return decodeNativeGraphicBounds(std::vector<uint8_t>((std::istreambuf_iterator<char>(file)),{}));}();return catalog;}
struct ModelEffectAnimations {std::array<ModelEffectProgram,5> programs;PartMeshes meshes;};
//Original489cf0 variants without a model program remain static.
struct TrackAnimations {std::array<ModelEffectProgram,25> programs;std::array<int,25> firstMesh;PartMeshes meshes;};
TrackAnimations decodeTrackAnimations(const std::vector<uint8_t>& b){
 constexpr size_t geometry=20+20*16+40*12;
 if(b.size()<geometry+20||b.size()>4*1024*1024||std::memcmp(b.data(),"TNTA",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=20||le32(b.data()+12)!=40||le32(b.data()+16)!=b.size()-geometry)throw std::runtime_error("Invalid original track animation catalog");
 TrackAnimations out;out.firstMesh.fill(-1);out.meshes=decodePartMeshes(std::vector<uint8_t>(b.begin()+geometry,b.end()),40);
 const int selectors[]={5,6,7,8,0x1009,0x100a,0x100b,0x100c,-1,0x2009,0x200a,0x200b,0x200c,0x200d,-1,-1,0x3008,0x3009,0x300a,0x300b,0x300c,0x4004,0x4005,-1,-1};
 const int models[]={0,2,4,6,134,136,138,140,-1,283,285,287,289,291,-1,-1,423,425,427,429,431,559,561,-1,-1};
 int index=0;for(int variant=0;variant<25;variant++){if(selectors[variant]<0)continue;const auto* p=b.data()+20+index*16;const int first=index*2;if(le32(p)!=uint32_t(variant)||le32(p+4)!=uint32_t(selectors[variant])||le32(p+8)!=5||le32(p+12)!=uint32_t(first))throw std::runtime_error("Mixed original track program");auto& program=out.programs[variant];program.selector=selectors[variant];program.flags=5;out.firstMesh[variant]=first;for(int frame=0;frame<2;frame++){const auto* f=b.data()+20+20*16+(first+frame)*12;const int model=models[variant]+frame;if(le32(f)!=uint32_t(model)||le32(f+4)!=1||le32(f+8)!=uint32_t(first+frame)||out.meshes.parts[first+frame].model!=model)throw std::runtime_error("Mixed original track frame");program.frames.push_back({model,1});}++index;}return out;
}
//Raw common-actor/effect four-byte model clock. Program selectors are native
//table selectors, not portable catalog indices. Resolution must be read-only.
struct NativeModelGraphicWrite {int model=0;uint16_t selector=0xff;uint8_t frame=0,control=0x40;};
struct NativeModelGraphicClock {
 uint16_t selector=0xff;uint8_t frame=0,control=0x40;
 void stop(){selector=0xff;}
 bool start(uint16_t selected,const ModelEffectProgram& program,int& model){if(program.frames.empty())return false;auto next=*this;next.selector=selected;next.frame=0;next.control=uint8_t((next.control&0xc0u)|(uint8_t(program.frames[0][1])&63u));const int value=int16_t(uint16_t(program.frames[0][0]));*this=next;model=value;return true;}
 //489cf0 starts the variant program, then freezes its playback rate. The
 //first-model write observes the pre-freeze clock; static cases keep state.
 template<class Read> bool attachTrack(uint8_t variant,Read&& read,NativeModelGraphicWrite& event,bool& wrote){constexpr int selectors[]={5,6,7,8,0x1009,0x100a,0x100b,0x100c,-1,0x2009,0x200a,0x200b,0x200c,0x200d,-1,-1,0x3008,0x3009,0x300a,0x300b,0x300c,0x4004,0x4005,-1,-1};const int selected=variant<25?selectors[variant]:-1;auto next=*this;auto write=event;if(selected>=0){const auto* program=read(uint16_t(selected));int model=0;if(!program||!next.start(uint16_t(selected),*program,model))return false;write={model,next.selector,next.frame,next.control};}next.control&=63u;*this=next;if(selected>=0)event=write;wrote=selected>=0;return true;}
 template<class Read> bool advance(Read&& read,std::array<int,3>& models,int& count,std::array<NativeModelGraphicWrite,3>* events=nullptr){
  auto next=*this;std::array<int,3> writes{};std::array<NativeModelGraphicWrite,3> snapshots{};int total=0;for(int update=0;update<(next.control>>6);++update){if(next.selector==0xff)continue;if((next.control&63u)>1){--next.control;continue;}const auto* program=read(next.selector);if(!program)return false;const uint8_t header=uint8_t(program->flags);const int frames=header>>1;int target=-1;if(int(next.frame)<frames-1)target=int(next.frame)+1;else if(header&1u)target=0;else{next.stop();continue;}if(target>=int(program->frames.size()))return false;next.frame=uint8_t(target);next.control=uint8_t((next.control&0xc0u)|(uint8_t(program->frames[target][1])&63u));writes[total]=int16_t(uint16_t(program->frames[target][0]));snapshots[total]={writes[total],next.selector,next.frame,next.control};++total;}*this=next;models=writes;count=total;if(events)*events=snapshots;return true;
 }
};
static_assert(sizeof(NativeModelGraphicClock)==4,"Native model clock layout");
// 41e360/41e450/41e550: a separate two-bit update rate survives restarts;
// frame dwell uses only six bits, and a stopped sequence retains its last model.
struct ModelAnimationClock {
 int program=-1,frame=0,remaining=0,rate=1;bool active=false;
 std::weak_ptr<void> nativeOwner;
 bool selected(int index)const{return active&&program==index;}
 void start(int index,const ModelEffectProgram& p){program=index;frame=0;remaining=p.frames.front()[1]&63;active=true;}
 void step(const ModelEffectProgram& p){if(!nativeOwner.expired())return;for(int update=0;update<rate&&active;update++){if(remaining>1){--remaining;continue;}if(frame<int(p.frames.size())-1){++frame;remaining=p.frames[frame][1]&63;}else if(p.flags&1){frame=0;remaining=p.frames.front()[1]&63;}else active=false;}}
};
void trackAnimationArtworkTests(){
 std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-track-animations.bin",std::ios::binary);if(!file)throw std::runtime_error("Missing original track animations; run prepareTrackAnimations");const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});const auto data=decodeTrackAnimations(bytes);int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(int variant=0;variant<25;variant++){const auto& p=data.programs[variant];if(data.firstMesh[variant]<0){check(p.frames.empty(),"Static track variants have no invented model animation");continue;}ModelAnimationClock clock;clock.rate=0;clock.start(variant,p);for(int tick=0;tick<4;tick++)clock.step(p);check(clock.active&&clock.frame==0,"Original track program starts frozen at its first frame");clock.rate=1;for(int tick=0;tick<5;tick++){check(clock.active&&clock.frame==(tick&1),"Native track models alternate at one frame per simulation tick");clock.step(p);}const int stopped=clock.frame;clock.rate=0;for(int tick=0;tick<4;tick++)clock.step(p);check(clock.frame==stopped,"Stopping playback retains the current tread pose");clock.rate=1;clock.step(p);check(clock.frame!=stopped,"Resuming playback advances without restarting the sequence");
  for(int frame=0;frame<2;frame++)for(int yaw:{0,1024}){const auto image=rasterPartMesh(data.meshes,data.firstMesh[variant]+frame,0,yaw,0,{1,1,1},false,512);check(std::any_of(image.sprite.coverage.begin(),image.sprite.coverage.end(),[](auto v){return v!=0;}),"Every original tread model renders covered artwork at both headings");}
 }
 for(int mode=0;mode<10;mode++){auto bad=bytes;if(mode==0)bad.pop_back();else if(mode==1)bad.push_back(0);else if(mode<5)bad[mode*4]^=1;else bad[20+(mode-5)*4]^=1;bool rejected=false;try{decodeTrackAnimations(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed or mixed original track catalogs are rejected");}
 std::cout<<checks<<" original tread model, clock and artwork checks passed\n";
}
std::vector<uint8_t> modelEffectAnimationBytes(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-destruction-model-programs.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original effect model sequences; run prepare-destruction-effects.cjs");return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});}
ModelEffectAnimations decodeModelEffectAnimations(const std::vector<uint8_t>& b){
 constexpr size_t geometry=20+5*16+32*8;if(b.size()<geometry+20||b.size()>2*1024*1024||std::memcmp(b.data(),"TNMA",4)||le32(b.data()+4)!=2||le32(b.data()+8)!=5||le32(b.data()+12)!=32||size_t(le32(b.data()+16))!=b.size()-geometry)throw std::runtime_error("Invalid original effect model sequences");ModelEffectAnimations out;const int selectors[]={4,0x1001,0x2001,0x3000,0x400d},models[]={128,277,416,553,822};out.meshes=decodePartMeshes(std::vector<uint8_t>(b.begin()+geometry,b.end()),32);
 for(int i=0;i<5;i++){const auto p=b.data()+20+i*16;const int base=i==4?20:i*5,count=i==4?12:5,dwell=i==4?1:2,flags=i==4?24:10;if(le32(p)!=uint32_t(selectors[i])||le32(p+4)!=uint32_t(flags)||le32(p+8)!=uint32_t(base)||le32(p+12)!=uint32_t(count))throw std::runtime_error("Mixed original effect model sequence");auto& program=out.programs[i];program.selector=selectors[i];program.flags=flags;for(int j=0;j<count;j++){const auto f=b.data()+20+5*16+(base+j)*8;const int model=int(le32(f)),ticks=int(le32(f+4));if(model!=models[i]+j||ticks!=dwell||out.meshes.parts[base+j].model!=model)throw std::runtime_error("Mixed original effect animation frame");program.frames.push_back({model,ticks});}}return out;
}
void modelAnimationClockTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};ModelEffectProgram p{4,10,{{128,2},{129,2},{130,2},{131,2},{132,2}}};ModelAnimationClock c;c.start(0,p);check(c.active&&c.frame==0&&c.remaining==2&&c.rate==1,"Original effect model program starts its first mesh with the default one-update rate");for(int tick=0;tick<10;tick++){check(c.active&&c.frame==tick/2,"Five original models each retain their two-update dwell");c.step(p);}check(!c.active&&c.frame==4&&c.remaining==1,"Stopped model program retains its terminal mesh and packed dwell");c.step(p);check(c.frame==4&&!c.active,"Stopped model sequence cannot restart itself");c.rate=0;c.start(0,p);for(int tick=0;tick<8;tick++)c.step(p);check(c.active&&c.frame==0&&c.remaining==2&&c.rate==0,"Zero rate freezes animation and survives a program restart");for(int rate:{2,3}){c.rate=rate;c.start(0,p);c.step(p);check(c.frame==rate/2&&c.remaining==(rate%2?1:2)&&c.rate==rate,"Two-bit rate performs the original repeated clock updates");}
 p.flags|=1;c.rate=3;c.start(0,p);for(int tick=0;tick<10;tick++)c.step(p);check(c.active&&c.frame==0&&c.remaining==2,"Looping model program wraps within accelerated updates");p.frames={{128,250},{129,1}};p.flags=4;c.rate=1;c.start(0,p);check(c.remaining==58&&c.rate==1,"Frame byte high bits do not overwrite the separate playback rate");for(int tick=0;tick<58;tick++)c.step(p);check(c.frame==1&&c.remaining==1&&c.active,"Six-bit dwell advances at its original boundary");c.step(p);check(!c.active&&c.frame==1,"Nonlooping single-dwell terminal model stops on the next update");std::cout<<checks<<" original effect model-animation clock checks passed\n";
}
void modelEffectAnimationArtworkTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const auto bytes=modelEffectAnimationBytes();const auto data=decodeModelEffectAnimations(bytes);for(int i=0;i<4;i++){ModelAnimationClock c;const auto& p=data.programs[i];c.start(i,p);for(int j=0;j<5;j++){check(data.meshes.parts[i*5+j].model==p.frames[j][0],"Each era's five-frame sequence retains its original mesh identity");for(int yaw:{0,1024}){const auto image=rasterPartMesh(data.meshes,i*5+j,0,yaw,0,{1,1,1},false,512);check(std::any_of(image.sprite.coverage.begin(),image.sprite.coverage.end(),[](auto v){return v!=0;}),"Every original satellite destruction mesh renders covered source artwork");}c.step(p);c.step(p);}check(!c.active&&c.frame==4,"Actual source sequence terminates after ten updates");}
 {const auto& p=data.programs[4];ModelAnimationClock c;c.start(4,p);check(p.selector==0x400d&&p.flags==24&&p.frames.size()==12,"Original weapon19 muzzle sequence selects twelve nonlooping model frames");for(int j=0;j<12;j++){check(data.meshes.parts[20+j].model==822+j&&p.frames[j]==std::array<int,2>{822+j,1}&&c.active&&c.frame==j,"Muzzle flash preserves each original model and one-update dwell");const auto image=rasterPartMesh(data.meshes,20+j,0,0,0,{1,1,1},false,512);check(std::any_of(image.sprite.coverage.begin(),image.sprite.coverage.end(),[](auto v){return v!=0;}),"Original muzzle model renders covered artwork");c.step(p);}check(!c.active&&c.frame==11,"Stopped muzzle flash retains its terminal model until effect lifetime ends");}
 for(int mode=0;mode<10;mode++){auto bad=bytes;if(mode==0)bad.pop_back();else if(mode==1)bad.push_back(0);else if(mode<5)bad[mode*4]^=1;else bad[20+(mode-5)*4]^=1;bool rejected=false;try{decodeModelEffectAnimations(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Malformed or mixed original effect animation catalogs are refused");}std::cout<<checks<<" original effect model-sequence artwork checks passed\n";
}
