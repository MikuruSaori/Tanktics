#pragma once
// User-requested optional widescreen. World pixels keep their native aspect;
// 854x480 is the nearest even whole-pixel canvas to16:9 at the original height.
inline int W=640;
constexpr int H=480;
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
