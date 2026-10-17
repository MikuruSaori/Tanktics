#pragma once
void trainingSkipTests(TrainingSession& s){
 int checks=0;auto check=[&](bool ok,const char* why){checks++;if(!ok)throw std::runtime_error(why);};
 const auto originalMessages=s.showMessage;const auto originalSound=s.sound;const auto originalInteractionSound=s.interactions.sound;
 int messages=0,sounds=0;s.showMessage=[&](int){messages++;};s.sound=s.interactions.sound=[&](const WorldSoundEvent&){sounds++;};
 s.reset();const auto pieces=s.components.pieces;const int bootTicks=s.skipCutscene();
 check(bootTicks>1&&bootTicks<20000&&s.control,"Enter skips initial dialogue to first playable handoff");
 check(!messages&&!sounds,"Skipped dialogue and action sounds do not flood playback");
 check(!s.vm.flags[1]&&!s.vm.flags[2]&&s.vm.tankCount(0)==0,"Intro skip does not build a tank or press the first button");
 bool unchanged=true;for(size_t i=0;i<pieces.size();i++)unchanged=unchanged&&s.components.pieces[i].x==pieces[i].x&&s.components.pieces[i].z==pieces[i].z&&s.components.pieces[i].y==pieces[i].y;
 check(unchanged&&s.protectedObjects[3]&&s.protectedObjects[10],"Skipping retains original part positions and protection prerequisites");
 Components expectedParts=s.components;Interactions expectedInteractions=s.interactions;TrainingSession expected(s.vm.program,expectedParts,expectedInteractions);expected.reset();for(int i=0;i<bootTicks;i++)expected.step(2);
 auto equivalent=[&](){return s.vm.flags==expected.vm.flags&&s.vm.integers==expected.vm.integers&&s.vm.timers==expected.vm.timers&&s.vm.running==expected.vm.running&&s.vm.enabled==expected.vm.enabled&&s.vm.clock==expected.vm.clock&&s.vm.clockRunning==expected.vm.clockRunning&&s.control==expected.control&&s.cameraMode==expected.cameraMode&&s.cameraObject==expected.cameraObject;};
 check(equivalent(),"Enter preserves the normal scheduler result with ordinary skip input");
 const int playableTick=s.vm.tick;for(int i=0;i<10;i++)check(s.skipCutscene()==0&&s.vm.tick==playableTick,"Repeated Enter during gameplay cannot advance objectives or timers");
 s.vm.effect(73,{0},0);worldSound(s.sound,4,91,0,0,0);worldSound(s.interactions.sound,4,64,0,0,0);check(messages==1&&sounds==2,"Skip restores message and sound callbacks for later play");
 s.reset();s.step();for(int i=0;i<10;i++)s.step();messages=sounds=0;check(!s.control&&s.skipCutscene()>0&&s.control&&!messages&&!sounds,"Enter also skips a cutscene already in progress");
 check(s.assemble(),"Skip assembly fixture");messages=sounds=0;check(s.skipCutscene()>0&&s.control&&s.vm.flags[1]&&!s.vm.flags[2]&&!s.protectedObjects[10],"Already assembled tank skips onward only to first-switch objective");
 check(s.components.move(0,0,-4),"Place tank on first switch");s.step();check(s.vm.flags[2]&&!s.control,"Actual button press starts next cutscene");messages=sounds=0;
 check(s.skipCutscene()>0&&s.control&&!s.vm.flags[3]&&!messages&&!sounds,"Button cutscene skips to next playable objective");
 check(s.components.pieces[0].x==3&&s.components.pieces[0].z==49&&!s.interactions.switches[1].on,"Skip leaves tank at the real first button");
 check(s.components.move(0,2,-20),"Place tank on second switch");s.step();check(s.vm.flags[3]&&!s.control&&!s.protectedObjects[3],"Actual second button releases tracks before dialogue skip");
 check(s.skipCutscene()>0&&s.control&&!s.vm.flags[5],"Second lesson skip retains the sand approach prerequisite");
 // A bounded malformed/incomplete cutscene must never force control on.
 const TrainingProgram stalledProgram{{TrainingRecord{1,{},{{27,false,{0}}},{}}},{}};Components stalledParts=s.components;Interactions stalledInteractions=s.interactions;TrainingSession stalled(stalledProgram,stalledParts,stalledInteractions);
 int restored=0;stalled.showMessage=[&](int){restored++;};check(stalled.skipCutscene(3)==3&&!stalled.control,"Skip has a work limit and cannot invent a missing control handoff");stalled.showMessage(0);check(restored==1,"Bounded skip restores callbacks too");check(stalled.skipCutscene(0)==0,"Zero skip budget performs no work");
 SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.key=SDLK_RETURN;check(trainingSkipEvent(event,true)&&!trainingSkipEvent(event,false),"Enter skip is limited to Training");event.key.repeat=true;check(!trainingSkipEvent(event,true),"Held Enter cannot skip later scenes automatically");event.key.repeat=false;event.key.key=SDLK_KP_ENTER;check(trainingSkipEvent(event,true),"Keypad Enter also skips");event.type=SDL_EVENT_KEY_UP;check(!trainingSkipEvent(event,true),"Key release does not queue another skip");event.type=SDL_EVENT_KEY_DOWN;event.key.key=SDLK_SPACE;check(!trainingSkipEvent(event,true),"Space retains its separate single-dialogue behavior");
 s.showMessage=originalMessages;s.sound=originalSound;s.interactions.sound=originalInteractionSound;s.reset();std::cout<<checks<<" Training dialogue skip checks passed\n";
}
