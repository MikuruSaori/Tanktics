#pragma once
#include <SDL3/SDL.h>
#include <filesystem>
#include <fstream>
// Nonmodal confirmations keep SDL controller and touchscreen input available together.
struct MobileMenuConfirmation {
 int hover=-1,pressed=-1;bool drain=false;
 static SDL_FRect button(int i){return {float(170+i*170),285,130,42};}
 void motion(float x,float y){if(drain)return;hover=-1;for(int i=0;i<2;i++){const auto b=button(i);if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)hover=i;}}
 int input(bool down){if(drain){if(!down)drain=false;return -1;}if(down){pressed=hover;return -1;}const int start=pressed;pressed=-1;return start>=0&&hover==start?start:-1;}
 void reset(){drain=pressed>=0;pressed=hover=-1;}
};

// User-requested launch greeting; remember an explicit dismissal in private app data.
struct MobileWelcomePopup {
 inline static constexpr const char* paragraphs[]{"Thanks for trying my mobile version of the classic (can I call it that?) Tanktics!", "I started this pet project to help keep this wonderfully bizarre game from being lost to time.", "Whoever you are, I hope it brings back some fond memories. Now go pick up some parts."};
 static bool shouldShow(const std::filesystem::path& path){std::ifstream file(path);std::string line;return !std::getline(file,line)||line!="DISMISSED=1";}
 static bool rememberDismissal(const std::filesystem::path& path){std::ofstream file(path);if(!file)return false;file<<"DISMISSED=1\n";file.close();return bool(file);}
 bool hover=false,pressed=false,keyPressed=false,ready=false;
 static SDL_FRect button(){return {230,338,180,36};}
 void arm(bool held){if(!held)ready=true;}
 void cancel(){pressed=keyPressed=hover=false;}
 void motion(float x,float y){const auto b=button();hover=x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
 bool input(bool down){if(!ready)return false;if(down){pressed=hover;return false;}const bool dismiss=pressed&&hover;pressed=false;return dismiss;}
 bool key(bool down){if(!ready)return false;if(down){keyPressed=true;return false;}const bool dismiss=keyPressed;keyPressed=false;return dismiss;}
};
