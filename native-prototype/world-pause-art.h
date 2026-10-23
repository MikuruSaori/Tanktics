#pragma once
// Requested pause-menu presentation trial. Uses the original frontend assets;
// its layout and panel colors are a modernization, pending user acceptance.
struct GameplayPauseArt {
 struct Glyph{int width=0,height=0;uint32_t offset=0;};
 std::array<Glyph,256> glyphs{};std::vector<uint8_t> letters,palette;std::array<std::vector<uint8_t>,10> tanks,cursors;
 SDL_Texture* texture=nullptr;SDL_Texture* cursorTexture=nullptr;SDL_Renderer* renderer=nullptr;int previousFrame=-1,previousSelection=-1,previousCursor=-1;bool previousSmooth=false,previousWide=false;
 static std::vector<uint8_t> read(const char* name,size_t count){std::ifstream file(std::string(SDL_GetBasePath())+"../assets/"+name,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});if(bytes.size()!=count)throw std::runtime_error(std::string("Invalid original pause/menu asset: ")+name);return bytes;}
 explicit GameplayPauseArt(SDL_Renderer* r):renderer(r){
  const auto metadata=read("newhead-glyphs.bin",2048);letters=read("newhead-pixels.idx",97604);palette=read("palette.rgb",768);
  for(int i=0;i<256;i++){auto& glyph=glyphs[i];const auto* p=metadata.data()+i*8;glyph={int(p[0])|(int(p[1])<<8),int(p[2])|(int(p[3])<<8),le32(p+4)};if(glyph.width<1||glyph.width>64||glyph.height<1||glyph.height>64||glyph.offset+size_t(glyph.width)*glyph.height>letters.size())throw std::runtime_error("Invalid original pause font");}
  for(int i=0;i<10;i++){const auto name="widget_6_"+std::to_string(i)+".idx",cursor="cursor_"+std::to_string(i)+".idx";tanks[i]=read(name.c_str(),111*127);cursors[i]=read(cursor.c_str(),36*36);}
  cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,36,36);if(!cursorTexture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
  texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,640,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 }
 ~GameplayPauseArt(){SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);}
 GameplayPauseArt(const GameplayPauseArt&)=delete;GameplayPauseArt& operator=(const GameplayPauseArt&)=delete;
 uint32_t color(int index)const{return 0xff000000u|uint32_t(palette[index*3])<<16|uint32_t(palette[index*3+1])<<8|palette[index*3+2];}
 std::vector<uint32_t> compose(int frame,int selected,bool smooth,bool widescreen)const{
  std::vector<uint32_t> pixels(640*480,0);auto pixel=[&](int x,int y,uint32_t rgb){if(x>=0&&y>=0&&x<640&&y<480)pixels[y*640+x]=rgb;};
  auto rect=[&](int x,int y,int w,int h,uint32_t rgb){for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)pixel(xx,yy,rgb);};
  auto border=[&](int x,int y,int w,int h,uint32_t rgb){rect(x,y,w,1,rgb);rect(x,y+h-1,w,1,rgb);rect(x,y,1,h,rgb);rect(x+w-1,y,1,h,rgb);};
  auto text=[&](const std::string& label,int center,int top,double scale){int width=0;for(unsigned char c:label)width+=int(std::lround(glyphs[c].width*scale));int left=center-width/2;for(unsigned char c:label){const auto& glyph=glyphs[c];const int w=int(std::lround(glyph.width*scale)),h=int(std::lround(glyph.height*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int index=letters[glyph.offset+std::min(glyph.height-1,int(y/scale))*glyph.width+std::min(glyph.width-1,int(x/scale))];if(index)pixel(left+x,top+y,color(index));}left+=w;}};
  rect(130,28,388,434,0xe0000000);rect(124,22,388,434,0xff00446c);border(124,22,388,434,0xff00a4d4);border(127,25,382,428,0xff00243c);rect(128,26,380,3,0xffd41808);
  const double scale=.70;const int w=int(std::lround(111*scale)),h=int(std::lround(127*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int index=tanks[frame].at(int(y/scale)*111+int(x/scale));if(index)pixel(320-w/2+x,37+y,color(index));}
  text("PAUSED",320,130,.92);rect(162,175,316,1,0xff007cac);
  const std::array<std::string,4> labels{{"RESUME","MAIN MENU",smooth?"SMOOTH MOTION: ON":"SMOOTH MOTION: OFF",widescreen?"ASPECT RATIO: 16:9":"ASPECT RATIO: 4:3"}};for(int i=0;i<4;i++){const int y=186+i*51;rect(158,y,324,43,i==selected?0xff005c8c:0xff001c30);border(158,y,324,43,i==selected?0xff30c8ec:0xff007cac);if(i==selected)rect(159,y+1,3,41,0xffffb820);text(labels[i],320,y+12,i>=2?.58:.70);}
  rect(162,388,316,1,0xff007cac);text("ESC / P TO RESUME",320,410,.48);return pixels;
 }
 void draw(int frame,int selected,bool smooth,bool widescreen){
  if(frame!=previousFrame||selected!=previousSelection||smooth!=previousSmooth||widescreen!=previousWide){const auto pixels=compose(frame,selected,smooth,widescreen);if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),640*4))throw std::runtime_error(SDL_GetError());previousFrame=frame;previousSelection=selected;previousSmooth=smooth;previousWide=widescreen;}
  const SDL_FRect target{float((W-640)/2),0,640,480};SDL_RenderTexture(renderer,texture,nullptr,&target);
  // Frontend cursor is a ten-frame75ms animation; its zero index is transparent.
  SDL_HideCursor();const int cursorFrame=int(SDL_GetTicks()/75%10);if(cursorFrame!=previousCursor){std::array<uint32_t,36*36> pixels{};for(size_t i=0;i<pixels.size();i++)if(cursors[cursorFrame][i])pixels[i]=color(cursors[cursorFrame][i]);if(!SDL_UpdateTexture(cursorTexture,nullptr,pixels.data(),36*4))throw std::runtime_error(SDL_GetError());previousCursor=cursorFrame;}
  float wx=0,wy=0,x=0,y=0;SDL_GetMouseState(&wx,&wy);if(SDL_RenderCoordinatesFromWindow(renderer,wx,wy,&x,&y)&&x>=0&&y>=0&&x<W&&y<H){const SDL_FRect cursor{std::clamp(x,0.0f,float(W-36)),std::clamp(y,0.0f,float(H-36)),36,36};SDL_RenderTexture(renderer,cursorTexture,nullptr,&cursor);}
 }
};
