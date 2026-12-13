#pragma once
#include <array>
#include <cmath>
#include <cstdint>
// Presentation samples only: suppress the native-tick cadence in unevenly
// prepared60Hz frames. No simulation clock, input, camera owner or world state.
struct CameraPresentationCadence {
 struct Point {double x=0,y=0;};
 struct Sample {Point point;uint64_t at=0;};
 std::array<Sample,3> samples{};int count=0;bool armed=false,known=false;
 uint64_t frame=0;Point source{},display{};std::array<int,4> aperture{};
 void reset(){count=0;armed=known=false;}
 void shift(double x,double y){for(int i=0;i<count;i++){samples[i].point.x+=x;samples[i].point.y+=y;}source.x+=x;source.y+=y;display.x+=x;display.y+=y;}
 Point sample(Point point,uint64_t at,bool eligible,bool manual,const std::array<int,4>& bounds){
  if(!eligible||!std::isfinite(point.x)||!std::isfinite(point.y)){reset();return point;}
  if(known&&(bounds!=aperture||at<frame||at-frame>=49000000ull||std::abs(point.x-source.x)>256||std::abs(point.y-source.y)>256))reset();
  if(manual)armed=true;
  if(!armed)return point;
  if(known&&at==frame){if(point.x==source.x&&point.y==source.y)return display;reset();armed=manual;if(!armed)return point;}
  int kept=0;for(int i=0;i<count;i++)if(at>=samples[i].at&&at-samples[i].at<=98000000ull)samples[kept++]=samples[i];count=kept;
  if(count==3){samples[0]=samples[1];samples[1]=samples[2];count=2;}
  samples[count++]={point,at};Point result{};for(int i=0;i<count;i++){result.x+=samples[i].point.x;result.y+=samples[i].point.y;}result.x/=count;result.y/=count;
  frame=at;source=point;display=result;aperture=bounds;known=true;return result;
 }
};
