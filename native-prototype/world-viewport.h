#pragma once
// User-requested optional widescreen. World pixels keep their native aspect;
// 854x480 is the nearest even whole-pixel canvas to16:9 at the original height.
inline int W=640;
inline int H=480;
struct GameplayViewport {
 static int width(bool widescreen,bool ten=false){return widescreen?(ten?768:854):640;}
 static void recreate(SDL_Renderer* renderer,SDL_Texture*& texture,bool widescreen,bool ten=false){
  const int next=width(widescreen,ten);auto* replacement=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,next,H);
  if(!replacement)throw std::runtime_error(SDL_GetError());
  if(!SDL_SetTextureScaleMode(replacement,SDL_SCALEMODE_NEAREST)||!SDL_SetRenderLogicalPresentation(renderer,next,H,SDL_LOGICAL_PRESENTATION_LETTERBOX)){SDL_DestroyTexture(replacement);throw std::runtime_error(SDL_GetError());}
  SDL_DestroyTexture(texture);texture=replacement;W=next;
 }
};
struct GameplayViewportScope {
 int previous=W;
 explicit GameplayViewportScope(bool widescreen,bool ten=false){W=GameplayViewport::width(widescreen,ten);}
 ~GameplayViewportScope(){W=previous;}
};

// Optional world-only zoom. HUD/window dimensions stay640/768/854 x480.
struct GameplayWorldRasterScope {
 int width=W,height=H;
 GameplayWorldRasterScope(int w,int h){W=w;H=h;}
 ~GameplayWorldRasterScope(){W=width;H=height;}
};
struct GameplayZoom {
 int level=0;double wheelRemainder=0;
 struct Layout {int left,top,width,height,sourceWidth,sourceHeight;int rasterWidth()const{return left+sourceWidth+8;}int rasterHeight()const{return top+sourceHeight+8;}};
 double scale()const{constexpr double steps[]{1.0,.85,.75};return steps[std::clamp(level,0,2)];}
 Layout layout(int width,bool sidebar)const{const int left=sidebar?168:8,w=width-left-8;return {left,8,w,464,int(std::ceil(w/scale())),int(std::ceil(464/scale()))};}
 bool wheel(double y,bool flipped=false){if(!std::isfinite(y))return false;wheelRemainder=std::clamp(wheelRemainder+(flipped?-y:y),-4.0,4.0);int step=int(std::trunc(wheelRemainder));wheelRemainder-=step;const int next=std::clamp(level-step,0,2);if(next==level)return false;level=next;return true;}
 std::array<double,2> sourcePoint(double x,double y,int width,bool sidebar)const{const auto v=layout(width,sidebar);return {v.left+(x-v.left)*v.sourceWidth/v.width,v.top+(y-v.top)*v.sourceHeight/v.height};}
 std::array<double,2> displayPoint(double x,double y,int width,bool sidebar)const{const auto v=layout(width,sidebar);return {v.left+(x-v.left)*v.width/v.sourceWidth,v.top+(y-v.top)*v.height/v.sourceHeight};}
 void composite(const std::vector<uint32_t>& source,void* target,int pitch,int width,bool sidebar)const{const auto v=layout(width,sidebar);if(source.size()!=size_t(v.rasterWidth())*v.rasterHeight())throw std::runtime_error("Zoom world raster size mismatch");for(int y=0;y<v.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(v.top+y)*pitch);const int sy=v.top+y*v.sourceHeight/v.height;for(int x=0;x<v.width;x++)row[v.left+x]=source[size_t(sy)*v.rasterWidth()+v.left+x*v.sourceWidth/v.width];}}
};
