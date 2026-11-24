#pragma once
#include "menu-button-art.h"
#include "menu-frame-mask.h"
#include "platform-mobile.h"
#include "mobile-menu-confirm.h"
// User-accepted default pause menu. Uses original frontend assets;
// its layout, silhouette mask and shadows are presentation modernizations.
struct GameplayPauseArt {
 static constexpr int modernTop=208,modernBottom=354,modernRowTop=214,modernBackTop=362;
 struct Glyph{int width=0,height=0;uint32_t offset=0;};
 std::vector<std::vector<uint8_t>> buttonFrames;
 std::filesystem::path assetRoot;std::vector<uint8_t> controlSlider,controlKnob;std::array<std::array<std::vector<uint8_t>,3>,2> controlArrows;std::array<Glyph,256> glyphs{};std::array<Glyph,257> guideGlyphs{};std::vector<uint8_t> guideLetters;std::vector<uint8_t> letters,palette,background;std::array<std::vector<uint8_t>,10> tanks,cursors;std::array<std::vector<uint32_t>,10> surroundArt;
 // One geometry definition for rendering and pointer admission, in the640px panel canvas.
 static int optionCount(int page){

#ifdef __ANDROID__
 if(page==0)return 4;
#endif
 return page==1?7:4;
}
 static bool checkbox(int index,int page){return page==1?index<6:page==2?index<3:false;}
 static SDL_FRect option(int index,int page=0,float scroll=0){
  if(page==1)return index<6?SDL_FRect{112,float(modernRowTop)+index*35-scroll,416,32}:SDL_FRect{130,float(modernBackTop),380,34};
  if(page==2)return index<2?SDL_FRect{112.0f+index*208,224,208,32}:index==2?SDL_FRect{112,280,416,32}:SDL_FRect{130,352,380,40};
  #ifdef __ANDROID__
  if(page==0)return index==0?SDL_FRect{130,198,380,48}:index==1?SDL_FRect{130,254,380,38}:index==2?SDL_FRect{130,300,380,38}:SDL_FRect{130,346,380,48};
#endif
  return index==0?SDL_FRect{130,198,380,48}:index==1?SDL_FRect{130,254,380,38}:index==2?SDL_FRect{130,300,380,38}:SDL_FRect{130,346,380,48};
 }

 SDL_Texture* texture=nullptr;SDL_Texture* cursorTexture=nullptr;SDL_Renderer* renderer=nullptr;int previousFrame=-1,previousSelection=-1,previousCursor=-1;int previousPage=-1;float previousScroll=-1;unsigned previousChoices=~0u;bool previousPressed=false,previousSmooth=false,previousWide=false,previousTen=false,previousFull=false,previousConfirm=false,previousController=false;
 std::vector<uint8_t> read(const char* name,size_t count)const{std::ifstream file(assetRoot/name,std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});if(bytes.size()!=count)throw std::runtime_error(std::string("Invalid original pause/menu asset: ")+name);return bytes;}
 static std::vector<uint32_t> cutout(const std::vector<uint8_t>& source,int width,int height,const std::vector<uint8_t>& palette){
  std::vector<uint8_t> outside(source.size(),0);std::vector<size_t> pending;auto admit=[&](size_t i){if(palette[source[i]*3]<=32&&palette[source[i]*3+1]<=32&&palette[source[i]*3+2]<=32&&!outside[i]){outside[i]=1;pending.push_back(i);}};for(int x=0;x<width;x++){admit(size_t(x));admit(size_t(height-1)*width+x);}for(int y=0;y<height;y++){admit(size_t(y)*width);admit(size_t(y)*width+width-1);}while(!pending.empty()){const size_t i=pending.back();pending.pop_back();const int x=int(i%width),y=int(i/width);if(x)admit(i-1);if(x+1<width)admit(i+1);if(y)admit(i-width);if(y+1<height)admit(i+width);}std::vector<uint32_t> pixels(source.size(),0);for(size_t i=0;i<source.size();i++)if(!outside[i]){const int c=source[i];pixels[i]=0xff000000u|uint32_t(palette[c*3])<<16|uint32_t(palette[c*3+1])<<8|palette[c*3+2];}return pixels;
 }
 explicit GameplayPauseArt(SDL_Renderer* r,std::filesystem::path assets=std::filesystem::path(SDL_GetBasePath())/"../assets"):assetRoot(std::move(assets)),renderer(r){
  const auto guideMetadata=read("credits-font-0-glyphs.bin",2056);guideLetters=read("credits-font-0-pixels.idx",45954);
  for(size_t c=0;c<guideGlyphs.size();++c){const auto* b=guideMetadata.data()+c*8;auto& g=guideGlyphs[c];g={int(b[0])|(int(b[1])<<8),int(b[2])|(int(b[3])<<8),uint32_t(b[4])|(uint32_t(b[5])<<8)|(uint32_t(b[6])<<16)|(uint32_t(b[7])<<24)};if(g.width<1||g.width>64||g.height<1||g.height>64||g.offset>guideLetters.size()||size_t(g.width)*g.height>guideLetters.size()-g.offset)throw std::runtime_error("Invalid original credits guide font");}
  const auto metadata=read("newhead-glyphs.bin",2048);letters=read("newhead-pixels.idx",97604);palette=read("palette.rgb",768);background=read("base.idx",640*480);controlSlider=read("sound-options/widget_104_0.idx",266*41);controlKnob=read("sound-options/widget_101_0.idx",58*41);const auto plain=controlKnob[20*58+10];for(int y=5;y<36;y++)for(int x=7;x<51;x++)if(std::pow((x-28.5)/22,2)+std::pow((y-20.)/15,2)<1)controlKnob[size_t(y)*58+x]=plain;
  for(int side=0;side<2;side++)for(int frame=0;frame<3;frame++){const auto name="sound-options/widget_"+std::to_string(side?102:103)+"_"+std::to_string(frame)+".idx";controlArrows[side][frame]=read(name.c_str(),34*34);}
  for(auto& arrows:controlArrows){const auto normal=arrows[0];for(auto& frame:arrows)MenuButtonArt::maskArrowCorners(frame,normal,34,34,palette);}
  for(int i=0;i<256;i++){auto& glyph=glyphs[i];const auto* p=metadata.data()+i*8;glyph={int(p[0])|(int(p[1])<<8),int(p[2])|(int(p[3])<<8),le32(p+4)};if(glyph.width<1||glyph.width>64||glyph.height<1||glyph.height>64||glyph.offset+size_t(glyph.width)*glyph.height>letters.size())throw std::runtime_error("Invalid original pause font");}
  for(int frame=0;frame<3;frame++){const auto name="screen-21/widget_302_"+std::to_string(frame)+".idx";buttonFrames.push_back(read(name.c_str(),40*40));}MenuButtonArt::normalizeX(buttonFrames,palette,background[200*640+40]);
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
   const auto frameCoverage=MenuFrameMask::coverage(background,palette);
   auto& pixels=surroundArt[size_t(frame)];pixels.assign(640*480,0);for(size_t i=0;i<pixels.size();i++)if(frameCoverage[i])pixels[i]=color(source[i]);

   // User-marked one-pixel cutout beneath the lower-left rail curve.
   pixels[435*640+10]=0;
  }
  cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,36,36);if(!cursorTexture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
  texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,640,480);if(!texture)throw std::runtime_error(SDL_GetError());SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 }
 ~GameplayPauseArt(){SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);}
 GameplayPauseArt(const GameplayPauseArt&)=delete;GameplayPauseArt& operator=(const GameplayPauseArt&)=delete;
 uint32_t color(int index)const{return 0xff000000u|uint32_t(palette[index*3])<<16|uint32_t(palette[index*3+1])<<8|palette[index*3+2];}

 bool previousMobileController=false;
 std::vector<uint32_t> compose(int frame,int selected,bool smooth,bool widescreen,bool ten=false,bool full=false,bool confirm=false,bool controller=false,int page=0,const ModernizationSettings* settings=nullptr,bool pressed=false,float scroll=0,int sensitivity=100,bool controlsOverlay=false)const{

  std::vector<uint32_t> pixels(640*480,0);int clipTop=0,clipBottom=480;auto pixel=[&](int x,int y,uint32_t rgb){if(x>=0&&y>=clipTop&&x<640&&y<clipBottom)pixels[size_t(y)*640+x]=rgb;};
  auto rect=[&](int x,int y,int w,int h,uint32_t rgb){for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)pixel(xx,yy,rgb);};
  auto border=[&](int x,int y,int w,int h,uint32_t rgb){rect(x,y,w,1,rgb);rect(x,y+h-1,w,1,rgb);rect(x,y,1,h,rgb);rect(x+w-1,y,1,h,rgb);};
  auto patch=[&](const std::vector<uint32_t>& source,int stride,int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh,bool flip=false){for(int y=0;y<dh;y++)for(int x=0;x<dw;x++){const int py=sy+(flip?sh-1-y*sh/dh:y*sh/dh);const auto c=source[size_t(py)*stride+sx+x*sw/dw];if(c>>24)pixel(dx+x,dy+y,c);}};
  // One uniformly scaled 4:3 canvas preserves every original edge join,
  // corner and footer proportion. Native-size control lettering is independent.
  if(!controlsOverlay)patch(surroundArt[size_t(frame)],640,0,0,640,480,32,24,576,432);
  auto text=[&](const std::string& label,int position,int top,bool centered=true,int maximumWidth=640,int maximumHeight=64,double preferredScale=1.0){
   int nativeWidth=0,nativeHeight=0;for(unsigned char c:label){nativeWidth+=glyphs[c].width;nativeHeight=std::max(nativeHeight,glyphs[c].height);}if(!nativeWidth||!nativeHeight)return;
   const double scale=std::min({preferredScale,double(maximumWidth)/nativeWidth,double(maximumHeight)/nativeHeight});int width=0;for(unsigned char c:label)width+=std::max(1,int(glyphs[c].width*scale));int left=centered?position-width/2:position;
   for(unsigned char c:label){const auto& g=glyphs[c];const int w=std::max(1,int(g.width*scale)),h=std::max(1,int(g.height*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int index=letters[g.offset+size_t(std::min(g.height-1,int(y/scale)))*g.width+std::min(g.width-1,int(x/scale))];if(index)pixel(left+x,top+y,color(index));}left+=w;}
  };
  const SDL_FRect footerLabel=controlsOverlay&&page==4?SDL_FRect{90,424,466,40}:SDL_FRect{32+90*.9f,24+424*.9f,466*.9f,40*.9f};int fontHeight=0;for(const auto& g:glyphs)fontHeight=std::max(fontHeight,g.height);const int footerCenter=int(std::lround(footerLabel.x+footerLabel.w/2)),footerTop=int(std::lround(footerLabel.y+(footerLabel.h-fontHeight)/2));
  ModernizationSettings choices;if(settings)choices=*settings;else choices.smoothMotion=smooth;
  const auto creditText=[&](const std::string& label,int position,int top,bool centered=true,int maximumWidth=640,int maximumHeight=64,double preferredScale=1.){
   int nativeWidth=0,nativeHeight=0;for(unsigned char c:label){nativeWidth+=guideGlyphs[c].width;nativeHeight=std::max(nativeHeight,guideGlyphs[c].height);}if(!nativeWidth||!nativeHeight)return;
   const double scale=std::min({preferredScale,double(maximumWidth)/nativeWidth,double(maximumHeight)/nativeHeight});int width=0;for(unsigned char c:label)width+=std::max(1,int(guideGlyphs[c].width*scale));int left=centered?position-width/2:position;
   for(unsigned char c:label){const auto& g=guideGlyphs[c];const int w=std::max(1,int(g.width*scale)),h=std::max(1,int(g.height*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const int index=guideLetters[g.offset+size_t(std::min(g.height-1,int(y/scale)))*g.width+std::min(g.width-1,int(x/scale))];if(index)pixel(left+x,top+y,color(index));}left+=w;}
  };
  const auto controlClose=[&](){const bool nativeFullHelp=controlsOverlay&&page==4;const int size=nativeFullHelp?40:36,left=nativeFullHelp?520:500,top=nativeFullHelp?205:208;for(int layer:{0,selected==2?(pressed?2:1):0}){const auto& close=buttonFrames[layer];for(int yy=0;yy<size;yy++)for(int xx=0;xx<size;xx++){const int c=close[size_t(yy*40/size)*40+xx*40/size];if(c)pixel(left+xx,top+yy,color(c));}}};
  if(page==4)text("GESTURES",320,168);else if(page!=5)text(page==3?"CONTROLS":page==1?"NEW STUFF":page==2?"DISPLAY":"PAUSED",320,168);
  if(page==5){std::vector<std::string> rows;std::string message,line;for(const char* paragraph:MobileWelcomePopup::paragraphs){if(!message.empty())message+=" ";message+=paragraph;}for(char& c:message)if(c>='a'&&c<='z')c-=32;const auto width=[&](const std::string& label){int n=0;for(unsigned char c:label)n+=guideGlyphs[c].width;return n;};for(size_t at=0;at<message.size();){const auto end=message.find(' ',at);const auto word=message.substr(at,end==std::string::npos?end:end-at);const auto next=line.empty()?word:line+" "+word;if(!line.empty()&&width(next)>464){rows.push_back(line);line=word;}else line=next;if(end==std::string::npos)break;at=end+1;}if(!line.empty())rows.push_back(line);const auto b=MobileWelcomePopup::button();const int textBottom=172+int(rows.size()-1)*20+18;if(textBottom>b.y-6)throw std::runtime_error("Welcome text overlaps Dismiss");if(std::abs((textBottom+402)/2-int(b.y+b.h/2))>1)throw std::runtime_error("Dismiss is not centered between text and ribbon");for(size_t i=0;i<rows.size();++i)creditText(rows[i],320,172+int(i)*20,true,464,18,1.);const auto image=MenuButtonArt::stretch(buttonFrames[selected==0?(pressed?2:1):0],int(b.w),int(b.h));for(int y=0;y<int(b.h);++y)for(int x=0;x<int(b.w);++x)if(image[size_t(y)*int(b.w)+x])pixel(int(b.x)+x,int(b.y)+y,color(image[size_t(y)*int(b.w)+x]));int height=0,nativeWidth=0;for(unsigned char c:std::string("DISMISS")){height=std::max(height,glyphs[c].height);nativeWidth+=glyphs[c].width;}const double scale=std::min({.8,160./nativeWidth,26./height});text("DISMISS",320+(pressed?1:0),int(b.y)+(int(b.h)-int(height*scale))/2+(pressed?1:0),true,160,26,.8);text("WELCOME",footerCenter,footerTop,true,400,26,.92);return pixels;}

  if(page==4){clipTop=MobileGestureGuide::top;clipBottom=MobileGestureGuide::bottom;for(size_t i=0;i<MobileGestureGuide::lines.size();++i){const int rowTop=MobileGestureGuide::top+int(i)*MobileGestureGuide::row-int(scroll);if(MobileGestureGuide::bullet(i))for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)if(dx*dx+dy*dy<=4)pixel(103+dx,rowTop+8+dy,0xffffb820);creditText(MobileGestureGuide::lines[i],112,rowTop,false,380,20,1.);}clipTop=0;clipBottom=480;const int span=MobileGestureGuide::bottom-MobileGestureGuide::top;const float extent=float(MobileGestureGuide::lines.size()*MobileGestureGuide::row);const int thumb=std::max(16,int(span*span/extent));const float maximum=std::max(1.f,extent-span);rect(544,MobileGestureGuide::top,2,span,0xff004669);rect(543,MobileGestureGuide::top+int((span-thumb)*std::clamp(scroll,0.f,maximum)/maximum),3,thumb,0xff00a4d4);controlClose();text("HELP",footerCenter,footerTop,true,400,26,.92);return pixels;}
  if(page==3){for(int side=0;side<2;side++){const int state=selected==3+side?(pressed?2:1):0;for(int layer:{0,state}){const auto& image=controlArrows[side][layer];for(int y=0;y<34;y++)for(int x=0;x<34;x++){const int c=image[size_t(y)*34+x];if(c)pixel((side?430:102)+x,341+y,color(c));}}}text("CRANE SENSITIVITY",320,304,true,380,24,.92);const std::string value=std::to_string(sensitivity)+"%";text(value,515,340,true,70,24,.8);for(int y=0;y<41;y++)for(int x=0;x<266;x++){const int index=controlSlider[size_t(y)*266+x];if(index)pixel(150+x,338+y,color(index));}const int knobX=136+int(std::lround((std::clamp(sensitivity,25,200)-25)*236./175));for(int y=0;y<41;y++)for(int x=0;x<58;x++)if(controlKnob[size_t(y)*58+x])pixel(knobX+x,338+y,color(controlKnob[size_t(y)*58+x]));{for(int b=0;b<2;b++){const int target=b?5:1,bx=b?345:140,y=222,w=b?140:195,h=56;const bool chosen=selected==target;const auto image=MenuButtonArt::stretch(buttonFrames[chosen?(pressed?2:1):0],w,h);for(int yy=0;yy<h;yy++)for(int x=0;x<w;x++)if(image[size_t(yy)*w+x])pixel(bx+x,y+yy,color(image[size_t(yy)*w+x]));const int offset=chosen&&pressed?1:0;if(b)text("HELP",bx+w/2+offset,y+16+offset,true,w-16,24,.92);else{text("BUTTON",bx+w/2+offset,y+5+offset,true,w-16,22,.92);text("LAYOUT",bx+w/2+offset,y+29+offset,true,w-16,22,.92);}}}controlClose();text(selected==0?"ADJUST CRANE SENSITIVITY":selected==1?"ARRANGE TOUCH BUTTONS":selected==5?"GESTURE QUICK REFERENCE":"CONTROLS",footerCenter,footerTop,true,400,26,.92);return pixels;}
  if(confirm){
#ifdef __ANDROID__
  text("LEAVE LEVEL",320,220);text("ARE YOU SURE?",320,280);
#else
  text("ARE YOU SURE?",320,220);text("RETURN TO MAIN MENU",320,280);
#endif
#ifdef __ANDROID__
  for(int i=0;i<2;i++){const int x=170+i*170,y=320,rw=130,rh=38;const auto art=MenuButtonArt::stretch(buttonFrames[i==selected?(pressed?2:1):0],rw,rh);for(int yy=0;yy<rh;yy++)for(int xx=0;xx<rw;xx++){const auto c=art[size_t(yy)*rw+xx];if(c)pixel(x+xx,y+yy,color(c));}text(i?"NO":"YES",x+rw/2,y+7,true,rw-12,26,.92);}text(controller?"X / O OR TAP":"BACK TO CANCEL",footerCenter,footerTop);
#else
 text(controller?"X / O":"Y / N",320,334);text(controller?"O TO CANCEL":"ESC TO CANCEL",footerCenter,footerTop);
#endif
 return pixels;}
  #ifdef __ANDROID__
  const std::array<std::string,4> rootLabels{{"RESUME","NEW STUFF","CONTROLS","MAIN MENU"}};
#else
  const std::array<std::string,4> rootLabels{{"RESUME","NEW STUFF","DISPLAY","MAIN MENU"}};

  #endif
  const std::array<std::string,7> modernLabels{
{"HOVERED PART HIGHLIGHT","SMOOTH MOTION","SKYBOXES","CAMERA ZOOM","TANKS PUSH PARTS","GROUP SELECTION","BACK"}};
  const std::array<std::string,4> displayLabels{{"16:9","16:10","BORDERLESS FULLSCREEN","BACK"}};
  const bool modernChecks[]={choices.highlight,choices.smoothMotion,choices.skyboxes,choices.zoom,choices.tankPartPushing,choices.groupSelection},displayChecks[]={widescreen&&!ten,widescreen&&ten,full};

  for(int i=0;i<optionCount(page);i++){clipTop=page==1&&checkbox(i,page)?modernTop:0;clipBottom=page==1&&checkbox(i,page)?modernBottom:480;const auto row=option(i,page,scroll);const std::string label=page==1?modernLabels[i]:page==2?displayLabels[i]:rootLabels[i];const int x=int(row.x),y=int(row.y),rw=int(row.w),rh=int(row.h);if(!checkbox(i,page)){const bool down=i==selected&&pressed;const auto image=MenuButtonArt::stretch(buttonFrames[i==selected?(down?2:1):0],rw,rh);for(int yy=0;yy<rh;yy++)for(int xx=0;xx<rw;xx++){const auto index=image[size_t(yy)*rw+xx];if(index)pixel(x+xx,y+yy,color(index));}const int offset=down?1:0;text(label,x+rw/2+offset,y+(rh-int(fontHeight*.92))/2+offset,true,rw-16,rh-8,.92);}else{const int bx=x+1,by=y+5;rect(bx+2,by+2,21,21,0xff001020);border(bx,by,21,21,i==selected?0xfffcfc00:0xff00a4d4);border(bx+1,by+1,19,19,i==selected?0xfffcfc00:0xff007cac);if(page==1?modernChecks[i]:page==2?displayChecks[i]:false){for(int k=0;k<5;k++)rect(bx+4+k,by+9+k,2,2,0xffffb820);for(int k=0;k<8;k++)rect(bx+8+k,by+13-k,2,2,0xffffb820);}text(label,x+32,y+2,false,rw-36,rh-4,.92);}}clipTop=0;clipBottom=480;if(page==1){constexpr int span=modernBottom-modernTop,maximum=6*35+3-span;const int thumb=span*span/(6*35+3),at=modernTop+int((span-thumb)*std::clamp(scroll,0.f,float(maximum))/maximum);rect(542,modernTop,2,span,0xff004669);rect(541,at,3,thumb,0xff00a4d4);}
  text(controller?"OPTIONS TO RESUME":"ESC / P TO RESUME",footerCenter,footerTop);return pixels;
 }

 // Main-menu Controls borrows the original frame at its native resolution;
 // only inset control content is transformed, matching the existing hit map.
 std::vector<uint32_t> controlsPixels(int frame,int selected,int sensitivity,bool pressed=false,bool fullSize=false,bool help=false,float helpOffset=0)const{
  auto pixels=compose(frame,selected,false,false,false,false,false,false,help?4:3,nullptr,pressed,helpOffset,sensitivity,fullSize);if(!fullSize)return pixels;auto result=surroundArt[size_t(frame)];if(help){for(size_t i=0;i<pixels.size();++i)if(pixels[i]>>24)result[i]=pixels[i];return result;}for(int y=0;y<480;y++)for(int x=0;x<640;x++){const auto c=pixels[size_t(24+y*432/480)*640+32+x*576/640];if(c>>24)result[size_t(y)*640+x]=c;}return result;
 }
 void drawControls(int frame,int selected,int sensitivity,bool pressed=false,bool fullSize=false,bool help=false,float helpOffset=0){previousPage=help?4:3;const auto pixels=controlsPixels(frame,selected,sensitivity,pressed,fullSize,help,helpOffset);if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),640*4))throw std::runtime_error(SDL_GetError());int width=640,height=480;SDL_RendererLogicalPresentation mode;SDL_GetRenderLogicalPresentation(renderer,&width,&height,&mode);if(width<=0)width=640;const SDL_FRect target{float((width-640)/2),0,640,480};SDL_RenderTexture(renderer,texture,nullptr,&target);}

 void draw(int frame,int selected,bool smooth,bool widescreen,bool ten,bool full,bool confirm=false,int page=0,const ModernizationSettings* settings=nullptr,bool pressed=false,float scroll=0){
  const unsigned choices=settings?settings->bits():0;
  if(scroll!=previousScroll||tankticsMobileControllerMode()!=previousMobileController||pressed!=previousPressed||page!=previousPage||choices!=previousChoices||frame!=previousFrame||selected!=previousSelection||smooth!=previousSmooth||widescreen!=previousWide||ten!=previousTen||full!=previousFull||confirm!=previousConfirm||tankticsControllerLastInput!=previousController){const auto pixels=compose(frame,selected,smooth,widescreen,ten,full,confirm,tankticsControllerLastInput,page,settings,pressed,scroll);
if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),640*4))throw std::runtime_error(SDL_GetError());previousScroll=scroll;previousPressed=pressed;previousPage=page;previousChoices=choices;previousFrame=frame;previousSelection=selected;previousSmooth=smooth;previousWide=widescreen;previousTen=ten;previousFull=full;previousConfirm=confirm;previousController=tankticsControllerLastInput;previousMobileController=tankticsMobileControllerMode();}
  const SDL_FRect target{float((W-640)/2),0,640,480};SDL_RenderTexture(renderer,texture,nullptr,&target);
  // Frontend cursor is a ten-frame75ms animation; its zero index is transparent.
  SDL_HideCursor();
#ifdef __ANDROID__
  if(tankticsMobileControllerMode()){
#endif
  const int cursorFrame=int(SDL_GetTicks()/75%10);if(cursorFrame!=previousCursor){std::array<uint32_t,36*36> pixels{};for(size_t i=0;i<pixels.size();i++)if(cursors[cursorFrame][i])pixels[i]=color(cursors[cursorFrame][i]);if(!SDL_UpdateTexture(cursorTexture,nullptr,pixels.data(),36*4))throw std::runtime_error(SDL_GetError());previousCursor=cursorFrame;}
  float wx=0,wy=0,x=0,y=0;SDL_GetMouseState(&wx,&wy);if(!tankticsControllerLastInput&&SDL_RenderCoordinatesFromWindow(renderer,wx,wy,&x,&y)&&x>=0&&y>=0&&x<W&&y<H){const SDL_FRect cursor{std::clamp(x,0.0f,float(W-36)),std::clamp(y,0.0f,float(H-36)),36,36};SDL_RenderTexture(renderer,cursorTexture,nullptr,&cursor);}
#ifdef __ANDROID__
  }
#endif
 }
};
