#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>

// One PC Controls layout and the original mobile sensitivity artwork for both
// frontend and pause. The preference affects desktop relative mouse input only.
struct MouseSensitivityArt {
 static constexpr int barX=150,barY=286,barW=266,barH=41,center=283,labelY=248,valueY=340;
 std::vector<uint8_t> track,knob;
 std::array<std::array<std::vector<uint8_t>,3>,2> arrows;
 static int normalize(int value){return std::clamp(int(std::lround(value/5.0))*5,25,300);}
 static int knobX(int value){return 136+int(std::lround((std::clamp(value,25,300)-25)*236.0/275));}
 static int fromPointer(int x){return normalize(25+int(std::lround((std::clamp(x,165,401)-165)*275.0/236)));}
 template<class Read> MouseSensitivityArt(Read read,const std::vector<uint8_t>& palette){
  track=read("sound-options/widget_104_0.idx",266*41);knob=read("sound-options/widget_101_0.idx",58*41);
  const auto plain=knob[20*58+10];for(int y=0;y<41;y++){int left=58,right=-1;for(int x=0;x<58;x++)if(knob[size_t(y)*58+x]==plain){left=std::min(left,x);right=x;}for(int x=left;x<=right;x++)knob[size_t(y)*58+x]=plain;}
  for(int side=0;side<2;side++){const auto normal=read(side?"sound-options/widget_102_0.idx":"sound-options/widget_103_0.idx",34*34);for(int frame=0;frame<3;frame++){
   const std::string name="sound-options/widget_"+std::to_string(side?102:103)+"_"+std::to_string(frame)+".idx";auto& image=arrows[side][frame];image=read(name.c_str(),34*34);
   for(int y=0;y<34;y++){int first=34,last=-1;for(int x=0;x<34;x++){const int k=normal[size_t(y)*34+x]*3;if(palette[k]>16&&palette[k]>palette[k+1]*2&&palette[k]>palette[k+2]*2){first=std::min(first,x);last=x;}}for(int x=0;x<34;x++)if(x<first||x>last)image[size_t(y)*34+x]=0;}
  }
   // The source hover cel contains only the highlight pixels. Keep the cutout and the button beneath it.
   for(size_t pixel=0;pixel<arrows[side][1].size();++pixel)if(!arrows[side][1][pixel])arrows[side][1][pixel]=arrows[side][0][pixel];
  }
 }
};
