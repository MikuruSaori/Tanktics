#pragma once
// Exercises the real source layout and scheduler through player-action APIs.
// No fixture assembly, unit repositioning or script flag injection.
void trainingOpeningTests(TrainingSession& training,TankDrive& drive,Forcefields& shields,BirdMagnet& bird,Scenery& scene){
 auto& crane=drive.crane;auto& c=drive.c;int checks=0;
 auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};
 check(SDL_CursorVisible(),"Gameplay restores the temporary pointer after leaving the menu");
 auto tick=[&](){training.step();shields.sync();shields.step();drive.step();crane.step();bird.step();};
 check(c.stacks[0].size()==1&&training.vm.tick==0&&drive.selected<0,"Integrated visit starts fresh and unassembled");
 tick();check(!training.control&&!crane.grab(1),"Integrated narration blocks crane input");
 training.skipCutscene();shields.sync();check(training.control&&!training.editable(3),"Opening handoff preserves protected replacement tracks");
 auto drop=[&](int part,int target){c.updateMeshImages(scene);auto source=cranePixel(c,part);check(crane.click(source[0],source[1]),"Opening pickup via normal right-click action");for(int i=0;i<80&&!crane.attached;i++)tick();check(crane.attached,"Opening pickup captures through contact-aware seeking");c.updateMeshImages(scene);auto goal=cranePixel(c,target);check(crane.click(goal[0],goal[1]),"Opening drop via normal right-click action");for(int i=0;i<160&&c.pieces[part].group!=c.pieces[target].group;i++)tick();check(c.pieces[part].group==c.pieces[target].group,"Opening drop physically assembles");};
 drop(1,0);drop(2,1);tick();check(training.vm.flags[1]&&drive.stats(0).active,"Real crane construction enables first lesson");
 auto visit=[&](int flag,double x,double z){training.skipCutscene();shields.sync();c.updateMeshImages(scene);auto pixel=cranePixel(c,2);check(drive.click(pixel[0],pixel[1]),"Opening tank selection via normal click action");const double h=drive.physics.world.height(x,z)/65536.0;const bool ordered=drive.click((x-z)*24+(c.dimension-1)*24+48,(x+z)*12+234-h*(6*7.9289566e-05*65536));if(!ordered){double tx=0,tz=0;const auto point=drive.screen(x,z);drive.terrain(point[0],point[1],tx,tz);std::cerr<<"Opening order "<<x<<","<<z<<": "<<drive.status<<" control="<<training.control<<" freeExact="<<drive.freeAt(0,x,z)<<" hit="<<tx<<","<<tz<<" freeHit="<<drive.freeAt(0,tx,tz)<<" source="<<drive.physics.position(0).x<<","<<drive.physics.position(0).z<<"\n";}check(ordered,"Opening terrain click issues real movement order");for(int i=0;i<1400&&!training.vm.flags[flag];i++)tick();check(training.vm.flags[flag],"Actual tank travel advances recovered switch prerequisites");};
 visit(2,3,49);
 check(!training.vm.flags[3]&&training.protectedObjects[3],"First-switch slice does not bypass second-switch prerequisite or track protection");
 check(training.winner==-1,"Opening does not fabricate mission completion");
 for(auto key:{SDLK_G,SDLK_R,SDLK_U,SDLK_F,SDLK_T,SDLK_P})check(trainingInspectionKey(key,0),"Normal play blocks inspection shortcuts");
 check(trainingInspectionKey(SDLK_RIGHT,SDL_KMOD_SHIFT)&&!trainingInspectionKey(SDLK_RETURN,0)&&!trainingInspectionKey(SDLK_W,0)&&!trainingInspectionKey(SDLK_Q,0),"Normal camera and approved skip remain available");
 std::cout<<checks<<" integrated Training opening checks passed (automation covers the first switch only)\n";
}
