#pragma once
// Requested pause-menu presentation trial. Uses the original frontend assets;
// its layout and panel colors are a modernization, pending user acceptance.
struct GameplayPauseArt {
 struct Glyph{int width=0,height=0;uint32_t offset=0;};
 std::array<Glyph,256> glyphs{};std::vector<uint8_t> letters,palette,background;std::array<std::vector<uint8_t>,10> tanks,cursors;
 // One geometry definition for rendering and pointer admission, in the640px panel canvas.
 static SDL_FRect option(int index){return index<2?SDL_FRect{130,191.0f+index*62,380,54}:index==2?SDL_FRect{150,326,340,30}:index<5?SDL_FRect{150.0f+(index-3)*170,366,170,30}:SDL_FRect{150,404,340,30};}
 SDL_Texture* texture=nullptr;SDL_Texture* cursorTexture=nullptr;SDL_Renderer* renderer=nullptr;int previousFrame=-1,previousSelection=-1,previousCursor=-1;bool previousSmooth=false,previousWide=false,previousTen=false,previousFull=false,previousConfirm=false,previousController=false;
 static std::vector<uint8_t> read(const char* name,size_t count){std::ifstream file(std::string(SDL_GetBasePath())+"../assets/"+name,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});if(bytes.size()!=count)throw std::runtime_error(std::string("Invalid original pause/menu asset: ")+name);return bytes;}
 explicit GameplayPauseArt(SDL_Renderer* r):renderer(r){
  const auto metadata=read("newhead-glyphs.bin",2048);letters=read("newhead-pixels.idx",97604);palette=read("palette.rgb",768);background=read("base.idx",640*480);
  for(int i=0;i<256;i++){auto& glyph=glyphs[i];const auto* p=metadata.data()+i*8;glyph={int(p[0])|(int(p[1])<<8),int(p[2])|(int(p[3])<<8),le32(p+4)};if(glyph.width<1||glyph.width>64||glyph.height<1||glyph.height>64||glyph.offset+size_t(glyph.width)*glyph.height>letters.size())throw std::runtime_error("Invalid original pause font");}
  for(int i=0;i<10;i++){const auto name="widget_6_"+std::to_string(i)+".idx",cursor="cursor_"+std::to_string(i)+".idx";tanks[i]=read(name.c_str(),111*127);cursors[i]=read(cursor.c_str(),36*36);}
  cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,36,36);if(!cursorTexture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
  texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,640,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 }
 ~GameplayPauseArt(){SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);}
 GameplayPauseArt(const GameplayPauseArt&)=delete;GameplayPauseArt& operator=(const GameplayPauseArt&)=delete;
 uint32_t color(int index)const{return 0xff000000u|uint32_t(palette[index*3])<<16|uint32_t(palette[index*3+1])<<8|palette[index*3+2];}
 std::vector<uint32_t> compose(int frame,int selected,bool smooth,bool widescreen,bool ten=false,bool full=false,bool confirm=false,bool controller=false)const{
  std::vector<uint32_t> pixels(640*480,0);auto pixel=[&](int x,int y,uint32_t rgb){if(x>=0&&y>=0&&x<640&&y<480)pixels[y*640+x]=rgb;};
  auto rect=[&](int x,int y,int w,int h,uint32_t rgb){for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)pixel(xx,yy,rgb);};
  auto border=[&](int x,int y,int w,int h,uint32_t rgb){rect(x,y,w,1,rgb);rect(x,y+h-1,w,1,rgb);rect(x,y,1,h,rgb);rect(x+w-1,y,1,h,rgb);};
  auto text=[&](const std::string& label,int center,int top,double scale){int width=0;for(unsigned char c:label)width+=int(std::lround(glyphs[c].width*scale));int left=center-width/2;for(unsigned char c:label){const auto& glyph=glyphs[c];const int w=int(std::lround(glyph.width*scale)),h=int(std::lround(glyph.height*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int index=letters[glyph.offset+std::min(glyph.height-1,int(y/scale))*glyph.width+std::min(glyph.width-1,int(x/scale))];if(index)pixel(left+x,top+y,color(index));}left+=w;}};
  rect(82,28,488,434,0xe0000000);rect(76,22,488,434,0xff00446c);border(76,22,488,434,0xff00a4d4);border(79,25,482,428,0xff00243c);
  // Composite the original widget at its frontend position BEFORE scaling the
  // complete logo, keeping the red circular inset aligned with the wordmark.
  const double scale=.72;const int w=int(std::lround(624*scale)),h=int(std::lround(151*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int sx=8+std::min(623,int(x/scale)),sy=8+std::min(150,int(y/scale));const int capX=std::clamp(sx,52,588);const bool banner=(sx-capX)*(sx-capX)*43*43+(sy-83)*(sy-83)*44*44<=44*44*43*43;const bool circle=(sx-320)*(sx-320)+(sy-83)*(sy-83)<=76*76;if(!banner&&!circle)continue;int index=background[sy*640+sx];if(sx>=265&&sx<376&&sy>=16&&sy<143){const int tank=tanks[frame].at((sy-16)*111+sx-265);if(tank)index=tank;}pixel(320-w/2+x,34+y,color(index));}
  text("PAUSED",320,153,.70);rect(134,181,372,1,0xff007cac);
  if(confirm){text("ARE YOU SURE?",320,226,.95);text("RETURN TO MAIN MENU",320,282,.60);text(controller?"X / O":"Y / N",320,342,.95);text(controller?"O TO CANCEL":"ESC TO CANCEL",320,439,.45);return pixels;}
  const std::array<std::string,6> labels{{"RESUME","MAIN MENU","SMOOTH MOTION","16:9","16:10","BORDERLESS FULLSCREEN"}};for(int i=0;i<6;i++){const auto row=option(i);const int x=int(row.x),y=int(row.y),rw=int(row.w),rh=int(row.h);rect(x,y,rw,rh,i==selected?0xff005c8c:0xff001c30);border(x,y,rw,rh,i==selected?0xff30c8ec:0xff007cac);if(i==selected)rect(x+1,y+1,3,rh-2,0xffffb820);if(i<2)text(labels[i],320,y+12,.95);else{const int bx=x+14,by=y+6;rect(bx,by,18,18,0xff001020);border(bx,by,18,18,0xff30c8ec);if(i==2?smooth:i==3?widescreen&&!ten:i==4?widescreen&&ten:full){for(int k=0;k<5;k++)rect(bx+3+k,by+8+k,2,2,0xffffb820);for(int k=0;k<8;k++)rect(bx+7+k,by+12-k,2,2,0xffffb820);}text(labels[i],x+rw/2+17,y+4,.72);}}
  text("ESC / P TO RESUME",320,439,.45);return pixels;
 }
 void draw(int frame,int selected,bool smooth,bool widescreen,bool ten,bool full,bool confirm=false){
  if(frame!=previousFrame||selected!=previousSelection||smooth!=previousSmooth||widescreen!=previousWide||ten!=previousTen||full!=previousFull||confirm!=previousConfirm||tankticsControllerLastInput!=previousController){const auto pixels=compose(frame,selected,smooth,widescreen,ten,full,confirm,tankticsControllerLastInput);if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),640*4))throw std::runtime_error(SDL_GetError());previousFrame=frame;previousSelection=selected;previousSmooth=smooth;previousWide=widescreen;previousTen=ten;previousFull=full;previousConfirm=confirm;previousController=tankticsControllerLastInput;}
  const SDL_FRect target{float((W-640)/2),0,640,480};SDL_RenderTexture(renderer,texture,nullptr,&target);
  if(tankticsEnhancedGraphics&&tankticsPresentationArt)tankticsPresentationArt->pause(frame,selected,smooth,widescreen,ten,full,confirm,tankticsControllerLastInput,float((W-640)/2));
  // Frontend cursor is a ten-frame75ms animation; its zero index is transparent.
  SDL_HideCursor();const int cursorFrame=int(SDL_GetTicks()/75%10);if(cursorFrame!=previousCursor){std::array<uint32_t,36*36> pixels{};for(size_t i=0;i<pixels.size();i++)if(cursors[cursorFrame][i])pixels[i]=color(cursors[cursorFrame][i]);if(!SDL_UpdateTexture(cursorTexture,nullptr,pixels.data(),36*4))throw std::runtime_error(SDL_GetError());previousCursor=cursorFrame;}
  float wx=0,wy=0,x=0,y=0;SDL_GetMouseState(&wx,&wy);if(!tankticsControllerLastInput&&SDL_RenderCoordinatesFromWindow(renderer,wx,wy,&x,&y)&&x>=0&&y>=0&&x<W&&y<H){const SDL_FRect cursor{std::clamp(x,0.0f,float(W-36)),std::clamp(y,0.0f,float(H-36)),36,36};if(tankticsEnhancedGraphics&&tankticsPresentationArt)tankticsPresentationArt->cursor(cursorFrame,cursor);else SDL_RenderTexture(renderer,cursorTexture,nullptr,&cursor);}
 }
};
