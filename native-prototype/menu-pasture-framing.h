#pragma once
// Shared with the native raster regression. Score the actual terrain+water,
// since the raw terrain alone does not represent the finished shoreline.
struct MenuPastureFraming {int x=0,y=0,grassSamples=0,waterSamples=0;};
inline MenuPastureFraming chooseMenuPastureFraming(const std::vector<uint32_t>& terrain,int worldWidth,int worldHeight,const std::vector<uint32_t>& palette,const std::vector<Water>& waters,int width){
 if(width<641||width>worldWidth||worldHeight<480||terrain.size()!=size_t(worldWidth)*worldHeight)throw std::runtime_error("Invalid native pasture framing bounds");
 auto composed=terrain;
 {struct Restore {int w=W,h=H;~Restore(){W=w;H=h;}} restore;W=worldWidth;H=worldHeight;for(const auto& water:waters)if(water.type==1)waterFrame(water,palette,0,0,0,composed.data(),worldWidth*4);}
 const int side=(width-640)/2;struct Candidate{MenuPastureFraming frame;int score;};std::vector<Candidate> candidates;
 for(int y=0;y+480<=worldHeight;y+=24)for(int x=0;x+width<=worldWidth;x+=24){int grass=0,water=0,total=0;bool black=false;
  for(int yy=6;yy<480&&!black;yy+=12)for(int xx=6;xx<width;xx+=12){if(xx>=side&&xx<width-side)continue;const size_t at=size_t(y+yy)*worldWidth+x+xx;const auto c=composed[at];if((c&0xffffffu)==0){black=true;break;}const int r=(c>>16)&255,g=(c>>8)&255,b=c&255;grass+=g>35&&g>r*1.15&&g>b*1.2;water+=c!=terrain[at];++total;}
  if(black||water<5||water>total*.4||grass<total*.45)continue;
  candidates.push_back({{x,y,grass,water},grass-std::abs(water-70)*4});
 }
 std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.score>b.score;});
 for(const auto& candidate:candidates){bool black=false;for(int y=0;y<480&&!black;y++)for(int x=0;x<width;x++){if(x>=side&&x<width-side)continue;if((composed[size_t(candidate.frame.y+y)*worldWidth+candidate.frame.x+x]&0xffffffu)==0){black=true;break;}}if(!black)return candidate.frame;}
 throw std::runtime_error("No fully covered native grass-and-pool frame fits menu");
}
