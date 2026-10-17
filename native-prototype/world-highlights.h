#pragma once
// 440ce0/441200: Training sequence7 loops marker frames0..5, dwell1.
// 402000 appends the original zero-keyed arrow above the object's bounds
// into queue4. This viewer keeps markers separate from existing part picking;
// the original expanded screen rectangle's input effect remains untraced.
Scenery loadHighlights(const World& world){
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-highlights.bin",std::ios::binary);
 if(!f)throw std::runtime_error("Missing tutorial markers; run build-world.ps1");
 auto scene=decodeScenery(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world.w,world.h);
 if(scene.sprites.size()!=6||!scene.instances.empty())throw std::runtime_error("Invalid tutorial marker sequence");
 for(const auto& sprite:scene.sprites)if(sprite.width!=32||sprite.height!=32)throw std::runtime_error("Invalid tutorial marker size");
 return scene;
}
struct TutorialHighlights {
 TrainingSession& training;Components& components;Scenery artwork;bool enabled=false;
 std::array<bool,19> active{};std::array<uint32_t,19> revisions{};std::array<int,19> frames{};
 TutorialHighlights(TrainingSession& session,Scenery source):training(session),components(session.components),artwork(std::move(source)){}
 void reset(){active={};revisions={};frames={};artwork.instances.clear();}
 void step(){
  if(!enabled){reset();return;}
  for(int ref=0;ref<19;ref++){
   if(!training.highlighted[ref]){active[ref]=false;continue;}
   if(training.highlightSequence[ref]!=7)throw std::runtime_error("Unsupported tutorial marker sequence");
   frames[ref]=!active[ref]||revisions[ref]!=training.highlightRevision[ref]?0:(frames[ref]+1)%6;
   active[ref]=true;revisions[ref]=training.highlightRevision[ref];
  }
 }
 void update(const Scenery& switches,int cameraX,int cameraY){
  artwork.instances.clear();if(!enabled)return;
  for(int ref=0;ref<19;ref++){
   if(!active[ref]||!training.highlighted[ref])continue;
   SceneryInstance pose{};int centerX=0,width=0,height=0;
   if(ref<7){if(!components.pieces[ref].active)continue;pose=components.pose(ref);const auto& sprite=components.artwork.sprites.at(pose.sprite);width=sprite.width;height=sprite.height;centerX=components.focus(ref)[0];}
   else if(ref>=10){pose=switches.instances.at(ref-10);const auto& sprite=switches.sprites.at(pose.sprite);width=sprite.width;height=sprite.height;centerX=pose.x+width/2;}
   else continue; // Training never highlights gates or the tree camera.
   if(pose.x+width<=cameraX||pose.x>=cameraX+W||pose.y+height<=cameraY||pose.y>=cameraY+H)continue;
   // Original screen bounds are clipped before the marker is appended.
   artwork.instances.push_back({centerX-16,std::max(pose.y,cameraY)-32,frames[ref]});
  }
 }
};
