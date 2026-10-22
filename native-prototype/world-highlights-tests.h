#pragma once
void missionHighlightAdapterTests(const World& world){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 MissionHighlights h(loadHighlights(world),512);std::array<bool,512> requests{};std::array<int,512> sequences{};std::array<uint32_t,512> revisions{};sequences.fill(7);
 h.requested=[&](int ref){return requests.at(ref);};h.sequence=[&](int ref){return sequences.at(ref);};h.revision=[&](int ref){return revisions.at(ref);};h.enabled=true;requests[511]=true;revisions[511]=1;h.step();
 check(h.active.size()==512&&h.active[511]&&h.frames[511]==0,"Shared markers support the native actor capacity beyond Training1's19 names");
 auto target=[](int ref,MissionHighlightTarget& out){if(ref!=511)return false;out={{100,120,0},130,60,80};return true;};h.update(0,0,target);
 check(h.artwork.instances.size()==1&&h.artwork.instances[0].x==114&&h.artwork.instances[0].y==88,"A source target resolver uses the original arrow anchor");
 h.step();check(h.frames[511]==1,"Shared actor request uses the original one-update clock");++revisions[511];h.step();check(h.frames[511]==0,"Repeated actor request restarts its original arrow sequence");
 h.update(0,121,target);check(h.artwork.instances.size()==1&&h.artwork.instances[0].y==89,"Shared resolver clips target bounds before arrow placement");h.update(0,200,target);check(h.artwork.instances.empty(),"Fully clipped target leaves no arrow");
 h.update(0,0,[](int,MissionHighlightTarget&){return false;});check(h.artwork.instances.empty(),"Retired or unbound target cannot leave a floating arrow");requests[511]=false;h.step();h.update(0,0,target);check(!h.active[511]&&h.artwork.instances.empty(),"Clearing the request removes the arrow");
 requests[511]=true;sequences[511]=8;bool refused=false;try{h.step();}catch(const std::runtime_error&){refused=true;}check(refused,"Unrecovered arrow sequences refuse invented frame behavior");
 h.enabled=false;h.step();check(!h.active[511]&&h.frames.size()==512&&h.artwork.instances.empty(),"Disabled presentation resets state without discarding actor capacity");
 refused=false;try{MissionHighlights invalid({},1025);}catch(const std::runtime_error&){refused=true;}check(refused,"Invalid marker capacity is refused");MissionHighlights unbound(loadHighlights(world),1);unbound.enabled=true;refused=false;try{unbound.step();}catch(const std::runtime_error&){refused=true;}check(refused,"Missing request adapters cannot silently hide scripted arrows");
 std::cout<<checks<<" shared mission highlight request and target adapter checks passed\n";
}
void highlightTests(TutorialHighlights& h,const World& world,Scenery& switches,Scenery& blink){
 missionHighlightAdapterTests(world);
 int checks=0;auto check=[&](bool value,const char* why){checks++;if(!value)throw std::runtime_error(why);};auto& t=h.training;auto& c=h.components;Scenery scene=c.artwork;
 t.reset();h.enabled=true;h.reset();h.step();h.update(switches,0,0);check(h.artwork.instances.empty(),"Tutorial starts without a marker request");
 auto on=[&](int ref){t.vm.effect(63,{ref,7},0);h.step();};auto off=[&](int ref){t.vm.effect(64,{ref},0);h.step();};
 on(0);check(t.highlightSequence[0]==7&&t.highlightRevision[0]==1&&h.frames[0]==0,"Highlight action retains original sequence and starts frame zero");
 for(int tick=1;tick<=18;tick++){h.step();check(h.frames[0]==tick%6,"Original six-frame marker loops at dwell one");}
 h.step();on(0);check(h.frames[0]==0&&t.highlightRevision[0]==2,"Repeated original highlight action restarts the sequence");
 for(int turn=0;turn<16;turn++){c.pieces[0].turn=turn;h.update(switches,c.focus(0)[0]-W/2,c.pose(0).y-H/2);check(h.artwork.instances.size()==1&&h.artwork.instances[0].x==c.focus(0)[0]-16&&h.artwork.instances[0].y==c.pose(0).y-32,"Marker follows the current rotated part bounds and origin");}
 h.update(switches,c.focus(0)[0]-W/2,c.pose(0).y+1);check(h.artwork.instances.size()==1&&h.artwork.instances[0].y==c.pose(0).y+1-32,"Partially visible bounds clip before marker placement");
 h.update(switches,c.focus(0)[0]-W/2,c.pose(0).y+256);check(h.artwork.instances.empty(),"Offscreen object does not leave a floating marker");
 auto& p=c.pieces[0];p.pitch=256;p.roll=128;p.spinYaw=64;c.updateMeshImages(scene);h.update(switches,c.focus(0)[0]-W/2,c.pose(0).y-H/2);check(h.artwork.instances[0].y==c.pose(0).y-32,"Marker follows tilted mesh bounds");
 const auto before=h.artwork.instances[0];p.offsetX+=1;p.y+=3;h.update(switches,c.focus(0)[0]-W/2,c.pose(0).y-H/2);check(h.artwork.instances[0].x!=before.x&&h.artwork.instances[0].y!=before.y,"Marker follows moving and lifted parts");
 c.remove(0);h.update(switches,0,0);check(h.artwork.instances.empty(),"Removed highlighted part produces no marker");
 t.reset();h.reset();on(10);const auto original=switches.sprites;const auto blinkOriginal=blink.sprites;const auto sw=switches.instances[0];const int camX=sw.x-W/2,camY=sw.y-H/2;
 for(const auto* layer:{&switches,&blink}){h.update(*layer,camX,camY);check(h.artwork.instances.size()==1&&h.artwork.instances[0].x==sw.x+31-16&&h.artwork.instances[0].y==sw.y-32,"Switch marker follows both original blink layers");}
 t.interactions.switches[0].on=true;t.interactions.visuals(scene,switches,blink);h.update(switches,camX,camY);check(h.artwork.instances.size()==1&&h.artwork.instances[0].y==sw.y-32,"Depressed green switch retains its marker anchor");
 bool sourceSame=switches.sprites.size()==original.size()&&blink.sprites.size()==blinkOriginal.size();for(size_t i=0;i<original.size()&&sourceSame;i++)sourceSame=switches.sprites[i].pixels==original[i].pixels;for(size_t i=0;i<blinkOriginal.size()&&sourceSame;i++)sourceSame=blink.sprites[i].pixels==blinkOriginal[i].pixels;check(sourceSame,"Markers never recolor shared switch source artwork");
 off(10);h.update(switches,camX,camY);check(h.artwork.instances.empty(),"Clear-highlight action immediately removes the marker");
 t.reset();h.reset();for(int tick=0;tick<1600&&!t.highlighted[0];tick++){t.step();h.step();}check(t.highlighted[0]&&t.highlightSequence[0]==7&&h.active[0],"Original intro scheduler requests the first part marker");
 for(int tick=0;tick<1600&&t.highlighted[0];tick++){t.step();h.step();}check(!t.highlighted[0]&&t.highlighted[1],"Original intro moves the marker from tracks to engine");
 t.reset();h.reset();check(h.artwork.instances.empty()&&!h.active[0]&&!t.highlighted[1],"Reset clears tutorial marker state");
 for(int ref:{0,1,2,3,4,5,6,10,11,12,13,14,15,16,17,18}){on(ref);const auto pose=ref<7?c.pose(ref):switches.instances.at(ref-10);h.update(switches,pose.x-W/2,pose.y-H/2);check(h.artwork.instances.size()==1,"Every Training target resolves to its own marker");off(ref);}
 on(0);h.enabled=false;h.step();h.update(switches,0,0);check(h.artwork.instances.empty()&&!h.active[0],"Isolated modes leave markers disabled");
 // Exercise actual indexed sprite compositing, including its zero key.
 std::vector<uint32_t> pixels(W*H);for(int frame=0;frame<6;frame++){std::fill(pixels.begin(),pixels.end(),world.palette[66]);h.artwork.instances={{100,100,frame}};sceneryFrame(h.artwork,world.palette,0,0,pixels.data(),W*4);const auto& sprite=h.artwork.sprites[frame];for(int y=0;y<32;y++)for(int x=0;x<32;x++){const int source=sprite.pixels[y*32+x];check(pixels[(100+y)*W+100+x]==world.palette[source?source:66],"Original marker pixels and transparent zero composite correctly");}}
 h.reset();t.reset();t.interactions.visuals(scene,switches,blink);std::cout<<checks<<" native tutorial highlight checks passed\n";
}
