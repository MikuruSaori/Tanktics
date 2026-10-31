#pragma once
// Requested pause-menu presentation trial. Uses the original frontend assets;
// its layout and panel colors are a modernization, pending user acceptance.
struct GameplayPauseArt {
 struct Glyph{int width=0,height=0;uint32_t offset=0;};
 std::vector<uint32_t> frameArt,buttonArt,hoverArt,footerArt;
 std::array<Glyph,256> glyphs{};std::vector<uint8_t> letters,palette,background;std::array<std::vector<uint8_t>,10> tanks,cursors;std::array<std::vector<uint32_t>,10> logoArt;
 // One geometry definition for rendering and pointer admission, in the640px panel canvas.
 static SDL_FRect option(int index){return index<2?SDL_FRect{130,191.0f+index*62,380,54}:index==2?SDL_FRect{112,320,416,30}:index<5?SDL_FRect{112.0f+(index-3)*208,354,208,30}:SDL_FRect{112,388,416,30};}
 SDL_Texture* texture=nullptr;SDL_Texture* cursorTexture=nullptr;SDL_Renderer* renderer=nullptr;int previousFrame=-1,previousSelection=-1,previousCursor=-1;bool previousSmooth=false,previousWide=false,previousTen=false,previousFull=false,previousConfirm=false,previousController=false;
 static std::vector<uint8_t> read(const char* name,size_t count){std::ifstream file(std::string(SDL_GetBasePath())+"../assets/"+name,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});if(bytes.size()!=count)throw std::runtime_error(std::string("Invalid original pause/menu asset: ")+name);return bytes;}
 static std::vector<uint32_t> cutout(const std::vector<uint8_t>& source,int width,int height,const std::vector<uint8_t>& palette){
  std::vector<uint8_t> outside(source.size(),0);std::vector<size_t> pending;auto admit=[&](size_t i){if(palette[source[i]*3]<=32&&palette[source[i]*3+1]<=32&&palette[source[i]*3+2]<=32&&!outside[i]){outside[i]=1;pending.push_back(i);}};for(int x=0;x<width;x++){admit(size_t(x));admit(size_t(height-1)*width+x);}for(int y=0;y<height;y++){admit(size_t(y)*width);admit(size_t(y)*width+width-1);}while(!pending.empty()){const size_t i=pending.back();pending.pop_back();const int x=int(i%width),y=int(i/width);if(x)admit(i-1);if(x+1<width)admit(i+1);if(y)admit(i-width);if(y+1<height)admit(i+width);}std::vector<uint32_t> pixels(source.size(),0);for(size_t i=0;i<source.size();i++)if(!outside[i]){const int c=source[i];pixels[i]=0xff000000u|uint32_t(palette[c*3])<<16|uint32_t(palette[c*3+1])<<8|palette[c*3+2];}return pixels;
 }
 explicit GameplayPauseArt(SDL_Renderer* r):renderer(r){
  const auto metadata=read("newhead-glyphs.bin",2048);letters=read("newhead-pixels.idx",97604);palette=read("palette.rgb",768);background=read("base.idx",640*480);
  for(int i=0;i<256;i++){auto& glyph=glyphs[i];const auto* p=metadata.data()+i*8;glyph={int(p[0])|(int(p[1])<<8),int(p[2])|(int(p[3])<<8),le32(p+4)};if(glyph.width<1||glyph.width>64||glyph.height<1||glyph.height>64||glyph.offset+size_t(glyph.width)*glyph.height>letters.size())throw std::runtime_error("Invalid original pause font");}
  frameArt=cutout(background,640,480,palette);const auto button=read("widget_0_0.idx",206*93),hover=read("widget_0_1.idx",206*93);buttonArt=cutout(button,206,93,palette);hoverArt.resize(hover.size());for(size_t i=0;i<hover.size();i++)if(hover[i])hoverArt[i]=color(hover[i]);
  std::vector<uint8_t> footer(568*64);for(int y=0;y<64;y++)for(int x=0;x<568;x++){const int sx=x+40,sy=y+416;footer[size_t(y)*568+x]=(sx>=90&&sx<556&&sy>=424&&sy<464)?background[size_t(sy)*640+558]:background[size_t(sy)*640+sx];}footerArt=cutout(footer,568,64,palette);
  for(int i=0;i<10;i++){const auto name="widget_6_"+std::to_string(i)+".idx",cursor="cursor_"+std::to_string(i)+".idx";tanks[i]=read(name.c_str(),111*127);cursors[i]=read(cursor.c_str(),36*36);}
  // Exact main-menu header composition, reduced uniformly; no custom logo contour.
  for(int frame=0;frame<10;frame++){std::vector<uint8_t> header(background.begin(),background.begin()+640*160);for(int y=0;y<127;y++)for(int x=0;x<111;x++){const auto index=tanks[frame][size_t(y)*111+x];if(index||frame!=0)header[size_t(y+16)*640+x+265]=index;}// Below the banner, remove only the adjacent main-menu button placeholders;
   // retain the original red medallion outline and every pixel inside it.
   for(int y=124;y<160;y++){int left=640,right=-1;for(int x=40;x<600;x++){const int k=header[size_t(y)*640+x]*3;if(palette[k]>=16&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2){left=std::min(left,x);right=std::max(right,x);}}for(int x=40;x<600;x++)if(x<left-2||x>right+2)header[size_t(y)*640+x]=background[200*640+40];}
   logoArt[size_t(frame)]=cutout(header,640,160,palette);}
  cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,36,36);if(!cursorTexture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
  texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,640,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 }
 ~GameplayPauseArt(){SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);}
 GameplayPauseArt(const GameplayPauseArt&)=delete;GameplayPauseArt& operator=(const GameplayPauseArt&)=delete;
 uint32_t color(int index)const{return 0xff000000u|uint32_t(palette[index*3])<<16|uint32_t(palette[index*3+1])<<8|palette[index*3+2];}
 std::vector<uint32_t> compose(int frame,int selected,bool smooth,bool widescreen,bool ten=false,bool full=false,bool confirm=false,bool controller=false)const{
  std::vector<uint32_t> pixels(640*480,0);auto pixel=[&](int x,int y,uint32_t rgb){if(x>=0&&y>=0&&x<640&&y<480)pixels[size_t(y)*640+x]=rgb;};
  auto rect=[&](int x,int y,int w,int h,uint32_t rgb){for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)pixel(xx,yy,rgb);};
  auto border=[&](int x,int y,int w,int h,uint32_t rgb){rect(x,y,w,1,rgb);rect(x,y+h-1,w,1,rgb);rect(x,y,1,h,rgb);rect(x+w-1,y,1,h,rgb);};
  auto patch=[&](const std::vector<uint32_t>& source,int stride,int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh,bool flip=false){for(int y=0;y<dh;y++)for(int x=0;x<dw;x++){const int py=sy+(flip?sh-1-y*sh/dh:y*sh/dh);const auto c=source[size_t(py)*stride+sx+x*sw/dw];if(c>>24)pixel(dx+x,dy+y,c);}};
  // Original header is scaled as one complete graphic. Straight body runs
  // match its scale, while all interface lettering below remains native size.
  rect(106,52,428,396,color(background[200*640+40]));
  patch(frameArt,640,0,160,40,240,76,53,31,372);patch(frameArt,640,600,160,40,240,533,53,31,372);
  patch(frameArt,640,0,440,40,40,76,425,31,31);patch(frameArt,640,40,0,200,40,107,425,426,31,true);patch(frameArt,640,600,440,40,40,533,425,31,31);
  patch(footerArt,568,0,0,568,64,88,426,464,38);
  auto text=[&](const std::string& label,int position,int top,bool centered=true){int width=0;for(unsigned char c:label)width+=glyphs[c].width;int left=centered?position-width/2:position;for(unsigned char c:label){const auto& g=glyphs[c];for(int y=0;y<g.height;y++)for(int x=0;x<g.width;x++){const int index=letters[g.offset+size_t(y)*g.width+x];if(index)pixel(left+x,top+y,color(index));}left+=g.width;}};
  patch(logoArt[size_t(frame)],640,0,0,640,160,76,22,488,122);
  text("PAUSED",320,151);
  if(confirm){text("ARE YOU SURE?",320,220);text("RETURN TO MAIN MENU",320,280);text(controller?"X / O":"Y / N",320,334);text(controller?"O TO CANCEL":"ESC TO CANCEL",320,431);return pixels;}
  const std::array<std::string,6> labels{{"RESUME","MAIN MENU","SMOOTH MOTION","16:9","16:10","BORDERLESS FULLSCREEN"}};
  auto buttonFrame=[&](const std::vector<uint32_t>& art,int x,int y,int width,int height){patch(art,206,0,0,10,10,x,y,10,10);patch(art,206,20,0,12,10,x+10,y,width-20,10);patch(art,206,196,0,10,10,x+width-10,y,10,10);patch(art,206,0,12,10,8,x,y+10,10,height-20);patch(art,206,196,12,10,8,x+width-10,y+10,10,height-20);patch(art,206,0,83,10,10,x,y+height-10,10,10);patch(art,206,20,83,12,10,x+10,y+height-10,width-20,10);patch(art,206,196,83,10,10,x+width-10,y+height-10,10,10);};
  for(int i=0;i<6;i++){const auto row=option(i);const int x=int(row.x),y=int(row.y),rw=int(row.w),rh=int(row.h);if(i<2){rect(x+8,y+8,rw-16,rh-16,color(background[200*640+40]));buttonFrame(buttonArt,x,y,rw,rh);if(i==selected)buttonFrame(hoverArt,x,y,rw,rh);text(labels[i],320,y+12);}else{if(i==selected){rect(x,y,rw,rh,0xff005c8c);border(x,y,rw,rh,0xff30c8ec);}const int bx=x+1,by=y+5;rect(bx+2,by+2,21,21,0xff001020);border(bx,by,21,21,0xff00a4d4);border(bx+1,by+1,19,19,0xff007cac);if(i==2?smooth:i==3?widescreen&&!ten:i==4?widescreen&&ten:full){for(int k=0;k<5;k++)rect(bx+4+k,by+9+k,2,2,0xffffb820);for(int k=0;k<8;k++)rect(bx+8+k,by+13-k,2,2,0xffffb820);}text(labels[i],x+32,y,false);}}
  text("ESC / P TO RESUME",320,431);return pixels;
 }
 void draw(int frame,int selected,bool smooth,bool widescreen,bool ten,bool full,bool confirm=false){
  if(frame!=previousFrame||selected!=previousSelection||smooth!=previousSmooth||widescreen!=previousWide||ten!=previousTen||full!=previousFull||confirm!=previousConfirm||tankticsControllerLastInput!=previousController){const auto pixels=compose(frame,selected,smooth,widescreen,ten,full,confirm,tankticsControllerLastInput);if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),640*4))throw std::runtime_error(SDL_GetError());previousFrame=frame;previousSelection=selected;previousSmooth=smooth;previousWide=widescreen;previousTen=ten;previousFull=full;previousConfirm=confirm;previousController=tankticsControllerLastInput;}
  const SDL_FRect target{float((W-640)/2),0,640,480};SDL_RenderTexture(renderer,texture,nullptr,&target);
  // Frontend cursor is a ten-frame75ms animation; its zero index is transparent.
  SDL_HideCursor();const int cursorFrame=int(SDL_GetTicks()/75%10);if(cursorFrame!=previousCursor){std::array<uint32_t,36*36> pixels{};for(size_t i=0;i<pixels.size();i++)if(cursors[cursorFrame][i])pixels[i]=color(cursors[cursorFrame][i]);if(!SDL_UpdateTexture(cursorTexture,nullptr,pixels.data(),36*4))throw std::runtime_error(SDL_GetError());previousCursor=cursorFrame;}
  float wx=0,wy=0,x=0,y=0;SDL_GetMouseState(&wx,&wy);if(!tankticsControllerLastInput&&SDL_RenderCoordinatesFromWindow(renderer,wx,wy,&x,&y)&&x>=0&&y>=0&&x<W&&y<H){const SDL_FRect cursor{std::clamp(x,0.0f,float(W-36)),std::clamp(y,0.0f,float(H-36)),36,36};SDL_RenderTexture(renderer,cursorTexture,nullptr,&cursor);}
 }
};
