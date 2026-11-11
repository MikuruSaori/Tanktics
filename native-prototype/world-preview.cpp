#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>
#include <queue>
#include <unordered_map>
#include "world-audio.h"
#include "world-sound-events.h"
#include "training-scene.h"
#include "crash-report.h"

namespace {
#include "world-viewport.h"
struct World {int w=0,h=0,startX=0,startY=0;std::vector<uint32_t> rgb,palette;};
uint32_t le32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
World decode(const std::vector<uint8_t>& b){
 if(b.size()<784||std::memcmp(b.data(),"TNKW",4))throw std::runtime_error("Invalid terrain header");
 const uint32_t version=le32(b.data()+4);if(version!=1&&version!=2)throw std::runtime_error("Unsupported terrain version; rebuild world assets");
 const size_t paletteOffset=version==2?24:16,pixelOffset=paletteOffset+768;
 const uint32_t w=le32(b.data()+8),h=le32(b.data()+12);
 if(w<uint32_t(W)||h<H||w>8192||h>8192||b.size()!=pixelOffset+size_t(w)*h)throw std::runtime_error("Invalid terrain dimensions or length");
 World v;v.w=int(w);v.h=int(h);v.rgb.resize(size_t(w)*h);
 const uint32_t startX=version==2?le32(b.data()+16):(w-W)/2,startY=version==2?le32(b.data()+20):(h-H)/2;
 if(startX>w-W||startY>h-H)throw std::runtime_error("Invalid starting camera position");
 v.startX=int(startX);v.startY=int(startY);
 for(int i=0;i<256;i++){const size_t p=paletteOffset+size_t(i)*3;v.palette.push_back(0xff000000u|(uint32_t(b[p])<<16)|(uint32_t(b[p+1])<<8)|b[p+2]);}
 for(size_t i=0;i<v.rgb.size();i++){const size_t p=paletteOffset+size_t(b[pixelOffset+i])*3;v.rgb[i]=0xff000000u|(uint32_t(b[p])<<16)|(uint32_t(b[p+1])<<8)|b[p+2];}
 return v;
}
World load(const std::string& name="training1"){const char* base=SDL_GetBasePath();if(!base)throw std::runtime_error(SDL_GetError());std::ifstream f(std::string(base)+"world-assets/"+name+".bin",std::ios::binary);if(!f)throw std::runtime_error("Missing world terrain: "+name);return decode(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
#include "world-water.h"
#include "world-scenery.h"
#include "world-part-meshes.h"
#include "world-native-shading.h"
#include "world-effects.h"
#include "world-sprite-effects.h"
#include "world-model-animation.h"
#include "world-weapon20.h"
#include "world-camera-shake.h"
#include "world-health.h"
#include "world-tank-status.h"
#include "world-tank-motion.h"
#include "world-command-queue.h"
#include "world-projectiles.h"
#include "world-components.h"
#include "world-interactions.h"
#include "world-training.h"
#include "world-mission-data.h"
#include "world-contact.h"
#include "world-ground-effects.h"
#include "world-crane.h"
#include "world-ground-shadow.h"
#include "world-bird.h"
#include "world-bird-audio.h"
#include "world-forcefields.h"
#include "world-highlights.h"
#include "world-training-text.h"
#include "world-training-text-tests.h"
#include "world-gameplay-hud.h"
#include "world-outcomes.h"
#include "world-training-skip-tests.h"
#include "world-training-audio.h"
#include "world-training-audio-tests.h"
#include "world-command-markers.h"
#include "world-gameplay-sidebar.h"

#include "world-contact-tests.h"
#include "world-sound-tests.h"
#include "world-drive.h"
#include "world-activation.h"
#include "world-drive-tests.h"
#include "world-tree-combat.h"
#include "world-forcefields-tests.h"
#include "world-highlights-tests.h"
#include "world-tank-audio.h"
#include "world-tank-audio-tests.h"
#include "training-opening-tests.h"
Water loadWater(const World& world){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-water.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing water asset; run build-world.ps1");return decodeWater(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}),world.w,world.h);}
struct Camera {
 double x=0,y=0;int left=0,top=0,right=W,bottom=H;
 void reset(const World& w){x=w.startX-left;y=w.startY-top;}
 void move(const World& w,double dx,double dy){x=std::clamp(x+dx,-double(left),double(w.w-right));y=std::clamp(y+dy,-double(top),double(w.h-bottom));}
 // User-requested modernization. Arrow-only input retains its existing speed.
 void pan(const World& w,const bool* keys,SDL_Keymod modifiers,double dt,double speed,bool wasd=true){
  const int dx=int((wasd&&keys[SDL_SCANCODE_D])||keys[SDL_SCANCODE_RIGHT])-int((wasd&&keys[SDL_SCANCODE_A])||keys[SDL_SCANCODE_LEFT]);
  const int dy=int((wasd&&keys[SDL_SCANCODE_S])||keys[SDL_SCANCODE_DOWN])-int((wasd&&keys[SDL_SCANCODE_W])||keys[SDL_SCANCODE_UP]);
  const bool alt=wasd&&(modifiers&SDL_KMOD_ALT)!=0;
  move(w,dx*speed*dt*(alt&&(keys[SDL_SCANCODE_D]||keys[SDL_SCANCODE_A])?3:1),dy*speed*dt*(alt&&(keys[SDL_SCANCODE_W]||keys[SDL_SCANCODE_S])?3:1));
 }
};
#include "world-carrier-controls.h"
#include "world-pause.h"
void cameraPanTests(const World& world){
 int checks=0;auto check=[&](bool v,const char* why){if(!v)throw std::runtime_error(why);++checks;};
 for(const auto& bounds:std::vector<std::array<int,4>>{{0,0,W,H},{168,8,632,472}})for(double speed:{240.0,500.0}){
  Camera c;c.left=bounds[0];c.top=bounds[1];c.right=bounds[2];c.bottom=bounds[3];bool keys[SDL_SCANCODE_COUNT]{};
  c.x=c.y=500;keys[SDL_SCANCODE_D]=true;keys[SDL_SCANCODE_W]=true;c.pan(world,keys,SDL_KMOD_NONE,.1,speed);check(std::abs(c.x-500-speed*.1)<1e-8&&std::abs(c.y-500+speed*.1)<1e-8,"Normal simultaneous WASD retains speed");
  const double x=c.x,y=c.y;c.pan(world,keys,SDL_KMOD_LALT,.1,speed);check(std::abs(c.x-x-speed*.3)<1e-8&&std::abs(c.y-y+speed*.3)<1e-8,"Alt WASD is three times normal");
  const double release=c.x;c.pan(world,keys,SDL_KMOD_NONE,.1,speed);check(std::abs(c.x-release-speed*.1)<1e-8,"Alt release immediately restores speed");
  Camera single=c,split=c;single.pan(world,keys,SDL_KMOD_RALT,.1,speed);for(int i=0;i<10;i++)split.pan(world,keys,SDL_KMOD_RALT,.01,speed);check(std::abs(single.x-split.x)<1e-8&&std::abs(single.y-split.y)<1e-8,"Camera motion is frame-rate independent");
  keys[SDL_SCANCODE_A]=keys[SDL_SCANCODE_S]=true;const double cancelled=c.x;c.pan(world,keys,SDL_KMOD_LALT,.1,speed);check(c.x==cancelled,"Opposing directions cancel");
  std::fill(std::begin(keys),std::end(keys),false);keys[SDL_SCANCODE_RIGHT]=true;const double arrow=c.x;c.pan(world,keys,SDL_KMOD_LALT,.1,speed);check(std::abs(c.x-arrow-speed*.1)<1e-8,"Alt with arrows alone retains speed");
  keys[SDL_SCANCODE_D]=keys[SDL_SCANCODE_S]=true;c.pan(world,keys,SDL_KMOD_LALT,1e6,speed);check(c.x==world.w-c.right&&c.y==world.h-c.bottom,"Fast pan respects upper boundaries");
  std::fill(std::begin(keys),std::end(keys),false);keys[SDL_SCANCODE_A]=keys[SDL_SCANCODE_W]=true;c.pan(world,keys,SDL_KMOD_LALT,1e6,speed);check(c.x==-c.left&&c.y==-c.top,"Fast pan respects lower boundaries");
 }
 std::cout<<checks<<" shared camera pan checks passed\n";
}
void waterFocus(const World& world,const Water& water,Camera& camera,int region){camera.x=water.focus.at(region)[0]-W/2;camera.y=water.focus.at(region)[1]-H/2;camera.move(world,0,0);}
void sceneryFocus(const World& world,const Scenery& scene,Camera& camera,int type){
 for(const auto& o:scene.instances)if(o.sprite==type){const auto& s=scene.sprites[type];camera.x=o.x+s.width/2-W/2;camera.y=o.y+s.height/2-H/2;camera.move(world,0,0);return;}
 throw std::runtime_error("Scenery type has no instance");
}
void frame(const World& world,const Camera& camera,void* pixels,int pitch){
 const int x=int(camera.x),y=int(camera.y);
 for(int row=0;row<H;row++){auto* target=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(row)*pitch);std::fill(target,target+W,0xff000000u);const int sy=y+row,lo=std::max(0,-x),hi=std::min(W,world.w-x);if(sy>=0&&sy<world.h&&hi>lo)std::memcpy(target+lo,world.rgb.data()+size_t(sy)*world.w+x+lo,size_t(hi-lo)*4);}
}
void viewportTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};const int previous=W;World world;world.w=1000;world.h=H;world.rgb.resize(world.w*world.h);for(int y=0;y<H;y++)for(int x=0;x<world.w;x++)world.rgb[y*world.w+x]=0xff000000u|uint32_t(x);std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff123400u|uint32_t(i);for(int aspect:{0,1,2}){const bool wide=aspect!=0,ten=aspect==2;GameplayViewportScope scope(wide,ten);check(W==GameplayViewport::width(wide,ten),"Viewport setting chooses a native-pixel horizontal canvas");const int stride=W+4;const uint32_t sentinel=0xffaabbccu;std::vector<uint32_t> pixels(stride*H,sentinel);Camera camera;frame(world,camera,pixels.data(),stride*4);check(pixels[W-1]==world.rgb[W-1],"World drawing reaches the actual viewport right edge");bool padding=true;for(int y=0;y<H;y++)for(int x=W;x<stride;x++)padding&=pixels[y*stride+x]==sentinel;check(padding,"Viewport changes preserve render-pitch padding");Scenery scene;scene.sprites.push_back({2,1,{1,2},{1,1}});scene.instances={{700,20,0}};sceneryFrame(scene,palette,0,0,pixels.data(),stride*4);if(wide)check(pixels[20*stride+700]==palette[1]&&pixels[20*stride+701]==palette[2]&&pixels[20*stride+702]==world.rgb[702],"Widescreen reveals additional sprites at their unchanged two-pixel width");else check(pixels[20*stride+639]==world.rgb[639],"Classic viewport continues clipping scenery beyond its right edge");}check(W==previous,"Scene viewport scope restores the frontend canvas");std::cout<<checks<<" shared optional viewport clipping and native sprite-scale checks passed\n";}
#include "world-factory.h"
#include "world-powerups.h"
#include "world-scene-powerups.h"
#include "world-factory-sidebar.h"
#include "world-actor-ledger.h"
#include "world-source-combat.h"
#include "world-tank-targeting.h"
#include "world-scene-effects.h"
#include "world-effect-emission.h"
#include "world-factory-effects.h"
#include "world-component-effects.h"
#include "world-boulder-effects.h"
#include "world-minimap.h"
#include "world-receivers.h"
#include "world-transmitters.h"
#include "world-receiver-effects.h"
#include "world-switches.h"
#include "world-level.h"
#include "world-training-carrier.h"
void require(bool value,const char* text){if(!value)throw std::runtime_error(text);}
void tests(const World& world){
 int checks=0;auto check=[&](bool v,const char* msg){require(v,msg);checks++;};
 check(world.w==3120&&world.h==1794,"First Training map dimensions");
 Camera c;c.reset(world);c.move(world,-1e9,-1e9);check(c.x==0&&c.y==0,"Camera lower bounds");
 c.move(world,1e9,1e9);check(c.x==world.w-W&&c.y==world.h-H,"Camera upper bounds");
 const int pitch=W*4+32;std::vector<uint8_t> output(size_t(pitch)*H,0xa7);
 for(const auto& pos:std::vector<std::pair<int,int>>{{0,0},{world.w-W,world.h-H},{1240,657}}){
  c.x=pos.first;c.y=pos.second;frame(world,c,output.data(),pitch);
  bool exact=true,padding=true;for(int y=0;y<H;y++){exact&=std::memcmp(output.data()+size_t(y)*pitch,world.rgb.data()+size_t(y+pos.second)*world.w+pos.first,W*4)==0;for(int j=W*4;j<pitch;j++)padding&=output[size_t(y)*pitch+j]==0xa7;}
  check(exact,"Viewport source pixels");check(padding,"Streaming texture pitch padding");
 }
 c.x=500;c.y=500;c.move(world,1,2);check(c.x==501&&c.y==502,"Camera movement");
 c.reset(world);check(c.x==world.startX&&c.y==world.startY,"Camera reset to original setup framing");
 check(world.startX==1308&&world.startY==657,"Recovered high-resolution Training setup");
 // Validate new camera metadata and legacy-cache decoding independently of game art.
 std::vector<uint8_t> fixture(24+768+size_t(W)*H,0);std::memcpy(fixture.data(),"TNKW",4);
 auto set32=[&](size_t p,uint32_t v){for(int i=0;i<4;i++)fixture[p+i]=uint8_t(v>>(8*i));};
 set32(4,2);set32(8,W);set32(12,H);fixture[24]=0x12;fixture[25]=0x34;fixture[26]=0x56;
 auto sample=decode(fixture);check(sample.startX==0&&sample.startY==0&&sample.rgb.front()==0xff123456&&sample.rgb.back()==0xff123456,"Version 2 metadata and palette offsets");
 const auto version2=fixture;fixture.erase(fixture.begin()+16,fixture.begin()+24);set32(4,1);sample=decode(fixture);check(sample.startX==0&&sample.startY==0&&sample.rgb.front()==0xff123456,"Legacy version 1 cache");
 for(int mode=0;mode<3;mode++){fixture=version2;if(mode==0)set32(4,3);if(mode==1)set32(16,1);if(mode==2)fixture.pop_back();bool rejected=false;try{decode(fixture);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject invalid camera/cache metadata");}
 for(const auto& input:std::vector<std::vector<uint8_t>>{{},{'T','N','K','W'},std::vector<uint8_t>(784)}){bool rejected=false;try{decode(input);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject malformed asset");}
 std::cout<<checks<<" native world-preview checks passed\n";
}
void trainingViewportTests(const World& world){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;require(ok,why);};Camera c;c.left=168;c.top=8;c.right=632;c.bottom=472;c.reset(world);
 check(c.x+c.left==world.startX&&c.y+c.top==world.startY,"Sidebar setup preserves original world aperture crop");
 c.move(world,-1e9,-1e9);check(c.x==-168&&c.y==-8,"Sidebar aperture can reach world minimum");const int pitch=W*4+16;std::vector<uint8_t> output(size_t(pitch)*H,0xa7);frame(world,c,output.data(),pitch);
 check(*reinterpret_cast<uint32_t*>(output.data())==0xff000000u,"Frame safely fills pixels before world minimum");check(*reinterpret_cast<uint32_t*>(output.data()+8*pitch+168*4)==world.rgb[0],"World origin lands at aperture origin");
 c.move(world,1e9,1e9);check(c.x+c.right==world.w&&c.y+c.bottom==world.h,"Sidebar aperture can reach world maximum");frame(world,c,output.data(),pitch);check(*reinterpret_cast<uint32_t*>(output.data()+471*pitch+631*4)==world.rgb.back(),"World final pixel lands at aperture end");
 bool padding=true;for(int y=0;y<H;y++)for(int x=W*4;x<pitch;x++)padding=padding&&output[size_t(y)*pitch+x]==0xa7;check(padding,"Clipped world frame preserves pitch padding");std::cout<<checks<<" native Training viewport checks passed\n";
}
void liquidDisturbanceTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;require(ok,why);};for(int material=0;material<7;material++){LiquidDisturbanceClock clock(material);const int period=material==1?20:(material==2||material==4)?80:100;check(clock.period==period&&clock.strength==(material==6?0:8)&&!clock.remaining,"Original disturbance initialization retains material interval and quiet quicksand");if(material!=6){check(clock.step()&&clock.strength==7&&clock.remaining==period,"Ordinary original liquid loses first disturbance step on first update");for(int tick=0;tick<period;tick++)check(!clock.step()&&clock.strength==7,"Nonzero original disturbance countdown decrements before next decay");check(clock.step()&&clock.strength==6,"Next decay happens after exactly period-plus-one updates");}}
 LiquidDisturbanceClock sand(6);LiquidRegionKnowledge knowledge(2);int changes=0;knowledge.routesChanged=[&](){++changes;};check(!sand.step()&&!sand.observeVisible(knowledge,0,0,true)&&!changes,"Undisturbed visible quicksand cannot grant owner knowledge");check(sand.add(1)&&sand.strength==1&&sand.remaining==100,"Native object entry adds one disturbance and reloads material countdown");check(!sand.observeVisible(knowledge,0,0,false)&&!knowledge.known(0,0),"Offscreen disturbed quicksand cannot reveal itself to viewer");check(sand.observeVisible(knowledge,0,0,true)&&knowledge.known(0,0)&&!knowledge.known(1,0)&&changes==1,"Visible disturbed type6 discovers only actual pool for current viewer");check(!sand.observeVisible(knowledge,0,0,true)&&changes==1&&sand.observeVisible(knowledge,0,1,true)&&changes==2,"Repeated drawing does not repeat route invalidation and another viewer owns another bit");const auto remaining=sand.remaining;check(!sand.step(true)&&sand.remaining==remaining&&sand.strength==1,"Pause freezes disturbance countdown without changing visible strength");for(int tick=0;tick<100;tick++)sand.step();check(sand.strength==1&&!sand.remaining&&sand.step()&&!sand.strength,"One dropped-object disturbance remains through100 countdown updates then becomes quiet");check(!sand.observeVisible(knowledge,1,0,true)&&!knowledge.known(1,0),"Expired disturbance cannot reveal previously unknown pool");check(sand.add(255)&&sand.strength==8&&sand.remaining==100,"Original additive disturbance caps strength at eight");sand.step();check(sand.add(0)&&sand.strength==8&&sand.remaining==100,"Even zero added disturbance reloads original countdown");check(!sand.add(-1)&&!sand.add(256)&&sand.strength==8,"Invalid caller amounts cannot wrap disturbance input");LiquidDisturbanceClock ordinary(1);check(!ordinary.observeVisible(knowledge,1,0,true),"Visible ordinary water cannot impersonate quicksand discovery");LiquidDisturbanceClock absent;check(!absent.add(1)&&!absent.step()&&!absent.strength,"Unbound material has no fabricated disturbance state");for(int type:{-1,8}){bool refused=false;try{LiquidDisturbanceClock invalid(type);}catch(const std::exception&){refused=true;}check(refused,"Invalid disturbance material refuses before table lookup");}std::cout<<checks<<" shared original liquid disturbance and visible-quicksand observation checks passed\n";}
void liquidRegionKnowledgeTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;require(ok,why);};LiquidRegionKnowledge knowledge(3);int rebuilds=0;knowledge.routesChanged=[&](){++rebuilds;};check(!knowledge.known(0,0)&&!knowledge.known(1,0)&&!knowledge.revision,"Original liquid groups start with independent unknown four-player masks");check(knowledge.observe(0,0)&&knowledge.known(0,0)&&!knowledge.known(1,0)&&!knowledge.known(0,1)&&rebuilds==1&&knowledge.revision==1,"Learning one pool affects only its observing owner and invalidates routing once");check(!knowledge.observe(0,0)&&rebuilds==1&&knowledge.revision==1,"Repeated original knowledge query does not rebuild routes again");for(int owner=1;owner<4;owner++)check(knowledge.observe(0,owner)&&knowledge.known(0,owner),"Each of the four native owners learns its own bit");check(knowledge.masks[0]==15&&knowledge.masks[1]==0&&rebuilds==4,"Knowledge keeps original low four-bit layout without leaking to another pool");check(!knowledge.observe(-1,0)&&!knowledge.observe(3,0)&&!knowledge.observe(255,0)&&!knowledge.observe(1,-1)&&!knowledge.observe(1,4)&&rebuilds==4,"Missing/unbound groups and absent owners cannot mutate knowledge or route caches");check(knowledge.observe(1,2)&&knowledge.masks[1]==4&&!knowledge.known(2,2),"Another pool of the same material retains a distinct owner mask");knowledge.reset(3);check(knowledge.revision==0&&std::all_of(knowledge.masks.begin(),knowledge.masks.end(),[](auto mask){return mask==0;})&&rebuilds==5,"Scene reset clears learned masks without firing a stale route callback");LiquidRegionKnowledge largest(255);check(largest.observe(254,3)&&largest.known(254,3)&&!largest.observe(255,3),"Original byte group identities preserve255 as missing sentinel");LiquidRegionKnowledge absent;check(!absent.observe(0,0)&&!absent.known(0,0),"Legacy scenes without recovered region identities do not guess knowledge by material");for(int count:{-1,256}){bool refused=false;try{LiquidRegionKnowledge invalid(count);}catch(const std::exception&){refused=true;}check(refused,"Invalid original liquid group count refuses before allocation");}std::cout<<checks<<" shared per-liquid-group four-player knowledge checks passed\n";}
void liquidSurfaceClockTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;require(ok,why);};const int cycle[]={2,3,4,5,6,7,10,11,12,13,14,15};
 for(int material=0;material<6;material++){LiquidSurfaceClock surface(material);check(surface.disturbance.strength==8&&surface.profile==11&&surface.band==2&&surface.textureFrame==0,"Ordinary initial profile11 remains distinct from strength8");const int interval=material==1?21:(material==2||material==4)?81:101;for(int tick=1;tick<=1000;tick++){surface.step();check(surface.profile==std::max(0,7-(tick-1)/interval)&&surface.band==cycle[tick%12]&&surface.textureFrame==tick%14,"Native ordinary profile decay, twelve UV bands and fourteen texture frames stay independent");}const auto before=surface;surface.step(true);check(surface.profile==before.profile&&surface.band==before.band&&surface.textureFrame==before.textureFrame&&surface.disturbance.remaining==before.disturbance.remaining,"Pause freezes all per-pool presentation timers");}
 const int profiles[]={0,3,4,5,6,7,8,9,10},dwell[]={-1,20,15,10,5,3,2,1,0};
 for(int strength=0;strength<=8;strength++){LiquidSurfaceClock sand(6);check(sand.profile==0&&sand.band==15&&sand.uvDwell==-1&&sand.uvRemaining==0,"Quicksand initialization retains native initial timer asymmetry");check(sand.add(strength)&&sand.profile==profiles[strength]&&sand.uvDwell==dwell[strength]&&sand.uvRemaining==dwell[strength]&&sand.disturbance.remaining==100,"Disturbance selects exact native quicksand profile and restarts its UV timer");if(!strength){for(int i=0;i<110;i++)sand.step();check(sand.band==15&&sand.uvRemaining==-1&&sand.profile==0,"Explicit quiet quicksand remains on stationary band15");}else{const int band=sand.band;for(int i=0;i<dwell[strength];i++)sand.step();check(sand.band==band&&sand.uvRemaining==0,"UV post-decrement keeps old band for complete dwell");sand.step();check(sand.band==2&&sand.uvRemaining==dwell[strength],"UV band advances only on following zero-countdown update");}}
 LiquidSurfaceClock initial(6);initial.step();check(initial.band==2&&initial.uvRemaining==-1&&initial.textureFrame==1,"Native initial quiet update advances band once before disabling its timer");
 LiquidSurfaceClock transition(6);transition.add(2);transition.disturbance.remaining=0;transition.uvRemaining=9;transition.step();check(transition.disturbance.strength==1&&transition.profile==3&&transition.uvDwell==20&&transition.uvRemaining==8,"Strength decay updates dwell without resetting the ongoing UV countdown");transition.disturbance.remaining=0;transition.uvRemaining=0;transition.step();check(transition.disturbance.strength==0&&transition.profile==0&&transition.band==2&&transition.uvRemaining==-1,"Decay to quiet preserves native profile-before-UV update order");
 LiquidSurfaceClock first(1),second(1);for(int i=0;i<40;i++){first.step();second.step();}first.add(2);check(first.profile==8&&second.profile==6&&first.disturbance.remaining==20&&second.disturbance.remaining==2,"Same-material pools retain independent disturbance and countdown");const auto before=first;check(!first.add(-1)&&!first.add(256)&&first.profile==before.profile&&first.band==before.band&&first.disturbance.remaining==before.disturbance.remaining,"Invalid disturbance does not mutate presentation");LiquidSurfaceClock absent;check(!absent.add(1)&&!absent.step()&&absent.textureFrame==0,"Unbound surface refuses disturbance and animation");
 std::cout<<checks<<" shared original liquid surface-clock checks passed\n";
}
void liquidExposureTests(){
 liquidRegionKnowledgeTests();liquidDisturbanceTests();liquidSurfaceClockTests();
 int checks=0;auto check=[&](bool ok,const char* why){require(ok,why);++checks;};
 check(!LiquidExposure::belowSurface(65536,-32768,32768)&&LiquidExposure::belowSurface(65535,-32768,32768)&&!LiquidExposure::belowSurface(-65536,0,0),"Original liquid contact uses strict actor lower bound and nonzero surface");
 for(uint8_t type=0;type<7;type++){LiquidExposure status;DamagePacket packet{};status.contact(type);const bool damaging=status.step(packet);check(damaging==(type==0||type==3),"Only original materials0/3 carry nonzero direct damage");for(int channel=0;channel<7;channel++)check(packet[channel]==(type==0&&channel==2?20:type==3&&channel==1?10:0),"Original liquid packet retains exact channel and amount");check(status.remaining==16&&status.clearsIgnition()==(type!=0),"Immersion retains exposure and only non-lava clears ignition");}
 LiquidExposure acid;DamagePacket packet{};acid.contact(3);PartHealth health{1024,1024,0,0,0,true};for(int tick=0;tick<80;tick++){check(acid.step(packet),"Continuing acid contact applies constant damage each update");applyHealthDamage(health,0,false,packet);}check(health.value==224&&acid.remaining==16,"Acid exposure does not invent an accelerating rate or decay while immersed");acid.leave();for(int tick=0;tick<16;tick++){check(acid.step(packet),"Acid residue remains damaging for sixteen unimmersed updates");applyHealthDamage(health,0,false,packet);}check(health.value==64&&acid.active&&acid.remaining==0,"Final residue pulse precedes next-update flag cleanup");check(!acid.step(packet)&&!acid.active&&!acid.clearsIgnition(),"Expired residue clears without another damage pulse");
 LiquidExposure sheep;sheep.contact(3,true);sheep.leave();for(int tick=0;tick<64;tick++)sheep.step(packet);check(sheep.remaining==0&&sheep.active&&!sheep.step(packet),"Original sheep exposure uses64 residual updates");
 LiquidExposure transition;transition.contact(3);transition.leave();transition.step(packet);transition.contact(1);check(!transition.step(packet)&&transition.material==1&&transition.remaining==16,"Entering another material replaces prior acid exposure");bool rejected=false;try{transition.contact(7);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Dry sentinel is not accepted as a liquid contact");std::cout<<checks<<" shared original liquid exposure checks passed\n";
}
void waterTests(const World& world,const Water& water){
 int checks=0;auto check=[&](bool v,const char* msg){require(v,msg);checks++;};
 check(water.polygons.size()==275&&water.focus.size()==3,"Recovered Training water counts");
 check(water.profiles.size()==12&&water.texture.size()==16384,"Original water texture/profile sizes");
 const int pitch=W*4+32;std::vector<uint8_t> output(size_t(pitch)*H,0xa7);Camera camera;waterFocus(world,water,camera,0);frame(world,camera,output.data(),pitch);waterFrame(water,world.palette,int(camera.x),int(camera.y),0,output.data(),pitch);
 bool padding=true;for(int y=0;y<H;y++)for(int x=W*4;x<pitch;x++)padding&=output[size_t(y)*pitch+x]==0xa7;check(padding,"Water preserves streaming pitch padding");
 auto zero=waterVertices(water,water.polygons.front(),0),later=waterVertices(water,water.polygons.front(),37);bool pinned=true;for(int i=0;i<4;i++)if(water.polygons.front().pins&(16<<i))pinned&=zero[i].y==later[i].y;check(pinned,"Pinned shoreline vertices remain fixed");
 check(waterWave(water,29,8,200)==0,"Training initial waves decay to calm");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-water.bin",std::ios::binary);const std::vector<uint8_t> valid((std::istreambuf_iterator<char>(f)),{});
 // Independent TNWW3 fixture also verifies legacy caches remain unbound.
 const size_t payload=32+water.focus.size()*8+water.polygons.size()*16+12*32+16384;
 auto legacy=valid;legacy.resize(payload);legacy[4]=1;legacy[5]=legacy[6]=legacy[7]=0;
 const auto unbound=decodeWater(legacy,world.w,world.h);check(unbound.groupCount==0&&unbound.focusGroups.empty()&&std::all_of(unbound.polygons.begin(),unbound.polygons.end(),[](const WaterPolygon& p){return p.group==-1;}),"Legacy water keeps group identity explicitly unbound");
 auto identified=legacy;identified[4]=3;identified.resize(payload+4+water.focus.size()+water.polygons.size());identified[payload]=9;
 for(size_t i=0;i<water.focus.size();i++)identified[payload+4+i]=uint8_t(i*3+1);
 for(size_t i=0;i<water.polygons.size();i++)identified[payload+4+water.focus.size()+i]=uint8_t((i%water.focus.size())*3+1);
 auto oldAlias=identified;oldAlias[28]=0;check(decodeWater(oldAlias,world.w,world.h).type==1,"TNWW3 zero material remains legacy ordinary water");oldAlias[4]=4;check(decodeWater(oldAlias,world.w,world.h).type==0,"TNWW4 zero material means actual original lava");for(int type:{2,6}){oldAlias[28]=uint8_t(type);check(decodeWater(oldAlias,world.w,world.h).type==type,"TNWW4 preserves remaining original liquid materials");}
 const auto bound=decodeWater(identified,world.w,world.h);check(bound.groupCount==9&&bound.focusGroups==std::vector<uint8_t>({1,4,7}),"Filtered water preserves sparse original pool identities");
 for(size_t i=0;i<bound.polygons.size();i++)check(bound.polygons[i].group==int((i%3)*3+1),"Polygon retains pool independently of material record index");
 for(int mode=0;mode<6;mode++){auto bad=identified;if(mode==0)bad[payload]=0;if(mode==1)bad[payload+1]=1;if(mode==2)bad[payload+4]=9;if(mode==3)bad[payload+4+water.focus.size()]=9;if(mode==4)bad[payload+4+water.focus.size()]=2;if(mode==5)bad.push_back(0);bool rejected=false;try{decodeWater(bad,world.w,world.h);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject invalid or unbound TNWW3 pool references");}
 for(int mode=0;mode<7;mode++){auto bad=valid;auto set=[&](size_t at,uint32_t v){for(int i=0;i<4;i++)bad[at+i]=uint8_t(v>>(i*8));};const size_t record=32+water.focus.size()*8;
  if(mode==0)bad.pop_back();if(mode==1)set(4,2);if(mode==2)set(8,65536);if(mode==3)set(32,uint32_t(world.w));if(mode==4)set(record,128);if(mode==5)set(record+12,6);if(mode==6)set(record+water.polygons.size()*16,0x7fc00000);
  bool rejected=false;try{decodeWater(bad,world.w,world.h);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject malformed water cache");
 }
 std::cout<<checks<<" native water checks passed\n";
}
void sceneryTests(const World& world,const Scenery& scene){
 int checks=0;auto check=[&](bool v,const char* msg){require(v,msg);checks++;};
 check(scene.instances.size()==200&&scene.sprites.size()==11,"Recovered scenery counts");
 std::vector<uint8_t> fixture(48,0);std::memcpy(fixture.data(),"TNSC",4);
 auto set=[&](size_t p,uint32_t v){for(int j=0;j<4;j++)fixture[p+j]=uint8_t(v>>(8*j));};
 set(4,1);set(8,1);set(12,1);set(16,2);set(20,2);set(28,4);set(32,uint32_t(-1));set(36,uint32_t(-1));fixture[44]=7;fixture[47]=9;
 auto s=decodeScenery(fixture,world.w,world.h);const int pitch=W*4+32;std::vector<uint8_t> output(size_t(pitch)*H,0xa7);
 sceneryFrame(s,world.palette,0,0,output.data(),pitch);
 check(*reinterpret_cast<uint32_t*>(output.data())==world.palette[9],"Clipped sprite samples correct source texel");
 bool untouched=true;for(size_t i=4;i<output.size();i++)untouched&=output[i]==0xa7;check(untouched,"Transparent/offscreen pixels and pitch padding stay untouched");
 s.instances[0]={W-1,H-1,0};std::fill(output.begin(),output.end(),0xa7);sceneryFrame(s,world.palette,0,0,output.data(),pitch);
 check(*reinterpret_cast<uint32_t*>(output.data()+size_t(H-1)*pitch+(W-1)*4)==world.palette[7],"Right/bottom clipping");
 bool padding=true;for(int y=0;y<H;y++)for(int x=W*4;x<pitch;x++)padding&=output[size_t(y)*pitch+x]==0xa7;check(padding,"Scenery preserves row padding");
 s.instances[0]={W,H,0};std::fill(output.begin(),output.end(),0xa7);sceneryFrame(s,world.palette,0,0,output.data(),pitch);check(std::all_of(output.begin(),output.end(),[](uint8_t b){return b==0xa7;}),"Fully offscreen sprite");
 const auto valid=fixture;
 for(int mode=0;mode<8;mode++){
  fixture=valid;if(mode==0)fixture.pop_back();if(mode==1)set(4,2);if(mode==2)set(8,216);if(mode==3)set(12,513);if(mode==4)set(16,0);if(mode==5)set(24,1);if(mode==6)set(40,1);if(mode==7)set(32,uint32_t(-257));
  bool rejected=false;try{decodeScenery(fixture,world.w,world.h);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject malformed scenery cache");
 }
 fixture=valid;fixture.resize(52);set(4,2);set(28,8);set(32,0);set(36,0);fixture[44]=0;fixture[45]=7;fixture[48]=1;fixture[49]=0;fixture[50]=0;fixture[51]=1;
 s=decodeScenery(fixture,world.w,world.h);std::fill(output.begin(),output.end(),0xa7);sceneryFrame(s,world.palette,0,0,output.data(),pitch);
 check(*reinterpret_cast<uint32_t*>(output.data())==world.palette[0],"Covered black mesh pixel is opaque");
 check(*reinterpret_cast<uint32_t*>(output.data()+4)==0xa7a7a7a7u,"Uncovered nonblack pixel remains transparent");
 check(*reinterpret_cast<uint32_t*>(output.data()+pitch+4)==world.palette[9],"Masked opaque color is retained");
 fixture[48]=2;bool badMask=false;try{decodeScenery(fixture,world.w,world.h);}catch(const std::runtime_error&){badMask=true;}check(badMask,"Reject nonbinary mesh coverage");
 fixture[48]=1;fixture.pop_back();bool truncatedMask=false;try{decodeScenery(fixture,world.w,world.h);}catch(const std::runtime_error&){truncatedMask=true;}check(truncatedMask,"Reject truncated mesh coverage");
 check(switchBlinkFrame(0)==0&&switchBlinkFrame(146)==0,"Switch holds red for three nominal updates");
 check(switchBlinkFrame(147)==1&&switchBlinkFrame(293)==1,"Switch orange phase and boundary");
 check(switchBlinkFrame(294)==0&&switchBlinkFrame(1470000)==0,"Switch loops without phase drift");
 std::cout<<checks<<" native scenery checks passed\n";
}
void constructedMemberAttachmentTests(){int checks=0;auto check=[&](bool ok,const char* why){++checks;require(ok,why);};auto fixture=[](){Components c;c.pieces={TankPiece{},TankPiece{}};c.stacks={{0},{1}};auto& base=c.pieces[0];base.kind=0;base.era=0;base.state=8;base.x=2;base.z=3;base.offsetX=.25;base.offsetZ=.75;base.y=10;base.minY=-65536;base.maxY=65536;base.turn=4;base.yaw=11;base.spinYaw=35;base.pitch=128;base.roll=64;auto& upper=c.pieces[1];upper.group=1;upper.kind=2;upper.era=1;upper.state=8;upper.x=8;upper.z=9;upper.y=20;upper.sourceX=8*65536;upper.sourceY=20*65536;upper.sourceZ=9*65536;upper.minY=-32768;upper.maxY=32768;upper.yaw=7;return c;};auto c=fixture();int changes=0;c.groupChanged=[&](int group,int added){if(group==0&&added==1)++changes;};check(!c.stack(1,0,true)&&!changes,"User assembly retains era/order compatibility gates before shared attachment");check(c.attachConstructedMember(1,0)&&changes==1&&c.stacks[0]==std::vector<int>({0,1})&&c.stacks[1].empty(),"Native constructed member bypasses user compatibility with exactly one topology event");const auto& upper=c.pieces[1];check(upper.x==2&&upper.z==3&&upper.offsetX==.25&&upper.offsetZ==.75&&upper.y==11.5&&upper.stackOffsetY==1.5,"Constructor attachment aligns local XZ and uses original visual stack bounds");check(upper.stackVelocity==0x8000&&upper.nativeStateTicks==600&&upper.localYaw==0&&upper.turn==4&&upper.spinYaw==39&&upper.pitch==128&&upper.roll==64,"Constructor retains native half-unit vertical kick and shared relative orientation");check(upper.sourceX==8*65536&&upper.sourceY==20*65536&&upper.sourceZ==9*65536&&upper.state==8,"Runtime attachment preserves original source pose and constructor state");check(!c.attachConstructedMember(1,0)&&changes==1,"Already attached member cannot be attached twice");auto locked=fixture();locked.pieces[1].state|=1;check(!locked.attachConstructedMember(1,0)&&locked.stacks[0]==std::vector<int>{0}&&locked.pieces[1].y==20,"Native upper attachment lock refuses without changing either stack");auto lowerLocked=fixture();lowerLocked.pieces[0].state|=1;check(lowerLocked.attachConstructedMember(1,0),"Constructor primitive checks upper lock without importing user lower-lock gate");auto parented=fixture();parented.pieces[1].airborne=true;check(parented.attachConstructedMember(1,0)&&!parented.pieces[1].airborne,"Constructor parenting retires the portable independent-airborne marker");auto normal=fixture();normal.pieces[1].era=0;normal.pieces[1].kind=1;check(normal.stack(1,0,true)&&normal.pieces[1].stackVelocity==0&&normal.pieces[1].y==11.5,"Normal compatible user assembly preserves its accepted kick and placement");auto denied=fixture();denied.allowStack=[](int,int){return false;};check(denied.attachConstructedMember(1,0),"Scripted constructor does not depend on user control/selection assembly admission");Components full;for(int id=0;id<11;id++){TankPiece part{};part.group=id;part.kind=id?1:0;part.era=id%4;part.minY=-32768;part.maxY=32768;full.pieces.push_back(part);full.stacks.push_back({id});}for(int id=1;id<10;id++)check(full.attachConstructedMember(id,0),"Native constructor accepts members up to ten-component limit");check(!full.attachConstructedMember(10,0)&&full.stacks[0].size()==10&&full.stacks[10]==std::vector<int>{10},"Eleventh member refuses before topology mutation");check(!full.attachConstructedMember(-1,0)&&!full.attachConstructedMember(10,-1)&&!full.attachConstructedMember(11,0),"Invalid constructor member/group references refuse");std::cout<<checks<<" shared original constructed-member attachment checks passed\n";}
void componentTests(const World& world,Components c){
 constructedMemberAttachmentTests();
 int checks=0;auto check=[&](bool v,const char* msg){require(v,msg);checks++;};
 {const int previous=W;struct Restore{int width;~Restore(){W=width;}} restore{previous};const auto pose=c.pose(0);const auto& sprite=c.artwork.sprites.at(pose.sprite);Scenery markers;
  for(int width:{640,768,854}){W=width;componentSelection(markers,c,0,0,pose.x-width+1,pose.y-80);check(markers.instances.size()==1,"Tank rank remains visible through the full current viewport width");componentSelection(markers,c,0,0,pose.x-width,pose.y-80);check(markers.instances.empty(),"Tank rank culls beyond the actual right edge");componentSelection(markers,c,0,0,pose.x+sprite.width-1,pose.y-80);check(markers.instances.size()==1,"Tank rank retains partially visible bodies at the left edge");componentSelection(markers,c,0,0,pose.x+sprite.width,pose.y-80);check(markers.instances.empty(),"Tank rank culls fully hidden bodies at the left edge");}}
 check(c.pieces.size()==7&&c.instances().size()==227,"Seven independent Training components");
 const int models[]={0,8,60,2,4,37,6};
 for(int i=0;i<7;i++){const auto p=c.pieces[i];check(p.model==models[i],"Original component model mapping");check(p.sourceY+p.collisionMinY==c.ground[p.x*c.dimension+p.z],"Saved component ground anchor");check(c.move(i,1,0)&&c.move(i,-1,0)&&c.pieces[i].y==p.y,"Move and return preserves original height");c.turn(i,15);c.turn(i,1);check(c.pieces[i].turn==0,"Rotation wraps through sixteen inspection poses");}
 check(!c.move(0,-128,0)&&c.pieces[0].x==3,"Reject off-map movement without mutation");
 auto place=[&](int id){const auto p=c.pieces[id],base=c.pieces[0];return c.move(id,base.x-p.x,base.z-p.z);};
 check(place(5)&&!c.stack(5),"Weapon cannot start a stack on tracks");
 check(place(1)&&c.stack(1),"Engine attaches above tracks");
 check(c.stack(5),"Weapon attaches above engine");
 check(place(2)&&c.stack(2),"Radar completes stack");
 check(c.stacks[c.pieces[0].group].size()==4,"Four-part assembly retains component identities");
 const double spacing=c.pieces[2].y-c.pieces[0].y;
 check(c.move(2,1,0)&&c.pieces[0].x==4&&c.pieces[2].y-c.pieces[0].y==spacing,"Moving any assembled part preserves group and vertical offsets");
 check(!c.stack(0),"An assembled group cannot be attached as a loose part");
 c.reset();check(c.pieces[1].x==13&&c.pieces[2].x==7&&c.stacks[0].size()==1,"Reset restores separate source records");
 check(c.demo()&&c.stacks[0].size()==4&&c.pieces[2].group==0,"Demo reset and four-part assembly");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-components.bin",std::ios::binary);const std::vector<uint8_t> valid((std::istreambuf_iterator<char>(f)),{});
 const size_t record=32+c.staticDepths.size()*8+c.ground.size()*4;
 for(int mode=0;mode<9;mode++){auto bad=valid;auto set=[&](size_t p,uint32_t v){for(int j=0;j<4;j++)bad[p+j]=uint8_t(v>>(j*8));};
  if(mode==0)bad.pop_back();if(mode==1)set(4,2);if(mode==2)set(12,8);if(mode==3)set(20,17);if(mode==4)set(28,0);if(mode==5)set(record,1);if(mode==6)set(record+16,4);if(mode==7)set(record+40,999);if(mode==8)set(32+8*c.staticDepths.size(),0x7fffffff);
  bool rejected=false;try{decodeComponents(bad,world.w,world.h);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject malformed component cache");
 }
 std::cout<<checks<<" native component checks passed\n";
}
void interactionTests(const World& world,Components c,Interactions v){
 int checks=0;auto check=[&](bool b,const char* message){require(b,message);checks++;};
 check(v.switches.size()==9&&v.leaves.size()==4,"Recovered switch/gate counts");
 check(!v.occupied(c,0),"Loose parts cannot satisfy player tank predicate");
 check(c.demo(),"Assemble player0 fixture");
 check(c.move(0,0,-4)&&v.occupied(c,0),"Player tank occupies first Training switch bucket");
 v.step(c);check(v.switches[0].on,"Original switch trigger pulse activates green state");
 for(int i=0;i<100;i++)v.step(c);check(v.switches[0].on,"One-shot tutorial switch does not oscillate under stationary tank");
 v.reset();c.reset();c.demo();auto base=c.pieces[0];check(c.move(0,59-base.x,19-base.z),"Place timed gate fixture");
 for(int i=0;i<19;i++)v.step(c);check(v.switches[8].on&&v.gates[0].position==18&&!(v.gates[0].flags&16)&&!v.gates[0].solid,"Nineteen gate updates reach open terminal state");
 check(c.move(0,-4,0)&&!v.occupied(c,8),"Departure leaves switch bucket");
 for(int i=0;i<222;i++)v.step(c);check(!v.switches[8].on&&v.gates[0].position==17,"Timer expiry requests gate closing");
 for(int i=0;i<18;i++)v.step(c);check(v.gates[0].position==0&&(v.gates[0].flags&16)&&v.gates[0].solid,"Gate closes after departure and timer");
 check(v.gates[1].position==0,"Second gate requires unreconstructed tutorial progression");
 FloorSwitch toggle{0,0,1,40,0,-1};toggle.step(true);check(toggle.on&&toggle.remaining==39,"Toggle cooldown includes activation update");for(int i=0;i<39;i++)toggle.step(false);toggle.step(true);check(!toggle.on,"Toggle accepts another script pulse after cooldown");
 FloorSwitch once{0,0,0,40,0,-1};once.step(true);once.step(true);check(once.on,"One-way switch remains on");
 v.reset();check(!v.switches[8].on&&v.gates[0].position==0,"Interaction reset restores switch and gate state");
 std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-interactions.bin",std::ios::binary);const std::vector<uint8_t> valid((std::istreambuf_iterator<char>(f)),{});
 for(int mode=0;mode<8;mode++){auto b=valid;auto set=[&](size_t p,uint32_t n){for(int j=0;j<4;j++)b[p+j]=uint8_t(n>>(j*8));};if(mode==0)b.pop_back();if(mode==1)set(4,2);if(mode==2)set(12,8);if(mode==3)set(32,100);if(mode==4)set(40,3);if(mode==5)set(44,0);if(mode==6)set(32+216,0x7fffffff);if(mode==7)set(32+216+112+8,1000);bool rejected=false;try{decodeInteractions(b,world);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Reject malformed interaction metadata");}
 std::cout<<checks<<" native switch/gate checks passed\n";
}
}
static int worldMain(int argc,char** argv,TrainingSceneHost* host=nullptr){
  GameplayViewportScope viewport(host&&host->widescreen,host&&host->wide1610);
  const bool flamethrowerDemo=host&&host->flamethrowerDemo;
  const bool waterTest=argc==2&&std::strcmp(argv[1],"--water-test")==0,sceneryTest=argc==2&&std::strcmp(argv[1],"--scenery-test")==0,inspectAt=argc==4&&std::strcmp(argv[1],"--inspect-at")==0,componentTest=argc==2&&std::strcmp(argv[1],"--components-test")==0;
 const bool tankTest=argc==2&&std::strcmp(argv[1],"--tank-test")==0;
 const bool craneTest=argc==2&&(tankTest||std::strcmp(argv[1],"--crane-test")==0||std::strcmp(argv[1],"--physics-test")==0||std::strcmp(argv[1],"--alignment-test")==0);
 const bool trainingTest=argc==2&&std::strcmp(argv[1],"--training-test")==0;const bool trainingAudioCallbackTest=argc==2&&std::strcmp(argv[1],"--training-audio-callback-test")==0;
 bool automated=argc>1&&!waterTest&&!sceneryTest&&!inspectAt&&!componentTest&&!trainingTest&&!craneTest;SDL_Window* window=host?host->window:nullptr;SDL_Renderer* renderer=host?host->renderer:nullptr;SDL_Texture* texture=nullptr;WorldAudio audio;
 try{
  if(!automated&&!host){const std::string log=std::string(SDL_GetBasePath())+"../tanktics-world.log";std::freopen(log.c_str(),"w",stdout);std::freopen(log.c_str(),"a",stderr);}
  World world=load();Water water=loadWater(world);Scenery scenery=loadScenery(world),idleFront=loadIdle(world,"front"),idleBack=loadIdle(world,"back"),idleBlink=loadIdle(world,"blink");Components components=loadComponents(world);Scenery componentScene=components.artwork;Interactions interactions=loadInteractions(world);interactions.install(componentScene,idleBack,idleBlink);TrainingProgram trainingProgram=loadTraining();TrainingSession training(trainingProgram,components,interactions);ContactPhysics physics(loadContact(),components,training,interactions);PartMeshes partMeshes=loadPartMeshes();Crane crane(components,training,loadCrane(world));crane.install(componentScene);TankDrive drive(physics,crane,loadDrive());TreeCombat combat(physics,drive,scenery);TankAudio tankAudio(drive,audio);BirdMagnet bird(crane,loadBirdMeshes());BirdAudio birdAudio(bird);Forcefields forcefields(physics,loadForcefieldMeshes());TutorialHighlights highlights(training,loadHighlights(world));TrainingFont trainingFont=loadTrainingFont();GameplayHud gameplayHud=loadGameplayHud();TrainingNarration narration;TrainingTypingAudio typingAudio(audio);uint64_t narrationRevision=0;training.showMessage=[&](int id){narration.sync(id,++narrationRevision,missionMessageText(trainingProgram,id));};narration.typing=[&](){typingAudio.tick();};CommandMarkers commandMarkers(physics,loadCommandMarkers());GameplaySidebar sidebar=loadGameplaySidebar();Minimap minimap(physics.world);bool gameplayUi=false;GameplayView gameplayView;Camera camera;camera.reset(world);int focus=0,sceneryView=0,idleView=0,selectedPart=0;auto partFocus=[&](){auto p=components.focus(selectedPart);camera.x=p[0]-(camera.left+camera.right)/2;camera.y=p[1]-(camera.top+camera.bottom)/2;camera.move(world,0,0);};
  if(argc==2&&std::strcmp(argv[1],"--tree-combat-test")==0){physics.alignmentAtan=&partMeshes.terrainAtan;treeCombatTests(combat,componentScene,world.palette);return 0;}
  const auto gridScenery=decodeGridScenery(levelBytes("training1","-scenery-state.bin"),24,components.dimension,int(scenery.sprites.size()));
  if(argc==2&&std::strcmp(argv[1],"--self-test")==0){nativeLiquidDripRegistryTests();gameplayHudTests(gameplayHud,world.palette);nativeMeshShadingTests();trainingNormalLightingTests(world);timedPowerupArtworkTests();viewportTests();tankControlGroupTests();gameplayOutcomeTests();outcomeDismissInputTests();magnetStreakTests();missionRankPredicateTests();missionControlFlowTests();missionObservationPredicateTests();missionTimerRegisterTests();liquidExposureTests();factoryProductionTests();tests(world);cameraPanTests(world);carrierRenderMotionTests(bird);componentRenderMotionTests(bird);gameplayViewTests(world,bird,physics);gameplayPausePanelTests();GamepadCarrierInput::curveTests();GamepadCarrierInput::swatchTests();GamepadCarrierInput::sidebarTriggerTests();trainingSharedCarrierTests(world);trainingViewportTests(world);waterTests(world,water);sceneryTests(world,scenery);componentTests(world,components);interactionTests(world,components,interactions);trainingTests(trainingProgram,components,interactions);craneTests(world,crane);components.installMeshes(partMeshes,componentScene);physics.alignmentAtan=&partMeshes.terrainAtan;seekingTests(physics,crane,bird);contactTests(physics,crane);alignmentTests(physics,crane,partMeshes,componentScene);worldSoundEventTests(physics,crane);movingPickupTests(physics,crane,partMeshes,componentScene);driveTests(drive,partMeshes,componentScene);tankAudioTests(tankAudio);birdTests(bird);industrialCraneArtworkTests(world,crane);minimapTests(physics.world,world.palette,drive);groundShadowTests(physics.world,bird.meshes.parts[2],world.palette);componentGroundShadowTests(physics,world.palette);birdAudioTests(birdAudio);forcefieldTests(forcefields,crane,drive);highlightTests(highlights,world,idleBack,idleBlink);trainingTextTests(trainingFont,trainingProgram.text);trainingSkipTests(training);trainingTypingAudioTests(typingAudio);nativeSidebarModelViewTests();nativeSidebarInspectionTests();levelNativeSidebarInspectionTests();nativeSidebarModelPainterTests();levelNativeInspectionModelTests();levelNativeInspectionSnapshotTests();levelNativeSidebarUpdateTests();levelNativeSidebarDisplayTests();levelNativeFactorySidebarTests();std::cout<<sidebarTests(sidebar)<<" native gameplay sidebar checks passed\n";commandMarkerTests(commandMarkers);commandMarkerRenderTests(commandMarkers);switchReachTests(training);return 0;}
  if(argc==2&&std::strcmp(argv[1],"--seeking-self-test")==0){components.installMeshes(partMeshes,componentScene);physics.alignmentAtan=&partMeshes.terrainAtan;seekingTests(physics,crane,bird);return 0;}
  if(argc==2&&std::strcmp(argv[1],"--training-text-audio-self-test")==0){require(audio.open(),"Training typing audio device unavailable");trainingTypingAudioPlaybackTests(typingAudio);audio.close();return 0;}
  if(argc==2&&std::strcmp(argv[1],"--bird-audio-self-test")==0){require(audio.open(),"Bird audio device unavailable");birdAudioPlaybackTests(birdAudio,audio);audio.close();return 0;}
  if(argc==2&&std::strcmp(argv[1],"--tank-audio-self-test")==0){components.meshes=&partMeshes;tankAudioPlaybackTests(tankAudio);gameplayOutcomeAudioTests();return 0;}
  if(argc==2&&std::strcmp(argv[1],"--audio-self-test")==0){worldAudioTests();return 0;}
  if(argc==4&&std::strcmp(argv[1],"--training-trace")==0){trainingTrace(trainingProgram,argv[2],argv[3]);return 0;}
  const bool trainingInputTest=argc==2&&std::strcmp(argv[1],"--training-ui-input-test")==0;
  const bool driveInputTest=argc==2&&std::strcmp(argv[1],"--drive-input-test")==0;const bool physicsInputTest=trainingInputTest||driveInputTest||(argc==2&&std::strcmp(argv[1],"--physics-input-test")==0); const bool craneInputTest=physicsInputTest||(argc==2&&std::strcmp(argv[1],"--crane-input-test")==0);
  const bool smoke=argc==2&&std::strcmp(argv[1],"--smoke")==0;
  const bool waterCapture=argc==5&&std::strcmp(argv[1],"--capture-water")==0;
  const bool sceneryCapture=argc==5&&std::strcmp(argv[1],"--capture-scenery")==0,sceneCapture=argc==3&&std::strcmp(argv[1],"--capture-scene")==0;
  const bool componentCapture=argc==8&&std::strcmp(argv[1],"--capture-components")==0,assemblyCapture=argc==4&&std::strcmp(argv[1],"--capture-assembly")==0;
  const bool carrierCapture=argc==8&&std::strcmp(argv[1],"--capture-carrier")==0;const bool alignmentCapture=carrierCapture||(argc==8&&std::strcmp(argv[1],"--capture-alignment")==0);
  const bool birdCapture=(argc==5||argc==6)&&std::strcmp(argv[1],"--capture-bird")==0;const bool driveCapture=argc==4&&std::strcmp(argv[1],"--capture-drive")==0;const bool craneCapture=birdCapture||driveCapture||(argc==4&&std::strcmp(argv[1],"--capture-crane")==0);
  const bool sidebarCapture=(argc==3||argc==5)&&std::strcmp(argv[1],"--capture-gameplay-sidebar")==0;
  const bool textCapture=(argc==4||argc==5)&&std::strcmp(argv[1],"--capture-training-text")==0;
  const bool markerCapture=argc==5&&std::strcmp(argv[1],"--capture-command-marker")==0;
  const bool highlightCapture=argc==5&&std::strcmp(argv[1],"--capture-highlight")==0;const bool forcefieldCapture=argc==5&&std::strcmp(argv[1],"--capture-forcefield")==0;
  const bool trainingCapture=forcefieldCapture||(argc==5&&std::strcmp(argv[1],"--capture-training")==0);
  const bool interactionCapture=argc==7&&std::strcmp(argv[1],"--capture-interaction")==0;
  const bool idleCapture=argc==6&&std::strcmp(argv[1],"--capture-idle")==0;
  const bool captureAt=argc==6&&(std::strcmp(argv[1],"--capture-at")==0||idleCapture);
  const bool capture=sidebarCapture||textCapture||markerCapture||highlightCapture||(argc==3&&std::strcmp(argv[1],"--capture")==0)||waterCapture||sceneryCapture||sceneCapture||captureAt||componentCapture||assemblyCapture||interactionCapture||trainingCapture||craneCapture||alignmentCapture;
  // Legacy capture modes preserve the accepted terrain/water control images.
  const bool showScenery=!capture||sceneryCapture||sceneCapture||captureAt;
  const bool showIdle=sidebarCapture||markerCapture||highlightCapture||!capture||idleCapture||componentCapture||assemblyCapture||interactionCapture||trainingCapture||craneCapture||alignmentCapture;
  const bool showComponents=sidebarCapture||markerCapture||highlightCapture||!capture||componentCapture||assemblyCapture||interactionCapture||trainingCapture||craneCapture||alignmentCapture;
   const bool tutorial=highlightCapture||trainingCapture||(!automated&&!componentTest&&!waterTest&&!sceneryTest&&!inspectAt&&!craneTest&&!flamethrowerDemo);gameplayUi=sidebarCapture||((tutorial||flamethrowerDemo)&&!automated);if(gameplayUi){gameplayView.apply(camera);camera.reset(world);}
  const bool craneMode=alignmentCapture||craneCapture||(!automated&&!waterTest&&!sceneryTest&&!inspectAt);crane.tutorial=tutorial;physics.tutorial=tutorial;if(craneMode&&!capture){crane.physics=&physics;physics.alignmentAtan=&partMeshes.terrainAtan;components.installMeshes(partMeshes,componentScene);components.enableNativeLighting(componentScene);components.meshClipPlane=[&physics](int id){return physics.modelClipPlane(id);};}
  if(argc==2&&std::strcmp(argv[1],"--alignment-test")==0){auto& p=components.pieces[0];p.x=9;p.z=40;p.offsetX=.4;p.offsetZ=.6;p.y=(physics.world.height(9.4,40.6)-physics.world.parts[0].bounds[2])/65536.0;physics.align(0);components.updateMeshImages(componentScene);}
   drive.enabled=crane.physics&&!capture;
   if(flamethrowerDemo){require(combat.prepareDemo(),"Flamethrower demo setup failed");const auto tank=components.focus(0);const auto& tree=scenery.instances.at(195);const auto& sprite=scenery.sprites.at(tree.sprite);camera.x=(tank[0]+tree.x+sprite.width/2)/2-(camera.left+camera.right)/2;camera.y=(tank[1]+tree.y+sprite.height/2)/2-(camera.top+camera.bottom)/2;camera.move(world,0,0);}
  if(componentTest||craneTest)partFocus();if(craneTest){camera.x+=60;camera.y+=80;camera.move(world,0,0);}
  int captureTick=0;if(waterCapture){focus=std::stoi(argv[3]);captureTick=std::stoi(argv[4]);if(focus<0||size_t(focus)>=water.focus.size()||captureTick<0||captureTick>10000)throw std::runtime_error("Invalid water capture region/tick");}
  if(waterTest||waterCapture)waterFocus(world,water,camera,focus);
  if(waterTest)focus=1;
  if(sceneryCapture){sceneryView=std::stoi(argv[3]);captureTick=std::stoi(argv[4]);if(sceneryView<0||size_t(sceneryView)>=scenery.sprites.size()||captureTick<0||captureTick>10000)throw std::runtime_error("Invalid scenery capture type/tick");}
  if(sceneryTest||sceneryCapture)sceneryFocus(world,scenery,camera,sceneryView);
  if(sceneryTest)sceneryView=1;
  if(inspectAt||captureAt){const int first=captureAt?3:2;const int x=std::stoi(argv[first]),y=std::stoi(argv[first+1]);if(x<0||x>world.w-W||y<0||y>world.h-H)throw std::runtime_error("Inspection camera outside world bounds");camera.x=x;camera.y=y;}
  if(captureAt){captureTick=std::stoi(argv[5]);if(captureTick<0||captureTick>10000)throw std::runtime_error("Invalid inspection water tick");}
  if(componentCapture){selectedPart=std::stoi(argv[3]);const int dx=std::stoi(argv[4]),dz=std::stoi(argv[5]),turn=std::stoi(argv[6]);captureTick=std::stoi(argv[7]);if(selectedPart<0||selectedPart>=7||dx< -128||dx>128||dz< -128||dz>128||turn<0||turn>=16||captureTick<0||captureTick>10000)throw std::runtime_error("Invalid component capture parameters");if(dx||dz){if(!components.move(selectedPart,dx,dz))throw std::runtime_error("Component move outside terrain");}components.turn(selectedPart,turn);partFocus();}
  if(assemblyCapture){captureTick=std::stoi(argv[3]);if(captureTick<0||captureTick>10000)throw std::runtime_error("Invalid assembly tick");require(components.demo(),"Assembly fixture failed");selectedPart=0;partFocus();}
  if(interactionCapture){const int id=std::stoi(argv[3]),on=std::stoi(argv[4]),off=std::stoi(argv[5]),view=std::stoi(argv[6]);if(id<0||id>=9||on<0||on>1000||off<0||off>1000||view<0||view>1)throw std::runtime_error("Invalid interaction capture");require(components.demo(),"Interaction assembly failed");const auto& sw=interactions.switches[id];const auto base=components.pieces[0];require(components.move(0,sw.x-base.x,sw.z-base.z),"Interaction placement failed");for(int i=0;i<on;i++)interactions.step(components);if(off){require(components.move(0,sw.x>56?-4:4,0),"Interaction departure failed");for(int i=0;i<off;i++)interactions.step(components);}const auto target=idleBack.instances[id];camera.x=target.x+31-W/2;camera.y=target.y+17-H/2;camera.move(world,0,0);if(view){camera.x=1900;camera.y=900;}}
  if(trainingCapture){int stage=std::stoi(argv[3]),ticks=std::stoi(argv[4]);if(stage<0||stage>1||ticks<0||ticks>4000)throw std::runtime_error("Invalid Training capture");if(stage){require(training.assemble(),"Training capture assembly");training.step();require(components.move(0,0,-4),"Training capture move");}for(int i=0;i<ticks;i++)training.step();partFocus();}
  if(craneCapture&&!driveCapture&&!birdCapture){int stage=std::stoi(argv[3]);if(stage<0||stage>4)throw std::runtime_error("Invalid crane capture");crane.tutorial=false;auto aim=[&](int id){auto p=cranePixel(components,id);crane.pointer(p[0],p[1]);};auto finish=[&](){require(crane.release(),"Crane fixture release failed");for(int i=0;i<80&&crane.falling>=0;i++)crane.step();};aim(0);if(stage>=1){require(crane.grab(1),"Crane engine fixture");aim(0);}if(stage>=2)finish();if(stage>=3){require(crane.grab(2),"Crane radar fixture");aim(1);finish();}if(stage==4)require(crane.grab(0)&&crane.held==2,"Crane top removal fixture");selectedPart=0;partFocus();}
  if(driveCapture){int stage=std::stoi(argv[3]);if(stage<0||stage>2)throw std::runtime_error("Invalid driving capture stage");crane.tutorial=false;crane.physics=&physics;physics.alignmentAtan=&partMeshes.terrainAtan;components.installMeshes(partMeshes,componentScene);drive.enabled=true;require(training.assemble(),"Driving capture assembly");require(drive.select(0),"Driving capture selection");if(stage){require(drive.destination(3,49),"Driving capture order");for(int tick=0;tick<(stage==1?20:100);tick++){drive.step();crane.step();interactions.step(components);}}selectedPart=0;partFocus();}
  if(alignmentCapture){
   selectedPart=std::stoi(argv[3]);double x=std::stod(argv[4]),z=std::stod(argv[5]);int turn=std::stoi(argv[6]),carry=std::stoi(argv[7]);
   if(selectedPart<0||selectedPart>=7||!std::isfinite(x)||!std::isfinite(z)||x<1||z<1||x>=61||z>=61||turn<0||turn>=16||(carrierCapture?(carry<0||carry>2):(carry!=0&&carry!=1)))throw std::runtime_error("Invalid alignment capture");
   for(int id=0;id<7;id++)if(id!=selectedPart)components.remove(id);auto& p=components.pieces[selectedPart];p.x=int(x);p.z=int(z);p.offsetX=x-p.x;p.offsetZ=z-p.z;p.turn=turn;p.y=(physics.world.height(x,z)-physics.world.parts[selectedPart].bounds[2])/65536.0;
   physics.alignmentAtan=&partMeshes.terrainAtan;physics.align(p.group);components.installMeshes(partMeshes,componentScene);components.updateMeshImages(componentScene);
   if(carrierCapture){crane.physics=&physics;crane.tutorial=false;require(crane.grab(selectedPart),"Carrier capture pickup");for(int tick=0;tick<(carry?12:3);tick++)crane.step();if(carry==2){const double tx=x+.7,tz=z-.5,h=physics.world.height(tx,tz)/65536.0;crane.pointer((tx-tz)*24+(components.dimension-1)*24+48,(tx+tz)*12+234-h*(6*7.9289566e-05*65536));for(int tick=0;tick<12;tick++)crane.step();}components.updateMeshImages(componentScene);}
   else if(carry){crane.physics=&physics;crane.tutorial=false;require(crane.grab(selectedPart),"Alignment capture pickup");crane.x=x;crane.z=z;p.y+=3.2;crane.y=p.y+p.maxY/65536.0-crane.art.minY/65536.0;}
   partFocus();auto pose=components.pose(selectedPart);const auto& sprite=components.artwork.sprites[pose.sprite];int opaque=0,black=0;for(size_t i=0;i<sprite.pixels.size();i++)if(sprite.coverage.empty()?sprite.pixels[i]!=0:sprite.coverage[i]!=0){opaque++;if(!sprite.pixels[i])black++;}
   std::cout<<"{\"pitch\":"<<p.pitch<<",\"attached\":"<<int(crane.attached)<<",\"roll\":"<<p.roll<<",\"turn\":"<<p.turn<<",\"x\":"<<x<<",\"y\":"<<p.y<<",\"z\":"<<z<<",\"held\":"<<crane.held<<",\"camera\":["<<camera.x<<","<<camera.y<<"],\"sprite\":{\"x\":"<<pose.x<<",\"y\":"<<pose.y<<",\"width\":"<<sprite.width<<",\"height\":"<<sprite.height<<",\"opaque\":"<<opaque<<",\"opaqueBlack\":"<<black<<"}}\n";
  }
  if(birdCapture){const int tick=std::stoi(argv[3]),heading=std::stoi(argv[4]);if(tick<0||tick>1000||heading<0||heading>4095)throw std::runtime_error("Invalid bird capture");crane.physics=&physics;crane.tutorial=false;auto p=cranePixel(components,0);crane.pointer(p[0],p[1]);if(argc==6){if(std::stoi(argv[5])!=1)throw std::runtime_error("Invalid bird carry fixture");require(crane.grab(1),"Bird capture pickup");for(int i=0;i<12;i++)crane.step();}bird.install(componentScene);bird.yaw=heading;for(int i=0;i<tick;i++)bird.step();bird.yaw=heading;bird.update(componentScene);const double by=bird.bodyY();camera.x=(crane.x-crane.z)*24+(components.dimension-1)*24+48-W/2;camera.y=(crane.x+crane.z)*12+234-by*(6*7.9289566e-05*65536)-H/2+40;camera.move(world,0,0);std::cout<<std::setprecision(17)<<"{\"frame\":"<<bird.frame<<",\"magnetFrame\":"<<bird.magnetFrame<<",\"root\":["<<crane.x<<","<<crane.y<<","<<crane.z<<"],\"bodyY\":"<<by<<",\"camera\":["<<camera.x<<","<<camera.y<<"]}\n";}
  if(forcefieldCapture){forcefields.install(componentScene);forcefields.enabled=true;forcefields.sync();for(int i=0;i<9;i++)forcefields.step();forcefields.update(componentScene);const auto& sw=interactions.switches[0];const double y=physics.world.height(sw.x,sw.z)/65536.0;camera.x=(sw.x-sw.z)*24+(components.dimension-1)*24+48-W/2;camera.y=(sw.x+sw.z)*12+234-y*(6*7.9289566e-05*65536)-H/2+70;camera.move(world,0,0);}
  if(highlightCapture){const int ref=std::stoi(argv[3]),phase=std::stoi(argv[4]);if((ref<0||ref>18||(ref>=7&&ref<10))||phase< -1||phase>5)throw std::runtime_error("Invalid highlight capture");highlights.enabled=true;training.step();if(phase>=0){training.vm.effect(63,{ref,7},0);highlights.step();for(int tick=0;tick<phase;tick++)highlights.step();}forcefields.install(componentScene);forcefields.enabled=true;forcefields.sync();for(int tick=0;tick<9;tick++)forcefields.step();forcefields.update(componentScene);const auto pose=ref<7?components.pose(ref):idleBack.instances.at(ref-10);const int centerX=ref<7?components.focus(ref)[0]:pose.x+31;camera.x=centerX-W/2;camera.y=pose.y-H/2;camera.move(world,0,0);highlights.update(idleBack,int(camera.x),int(camera.y));std::cout<<"{\"ref\":"<<ref<<",\"phase\":"<<phase<<",\"arrow\":["<<centerX-16<<","<<pose.y-32<<"],\"camera\":["<<camera.x<<","<<camera.y<<"]}\n";}
  if(sidebarCapture&&argc==5){const int message=std::stoi(argv[3]),ticks=std::stoi(argv[4]);if(message<0||message>=int(trainingProgram.text.size())||ticks<0||ticks>200)throw std::runtime_error("Invalid sidebar text capture");narration.sync(message,1,trainingProgram.text[message]);for(int tick=0;tick<ticks;tick++)narration.step();}
  if(textCapture){const int message=std::stoi(argv[3]);if(message< -1||message>=int(trainingProgram.text.size()))throw std::runtime_error("Invalid text capture");training.message=message;}
  if(markerCapture){const int mode=std::stoi(argv[3]),tick=std::stoi(argv[4]);if(mode<0||mode>3||tick<0||tick>100)throw std::runtime_error("Invalid command marker capture");components.installMeshes(partMeshes,componentScene);require(mode==3?components.demo():training.assemble(),"Marker capture assembly");commandMarkers.install(componentScene);commandMarkers.enabled=true;auto point=physics.position(0);if(mode==0){const auto box=physics.box(components.stacks[0].back());point.y=box.center.y+box.half.y+.5;}else{point.x+=4;point.y=physics.world.height(point.x,point.z)/65536.0;}commandMarkers.setCursor(mode==0?0x400f:0x4011,point);if(mode==2)commandMarkers.click();if(mode==3)commandMarkers.setHover(0);for(int i=0;i<tick;i++){commandMarkers.step();commandMarkers.stepFeedback();}commandMarkers.setSelected(2);selectedPart=0;partFocus();commandMarkers.update(componentScene,int(camera.x),int(camera.y));std::cout<<std::setprecision(17)<<"{\"mode\":"<<mode<<",\"tick\":"<<tick<<",\"point\":["<<point.x<<","<<point.y<<","<<point.z<<"],\"camera\":["<<camera.x<<","<<camera.y<<"],\"model\":"<<commandMarkers.cursorModel()<<",\"color\":"<<commandMarkers.cursorColor()<<",\"ringCount\":"<<commandMarkers.ringCount<<",\"selection\":["<<components.focus(2)[0]-16<<","<<components.pose(2).y-32<<"]}\n";}
  if(automated&&!smoke&&!capture&&!craneInputTest&&!trainingAudioCallbackTest)throw std::runtime_error("Usage: tanktics-world [--tank-test | --training-test | --crane-test | --alignment-test | --components-test | --water-test | --scenery-test | --inspect-at X Y | --self-test | --smoke | --capture FILE.bmp | --capture-scene FILE.bmp | --capture-water FILE.bmp REGION TICK | --capture-scenery FILE.bmp TYPE TICK | --capture-at FILE.bmp X Y TICK | --capture-idle FILE.bmp X Y TICK | --capture-components FILE.bmp ID DX DZ TURN TICK | --capture-assembly FILE.bmp TICK | --capture-interaction FILE.bmp SWITCH ON_TICKS OFF_TICKS VIEW]");
  if(!host)require(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());
  int width=1280,height=960;SDL_Rect usable{};if(SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(),&usable)){const double scale=std::min({2.0,(usable.w-64)/double(W),(usable.h-64)/double(H)});width=std::max(W,int(W*scale));height=std::max(H,int(H*scale));}
  if(capture){width=W;height=H;}
  if(!host)window=SDL_CreateWindow("Tanktics - Training 1 tank pieces, terrain and scenery preview",width,height,SDL_WINDOW_RESIZABLE|((smoke||capture||craneInputTest||trainingAudioCallbackTest)?SDL_WINDOW_HIDDEN:0));require(window,SDL_GetError());
  require(SDL_GetWindowSize(window,&width,&height),SDL_GetError());
  if(!host)renderer=SDL_CreateRenderer(window,nullptr);require(renderer,SDL_GetError());
  require(SDL_SetRenderLogicalPresentation(renderer,W,H,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());
  texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);require(texture,SDL_GetError());
  require(SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST),SDL_GetError());
  if(craneInputTest){if(physicsInputTest){crane.physics=&physics;physics.alignmentAtan=&partMeshes.terrainAtan;components.installMeshes(partMeshes,componentScene);}bird.install(componentScene);if(trainingInputTest)trainingViewportInputTests(window,renderer,drive,componentScene);else if(driveInputTest)driveInputTests(window,renderer,drive,componentScene);else craneInputTests(window,renderer,crane);birdInputTests(window,renderer,bird,componentScene);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return 0;}
  if(craneMode&&!automated){bird.install(componentScene);commandMarkers.install(componentScene);commandMarkers.enabled=drive.enabled;combat.install(componentScene,world.palette);}
  if(tutorial&&!automated){forcefields.install(componentScene);forcefields.enabled=true;highlights.enabled=true;}
  WorldSoundPolicy soundPolicy;drive.response=[&](int group,int event){tankAudio.request(group,event);};
  auto soundPoint=[&](){const double difference=(camera.x+(camera.left+camera.right)/2-((components.dimension-1)*24+48))/24;double sum=(camera.y+(camera.top+camera.bottom)/2-234)/12,x=0,z=0,y=0;for(int iteration=0;iteration<4;iteration++){x=std::clamp((sum+difference)/2,0.0,61.999);z=std::clamp((sum-difference)/2,0.0,61.999);y=physics.world.height(x,z)/65536.0;sum=(camera.y+(camera.top+camera.bottom)/2-234+y*(6*7.9289566e-05*65536))/12;}return std::array<double,3>{x,y,z};};
  if((!automated||trainingAudioCallbackTest)&&audio.open()){
   if(host)audio.setVolume(host->fxVolume);
   auto emitSound=[&](const WorldSoundEvent& event,float gain){const auto* clip=audio.clip(event.bank,event.sample);if(!clip)return;const auto listener=soundPoint();const auto voice=soundPolicy.request(event,listener[0],listener[2],clip->rate);const auto& mix=voice.mix;if(mix.volume>0)audio.play(event.bank,event.sample,gain*mix.volume/127.0f,mix.pan,voice.rate,mix.distance);};auto sound=[emitSound](const WorldSoundEvent& event){emitSound(event,1.0f);};
   crane.sound=physics.sound=interactions.sound=training.sound=combat.sound=sound;birdAudio.sound=[emitSound](const WorldSoundEvent& event){emitSound(event,BirdAudio::mixGain);};training.soundPoint=soundPoint;interactions.soundHeight=[&](double x,double z){return physics.world.height(x,z)/65536.0;};
   for(const auto& obstacle:physics.world.obstacles)if(obstacle.kind==2)for(int axis=0;axis<3;axis++)interactions.gateSoundPoints.at(obstacle.gate)[axis]=obstacle.position[axis]/65536.0;
   std::cout<<"Gameplay audio: "<<audio.clipCount()<<" original clips; SDL "<<SDL_GetCurrentAudioDriver()<<"; FX "<<audio.volume()<<"%"<<std::endl;
  }
  if(trainingAudioCallbackTest){require(audio.ready(),"Training callback device unavailable");const auto listener=soundPoint();worldSound(birdAudio.sound,0,7,listener[0],listener[1],listener[2]);require(audio.playing()>0,"Bird callback failed after sound setup scope");audio.reset();worldSound(training.sound,4,18,listener[0],listener[1],listener[2]);require(audio.playing()>0,"Training callback failed after sound setup scope");audio.reset();narration.typing();require(audio.responsePlaying(),"Typing callback failed after sound setup scope");audio.close();SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();std::cout<<"Training sound callback lifetime checks passed\n";return 0;}
  if(host&&host->verifyOpening)trainingOpeningTests(training,drive,forcefields,bird,componentScene);
  const bool sharedCarrier=tutorial&&!automated&&!capture;TrainingCarrierAdapter carrierControls(world,physics,crane,bird,drive,combat,commandMarkers);CarrierDeviceInput carrierDevice;GamepadCarrierInput gamepad;std::unique_ptr<CarrierRelativeMouse> carrierMouse;GameplayOutcome outcome;bool trainingPaused=false,captureEnabled=false;double activeTime=0;GameplayPausePanel pausePanel;if(host)pausePanel.sound=host->pauseSound;CarrierRenderMotion renderMotion;MarkerRenderMotion markerRenderMotion;const bool initialSmoothMotion=host&&host->smoothMotion,initialWidescreen=host&&host->widescreen;uint64_t pauseSettingTicks=0;
  if(sharedCarrier){carrierControls.initialize();carrierMouse=std::make_unique<CarrierRelativeMouse>(window);captureEnabled=training.control;carrierMouse->pause(!captureEnabled);}
  bool debugHud=!tutorial;
  bool running=true;GameplayFramePacing framePacing(!automated,host?renderer:nullptr);const Uint64 started=SDL_GetTicksNS();Uint64 previous=started;int frames=0;Uint64 simulationTick=0;bool skipNarration=false,skipToPlay=false;int lastCameraMode=-1,lastCameraObject=-1;int messageTop=camera.bottom;float mouseX=-1,mouseY=-1;bool mousePresent=false;
  while(running){if(host&&host->mediaTick)host->mediaTick();
   const int viewTop=gameplayUi?(debugHud?102:8):102,viewLeft=camera.left,viewRight=camera.right;
   applyTankGroupColors(drive);components.updateMeshImages(componentScene);
   SDL_Event event;while(SDL_PollEvent(&event)){if(sharedCarrier)GamepadCarrierInput::observe(event);if(sharedCarrier&&training.winner<0&&gamepad.remap(event,window,trainingPaused,training.control&&training.winner<0,!training.control&&training.winner<0,drive,pausePanel.confirmMainMenu))continue;if(host&&host->displayEvent(event)){carrierDevice.discard();renderMotion.reset();markerRenderMotion.reset();continue;}if(sharedCarrier){if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST||event.type==SDL_EVENT_WINDOW_FOCUS_GAINED){carrierDevice.discard();carrierControls.discard();renderMotion.reset();markerRenderMotion.reset();}if(training.winner<0){const auto pauseAction=pausePanel.handle(renderer,event,trainingPaused);if(pauseAction!=GameplayPausePanel::None){if(pauseAction==GameplayPausePanel::ToggleSmoothMotion){host->toggleSmoothMotion();renderMotion.reset();markerRenderMotion.reset();continue;}if(pauseAction==GameplayPausePanel::ToggleFullscreen){host->toggleFullscreen();continue;}if((pauseAction==GameplayPausePanel::ToggleWidescreen||pauseAction==GameplayPausePanel::Toggle1610)){host->toggleWidescreen(pauseAction==GameplayPausePanel::Toggle1610);gameplayView.aspect(world,camera,renderer,texture,host->widescreen,host->wide1610);carrierDevice.discard();carrierControls.discard();renderMotion.reset();markerRenderMotion.reset();continue;}if(pauseAction==GameplayPausePanel::MainMenu)running=false;else{trainingPaused=!trainingPaused;if(trainingPaused)pausePanel.opened();carrierDevice.discard();carrierControls.discard();carrierMouse->pause(trainingPaused||!training.control);captureEnabled=!trainingPaused&&training.control;audio.reset();activeTime=0;renderMotion.reset();markerRenderMotion.reset();}continue;}}if(trainingPaused&&event.type!=SDL_EVENT_QUIT&&!(event.type==SDL_EVENT_KEY_DOWN&&event.key.key==SDLK_ESCAPE))continue;if(gameplayUi&&!trainingPaused&&training.winner<0&&GameplayView::toggleKey(event)){gameplayView.toggle(world,camera,crane,bird,physics);carrierDevice.followCamera=true;renderMotion.reset();markerRenderMotion.reset();continue;}const bool focused=(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)!=0;if(!trainingPaused&&focused&&training.control&&training.winner<0){const auto groupInput=TankGroupInput::key(event);if(groupInput.action!=TankGroupInput::None){drive.groupAction(groupInput);continue;}if(gameplayUi&&gameplayView.sidebarVisible&&event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.button==SDL_BUTTON_LEFT&&event.button.windowID==SDL_GetWindowID(window)){const int swatch=sidebar.swatchEvent(renderer,event);if(swatch>=0){drive.groupAction({TankGroupInput::Recall,swatch});continue;}}if(event.type==SDL_EVENT_MOUSE_MOTION)carrierDevice.motion(event);if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&event.button.windowID==SDL_GetWindowID(window)){if(event.button.button==SDL_BUTTON_RIGHT)crane.queueMagnet();if(event.button.button==SDL_BUTTON_LEFT)carrierControls.click(((SDL_GetModState()&SDL_KMOD_CTRL)!=0||gamepad.control()),(SDL_GetModState()&SDL_KMOD_SHIFT)!=0||gamepad.shift());}}}if(tutorial&&training.winner>=0){if(event.type==SDL_EVENT_QUIT){running=false;if(host)host->quitRequested=true;}else{const auto action=outcome.handle(event,outcome.music.finished());if(action!=GameplayOutcome::None){if(host)host->retryRequested=action==GameplayOutcome::Retry;running=false;}}continue;}components.updateMeshImages(componentScene);if(!sharedCarrier&&craneMode&&craneMouseEvent(crane,renderer,event,camera.x,camera.y,messageTop,mouseX,mouseY,mousePresent,viewLeft,gameplayUi?viewTop:-1,viewRight)&&crane.held>=0)selectedPart=crane.held;if(!sharedCarrier&&craneMode&&treeCombatMouseEvent(combat,event,((SDL_GetModState()&SDL_KMOD_CTRL)!=0||gamepad.control()),camera.x,camera.y,messageTop,mouseX,mouseY,viewLeft,viewTop,viewRight))commandMarkers.click();if(!sharedCarrier&&craneMode&&!(SDL_GetModState()&SDL_KMOD_CTRL)&&driveMouseEvent(drive,event,camera.x,camera.y,messageTop,mouseX,mouseY,viewLeft,viewTop,viewRight)&&drive.selected>=0){selectedPart=components.stacks[drive.selected].front();commandMarkers.click();}if(event.type==SDL_EVENT_WINDOW_MOUSE_LEAVE||event.type==SDL_EVENT_WINDOW_FOCUS_LOST)mousePresent=false;if(event.type==SDL_EVENT_QUIT){running=false;if(host)host->quitRequested=true;}if(event.type==SDL_EVENT_KEY_DOWN){if(host&&trainingInspectionKey(event.key.key,event.key.mod))continue;if(!sharedCarrier&&event.key.key==SDLK_ESCAPE)running=false;if(event.key.key==SDLK_F1&&!event.key.repeat)debugHud=!debugHud;if(sharedCarrier&&CarrierControls::factoryReturnKey(event.key.key)){if(!event.key.repeat&&training.control&&carrierControls.returnFactory(crane)){renderMotion.reset();markerRenderMotion.reset();carrierControls.contextKnown=false;}continue;}if(!sharedCarrier&&event.key.key==SDLK_HOME&&!event.key.repeat)camera.reset(world);if(event.key.key==SDLK_T&&!event.key.repeat){selectedPart=(selectedPart+1)%7;partFocus();}if(event.key.key==SDLK_R&&!event.key.repeat){tankAudio.reset();typingAudio.reset();narration.reset();skipToPlay=false;soundPolicy={};drive.reset();combat.reset();crane.reset();bird.reset();birdAudio.reset();forcefields.clear();highlights.reset();commandMarkers.reset();if(tutorial)training.reset();else{components.reset();interactions.reset();}partFocus();}if(event.key.key==SDLK_G&&!event.key.repeat){tankAudio.reset();typingAudio.reset();narration.reset();skipToPlay=false;soundPolicy={};drive.reset();combat.reset();crane.reset();bird.reset();birdAudio.reset();forcefields.clear();highlights.reset();commandMarkers.reset();if(tutorial)require(training.assemble(),"Training assembly failed");else{if(tankTest)require(training.assemble(),"Tank fixture assembly failed");else require(components.demo(),"Demo assembly failed");interactions.reset();}selectedPart=0;partFocus();}if(!tutorial&&event.key.key==SDLK_P&&!event.key.repeat){tankAudio.reset();typingAudio.reset();narration.reset();skipToPlay=false;soundPolicy={};drive.reset();combat.reset();crane.reset();bird.reset();birdAudio.reset();forcefields.clear();highlights.reset();commandMarkers.reset();require(components.demo(),"Gate demo assembly failed");interactions.reset();const auto& sw=interactions.switches[8];const auto base=components.pieces[0];require(components.move(0,sw.x-base.x,sw.z-base.z),"Gate demo placement failed");selectedPart=0;camera.x=1900;camera.y=900;}if((!tutorial||training.editable(selectedPart))&&(event.key.key==SDLK_Q||event.key.key==SDLK_E))components.turn(selectedPart,event.key.key==SDLK_Q?-1:1);if(event.key.key==SDLK_F&&!event.key.repeat&&(!tutorial||training.editable(selectedPart))){if(tutorial)training.stack(selectedPart);else components.stack(selectedPart);}if(event.key.key==SDLK_U&&!event.key.repeat&&components.pieces[selectedPart].active&&(!tutorial||training.editable(selectedPart)))components.unstack(selectedPart);if(event.key.key==SDLK_SPACE&&!event.key.repeat)skipNarration=true;if(trainingSkipEvent(event,tutorial))skipToPlay=true;if(event.key.mod&SDL_KMOD_SHIFT){int dx=event.key.key==SDLK_RIGHT?1:event.key.key==SDLK_LEFT?-1:0,dz=event.key.key==SDLK_DOWN?1:event.key.key==SDLK_UP?-1:0;if((dx||dz)&&(!tutorial||training.editable(selectedPart))){if(crane.physics)physics.move(selectedPart,dx,dz);else components.move(selectedPart,dx,dz);partFocus();}}if(event.key.key==SDLK_N&&!event.key.repeat){waterFocus(world,water,camera,focus);focus=(focus+1)%int(water.focus.size());}if(event.key.key==SDLK_I&&!event.key.repeat){std::vector<SceneryInstance> targets=idleBack.instances;for(const auto& o:idleFront.instances)if(size_t(o.sprite)>=scenery.sprites.size())targets.push_back(o);const auto& o=targets.at(idleView%targets.size());const auto& sprite=o.sprite==interactions.backGreen?interactions.artwork.sprites[0]:idleFront.sprites[o.sprite];camera.x=o.x+sprite.width/2-W/2;camera.y=o.y+sprite.height/2-H/2;camera.move(world,0,0);idleView++;}if(event.key.key==SDLK_B&&!event.key.repeat){sceneryFocus(world,scenery,camera,sceneryView);sceneryView=(sceneryView+1)%int(scenery.sprites.size());}}}
   if(trainingPaused||!training.control)gamepad.resetFlight();const Uint64 now=SDL_GetTicksNS();const double rawDt=std::min((now-previous)/1000000000.0,0.1),dt=sharedCarrier?pausePanel.elapsed(rawDt,trainingPaused):rawDt;previous=now;const Uint64 sceneTime=sharedCarrier?pausePanel.milliseconds():(now-started)/1000000;
   if(sharedCarrier&&!trainingPaused)activeTime+=dt;if(!capture&&!trainingPaused&&!(tutorial&&training.winner>=0)){const Uint64 target=sharedCarrier?simulationTick+Uint64(activeTime/.049):(now-started)/49000000;while(simulationTick<target&&(!tutorial||training.winner<0)){soundPolicy.step();const auto before=host&&host->smoothMotion?CarrierRenderMotion::capture(camera,crane,&physics):CarrierRenderMotion::Pose{};const auto markerBefore=host&&host->smoothMotion?MarkerRenderMotion::capture(commandMarkers,MarkerRenderMotion::targetKey(carrierControls.context)):MarkerRenderMotion::Pose{};if(tutorial){training.step(skipNarration?2:0);if(skipToPlay){const int advanced=training.skipCutscene();narration.reset();audio.stopResponse();skipToPlay=false;if(advanced){lastCameraMode=-1;lastCameraObject=-1;}}else{if(skipNarration)narration.finish();narration.step();}skipNarration=false;}else interactions.step(components);if(sharedCarrier){const bool focused=(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)!=0;carrierControls.carrierSpeedMode=focused&&training.control?((SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_V]||gamepad.fast())?2:SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_C]?1:0):0;carrierControls.carrierDirection=focused&&training.control?CarrierControls::keyboardDirections(SDL_GetKeyboardState(nullptr)):0;if(carrierControls.carrierDirection)carrierDevice.followCamera=true;if(focused&&training.control)gamepad.steer(carrierControls);else carrierControls.analogActive=false;carrierControls.beforeActors(carrierDevice,focused&&training.control);if(focused&&carrierDevice.followCamera&&training.cameraMode==1)carrierControls.follow(camera);}if(craneMode){for(int id=0;id<7;id++){const auto pose=components.pose(id);const auto& sprite=components.artwork.sprites.at(pose.sprite);physics.angularVisible[id]=pose.x+sprite.width>camera.x&&pose.x<camera.x+W&&pose.y+sprite.height>camera.y+viewTop&&pose.y<camera.y+messageTop;}forcefields.sync();forcefields.step();highlights.step();if(sharedCarrier){crane.prepareMagnet();drive.step();crane.stepPhysical(bird.yaw,!training.control);crane.step(true);}else{drive.step();crane.step();}combat.step();bird.step();birdAudio.step();commandMarkers.step();if(sharedCarrier){carrierControls.update(((SDL_GetModState()&SDL_KMOD_CTRL)!=0||gamepad.control()));carrierControls.stepHoverIdentity();}commandMarkers.stepFeedback();const auto listener=soundPoint();tankAudio.step(listener[0],listener[2]);}if(host&&host->smoothMotion){renderMotion.tick(before,CarrierRenderMotion::capture(camera,crane,&physics));markerRenderMotion.tick(markerBefore,MarkerRenderMotion::capture(commandMarkers,MarkerRenderMotion::targetKey(carrierControls.context)));}simulationTick++;if(sharedCarrier)activeTime=std::max(0.0,activeTime-.049);}}
   if(sharedCarrier&&!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS))gamepad.resetFlight();
   if(tutorial&&training.winner>=0&&host)host->winner=training.winner;
   if(tutorial&&(lastCameraMode!=training.cameraMode||lastCameraObject!=training.cameraObject)){
    lastCameraMode=training.cameraMode;lastCameraObject=training.cameraObject;std::array<int,2> target{int(camera.x)+W/2,int(camera.y)+H/2};
    if(training.cameraMode==1){if(sharedCarrier)carrierDevice.followCamera=true;else target=components.focus(selectedPart);}
    if(training.cameraMode==2){int ref=training.cameraObject;if(ref<7)target=components.focus(ref);else if(ref>=10){const auto& o=idleBack.instances.at(ref-10);target={o.x+31,o.y+17};}else if(ref==7||ref==8){const auto& f=interactions.leaves.at((ref-7)*2).frames[0];target={f.x+50,f.y+50};}}
    if(training.cameraMode==3){int x=training.cameraX,z=training.cameraZ;double y=components.ground.at(x*components.dimension+z)/65536.0;target={int((x-z)*24+1536),int((x+z)*12+234-y*(6*7.9289566e-05*65536))};}
    if(!sharedCarrier||training.cameraMode!=1){camera.x=target[0]-(camera.left+camera.right)/2;camera.y=target[1]-(camera.top+camera.bottom)/2;camera.move(world,0,0);}
   }
   if(sharedCarrier){const bool enabled=!trainingPaused&&training.control&&training.winner<0;if(enabled!=captureEnabled){carrierDevice.discard();carrierControls.discard();carrierMouse->pause(!enabled);captureEnabled=enabled;}if(!enabled&&!trainingPaused){if(tankticsControllerLastInput)SDL_HideCursor();else SDL_ShowCursor();}}
   if(!trainingPaused&&(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)&&!(SDL_GetModState()&SDL_KMOD_SHIFT)){const bool* keys=SDL_GetKeyboardState(nullptr);if(!sharedCarrier)camera.pan(world,keys,SDL_GetModState(),dt,240,true);}
   components.updateMeshImages(componentScene);
   if(!sharedCarrier&&craneMode&&!capture){if(mousePresent&&mouseX>=viewLeft&&mouseX<viewRight&&mouseY>=(gameplayUi?viewTop:(crane.physics?102:90))&&mouseY<messageTop)crane.pointer(mouseX+camera.x,mouseY+camera.y);else if(crane.held<0)crane.visible=false;}
   components.updateMeshImages(componentScene);
    int hoveredTree=-1;
    if(!sharedCarrier&&craneMode&&!capture){int hover=-1,mode=-1;ContactVector point{};const bool ctrl=((SDL_GetModState()&SDL_KMOD_CTRL)!=0||gamepad.control());if(drive.enabled&&mousePresent&&mouseX>=viewLeft&&mouseX<viewRight&&mouseY>=viewTop&&mouseY<messageTop){if(ctrl){hoveredTree=combat.pick(mouseX+camera.x,mouseY+camera.y);if(hoveredTree>=0){point=combat.position(hoveredTree);point.y+=2;mode=0x4012;}}else if(drive.controls()){const int id=crane.pick(mouseX+camera.x,mouseY+camera.y);if(id>=0&&drive.stats(components.pieces[id].group).ready){hover=id;mode=0x400f;point=physics.position(components.stacks[components.pieces[id].group].front());const int top=components.stacks[components.pieces[id].group].back();const auto box=physics.box(top);point.y=box.center.y+box.half.y+.5;}else if(id<0&&drive.selected>=0&&drive.stats(drive.selected).active){double x=0,z=0;if(drive.terrain(mouseX+camera.x,mouseY+camera.y,x,z)){point={x,physics.world.height(x,z)/65536.0,z};mode=0x4011;}}}}commandMarkers.setHover(hover);commandMarkers.setCursor(mode,point);int radar=-1;if(drive.selected>=0&&drive.stats(drive.selected).ready)for(int id:components.stacks[drive.selected])if(components.pieces[id].kind==3)radar=id;commandMarkers.setSelected(radar,drive.selectionStyle(drive.selected));}
   if(sharedCarrier){std::vector<std::array<int,2>> radars;for(int group:drive.selectedGroups())radars.push_back({drive.stats(group).radar,drive.selectionStyle(group)});commandMarkers.setSelectedMany(radars);}
   forcefields.sync();forcefields.update(componentScene);bird.update(componentScene);const bool smoothMarkers=host&&host->smoothMotion&&sharedCarrier&&!trainingPaused&&training.control&&training.winner<0;const auto drawCursor=smoothMarkers?markerRenderMotion.motion(commandMarkers,activeTime/.049):commandMarkers.cursorMotion;commandMarkers.update(componentScene,int(camera.x),int(camera.y),smoothMarkers?&drawCursor:nullptr);
   if(!capture)tankAudio.pump(trainingPaused||(tutorial&&training.winner>=0));
   const bool smooth=host&&host->smoothMotion&&sharedCarrier&&!trainingPaused&&training.control&&training.winner<0;const double alpha=activeTime/.049;const Camera viewCamera=smooth?renderMotion.view(camera,crane,alpha):camera;
   if(tutorial&&outcome.begin(training.winner,0,0,host?host->fxVolume:75)){if(host&&host->outcomeStarted)host->outcomeStarted();audio.reset();tankAudio.responses.clear();if(carrierMouse)carrierMouse->pause(true);}
   void* pixels=nullptr;int pitch=0;require(SDL_LockTexture(texture,nullptr,&pixels,&pitch),SDL_GetError());frame(world,viewCamera,pixels,pitch);waterFrame(water,world.palette,int(viewCamera.x),int(viewCamera.y),capture?captureTick:int(sceneTime/33),pixels,pitch);{const auto shadowPoint=smooth?renderMotion.position(camera,crane,alpha):ContactVector{crane.x,crane.y,crane.z};bird.shadow(world.palette,shadowPoint.x,shadowPoint.z,int(viewCamera.x),int(viewCamera.y),pixels,pitch);}if(showIdle){if(!capture||interactionCapture||trainingCapture||craneCapture||alignmentCapture||highlightCapture||markerCapture||sidebarCapture){auto extra=craneMode?(bird.enabled?bird.instances():crane.instances()):std::vector<std::pair<double,SceneryInstance>>{};auto flames=combat.instances();extra.insert(extra.end(),flames.begin(),flames.end());auto shields=forcefields.instances();extra.insert(extra.end(),shields.begin(),shields.end());auto cursors=smoothMarkers?markerRenderMotion.instances(commandMarkers,activeTime/.049):commandMarkers.instances();extra.insert(extra.end(),cursors.begin(),cursors.end());componentScene.instances=components.instances(extra);interactions.visuals(componentScene,idleBack,idleBlink);}sceneryFrame(switchBlinkFrame(capture?Uint64(captureTick)*33:sceneTime)?idleBlink:idleBack,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch);if(showComponents){if(capture&&!interactionCapture&&!trainingCapture&&!craneCapture&&!alignmentCapture&&!highlightCapture&&!markerCapture&&!sidebarCapture)componentScene.instances=components.instances();{const auto displayInstances=smooth?renderMotion.instances(componentScene,camera,bird,alpha):std::vector<SceneryInstance>{};ComponentShadowUnderlay shadows(physics,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch,[&](int id){return smooth&&renderMotion.matches(camera,crane)?renderMotion.bodyPosition(components,id,alpha):physics.position(id);},[&](int id){return crane.attached&&crane.held>=0&&components.pieces[id].group==components.pieces[crane.held].group?crane.yaw:componentShadowYaw(physics,id);});auto gridShadows=gridSceneryShadows(physics.world,gridScenery,scenery.instances,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch);sceneryFrame(componentScene,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch,smooth?&displayInstances:nullptr,[&](const SceneryInstance& instance){shadows.draw(instance);gridShadows.draw(instance);});}}else sceneryFrame(idleFront,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch);}else if(showScenery)sceneryFrame(scenery,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch);{const auto displaySelection=smooth?renderMotion.selectionInstances(commandMarkers.selection,camera,bird,commandMarkers.selected,alpha,&commandMarkers.selectionOwners):std::vector<SceneryInstance>{};sceneryFrame(commandMarkers.selection,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch,smooth?&displaySelection:nullptr);}highlights.update(switchBlinkFrame(capture?Uint64(captureTick)*33:sceneTime)?idleBlink:idleBack,int(viewCamera.x),int(viewCamera.y));sceneryFrame(highlights.artwork,world.palette,int(viewCamera.x),int(viewCamera.y),pixels,pitch);if(gameplayUi){if(gameplayView.sidebarVisible){SidebarReadouts health;health.carriedHealth=crane.carriedHealth();health.controlGroup=drive.controlGroups.recalled;sidebar.draw(world.palette,pixels,pitch,health);const auto view=minimapViewPoint(drive,viewCamera);const auto groups=drive.selectedGroups();minimap.draw(world.palette,view[0],view[1],minimapTankMarkers(physics,drive.data,0,drive.selected,simulationTick,[&](int group){return drive.controlGroups.group(group);},&groups),pixels,pitch);sidebar.minimapTrim(world.palette,pixels,pitch);}else sidebar.drawFrame(world.palette,pixels,pitch,false);}if(gameplayUi){gameplayHud.draw(uint32_t(training.vm.clock),0,world.palette,pixels,pitch,W,H);if(sharedCarrier&&!carrierControls.hoverIdentityText.empty())gameplayHud.text(carrierControls.hoverIdentityText,180,420,world.palette,pixels,pitch,W,H);}if(textCapture&&training.message>=0&&training.message<int(trainingProgram.text.size()))trainingFont.draw(trainingProgram.text[training.message],world.palette,pixels,pitch,W,H,argc==5?size_t(std::stoul(argv[4])):std::string::npos);else if(tutorial||sidebarCapture){narration.refreshControls(tankticsControllerLastInput);trainingFont.draw(narration.text,world.palette,pixels,pitch,W,H,narration.visible(),gameplayUi&&gameplayView.sidebarVisible?170:10);}if(tutorial){outcome.advance(SDL_GetTicks());outcome.draw(world.palette,pixels,pitch,0,W,H,&gameplayHud);}SDL_UnlockTexture(texture);
    require(SDL_SetRenderDrawColor(renderer,0,0,0,255),SDL_GetError());require(SDL_RenderClear(renderer),SDL_GetError());require(SDL_RenderTexture(renderer,texture,nullptr,nullptr),SDL_GetError());
    if(!sharedCarrier&&hoveredTree>=0){const auto& tree=scenery.instances[hoveredTree];const auto& sprite=scenery.sprites[tree.sprite];const bool ready=drive.controls()&&drive.selected>=0&&combat.flameWeapon(drive.selected)>=0;SDL_Rect clip{viewLeft,viewTop,viewRight-viewLeft,messageTop-viewTop};SDL_SetRenderClipRect(renderer,&clip);SDL_SetRenderDrawColor(renderer,ready?255:170,ready?215:170,ready?50:170,255);SDL_FRect outline{float(tree.x-camera.x-2),float(tree.y-camera.y-2),float(sprite.width+4),float(sprite.height+4)};SDL_RenderRect(renderer,&outline);SDL_RenderDebugText(renderer,std::max(float(viewLeft+2),outline.x),std::max(float(viewTop+2),outline.y-11),ready?"CTRL + CLICK TREE":"SELECT FLAME TANK");SDL_SetRenderClipRect(renderer,nullptr);}
   if((!capture||trainingCapture||craneCapture)&&(!tutorial||debugHud)&&!flamethrowerDemo){SDL_FRect strip{0,0,640,craneMode?(crane.physics?102.0f:90.0f):66.0f};SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderFillRect(renderer,&strip);SDL_SetRenderDrawColor(renderer,255,255,255,255);SDL_RenderDebugText(renderer,8,4,tutorial?"Training script test - temporary inspection movement":tankTest||driveCapture?"Tank driving test - tutorial progression bypassed":craneTest||craneCapture?"Crane grabbing test - tutorial progression bypassed":"Switch/gate inspection - tutorial progression bypassed");SDL_RenderDebugText(renderer,8,16,"WASD/arrows: camera  I: props  B: trees  N: water  Home: start  Esc: quit");SDL_RenderDebugText(renderer,8,28,"T: piece  Shift+arrows: move  Q/E: turn  F: stack  U: split  R: reset  G: build");const auto& p=components.pieces[selectedPart];const char* names[]={"tracks","engine","weapon","radar"};char label[100];std::snprintf(label,sizeof(label),"Selected %d/7: %s  grid X%d Z%d  group: %zu parts",selectedPart+1,names[p.kind],p.x,p.z,components.stacks[p.group].size());SDL_RenderDebugText(renderer,8,40,label);std::snprintf(label,sizeof(label),"P: reset + timed gate demo  Switches on: %d/9  Gate1: %d/18",int(std::count_if(interactions.switches.begin(),interactions.switches.end(),[](const auto& sw){return sw.on;})),interactions.gates[0].position);if(tutorial)std::snprintf(label,sizeof(label),"Space: next line  Enter: skip scene  Gate1:%d/18 Gate2:%d/18  Control:%s%s",interactions.gates[0].position,interactions.gates[1].position,training.control?"on":"off",training.editable(selectedPart)?"":" [protected/removed]");SDL_RenderDebugText(renderer,8,52,label);if(craneMode){SDL_RenderDebugText(renderer,8,64,drive.enabled?"Left-click: select tank / destination  Right-click: grab/drop":"Right-click: grab/drop top part  Mouse: carry  WASD: pan");SDL_RenderDebugText(renderer,8,76,(drive.enabled&&crane.held<0?drive.status:crane.status).c_str());if(crane.physics){char contactLabel[120];std::snprintf(contactLabel,sizeof(contactLabel),"Contacts:%d  Submerged:%d  %s",physics.contacts,physics.submergedCount(),physics.status.c_str());SDL_RenderDebugText(renderer,8,88,contactLabel);}}
   }
   if(flamethrowerDemo){SDL_FRect strip{0,0,640,102};SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderFillRect(renderer,&strip);SDL_SetRenderDrawColor(renderer,255,255,255,255);SDL_RenderDebugText(renderer,8,8,"FLAMETHROWER DEMO - switch lessons bypassed for this launch only");SDL_RenderDebugText(renderer,8,24,"Tank selected. Hold Ctrl over a tree; click when target is outlined.");SDL_RenderDebugText(renderer,8,40,"Watch the flame and burning tree. Esc returns to main menu.");SDL_RenderDebugText(renderer,8,60,combat.status.c_str());char label[100];std::snprintf(label,sizeof(label),"Shots: %d   Hits: %d   Target tree: %d",combat.shots,combat.hits,combat.target);SDL_RenderDebugText(renderer,8,76,label);}
   if(capture){SDL_Surface* surface=SDL_RenderReadPixels(renderer,nullptr);require(surface,SDL_GetError());const bool saved=SDL_SaveBMP(surface,argv[2]);SDL_DestroySurface(surface);require(saved,SDL_GetError());running=false;}
   if(trainingPaused)pausePanel.draw(renderer,host&&host->smoothMotion,host&&host->widescreen,host&&host->wide1610,host&&host->fullscreen);
   framePacing.wait();require(SDL_RenderPresent(renderer),SDL_GetError());frames++;
   if(host&&host->verifyOpening){auto key=[&](SDL_Keycode k){SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.windowID=SDL_GetWindowID(window);e.key.key=k;require(SDL_PushEvent(&e),SDL_GetError());};if(frames==1)key(SDLK_P);if(frames==2){require(trainingPaused&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible()&&pausePanel.art&&pausePanel.art->cursorTexture&&pausePanel.art->previousCursor>=0,"Training P pause releases capture and renders the original software cursor");key(SDLK_P);}if(frames==3){require(!trainingPaused&&SDL_GetWindowRelativeMouseMode(window)==training.control,"Training P resume restores control-appropriate capture");key(SDLK_ESCAPE);}if(frames==4){require(trainingPaused,"Training Esc opens the shared pause panel");key(SDLK_ESCAPE);}if(frames==5){require(!trainingPaused,"Training Esc resumes the shared pause panel");key(SDLK_ESCAPE);}if(frames==6){require(trainingPaused,"Training Main Menu action requires paused state");pauseSettingTicks=simulationTick;key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);}if(frames==7){require(trainingPaused&&host->smoothMotion!=initialSmoothMotion&&simulationTick==pauseSettingTicks,"Training smoothing setting toggles while gameplay stays paused");key(SDLK_RETURN);}if(frames==8){require(trainingPaused&&host->smoothMotion==initialSmoothMotion&&simulationTick==pauseSettingTicks,"Training smoothing setting toggles back without advancing gameplay");key(SDLK_DOWN);key(SDLK_RETURN);}if(frames==9){require(trainingPaused&&host->widescreen!=initialWidescreen&&W==GameplayViewport::width(host->widescreen,host->wide1610)&&camera.right==W-8&&simulationTick==pauseSettingTicks,"Training aspect toggle resizes the world while keeping gameplay paused");gameplayPausePointerTests(window,renderer);key(SDLK_RETURN);}if(frames==10){require(trainingPaused&&host->widescreen==initialWidescreen&&W==GameplayViewport::width(initialWidescreen,host->wide1610)&&simulationTick==pauseSettingTicks,"Training aspect ratio restores without advancing gameplay");key(SDLK_UP);key(SDLK_UP);key(SDLK_RETURN);}if(frames==11){require(trainingPaused&&pausePanel.confirmMainMenu&&pausePanel.art&&pausePanel.art->previousConfirm&&simulationTick==pauseSettingTicks,"Training confirmation renders and keeps simulation paused");key(SDLK_N);}if(frames==12){require(trainingPaused&&!pausePanel.confirmMainMenu&&simulationTick==pauseSettingTicks,"Training N returns to paused options");key(SDLK_RETURN);}if(frames==13){require(pausePanel.confirmMainMenu,"Training reopened confirmation requires Y");key(SDLK_Y);}if(frames>14)throw std::runtime_error("Training shared pause menu exit failed");}
   if(smoke&&frames==3){std::cout<<"World window/streaming-texture smoke passed; "<<width<<" x "<<height<<"\n";running=false;}
   // Interactive presentation is paced before present; automated gates run freely.
  }
  carrierMouse.reset();audio.close();SDL_DestroyTexture(texture);if(!host){SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();}return 0;
 }catch(const std::exception& e){audio.close();std::cerr<<e.what()<<'\n';if(host)host->error=e.what();else if(!automated)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Tanktics terrain preview",e.what(),window);SDL_DestroyTexture(texture);if(!host){SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();}return 1;}
}

int playTrainingScene(TrainingSceneHost& host){
 host.quitRequested=false;host.error.clear();char name[]="tanktics";char* args[]={name,nullptr};return worldMain(1,args,&host);
}
int playLevelPreview(TrainingSceneHost& host,const std::string& level,bool test){return levelPreview(host,level,test);}
int trainingSceneSelfTest(bool seekingOnly){char name[]="tanktics",all[]="--self-test",seeking[]="--seeking-self-test";char* args[]={name,seekingOnly?seeking:all,nullptr};return worldMain(2,args);}
int trainingSceneCombatTest(){char name[]="tanktics",mode[]="--tree-combat-test";char* args[]={name,mode,nullptr};return worldMain(2,args);}
int trainingSceneWeapon18Test(){try{require(SDL_Init(0),SDL_GetError());levelWeapon18Tests();levelNativeGuidedLaunchTests();levelNativeGuidedBirthTests();levelNativeIndependentForcePhaseTests();levelNativeIndependentLinearForceTests();levelNativeIndependentPhysicalPoseTests();levelNativeIndependentTerrainContactTests();levelNativeTerrainResponseTests();levelNativeIndependentBoundaryContactTests();levelNativeIndependentSceneryContactTests();levelGuidedAreaReadinessTests();levelNativeTerrainHeightOnlyTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneStoneAge5OutcomeTest(){try{require(SDL_Init(0),SDL_GetError());sourceStoneAge5OutcomeTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneStoneAge5PairedCombatTest(){try{require(SDL_Init(0),SDL_GetError());sourceStoneAge5MixedFriendlyFireTests();levelNativeLooseAreaImpulseTests();sourceStoneAge5BoulderRetirementTests(-8);sourceStoneAge5BoulderRetirementTests(-4);sourceStoneAge5BoulderRetirementTests(-5);sourceStoneAge5BoulderRetirementTests(-6);sourceStoneAge5BoulderRetirementTests(-3);sourceStoneAge5BoulderRetirementTests();sourceStoneAge5BoulderRetirementTests(17);sourceStoneAge5PairedCombatTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneStoneAge6MissionTest(){try{require(SDL_Init(0),SDL_GetError());sourceNativeWaypointArrivalTests();sourceNativeGroupedOrderTests();sourceNativeDelayOrderTests();sourceStoneAge6StructureBlastTests();sourceStoneAge6MissionTests();sourceStoneAge6ReinforcementTests();sourceStoneAge6OutcomeTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneStoneAge5MissionTest(){try{require(SDL_Init(0),SDL_GetError());sourceStoneAge5PatrolTests();sourceStoneAge5MissionStartupTests();sourceStoneAge5ReinforcementTests();sourceStoneAge5PairedCombatTests();sourceStoneAge5OutcomeTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneStoneAge4CombatTest(){try{require(SDL_Init(0),SDL_GetError());{World scoreWorld=load();nativeScoreAwardTests(loadGameplayHud(),scoreWorld.palette);}levelNativeComponentPacketDamageTests();levelNativeComponentDeathPresentationTests();sourcePlayableNativeComponentDeathTests();sourceStoneAge4GuidedCombatTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneStoneAge3MissionTest(){try{require(SDL_Init(0),SDL_GetError());sourceStoneAge4MissionTests();sourceStoneAge4FailureTests();sourceStoneAge3CourseTests();sourceStoneAge3MissionTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTraining4CourseTest(){try{require(SDL_Init(0),SDL_GetError());sourceTraining4MissionOpeningTests(true);SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneStoneAge2CourseTest(){try{require(SDL_Init(0),SDL_GetError());sourceStoneAge2CourseTests();sourceStoneAge2MissionTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneCannonLaunchTest(){try{require(SDL_Init(0),SDL_GetError());levelNativeEnergyTerrainTests();levelNativeRadialFragmentGroundTests();sourcePlayablePassiveFlameTests();levelNativeWeaponYawTests();levelNativeGraphicAnimationPhaseTests();sourcePlayableBlackSheepReleaseTests();levelNativeSheepCarryTests();sourcePlayableCarriedCollisionOwnershipTests();sourceCapturedLethalBurnTests();sourceStoneAge5GuidedPlayerCrashTests();sourcePlayableCarriedHealthInputTests();sourcePlayableSheepCollapseTests(true);sourcePlayableSheepCollapseTests(true,true);sourcePlayableSheepCollapseTests(true,false,true);sourcePlayableResourceDeathTests(true,false);sourcePlayableResourceDeathTests(true,true);sourcePlayableNativeComponentDeathTests(0);sourcePlayableNativeComponentDeathTests(1);sourcePlayableStoneShotDeathTests();sourceStickyWeaponFiringTests();nativeBallisticProjectileLaunchTests();sourceStoneAge5MissionStartupTests();sourceStoneAge5WeaponReadinessTests();sourceStoneAge5PairedCombatTests();levelWeapon3Tests();levelWeapon18Tests();levelWeapon21Tests();sourcePlayableCannonTerrainTests();sourceNativeCannonNormalFlightTests();sourceNativeCannonNormalConstructionTests();levelNativeGuidedBirthTests();sourcePlayableCannonMuzzleTests();sourcePlayableCatapultTrailTests();levelWeapon16Tests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneCommonCleanupTest(){try{require(SDL_Init(0),SDL_GetError());nativeActorSpatialCacheTests();levelNativeCarrierCommonOwnerTests();levelNativeDeviceCommonTests();levelNativeCommonFlagCoverageTests();levelNativeCommonReleaseTests();levelNativeIndependentResourceRetirementTests();levelNativeTankRetirementTests();sourceNativeNamedRetirementTests();sourceNativeProtectionCommonTests();sourceNativeProtectionReleaseTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneShieldTest(){try{require(SDL_Init(0),SDL_GetError());levelShieldChromeTests();levelShieldHitPulseTests();levelMagnetRenderHandoffTests();levelShieldPowerupTests();levelPowerupTests();levelLiquidDamageTests();levelNativeComponentMaintenanceClockTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneBoulderSlopeTest(){try{require(SDL_Init(0),SDL_GetError());if(const char* scope=SDL_getenv("TANKTICS_BOULDER_CASE")){if(std::string(scope)=="native-center"){sourceNormalBoulderStackDropTests(false,true);SDL_Quit();return 0;}require(std::string(scope)=="incline","Unsupported boulder case");sourceNormalBoulderStackDropTests(true);SDL_Quit();return 0;}sourceNormalBoulderStackDropTests(true);levelAdjacentRockTests();sourceNormalBoulderStackDropTests();sourceFlatBoulderDropTests();levelNativeTerrainResponseTests();levelNativeIndependentTerrainContactTests();levelPlayableLooseTerrainTests();levelSheepSlopeModeTests();levelBoulderRecyclingTests();sourcePlayableNamedRetirementTests();sourceBodyRetirementOrderTests();sourceNamedBoulderRetirementTests();levelBoulderSlopeTests();levelBoulderGroundRollingTests();levelBoulderStackTests();levelNativeLiquidDripSceneryTests();levelNativeIndependentSceneryContactTests();levelTreeEnvelopeComparisonTests();levelLooseTreePickupTests();levelReceiverCarryGeometryTests();levelReceiverBoulderContactTests();levelBoulderBoundarySeekingTests();levelBoulderEdgeCaptureTests();levelBoulderEdgeTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneSceneryTest(){try{require(SDL_Init(0),SDL_GetError());sourceTraining1CourseTests();playableFlamethrowerSetupTests();levelBurningVisualTests();sourceGridSceneryTests();levelSceneryBurningTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneMotorStartTest(){try{require(SDL_Init(0),SDL_GetError());sourceEnemyTankSkidRouteTests();sourceNativeTankSkidTests();sourceFriendlyReinforcementLandingTests();nativeActorTransformClockTests();sourceStackCapacityTests();sourcePlayableMotorStartTests();sourceWaypointReservationTests();sourceNativeMoveAudioTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneMudGraphicTest(){try{require(SDL_Init(0),SDL_GetError());sourcePlayableReinforcementMotorTests();sourcePlayableMotorLevelContextsTests();sourcePlayableMotorEffectsTests();sourceNativePolygonWorldPlacementTests();sourceNativePolygonGeometryTests();sourceNativePolygonSceneryTests();sourceNativeFactorySurfaceTests();sourceNativePowerupDeliveryTests();sourceNativeTransientLiquidReadTests();sourcePlayableNativeComponentDeathTests();sourceNativeFinalComponentCloudTests();sourceNativeComponentCloudTests();sourceNativeHeatPresentationTests();levelNativeGraphicAnimationPhaseTests();sourcePlayableLavaSmokeTests();sourcePlayableLiquidEntryTests();sourceTrainingMudGraphicTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneRetirementTest(){try{require(SDL_Init(0),SDL_GetError());gameplayCrashCaptureTests();sourceStoneAge1ReinforcementRetirementTests();sourceTrainingRetirementTests();sourceFriendlyScriptedRemovalTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTraining4PickupTest(){try{require(SDL_Init(0),SDL_GetError());sourceTraining4PickupTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneAmbientProfileTest(){try{require(SDL_Init(0),SDL_GetError());sourcePlayableAmbientProfileTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTraining8CourseTest(){try{require(SDL_Init(0),SDL_GetError());sourceTraining8VictoryTests();sourceTraining8MissionTests();sourceTrainingDefenseBirdLossTests(31,11);SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTraining7CourseTest(){try{require(SDL_Init(0),SDL_GetError());sourceTraining7MissionTests();sourceTraining7VictoryTests();sourceTrainingDefenseBirdLossTests(30,10);SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTraining6CourseTest(){try{require(SDL_Init(0),SDL_GetError());sourceTraining6MissionTests();sourceTraining6VictoryTests();sourceTrainingDefenseBirdLossTests(29,7);SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTraining5CatapultTest(){try{require(SDL_Init(0),SDL_GetError());sourceTraining5MissionTests(true);SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTraining5CourseTest(){try{require(SDL_Init(0),SDL_GetError());missionControlFlowTests();sourceNativeAttackDestinationTests();sourceTraining5ReinforcementRouteTests();sourceTraining5MissionTests();sourceTraining5MissionFailureTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneCargoTest(){try{require(SDL_Init(0),SDL_GetError());sourceNormalCrateApproachTests();sourceSelectedTerrainCursorTests();sourceSceneryMoveAdmissionTests();sourcePlayerDestinationTests();sourcePlayableFactoryIntakeFrameTests();sourceTraining3RankedPlateDriveTests();sourcePlayableMagnetElectricalTests();sourceNativeReceiverDestructionPressureTests();sourcePlayableReceiverDestructionFrameTests();sourceNativeFactoryDestructionPressureTests();sourcePlayableFactoryDestructionFrameTests();sourcePlayableStructureGroundFrameTests();sourcePlayableStructureBurstFrameTests();sourceNativeCargoRouteTests();sourcePlayableBoulderLiquidHitTests(true);levelNativeComponentRemovalTests();sourcePlayableDetachedComponentPublicationTests();sourceNativeGateContactNodeTests();sourceNativeStoneFlameFrameTests();sourceNativeFactoryCargoFlightPlanTests();sourcePlayableFlameMuzzleFrameTests();sourcePlayableFlameContactFrameTests();sourcePlayableBurnSparkFrameTests();sourcePlayableLavaRootReadinessTests();sourcePlayableLavaRootFrameTests();sourcePlayableLiquidGroundImpactTests();sourcePlayableSceneryFireFrameTests();sourcePlayableSceneryFadeReadinessTests();sourcePlayableSceneryFadeFrameTests();sourcePlayableLiquidRingTests(true);sourceNormalLiquidCarryEligibilityTests();sourceTransmitterNormalRootTests();sourceTransmitterNativePrefixTests();sourceTransmitterContactTailTests();sourceTransmitterSquashContactTests();sourceTransmitterRetirementTests();sourceTransmitterCommonOwnerTests();sourceTransmitterPhysicalMotionTests();sourceTransmitterCollectionTests();sourceTransmitterRouteTests();sourceSheepConversionTests();sourceLiquidFeedbackFrameTests();training2SimulationFoundationTests();tankCargoTests();nativeCommandQueueTests();levelCargoTests();sourceCargoReleaseOwnerTests();sourceNativeFollowCommandTests();sourceTransmitterTransitionTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingScenePowerupTest(){try{require(SDL_Init(0),SDL_GetError());sourceColdPowerupImmersionTests();sourcePlayablePowerupImmersionTests();sourcePlayableFactoryDelayRingTests();sourceNormalPowerupFactoryPairTests();sourceNormalPowerupRootViewTests();sourcePlayableGeneratedPowerupGraphicTests();sourcePlayableTimedPowerupFrameTests();sourcePlayablePowerupSlopeTests(true);sourcePlayablePowerupSlopeTests();sourcePlayablePowerupAnimationTests();sourcePlayableFactoryPowerupDisposalTests();sourceNativePowerupReceiverPairTests();sourceNativePowerupPhysicalVisitTests();levelNativeBodyConstructorDynamicsTests();sourceNativePowerupPrivateLifetimeTests();sourceNativePowerupClassTests();levelNativeResourcePairSequenceTests();sourceNativePowerupRetirementTests();levelNativePowerupMagnetTests();levelNativeCarrierAttachmentTests();levelNativeCarrierReleaseTests();sourcePowerupLiveContactNodeTests();sourceStoneAge1RepairCancelPowerupTests();sourceNativePowerupCraneMomentumTests();sourceNativePowerupCraneCaptureTests();sourceNativePowerupGenericPairTests();sourceNativePowerupSceneryTests();sourceNativePowerupPoseWriterTests();sourceNativePowerupForceWriterTests();sourceNativePowerupRootPreparationTests();sourceNativePowerupLiquidModeTests();sourceNativePowerupLiquidRootTests();sourceNativePowerupLiquidShadowTests();levelNativeGuidedBirthTests();levelNativeLiquidRootCallbackTests();levelNativeLiquidShadowTransitionTests();sourceNativePowerupGroundBoundaryTests();levelNativeIndependentTerrainContactTests();levelNativeIndependentBoundaryContactTests();levelNativeIndependentRootMotionChecks();levelNativeIndependentLinearForceTests();levelNativeIndependentForcePhaseTests();levelNativeIndependentPhysicalPoseTests();levelNativeIndependentSceneryContactTests();sourceNativeArmedPowerupContactTests();sourceNativePowerupCrushTests();missionControlFlowTests();sourceTraining4FoundationTests();sourceTraining4PredicateTests();sourceTraining4MissionOpeningTests();sourceBodyRetirementOrderTests();levelPowerupTests();levelTankRankTests();levelScenePowerupTests();levelTimedPowerupTests();training3MissionAdapterTests();training3RadarFailureTests();training3CourseTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneCannonApproachTest(){try{require(SDL_Init(0),SDL_GetError());sourceNativeCannonPlayerApproachTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneCannonFactoryTest(){try{require(SDL_Init(0),SDL_GetError());sourceFactoryLooseDropTests();sourceStickyProjectileAttachmentTests();sourceNativeCannonFactoryTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTankResponseTest(){try{require(SDL_Init(0),SDL_GetError());sourceNativeCannonAuthoredBattleTests();levelNativeTankResponseBackendTests();levelPlayableTankResponseTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneFactoryFeedbackTest(){try{require(SDL_Init(0),SDL_GetError());sourceNativeFactoryRecoveryTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneWeapon9Test(){try{require(SDL_Init(0),SDL_GetError());levelTankDelayLifecycleTests();levelNativeRadarRemovalTests();sourcePlayableTankDelayFrameTests();playableIceBlasterCheckTests(false,0);playableIceBlasterCheckTests();playableIceBlasterCheckTests(true);sourceNativeWeapon9CoverageTests();sourceNativeWeapon9RecoveryTests();sourceNativeWeapon9FiringTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
void sourceMachineGunCadenceTests(){
 auto level=std::make_unique<LoadedLevel>("L:12");auto owner=std::make_unique<LevelSimulation>(*level,true);auto& sim=*owner;auto& c=level->components;sim.initializePlayableLevelEffects();WorldAudio audio;require(audio.open(),"Machine-gun cadence opens normal audio");audio.setVolume(0);Camera camera;camera.reset(level->world);SourceSceneAudio scene(sim,camera,audio);sim.physics.sound=[&](const auto& e){scene.play(e);};require(scene.bindConstructorAudio(*sim.nativeResources),"Machine-gun cadence binds constructor cues");SourceMissionSystems mission(sim,sourcePlayableMissionProfile(12));mission.audio.point=[&](){return sourceMissionSoundPoint(sim,camera);};mission.dialogueInput();mission.skipCutscene();sim.physicalInput();sim.step();int shooter=-1,target=-1,gun=-1;for(const auto& a:sim.activation.assemblies)if(a.owner==0&&sim.actorReady(a.group))for(int id:c.stacks[a.group])if(c.pieces[id].kind==2&&c.pieces[id].variant==34){shooter=a.group;gun=id;}for(const auto& a:sim.activation.assemblies)if(a.owner==0&&sim.actorReady(a.group)&&a.group!=shooter){target=a.group;break;}require(shooter>=0&&gun>=0&&target>=0,"Untouched Industrial1 supplies actual friendly Machine Gun34 and second starting tank");const int radar=tankComposition(c,sim.drive.data,target).radar;require(radar>=0&&mission.nativeCombat->request(shooter,radar,true),"Normal native queue accepts original forced-friendly attack");std::vector<WorldActorLedger::Handle> seen;std::vector<int> frames;int peak=0;
 for(int tick=0;tick<160;tick++){sim.advanceRoutes(2048,0);sim.step();sim.render();int live=0;for(const auto& shot:sim.combat->shots)if(shot.active&&NativePhysicalLinks::same(shot.emitter,sim.actorOwners.body(gun))){++live;if(std::none_of(seen.begin(),seen.end(),[&](const auto& h){return NativePhysicalLinks::same(h,shot.actor);})){seen.push_back(shot.actor);frames.push_back(tick);std::cout<<"TKT-117 Machine Gun34 ordinary burst frame="<<tick<<" type="<<shot.payload.type<<" drawn="<<shot.drawnPoseKnown<<" velocity="<<shot.nativeBody.velocity[0]<<","<<shot.nativeBody.velocity[1]<<","<<shot.nativeBody.velocity[2]<<" remaining="<<sim.combat->attacks[gun].clock.remaining<<std::endl;}}peak=std::max(peak,live);}std::cout<<"TKT-117 actual Industrial1 Machine Gun34 burst shots="<<frames.size()<<" peakLive="<<peak<<" intervals=";for(size_t i=1;i<frames.size();i++)std::cout<<frames[i]-frames[i-1]<<",";std::cout<<std::endl;require(!frames.empty(),"Actual native actor scheduling produces continuous Machine Gun34 fire");
}
void sourceFuture1CombatTests(){
 int checks=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};auto level=std::make_unique<LoadedLevel>("L:18");auto owner=std::make_unique<LevelSimulation>(*level,true);auto& sim=*owner;sim.initializePlayableLevelEffects();
 WorldAudio audio;check(audio.open(),"Future1 firing uses real normal audio");audio.setVolume(0);Camera camera;camera.reset(level->world);SourceSceneAudio scene(sim,camera,audio);sim.physics.sound=[&](const auto& event){scene.play(event);};check(scene.bindConstructorAudio(*sim.nativeResources),"Future firing binds actual constructor owners");
 SourceMissionSystems mission(sim,sourcePlayableMissionProfile(18));mission.audio.point=[&](){return sourceMissionSoundPoint(sim,camera);};mission.dialogueInput();mission.skipCutscene();sim.physicalInput();auto& c=level->components;auto& context=*sim.nativeResources;
 const int victimGroup=mission.actors.tankGroup(6),target=sim.combat->targetMember(victimGroup);check(target>=0,"Future firing targets a real authored opposing component");
 // Controlled template construction exercises the genuine authored inventory;
 // this does not claim the player has naturally earned the rank-five cavalry.
 for(const auto spec:std::array<std::array<int,2>,4>{{{{0,64}},{{2,68}},{{11,54}},{{12,50}}}}){
  const int group=sim.constructTankTemplate(spec[0],0);check(group>=0,"Future firing constructs an actual original template");sim.refresh();auto snapshot=sourceNavigationSnapshot(sim,&mission);snapshot.grid.reservations=sim.navigationReservations.grid.reservations;check(snapshot.completeCurrent(),"Future firing placement resolves actual current actors");bool placed=false;for(int x=8;x<116&&!placed;x+=4)for(int z=8;z<116&&!placed;z+=4)if(sourcePlayerDestinationQuery(sim,snapshot.grid,group,x+.5,z+.5)){const int root=c.stacks[group].front();const double y=(sim.physics.world.height(x+.5,z+.5)-sim.physics.world.parts[root].bounds[2])/65536.0;sim.physics.translate(group,ContactVector{x+.5,y,z+.5}-sim.physics.position(root));placed=true;}check(placed,"Authored Future terrain supplies a legal controlled firing position");sim.refresh();sim.step();int gun=-1;for(int id:c.stacks[group])if(c.pieces[id].kind==2&&c.pieces[id].variant==spec[1]){gun=id;break;}check(gun>=0&&sim.combat->weaponReady(spec[1]),"Original Future template retains its real weapon handler");
  const int fired=sim.combat->fired,effects=context.transients.count;check(sim.combat->emit(gun,target)&&sim.combat->fired>fired,"Ordinary Future/borrowed weapon emission reaches its installed source handler");sim.step();sim.render();int emitted=0;
  for(const auto& shot:sim.combat->shots)if(shot.active&&NativePhysicalLinks::same(shot.emitter,sim.actorOwners.body(gun))){++emitted;std::cout<<"Future1 firing weapon="<<spec[1]<<" type="<<shot.payload.type<<" native="<<shot.nativeBody.known<<" model="<<shot.nativeBody.model<<" drawn="<<shot.drawnPoseKnown<<std::endl;const bool graphical=shot.nativeBody.known?shot.nativeBody.model>=0:sim.combat->data.types[shot.payload.type].mesh>=0;if(graphical){check(shot.drawnPoseKnown,"Future graphical shot reaches actual ordinary scene presentation");const auto& image=level->scene.sprites.at(shot.drawnPose.sprite);check(image.width>0&&image.height>0&&std::any_of(image.coverage.begin(),image.coverage.end(),[](auto value){return value!=0;}),"Future shot artwork contains genuine covered pixels");}else check(context.transients.count>effects,"Original graphic-free Future emission retains its source effects");}
  check(emitted>0,"Actual Future emission publishes a live projectile owner");for(int tick=0;tick<12;tick++){sim.advanceRoutes(2048,0);sim.step();sim.render();}
 }
 std::cout<<checks<<" actual Future1 authored-template emission drawing and normal-flight checks passed\n";
}
int trainingSceneMedieval1StartupTest(){try{require(SDL_Init(0),SDL_GetError());medievalWeaponModelCatalogueTests();if(const char* scope=SDL_getenv("TANKTICS_STARTUP_LEVEL")){if(std::string(scope)=="patrol-regression"){sourceFactoryRimRoutingTests();sourceNativeGroupedOrderTests();sourceNativeDelayOrderTests();sourceSelectedTerrainCursorTests();sourceSceneryMoveAdmissionTests();sourcePlayerDestinationTests();sourceNativeWaypointArrivalTests();SDL_Quit();return 0;}if(std::string(scope)=="native-shore-integration"){sourceNativeShorelineIntegrationTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-093-native"){sourceStartingPatrolTests(true);SDL_Quit();return 0;}if(std::string(scope)=="TKT-093"){sourceStartingPatrolTests();SDL_Quit();return 0;}if(std::string(scope)=="physical-root-mutation"){sourcePhysicalRootSlotMutationTests();SDL_Quit();return 0;}if(std::string(scope)=="physical-root-order"){sourcePhysicalRootOrderReadinessTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-133"){sourceSquashDepthQueueTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-132-prerequisite"){training2MissionRuntimeTests(false,true,true);SDL_Quit();return 0;}if(std::string(scope)=="TKT-132"){training2MissionRuntimeTests(false,true);SDL_Quit();return 0;}if(std::string(scope)=="TKT-130-native"){sourceUntouchedBoulderDropTests(false,true);SDL_Quit();return 0;}if(std::string(scope)=="TKT-130-registration"){sourceUntouchedBoulderDropTests(true);SDL_Quit();return 0;}if(std::string(scope)=="TKT-130"){sourceUntouchedBoulderDropTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-121"){sourceNormalBoulderStackDropTests(true);SDL_Quit();return 0;}if(std::string(scope)=="TKT-119"){sourceBoulderCanopyTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-118"){sourceBoulderTreeRestTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-116"){sourceProtectedHoverNameTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-117"){sourceDirectWeaponSpreadTests(34);sourceMachineGunCadenceTests();sourceDirectWeaponSpreadTests(52);SDL_Quit();return 0;}if(std::string(scope)=="TKT-114"){sourceSceneryMoveAdmissionTests();sourceSelectedTerrainCursorTests();sourcePlayerDestinationTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-113"){sourceIndustrialProjectileDrawingTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-127"){sourceFutureContactReaderTests();SDL_Quit();return 0;}if(std::string(scope)=="L:20"){sourceFuture3WeaponTests();SDL_Quit();return 0;}if(std::string(scope)=="L:19"){sourceFuture2MissionTests();sourceFuture2OutcomeTests();sourceFuture2StartupTests();SDL_Quit();return 0;}if(std::string(scope)=="L:18"){sourceFuture1CombatTests();sourceFuture1OutcomeTests();sourceFuture1MissionTests();SDL_Quit();return 0;}if(std::string(scope)=="TKT-111"){sourceIndustrial5MagnetReuseTests();sourcePlayableBlackSheepReleaseTests();SDL_Quit();return 0;}if(std::string(scope)=="L:17"){std::cout<<"Focused original L17 startup/weapon59; full retained regression not selected\n";sourceIndustrial6MissionTests();sourceIndustrial6OutcomeTests();SDL_Quit();return 0;}if(std::string(scope)=="L:16"){std::cout<<"Focused original L16 startup/weapon52 only; full retained regression not selected\n";sourceIndustrial5MissionTests();sourceIndustrial5OutcomeTests();SDL_Quit();return 0;}if(std::string(scope)=="L:15"){std::cout<<"Focused original L15 startup and outcomes only; full retained regression not selected\n";sourceIndustrial4MissionTests();sourceIndustrial4OutcomeTests();SDL_Quit();return 0;}if(std::string(scope)=="L:14"){std::cout<<"Focused original L14 startup and outcomes only; full retained regression not selected\n";sourceIndustrial3MissionTests();sourceIndustrial3OutcomeTests();SDL_Quit();return 0;}if(std::string(scope)=="L:13"){std::cout<<"Focused original L13 startup and outcomes only; full retained regression not selected\n";sourceIndustrial2MissionTests();sourceIndustrial2OutcomeTests();SDL_Quit();return 0;}if(std::string(scope)=="L:12"){std::cout<<"Focused original L12 startup and outcomes only; full retained regression not selected\n";sourceIndustrial1PowerupContactTests();sourceIndustrial1MissionTests();sourceIndustrial1OutcomeTests();SDL_Quit();return 0;}if(std::string(scope)=="L:11"){std::cout<<"Focused L11 startup/weapon checks only; full Medieval regression not selected\n";sourceMedieval6RenderStartupTests();sourceMedieval6MissionTests();sourceMedieval6OutcomeTests();SDL_Quit();return 0;}require(std::string(scope)=="L:10","Unsupported focused startup test level");std::cout<<"Focused L10 startup/weapon checks only; full Medieval regression not selected\n";sourceMedieval5MissionTests();sourceMedieval5OutcomeTests();SDL_Quit();return 0;}sourceMissionCleanupTests();sourceMedieval1StartupTests();sourceMedieval1MissionTests();sourceMedieval1OutcomeTests();sourceMedieval2MissionTests();sourceMedieval2OutcomeTests();sourceMedieval3MissionTests();sourceMedieval3OutcomeTests();sourceMedieval4MissionTests();sourceMedieval4OutcomeTests();sourceMedieval5MissionTests();sourceMedieval5OutcomeTests();sourceMedieval6RenderStartupTests();sourceMedieval6MissionTests();sourceMedieval6OutcomeTests();sourceIndustrial1PowerupContactTests();sourceIndustrial1MissionTests();sourceIndustrial1OutcomeTests();sourceIndustrial2MissionTests();sourceIndustrial2OutcomeTests();sourceIndustrial3MissionTests();sourceIndustrial3OutcomeTests();sourceIndustrial4MissionTests();sourceIndustrial4OutcomeTests();sourceIndustrial5MagnetReuseTests();sourceIndustrial5MissionTests();sourceIndustrial5OutcomeTests();sourceIndustrial6MissionTests();sourceIndustrial6OutcomeTests();sourceIndustrialProjectileDrawingTests();sourceFuture1CombatTests();sourceFuture1OutcomeTests();sourceFuture1MissionTests();sourceFuture2MissionTests();sourceFuture2OutcomeTests();sourceFuture2StartupTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneDifficultyTest(){try{require(SDL_Init(0),SDL_GetError());levelNativeDifficultyTests();sharedRuntimeBodyConstructionTests();levelHealthLifecycleTests();levelNativeSidebarDisplayTests();sourcePlayableReinforcementMotorTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneDeploymentTargetTest(){try{require(SDL_Init(0),SDL_GetError());sourcePlayableTankGraphicHealthTests();sourceNativeGuidedNormalReadinessTests();sourcePlayableReinforcementMotorTests();sourcePlayableMotorEffectsTests();sourceNativeWeaponTargetExportTests();sourceAttackTargetTests();sourceNativePointAttackTests();levelNativeGuidedBirthTests();levelTankTargetingTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneCommandQueueTest(){try{require(SDL_Init(0),SDL_GetError());sourcePlayableSheepGooTests();levelTankTargetingTests();sourceShoreClearanceTests();levelTraining3FoundationTests();levelCargoTests();levelScenePowerupTests();levelMissionScoreTests();levelMagnetRenderHandoffTests();levelEmptyCraneBoundarySlideTests();levelCannonImpactSmokeTests();levelProjectileTreeTests();levelSheepLandingRecoveryTests();levelSheepParentPainTests();levelSheepPainTests();levelSheepPlacementTests();levelTimedPowerupTests();levelPowerupTests();levelTankRankTests();sourceFactoryRimRoutingTests();sourceSheepConversionTests();sourcePointApproachTests();levelProjectileOwnershipTests();levelSourceCombatTests();levelContactFireTests();levelIgnitionTests();levelSceneryBurningTests();levelBurningVisualTests();levelWeapon4Tests();levelWeapon19SchedulerTests();levelCrushEffectTests();levelMudPerformanceTests();levelWeapon20EffectTests();levelWeapon20CombatTests();levelNativeAreaDamageTests();levelNativeSwitchGeometryTests();levelNativeResourceGeometryTests();levelNativeTransmitterGeometryTests();levelNativeReceiverAreaDamageTests();levelNativeReceiverGeometryTests();levelNativeFactoryGeometryTests();levelNativeActorGeometryTests();levelSheepShotDeathTests();levelWeapon18Tests();levelWeapon21Tests();levelWeapon64Tests();levelWeapon27Tests();levelWeapon3Tests();levelWeapon16Tests();levelDeviceShadowTests();levelResourceShadowTests();levelCratePowerupShadowTests();levelTankControlGroupTests();sourceCommandFrameQueueTests();sourceNativePointAttackTests();sourceNativeCombatTests();sourceNativeWeaponResetTests();sourceWaypointReservationTests();sourceScriptAttackPacketTests();sourceScriptMovePacketTests();sourceSingleTankCompletionTests();sourceNativeMoveAudioTests();sourceNativeGroupAttackTests();sourceStationaryTankTests();sourceStackCapacityTests();sourcePlayerDestinationTests();levelActorRecoveryTests();sourceFullMissionTests();sourceStoneAge2CourseTests();sourceStoneAge2MissionTests();sourceStoneAge4MissionTests();sourceStoneAge4FailureTests();sourceStoneAge3CourseTests();sourceStoneAge3MissionTests();training2FriendlyAutofireTests();training2MissionRuntimeTests(true);SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneBoatNavigationTest(){try{require(SDL_Init(0),SDL_GetError());
 //Keep large fixture frames out of this dispatcher. The volatile call target
 //prevents whole-suite inlining while retaining the exact existing order.
 using Test=void(*)();static const Test tests[]={
  levelBoulderGroundRollingTests,
  levelBoulderStackTests,
  levelBoulderEdgeTests,
  levelNativeActorCachedPoseTests,
  levelNativeCarrierTransformClockTests,
  levelNativeCarrierAppliedPoseTests,
  levelNativeCarrierContactCacheTests,
  levelNativeStackSettlementTests,
  levelNativeMemberTranslationTests,
  levelNativePoseAndDripOrderTests,
  levelNativeMotionModeRefreshTests,
  levelNativeTurretControllerTests,
  levelNativeBodyProjectionTests,
  levelNativeLiquidShadowTransitionTests,
  levelNativeActorLiquidResidueClockTests,
  levelNativeActorBurnClockTests,
  levelNativeLiquidRootCallbackTests,
  levelNativeLiquidMaterialContactTests,
  levelNativeLiquidDripStateTests,
  levelNativeIndependentLiquidStateTests,
  levelNativeIndependentLiquidPresentationTests,
  levelNativeSheepDestinationCellTests,
  levelNativeIndependentCommonTests,
  levelNativeCommonDamageAdmissionTests,
  levelNativeIndependentContactTailTests,
  levelNativeLiquidDripBoundaryResponseTests,
  levelNativeIndependentBoundaryContactTests,
  levelNativeIndependentTerrainContactTests,
  levelNativeTerrainResponseTests,
  levelNativeIndependentRootMotionTests,
  levelNativeIndependentForcePhaseTests,
  levelNativeIndependentAngularMotionTests,
  levelNativeIndependentLinearForceTests,
  levelNativeIndependentMotionModeTests,
  levelNativeIndependentPhysicalPoseTests,
  nativeTankResponsePolicyTests,
  levelNativeTankResponseBackendTests,
  levelNativeRadarRemovalTests,
  levelNativeMagnetStartupTests,
  levelNativePowerupMagnetTests,
  levelNativeMagnetNewSelectionTests,
  levelNativeMagnetCachedSelectionTests,
  levelNativeMagnetCandidateTests,
  levelNativeMagnetSelectionTests,
  levelNativeTreadmillReleaseTests,
  levelNativeComponentPairRoutingTests,
  levelNativeComponentPacketDamageTests,
  levelNativeComponentDeathPresentationTests,
  levelNativeRegisteredResourceDamageTests,
  levelNativeGraphicPoolTests,
  levelNativeLoadedGraphicStartupTests,
  levelNativeSceneryGraphicStartupTests,
  levelNativePackedGraphicClockTests,
  levelNativeModelGraphicCatalogTests,
  levelNativeGraphicAnimationPhaseTests,
  nativeSpriteGraphicCatalogTests,
  levelNativeGraphicClockOwnershipTests,
  levelNativeConstructorAudioTests,
  levelNativeSheepGraphicOwnerTests,
  levelNativeMotionGraphicOwnerTests,
  levelNativeActorSpriteViewTests,
  levelNativeDeviceGraphicOwnerTests,
  levelNativeReceiverTransitionTests,
  levelNativeTransmitterTransitionTests,
  levelNativeReceiverRotationTests,
  levelNativeWeaponGraphicOwnerTests,
  levelNativeWeaponFiringClockTests,
  levelNativeWeaponTargetReferenceTests,
  levelNativeWeaponAimArithmeticTests,
  levelNativeWeaponYawTests,
  levelNativeSharedTransientConstructorTests,
  levelNativeFactoryAudioPointTests,
  levelNativePickupRestoreTests,
  levelNativeBodyCommonOrderTests,
  levelNativeActorFeedbackTests,
  levelNativeResourceClassTests,
  levelNativeSheepTreadmillTests,
  levelNativeFactoryRegionTests,
  levelNativeSheepCarryTests,
  levelNativeSheepGroundTests,
  levelNativeSheepPanicMotionTests,
  levelNativeSheepColorStateTests,
  levelNativeResourceStartupTests,
  levelNativeResourceVisualTests,
  levelNativeOriginalSheepPrivateTests,
  levelNativeOriginalBoulderPrivateTests,
  levelNativeParentedComponentCrushTests,
  levelNativeBoulderTankDamageTests,
  levelNativeResourceTankRoutingTests,
  levelNativePartResourceRoutingTests,
  levelNativeResourceContactPassTests,
  levelNativeIndependentSceneryContactTests,
  levelNativeResourcePairSequenceTests,
  levelNativeResourceBodyHandoffTests,
  levelNativeRadarActorClockTests,
  levelNativeComponentMaintenanceClockTests,
  levelNativeRecursiveSnapshotTests,
  levelNativeGeneratedBodyConstructorTests,
  levelSeparatedBodyGroupStorageTests,
  levelNativeLoadedTankPhysicalStartupTests,
  levelNativeLoadedRadarPresentationTests,
  levelNativeLoadedTankOwnershipTests,
  levelNativeLoadedTankRegistrationTests,
  levelNativeMagnetCaptureCallerTests,
  levelNativeCarrierReleaseTests,
  levelNativeCarriedPoseTests,
  levelNativeCarrierAttachmentTests,
  levelNativeComponentRemovalTests,
  levelNativeComponentDetachmentTests,
  levelNativeContactAssemblyDispatcherTests,
  levelNativeWrapperConstructionTests,
  levelNativeRadarContinuationTests,
  levelNativePlayerTankRosterTests,
  levelNativeAttachmentRegistrationTests,
  levelNativeAttachmentCommonTests,
  levelNativeConstructionRecognitionTests,
  levelNativeAttachmentTopologyTests,
  levelNativeAttachmentMotionTests,
  levelNativeAssemblyGeometryTests,
  levelNativeDetachedPoseConversionTests,
  levelNativeIndependentContactPoseTests,
  levelNativeLiquidIndependentPairResponseTests,
  levelNativeLiquidTankPairResponseTests,
  levelNativeLiquidSceneSelectionTests,
  levelNativeTankCachedGeometryTests,
  levelNativeTankPhysicalPosePhaseTests,
  levelNativeTankMemberContactPoseTests,
  levelNativeTankContactPoseHistoryTests,
  levelNativeLandVerticalPhaseTests,
  levelNativeRootPhysicalClockTests,
  levelNativeRootPoseDispatchTests,
  levelNativeTankTerrainPreparationTests,
  levelNativeTankContactBoundsTests,
  levelNativeActorTransformDataTests,
  levelNativeCompoundBoundsTests,
  levelNativePhysicalHistoryTests,
  levelNativePhysicalParentTests,
  levelNativeRootPoseUpdateTests,
  levelNativeLiquidDripSpatialTests,
  levelNativeLiquidDripContactTests,
  levelNativeLiquidDripSceneryTests,
  levelNativeLiquidDripSceneryIntegrationTests,
  levelNativeLiquidDripTerrainTests,
  levelNativeLiquidDripWetMotionTests,
  levelNativeLiquidResidueEmissionTests,
  levelNativeLiquidContactSelectionTests,
  levelNativeIndependentPairSelectionTests,
  levelNativeIndependentBackoutTests,
  levelNativeIndependentPairResponseTests,
  levelNativeIndependentCrushTests,
  levelNativeLiquidDripCleanupTests,
  levelNativeLiquidDripGraphicTests,
  levelSheepLiquidTransitionTests,
  levelDeploymentMinimapTests,
  levelSwitchLayerTests,
  levelMinimapTests,
  sourceSceneListenerAudioTests,
  sourceBoatNavigationTests,
  sourceAmbientSheepTests,
  sourcePlantPuffOriginTests,
  sourcePlantPuffTests
 };
 for(Test test:tests){Test volatile run=test;run();std::cout.flush();}
 SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
int trainingSceneTankAudioTest(){try{if(const char* scope=SDL_getenv("TANKTICS_AUDIO_CASE")){require(SDL_Init(0),SDL_GetError());const std::string name(scope);require(name=="medieval-carrier"||name=="industrial-carrier"||name=="future-carrier"||name=="carrier-eras","Unsupported audio case");sourceCarrierEraAudioTests(name=="medieval-carrier"?1:name=="industrial-carrier"?2:name=="future-carrier"?3:-1);SDL_Quit();return 0;}sourceCarrierEraAudioTests();continuousLoopRefillTests();sourceMapWideWarningTests();levelFactoryAudioTests();sourceSceneListenerAudioTests();}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}char name[]="tanktics",mode[]="--tank-audio-self-test";char* args[]={name,mode,nullptr};return worldMain(2,args);}
#ifndef TANKTICS_WORLD_LIBRARY
int main(int argc,char** argv){return worldMain(argc,argv);}
#endif

int trainingSceneForeignExpiryTest(){try{require(SDL_Init(0),SDL_GetError());sourceEnemyScrapExpiryTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}

int trainingScenePowerupDeliveryTest(){try{require(SDL_Init(0),SDL_GetError());playableToolboxCheckTests();sourcePowerupDeliveryTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}

int trainingScenePowerupContactTest(){try{require(SDL_Init(0),SDL_GetError());levelNativeLiquidContactSelectionTests();sourcePowerupContactEnvelopeTests();SDL_Quit();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';SDL_Quit();return 1;}}
