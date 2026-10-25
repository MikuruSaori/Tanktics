// Native menu prototype. Behavior evidence: ../main-menu-findings.md.
// Original NEWHEAD menu help; credits text still uses the documented temporary font.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "generated-menu.h"
#include "generated-sound-options.h"
#include "generated-campaign-credits.h"
#include "menu-audio.h"
#include "audio-tests.h"
#include "training-scene.h"
#include "startup-movie.h"
#include "startup-movie-tests.h"
namespace fs=std::filesystem;
struct MenuGlyph {int width=0,height=0;uint32_t offset=0;};
struct Widget { Def d; std::vector<std::vector<unsigned char>> frames; int frame=0,normalFrame=0; bool opaque=false,enabled=true; };
struct Menu {
 std::vector<Widget> widgets; std::vector<unsigned char> base,palette; std::array<std::vector<unsigned char>,10> cursors;
 int hover=-1,mx=320,my=240,emblem=0,cursor=0; bool tough=false,confirm=false,quit=false,left=false,hoverOverlay=true,smoothMotion=true,widescreen=true,fullscreen=true,wide1610=true;
 std::string help,notice; int destination=-1;std::function<void(int)> sound;std::function<void(int)> volumeChanged;
 fs::path assetRoot;int screen=0,musicVolume=75,fxVolume=75,dragKnob=-1;
 // Fresh-game progression: no completed era levels; training/time-trial use bit masks.
 std::array<unsigned,6> progress{{0,0,0,0,8,0}};int selectedCampaign=4,selectedLevel=-1;int requestedLevel=-1;
 // Explicit temporary testing access; never fabricates completed stages.
 bool unlockCampaign=false;
 // Temporary user-requested development access is applied by the application entry.
 void configureCampaignAccess(int argc,char** argv){unlockCampaign=true;for(int i=1;i<argc;i++){const std::string arg=argv[i];if(arg=="--unlock-campaign")unlockCampaign=true;else if(arg=="--lock-campaign")unlockCampaign=false;}}
 // The recovered Training level-select mask uses bit zero for level one.
 bool recordTrainingResult(int level,int winner,bool demo){if(demo||level<0||level>1||winner!=0)return false;progress[4]|=1u<<(level*4);return true;}
 //437a20 advances only the current sequential stage; replays do not advance.
 bool recordCampaignResult(int campaign,int level,int winner,bool demo){if(demo||winner!=0||campaign<0||campaign>3||level<0||level>=6||progress[campaign]>=6||progress[campaign]!=unsigned(level))return false;++progress[campaign];return true;}
 struct CreditRow{int id=-1,y=0;};std::array<CreditRow,15>creditRows{};int nextCredit=360;Uint64 creditElapsed=0;
 // Fixed 16px baseline spacing for the temporary 8px font, including blank rows.
 static constexpr int creditPitch=16,creditTop=163;
 void resetCredits(){for(int i=0;i<15;i++)creditRows[i]={i<7?-1:352+i-7,creditTop+i*creditPitch};nextCredit=360;creditElapsed=0;}
 void advanceCredits(Uint64 elapsed){if(screen!=21)return;creditElapsed+=elapsed;while(creditElapsed>=50){creditElapsed-=50;for(auto&r:creditRows)--r.y;if(creditRows[0].y<=creditTop){if(nextCredit<546){for(int i=0;i<14;i++)creditRows[i]=creditRows[i+1];creditRows[14]={nextCredit++,creditRows[13].y+creditPitch};}else if(creditRows[14].y<=creditTop){const auto remainder=creditElapsed;resetCredits();creditElapsed=remainder;}}}}
 // Original level IDs identify supported scenes; progression stays independent.
 static int implementedLevel(int campaign,int level){return campaign==4&&level>=0&&level<2?24+level:campaign==0&&level>=0&&level<3?level:-1;}
 static int campaignForScreen(int n){return n==2?4:n==24?5:n>=3&&n<=6?n-3:-1;}
 bool campaignEnabled(int era)const{if(era==4||era==5||era==0)return true;for(int i=era-1;i<3;i++)if(progress[i]>5)return true;return false;}
 void setupProgression(){if(screen==1){for(auto&w:widgets)if(w.d.type==13){int era=w.d.id==10?5:w.d.id==15?4:w.d.id-11;w.enabled=campaignEnabled(era);w.normalFrame=w.frame=w.enabled?0:3;}}
  int era=campaignForScreen(screen);if(era>=0){selectedCampaign=era;int first=screen==2?21:screen==24?315:41+(screen-3)*10;for(auto&w:widgets)if(w.d.type==12){int level=w.d.id-first;w.enabled=era>=4||unsigned(level)<=progress[era]||(unlockCampaign&&implementedLevel(era,level)>=0);bool complete=era>=4?(progress[era]&(1u<<(level*4)))!=0:unsigned(level)<progress[era];w.normalFrame=w.frame=!w.enabled?3:complete?0:4;}}}

 static std::vector<unsigned char> read(const fs::path&p,size_t n){std::ifstream f(p,std::ios::binary);std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{});if(b.size()!=n)throw std::runtime_error("Invalid asset: "+p.string());return b;}
 std::array<MenuGlyph,256> helpGlyphs{};std::vector<unsigned char> helpPixels;int helpLineHeight=0;
 int helpWidth(const std::string& text)const{int width=0;for(unsigned char c:text)width+=helpGlyphs[c].width;return width;}
 void drawHelp(std::vector<unsigned char>& target,const Def& strip)const{int left=strip.x+(strip.w>>1)-(helpWidth(help)>>1);const int top=strip.y+(strip.h>>1)-(helpLineHeight>>1);for(unsigned char c:help){const auto& glyph=helpGlyphs[c];for(int y=0;y<glyph.height;y++)for(int x=0;x<glyph.width;x++){const int dx=left+x,dy=top+y;const auto color=helpPixels[glyph.offset+size_t(y)*glyph.width+x];if(color&&dx>=std::max(0,strip.x)&&dx<std::min(640,strip.x+strip.w)&&dy>=std::max(0,strip.y)&&dy<std::min(480,strip.y+strip.h))target[size_t(dy)*640+dx]=color;}left+=glyph.width;}}
 explicit Menu(const fs::path&p):assetRoot(p){const auto metadata=read(p/"newhead-glyphs.bin",2048);helpPixels=read(p/"newhead-pixels.idx",97604);for(size_t i=0;i<helpGlyphs.size();i++){const auto* b=metadata.data()+i*8;auto& glyph=helpGlyphs[i];glyph.width=int(b[0])|(int(b[1])<<8);glyph.height=int(b[2])|(int(b[3])<<8);glyph.offset=uint32_t(b[4])|(uint32_t(b[5])<<8)|(uint32_t(b[6])<<16)|(uint32_t(b[7])<<24);if(glyph.width<1||glyph.width>64||glyph.height<1||glyph.height>64||glyph.offset>helpPixels.size()||size_t(glyph.width)*glyph.height>helpPixels.size()-glyph.offset)throw std::runtime_error("Invalid original menu glyph");helpLineHeight=std::max(helpLineHeight,glyph.height);}palette=read(p/"palette.rgb",768);for(int i=0;i<10;i++)cursors[i]=read(p/("cursor_"+std::to_string(i)+".idx"),1296);loadScreen(0);}
 Widget& widget(int id){for(auto&w:widgets)if(w.d.id==id)return w;throw std::runtime_error("Missing widget");}
 void cancelDrag(){left=false;dragKnob=-1;}
 void loadScreen(int next){requestedLevel=-1;cancelDrag();screen=next;auto p=screen==11?assetRoot/"sound-options":screen==0?assetRoot:assetRoot/("screen-"+std::to_string(screen));base=read(p/"base.idx",640*480);widgets.clear();auto add=[&](Def d){Widget w;w.d=d;for(int i=0;i<d.count;i++)w.frames.push_back(read(p/("widget_"+std::to_string(d.id)+"_"+std::to_string(i)+".idx"),d.w*d.h));widgets.push_back(std::move(w));};if(screen==11){for(auto d:soundDefs)add(d);widget(101).d.x=186+int(208*musicVolume/100.0);widget(105).d.x=186+int(208*fxVolume/100.0);}else if(screen==0){for(auto d:defs)add(d);if(tough)widget(3).frame=2;}else{switch(screen){
 case 1:for(auto d:screen1Defs)add(d);break;case 2:for(auto d:screen2Defs)add(d);break;case 3:for(auto d:screen3Defs)add(d);break;case 4:for(auto d:screen4Defs)add(d);break;case 5:for(auto d:screen5Defs)add(d);break;case 6:for(auto d:screen6Defs)add(d);break;case 21:for(auto d:screen21Defs)add(d);break;case 24:for(auto d:screen24Defs)add(d);break;default:throw std::runtime_error("Unsupported menu screen");}setupProgression();if(screen==21)resetCredits();}hover=-1;left=false;hoverOverlay=true;emblem=0;help.clear();notice.clear();}
 //4122c0 wraps at the current type16 widget frame count (10 or20).
 void advanceEmblem(){for(const auto& w:widgets)if(w.d.type==16){emblem=(emblem+1)%int(w.frames.size());return;}}
 int hit(float x,float y)const{auto contains=[&](size_t i){auto d=widgets[i].d;return x>=d.x&&x<=d.x+d.w&&y>=d.y&&y<=d.y+d.h;};if(screen==11){for(size_t i=0;i<widgets.size();i++)if(widgets[i].d.type!=7&&contains(i))return int(i);for(size_t i=0;i<widgets.size();i++)if(widgets[i].d.type==7&&contains(i))return int(i);}else for(size_t i=0;i<widgets.size();i++)if(contains(i))return int(i);return -1;}
 bool clickable(int i)const{return i>=0&&widgets[i].enabled&&widgets[i].d.id!=332&&widgets[i].d.type!=16&&widgets[i].d.type!=8;}
 void updateHelp(){if(confirm)return;if(hover<0)return;auto&w=widgets[hover];int id=w.d.id;if(id==332)id=screen==0?323:screen==1?324:screen==2?325:screen==3?326:screen==4?327:screen==5?328:screen==6?329:screen==21?334:311;help=screen==11?soundText(id):screen==0?originalText(id==3&&tough?350:id):campaignCreditsText(id);}
 void motion(float x,float y){mx=int(x);my=int(y);if(dragKnob>=0)return;int next=hit(x,y);if(next!=hover){if(!confirm&&clickable(next)&&sound)sound(3);if(clickable(hover)){auto&w=widgets[hover];w.frame=w.d.type==1?(tough?2:0):w.normalFrame;w.opaque=w.d.type!=4&&w.d.type!=7;}hover=next;hoverOverlay=true;updateHelp();}}
 void action(int id){notice.clear();if(screen==11){if(id==109)loadScreen(0);return;}
  if(screen==21){if(id==302)loadScreen(0);return;}
  if(screen==1){if(id==18){loadScreen(0);return;}if(id>=10&&id<=15){int era=id==10?5:id==15?4:id-11;if(!campaignEnabled(era))return;selectedCampaign=era;loadScreen(era==4?2:era==5?24:era+3);return;}notice="Native save/load is not available yet.";return;}
  if(campaignForScreen(screen)>=0){int back=screen==2?29:screen==24?312:47+(screen-3)*10;if(id==back){loadScreen(1);return;}auto&w=widget(id);if(w.d.type==12){if(!w.enabled)return;selectedLevel=id-(screen==2?21:screen==24?315:41+(screen-3)*10);requestedLevel=implementedLevel(selectedCampaign,selectedLevel);if(requestedLevel<0)notice="This mission is not reconstructed yet.";}else notice="Native save/load is not available yet.";std::cout<<notice<<std::endl;return;}
  if(id==3){tough=!tough;updateHelp();}else if(id==5){confirm=true;help=originalText(346);}else if(id==0||id==2||id==4){destination=id==0?1:id==2?11:21;loadScreen(destination);}}
 void button(bool down){if(confirm)return;if(!down&&dragKnob>=0){heldTick();cancelDrag();motion(float(mx),float(my));return;}left=down;if(down&&screen==11&&hover>=0&&(widgets[hover].d.id==101||widgets[hover].d.id==105))dragKnob=widgets[hover].d.id;if(!clickable(hover)){if(!down&&hover>=0&&!widgets[hover].enabled&&(widgets[hover].d.type==12||widgets[hover].d.type==13)&&sound)sound(2);return;}auto&w=widgets[hover];if(w.d.type==12||w.d.type==13){if(sound)sound(down?0:1);if(down){w.frame=w.d.type==12&&w.normalFrame==4?5:2;hoverOverlay=false;}else{int id=w.d.id;w.frame=w.normalFrame;hoverOverlay=true;action(id);}return;}if(screen==11&&w.d.type!=0){if(!down){int id=w.d.id;if(w.d.type==5||w.d.type==6)adjustArrow(id==102||id==103?101:105,w.d.type==5?1:-1);if(w.d.type==7){int knob=id==104?101:105;widget(knob).d.x=mx;adjustArrow(knob,1);}}return;}if(sound){if(down&&((w.d.type==0&&w.frame!=2)||(w.d.type==1&&(w.frame==0||w.frame==2))))sound(0);if(!down&&(w.d.type==0||(w.d.type==1&&(w.frame==3||w.frame==4))))sound(1);}hoverOverlay=!down;if(down){w.frame=w.d.type==1?(tough?4:3):2;}else{if(w.d.type==1)w.frame=tough?0:2;else w.frame=w.normalFrame;w.opaque=true;action(w.d.id);}}
 void applyVolume(int knob,int value,bool preview){if(preview&&knob==105&&sound)sound(0);if(knob==105){fxVolume=std::clamp(value,0,100);if(volumeChanged)volumeChanged(fxVolume);}else musicVolume=std::clamp(value,0,100);}
 void adjustArrow(int knob,int dir){auto&w=widget(knob);w.d.x=std::clamp(w.d.x+dir*4,186,394);int v=(w.d.x-186+(dir>0?58:0))*100/266;applyVolume(knob,v,true);}
 void heldTick(){if(screen!=11||!left||dragKnob<0)return;int id=dragKnob;auto&w=widget(id);int x=std::clamp(mx-29,186,394);if(x!=w.d.x){w.d.x=x;applyVolume(id,(x-186)*100/208,false);}}
 void loadSettings(const fs::path&p){std::ifstream f(p);std::string line;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line=="WIDE1610=0")wide1610=false;else if(line=="WIDE1610=1")wide1610=true;if(line=="FULLSCREEN=0")fullscreen=false;else if(line=="FULLSCREEN=1")fullscreen=true;if(line=="WIDESCREEN=0")widescreen=false;else if(line=="WIDESCREEN=1")widescreen=true;if(line=="SMOOTHMOTION=0")smoothMotion=false;else if(line=="SMOOTHMOTION=1")smoothMotion=true;for(auto key:{"FXVOL=","AUDIOVOL="})if(line.rfind(key,0)==0){auto value=line.substr(std::char_traits<char>::length(key));try{size_t used=0;int n=std::stoi(value,&used);if(used==value.size()&&n>=0&&n<=100){if(key[0]=='F')fxVolume=n;else musicVolume=n;}}catch(...) {}}}if(widescreen)wide1610=true;}
 void saveSettings(const fs::path&p)const{std::ofstream f(p);if(!f)throw std::runtime_error("Cannot save prototype settings");f<<"[SOUND]\nFXVOL="<<fxVolume<<"\nAUDIOVOL="<<musicVolume<<"\n[DISPLAY]\nSMOOTHMOTION="<<(smoothMotion?1:0)<<"\nWIDESCREEN="<<(widescreen?1:0)<<"\nFULLSCREEN="<<(fullscreen?1:0)<<"\nWIDE1610="<<(wide1610?1:0)<<"\n";if(!f)throw std::runtime_error("Cannot write prototype settings");}
 void answer(bool yes){if(!confirm)return;confirm=false;if(yes)quit=true;else{help=originalText(5);notice.clear();}}
 static void blit(std::vector<unsigned char>&dst,const std::vector<unsigned char>&src,int x,int y,int w,int h,bool opaque){for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){int dx=x+xx,dy=y+yy;auto v=src[yy*w+xx];if(dx>=0&&dx<640&&dy>=0&&dy<480&&(opaque||v))dst[dy*640+dx]=v;}}
 std::vector<unsigned char> compose(bool withCursor=false)const{auto b=base;for(auto&w:widgets){int frame=w.d.type==16?emblem:w.frame;blit(b,w.frames[frame],w.d.x,w.d.y,w.d.w,w.d.h,w.opaque||(w.d.type==16&&emblem!=0));if(&w== (hover>=0?&widgets[hover]:nullptr)&&clickable(hover)&&w.d.type!=7&&hoverOverlay)blit(b,w.frames[1],w.d.x,w.d.y,w.d.w,w.d.h,false);}for(const auto& w:widgets)if(w.d.id==332)drawHelp(b,w.d);if(withCursor)blit(b,cursors[cursor],std::clamp(mx,0,604),std::clamp(my,0,444),36,36,false);return b;}
};
void require(bool ok,const char*message){if(!ok)throw std::runtime_error(message);}
int selftest(Menu&m){int checks=0;auto check=[&](bool b){require(b,"self-test failure");checks++;};
 for(size_t i=0;i<m.widgets.size();i++){auto d=m.widgets[i].d;check(m.hit(d.x,d.y)==int(i));check(m.hit(d.x+d.w,d.y+d.h)==int(i));}
 check(m.hit(-1,-1)==-1);check(m.hit(640,480)==-1);
 m.motion(400,150);m.button(true);check(m.widgets[m.hover].frame==3);m.button(false);check(m.tough&&m.widgets[m.hover].frame==2);m.button(true);check(m.widgets[m.hover].frame==4);m.motion(0,0);check(m.tough);m.motion(400,150);m.button(true);m.button(false);check(!m.tough);
 m.motion(60,150);m.button(true);check(m.widgets[m.hover].frame==2);m.button(false);check(m.destination==1&&m.screen==1);m.motion(300,380);m.button(false);m.motion(400,250);m.button(false);check(m.destination==11);m.motion(290,350);m.button(false);m.motion(60,250);m.button(false);check(m.destination==21&&m.screen==21);m.motion(200,390);m.button(false);
 m.motion(260,350);m.button(false);check(m.confirm&&m.help==originalText(346));m.answer(false);check(!m.confirm&&!m.quit);m.button(false);m.answer(true);check(m.quit);
 std::cout<<checks<<" native behavior checks passed\n";return 0;}
int soundEventTests(const fs::path&assets){Menu m(assets);std::vector<int>events;m.sound=[&](int id){events.push_back(id);};int checks=0;auto check=[&](bool b){require(b,"Menu sound hook check failed");checks++;};
 m.motion(60,150);m.motion(61,151);check(events==std::vector<int>{3});m.button(true);m.button(false);check(events==std::vector<int>({3,0,1}));m.loadScreen(0);
 events.clear();m.motion(280,40);m.motion(100,440);m.motion(0,0);check(events.empty());
 m.motion(400,150);m.button(true);m.button(false);check(events==std::vector<int>({3,0,1}));
 events.clear();m.button(true);m.motion(0,0);m.button(false);check(events==std::vector<int>{0});
 m.motion(260,350);m.button(true);m.button(false);events.clear();m.motion(60,150);m.button(true);m.button(false);check(events.empty());
 std::cout<<checks<<" menu sound event checks passed\n";return 0;}
int soundOptionsTests(const fs::path&home){Menu m(home/"assets");int checks=0;auto check=[&](bool b,const char*why){require(b,why);checks++;};std::vector<int>sounds,volumes;m.sound=[&](int id){sounds.push_back(id);};m.volumeChanged=[&](int n){volumes.push_back(n);};
 m.tough=true;m.motion(400,250);m.button(true);m.button(false);check(m.screen==11&&m.widgets.size()==11,"Navigation/resource structure");check(m.widget(101).d.x==342&&m.widget(105).d.x==342,"Initial percent positioning");
 check(m.hit(342,262)>=0&&m.widgets[m.hit(342,262)].d.id==105,"Knob priority over track");check(m.widgets[m.hit(186,178)].d.id==104,"Track hitbox");
 m.motion(480,280);sounds.clear();m.button(true);m.button(false);check(m.widget(105).d.x==346&&m.fxVolume==81,"Original up formula");check(sounds==std::vector<int>{0},"FX preview without invented button clicks");
 m.motion(150,280);m.button(false);check(m.widget(105).d.x==342&&m.fxVolume==58,"Original down formula differs from up");
 m.motion(350,280);m.button(true);for(int x=350;x<=423;x++){m.motion(float(x),280);m.heldTick();}check(m.fxVolume==100&&m.widget(105).d.x==394,"Drag upper endpoint");m.button(false);
 m.motion(400,280);m.button(true);for(int x=400;x>=215;x--){m.motion(float(x),280);m.heldTick();}check(m.fxVolume==0&&m.widget(105).d.x==186,"Drag lower endpoint");m.button(false);
 m.motion(250,195);m.button(false);check(m.musicVolume==47&&m.widget(101).d.x==254,"Track release position and original up formula");
 check(!volumes.empty()&&volumes.back()==0,"Live FX callback");check(MenuAudio::gainFor(0)==0.0f&&MenuAudio::gainFor(75)==(100.0f/127.0f)*(95.0f/127.0f),"Original gain quantization");
 m.motion(290,350);m.button(true);m.button(false);check(m.screen==0&&m.tough&&m.widget(3).frame==2,"Return preserves difficulty and original state");m.motion(400,250);m.button(false);check(m.screen==11&&m.fxVolume==0&&m.musicVolume==47,"Return retains values");
 // Captured drag stays with the pressed knob regardless of vertical drift or hit target.
 for(int knob:{101,105}){Menu drag(home/"assets");drag.loadScreen(11);int y=knob==101?195:280;int other=knob==101?105:101;int otherValue=knob==101?drag.fxVolume:drag.musicVolume;
  drag.motion(350,float(y));drag.button(true);drag.motion(423,-100);drag.heldTick();check(drag.dragKnob==knob&&drag.widget(knob).d.x==394,"Drag above knob and fast horizontal motion");
  drag.motion(215,600);drag.heldTick();check(drag.widget(knob).d.x==186,"Drag below screen to lower endpoint");
  drag.motion(423,float(knob==101?280:195));drag.heldTick();check(drag.widget(knob).d.x==394&&drag.widget(other).d.x==342&&(knob==101?drag.fxVolume:drag.musicVolume)==otherValue,"Drag cannot switch to other slider");
  drag.motion(300,float(y));drag.button(false);check(drag.dragKnob==-1&&!drag.left&&drag.widget(knob).d.x==271&&(knob==101?drag.musicVolume:drag.fxVolume)==40,"Release applies final position without track action");
  drag.motion(450,float(y));drag.heldTick();check(drag.widget(knob).d.x==271,"Released drag stops updating");
  drag.motion(290,float(y));drag.button(true);drag.motion(290,350);drag.button(false);check(drag.screen==11&&drag.dragKnob==-1,"Release over return does not activate it");
  drag.motion(float(drag.widget(knob).d.x+29),float(y));drag.button(true);int before=drag.widget(knob).d.x;drag.cancelDrag();drag.motion(423,-1);drag.heldTick();check(drag.dragKnob==-1&&drag.widget(knob).d.x==before,"Focus-loss cancellation stops drag");
  drag.motion(float(before+29),float(y));drag.button(true);drag.loadScreen(0);check(drag.dragKnob==-1&&!drag.left,"Screen transition clears drag");
  Menu unpressed(home/"assets");unpressed.loadScreen(11);unpressed.motion(350,float(y));unpressed.motion(423,-100);unpressed.heldTick();check(unpressed.widget(knob).d.x==342,"Hover without press does not drag");
 }
 auto config=home/"tests/settings-roundtrip.ini";check(m.smoothMotion,"New settings enable accepted smooth motion by default");check(m.widescreen&&m.fullscreen&&m.wide1610,"New settings default to requested fullscreen16:10");m.widescreen=true;m.saveSettings(config);Menu reread(home/"assets");reread.loadSettings(config);check(reread.widescreen&&reread.fullscreen,"Saved widescreen/fullscreen settings survive frontend reload");reread.fullscreen=false;reread.widescreen=false;reread.saveSettings(config);Menu windowed(home/"assets");windowed.loadSettings(config);check(!windowed.fullscreen&&!windowed.widescreen,"Explicit windowed4:3 settings survive reload");windowed.widescreen=true;windowed.wide1610=true;windowed.saveSettings(config);Menu ten(home/"assets");ten.loadSettings(config);check(ten.widescreen&&ten.wide1610&&!ten.fullscreen,"16:10 selection persists independently of borderless fullscreen");check(reread.fxVolume==0&&reread.musicVolume==47,"Local configuration roundtrip");check(reread.smoothMotion,"Enabled smooth motion persists with existing sound settings");TrainingSceneHost settingsHost;settingsHost.smoothMotion=m.smoothMotion;settingsHost.smoothMotionChanged=[&](bool enabled){m.smoothMotion=enabled;m.saveSettings(config);};settingsHost.toggleSmoothMotion();Menu disabled(home/"assets");disabled.loadSettings(config);check(!disabled.smoothMotion&&disabled.fxVolume==0&&disabled.musicVolume==47,"Pause setting callback persists Off without changing audio");settingsHost.toggleSmoothMotion();Menu enabled(home/"assets");enabled.loadSettings(config);check(enabled.smoothMotion,"Pause setting callback can persist On again");{std::ofstream f(home/"tests/settings-invalid.ini");f<<"FXVOL=-1\nAUDIOVOL=101\nSMOOTHMOTION=2\nSMOOTHMOTION=-1\n";}Menu invalid(home/"assets");invalid.loadSettings(home/"tests/settings-invalid.ini");check(invalid.fxVolume==75&&invalid.musicVolume==75,"Reject invalid persisted ranges");check(invalid.smoothMotion,"Malformed smoothing values retain the enabled default");{std::ofstream f(home/"tests/settings-invalid.ini");f<<"FXVOL=35\r\nAUDIOVOL=45\r\n";}Menu legacy(home/"assets");legacy.loadSettings(home/"tests/settings-invalid.ini");check(legacy.smoothMotion&&legacy.fxVolume==35&&legacy.musicVolume==45,"Old sound-only settings upgrade to smoothing On without losing audio");
 {std::ofstream f(home/"tests/settings-invalid.ini");f<<"WIDESCREEN=1\nWIDE1610=0\nSMOOTHIMAGE=1\n";}Menu oldDisplay(home/"assets");oldDisplay.loadSettings(home/"tests/settings-invalid.ini");check(oldDisplay.widescreen&&oldDisplay.wide1610,"Legacy widescreen settings normalize to the single laptop16:10 option and ignore removed image filtering");
 std::cout<<checks<<" Sound Options checks passed\n";return 0;}
#include "campaign-credits-tests.h"
bool enterScene(Menu& menu,MenuAudio& audio,const fs::path& home,SDL_Window* window,SDL_Renderer* renderer,bool verifyOpening=false,bool flamethrowerDemo=false,const std::string& preview="",int smoothMotion=-1){
 const bool training=preview.empty()&&menu.requestedLevel==24;const bool training2=preview.empty()&&menu.requestedLevel==25;
 const std::string source=preview.empty()?(menu.requestedLevel>=0&&menu.requestedLevel<3?"L:"+std::to_string(menu.requestedLevel):training2?"L:25":""):preview;
 if(!training&&source.empty()){menu.requestedLevel=-1;menu.notice="This mission is not reconstructed yet.";return false;}
 menu.requestedLevel=-1;menu.cancelDrag();audio.stop();
 TrainingSceneHost host{window,renderer,menu.fxVolume,verifyOpening,false,flamethrowerDemo,-1,{}};host.pauseSound=[&audio](int event){audio.event(event);};host.fullscreen=menu.fullscreen;host.fullscreenChanged=[&](bool enabled){menu.fullscreen=enabled;if(!verifyOpening)menu.saveSettings(home/"native-settings.ini");};host.wide1610=menu.wide1610;host.widescreen=menu.widescreen;host.widescreenChanged=[&](bool enabled,bool ten){menu.widescreen=enabled;menu.wide1610=ten;GameplayWindow::fit(window,enabled,ten);if(!verifyOpening)menu.saveSettings(home/"native-settings.ini");};host.smoothMotion=smoothMotion<0?menu.smoothMotion:bool(smoothMotion);host.smoothMotionChanged=[&](bool enabled){menu.smoothMotion=enabled;if(!verifyOpening)menu.saveSettings(home/"native-settings.ini");};
 SDL_SetWindowTitle(window,training2?"Tanktics - Training 2":source=="L:2"?"Tanktics - Stone Age 3":source=="L:1"?"Tanktics - Stone Age 2":!source.empty()?"Tanktics - Stone Age 1":flamethrowerDemo?"Tanktics - Flamethrower demo":"Tanktics - Training 1");
 // Temporary pointer until the original crane ground-shadow targeting is ported.
 require(SDL_ShowCursor(),SDL_GetError());
 const int result=training?playTrainingScene(host):playLevelPreview(host,source,verifyOpening);menu.smoothMotion=host.smoothMotion;menu.widescreen=host.widescreen;menu.wide1610=host.wide1610;
 // The scene borrows this renderer and never destroys the frontend's SDL state.
 require(SDL_SetRenderTarget(renderer,nullptr),SDL_GetError());require(SDL_SetRenderViewport(renderer,nullptr),SDL_GetError());require(SDL_SetRenderClipRect(renderer,nullptr),SDL_GetError());
 require(SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());
 SDL_SetWindowTitle(window,"Tanktics");SDL_HideCursor();
 SDL_FlushEvents(SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP);
 if(result==0&&(training||training2))menu.recordTrainingResult(menu.selectedLevel,host.winner,flamethrowerDemo);else if(result==0&&preview.empty())menu.recordCampaignResult(menu.selectedCampaign,menu.selectedLevel,host.winner,flamethrowerDemo);
 menu.loadScreen(0);menu.motion(-1,-1);menu.quit=host.quitRequested;
 audio.setVolume(menu.fxVolume);
 if(result)menu.notice="World could not start: "+host.error;
 return result==0;
}
void gameplayWindowTests(SDL_Window* window){
 int checks=0;auto check=[&](bool ok,const char* why){require(ok,why);++checks;};
 int originalWidth=0,originalHeight=0;require(SDL_GetWindowSize(window,&originalWidth,&originalHeight),SDL_GetError());for(int aspect:{0,1,2,0,1,2}){const bool wide=aspect!=0,ten=aspect==2;GameplayWindow::apply(window,false,wide,ten);int width=0,height=0;check(SDL_GetWindowSize(window,&width,&height)&&std::abs(width-height*(wide?(ten?16.0/10:16.0/9):4.0/3))<=1&&height==originalHeight,"Repeated aspect switches preserve window height and selected proportions");}
 GameplayWindow::apply(window,true,true);check((SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0,"Actual SDL window enters desktop fullscreen");GameplayWindow::fit(window,true,true);GameplayWindow::apply(window,false,true);check(!(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN),"Fullscreen toggle restores a window");int width=0,height=0;check(SDL_GetWindowSize(window,&width,&height)&&std::abs(width-height*16.0/9)<=1&&height==originalHeight,"Leaving fullscreen after an aspect change restores window height and shape");
 SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_F11;check(GameplayWindow::fullscreenKey(e),"F11 toggles fullscreen");e.key.repeat=true;check(!GameplayWindow::fullscreenKey(e),"Held fullscreen key cannot flicker modes");e.key.repeat=false;e.key.key=SDLK_RETURN;e.key.mod=SDL_KMOD_ALT;check(GameplayWindow::fullscreenKey(e),"Alt Enter shares the fullscreen toggle");std::cout<<checks<<" native window aspect/fullscreen checks passed\n";
}
int levelIntegrationTests(Menu& menu,MenuAudio& audio,const fs::path& home,SDL_Window* window,SDL_Renderer* renderer){
 menu.wide1610=true; // User-selected widescreen mode is the laptop16:10 aspect.
 gameplayWindowTests(window);
 int checks=0;auto check=[&](bool b,const char* why){require(b,why);++checks;};const auto progress=menu.progress;const auto id=SDL_GetWindowID(window);
 auto click=[&](int widget){const auto d=menu.widget(widget).d;menu.motion(float(d.x+d.w/2),float(d.y+d.h/2));menu.button(true);menu.button(false);};
 menu.fxVolume=37;menu.musicVolume=43;menu.tough=true;
 auto* probe=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,1,1);require(probe,SDL_GetError());
 for(int visit=0;visit<2;visit++){
  check(menu.screen==0&&menu.requestedLevel<0,"Initial/returned main menu has no stale scene request");
  click(0);click(11);check(menu.screen==3&&menu.selectedCampaign==0,"Normal campaign navigation reaches Stone Age");
  click(42);check(menu.requestedLevel<0,"Locked Stone Age levels cannot enqueue a scene");
  click(41);check(menu.requestedLevel==0&&menu.selectedLevel==0&&menu.notice.empty(),"Normal Stone Age 1 release requests the source level");
  const bool started=enterScene(menu,audio,home,window,renderer,true);if(!started)throw std::runtime_error("Campaign-launched source simulation: "+menu.notice);check(started,"Campaign-launched source simulation runs and exits");
  check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1,"Source exit restores clean main menu input and consumes request");
  check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough,"Source visits preserve progression/settings without awarding completion");
  check(SDL_GetWindowID(window)==id&&audio.ready()&&!SDL_CursorVisible()&&!SDL_GetWindowRelativeMouseMode(window),"Source visits retain frontend window/audio/custom cursor and restore absolute menu input");
  check(SDL_UpdateTexture(probe,nullptr,"\0\0\0\0",4)&&SDL_RenderTexture(renderer,probe,nullptr,nullptr)&&SDL_RenderPresent(renderer),"Frontend texture survives source exit/re-entry");
 }
 check(!enterScene(menu,audio,home,window,renderer)&&menu.requestedLevel<0&&audio.ready(),"Empty scene request cannot reopen a stale source/Training level");
 SDL_DestroyTexture(probe);std::cout<<checks<<" original-level/menu lifecycle checks passed\n";return 0;
}
int trainingIntegrationTests(Menu& menu,MenuAudio& audio,const fs::path& home,SDL_Window* window,SDL_Renderer* renderer,bool smoothMotion=false){
 menu.wide1610=false; // Keep this scripted9/off/on sequence explicit.
 int checks=0;auto check=[&](bool value,const char* why){require(value,why);checks++;};
 auto click=[&](int id){auto d=menu.widget(id).d;menu.motion(float(d.x+d.w/2),float(d.y+d.h/2));menu.button(true);menu.button(false);};
 menu.fxVolume=37;menu.musicVolume=43;menu.tough=true;const auto progress=menu.progress;
 const Uint32 id=SDL_GetWindowID(window);SDL_Texture* probe=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,1,1);require(probe,SDL_GetError());
 for(int visit=0;visit<2;visit++){
  click(0);click(15);click(23);check(menu.requestedLevel<0&&!menu.notice.empty(),"Unimplemented Training levels do not launch another supported scene");
  click(21);check(menu.requestedLevel==24&&menu.selectedCampaign==4&&menu.selectedLevel==0,"Campaign menu requests only Training 1");
  check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Embedded Training opening and Escape return");
  check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1,"Return restores clean main menu input");
  check(!SDL_CursorVisible(),"Return restores the menu's custom cursor without a system pointer");
  check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough,"Return preserves settings/difficulty and awards no progress");
  check(SDL_GetWindowID(window)==id&&(SDL_WasInit(SDL_INIT_VIDEO)&SDL_INIT_VIDEO),"Training preserves frontend window and SDL video");
  check(SDL_UpdateTexture(probe,nullptr,"\0\0\0\0",4)&&SDL_RenderTexture(renderer,probe,nullptr,nullptr)&&SDL_RenderPresent(renderer),"Frontend texture survives scene exit");
  check(audio.ready()&&audio.playClip(0),"Menu audio restored after scene audio closes");
 }
 for(int visit=0;visit<2;visit++){click(0);click(15);click(22);check(menu.requestedLevel==25&&menu.selectedCampaign==4&&menu.selectedLevel==1,"Original Training2 widget requests its own source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training2 original opening, shared sidebar/pause/Enter and menu handoff");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training2 exit restores same frontend window and clean menu input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training2 review visits preserve progression/settings and frontend audio/cursor ownership");}
 {const auto before=menu.progress;menu.progress[0]=1;for(int visit=0;visit<2;visit++){click(0);click(11);click(42);check(menu.requestedLevel==1&&menu.selectedCampaign==0&&menu.selectedLevel==1,"Unlocked original second campaign widget requests its own source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"StoneAge2 actual briefing skip sidebar pause and menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Second campaign exits restore the same frontend window and clean input");check(menu.progress[0]==1&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Opening/exiting second campaign awards no win and retains frontend settings/audio/cursor");}menu.progress=before;}
 {const auto before=menu.progress;menu.progress[0]=2;for(int visit=0;visit<2;visit++){click(0);click(11);click(43);check(menu.requestedLevel==2&&menu.selectedCampaign==0&&menu.selectedLevel==2,"Unlocked original third campaign widget requests its own source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"StoneAge3 original opening Enter sidebar pause and menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Third campaign exits restore original frontend window and clean input");check(menu.progress[0]==2&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Opening and exiting third stage awards no win and preserves frontend audio settings cursor");}menu.progress=before;}
 SDL_Event close{};close.type=SDL_EVENT_QUIT;require(SDL_PushEvent(&close),SDL_GetError());
 menu.requestedLevel=24;menu.selectedCampaign=4;menu.selectedLevel=0;
 check(enterScene(menu,audio,home,window,renderer)&&menu.quit,"Window close requests application exit instead of reopening gameplay");
 check(menu.progress==progress&&SDL_GetWindowID(window)==id,"Window-close handoff preserves progress and frontend ownership");
  Menu outcome(home/"assets");const auto initial=outcome.progress[4];check(!outcome.recordTrainingResult(0,-1,false)&&!outcome.recordTrainingResult(0,1,false)&&!outcome.recordTrainingResult(0,0,true)&&outcome.progress[4]==initial,"Exit, loss and explicit combat demo award no Training progress");
  check(outcome.recordTrainingResult(0,0,false)&&outcome.progress[4]==(initial|1u),"Recovered player-zero win marks Training 1 complete in the source mask");outcome.loadScreen(2);check(outcome.widget(21).normalFrame==0,"Training 1 shows completed artwork after a genuine win result");check(!outcome.recordTrainingResult(1,-1,false)&&!outcome.recordTrainingResult(1,1,false)&&!outcome.recordTrainingResult(1,0,true),"Training2 exits/loss/demo cannot award completion");check(outcome.recordTrainingResult(1,0,false)&&outcome.progress[4]==(initial|0x11u),"Training2 genuine player-zero result marks its own original completion bit");outcome.loadScreen(2);check(outcome.widget(22).normalFrame==0,"Training2 completion uses original completed widget artwork");
 SDL_DestroyTexture(probe);std::cout<<checks<<" menu/Training lifecycle checks passed\n";return 0;
}
// Interactive launches log locally; test/capture modes retain their piped output.
struct RuntimeLog {
 std::ofstream file;std::streambuf*out=nullptr,*err=nullptr;
 void open(const fs::path&p){file.open(p,std::ios::trunc);if(!file)throw std::runtime_error("Cannot open runtime log: "+p.string());out=std::cout.rdbuf(file.rdbuf());err=std::cerr.rdbuf(file.rdbuf());std::cout<<"Tanktics native menu startup\n"<<std::flush;}
 ~RuntimeLog(){if(out){std::cout.flush();std::cerr.flush();std::cout.rdbuf(out);std::cerr.rdbuf(err);}}
};
static void SDLCALL runtimeSDLLog(void*,int,SDL_LogPriority,const char*message){std::cerr<<message<<'\n';}
int main(int argc,char**argv){RuntimeLog log;bool interactive=true;for(int i=1;i<argc;i++){std::string arg=argv[i];if(arg=="--startup-test"||arg=="--level-loading-test"||arg=="--world-self-test"||arg=="--world-seeking-test"||arg=="--world-tree-combat-test"||arg=="--world-tank-audio-test"||arg=="--world-boat-navigation-test"||arg=="--world-command-queue-test"||arg=="--stoneage2-course-test"||arg=="--stoneage3-mission-test"||arg=="--world-weapon18-test"||arg=="--training-integration-test"||arg=="--menus-test"||arg=="--verify-menus"||arg=="--verify"||arg=="--verify-sound"||arg=="--self-test"||arg=="--sound-options-test"||arg=="--audio-test")interactive=false;}try{
  fs::path home=fs::absolute(argv[0]).parent_path().parent_path(),captures=home/"screenshots";std::string previewLevel;int smoothMotion=-1;for(int i=1;i<argc;i++){if(std::string(argv[i])=="--smooth-motion")smoothMotion=1;if(std::string(argv[i])=="--no-smooth-motion")smoothMotion=0;}bool levelTest=false,startupTest=false,previewRequested=false;bool verify=false,test=false,verifySound=false,verifyMenus=false,integrationTest=false,flamethrowerDemo=false;if(interactive){log.open(home/"tanktics.log");SDL_SetLogOutputFunction(runtimeSDLLog,nullptr);}for(int i=1;i<argc;i++){if(std::string(argv[i])=="--level-preview"){require(i+1<argc,"Expected original level selector");previewLevel=argv[++i];require(previewLevel=="L:0"||previewLevel=="L:1"||previewLevel=="L:2"||previewLevel=="L:24","Unsupported level preview");previewRequested=true;}if(std::string(argv[i])=="--startup-test")startupTest=true;if(std::string(argv[i])=="--level-loading-test")levelTest=true;if(std::string(argv[i])=="--world-self-test")return trainingSceneSelfTest();if(std::string(argv[i])=="--world-seeking-test")return trainingSceneSelfTest(true);if(std::string(argv[i])=="--world-tree-combat-test")return trainingSceneCombatTest();if(std::string(argv[i])=="--world-tank-audio-test")return trainingSceneTankAudioTest();if(std::string(argv[i])=="--world-boat-navigation-test")return trainingSceneBoatNavigationTest();if(std::string(argv[i])=="--world-command-queue-test")return trainingSceneCommandQueueTest();if(std::string(argv[i])=="--stoneage2-course-test")return trainingSceneStoneAge2CourseTest();if(std::string(argv[i])=="--stoneage3-mission-test")return trainingSceneStoneAge3MissionTest();if(std::string(argv[i])=="--world-weapon18-test")return trainingSceneWeapon18Test();if(std::string(argv[i])=="--training-integration-test")integrationTest=true;if(std::string(argv[i])=="--flamethrower-demo")flamethrowerDemo=true;if(std::string(argv[i])=="--menus-test")return campaignCreditsTests(home);if(std::string(argv[i])=="--verify-menus")verifyMenus=true;if(std::string(argv[i])=="--verify")verify=true;if(std::string(argv[i])=="--verify-sound")verifySound=true;if(std::string(argv[i])=="--self-test")test=true;if(std::string(argv[i])=="--sound-options-test")return soundOptionsTests(home);if(std::string(argv[i])=="--audio-test")return audioTests(home);if(std::string(argv[i])=="--capture-dir"&&i+1<argc)captures=argv[++i];}
 Menu menu(home/"assets");menu.configureCampaignAccess(argc,argv);if(levelTest)menu.unlockCampaign=false;if(test){selftest(menu);return soundEventTests(home/"assets");}if(interactive)menu.loadSettings(home/"native-settings.ini");if(smoothMotion>=0)menu.smoothMotion=bool(smoothMotion);
 require(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());SDL_Window*window=nullptr;SDL_Renderer*renderer=nullptr;
 MenuAudio audio;audio.open(home/"assets/audio");audio.setVolume(menu.fxVolume);menu.sound=[&audio](int id){audio.event(id);};menu.volumeChanged=[&audio](int value){audio.setVolume(value);};
 int windowWidth=640,windowHeight=480;
 if(interactive){double scale=2.0;SDL_Rect usable{};if(SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(),&usable))scale=std::min({scale,std::max(1,usable.w-64)/640.0,std::max(1,usable.h-64)/480.0});windowWidth=int(640*scale);windowHeight=int(480*scale);}
 require(SDL_CreateWindowAndRenderer("Tanktics native menu | TEMPORARY HELP FONT | F12 capture",windowWidth,windowHeight,SDL_WINDOW_RESIZABLE|((integrationTest||levelTest||startupTest)?SDL_WINDOW_HIDDEN:0),&window,&renderer),SDL_GetError());
 if(interactive){GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wide1610);SDL_SetWindowPosition(window,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED);int width=0,height=0;require(SDL_GetWindowSize(window,&width,&height),SDL_GetError());std::cout<<"Window started: "<<width<<" x "<<height<<"; logical canvas: 640 x 480\n"<<std::flush;}
 require(SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());SDL_HideCursor();
 auto*texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,640,480);require(texture,SDL_GetError());SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 auto*cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,36,36);require(cursorTexture,SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
 if(startupTest){const int result=startupMovieTests(window,renderer,home);SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();return result;}
 if(interactive&&!previewRequested&&!flamethrowerDemo){const auto result=playStartup(window,renderer,home,menu.fxVolume,[&](const SDL_Event& event){if(!GameplayWindow::fullscreenKey(event))return false;menu.fullscreen=!menu.fullscreen;GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wide1610);menu.saveSettings(home/"native-settings.ini");return true;});if(result==StartupResult::Quit)menu.quit=true;}
 std::vector<unsigned char>rgba(640*480*4),cursorRGBA(36*36*4);Uint64 lastTitle=SDL_GetTicks(),lastCursor=lastTitle,lastHeld=lastTitle,lastCredits=lastTitle;int verifyStep=0;bool capture=false;
 fs::create_directories(captures);
  if(levelTest){const int result=levelIntegrationTests(menu,audio,home,window,renderer);SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();return result;}
  if(integrationTest){const int result=trainingIntegrationTests(menu,audio,home,window,renderer,menu.smoothMotion);SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();return result;}
  if(flamethrowerDemo){menu.requestedLevel=24;menu.selectedCampaign=4;menu.selectedLevel=0;}
 while(!menu.quit){SDL_Event e;while(SDL_PollEvent(&e)){if(GameplayWindow::fullscreenKey(e)){menu.fullscreen=!menu.fullscreen;GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wide1610);if(interactive)menu.saveSettings(home/"native-settings.ini");continue;}require(SDL_ConvertEventToRenderCoordinates(renderer,&e),SDL_GetError());if(e.type==SDL_EVENT_QUIT)menu.quit=true;else if(e.type==SDL_EVENT_MOUSE_MOTION)menu.motion(e.motion.x,e.motion.y);else if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP){menu.motion(e.button.x,e.button.y);if(e.button.button==SDL_BUTTON_LEFT)menu.button(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN);}else if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){menu.cancelDrag();menu.motion(-1,-1);}else if(e.type==SDL_EVENT_KEY_DOWN){if(e.key.key==SDLK_Y)menu.answer(true);if(e.key.key==SDLK_N)menu.answer(false);if(e.key.key==SDLK_F12)capture=true;if(e.key.key==SDLK_F8&&!previewLevel.empty())previewRequested=true;}}
  if(previewRequested){enterScene(menu,audio,home,window,renderer,false,false,previewLevel,menu.smoothMotion);previewRequested=false;lastTitle=lastCursor=lastHeld=lastCredits=SDL_GetTicks();}
  if(menu.requestedLevel>=0){enterScene(menu,audio,home,window,renderer,false,flamethrowerDemo,"",menu.smoothMotion);flamethrowerDemo=false;lastTitle=lastCursor=lastHeld=lastCredits=SDL_GetTicks();}
 Uint64 now=SDL_GetTicks();if(!verifyMenus)menu.advanceCredits(now-lastCredits);lastCredits=now;if(now-lastTitle>=75){menu.advanceEmblem();lastTitle=now;}if(now-lastCursor>=75){menu.cursor=(menu.cursor+1)%10;lastCursor=now;}
 if(now-lastHeld>=20){menu.heldTick();lastHeld=now;}
 if(verify){menu.emblem=0;menu.cursor=0;if(verifyStep==0)menu.motion(320,240);if(verifyStep==1)menu.motion(60,150);if(verifyStep==2)menu.button(true);if(verifyStep==3){menu.motion(0,0);menu.button(false);menu.motion(400,150);menu.button(true);menu.button(false);}if(verifyStep==4){menu.motion(260,350);menu.button(false);}capture=true;}
 if(verifySound){menu.emblem=0;menu.cursor=0;if(verifyStep==0){menu.motion(400,250);menu.button(true);menu.button(false);menu.motion(320,240);}if(verifyStep==1)menu.motion(350,280);if(verifyStep==2){menu.button(true);menu.motion(365,280);menu.heldTick();}if(verifyStep==3){menu.button(false);menu.motion(480,280);menu.button(false);}if(verifyStep==4){menu.motion(150,280);menu.button(false);}if(verifyStep==5){menu.motion(250,195);menu.button(false);}if(verifyStep==6){menu.motion(290,350);menu.button(true);}if(verifyStep==7){menu.button(false);menu.motion(320,240);}capture=true;}
 if(verifyMenus){static constexpr int order[]={1,2,3,4,5,6,21,24,21};menu.loadScreen(order[verifyStep]);menu.emblem=0;menu.cursor=0;menu.motion(320,240);if(verifyStep==8)menu.advanceCredits(10000);capture=true;}
 auto indexed=menu.compose();for(size_t i=0;i<indexed.size();i++){for(int c=0;c<3;c++)rgba[i*4+c]=menu.palette[indexed[i]*3+c];rgba[i*4+3]=255;}
 require(SDL_UpdateTexture(texture,nullptr,rgba.data(),640*4),SDL_GetError());SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);SDL_RenderTexture(renderer,texture,nullptr,nullptr);
 if(menu.screen==21){SDL_Rect creditsClip{55,191,284,159};SDL_SetRenderClipRect(renderer,&creditsClip);for(const auto&row:menu.creditRows){if(row.id<0)continue;std::string text=campaignCreditsText(row.id);bool heading=!text.empty()&&text[0]=='*';if(heading){text.erase(0,1);if(!text.empty()&&text[0]=='0')text.erase(0,1);}SDL_SetRenderDrawColor(renderer,252,252,heading?0:252,255);SDL_RenderDebugText(renderer,197-float(text.size()*4),float(row.y),text.c_str());}SDL_SetRenderClipRect(renderer,nullptr);}
 if(!menu.notice.empty()){SDL_SetRenderDrawColor(renderer,0,0,0,240);SDL_FRect strip{0,464,640,16};SDL_RenderFillRect(renderer,&strip);SDL_SetRenderDrawColor(renderer,252,252,252,255);SDL_RenderDebugText(renderer,8,468,menu.notice.c_str());}
 for(size_t i=0;i<1296;i++){auto v=menu.cursors[menu.cursor][i];for(int c=0;c<3;c++)cursorRGBA[i*4+c]=menu.palette[v*3+c];cursorRGBA[i*4+3]=v?255:0;}SDL_UpdateTexture(cursorTexture,nullptr,cursorRGBA.data(),36*4);SDL_FRect cr{float(std::clamp(menu.mx,0,604)),float(std::clamp(menu.my,0,444)),36,36};if(menu.mx>=0&&menu.my>=0&&menu.mx<640&&menu.my<480)SDL_RenderTexture(renderer,cursorTexture,nullptr,&cr);
 if(capture){auto*surface=SDL_RenderReadPixels(renderer,nullptr);require(surface,SDL_GetError());auto name=captures/(verifyMenus?"menu_"+std::to_string(verifyStep)+".bmp":verifySound?"sound_"+std::to_string(verifyStep)+".bmp":verify?"verify_"+std::to_string(verifyStep)+".bmp":"capture_"+std::to_string(now)+".bmp");require(SDL_SaveBMP(surface,name.string().c_str()),SDL_GetError());SDL_DestroySurface(surface);capture=false;}
 SDL_RenderPresent(renderer);if((verify||verifySound||verifyMenus)&&++verifyStep==(verifyMenus?9:verifySound?8:5))menu.quit=true;SDL_Delay(10);
 }
 SDL_ShowCursor();SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();if(interactive)menu.saveSettings(home/"native-settings.ini");return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;if(interactive)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Tanktics startup error",e.what(),nullptr);return 1;}}
