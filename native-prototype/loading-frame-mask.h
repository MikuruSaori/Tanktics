#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace LoadingFrameMask {
// Original resource 35:2 has its own rounded rail and a lower cast shadow.
// Keep each complete interior span; interior darkness is never an alpha key.
inline std::vector<uint8_t> coverage(const std::vector<uint8_t>& panel,const std::vector<uint8_t>& palette){
 if(panel.size()!=640*480||palette.size()!=768)throw std::runtime_error("Invalid original loading frame mask inputs");
 const int outside=panel.front()*3;
 const auto exterior=[&](int x,int y){const int k=panel[size_t(y)*640+x]*3;return palette[k]==palette[outside]&&palette[k+1]==palette[outside+1]&&palette[k+2]==palette[outside+2];};
 std::vector<uint8_t> mask(640*480);int lowerRight=639;
 // The original top margin contains isolated dark export pixels above the rail.
 // Below the bright rail, rows467..476 are its continuous dark curved shadow.
 for(int y=5;y<=476;y++){
  int left=640,right=-1;
  for(int x=0;x<640;x++){const int k=panel[size_t(y)*640+x]*3;const int r=palette[k],g=palette[k+1],b=palette[k+2];if(g>r&&b>r&&std::max(g,b)>32){left=std::min(left,x);right=x;}}
  if(right<0&&y>=467&&!exterior(320,y))left=right=320;
  if(right<0)continue;
  while(left>0&&!exterior(left-1,y))--left;
  while(right<639&&!exterior(right+1,y))++right;
  // A dark export strip juts five pixels outward at row437. The rounded
  // lower corner can only turn inward from the straight right rail.
  if(y>=400){right=std::min(right,lowerRight);lowerRight=right;}
  std::fill(mask.begin()+size_t(y)*640+left,mask.begin()+size_t(y)*640+right+1,1);
 }
 return mask;
}
}
