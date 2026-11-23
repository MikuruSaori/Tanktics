#pragma once
#include <algorithm>
#include <cmath>

// Shared by the two New Stuff lists. Coordinates use each menu's logical canvas.
struct MenuListScroll {
 float top=0,bottom=0,step=1,offset=0,tail=0;
 bool captured=false,dragging=false;float downY=0,lastY=0;
 MenuListScroll(float first,float last,float row,float padding=0):top(first),bottom(last),step(row),tail(padding){}
 float maximum(int count)const{return std::max(0.f,count*step+tail-(bottom-top));}
 bool move(float delta,int count){if(!std::isfinite(delta))return false;const float before=offset;offset=std::clamp(offset+delta,0.f,maximum(count));return before!=offset;}
 void reveal(float rowTop,float rowHeight,int count){if(rowTop-offset<top)move(rowTop-offset-top,count);else if(rowTop+rowHeight-offset>bottom)move(rowTop+rowHeight-offset-bottom,count);}
 bool contains(float y)const{return y>=top&&y<bottom;}
 void begin(float y){if(!std::isfinite(y)){cancel();return;}captured=true;dragging=false;downY=lastY=y;}
 bool motion(float y,int count){if(!captured)return false;if(!std::isfinite(y)){cancel();return false;}if(!dragging&&std::abs(y-downY)>=5)dragging=true;if(dragging)move(lastY-y,count);lastY=y;return dragging;}
 bool finish(){const bool result=dragging;captured=dragging=false;return result;}
 void cancel(){captured=dragging=false;}
};
