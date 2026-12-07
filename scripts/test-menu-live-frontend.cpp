#define SDL_MAIN_HANDLED
#define main menuFrontendUnusedMain
#include "../native-prototype/main.cpp"
#undef main

int main(){try{
 require(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO),SDL_GetError());
 auto* window=SDL_CreateWindow("Tanktics menu regression",1040,480,SDL_WINDOW_HIDDEN);require(window,SDL_GetError());
 auto* renderer=SDL_CreateRenderer(window,"software");require(renderer,SDL_GetError());
 require(SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());
 const auto home=(fs::path(SDL_GetBasePath())/"..").lexically_normal();Menu menu(home/"assets");
 const auto mask=MenuFrameMask::coverage(Menu::read(home/"assets/base.idx",640*480),menu.palette,true);
 auto* texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,640,480);require(texture,SDL_GetError());SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);
 const auto readFull=[&](){SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);auto* capture=SDL_RenderReadPixels(renderer,nullptr);SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX);return capture;};
 int checks=0;
 for(int era=0;era<4;++era){
  MenuLevelBackdrop backdrop;backdrop.nextEra=era;backdrop.seed=0x76ed159u+era*389;
  SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);{const auto deadline=SDL_GetTicks()+20000;while(!backdrop.draw(renderer,0)&&SDL_GetTicks()<deadline&&!backdrop.unavailable)SDL_Delay(2);require(bool(backdrop.state),"Actual frontend bridge draws the requested era after nonblocking startup");}++checks;
  auto* before=readFull();require(before,SDL_GetError());
  menu.loadScreen(era%2?11:0);const auto indices=menu.compose();std::vector<uint8_t> rgba(indices.size()*4);
  for(size_t i=0;i<indices.size();++i){for(int c=0;c<3;++c)rgba[i*4+c]=menu.palette[indices[i]*3+c];rgba[i*4+3]=mask[i]?255:0;}
  require(SDL_UpdateTexture(texture,nullptr,rgba.data(),640*4)&&SDL_RenderTexture(renderer,texture,nullptr,nullptr),SDL_GetError());
  auto* after=readFull();require(after,SDL_GetError());require(before->w==1040&&after->w==1040,"Composite capture uses physical wide viewport");
  for(auto at:std::array<std::array<int,2>,4>{{{{20,200}},{{1020,200}},{{100,300}},{{940,300}}}}){Uint8 a,b,c,d,aa,bb,cc,dd;require(SDL_ReadSurfacePixel(before,at[0],at[1],&a,&b,&c,&d)&&SDL_ReadSurfacePixel(after,at[0],at[1],&aa,&bb,&cc,&dd)&&a==aa&&b==bb&&c==cc,"Foreground menu preserves actual campaign pixels in both margins");++checks;}
  require(SDL_SaveBMP(after,(home/"bin"/("sandbox-menu-composite-era"+std::to_string(era)+".bmp")).string().c_str()),SDL_GetError());++checks;
  SDL_DestroySurface(before);SDL_DestroySurface(after);backdrop.suspend();require(!backdrop.state,"Entering gameplay releases menu simulation/audio before next host");++checks;
 }

 {Menu fresh(home/"assets");require(fresh.zoom&&fresh.menuBackdrop,"Fresh copies enable Zoom and Live Menu Backdrop");++checks;fresh.loadScreen(32);fresh.focusMenuId(717);const auto row=fresh.widget(717).d;require(row.y>=207&&row.y+row.h<=371,"New backdrop checkbox scrolls fully inside New Stuff");++checks;require(fresh.optionsAction(717)&&!fresh.menuBackdrop,"Actual New Stuff action disables backdrop independently");++checks;const auto config=home/"bin/menu-backdrop-settings-test.ini";fresh.saveSettings(config);Menu loaded(home/"assets");loaded.loadSettings(config);require(!loaded.menuBackdrop&&loaded.zoom,"Saved backdrop choice persists without resetting zoom");++checks;ModernizationSettings legacy;require(legacy.readModernization("CAMERAZOOM=0")&&!legacy.zoom&&legacy.menuBackdrop,"Existing disabled zoom preference survives new defaults");++checks;
  SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);menu.loadScreen(0);const auto indexed=menu.compose();std::vector<uint8_t> rgba(indexed.size()*4);for(size_t i=0;i<indexed.size();i++){for(int c=0;c<3;c++)rgba[i*4+c]=menu.palette[indexed[i]*3+c];rgba[i*4+3]=mask[i]?255:0;}require(SDL_UpdateTexture(texture,nullptr,rgba.data(),640*4)&&SDL_RenderTexture(renderer,texture,nullptr,nullptr),"Static original-black fallback draws menu frame");auto* black=readFull();require(black,"Black fallback capture");for(int x:{20,1020}){Uint8 r,g,b,a;require(SDL_ReadSurfacePixel(black,x,200,&r,&g,&b,&a)&&!r&&!g&&!b,"Disabled backdrop leaves physical margins black");++checks;}SDL_DestroySurface(black);
  auto* cursor=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,36,36);require(cursor,"Actual cursor texture");SDL_SetTextureBlendMode(cursor,SDL_BLENDMODE_BLEND);std::vector<uint8_t> pixels(36*36*4);for(size_t i=0;i<1296;i++){auto v=menu.cursors[0][i];for(int c=0;c<3;c++)pixels[i*4+c]=menu.palette[v*3+c];pixels[i*4+3]=v?255:0;}require(SDL_UpdateTexture(cursor,nullptr,pixels.data(),36*4),"Actual indexed menu cursor uploaded");SDL_FRect bounds{};require(SDL_GetRenderLogicalPresentationRect(renderer,&bounds),"Menu presentation rectangle");for(int physicalX:{20,990}){renderMenuPointer(renderer,cursor,(physicalX-bounds.x)*640/bounds.w,(200-bounds.y)*480/bounds.h);auto* rendered=readFull();int visible=0;for(int y=200;y<236;y++)for(int x=physicalX;x<physicalX+36;x++){Uint8 r,g,b,a;require(SDL_ReadSurfacePixel(rendered,x,y,&r,&g,&b,&a),"Cursor margin pixel");visible+=r||g||b;}require(visible>0,"Original cursor stays visible in full physical backdrop margins");++checks;SDL_DestroySurface(rendered);}SDL_DestroyTexture(cursor);
 }
 SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();std::cout<<checks<<" actual frontend menu/backdrop/teardown checks passed\n";return 0;
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';SDL_Quit();return 1;}}
