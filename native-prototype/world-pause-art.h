#pragma once
#include "menu-button-art.h"
#include "mouse-sensitivity-art.h"
// User-accepted default pause menu. Uses original frontend assets;
// its layout, silhouette mask and shadows are presentation modernizations.
struct GameplayPauseArt {
 static constexpr int modernTop=190,modernBottom=354,modernRowTop=196,modernBackTop=362;
 struct Glyph{int width=0,height=0;uint32_t offset=0;};
 std::vector<std::vector<uint8_t>> buttonFrames;std::vector<uint8_t> controlsCloseHover;std::unique_ptr<MouseSensitivityArt> sensitivityArt;int previousSensitivity=-1;
 std::array<Glyph,256> glyphs{};std::vector<uint8_t> letters,palette,background;std::array<std::vector<uint8_t>,10> tanks,cursors;std::array<std::vector<uint32_t>,10> surroundArt;
 // One geometry definition for rendering and pointer admission, in the640px panel canvas.
 static int optionCount(int page){return page==1?10:page==3?3:page==0?5:6;}
 static bool checkbox(int index,int page){return page==1?index<9:page==2?index!=5:false;}
 static SDL_FRect option(int index,int page=0,float scroll=0){
  if(page==1)return index<9?SDL_FRect{112,float(modernRowTop)+index*35-scroll,416,32}:SDL_FRect{130,float(modernBackTop),380,34};
  if(page==2)return index<4?SDL_FRect{112.0f+(index%2)*208,208.f+(index/2)*40,208,32}:index==4?SDL_FRect{112,288,416,32}:SDL_FRect{130,340,380,40};
  if(page==3)return index<2?SDL_FRect{index?430.f:102.f,289,34,34}:SDL_FRect{520,204,40,40};
  return index==0?SDL_FRect{130,189,380,48}:index==1?SDL_FRect{130,245,380,38}:index==2?SDL_FRect{130,291,184,38}:index==4?SDL_FRect{326,291,184,38}:SDL_FRect{130,337,380,48};
 }

 SDL_Texture* texture=nullptr;SDL_Texture* cursorTexture=nullptr;SDL_Renderer* renderer=nullptr;int previousFrame=-1,previousSelection=-1,previousCursor=-1;int previousPage=-1,previousFormat=-1;float previousScroll=-1;unsigned previousChoices=~0u;bool previousPressed=false,previousSmooth=false,previousWide=false,previousFull=false,previousConfirm=false,previousController=false;
 static std::vector<uint8_t> read(const char* name,size_t count){std::ifstream file(std::string(SDL_GetBasePath())+"../assets/"+name,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});if(bytes.size()!=count)throw std::runtime_error(std::string("Invalid original pause/menu asset: ")+name);return bytes;}
 static std::vector<uint32_t> cutout(const std::vector<uint8_t>& source,int width,int height,const std::vector<uint8_t>& palette){
  std::vector<uint8_t> outside(source.size(),0);std::vector<size_t> pending;auto admit=[&](size_t i){if(palette[source[i]*3]<=32&&palette[source[i]*3+1]<=32&&palette[source[i]*3+2]<=32&&!outside[i]){outside[i]=1;pending.push_back(i);}};for(int x=0;x<width;x++){admit(size_t(x));admit(size_t(height-1)*width+x);}for(int y=0;y<height;y++){admit(size_t(y)*width);admit(size_t(y)*width+width-1);}while(!pending.empty()){const size_t i=pending.back();pending.pop_back();const int x=int(i%width),y=int(i/width);if(x)admit(i-1);if(x+1<width)admit(i+1);if(y)admit(i-width);if(y+1<height)admit(i+width);}std::vector<uint32_t> pixels(source.size(),0);for(size_t i=0;i<source.size();i++)if(!outside[i]){const int c=source[i];pixels[i]=0xff000000u|uint32_t(palette[c*3])<<16|uint32_t(palette[c*3+1])<<8|palette[c*3+2];}return pixels;
 }
 explicit GameplayPauseArt(SDL_Renderer* r):renderer(r){
  const auto metadata=read("newhead-glyphs.bin",2048);letters=read("newhead-pixels.idx",97604);palette=read("palette.rgb",768);background=read("base.idx",640*480);
  sensitivityArt=std::make_unique<MouseSensitivityArt>([](const char* file,size_t count){return read(file,count);},palette);
  for(int i=0;i<256;i++){auto& glyph=glyphs[i];const auto* p=metadata.data()+i*8;glyph={int(p[0])|(int(p[1])<<8),int(p[2])|(int(p[3])<<8),le32(p+4)};if(glyph.width<1||glyph.width>64||glyph.height<1||glyph.height>64||glyph.offset+size_t(glyph.width)*glyph.height>letters.size())throw std::runtime_error("Invalid original pause font");}
  for(int frame=0;frame<3;frame++){const auto name="screen-21/widget_302_"+std::to_string(frame)+".idx";buttonFrames.push_back(read(name.c_str(),40*40));}MenuButtonArt::normalizeX(buttonFrames,palette,background[200*640+40]);
  controlsCloseHover=buttonFrames[1];
  for(size_t i=0;i<controlsCloseHover.size();++i)if(!controlsCloseHover[i])controlsCloseHover[i]=buttonFrames[0][i];
  for(int i=0;i<10;i++){const auto name="widget_6_"+std::to_string(i)+".idx",cursor="cursor_"+std::to_string(i)+".idx";tanks[i]=read(name.c_str(),111*127);cursors[i]=read(cursor.c_str(),36*36);}
  // Use the complete original main-menu canvas, including its footer/help
  // background. Only the central content is cleared for pause controls.
  const auto helpBackground=read("widget_332_0.idx",466*40);const auto blue=background[200*640+40];
  for(int frame=0;frame<10;frame++){
   auto source=background;for(int y=160;y<418;y++)for(int x=36;x<609;x++)source[size_t(y)*640+x]=blue;
   for(int y=0;y<127;y++)for(int x=0;x<111;x++){const auto index=tanks[frame][size_t(y)*111+x];if(index||frame!=0)source[size_t(y+16)*640+x+265]=index;}
   const auto originalHeader=source;
   // Preserve the original banner silhouette and its two-pixel black shadow.
   // The source button placeholders begin below it and are cleared separately.
   std::array<int,640> bannerBottom{};bannerBottom.fill(-1);for(int x=36;x<609;x++)for(int y=40;y<160;y++){const int k=source[size_t(y)*640+x]*3;if(palette[k]>=16&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2)bannerBottom[x]=y;}
   for(int x=36;x<609;x++){const int bottom=bannerBottom[x],shadowBottom=(x>=240&&x<=400)?std::max(bottom,bannerBottom[640-x]):bottom;const int shadowEnd=((x>=48&&x<=250)||(x>=390&&x<=590))?125:shadowBottom+2;for(int y=120;y<160;y++)if(y>shadowEnd)source[size_t(y)*640+x]=blue;else if(y>bottom)source[size_t(y)*640+x]=0;}
   // Explicit pixel contours transcribed from the two missed red-circled edits.
   // These local corrections are independent of the already accepted middle run.
   constexpr std::array<int,17> leftCleanup{{122,123,123,123,123,123,124,124,124,124,124,124,124,124,124,124,124}};
   constexpr std::array<int,21> rightCleanup{{124,124,124,124,124,124,124,124,124,124,124,123,123,123,122,122,122,121,121,120,120}};
   auto cleanEdge=[&](int first,const auto& contour){for(size_t i=0;i<contour.size();i++){const int x=first+int(i);for(int y=120;y<=126;y++)if(y>bannerBottom[x])source[size_t(y)*640+x]=y<=contour[i]?0:blue;}};
   cleanEdge(40,leftCleanup);cleanEdge(584,rightCleanup);
   // Copy the actual original medallion contour and terminal dark pixels.
   // Row bounds exclude both neighboring button outlines in the source canvas.
   for(int y=126;y<160;y++)for(int x=253;x<386;x++)source[size_t(y)*640+x]=blue;
   for(int y=120;y<160;y++){int left=640,right=-1;for(int x=250;x<=390;x++){const int k=originalHeader[size_t(y)*640+x]*3;if(palette[k]>0&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2){left=std::min(left,x);right=std::max(right,x);}}if(right>=left){for(int x=std::max(253,left-1);x<=std::min(385,right+1);x++)source[size_t(y)*640+x]=originalHeader[size_t(y)*640+x];}else for(int x=300;x<=340;x++)if(originalHeader[size_t(y)*640+x]!=blue)source[size_t(y)*640+x]=originalHeader[size_t(y)*640+x];}
   // Retain the actual original rail shading and outer dark pixels, rather
   // than replacing them with a bright straight profile from a lower row.
   for(int y=40;y<418;y++)for(int x=609;x<=631;x++)source[size_t(y)*640+x]=background[size_t(y)*640+x];
   for(int y=0;y<40;y++)for(int x=0;x<466;x++)source[size_t(y+424)*640+x+90]=helpBackground[size_t(y)*466+x];
   // Explicit scanline silhouette follows the original colored outer contour.
   // Fill its interior regardless of pixel darkness; never flood through shadows.
   std::array<int,480> left,right,footerLeft,footerRight;left.fill(640);right.fill(-1);footerLeft.fill(640);footerRight.fill(-1);
   for(int y=0;y<480;y++)for(int x=0;x<640;x++){const int k=background[size_t(y)*640+x]*3;const int r=palette[k],g=palette[k+1],b=palette[k+2];if(std::max({r,g,b})>32){left[y]=std::min(left[y],x);right[y]=std::max(right[y],x);}if(y>=417&&r>32&&r>g*2&&r>b*2){footerLeft[y]=std::min(footerLeft[y],x);footerRight[y]=std::max(footerRight[y],x);}}
   for(int y=40;y<418;y++)right[y]=std::max(right[y],631);
   // Carry the same three dark edge pixels around the original lower-right
   // blue rail curve until it disappears behind the red footer label.
   for(int y=418;y<=448;y++){int railEdge=-1;for(int x=580;x<640;x++){const int k=background[size_t(y)*640+x]*3;if(palette[k+1]>palette[k]&&palette[k+2]>palette[k]&&std::max(palette[k+1],palette[k+2])>32)railEdge=x;}if(railEdge>=0)right[y]=std::max(right[y],std::min(639,railEdge+3));}
   auto& pixels=surroundArt[size_t(frame)];pixels.assign(640*480,0);for(int y=0;y<480;y++)for(int x=0;x<640;x++){const bool body=x>=left[y]&&x<=right[y];const bool footerShadow=y>=3&&x>=footerLeft[y-3]+2&&x<=footerRight[y-3]+2;if(body||footerShadow)pixels[size_t(y)*640+x]=color(source[size_t(y)*640+x]);}

   // User-marked one-pixel cutout beneath the lower-left rail curve.
   pixels[435*640+10]=0;
  }
  cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,36,36);if(!cursorTexture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
  texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,640,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 }
 ~GameplayPauseArt(){SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);}
 GameplayPauseArt(const GameplayPauseArt&)=delete;GameplayPauseArt& operator=(const GameplayPauseArt&)=delete;
 uint32_t color(int index)const{return 0xff000000u|uint32_t(palette[index*3])<<16|uint32_t(palette[index*3+1])<<8|palette[index*3+2];}
 std::vector<uint32_t> compose(int frame,int selected,bool smooth,bool widescreen,int format=0,bool full=false,bool confirm=false,bool controller=false,int page=0,const ModernizationSettings* settings=nullptr,bool pressed=false,float scroll=0)const{
  std::vector<uint32_t> pixels(640*480,0);int clipTop=0,clipBottom=480;auto pixel=[&](int x,int y,uint32_t rgb){if(x>=0&&y>=clipTop&&x<640&&y<clipBottom)pixels[size_t(y)*640+x]=rgb;};
  auto rect=[&](int x,int y,int w,int h,uint32_t rgb){for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)pixel(xx,yy,rgb);};
  auto border=[&](int x,int y,int w,int h,uint32_t rgb){rect(x,y,w,1,rgb);rect(x,y+h-1,w,1,rgb);rect(x,y,1,h,rgb);rect(x+w-1,y,1,h,rgb);};
  auto patch=[&](const std::vector<uint32_t>& source,int stride,int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh,bool flip=false){for(int y=0;y<dh;y++)for(int x=0;x<dw;x++){const int py=sy+(flip?sh-1-y*sh/dh:y*sh/dh);const auto c=source[size_t(py)*stride+sx+x*sw/dw];if(c>>24)pixel(dx+x,dy+y,c);}};
  // One uniformly scaled 4:3 canvas preserves every original edge join,
  // corner and footer proportion. Native-size control lettering is independent.
  patch(surroundArt[size_t(frame)],640,0,0,640,480,32,24,576,432);
  auto text=[&](const std::string& label,int position,int top,bool centered=true,int maximumWidth=640,int maximumHeight=64,double preferredScale=1.0){
   int nativeWidth=0,nativeHeight=0;for(unsigned char c:label){nativeWidth+=glyphs[c].width;nativeHeight=std::max(nativeHeight,glyphs[c].height);}if(!nativeWidth||!nativeHeight)return;
   const double scale=std::min({preferredScale,double(maximumWidth)/nativeWidth,double(maximumHeight)/nativeHeight});int width=0;for(unsigned char c:label)width+=std::max(1,int(glyphs[c].width*scale));int left=centered?position-width/2:position;
   for(unsigned char c:label){const auto& g=glyphs[c];const int w=std::max(1,int(g.width*scale)),h=std::max(1,int(g.height*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int index=letters[g.offset+size_t(std::min(g.height-1,int(y/scale)))*g.width+std::min(g.width-1,int(x/scale))];if(index)pixel(left+x,top+y,color(index));}left+=w;}
  };
  const SDL_FRect footerLabel{32+90*.9f,24+424*.9f,466*.9f,40*.9f};int fontHeight=0;for(const auto& g:glyphs)fontHeight=std::max(fontHeight,g.height);const int footerCenter=int(std::lround(footerLabel.x+footerLabel.w/2)),footerTop=int(std::lround(footerLabel.y+(footerLabel.h-fontHeight)/2));
  ModernizationSettings choices;if(settings)choices=*settings;else choices.smoothMotion=smooth;

  if(confirm){text("LEAVE LEVEL",320,220);text("ARE YOU SURE?",320,280);text(controller?"X / O":"Y / N",320,334);text(page==1?"NEW STUFF":page==2?"DISPLAY":"PAUSED",footerCenter,footerTop);return pixels;}
  if(page==3){const auto blit=[&](const auto& image,int left,int top,int width,int height){for(int yy=0;yy<height;yy++)for(int xx=0;xx<width;xx++)if(image[size_t(yy)*width+xx])pixel(left+xx,top+yy,color(image[size_t(yy)*width+xx]));};blit(sensitivityArt->track,MouseSensitivityArt::barX,MouseSensitivityArt::barY,266,41);blit(sensitivityArt->knob,MouseSensitivityArt::knobX(tankticsMouseSensitivityPercent),MouseSensitivityArt::barY,58,41);for(int side=0;side<2;side++)blit(sensitivityArt->arrows[side][selected==side?(pressed?2:1):0],side?430:102,289,34,34);
   const auto& close=selected==2?(pressed?buttonFrames[2]:controlsCloseHover):buttonFrames[0];
   const auto closeBox=option(2,page);
   blit(close,int(closeBox.x),int(closeBox.y),int(closeBox.w),int(closeBox.h));
   text("MOUSE SENSITIVITY",MouseSensitivityArt::center,MouseSensitivityArt::labelY,true,400,26,.92);text(std::to_string(tankticsMouseSensitivityPercent)+"%",MouseSensitivityArt::center,MouseSensitivityArt::valueY,true,100,24,.8);text("CONTROLS",footerCenter,footerTop);return pixels;}
  const std::array<std::string,5> rootLabels{{"RESUME","NEW STUFF","DISPLAY","MAIN MENU","CONTROLS"}};
  const std::array<std::string,10> modernLabels{{"HOVERED PART HIGHLIGHT","SMOOTH MOTION","SKYBOXES","CAMERA ZOOM","TANKS PUSH PARTS","GROUP SELECTION","SMART TANKS","LIVE MENU BACKDROP","THUNDERSTORMS","BACK"}};
  const std::array<std::string,6> displayLabels{{"16:9","16:10","4:3","21:9","BORDERLESS FULLSCREEN","BACK"}};
  const bool modernChecks[]={choices.highlight,choices.smoothMotion,choices.skyboxes,choices.zoom,choices.tankPartPushing,choices.groupSelection,choices.smartTanks,choices.menuBackdrop,choices.thunderstorms},displayChecks[]={widescreen&&format==0,widescreen&&format==1,!widescreen,widescreen&&format==2,full};

  for(int i=0;i<optionCount(page);i++){clipTop=page==1&&checkbox(i,page)?modernTop:0;clipBottom=page==1&&checkbox(i,page)?modernBottom:480;const auto row=option(i,page,scroll);const std::string label=page==1?modernLabels[i]:page==2?displayLabels[i]:rootLabels[i];const int x=int(row.x),y=int(row.y),rw=int(row.w),rh=int(row.h);if(!checkbox(i,page)){const bool down=i==selected&&pressed;const auto image=MenuButtonArt::stretch(buttonFrames[i==selected?(down?2:1):0],rw,rh);for(int yy=0;yy<rh;yy++)for(int xx=0;xx<rw;xx++){const auto index=image[size_t(yy)*rw+xx];if(index)pixel(x+xx,y+yy,color(index));}const int offset=down?1:0;text(label,x+rw/2+offset,y+(rh-int(fontHeight*.92))/2+offset,true,rw-16,rh-8,.92);}else{const int bx=x+1,by=y+5;rect(bx+2,by+2,21,21,0xff001020);border(bx,by,21,21,i==selected?0xfffcfc00:0xff00a4d4);border(bx+1,by+1,19,19,i==selected?0xfffcfc00:0xff007cac);if(page==1?modernChecks[i]:page==2?displayChecks[i]:false){for(int k=0;k<5;k++)rect(bx+4+k,by+9+k,2,2,0xffffb820);for(int k=0;k<8;k++)rect(bx+8+k,by+13-k,2,2,0xffffb820);}text(label,x+32,y+2,false,rw-36,rh-4,.92);}}clipTop=0;clipBottom=480;if(page==1){constexpr int span=modernBottom-modernTop,maximum=9*35+3-span;const int thumb=span*span/(9*35+3),at=modernTop+int((span-thumb)*std::clamp(scroll,0.f,float(maximum))/maximum);rect(542,modernTop,2,span,0xff004669);rect(541,at,3,thumb,0xff00a4d4);}
  text(page==1?"NEW STUFF":page==2?"DISPLAY":"PAUSED",footerCenter,footerTop);return pixels;
 }
 void draw(int frame,int selected,bool smooth,bool widescreen,int format,bool full,bool confirm=false,int page=0,const ModernizationSettings* settings=nullptr,bool pressed=false,float scroll=0){
  const unsigned choices=settings?settings->bits():0;
  if(tankticsMouseSensitivityPercent!=previousSensitivity||scroll!=previousScroll||pressed!=previousPressed||page!=previousPage||choices!=previousChoices||frame!=previousFrame||selected!=previousSelection||smooth!=previousSmooth||widescreen!=previousWide||format!=previousFormat||full!=previousFull||confirm!=previousConfirm||tankticsControllerLastInput!=previousController){const auto pixels=compose(frame,selected,smooth,widescreen,format,full,confirm,tankticsControllerLastInput,page,settings,pressed,scroll);if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),640*4))throw std::runtime_error(SDL_GetError());previousSensitivity=tankticsMouseSensitivityPercent;previousScroll=scroll;previousPressed=pressed;previousPage=page;previousChoices=choices;previousFrame=frame;previousSelection=selected;previousSmooth=smooth;previousWide=widescreen;previousFormat=format;previousFull=full;previousConfirm=confirm;previousController=tankticsControllerLastInput;}
  const SDL_FRect target{float((W-640)/2),0,640,480};SDL_RenderTexture(renderer,texture,nullptr,&target);
  // Frontend cursor is a format-frame75ms animation; its zero index is transparent.
  SDL_HideCursor();const int cursorFrame=int(SDL_GetTicks()/75%10);if(cursorFrame!=previousCursor){std::array<uint32_t,36*36> pixels{};for(size_t i=0;i<pixels.size();i++)if(cursors[cursorFrame][i])pixels[i]=color(cursors[cursorFrame][i]);if(!SDL_UpdateTexture(cursorTexture,nullptr,pixels.data(),36*4))throw std::runtime_error(SDL_GetError());previousCursor=cursorFrame;}
  float wx=0,wy=0,x=0,y=0;SDL_GetMouseState(&wx,&wy);if(!tankticsControllerLastInput&&SDL_RenderCoordinatesFromWindow(renderer,wx,wy,&x,&y)&&x>=0&&y>=0&&x<W&&y<H){const SDL_FRect cursor{std::clamp(x,0.0f,float(W-36)),std::clamp(y,0.0f,float(H-36)),36,36};SDL_RenderTexture(renderer,cursorTexture,nullptr,&cursor);}
 }
};
