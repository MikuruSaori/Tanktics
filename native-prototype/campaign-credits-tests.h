#pragma once
// Native navigation/state regressions, using locally regenerated original artwork.
int campaignCreditsTests(const fs::path&home){
 Menu m(home/"assets");int checks=0;
 auto check=[&](bool ok,const char*why){require(ok,why);++checks;};
 auto click=[&](int id){auto d=m.widget(id).d;m.motion(float(d.x+d.w/2),float(d.y+d.h/2));m.button(true);m.button(false);};
 auto enabled=[&](int id){auto d=m.widget(id).d;return m.clickable(m.hit(float(d.x+1),float(d.y+1)));};
 m.tough=true;m.musicVolume=47;m.fxVolume=31;
 click(0);check(m.screen==1&&m.widgets.size()==11,"Campaign navigation and resource structure");
 check(enabled(11)&&enabled(15)&&enabled(10),"Fresh-game initial campaign choices");
 for(int id:{12,13,14}){check(!enabled(id)&&m.widget(id).frame==3,"Original locked campaign artwork and input");click(id);check(m.screen==1,"Locked era cannot navigate");}
 click(15);check(m.screen==2&&m.selectedCampaign==4,"Training selection destination");
 for(int id=21;id<=28;id++)check(enabled(id),"Training levels remain available without completion bits");
 check(m.widget(21).normalFrame==4,"Original uncompleted level artwork");click(21);check(m.selectedLevel==0&&m.screen==2&&!m.notice.empty(),"Level selection stops at unreconstructed gameplay");
 for(int id:{21,22,30,31}){m.motion(0,0);const auto resting=m.compose();auto d=m.widget(id).d;m.motion(float(d.x+2),float(d.y+2));m.button(true);check(m.widget(id).frame==2,"Subscreen button shows pressed image only while held");m.button(false);m.motion(0,0);check(m.widget(id).frame==m.widget(id).normalFrame&&m.compose()==resting,"Subscreen button restores after click and pointer leave");m.widget(id).frame=2;m.left=false;check(m.compose()==resting,"Released button cannot render a stale depressed image");m.widget(id).frame=m.widget(id).normalFrame;}
 click(29);check(m.screen==1,"Training return");click(10);check(m.screen==24&&m.selectedCampaign==5,"Time Trial selection destination");
 for(int id=315;id<=322;id++)check(enabled(id),"Time Trial levels remain available");
 click(312);click(11);check(m.screen==3&&m.selectedCampaign==0,"Stoneage destination");check(enabled(41)&&!enabled(42),"Initial era level progression locks");
 int selected=m.selectedLevel;click(42);check(m.screen==3&&m.selectedLevel==selected,"Locked level cannot select");
 click(41);check(m.selectedLevel==0&&!m.notice.empty(),"Initial era level selection");click(47);check(m.screen==1,"Era return");
 click(16);check(m.screen==1&&!m.notice.empty(),"Load placeholder stays on campaign");click(17);check(m.screen==1&&!m.notice.empty(),"Save placeholder stays on campaign");
 m.progress[0]=1;m.loadScreen(1);check(enabled(12)&&!enabled(13)&&!enabled(14),"Progress unlocks only next era");click(12);check(m.screen==4,"Unlocked medieval destination");click(57);
 m.progress[1]=1;m.loadScreen(1);check(enabled(13)&&!enabled(14),"Progress unlocks modern");click(13);check(m.screen==5,"Modern destination");click(67);
 m.progress[2]=1;m.loadScreen(1);check(enabled(14),"Progress unlocks future");click(14);check(m.screen==6,"Future destination");click(77);click(18);
 check(m.screen==0&&m.tough&&m.widget(3).frame==2&&m.musicVolume==47&&m.fxVolume==31,"Campaign return preserves main/settings state");
 click(4);check(m.screen==21&&m.widgets.size()==4,"Credits navigation and resource structure");
 check(!enabled(303)&&!enabled(301)&&!enabled(332),"Credits text, title and help are not buttons");
 check(m.nextCredit==360&&m.creditRows[7].id==352,"Original credits initial string range");
 const int y=m.creditRows[7].y;m.advanceCredits(49);check(m.creditRows[7].y==y,"Credits wait for two 25ms ticks");m.advanceCredits(1);check(m.nextCredit==361,"Credits advance on 50ms cadence");
 for(int i=1;i<15;i++)check(m.creditRows[i].y-m.creditRows[i-1].y==Menu::creditPitch,"Inserted credits retain uniform line spacing");
 m.advanceCredits(10000);for(int i=1;i<15;i++)check(m.creditRows[i].y-m.creditRows[i-1].y==Menu::creditPitch,"Credits spacing remains uniform during scrolling");
 bool last=false,wrapped=false;for(int i=0;i<10000&&!wrapped;i++){m.advanceCredits(50);for(const auto&r:m.creditRows)last=last||r.id==545;if(last&&m.nextCredit==360)wrapped=true;}
 check(last&&wrapped,"Credits include final source string and loop");
 m.advanceCredits(500);click(302);check(m.screen==0&&m.tough,"Credits return");auto stopped=m.creditRows;m.advanceCredits(1000);check(m.creditRows[0].id==stopped[0].id&&m.creditRows[0].y==stopped[0].y,"Credits timer stops off screen");click(4);check(m.nextCredit==360&&m.creditElapsed==0,"Credits restart on reentry");click(302);
 std::vector<int>events;m.sound=[&](int id){events.push_back(id);};click(0);events.clear();auto d=m.widget(12).d;m.progress={0,0,0,0,8,0};m.loadScreen(1);m.motion(float(d.x+1),float(d.y+1));m.button(true);m.button(false);check(events.empty()&&m.screen==1,"Locked choice produces no button events");
 std::cout<<checks<<" Campaign/Credits checks passed\n";return 0;
}
