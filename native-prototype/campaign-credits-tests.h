#pragma once
// Native navigation/state regressions, using locally regenerated original artwork.
int campaignCreditsTests(const fs::path&home){
 Menu m(home/"assets");int checks=0;
 auto check=[&](bool ok,const char*why){require(ok,why);++checks;};
 {Menu development(home/"assets");char app[]="tanktics",lock[]="--lock-campaign",unlock[]="--unlock-campaign";char* direct[]={app};development.configureCampaignAccess(1,direct);development.loadScreen(3);check(development.unlockCampaign&&development.widget(41).enabled&&development.widget(42).enabled&&development.widget(43).enabled,"Direct executable launch enables all implemented campaign missions by development default");check(!development.widget(44).enabled&&!development.widget(45).enabled&&!development.widget(46).enabled&&development.progress==m.progress,"Default development access keeps unbuilt missions disabled and earns no progress");char* locked[]={app,lock};development.configureCampaignAccess(2,locked);development.loadScreen(3);check(!development.unlockCampaign&&!development.widget(42).enabled,"Explicit lock-campaign restores original sequential mission admission");char* both[]={app,lock,unlock};development.configureCampaignAccess(3,both);development.loadScreen(3);check(development.unlockCampaign&&development.widget(42).enabled,"Existing unlock-campaign shortcut remains compatible and later explicit choice wins");}
 {Menu unlocked(home/"assets");const auto earned=unlocked.progress;unlocked.unlockCampaign=true;unlocked.loadScreen(3);
  for(int level=0;level<6;level++){const auto& widget=unlocked.widget(41+level);check(widget.enabled==(level<3),"Temporary campaign unlock admits only implemented original stages");if(level<3){check(widget.normalFrame==4,"Temporary unlock cannot mark an unearned stage complete");unlocked.action(41+level);check(unlocked.requestedLevel==level&&unlocked.progress==earned,"Each unlocked menu entry requests its distinct implemented scene without awarding progress");}}
  check(!unlocked.recordCampaignResult(0,2,0,false)&&unlocked.progress==earned,"Testing a later mission cannot skip earned sequential progress");unlocked.unlockCampaign=false;unlocked.loadScreen(3);check(unlocked.widget(41).enabled&&!unlocked.widget(42).enabled&&!unlocked.widget(43).enabled,"Removing temporary unlock restores ordinary campaign locks");}
 // Traverse every original emblem frame twice, including twenty-frame screens.
 for(int screen:{0,1,2,3,4,5,6,11,21,24}){Menu animated(home/"assets");animated.loadScreen(screen);const auto it=std::find_if(animated.widgets.begin(),animated.widgets.end(),[](const auto& w){return w.d.type==16;});check(it!=animated.widgets.end(),"Every front-end screen retains original animated emblem");const int count=int(it->frames.size());std::vector<int> visits(count);for(int frame=0;frame<count*2;frame++){check(animated.emblem==frame%count,"Emblem visits every original frame before reset");++visits.at(animated.emblem);animated.compose();animated.advanceEmblem();}check(animated.emblem==0&&std::all_of(visits.begin(),visits.end(),[](int n){return n==2;}),"Two full rotations wrap without omitting the latter half");}
 // Native font pixels, centering, transparency and panel clipping.
 {Menu text(home/"assets");check(text.helpLineHeight==30&&text.helpWidth("EXIT GAME")>64,"Original NEWHEAD uses recovered metrics rather than debug-font width");const auto strip=text.widget(332).d;const auto blank=text.compose();text.help="EXIT GAME";const auto painted=text.compose();int left=strip.x+(strip.w>>1)-(text.helpWidth(text.help)>>1),top=strip.y+(strip.h>>1)-(text.helpLineHeight>>1);size_t covered=0;bool exact=true;for(unsigned char c:text.help){const auto& glyph=text.helpGlyphs[c];for(int y=0;y<glyph.height;y++)for(int x=0;x<glyph.width;x++){const int dx=left+x,dy=top+y;const auto color=text.helpPixels[glyph.offset+size_t(y)*glyph.width+x];if(color){exact=exact&&painted[size_t(dy)*640+dx]==color;++covered;}else exact=exact&&painted[size_t(dy)*640+dx]==blank[size_t(dy)*640+dx];}left+=glyph.width;}check(exact&&covered>100,"Exit Game help uses exact original indexed glyphs and transparent background");text.help=std::string(100,'W');const auto clipped=text.compose();bool bounded=true;for(int y=0;y<480;y++)for(int x=0;x<640;x++)if(x<strip.x||x>=strip.x+strip.w||y<strip.y||y>=strip.y+strip.h)bounded=bounded&&clipped[size_t(y)*640+x]==blank[size_t(y)*640+x];check(bounded,"Overlong help stays clipped to the original strip");text.help.clear();check(text.compose()==blank,"Clearing help restores unchanged original panel artwork");}
 {Menu locked(home/"assets");std::vector<int> events;locked.sound=[&](int event){events.push_back(event);};for(const auto choice:std::vector<std::array<int,2>>{{1,12},{3,42}}){locked.loadScreen(choice[0]);const auto d=locked.widget(choice[1]).d;locked.motion(float(d.x+d.w/2),float(d.y+d.h/2));events.clear();const auto progress=locked.progress;locked.button(true);check(events.empty(),"Locked era/level press remains silent and unpressed");locked.button(false);check(events==std::vector<int>{2}&&locked.screen==choice[0]&&locked.progress==progress&&locked.requestedLevel<0,"Locked era/level release plays original denial cue once without navigation");}locked.motion(-1,-1);events.clear();locked.button(false);check(events.empty(),"Blank menu release does not play a denial cue");}
 auto click=[&](int id){auto d=m.widget(id).d;m.motion(float(d.x+d.w/2),float(d.y+d.h/2));m.button(true);m.button(false);};
 auto enabled=[&](int id){auto d=m.widget(id).d;return m.clickable(m.hit(float(d.x+1),float(d.y+1)));};
 // Exercise pending requests through menu actions, including a second release
 // in the same frontend event batch, rather than duplicating the route table.
 {Menu pending(home/"assets");pending.loadScreen(2);pending.action(21);const bool trainingQueued=pending.requestedLevel==24;pending.action(23);check(trainingQueued&&pending.requestedLevel<0&&!pending.notice.empty(),"Unsupported Training selection cancels a queued Training request");
  pending.loadScreen(3);pending.action(41);const bool sourceQueued=pending.requestedLevel==0;pending.action(47);check(sourceQueued&&pending.screen==1&&pending.requestedLevel<0,"Leaving level selection clears a queued source request");
  pending.progress[0]=1;pending.loadScreen(3);const auto progress=pending.progress;pending.action(42);check(pending.requestedLevel==1&&pending.notice.empty()&&pending.progress==progress,"Unlocked original StoneAge2 requests its own scene without changing progression");pending.progress[0]=2;pending.loadScreen(3);pending.action(43);check(pending.requestedLevel==2&&pending.notice.empty()&&pending.progress[0]==2,"Unlocked original StoneAge3 requests its own scene without awarding progression");pending.progress[0]=3;pending.loadScreen(3);pending.action(44);check(pending.requestedLevel<0&&!pending.notice.empty()&&pending.progress[0]==3,"Unimplemented fourth stage cannot alias another supported campaign scene");
  pending.loadScreen(24);pending.action(315);check(pending.requestedLevel<0&&!pending.notice.empty(),"Time Trial cannot alias the supported original levels");}
 {Menu outcome(home/"assets");const auto fresh=outcome.progress;check(!outcome.recordCampaignResult(0,0,-1,false)&&!outcome.recordCampaignResult(0,0,1,false)&&!outcome.recordCampaignResult(0,0,0,true)&&outcome.progress==fresh,"Exit loss and explicit demo cannot advance ordinary campaign progress");check(!outcome.recordCampaignResult(0,1,0,false)&&outcome.progress==fresh,"Out-of-sequence campaign result cannot skip an original locked stage");check(outcome.recordCampaignResult(0,0,0,false)&&outcome.progress[0]==1&&!outcome.campaignEnabled(1),"Genuine first campaign win unlocks only its second stage");outcome.loadScreen(3);check(outcome.widget(41).normalFrame==0&&outcome.widget(42).enabled&&!outcome.widget(43).enabled,"Original level artwork and locks reflect the completed first stage");check(!outcome.recordCampaignResult(0,0,0,false)&&outcome.progress[0]==1,"Replaying an already completed stage cannot advance sequential progress");check(outcome.recordCampaignResult(0,1,0,false)&&outcome.progress[0]==2&&!outcome.campaignEnabled(1),"Genuine second mission win advances one stage without prematurely unlocking Medieval");for(int stage=2;stage<6;stage++)check(outcome.recordCampaignResult(0,stage,0,false),"Recovered sequential progression accepts each remaining stage exactly once");check(outcome.progress[0]==6&&outcome.campaignEnabled(1)&&!outcome.campaignEnabled(2)&&!outcome.recordCampaignResult(0,5,0,false),"All six original stages unlock following age once and cap progression");const auto complete=outcome.progress;check(!outcome.recordCampaignResult(-1,0,0,false)&&!outcome.recordCampaignResult(4,0,0,false)&&!outcome.recordCampaignResult(1,-1,0,false)&&!outcome.recordCampaignResult(1,6,0,false)&&outcome.progress==complete,"Invalid or Training campaign outcomes cannot corrupt ordinary progression");}
 m.tough=true;m.musicVolume=47;m.fxVolume=31;
 click(0);check(m.screen==1&&m.widgets.size()==11,"Campaign navigation and resource structure");
 check(enabled(11)&&enabled(15)&&enabled(10),"Fresh-game initial campaign choices");
 for(int id:{12,13,14}){check(!enabled(id)&&m.widget(id).frame==3,"Original locked campaign artwork and input");click(id);check(m.screen==1,"Locked era cannot navigate");}
 click(15);check(m.screen==2&&m.selectedCampaign==4,"Training selection destination");
 for(int id=21;id<=28;id++)check(enabled(id),"Training levels remain available without completion bits");
 check(m.widget(21).normalFrame==4,"Original uncompleted level artwork");click(21);check(m.selectedLevel==0&&m.screen==2&&m.requestedLevel==24&&m.notice.empty(),"Training 1 selection requests embedded gameplay");
 click(29);check(m.screen==1,"Training return");click(10);check(m.screen==24&&m.selectedCampaign==5,"Time Trial selection destination");
 for(int id=315;id<=322;id++)check(enabled(id),"Time Trial levels remain available");
 click(312);click(11);check(m.screen==3&&m.selectedCampaign==0,"Stoneage destination");check(enabled(41)&&!enabled(42),"Initial era level progression locks");
 int selected=m.selectedLevel;click(42);check(m.screen==3&&m.selectedLevel==selected,"Locked level cannot select");
 click(41);check(m.selectedLevel==0&&m.requestedLevel==0&&m.notice.empty(),"Stone Age 1 selection requests its source simulation");click(47);check(m.screen==1,"Era return");
 click(16);check(m.screen==1&&!m.notice.empty(),"Load placeholder stays on campaign");click(17);check(m.screen==1&&!m.notice.empty(),"Save placeholder stays on campaign");
 m.progress[0]=1;m.loadScreen(1);check(!enabled(12)&&!enabled(13)&&!enabled(14),"One campaign victory does not complete an entire six-stage age");m.progress[0]=6;m.loadScreen(1);check(enabled(12)&&!enabled(13)&&!enabled(14),"Progress unlocks only next era");click(12);check(m.screen==4,"Unlocked medieval destination");click(57);
 m.progress[1]=6;m.loadScreen(1);check(enabled(13)&&!enabled(14),"Progress unlocks modern");click(13);check(m.screen==5,"Modern destination");click(67);
 m.progress[2]=6;m.loadScreen(1);check(enabled(14),"Progress unlocks future");click(14);check(m.screen==6,"Future destination");click(77);click(18);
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
 std::vector<int>events;m.sound=[&](int id){events.push_back(id);};click(0);events.clear();auto d=m.widget(12).d;m.progress={0,0,0,0,8,0};m.loadScreen(1);m.motion(float(d.x+1),float(d.y+1));m.button(true);m.button(false);check(events==std::vector<int>{2}&&m.screen==1,"Locked choice release produces the original denial event without navigation");
 // Hover may change only the yellow outline, including gray uncompleted levels.
 // Exercise fresh locks and completed/unlocked artwork on every selection layout.
 for(bool completed:{false,true})for(int screen:{1,2,3,4,5,6,24}){
  Menu probe(home/"assets");if(completed)probe.progress={6,6,6,6,0x11111111,0x11111111};probe.loadScreen(screen);
  for(const auto&entry:probe.widgets){if(entry.d.type!=12&&entry.d.type!=13)continue;
   const auto d=entry.d;probe.motion(-1,-1);probe.help.clear();const auto before=probe.compose();probe.motion(float(d.x+d.w/2),float(d.y+d.h/2));probe.help.clear();const auto hovered=probe.compose();
   if(!entry.enabled){check(hovered==before,"Locked icon cannot highlight or depress on hover");continue;}
   bool outline=false,onlyOutline=true,maskIsYellow=true;
   for(size_t i=0;i<before.size();i++){int x=int(i%640)-d.x,y=int(i/640)-d.y;unsigned char mask=x>=0&&x<d.w&&y>=0&&y<d.h?entry.frames[1][y*d.w+x]:0;
    if(mask){outline=true;auto p=mask*3;maskIsYellow=maskIsYellow&&probe.palette[p]>=230&&probe.palette[p+1]>=240&&probe.palette[p+2]==0;}
    onlyOutline=onlyOutline&&(hovered[i]==(mask?mask:before[i]));
   }
   check(outline&&maskIsYellow,"Original hover BODY is a yellow outline mask");check(onlyOutline,"Hover preserves icon interior and changes only yellow outline");
   check(entry.frame==entry.normalFrame&&!probe.left,"Hover does not enter pressed state");
   probe.motion(-1,-1);const auto restored=probe.compose();bool interiorRestored=true;
   for(int y=0;y<d.h;y++)for(int x=0;x<d.w;x++)if(entry.frames[entry.normalFrame][y*d.w+x])interiorRestored=interiorRestored&&restored[(d.y+y)*640+d.x+x]==before[(d.y+y)*640+d.x+x];
   check(interiorRestored,"Leaving hover restores the normal icon artwork");
   // A real press must use the separate depressed artwork, retaining gray levels.
   probe.motion(float(d.x+d.w/2),float(d.y+d.h/2));probe.button(true);
   const int pressedFrame=entry.d.type==12&&entry.normalFrame==4?5:2;
   check(entry.frame==pressedFrame&&!probe.hoverOverlay&&probe.left,"Mouse down selects depressed artwork only while pressed");
   auto pressed=probe.compose();bool pressedPixels=true,changedInterior=false;
   for(int y=0;y<d.h;y++)for(int x=0;x<d.w;x++){int k=y*d.w+x,i=(d.y+y)*640+d.x+x;auto v=entry.frames[pressedFrame][k];if(v)pressedPixels=pressedPixels&&pressed[i]==v;if(!entry.frames[1][k]&&pressed[i]!=hovered[i])changedInterior=true;}
   check(pressedPixels&&changedInterior,"Press visibly depresses the icon interior");
   probe.motion(-1,-1);probe.button(false);check(entry.frame==entry.normalFrame&&!probe.left,"Leaving and releasing cancels depressed artwork");
   // Level actions retain the screen, allowing a direct release/restoration check.
   if(entry.d.type==12){probe.motion(float(d.x+d.w/2),float(d.y+d.h/2));probe.button(true);probe.button(false);check(entry.frame==entry.normalFrame&&probe.hoverOverlay&&!probe.left,"Level release restores normal artwork with hover outline");}
  }
 }
 std::cout<<checks<<" Campaign/Credits checks passed\n";return 0;
}
