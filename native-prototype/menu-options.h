static constexpr int modernizationCount=9;
static bool modernizationRow(int id){return id>=710&&id<710+modernizationCount;}

// The mobile sensitivity artwork, at its original pixel dimensions.
int mouseSensitivity=150;
void setMouseSensitivity(int percent){mouseSensitivity=MouseSensitivityArt::normalize(percent);tankticsMouseSensitivityPercent=mouseSensitivity;if(screen==31)for(auto& w:widgets)if(w.d.id==800)w.d.x=MouseSensitivityArt::knobX(mouseSensitivity);controlsSettingsDirty=true;}
void mouseSensitivityPointer(){setMouseSensitivity(MouseSensitivityArt::fromPointer(mx));}
void addMouseSensitivityWidgets(){
 const MouseSensitivityArt art([&](const char* file,size_t count){return read(assetRoot/file,count);},palette);
 const auto add=[&](int id,int type,int x,int y,int width,int height,const auto& frames){Widget w;w.d={id,type,x,y,width,height,int(frames.size())};w.frames.assign(frames.begin(),frames.end());widgets.push_back(std::move(w));};
 add(803,7,MouseSensitivityArt::barX,MouseSensitivityArt::barY,266,41,std::array<std::vector<uint8_t>,2>{art.track,art.track});add(800,4,MouseSensitivityArt::knobX(mouseSensitivity),MouseSensitivityArt::barY,58,41,std::array<std::vector<uint8_t>,2>{art.knob,art.knob});add(801,0,102,289,34,34,art.arrows[0]);add(802,0,430,289,34,34,art.arrows[1]);
}
// Included inside Menu. User-approved Options/gallery presentation modernization.
std::function<void()> galleryLoadingFrame;
int requestedMovie=-1;
bool displaySettingsDirty=false,controlsSettingsDirty=false;
int optionMusicX=342,optionEffectsX=342;
static int optionSliderPointer(int x){return 186+int(std::lround((x-115)/.7));}
int optionSliderX(int id)const{return id==101?optionMusicX:optionEffectsX;}
void setOptionSliderX(int id,int x){(id==101?optionMusicX:optionEffectsX)=x;widget(id).d.x=115+int(std::lround((x-186)*.7));}
static int optionSliderY(int id){return id==101?186:228;}
std::array<std::vector<unsigned char>,7> galleryThumbs;
static constexpr std::array<int,7> galleryMovies{{7,6,1,2,3,4,8}};
static const char* movieLabel(int i){static const char* names[]={"Interplay","DMA Design","Introduction","Dragon","Helicopter","Saucer","Demo Outro"};return names[i];}
int optionWidth(std::string value)const{for(char& c:value)if(c>='a'&&c<='z')c=char(c-'a'+'A');return helpWidth(value);}
bool optionsScreen()const{return screen==11||(screen>=30&&screen<=33);}
void optionText(std::vector<unsigned char>& image,const std::string& input,int cx,int top,int maximum=540,int maximumHeight=30)const{
 std::string value=input;for(char& c:value)if(c>='a'&&c<='z')c=char(c-'a'+'A');
 const int width=helpWidth(value);if(!width)return;const double scale=std::min({1.0,double(maximum)/width,double(maximumHeight)/helpLineHeight});int left=cx-int(width*scale)/2;
 for(unsigned char c:value){const auto& g=helpGlyphs[c];const int w=std::max(1,int(g.width*scale)),h=std::max(1,int(g.height*scale));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const auto color=helpPixels[g.offset+size_t(std::min(g.height-1,int(y/scale)))*g.width+std::min(g.width-1,int(x/scale))];if(color&&left+x>=0&&left+x<640&&top+y>=0&&top+y<480)image[size_t(top+y)*640+left+x]=color;}left+=w;}
}
void optionCaption(std::vector<unsigned char>& image,const std::string& value,int cx,int top,int maximum)const{const auto label=creditText(value);int left=cx-creditWidth(label)/2;for(unsigned char c:value){const auto& g=creditGlyphs[0][c];for(int y=0;y<g.height;y++)for(int x=0;x<g.width;x++){const auto color=creditPixels[0][g.offset+size_t(y)*g.width+x];if(color&&left+x>=cx-maximum/2&&left+x<cx+maximum/2&&top+y>=0&&top+y<480)image[size_t(top+y)*640+left+x]=color;}left+=g.width;}}
unsigned char optionColor(int r,int g,int b)const{int best=0,error=INT_MAX;for(int i=1;i<256;i++){const int dr=palette[i*3]-r,dg=palette[i*3+1]-g,db=palette[i*3+2]-b,e=dr*dr+dg*dg+db*db;if(e<error){error=e;best=i;}}return static_cast<unsigned char>(best);}
std::array<std::vector<unsigned char>,3> optionButtonArt;
void loadOptionButtonArt(){
 if(!optionButtonArt[0].empty())return;
 for(int frame=0;frame<3;frame++){auto pixels=read(assetRoot/("widget_0_"+std::to_string(frame)+".idx"),206*93);
  if(frame!=1){std::vector<unsigned char> outside(pixels.size());std::vector<size_t> pending;auto admit=[&](size_t i){const int c=pixels[i]*3;if(!outside[i]&&palette[c]<=32&&palette[c+1]<=32&&palette[c+2]<=32){outside[i]=1;pending.push_back(i);}};for(int x=0;x<206;x++){admit(x);admit(92*206+x);}for(int y=0;y<93;y++){admit(y*206);admit(y*206+205);}while(!pending.empty()){const size_t i=pending.back();pending.pop_back();const int x=int(i%206),y=int(i/206);if(x)admit(i-1);if(x<205)admit(i+1);if(y)admit(i-206);if(y<92)admit(i+206);}for(size_t i=0;i<pixels.size();i++)if(outside[i])pixels[i]=0;}
  optionButtonArt[frame]=std::move(pixels);
 }
}
Widget makeOptionButton(int id,int x,int y,int width,int height,bool checkbox=false){
 Widget widget;widget.d={id,0,x,y,width,height,3};const auto blue=base[200*640+40],yellow=optionColor(252,252,0),cyan=optionColor(0,164,212),black=optionColor(0,16,32);if(!checkbox)loadOptionButtonArt();
 for(int frame=0;frame<3;frame++){std::vector<unsigned char> pixels(size_t(width)*height,blue);auto put=[&](int xx,int yy,unsigned char c){if(xx>=0&&xx<width&&yy>=0&&yy<height)pixels[size_t(yy)*width+xx]=c;};
  if(checkbox){const auto inner=frame==1?yellow:optionColor(0,124,172),outer=frame==1?yellow:cyan;for(int yy=7;yy<28;yy++)for(int xx=3;xx<24;xx++)put(xx,yy,black);for(int yy=5;yy<26;yy++)for(int xx=1;xx<22;xx++)if(xx==1||xx==21||yy==5||yy==25)put(xx,yy,outer);for(int yy=6;yy<25;yy++)for(int xx=2;xx<21;xx++)if(xx==2||xx==20||yy==6||yy==24)put(xx,yy,inner);}
  else{
   // Match GameplayPauseArt's native ten-pixel corner and edge slices.
   auto patch=[&](const std::vector<unsigned char>& art,int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh){for(int yy=0;yy<dh;yy++)for(int xx=0;xx<dw;xx++){const auto c=art[size_t(sy+yy*sh/dh)*206+sx+xx*sw/dw];if(c)put(dx+xx,dy+yy,c);}};
   auto border=[&](const std::vector<unsigned char>& art){patch(art,0,0,10,10,0,0,10,10);patch(art,20,0,12,10,10,0,width-20,10);patch(art,196,0,10,10,width-10,0,10,10);patch(art,0,12,10,8,0,10,10,height-20);patch(art,196,12,10,8,width-10,10,10,height-20);patch(art,0,83,10,10,0,height-10,10,10);patch(art,20,83,12,10,10,height-10,width-20,10);patch(art,196,83,10,10,width-10,height-10,10,10);};
   border(optionButtonArt[frame==2?2:0]);if(frame==1)border(optionButtonArt[1]);
  }
  widget.frames.push_back(std::move(pixels));
 }return widget;
}
void addOptionButton(int id,int x,int y,int width,int height,bool checkbox=false){
 widgets.push_back(makeOptionButton(id,x,y,width,height,checkbox));
}
void maskArrowCorners(std::vector<unsigned char>& pixels,const std::vector<unsigned char>& normal,int width,int height)const{for(int y=0;y<height;y++){int first=width,last=-1;for(int x=0;x<width;x++){const int k=normal[size_t(y)*width+x]*3;if(palette[k]>16&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2){first=std::min(first,x);last=std::max(last,x);}}for(int x=0;x<width;x++){const int k=pixels[size_t(y)*width+x]*3;if(x<first-1||x>last+1||((x<first||x>last)&&palette[k+2]>palette[k]&&palette[k+1]>palette[k]+16))pixels[size_t(y)*width+x]=0;}}}
bool optionButtonCutout(int id)const{return id==302||(screen==11&&(id==102||id==103||id==106||id==107||(id>=410&&id<=413)))||(screen==30&&id>=500&&id<507)||(screen==31&&(id==801||id==802));}
// Options and its four submenus share one rim, preserving original silhouettes.
void uniformOptionBorder(int id,bool){MenuButtonArt::normalizeX(widget(id).frames,palette,base[200*640+40]);}
// Stretch only the straight runs of the original X surround; corners and
// shading remain at their native thickness in every button state.
void useOptionXSurround(int id,bool keepIcon){
 auto& w=widget(id);const auto templateFrames=widget(302).frames;const auto original=w.frames;const int width=w.d.w,height=w.d.h;
 int iconLeft=width,iconTop=height,iconRight=-1,iconBottom=-1;
 auto gray=[&](unsigned char index){const int c=index*3,r=palette[c],g=palette[c+1],b=palette[c+2];return std::max({r,g,b})-std::min({r,g,b})<30&&r>=g-8&&r>=b-12;};
 if(keepIcon)for(int y=0;y<height;y++)for(int x=0;x<width;x++){const auto c=original[0][size_t(y)*width+x];if(gray(c)&&palette[c*3]>48){iconLeft=std::min(iconLeft,x);iconTop=std::min(iconTop,y);iconRight=std::max(iconRight,x);iconBottom=std::max(iconBottom,y);}}
 for(int frame=0;frame<3;frame++){
  auto& pixels=w.frames[frame];pixels=MenuButtonArt::stretch(templateFrames[frame],width,height);
  if(keepIcon)for(int y=std::max(0,iconTop-1);y<=std::min(height-1,iconBottom+1);y++)for(int x=std::max(0,iconLeft-1);x<=std::min(width-1,iconRight+1);x++){const size_t i=size_t(y)*width+x;const auto c=original[frame][i];if(gray(c))pixels[i]=c;}
 }
}
void loadGalleryThumbnails(){
 for(int i=0;i<7;i++){if(!galleryThumbs[i].empty())continue;const auto path=enhancedMoviePath(assetRoot.parent_path(),galleryMovies[i]);if(!fs::is_regular_file(path))continue;try{EnhancedMovie movie(path);for(int n=0;n<90&&movie.next();n++)if(movie.timestamp>=10000000)break;if(movie.pixels.empty())continue;auto& pixels=galleryThumbs[i];pixels.assign(128*44,base[200*640+40]);const double ratio=std::min(128.0/movie.width,44.0/movie.height);const int w=std::max(1,int(movie.width*ratio)),h=std::max(1,int(movie.height*ratio));for(int y=0;y<h;y++)for(int x=0;x<w;x++){const size_t source=(size_t(std::min(int(movie.height)-1,int(y/ratio)))*movie.width+std::min(int(movie.width)-1,int(x/ratio)))*4;pixels[size_t((44-h)/2+y)*128+(128-w)/2+x]=optionColor(movie.pixels[source+2],movie.pixels[source+1],movie.pixels[source]);}}catch(const std::exception&){galleryThumbs[i].clear();}}
}
std::vector<uint8_t> makeOptionsBackdrop(){
 auto base=read(assetRoot/"base.idx",640*480);const auto blue=base[200*640+40];const auto originalTank=read(assetRoot/"widget_6_0.idx",111*127);blit(base,originalTank,265,16,111,127,false);const auto originalHeader=base;for(int y=160;y<417;y++)for(int x=37;x<603;x++)base[size_t(y)*640+x]=blue;
 // Same accepted banner/shadow contours used by the pause artwork; clear only old button placeholders.
 std::array<int,640> bannerBottom{};bannerBottom.fill(-1);for(int x=36;x<609;x++)for(int y=40;y<160;y++){const int k=base[size_t(y)*640+x]*3;if(palette[k]>=16&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2)bannerBottom[x]=y;}
 for(int x=36;x<609;x++){const int bottom=bannerBottom[x],shadowBottom=(x>=240&&x<=400)?std::max(bottom,bannerBottom[640-x]):bottom;const int shadowEnd=((x>=48&&x<=250)||(x>=390&&x<=590))?125:shadowBottom+2;for(int y=120;y<160;y++)if(y>shadowEnd)base[size_t(y)*640+x]=blue;else if(y>bottom)base[size_t(y)*640+x]=0;}
 constexpr std::array<int,17> leftCleanup{{122,123,123,123,123,123,124,124,124,124,124,124,124,124,124,124,124}};constexpr std::array<int,21> rightCleanup{{124,124,124,124,124,124,124,124,124,124,124,123,123,123,122,122,122,121,121,120,120}};auto cleanEdge=[&](int first,const auto& contour){for(size_t i=0;i<contour.size();i++){const int x=first+int(i);for(int y=120;y<=126;y++)if(y>bannerBottom[x])base[size_t(y)*640+x]=y<=contour[i]?0:blue;}};cleanEdge(40,leftCleanup);cleanEdge(584,rightCleanup);
 for(int y=126;y<160;y++)for(int x=253;x<386;x++)base[size_t(y)*640+x]=blue;for(int y=120;y<160;y++){int left=640,right=-1;for(int x=250;x<=390;x++){const int k=originalHeader[size_t(y)*640+x]*3;if(palette[k]>0&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2){left=std::min(left,x);right=std::max(right,x);}}if(right>=left){for(int x=std::max(253,left-1);x<=std::min(385,right+1);x++)base[size_t(y)*640+x]=originalHeader[size_t(y)*640+x];}else for(int x=300;x<=340;x++)if(originalHeader[size_t(y)*640+x]!=blue)base[size_t(y)*640+x]=originalHeader[size_t(y)*640+x];}
 return base;
}
void loadOptionsScreen(int next){
 if(next==30&&galleryLoadingFrame)galleryLoadingFrame();
 requestedLevel=-1;cancelDrag();screen=next;base=makeOptionsBackdrop();widgets.clear();
 Widget emblemWidget;emblemWidget.d=defs[0];for(int i=0;i<10;i++)emblemWidget.frames.push_back(read(assetRoot/("widget_6_"+std::to_string(i)+".idx"),111*127));widgets.push_back(std::move(emblemWidget));
 if(screen==11){for(auto d:soundDefs){if(d.id==110||d.id==332||d.id==109)continue;const bool music=d.id>=101&&d.id<=104;const int oldWidth=d.w,oldHeight=d.h;d.x=115+int(std::lround((d.x-186)*.7));d.y=(music?186:228)+int(std::lround((d.y-(music?178:262))*.7));d.w=int(std::lround(d.w*.7));d.h=int(std::lround(d.h*.7));if(d.type==6)d.x+=5;if(d.type==5)d.x-=5;Widget w;w.d=d;for(int frame=0;frame<d.count;frame++){auto source=read(assetRoot/"sound-options"/("widget_"+std::to_string(d.id)+"_"+std::to_string(frame)+".idx"),size_t(oldWidth)*oldHeight);if(d.type==5||d.type==6){const auto normal=read(assetRoot/"sound-options"/("widget_"+std::to_string(d.id)+"_0.idx"),size_t(oldWidth)*oldHeight);maskArrowCorners(source,normal,oldWidth,oldHeight);}std::vector<unsigned char> scaled(size_t(d.w)*d.h);for(int y=0;y<d.h;y++)for(int x=0;x<d.w;x++)scaled[size_t(y)*d.w+x]=source[size_t(y*oldHeight/d.h)*oldWidth+x*oldWidth/d.w];w.frames.push_back(std::move(scaled));}widgets.push_back(std::move(w));}setOptionSliderX(101,186+int(208*musicVolume/100.0));setOptionSliderX(105,186+int(208*fxVolume/100.0));addOptionButton(412,80,276,230,52);addOptionButton(413,80,340,230,52);addOptionButton(410,330,276,230,52);addOptionButton(411,330,340,230,52);}
 else if(screen==30){for(int i=0;i<7;i++)addOptionButton(500+i,64+(i%3)*176,184+(i/3)*70,160,68);loadGalleryThumbnails();}
 else if(screen==32){if(screenChanged)optionsScroll.offset=0;optionsScroll.cancel();optionsDragItem=-1;for(int i=0;i<modernizationCount;i++)addOptionButton(710+i,80,212+i*39-int(std::lround(optionsScroll.offset)),416,34,true);}
 else if(screen==33){addOptionButton(402,112,224,208,34,true);addOptionButton(403,320,224,208,34,true);addOptionButton(405,112,264,208,34,true);addOptionButton(406,320,264,208,34,true);addOptionButton(404,112,312,416,34,true);}
 else if(screen==31){addMouseSensitivityWidgets();}
 // Keep the complete original label; the original Credits X owns navigation.
 Widget footer;footer.d={332,0,90,424,466,40,3};for(int i=0;i<3;i++)footer.frames.push_back(read(assetRoot/("widget_332_"+std::to_string(i)+".idx"),466*40));widgets.push_back(std::move(footer));
 const int backX=520,backY=(screen==11||screen==31||screen==32)?204:screen==30?355:373;
 Widget back;back.d={302,0,backX,backY,40,40,3};const auto normalBack=read(assetRoot/"screen-21/widget_302_0.idx",40*40);std::array<int,40> backLeft{},backRight{};for(int y=0;y<40;y++){backLeft[y]=40;backRight[y]=-1;for(int x=0;x<40;x++){const int k=normalBack[size_t(y)*40+x]*3;if(palette[k]>16&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2){backLeft[y]=std::min(backLeft[y],x);backRight[y]=std::max(backRight[y],x);}}}
 for(int frame=0;frame<3;frame++){auto pixels=read(assetRoot/"screen-21"/("widget_302_"+std::to_string(frame)+".idx"),40*40);for(int y=0;y<40;y++)for(int x=0;x<40;x++){const int k=pixels[size_t(y)*40+x]*3;const bool beyond=x<backLeft[y]-1||x>backRight[y]+1;const bool background=(x<backLeft[y]||x>backRight[y])&&palette[k+2]>palette[k]&&palette[k+1]>palette[k]+16;if(beyond||background)pixels[size_t(y)*40+x]=0;}back.frames.push_back(std::move(pixels));}widgets.push_back(std::move(back));
 uniformOptionBorder(302,true);
 if(screen==11){for(int id:{102,103,106,107})useOptionXSurround(id,true);for(int id:{410,411,412,413})useOptionXSurround(id,false);}
 if(screen==30)for(int id=500;id<507;id++)useOptionXSurround(id,false);
 hover=-1;left=false;hoverOverlay=true;emblem=0;help=optionHelp(332);notice.clear();if(screenChanged)screenChanged(screen);focusFirstControllerOption();
}
void drawOptionCheck(std::vector<unsigned char>& image,int id,const std::string& label,bool checked)const{
 const auto& d=const_cast<Menu*>(this)->widget(id).d;if(screen==32&&(d.y>=371||d.y+d.h<=207))return;const int available=d.w-32;
 optionText(image,label,d.x+30+int(optionWidth(label)*std::min(double(available)/optionWidth(label),24.0/helpLineHeight))/2,d.y+2,available,24);
 if(checked){const auto gold=optionColor(255,184,32);const auto put=[&](int x,int y){if(x>=0&&x<640&&y>=0&&y<480)image[size_t(y)*640+x]=gold;};for(int k=0;k<5;k++)for(int a=0;a<2;a++)put(d.x+5+k+a,d.y+14+k);for(int k=0;k<8;k++)for(int a=0;a<2;a++)put(d.x+9+k+a,d.y+18-k);}
}
void optionButtonText(std::vector<unsigned char>& image,int id,const std::string& label,int cx,int top,int maximum,int height)const{const int offset=const_cast<Menu*>(this)->widget(id).frame==2?1:0;optionText(image,label,cx+offset,top+offset,maximum,height);}
void optionButtonCaption(std::vector<unsigned char>& image,int id,const std::string& label,int cx,int top,int maximum)const{const int offset=const_cast<Menu*>(this)->widget(id).frame==2?1:0;optionCaption(image,label,cx+offset,top+offset,maximum);}
void drawOptions(std::vector<unsigned char>& image)const{
 // The bottom ribbon names this page; keep the content area free of duplicate headings.
 if(screen==11){for(int row=0;row<2;row++){const std::string label=row?"Effects":"Music";optionText(image,label,339+int(optionWidth(label)*std::min(160.0/optionWidth(label),26.0/helpLineHeight))/2,(row?228:186)+1,160,26);}optionButtonText(image,412,"New Stuff",195,290,210,24);optionButtonText(image,413,"Display",195,354,210,24);optionButtonText(image,410,"Animation",445,283,210,18);optionButtonText(image,410,"Gallery",445,303,210,18);optionButtonText(image,411,"Controls",445,355,210,24);}
 else if(screen==30){for(int i=0;i<7;i++){const auto& d=const_cast<Menu*>(this)->widget(500+i).d;const int offset=const_cast<Menu*>(this)->widget(500+i).frame==2?1:0;if(!galleryThumbs[i].empty())blit(image,galleryThumbs[i],d.x+16+offset,d.y+4+offset,128,44,true);optionButtonCaption(image,500+i,movieLabel(i),d.x+d.w/2,d.y+49,148);}}
 else if(screen==32){const char* labels[]={"Hovered Part Highlight","Smooth Motion","Skyboxes","Camera Zoom","Tanks push parts","Group Selection","Smart Tanks","Live Menu Backdrop","Thunderstorms"};const bool checks[]={highlight,smoothMotion,skyboxes,zoom,tankPartPushing,groupSelection,smartTanks,menuBackdrop,thunderstorms};auto layer=image;for(int i=0;i<modernizationCount;i++)drawOptionCheck(layer,710+i,labels[i],checks[i]);for(int y=207;y<371;y++)std::copy_n(layer.begin()+y*640+80,480,image.begin()+y*640+80);const float extent=164.f,content=modernizationCount*39.f;const int thumb=int(extent*extent/content),at=207+int((extent-thumb)*optionsScroll.offset/optionsScroll.maximum(modernizationCount));for(int y=207;y<371;y++)image[y*640+570]=optionColor(0,70,105);for(int y=at;y<at+thumb;y++)for(int x=569;x<572;x++)image[y*640+x]=optionColor(0,164,212);}
 else if(screen==33){drawOptionCheck(image,402,"16:9",widescreen&&wideFormat==0);drawOptionCheck(image,403,"16:10",widescreen&&wideFormat==1);drawOptionCheck(image,405,"4:3",!widescreen);drawOptionCheck(image,406,"21:9",widescreen&&wideFormat==2);drawOptionCheck(image,404,"Borderless Fullscreen",fullscreen);}
 else if(screen==31){optionText(image,"Mouse Sensitivity",283,248,400,26);optionText(image,std::to_string(mouseSensitivity)+"%",MouseSensitivityArt::center,MouseSensitivityArt::valueY,100,24);}

}
std::string optionHelp(int id)const{std::string text;if(id==332)text=screen==11?"Options":screen==30?"Animation Gallery":screen==31?"Controls":screen==32?"New Stuff":"Display";else if(id==302)text=screen==11?"Return to Main Menu":"Return to Options";else if(id==412)text="New Stuff";else if(id==413)text="Display";else if(id==710)text="Hovered Part Highlight";else if(id==711)text="Smooth Motion";else if(id==712)text="Skyboxes";else if(id==713)text="Camera Zoom";else if(id==714)text="Tanks Push Parts";else if(id==715)text="Group Selection";else if(id==716)text="Smart Tanks";else if(id==717)text="Live Menu Backdrop";else if(id==718)text="Thunderstorms";else if(id==402)text="16:9";else if(id==403)text="16:10";else if(id==404)text="Borderless Fullscreen";else if(id==405)text="4:3";else if(id==406)text="21:9";else if(id==410)text="Animation Gallery";else if(id==411)text="Controls";else if(id>=500&&id<507)text=std::string("Play ")+movieLabel(id-500);else if(id==801)text="Decrease Mouse Sensitivity";else if(id==802)text="Increase Mouse Sensitivity";else if(id==800||id==803)text="Mouse Sensitivity";else if(id>=101&&id<=108)text=soundText(id);else if(id==450)text="Music Volume";else if(id==451)text="Effects Volume";for(char& c:text)if(c>='a'&&c<='z')c=char(c-'a'+'A');return text;}
bool optionsAction(int id){
 if(!optionsScreen())return false;
 if(id==109||id==302){if(screen==11)displaySettingsDirty=true;loadScreen(screen==11?0:11);return true;}
 if(screen==11){if(id==412)loadScreen(32);if(id==413)loadScreen(33);if(id==410)loadScreen(30);if(id==411)loadScreen(31);return true;}
 if(screen==32&&id>=710&&id<=718){if(id==710)highlight=!highlight;if(id==711)smoothMotion=!smoothMotion;if(id==712)skyboxes=!skyboxes;if(id==713)zoom=!zoom;if(id==714)tankPartPushing=!tankPartPushing;if(id==715)groupSelection=!groupSelection;if(id==716)smartTanks=!smartTanks;if(id==717)menuBackdrop=!menuBackdrop;if(id==718)thunderstorms=!thunderstorms;displaySettingsDirty=true;return true;}
 if(screen==33){if(id==402){widescreen=true;wideFormat=0;}if(id==403){widescreen=true;wideFormat=1;}if(id==405){widescreen=false;wideFormat=0;}if(id==406){widescreen=true;wideFormat=2;}if(id==404)fullscreen=!fullscreen;displaySettingsDirty=true;return true;}
 if(screen==30&&id>=500&&id<507){requestedMovie=galleryMovies[id-500];return true;}
 if(screen==31&&(id==801||id==802))setMouseSensitivity(mouseSensitivity+(id==801?-5:5));return true;
}

void positionModernizations(){for(auto& w:widgets)if(w.d.id>=710&&w.d.id<=718)w.d.y=212+(w.d.id-710)*39-int(std::lround(optionsScroll.offset));}
void revealModernization(int id){if(screen!=32||id<710||id>718)return;optionsScroll.reveal(212+(id-710)*39,34,modernizationCount);positionModernizations();}
bool optionsScrollEvent(const SDL_Event& e){
 if(screen!=32){optionsScroll.cancel();optionsDragItem=-1;return false;}
 if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){optionsScroll.cancel();optionsDragItem=-1;return false;}
 if(e.type==SDL_EVENT_MOUSE_WHEEL){const float delta=e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?e.wheel.y:-e.wheel.y;optionsScroll.move(delta*39,modernizationCount);positionModernizations();hover=-1;left=false;return true;}
 if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&e.button.x>=80&&e.button.x<496&&optionsScroll.contains(e.button.y)){optionsScroll.begin(e.button.y);const int item=hit(e.button.x,e.button.y);optionsDragItem=item>=0&&widgets[item].d.id>=710&&widgets[item].d.id<=718?widgets[item].d.id:-1;motion(e.button.x,e.button.y);return true;}
 if(e.type==SDL_EVENT_MOUSE_MOTION&&optionsScroll.captured){mx=int(e.motion.x);my=int(e.motion.y);if(optionsScroll.motion(e.motion.y,modernizationCount)){positionModernizations();hover=-1;left=false;}return true;}
 if(e.type==SDL_EVENT_MOUSE_BUTTON_UP&&e.button.button==SDL_BUTTON_LEFT&&optionsScroll.captured){const bool dragged=optionsScroll.finish();const int pressed=optionsDragItem;optionsDragItem=-1;const int item=hit(e.button.x,e.button.y);if(!dragged&&item>=0&&widgets[item].d.id==pressed){motion(e.button.x,e.button.y);button(true);button(false);}return true;}return false;
}
