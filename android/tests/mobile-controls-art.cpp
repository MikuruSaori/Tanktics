#ifndef TANKTICS_MOBILE_INPUT_TEST
#define TANKTICS_MOBILE_INPUT_TEST
#endif
#include <SDL3/SDL.h>
#include <array>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <stdexcept>
#include <iostream>
#include <cstring>
#include "../../native-prototype/platform-mobile.h"
#include "../../native-prototype/modernization-settings.h"
inline bool tankticsControllerLastInput=false;
constexpr int W=1040,H=480;
uint32_t le32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
#include "../../native-prototype/world-pause-art.h"
int main(){try{if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());SDL_Window* window;SDL_Renderer* renderer;if(!SDL_CreateWindowAndRenderer("Controls artwork check",1040,480,SDL_WINDOW_HIDDEN,&window,&renderer))throw std::runtime_error(SDL_GetError());int checks=0;{GameplayPauseArt art(renderer,std::filesystem::path(SDL_GetBasePath())/"runtime-assets/runtime/native-prototype/assets");auto check=[&](bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);};const auto controls=art.compose(0,-1,false,false,false,false,false,false,3,nullptr,false,100);for(int percent:{25,100,200}){const auto pixels=art.compose(0,0,false,false,false,false,false,false,3,nullptr,false,percent);check(pixels.size()==640*480,"Native Controls canvas size");check(pixels[25*640+320]==controls[25*640+320]&&pixels[430*640+125]==controls[430*640+125],"Original logo surround and footer geometry retained");check(!(pixels[24*640+32]>>24),"Original outside corner stays transparent");}for(int selected:{1,2}){const auto hovered=art.compose(0,selected,false,false,false,false,false,false,3,nullptr,false,100),pressed=art.compose(0,selected,false,false,false,false,false,false,3,nullptr,true,100);check(hovered!=controls&&pressed!=hovered,"Controls uses actual hover and pressed button art");}SDL_SetRenderLogicalPresentation(renderer,1040,480,SDL_LOGICAL_PRESENTATION_LETTERBOX);auto* bg=SDL_LoadBMP((std::filesystem::path(SDL_GetBasePath())/"shared-ui-assets/controls-preview.bmp").string().c_str());check(bg!=nullptr,"Existing spawn background available");auto* texture=SDL_CreateTextureFromSurface(renderer,bg);SDL_DestroySurface(bg);SDL_RenderTexture(renderer,texture,nullptr,nullptr);art.draw(0,-1,false,false,false,false);art.drawControls(0,1,100,false);auto* image=SDL_RenderReadPixels(renderer,nullptr);check(image&&SDL_SaveBMP(image,(std::filesystem::path(SDL_GetBasePath())/"controls-framed-check.bmp").string().c_str()),"Actual Controls artwork rendered for review");art.draw(0,-1,false,false,false,false);auto* returned=SDL_RenderReadPixels(renderer,nullptr);check(returned&&image&&std::memcmp(image->pixels,returned->pixels,size_t(image->pitch)*image->h)!=0,"Returning to Pause replaces Controls texture even when root cache identity matches");SDL_DestroySurface(returned);SDL_DestroySurface(image);SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX);SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);art.drawControls(0,-1,100,false,true);SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);auto* full=SDL_RenderReadPixels(renderer,nullptr);check(full&&full->w==1040&&SDL_SaveBMP(full,(std::filesystem::path(SDL_GetBasePath())/"controls-full-menu-check.bmp").string().c_str()),"Full main-menu Controls canvas captures with black side margins");if(full){auto* rgb=SDL_ConvertSurface(full,SDL_PIXELFORMAT_RGBA32);const auto* data=static_cast<uint8_t*>(rgb->pixels);check(data[0]==0&&data[1]==0&&data[2]==0&&data[(479*rgb->pitch)+1039*4]==0,"Main Controls outside area remains black");SDL_DestroySurface(rgb);SDL_DestroySurface(full);}SDL_DestroyTexture(texture);}SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();std::cout<<checks<<" original Controls artwork checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
