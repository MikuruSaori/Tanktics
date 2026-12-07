#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <vector>

// Shared indexed artwork for frontend and pause buttons. Only straight edge
// runs stretch; native corners, thickness and pressed shading stay unchanged.
namespace MenuButtonArt {
// Original volume-arrow silhouette; shared with mobile sensitivity arrows.
inline void maskArrowCorners(std::vector<unsigned char>& pixels,const std::vector<unsigned char>& normal,int width,int height,const std::vector<uint8_t>& palette){for(int y=0;y<height;y++){int first=width,last=-1;for(int x=0;x<width;x++){const int k=normal[size_t(y)*width+x]*3;if(palette[k]>16&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2){first=std::min(first,x);last=std::max(last,x);}}for(int x=0;x<width;x++){const int k=pixels[size_t(y)*width+x]*3;if(x<first-1||x>last+1||((x<first||x>last)&&palette[k+2]>palette[k]&&palette[k+1]>palette[k]+16))pixels[size_t(y)*width+x]=0;}}}

inline uint8_t nearest(const std::vector<uint8_t>& palette,int r,int g,int b){
 int best=0,error=std::numeric_limits<int>::max();
 for(int i=1;i<256;i++){const int dr=palette[i*3]-r,dg=palette[i*3+1]-g,db=palette[i*3+2]-b,e=dr*dr+dg*dg+db*db;if(e<error){error=e;best=i;}}
 return uint8_t(best);
}
// Intentional completion marker: keep native hover and pressed artwork.
inline void completedOutline(std::vector<std::vector<uint8_t>>& frames,const std::vector<uint8_t>& palette,uint8_t color=209){
 if(frames.size()<2||frames[0].size()!=frames[1].size()||palette.size()!=768)throw std::runtime_error("Invalid completion outline artwork");
 auto& normal=frames[0];const auto& hover=frames[1];
 for(size_t i=0;i<normal.size();i++){const int n=normal[i]*3,h=hover[i]*3;const int red=palette[n],green=palette[n+1],blue=palette[n+2];if(red>64&&red>green*2&&red>blue*2&&palette[h]>64&&palette[h+1]>64&&std::abs(int(palette[h])-int(palette[h+1]))<35)normal[i]=color; /* Original completed-lesson outline: index209 (96,212,0). */}
}
inline void toughCompletion(std::vector<std::vector<uint8_t>>& frames,const std::vector<uint8_t>& palette){
 if(frames.empty()||palette.size()!=768)throw std::runtime_error("Invalid Tough completion artwork");
 for(auto& pixel:frames[0]){const int i=pixel*3,r=palette[i],g=palette[i+1],b=palette[i+2];if(g>48&&g>r*3/2&&g>b*3/2)pixel=nearest(palette,std::min(255,g*255/212),std::min(255,g*144/212),0);}
}
inline void normalizeX(std::vector<std::vector<uint8_t>>& frames,const std::vector<uint8_t>& palette,uint8_t blue){
 constexpr int width=40,height=40;const auto normal=frames.at(0);
 const auto red=nearest(palette,255,0,0),yellow=nearest(palette,252,252,0),cyan=nearest(palette,0,164,212),black=nearest(palette,0,16,32);
 std::vector<uint8_t> shape(width*height);std::vector<int> distance(shape.size(),std::numeric_limits<int>::max()),pending;
 for(int y=0;y<height;y++){int first=width,last=-1;for(int x=0;x<width;x++){const int c=normal[y*width+x]*3;if(palette[c]>16&&palette[c]>palette[c+1]*2&&palette[c]>palette[c+2]*2){first=std::min(first,x);last=x;}}for(int x=first;x<=last;x++)shape[y*width+x]=1;}
 auto neighbors=[&](int i,const auto& visit){const int x=i%width,y=i/width;if(x)visit(i-1);if(x+1<width)visit(i+1);if(y)visit(i-width);if(y+1<height)visit(i+width);};
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){const int i=y*width+x;if(!shape[i])continue;bool edge=x==0||y==0||x==width-1||y==height-1;neighbors(i,[&](int n){edge|=!shape[n];});if(edge){distance[i]=1;pending.push_back(i);}}
 if(pending.empty())throw std::runtime_error("Missing menu X silhouette");
 for(size_t next=0;next<pending.size();next++){const int i=pending[next];neighbors(i,[&](int n){if(shape[n]&&distance[n]>distance[i]+1){distance[n]=distance[i]+1;pending.push_back(n);}});}
 for(int frame=0;frame<3;frame++){const auto source=frames.at(frame);auto& pixels=frames[frame];pixels.assign(shape.size(),0);for(size_t i=0;i<pixels.size();i++)if(shape[i])pixels[i]=distance[i]<=3?(frame==1?yellow:distance[i]<=2?red:frame==2?black:cyan):source[i];for(size_t i=0;i<pixels.size();i++)if(shape[i]&&distance[i]>3){const int c=source[i]*3;if(palette[c]>16&&palette[c]>palette[c+1]*2&&palette[c]>palette[c+2]*2)pixels[i]=blue;}}
}
inline std::vector<uint8_t> stretch(const std::vector<uint8_t>& art,int width,int height){
 if(art.size()!=1600||width<16||height<16)throw std::runtime_error("Invalid menu button surround");
 std::vector<uint8_t> pixels(size_t(width)*height,art[8*40+10]);
 auto patch=[&](int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh){for(int y=0;y<dh;y++)for(int x=0;x<dw;x++)pixels[size_t(dy+y)*width+dx+x]=art[size_t(sy+y*sh/dh)*40+sx+x*sw/dw];};
 constexpr int edge=8;
 patch(0,0,edge,edge,0,0,edge,edge);patch(20,0,1,edge,edge,0,width-2*edge,edge);patch(40-edge,0,edge,edge,width-edge,0,edge,edge);
 patch(0,20,edge,1,0,edge,edge,height-2*edge);patch(40-edge,20,edge,1,width-edge,edge,edge,height-2*edge);
 patch(0,40-edge,edge,edge,0,height-edge,edge,edge);patch(20,40-edge,1,edge,edge,height-edge,width-2*edge,edge);patch(40-edge,40-edge,edge,edge,width-edge,height-edge,edge,edge);
 return pixels;
}
}
