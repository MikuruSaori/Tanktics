#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincodec.h>
#undef near
#undef far
#include <filesystem>
#include <algorithm>
#include <list>
#include <unordered_map>
#include <vector>
#include <stdexcept>
#include "presentation-state.h"
#include "generated-presentation.h"
struct PresentationArt {
 template<class T> struct Com{T* p=nullptr;~Com(){if(p)p->Release();}T** put(){return &p;}};
 SDL_Renderer* renderer;std::filesystem::path root;Com<IWICImagingFactory> factory;bool com=false;
 struct Entry{SDL_Texture* texture;std::list<std::string>::iterator age;};std::list<std::string> ages;std::unordered_map<std::string,Entry> textures;
 static void check(HRESULT h){if(FAILED(h))throw std::runtime_error("Cannot decode enhanced presentation artwork");}
 PresentationArt(SDL_Renderer* r,const std::filesystem::path& home):renderer(r),root(home/"presentation-assets"){
  const auto h=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(h!=RPC_E_CHANGED_MODE){check(h);com=true;}
  check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_IWICImagingFactory,reinterpret_cast<void**>(factory.put())));
 }
 void close(){for(auto& p:textures)SDL_DestroyTexture(p.second.texture);textures.clear();ages.clear();}
 ~PresentationArt(){close();if(factory.p){factory.p->Release();factory.p=nullptr;}if(com)CoUninitialize();}
 SDL_Texture* image(const std::string& name){auto it=textures.find(name);if(it!=textures.end()){ages.splice(ages.begin(),ages,it->second.age);return it->second.texture;}
  Com<IWICBitmapDecoder> decoder;Com<IWICBitmapFrameDecode> frame;Com<IWICFormatConverter> converter;
  check(factory.p->CreateDecoderFromFilename((root/name).wstring().c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,decoder.put()));check(decoder.p->GetFrame(0,frame.put()));check(factory.p->CreateFormatConverter(converter.put()));check(converter.p->Initialize(frame.p,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));UINT w=0,h=0;check(converter.p->GetSize(&w,&h));if(!w||!h||w>4096||h>4096)throw std::runtime_error("Invalid enhanced artwork dimensions");std::vector<unsigned char> pixels(size_t(w)*h*4);check(converter.p->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data()));auto* t=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,int(w),int(h));if(!t)throw std::runtime_error(SDL_GetError());if(!SDL_UpdateTexture(t,nullptr,pixels.data(),int(w*4))){SDL_DestroyTexture(t);throw std::runtime_error(SDL_GetError());}SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR);ages.push_front(name);textures.emplace(name,Entry{t,ages.begin()});while(textures.size()>48){auto last=ages.back();SDL_DestroyTexture(textures.at(last).texture);textures.erase(last);ages.pop_back();}return t;
 }
 void art(int id,float offset=0){if(id<0)return;const auto& a=tanktics_presentation_data::arts.at(size_t(id));SDL_FRect rect{a.x+offset,float(a.y),float(a.w),float(a.h)};SDL_RenderTexture(renderer,image(a.enhanced),nullptr,&rect);}
 void text(std::string_view value,float center,float y,int font=2,float factor=1){const auto& f=tanktics_presentation_data::fonts.at(size_t(font));auto* t=image(f.enhanced);float width=0;for(unsigned char c:value)width+=f.glyphs[c].w*factor;float x=center-width/2;for(unsigned char c:value){const auto g=f.glyphs[c];SDL_FRect from{float(g.x*4),float(g.y*4),float(g.w*4),float(g.h*4)},to{x,y,g.w*factor,g.h*factor};if(g.w&&g.h)SDL_RenderTexture(renderer,t,&from,&to);x+=g.w*factor;}}
 void cursor(int frame,const SDL_FRect& rect){SDL_RenderTexture(renderer,image(tanktics_presentation_data::cursors.at(size_t(frame))),nullptr,&rect);}
 template<class Menu> bool menu(const Menu& menu){
  const auto& screens=tanktics_presentation_data::screens;const auto screen=std::find_if(screens.begin(),screens.end(),[&](const auto& s){return s.id==menu.screen;});if(screen==screens.end())return false;art(screen->background);
  for(const auto& actual:menu.widgets){const auto widget=std::find_if(screen->widgets.begin(),screen->widgets.end(),[&](const auto& w){return w.id==actual.d.id;});if(widget==screen->widgets.end())continue;const int index=actual.d.type==16?menu.emblem:actual.frame;const auto frame=std::find_if(widget->frames.begin(),widget->frames.end(),[&](const auto& f){return f.index==index;});if(frame==widget->frames.end())continue;
   if(actual.d.type==4){SDL_FRect target{float(actual.d.x),float(actual.d.y),float(actual.d.w),float(actual.d.h)};SDL_RenderTexture(renderer,image(frame->movingEnhanced),nullptr,&target);}else{const bool hover=menu.hover>=0&&&actual==&menu.widgets[size_t(menu.hover)]&&menu.clickable(menu.hover)&&menu.hoverOverlay;art(hover&&frame->hover>=0?frame->hover:frame->plain);}
  }
  for(const auto& w:menu.widgets)if(w.d.id==332){SDL_Rect clip{w.d.x,w.d.y,w.d.w,w.d.h};SDL_SetRenderClipRect(renderer,&clip);text(menu.help,float(w.d.x+(w.d.w>>1)),float(w.d.y+(w.d.h>>1)-(menu.helpLineHeight>>1)));SDL_SetRenderClipRect(renderer,nullptr);}return true;
 }
 void pause(int frame,int selected,bool smooth,bool wide,bool ten,bool full,bool confirm,bool controller,float offset){
  using namespace tanktics_presentation_data;SDL_Rect old{};const bool clipped=SDL_RenderClipEnabled(renderer);SDL_GetRenderClipRect(renderer,&old);SDL_Rect clip{int(offset)+76,22,488,434};SDL_SetRenderClipRect(renderer,&clip);art(confirm?(controller?pauseControllerConfirm:pauseConfirm):pauseBackground,offset);art(pauseLogos[size_t(frame)],offset);if(!confirm){const std::array<bool,4> checked{{smooth,wide&&!ten,wide&&ten,full}};for(int i=0;i<6;i++){const int state=(selected==i?1:0)+(i>=2&&checked[size_t(i-2)]?2:0);art(pauseControls[size_t(i)].states[size_t(state)],offset);}}SDL_SetRenderClipRect(renderer,clipped?&old:nullptr);
 }
};
inline PresentationArt* tankticsPresentationArt=nullptr;
