#pragma once
#include <SDL3/SDL.h>
// Nonmodal confirmations keep SDL controller and touchscreen input available together.
struct MobileMenuConfirmation {
 int hover=-1,pressed=-1;bool drain=false;
 static SDL_FRect button(int i){return {float(170+i*170),285,130,42};}
 void motion(float x,float y){if(drain)return;hover=-1;for(int i=0;i<2;i++){const auto b=button(i);if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)hover=i;}}
 int input(bool down){if(drain){if(!down)drain=false;return -1;}if(down){pressed=hover;return -1;}const int start=pressed;pressed=-1;return start>=0&&hover==start?start:-1;}
 void reset(){drain=pressed>=0;pressed=hover=-1;}
};
