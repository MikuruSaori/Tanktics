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
struct MissionHighlightTarget {SceneryInstance pose{};int centerX=0,width=0,height=0;};
inline void appendMissionArrow(std::vector<SceneryInstance>& instances,const MissionHighlightTarget& target,
                               int image,int cameraX,int cameraY){
 const auto& pose=target.pose;
 if(pose.x+target.width<=cameraX||pose.x>=cameraX+W||pose.y+target.height<=cameraY||pose.y>=cameraY+H)return;
 // Original screen bounds are clipped before the marker is appended.
 instances.push_back({target.centerX-16,std::max(pose.y,cameraY)-32,image});
}
struct MissionHighlights {
 Scenery artwork;bool enabled=false;std::vector<uint8_t> active;std::vector<uint32_t> revisions;std::vector<int> frames;
 std::function<bool(int)> requested;std::function<int(int)> sequence;std::function<uint32_t(int)> revision;
 //A bound native actor supplies its already-ticked image; this reader never advances it.
 std::function<bool(int,int&)> nativeFrame;
 MissionHighlights(Scenery source,size_t count):artwork(std::move(source)){if(count>1024)throw std::runtime_error("Invalid mission marker capacity");active.resize(count);revisions.resize(count);frames.resize(count);}
 void reset(){std::fill(active.begin(),active.end(),0);std::fill(revisions.begin(),revisions.end(),0);std::fill(frames.begin(),frames.end(),0);artwork.instances.clear();}
 void step(){
  if(!enabled){reset();return;}
  if(!requested||!sequence||!revision)throw std::runtime_error("Missing mission marker request adapter");
  for(size_t ref=0;ref<active.size();ref++){
   if(!requested(int(ref))){active[ref]=false;continue;}
   if(sequence(int(ref))!=7)throw std::runtime_error("Unsupported tutorial marker sequence");
   const auto current=revision(int(ref));int frame=-1;if(nativeFrame&&nativeFrame(int(ref),frame)){if(frame>=6)throw std::runtime_error("Invalid native tutorial image");frames[ref]=frame;active[ref]=frame>=0;revisions[ref]=current;continue;}frames[ref]=!active[ref]||revisions[ref]!=current?0:(frames[ref]+1)%6;
   active[ref]=true;revisions[ref]=current;
  }
 }
 void update(int cameraX,int cameraY,const std::function<bool(int,MissionHighlightTarget&)>& resolve){
  artwork.instances.clear();if(!enabled)return;
  for(size_t ref=0;ref<active.size();ref++){
   if(!active[ref]||!requested(int(ref)))continue;MissionHighlightTarget target;if(!resolve(int(ref),target))continue;
   if(target.width<=0||target.height<=0)throw std::runtime_error("Invalid mission marker target bounds");
   appendMissionArrow(artwork.instances,target,frames[ref],cameraX,cameraY);
  }
 }
};
struct TutorialHighlights : MissionHighlights {
 TrainingSession& training;Components& components;
 TutorialHighlights(TrainingSession& session,Scenery source):MissionHighlights(std::move(source),session.highlighted.size()),training(session),components(session.components){const auto* state=&session;requested=[state](int ref){return state->highlighted.at(ref);};sequence=[state](int ref){return state->highlightSequence.at(ref);};revision=[state](int ref){return state->highlightRevision.at(ref);};}
 void update(const Scenery& switches,int cameraX,int cameraY){MissionHighlights::update(cameraX,cameraY,[&](int ref,MissionHighlightTarget& target){
  if(ref<7){if(!components.pieces[ref].active)return false;target.pose=components.pose(ref);const auto& sprite=components.artwork.sprites.at(target.pose.sprite);target.width=sprite.width;target.height=sprite.height;target.centerX=components.focus(ref)[0];}
  else if(ref>=10){target.pose=switches.instances.at(ref-10);const auto& sprite=switches.sprites.at(target.pose.sprite);target.width=sprite.width;target.height=sprite.height;target.centerX=target.pose.x+target.width/2;}
  else return false; // Training1 never highlights gates or the tree camera.
  return true;
 });}
};
