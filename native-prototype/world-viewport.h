#pragma once
// User-requested optional widescreen. World pixels keep their native aspect;
// Native-height canvases:640x480(4:3),854x480(16:9),768x480(16:10),1120x480(21:9).
inline int W=640;
inline int H=480;
// Original distortion texels store signed byte offsets at736-byte pitch.
// Preserve the spatial offset in the already-approved variable world canvas.
struct NativeRasterDisplacement {
 static constexpr int sourcePitch=736;
 static std::array<int,2> decode(int16_t offset){const int rows=int(std::lround(double(offset)/sourcePitch));return {int(offset)-rows*sourcePitch,rows};}
 static int64_t atPitch(int16_t offset,int pitch){const auto point=decode(offset);return int64_t(point[1])*pitch+point[0];}
};
struct GameplayViewport {
 static int width(bool widescreen,int format=0){return widescreen?(format==2?1120:format==1?768:854):640;}
 static void recreate(SDL_Renderer* renderer,SDL_Texture*& texture,bool widescreen,int format=0){
  const int next=width(widescreen,format);auto* replacement=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,next,H);
  if(!replacement)throw std::runtime_error(SDL_GetError());
  if(!SDL_SetTextureScaleMode(replacement,SDL_SCALEMODE_NEAREST)||!SDL_SetRenderLogicalPresentation(renderer,next,H,SDL_LOGICAL_PRESENTATION_LETTERBOX)){SDL_DestroyTexture(replacement);throw std::runtime_error(SDL_GetError());}
  SDL_DestroyTexture(texture);texture=replacement;W=next;
 }
};
struct GameplayViewportScope {
 int previous=W;
 explicit GameplayViewportScope(bool widescreen,int format=0){W=GameplayViewport::width(widescreen,format);}
 ~GameplayViewportScope(){W=previous;}
};

#if defined(TANKTICS_COOP_LAN) && !defined(__ANDROID__)
struct SplitScreenLayout {
 static constexpr int sidebarWidth=168,trim=6;
 int leftWidth,rightWidth,leftSource,rightSource;
 explicit SplitScreenLayout(int width)
     :leftWidth((width-sidebarWidth)/2),rightWidth(width-sidebarWidth-leftWidth),
      leftSource((width+sidebarWidth-leftWidth)/2),rightSource((width+sidebarWidth-rightWidth)/2){}
 int rightView()const{return leftWidth+sidebarWidth;}
 // Match the exact source columns sampled by zoom compositing under each pane.
 std::array<int,2> worldInsets(int worldLeft,int displayWidth,int sourceWidth,bool second)const{
  const int first=second?rightSource:leftSource+trim;
  const int last=second?rightSource+rightWidth-trim-1:leftSource+leftWidth-1;
  return {(first-worldLeft)*sourceWidth/displayWidth,
          sourceWidth-1-(last-worldLeft)*sourceWidth/displayWidth};
 }
};
#endif

// Optional world-only zoom. HUD/window dimensions stay640/768/854/1120 x480.
struct GameplayWorldRasterScope {
 int width=W,height=H;
 GameplayWorldRasterScope(int w,int h){W=w;H=h;}
 ~GameplayWorldRasterScope(){W=width;H=height;}
};
struct GameplayZoom {
 double value=1,target=1;mutable std::vector<int> sourceColumns;mutable int mappedSourceWidth=0,mappedLeft=-1;
 struct Layout {int left,top,width,height,sourceWidth,sourceHeight;int rasterWidth()const{return left+sourceWidth+8;}int rasterHeight()const{return top+sourceHeight+8;}};
 double scale()const{return value;}
 // User-requested zoom/panning modernisation: linear interpolation through
 // the requested anchors, 100% -> 1x, 75% -> 1.5x, and 50% -> 2x.
 double movementScale()const{return std::clamp(3.0-2.0*value,1.0,2.0);}
 bool active()const{return value!=1;}
 bool advance(double dt){if(!std::isfinite(dt)||dt<=0||value==target)return false;value+=(target-value)*(1-std::exp(-14*std::min(dt,.1)));if(std::abs(target-value)<.0002)value=target;return true;}
 Layout layout(int width,bool sidebar)const{const int left=sidebar?168:8,w=width-left-8;return {left,8,w,464,int(std::ceil(w/scale())),int(std::ceil(464/scale()))};}
 bool wheel(double y,bool flipped=false){if(!std::isfinite(y))return false;const double next=std::clamp(target+std::clamp(flipped?-y:y,-5.0,5.0)*.1,.5,1.0);if(next==target)return false;target=next;return true;}
 std::array<double,2> sourcePoint(double x,double y,int width,bool sidebar)const{const auto v=layout(width,sidebar);return {v.left+(x-v.left)*v.sourceWidth/v.width,v.top+(y-v.top)*v.sourceHeight/v.height};}
 std::array<double,2> displayPoint(double x,double y,int width,bool sidebar)const{const auto v=layout(width,sidebar);return {v.left+(x-v.left)*v.width/v.sourceWidth,v.top+(y-v.top)*v.height/v.sourceHeight};}
 void composite(const std::vector<uint32_t>& source,void* target,int pitch,int width,bool sidebar)const{const auto v=layout(width,sidebar);if(source.size()!=size_t(v.rasterWidth())*v.rasterHeight())throw std::runtime_error("Zoom world raster size mismatch");if(sourceColumns.size()!=size_t(v.width)||mappedSourceWidth!=v.sourceWidth||mappedLeft!=v.left){sourceColumns.resize(v.width);for(int x=0;x<v.width;x++)sourceColumns[x]=v.left+x*v.sourceWidth/v.width;mappedSourceWidth=v.sourceWidth;mappedLeft=v.left;}for(int y=0;y<v.height;y++){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(v.top+y)*pitch);const int sy=v.top+y*v.sourceHeight/v.height;for(int x=0;x<v.width;x++)row[v.left+x]=source[size_t(sy)*v.rasterWidth()+sourceColumns[x]];}}
};
