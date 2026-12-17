#pragma once
inline constexpr uint32_t CoopPingColor=0xffed8cff, CoopPingOutline=0xff410d5e;

struct MinimapIcon {int width=0,height=0,x=0,y=0;};
struct MinimapPage {int width=0,height=0;std::array<MinimapIcon,38> icons;std::vector<uint8_t> pixels;};
struct MinimapArtwork {std::array<MinimapPage,5> pages;};
MinimapArtwork decodeMinimapArtwork(const std::vector<uint8_t>& b){
 if(b.size()!=151313||std::memcmp(b.data(),"TNMM",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=5||le32(b.data()+12)!=38)throw std::runtime_error("Invalid original minimap artwork");MinimapArtwork out;size_t at=16;const int widths[]={188,300,287,299,300},heights[]={20,40,91,160,200};
 for(int i=0;i<5;i++){auto& page=out.pages[i];page.width=int(le32(b.data()+at));page.height=int(le32(b.data()+at+4));const auto length=le32(b.data()+at+8);at+=12;if(page.width!=widths[i]||page.height!=heights[i]||length!=uint32_t(page.width*page.height))throw std::runtime_error("Mixed original minimap sprite page");for(auto& icon:page.icons){auto word=[&](){const int value=b[at]|(b[at+1]<<8);at+=2;return value;};icon={word(),word(),word(),word()};if(icon.width<1||icon.height<1||icon.x+icon.width>page.width||icon.y+icon.height>page.height)throw std::runtime_error("Invalid original minimap sprite rectangle");}if(length>b.size()-at)throw std::runtime_error("Truncated original minimap sprite page");page.pixels.assign(b.begin()+at,b.begin()+at+length);at+=length;}if(at!=b.size())throw std::runtime_error("Trailing minimap artwork bytes");return out;
}
const MinimapArtwork& minimapArtwork(){static const auto art=[](){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/shared-minimap-art.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing original minimap art; run prepare-minimap.cjs");return decodeMinimapArtwork(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}();return art;}
struct MinimapMarker {int icon=0;double x=0,z=0;bool coopPing=false;int carrier=-1;};
template<class Ping>
void appendCoopPingRing(std::vector<MinimapMarker>& markers,const Ping& ping){
 if(ping.serial&&ping.age<Ping::RingMs)markers.push_back({22+(ping.age/65)%10,ping.x/65536.0,ping.z/65536.0,true});
}

inline PartMeshImage coopGroundPingImage(int age){
 // Sample the ordinary green movement cursor on its native 49 ms clock.
 static const auto data=loadCommandMarkers();
 constexpr int kind=0x4011-0x400e,tickMs=49;
 const auto& frames=data.sequences.at(kind).frames;
 CommandCursorMotion motion;
 size_t frame=0;
 int dwell=frames.front()[1]&63;
 for(int tick=0;tick<age/tickMs;++tick){
  motion.step(kind,data.sine);
  if(dwell>1)--dwell;
  else{frame=(frame+1)%frames.size();dwell=frames[frame][1]&63;}
 }
 auto next=motion;
 next.step(kind,data.sine);
 const double fraction=double(age%tickMs)/tickMs;
 motion.yaw=(motion.yaw+int(std::lround(partAngularSigned(next.yaw-motion.yaw)*fraction)))&4095;
 motion.scale=int(std::lround(motion.scale+(next.scale-motion.scale)*fraction));
 const auto rotation=motion.matrix(data.sine);
 return rasterPartMesh(data.meshes,frames[frame][0]-663,0,0,0,{1,1,1},false,256,&rotation);
}

template<class Plot>
void paintCoopPingShape(const ScenerySprite& sprite,double originX,double originY,double sx,double sy,
                       int left,int top,int right,int bottom,const Plot& plot){
 // Keep the native silhouette and replace its green with the outlined co-op ping.
 const int x0=std::max(left-1,int(std::floor(originX))),y0=std::max(top-1,int(std::floor(originY)));
 const int x1=std::min(right+1,int(std::ceil(originX+sprite.width*sx)));
 const int y1=std::min(bottom+1,int(std::ceil(originY+sprite.height*sy)));
 for(int pass=0;pass<2;++pass)for(int row=y0;row<y1;++row)for(int col=x0;col<x1;++col){
  const int u=int(std::floor((col+.5-originX)/sx)),v=int(std::floor((row+.5-originY)/sy));
  if(u<0||v<0||u>=sprite.width||v>=sprite.height)continue;
  const auto index=size_t(v)*sprite.width+u;
  if(!(sprite.coverage.empty()?sprite.pixels[index]:sprite.coverage[index]))continue;
  if(pass)plot(col,row,CoopPingColor);
  else{
   plot(col-1,row,0xff000000);plot(col+1,row,0xff000000);
   plot(col,row-1,0xff000000);plot(col,row+1,0xff000000);
  }
 }
}

template<class Ping,class Layout>
void drawCoopWorldPing(const Ping& ping,const ContactWorld& world,const Camera& camera,
                       const Layout& layout,void* pixels,int pitch){
 if(!ping.serial||ping.age>=Ping::WorldMs)return;
 const double x=ping.x/65536.0,z=ping.z/65536.0;
 if(x<0||z<0||x>=world.dimension-1||z>=world.dimension-1)return;
 const double projectedX=(x-z)*24+(world.dimension-1)*24+48;
 const double projectedY=(x+z)*12+234-world.height(x,z)*(6*7.9289566e-05);
 const double sx=double(layout.width)/layout.sourceWidth,sy=double(layout.height)/layout.sourceHeight;
 const auto screenX=[&](double x){return layout.left+(x-camera.x-layout.left)*sx;};
 const auto screenY=[&](double y){return layout.top+(y-camera.y-layout.top)*sy;};
 const int left=layout.left,top=layout.top,right=left+layout.width,bottom=top+layout.height;
 const auto image=coopGroundPingImage(ping.age);
 const double originX=screenX(projectedX+image.x),originY=screenY(projectedY+image.y);
 const auto plot=[&](int col,int row,uint32_t color){
  if(col>=left&&col<right&&row>=top&&row<bottom)
   reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+row*pitch)[col]=color;
 };
 paintCoopPingShape(image.sprite,originX,originY,sx,sy,left,top,right,bottom,plot);
}
struct Minimap {
 static constexpr uint32_t PartnerDot=0xff68f5ed, PartnerEdge=0xff163844, CoopOutline=0xffff302c;
 const ContactWorld& world;std::vector<uint8_t> terrain;int zoom=65536;bool prepared=false;
 explicit Minimap(const ContactWorld& w):world(w){}
 static int nearest(const std::vector<uint32_t>& palette,int r,int g,int b){int best=0,distance=0x7fffffff;for(int i=0;i<256;i++){const int dr=r-int((palette[i]>>16)&255),dg=g-int((palette[i]>>8)&255),db=b-int(palette[i]&255),d=dr*dr+dg*dg+db*db;if(d<distance){distance=d;best=i;}}return best;}
 static std::vector<uint8_t> ramp(const std::vector<uint32_t>& palette,int count,std::array<int,3> light,std::array<int,3> dark){std::vector<uint8_t> out(count+1);std::array<double,3> color{double(light[0]),double(light[1]),double(light[2])};for(int i=count;i>=0;i--){out[i]=uint8_t(nearest(palette,int(color[0]),int(color[1]),int(color[2])));if(count)for(int c=0;c<3;c++)color[c]-=double(light[c]-dark[c])/count;}return out;}
 void prepare(const std::vector<uint32_t>& palette){
  if(prepared)return;if(palette.size()!=256||world.dimension<2||world.dimension>127)throw std::runtime_error("Invalid minimap world");terrain.assign(128*128,0);int depth=0;for(const auto& cell:world.cells)if(cell.water)depth=std::max(depth,cell.water/0x3144-cell.base);
  const std::array<std::vector<uint8_t>,5> ground{{ramp(palette,48,{252,252,96},{180,76,0}),ramp(palette,48,{80,176,28},{24,72,12}),ramp(palette,48,{168,128,92},{64,28,0}),ramp(palette,48,{136,136,136},{24,24,24}),ramp(palette,48,{252,252,252},{180,180,180})}};
  const std::array<std::vector<uint8_t>,6> liquid{{ramp(palette,depth,{168,0,0},{252,0,0}),ramp(palette,depth,{0,20,92},{0,152,252}),ramp(palette,depth,{64,28,0},{168,128,92}),ramp(palette,depth,{120,144,164},{192,220,232}),ramp(palette,depth,{4,72,0},{80,176,28}),ramp(palette,depth,{24,24,24},{72,72,72})}};constexpr int light[]={0,4,-2,-4,2,1,-3,-1,3};
  for(int z=0;z<world.dimension-1;z++)for(int x=0;x<world.dimension-1;x++){const auto& cell=world.cells.at(world.cell(x,z));if(cell.water&&cell.base<=cell.water/0x3144&&cell.type>=0&&cell.type<6)terrain[z*128+x]=liquid[cell.type][std::clamp(cell.water/0x3144-cell.base,0,depth)];else{const int lighting=x<world.dimension-2&&z<world.dimension-2?light[world.slope(x,z)]*2:x;terrain[z*128+x]=ground.at(cell.material[0])[std::clamp(cell.base+8+lighting,0,47)];}}
  // 4384a0/438570: separable1:2:1 RGB filter, palette nearest after each pass.
  for(int pass=0;pass<2;pass++)for(int row=world.dimension-1;row>=0;row--){std::array<uint8_t,128> line{};for(int i=0;i<world.dimension;i++)line[i]=terrain[pass?row*128+i:i*128+row];for(int i=world.dimension-1;i>=0;i--){const auto a=palette[line[std::max(0,i-1)]],b=palette[line[i]],c=palette[line[std::min(world.dimension-1,i+1)]];std::array<int,3> color{};for(int ch=0;ch<3;ch++){const int shift=(2-ch)*8;color[ch]=int(((a>>shift)&255)+2*((b>>shift)&255)+((c>>shift)&255))/4;}terrain[pass?row*128+i:i*128+row]=uint8_t(nearest(palette,color[0],color[1],color[2]));}}prepared=true;
 }
 void zoomBy(int direction){zoom=std::clamp(zoom+direction*8192,65536,196608);}
 //42d490 DIK_COMMA/PERIOD ->42dbf0/42dc00 ->46d040. This changes
 //only the original sidebar map crop, independently of world-camera zoom.
 bool zoomKey(const SDL_Event& event){
  if(event.type!=SDL_EVENT_KEY_DOWN)return false;
  const int direction=event.key.key==SDLK_COMMA?-1:event.key.key==SDLK_PERIOD?1:0;
  if(!direction)return false;zoomBy(direction);return true;
 }
 std::array<double,4> crop(double viewX,double viewZ)const{const double size=(world.dimension-1)*65536.0/zoom;return {std::clamp(viewX-size/2,0.0,world.dimension-1-size),std::clamp(viewZ-size/2,0.0,world.dimension-1-size),size,size};}
 std::array<int,2> project(double x,double z,const std::array<double,4>& bounds)const{const double px=(std::clamp(std::trunc(x),0.0,double(world.dimension-1))-bounds[0])/bounds[2],pz=(std::clamp(std::trunc(z),0.0,double(world.dimension-1))-bounds[1])/bounds[3];return {80+int(std::floor((px-pz)*72+.5)),8+int(std::floor((px+pz)*72+.5))};}
 void icon(const MinimapMarker& marker,const std::array<double,4>& bounds,const std::vector<uint32_t>& palette,void* pixels,int pitch)const{
  if(marker.icon<0||marker.icon>=38)throw std::runtime_error("Invalid minimap icon");
  const ContactVector location{marker.x,0,marker.z};
  if(location.x<bounds[0]||location.z<bounds[1]||location.x>bounds[0]+bounds[2]+1||location.z>bounds[1]+bounds[3]+1)return;const auto& page=minimapArtwork().pages[std::min(4,int((zoom-65536)/39321.6015625))];const auto& sprite=page.icons[marker.icon];const auto point=project(location.x,location.z,bounds);for(int y=0;y<sprite.height;y++){const int py=point[1]-sprite.height/2+y;if(py<8||py>=152)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+py*pitch);for(int x=0;x<sprite.width;x++){const int px=point[0]-sprite.width/2+x;if(px<8||px>=152)continue;const auto color=page.pixels[(sprite.y+y)*page.width+sprite.x+x];if(color)row[px]=marker.coopPing?CoopPingColor:palette[color];}}
 }
 // Stretch the recovered footprint's empty interior, retaining its one-pixel outline.
 void cameraFootprint(double viewX,double viewZ,const std::array<double,4>& bounds,const std::vector<uint32_t>& palette,void* pixels,int pitch,int owner,int viewWidth,int viewHeight,bool coop=false)const{
  const auto& page=minimapArtwork().pages[0];const auto& sprite=page.icons[8+owner];const auto center=project(viewX,viewZ,bounds);
  const double scale=coop?zoom/65536.0:1;
  const int width=std::max(2,int(std::lround(sprite.width*viewWidth*scale/464.0))),height=std::max(2,int(std::lround(sprite.height*viewHeight*scale/464.0)));
  for(int y=0;y<height;y++){const int py=center[1]-height/2+y;if(py<8||py>=152)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+py*pitch);for(int x=0;x<width;x++){if(x&&x!=width-1&&y&&y!=height-1)continue;const int px=center[0]-width/2+x;if(px<8||px>=152)continue;const int sx=x==width-1?sprite.width-1:x==0?0:1,sy=y==height-1?sprite.height-1:y==0?0:1;const auto color=page.pixels[(sprite.y+sy)*page.width+sprite.x+sx];if(color)row[px]=coop?CoopOutline:palette[color];}}
 }
 void drawPartnerDot(ContactVector partner,const std::array<double,4>& bounds,void* pixels,int pitch)const{
  if(partner.x<bounds[0]||partner.z<bounds[1]||partner.x>bounds[0]+bounds[2]||partner.z>bounds[1]+bounds[3])return;
  drawCraneDot(project(partner.x,partner.z,bounds),PartnerDot,pixels,pitch);
 }
 void drawCraneDot(const std::array<int,2>& point,uint32_t color,void* pixels,int pitch)const{
  for(int y=-3;y<=3;++y){
   const int py=point[1]+y;
   if(py<8||py>=152)continue;
   auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+py*pitch);
   for(int x=-3;x<=3;++x){
    const int px=point[0]+x,distance=x*x+y*y;
    if(px<8||px>=152||distance>10)continue;
    row[px]=distance<=4?color:PartnerEdge;
   }
  }
 }
 void draw(const std::vector<uint32_t>& palette,double viewX,double viewZ,const std::vector<MinimapMarker>& markers,void* pixels,int pitch,int owner=0,int viewWidth=464,int viewHeight=464,const std::optional<ContactVector>& partner={},const std::optional<ContactVector>& splitPrimary={}){
  prepare(palette);const auto bounds=crop(viewX,viewZ);for(int y=8;y<152;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+y*pitch);for(int x=8;x<152;x++){const double nx=(x+.5-80)/72,ny=(y+.5-8)/72,wx=(ny+nx)/2,wz=(ny-nx)/2;row[x]=palette[wx>=0&&wz>=0&&wx<1&&wz<1?terrain[std::clamp(int(bounds[1]+wz*bounds[3]),0,127)*128+std::clamp(int(bounds[0]+wx*bounds[2]),0,127)]:0];}}
  for(const auto& marker:markers)if(marker.carrier<0)icon(marker,bounds,palette,pixels,pitch);
  if(!splitPrimary){
   if((zoom==65536||partner)&&owner>=0&&owner<4)
    cameraFootprint(viewX,viewZ,bounds,palette,pixels,pitch,owner,viewWidth,viewHeight,bool(partner));
   if(partner)drawPartnerDot(*partner,bounds,pixels,pitch);
  }
  for(const auto& marker:markers)if(marker.carrier>=0)icon(marker,bounds,palette,pixels,pitch);
  if(splitPrimary){
   const auto visible=[&](ContactVector p){
    return p.x>=bounds[0]&&p.z>=bounds[1]&&p.x<=bounds[0]+bounds[2]&&p.z<=bounds[1]+bounds[3];
   };
   auto primary=project(splitPrimary->x,splitPrimary->z,bounds);
   auto secondary=partner?project(partner->x,partner->z,bounds):primary;
   const bool primaryVisible=visible(*splitPrimary),secondaryVisible=partner&&visible(*partner);
   // Show both seats when their point icons would otherwise cover each other.
   if(primaryVisible&&secondaryVisible&&primary==secondary){primary[0]-=3;secondary[0]+=3;}
   if(primaryVisible)drawCraneDot(primary,0xffff4949u,pixels,pitch);
   if(secondaryVisible)drawCraneDot(secondary,0xff53ed74u,pixels,pitch);
  }
 }
};
std::array<double,2> minimapViewPoint(const TankDrive& drive,const Camera& camera){double x=0,z=0;if(drive.terrain(camera.x+(camera.left+camera.right)/2,camera.y+(camera.top+camera.bottom)/2,x,z))return {x,z};const double difference=(camera.x+(camera.left+camera.right)/2-((drive.c.dimension-1)*24+48))/24,sum=(camera.y+(camera.top+camera.bottom)/2-234)/12;return {std::clamp((sum+difference)/2,0.0,double(drive.c.dimension-1)),std::clamp((sum-difference)/2,0.0,double(drive.c.dimension-1))};}
std::vector<MinimapMarker> minimapTankMarkers(const ContactPhysics& physics,const DriveData& data,int local,int selected,uint64_t ticks,const std::function<int(int)>& swatch={},const std::vector<int>* selection=nullptr,const std::function<int(int)>& deploymentFrame={}){
 std::vector<MinimapMarker> out;const auto& c=physics.c;for(size_t group=0;group<c.stacks.size();group++){if(c.stacks[group].size()<2)continue;const auto stats=tankComposition(c,data,int(group));if(stats.radar<0)continue;const int owner=c.pieces[stats.radar].variant;if(owner<0||owner>=4)continue;const auto point=physics.position(c.stacks[group].front());const int pulse=owner!=local&&deploymentFrame?deploymentFrame(int(group)):-1;const int groupColor=swatch?swatch(int(group)):6;const int style=pulse>=0?22+std::clamp(pulse,0,9):owner==local?(groupColor>=0&&groupColor<6?16+groupColor:owner):12+owner;out.push_back({style,point.x,point.z});}const auto groups=selection?*selection:std::vector<int>{selected};for(int group:groups)if(group>=0&&group<int(c.stacks.size())&&!c.stacks[group].empty()&&((ticks/2)&1)){const auto stats=tankComposition(c,data,group);if(stats.radar>=0&&c.pieces[stats.radar].variant==local){const auto point=physics.position(c.stacks[group].front());out.push_back({32,point.x,point.z});}}return out;
}

void minimapTests(const ContactWorld& world,const std::vector<uint32_t>& palette,const TankDrive& drive){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};
 const auto& art=minimapArtwork();check(art.pages[0].icons[8].width==20&&art.pages[4].icons[8].width==100,"Original minimap camera footprint retains five zoom sizes");check(art.pages[0].icons[34].width==6&&art.pages[0].icons[37].width==1,"Original receiver and idle sheep use their own recovered icon rectangles");
 Minimap map(world);const double edge=world.dimension-1;const auto bounds=map.crop(edge/2,edge/2);check(bounds==std::array<double,4>{0,0,edge,edge},"Default minimap covers complete terrain");check(map.project(0,0,bounds)==std::array<int,2>{80,8},"Minimap north corner");check(map.project(edge,0,bounds)==std::array<int,2>{152,80},"Minimap east corner");check(map.project(0,edge,bounds)==std::array<int,2>{8,80},"Minimap west corner");check(map.project(edge,edge,bounds)==std::array<int,2>{80,152},"Minimap south corner");
 for(int i=0;i<32;i++)map.zoomBy(1);check(map.zoom==196608,"Original minimap zoom clamps at triple scale");const auto crop=map.crop(-100,edge+100);check(crop[0]==0&&std::abs(crop[1]-edge*2/3)<1e-8&&std::abs(crop[2]-edge/3)<1e-8,"Zoom crop stays within map bounds");for(int i=0;i<32;i++)map.zoomBy(-1);check(map.zoom==65536,"Original minimap zoom lower bound");
 std::vector<uint32_t> gray(256);for(int i=0;i<256;i++)gray[i]=0xff000000u|uint32_t(i)*0x10101;const auto ramp=Minimap::ramp(gray,4,{200,200,200},{0,0,0});check(ramp==std::vector<uint8_t>({0,50,100,150,200}),"Recovered gradient includes both endpoint colors in original order");gray[12]=gray[11];check(Minimap::nearest(gray,11,11,11)==11,"Palette nearest retains first duplicate color");
 const int pitch=640*4+16;const uint32_t sentinel=0xff12feabu;std::vector<uint32_t> pixels((pitch/4)*480,sentinel);map.draw(palette,edge/2,edge/2,{},pixels.data(),pitch,-1);check(map.prepared&&map.terrain.size()==16384,"Both live worlds generate the original128-square terrain overview");bool untouched=true;for(int y=0;y<480;y++)for(int x=0;x<pitch/4;x++)if(x<8||x>=152||y<8||y>=152)untouched&=pixels[y*(pitch/4)+x]==sentinel;check(untouched,"Minimap drawing preserves scene, sidebar borders and padded pitch");check(pixels[8*(pitch/4)+8]==palette[0],"Outside diamond is black palette zero");const auto terrain=map.terrain;if(world.levelIndex==0){const auto& dark=world.cells.at(world.cell(33,94));check(dark.type==5&&dark.water&&dark.base<=dark.water/0x3144,"Stone Age1 dark water is tagged as source liquid type5");int maxDepth=0;for(const auto& cell:world.cells)if(cell.water)maxDepth=std::max(maxDepth,cell.water/0x3144-cell.base);const auto darkRamp=Minimap::ramp(palette,maxDepth,{24,24,24},{72,72,72});check(palette[terrain[94*128+33]]==palette[darkRamp[dark.water/0x3144-dark.base]],"Interior Stone Age1 dark water uses the recovered liquid5 gray map ramp");}map.prepare(palette);check(map.terrain==terrain,"Prepared overview is cached without simulation mutation");
 std::fill(pixels.begin(),pixels.end(),sentinel);map.icon({8,edge/2,edge/2},bounds,palette,pixels.data(),pitch);const auto& sprite=art.pages[0].icons[8];bool matches=true;const auto center=map.project(edge/2,edge/2,bounds);int opaque=0;for(int y=0;y<sprite.height;y++)for(int x=0;x<sprite.width;x++){const auto source=art.pages[0].pixels[(sprite.y+y)*art.pages[0].width+sprite.x+x];matches&=pixels[(center[1]-sprite.height/2+y)*(pitch/4)+center[0]-sprite.width/2+x]==(source?palette[source]:sentinel);opaque+=source!=0;}check(matches&&opaque>0,"Camera footprint uses original zero-key sprite pixels");
 for(int owner=0;owner<4;owner++)for(int aperture:{464,592,678})for(double scale:{1.0,.85,.5}){const int vw=int(std::ceil(aperture/scale)),vh=int(std::ceil(464/scale)),fw=int(std::lround(20*vw/464.0)),fh=int(std::lround(20*vh/464.0));std::fill(pixels.begin(),pixels.end(),sentinel);map.cameraFootprint(edge/2,edge/2,bounds,palette,pixels.data(),pitch,owner,vw,vh);const auto& r=art.pages[0].icons[8+owner];const auto color=palette[art.pages[0].pixels[r.y*art.pages[0].width+r.x]];bool exact=true;for(int y=0;y<480;y++)for(int x=0;x<pitch/4;x++){const int dx=x-(center[0]-fw/2),dy=y-(center[1]-fh/2);const bool border=dx>=0&&dx<fw&&dy>=0&&dy<fh&&(dx==0||dx==fw-1||dy==0||dy==fh-1);exact&=pixels[y*(pitch/4)+x]==(border?color:sentinel);}check(exact,"Live camera footprint scales both axes with zoom/aspect, keeps original color and one-pixel outline, and preserves HUD/padding");}
 std::fill(pixels.begin(),pixels.end(),sentinel);map.cameraFootprint(0,0,bounds,palette,pixels.data(),pitch,0,1356,928);bool clipped=true;for(int y=0;y<480;y++)for(int x=0;x<pitch/4;x++)if(x<8||x>=152||y<8||y>=152)clipped&=pixels[y*(pitch/4)+x]==sentinel;check(clipped,"Enlarged footprint clips at minimap edges without touching frame or scene");
 const ContactVector crane{edge/2,world.height(edge/2,edge/2)/65536.0+32,edge/2};
 std::fill(pixels.begin(),pixels.end(),sentinel);map.drawPartnerDot(crane,bounds,pixels.data(),pitch);
 check(pixels[center[1]*(pitch/4)+center[0]]==Minimap::PartnerDot,"Partner crane marker uses planar coordinates even at altitude");
 const std::vector<MinimapMarker> carriedSheep{{37,crane.x,crane.z,false,1}};
 map.draw(palette,edge/2,edge/2,carriedSheep,pixels.data(),pitch,0,464,464,crane);
 const auto& sheep=art.pages[0].icons[37];
 const auto sheepColor=art.pages[0].pixels[sheep.y*art.pages[0].width+sheep.x];
 check(sheepColor&&pixels[center[1]*(pitch/4)+center[0]]==palette[sheepColor],"Carried sheep stays visible over the crane marker at its planar position");
 Camera camera;camera.x=(edge*24+48)-320;camera.y=edge*12+234-240;const auto view=minimapViewPoint(drive,camera);check(view[0]>=0&&view[0]<=edge&&view[1]>=0&&view[1]<=edge,"Camera footprint derives a bounded actual view position");camera.x+=96;const auto moved=minimapViewPoint(drive,camera);check(std::abs(moved[0]-view[0])+std::abs(moved[1]-view[1])>.1,"Camera square follows view movement");
 std::ifstream file(std::string(SDL_GetBasePath())+"world-assets/shared-minimap-art.bin",std::ios::binary);const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});for(int mode=0;mode<5;mode++){auto broken=bytes;if(mode==0)broken.pop_back();if(mode==1)broken[4]=2;if(mode==2)broken[16]=0;if(mode==3)broken[28]=0;if(mode==4)broken.push_back(0);bool refused=false;try{decodeMinimapArtwork(broken);}catch(const std::exception&){refused=true;}check(refused,"Malformed or mixed minimap caches are refused");}
 std::cout<<checks<<" shared original minimap checks passed\n";
}
