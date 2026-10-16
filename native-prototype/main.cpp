// Native menu prototype. Behavior evidence: ../main-menu-findings.md.
// Temporary text font: SDL debug bitmap font; all other imagery is original.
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
#include "menu-audio.h"
#include "audio-tests.h"
namespace fs=std::filesystem;
struct Widget { Def d; std::vector<std::vector<unsigned char>> frames; int frame=0; bool opaque=false; };
struct Menu {
 std::vector<Widget> widgets; std::vector<unsigned char> base,palette; std::array<std::vector<unsigned char>,10> cursors;
 int hover=-1,mx=320,my=240,emblem=0,cursor=0; bool tough=false,confirm=false,quit=false,left=false,hoverOverlay=true;
 std::string help,notice; int destination=-1;std::function<void(int)> sound;std::function<void(int)> volumeChanged;
 fs::path assetRoot;int screen=0,musicVolume=75,fxVolume=75,dragKnob=-1;
 static std::vector<unsigned char> read(const fs::path&p,size_t n){std::ifstream f(p,std::ios::binary);std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{});if(b.size()!=n)throw std::runtime_error("Invalid asset: "+p.string());return b;}
 explicit Menu(const fs::path&p):assetRoot(p){palette=read(p/"palette.rgb",768);for(int i=0;i<10;i++)cursors[i]=read(p/("cursor_"+std::to_string(i)+".idx"),1296);loadScreen(0);}
 Widget& widget(int id){for(auto&w:widgets)if(w.d.id==id)return w;throw std::runtime_error("Missing widget");}
 void cancelDrag(){left=false;dragKnob=-1;}
 void loadScreen(int next){cancelDrag();screen=next;auto p=screen==11?assetRoot/"sound-options":assetRoot;base=read(p/"base.idx",640*480);widgets.clear();auto add=[&](Def d){Widget w;w.d=d;for(int i=0;i<d.count;i++)w.frames.push_back(read(p/("widget_"+std::to_string(d.id)+"_"+std::to_string(i)+".idx"),d.w*d.h));widgets.push_back(std::move(w));};if(screen==11){for(auto d:soundDefs)add(d);widget(101).d.x=186+int(208*musicVolume/100.0);widget(105).d.x=186+int(208*fxVolume/100.0);}else{for(auto d:defs)add(d);if(tough)widget(3).frame=2;}hover=-1;left=false;hoverOverlay=true;emblem=0;help.clear();notice.clear();}
 int hit(float x,float y)const{auto contains=[&](size_t i){auto d=widgets[i].d;return x>=d.x&&x<=d.x+d.w&&y>=d.y&&y<=d.y+d.h;};if(screen==11){for(size_t i=0;i<widgets.size();i++)if(widgets[i].d.type!=7&&contains(i))return int(i);for(size_t i=0;i<widgets.size();i++)if(widgets[i].d.type==7&&contains(i))return int(i);}else for(size_t i=0;i<widgets.size();i++)if(contains(i))return int(i);return -1;}
 bool clickable(int i)const{return i>=0&&widgets[i].d.id!=332&&widgets[i].d.type!=16;}
 void updateHelp(){if(confirm)return;if(hover<0)return;auto&w=widgets[hover];help=screen==11?soundText(w.d.id):originalText(w.d.id==332?323:w.d.id==3&&tough?350:w.d.id);}
 void motion(float x,float y){mx=int(x);my=int(y);if(dragKnob>=0)return;int next=hit(x,y);if(next!=hover){if(!confirm&&clickable(next)&&sound)sound(3);if(clickable(hover)){auto&w=widgets[hover];w.frame=w.d.type==1?(tough?2:0):0;w.opaque=w.d.type!=4&&w.d.type!=7;}hover=next;hoverOverlay=true;updateHelp();}}
 void action(int id){notice.clear();if(screen==11){if(id==109)loadScreen(0);return;}if(id==3){tough=!tough;updateHelp();}else if(id==5){confirm=true;help=originalText(346);}else {destination=id==0?1:id==2?11:21;if(id==2){loadScreen(11);return;}notice="Unreconstructed destination: 28:"+std::to_string(destination);std::cout<<notice<<std::endl;}}
 void button(bool down){if(confirm)return;if(!down&&dragKnob>=0){heldTick();cancelDrag();motion(float(mx),float(my));return;}left=down;if(down&&screen==11&&hover>=0&&(widgets[hover].d.id==101||widgets[hover].d.id==105))dragKnob=widgets[hover].d.id;if(!clickable(hover))return;auto&w=widgets[hover];if(screen==11&&w.d.type!=0){if(!down){int id=w.d.id;if(w.d.type==5||w.d.type==6)adjustArrow(id==102||id==103?101:105,w.d.type==5?1:-1);if(w.d.type==7){int knob=id==104?101:105;widget(knob).d.x=mx;adjustArrow(knob,1);}}return;}if(sound){if(down&&((w.d.type==0&&w.frame!=2)||(w.d.type==1&&(w.frame==0||w.frame==2))))sound(0);if(!down&&(w.d.type==0||(w.d.type==1&&(w.frame==3||w.frame==4))))sound(1);}hoverOverlay=!down;if(down){w.frame=w.d.type==1?(tough?4:3):2;}else{if(w.d.type==1)w.frame=tough?0:2;else w.frame=0;w.opaque=true;action(w.d.id);}}
 void applyVolume(int knob,int value,bool preview){if(preview&&knob==105&&sound)sound(0);if(knob==105){fxVolume=std::clamp(value,0,100);if(volumeChanged)volumeChanged(fxVolume);}else musicVolume=std::clamp(value,0,100);}
 void adjustArrow(int knob,int dir){auto&w=widget(knob);w.d.x=std::clamp(w.d.x+dir*4,186,394);int v=(w.d.x-186+(dir>0?58:0))*100/266;applyVolume(knob,v,true);}
 void heldTick(){if(screen!=11||!left||dragKnob<0)return;int id=dragKnob;auto&w=widget(id);int x=std::clamp(mx-29,186,394);if(x!=w.d.x){w.d.x=x;applyVolume(id,(x-186)*100/208,false);}}
 void loadSettings(const fs::path&p){std::ifstream f(p);std::string line;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();for(auto key:{"FXVOL=","AUDIOVOL="})if(line.rfind(key,0)==0){auto value=line.substr(std::char_traits<char>::length(key));try{size_t used=0;int n=std::stoi(value,&used);if(used==value.size()&&n>=0&&n<=100){if(key[0]=='F')fxVolume=n;else musicVolume=n;}}catch(...) {}}}}
 void saveSettings(const fs::path&p)const{std::ofstream f(p);if(!f)throw std::runtime_error("Cannot save prototype settings");f<<"[SOUND]\nFXVOL="<<fxVolume<<"\nAUDIOVOL="<<musicVolume<<"\n";if(!f)throw std::runtime_error("Cannot write prototype settings");}
 void answer(bool yes){if(!confirm)return;confirm=false;if(yes)quit=true;else{help=originalText(5);notice.clear();}}
 static void blit(std::vector<unsigned char>&dst,const std::vector<unsigned char>&src,int x,int y,int w,int h,bool opaque){for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){int dx=x+xx,dy=y+yy;auto v=src[yy*w+xx];if(dx>=0&&dx<640&&dy>=0&&dy<480&&(opaque||v))dst[dy*640+dx]=v;}}
 std::vector<unsigned char> compose(bool withCursor=false)const{auto b=base;for(auto&w:widgets){int frame=w.d.type==16?emblem:w.frame;blit(b,w.frames[frame],w.d.x,w.d.y,w.d.w,w.d.h,w.opaque||(w.d.type==16&&emblem!=0));if(&w== (hover>=0?&widgets[hover]:nullptr)&&clickable(hover)&&w.d.type!=7&&hoverOverlay)blit(b,w.frames[1],w.d.x,w.d.y,w.d.w,w.d.h,false);}if(withCursor)blit(b,cursors[cursor],std::clamp(mx,0,604),std::clamp(my,0,444),36,36,false);return b;}
};
void require(bool ok,const char*message){if(!ok)throw std::runtime_error(message);}
int selftest(Menu&m){int checks=0;auto check=[&](bool b){require(b,"self-test failure");checks++;};
 for(size_t i=0;i<m.widgets.size();i++){auto d=m.widgets[i].d;check(m.hit(d.x,d.y)==int(i));check(m.hit(d.x+d.w,d.y+d.h)==int(i));}
 check(m.hit(-1,-1)==-1);check(m.hit(640,480)==-1);
 m.motion(400,150);m.button(true);check(m.widgets[m.hover].frame==3);m.button(false);check(m.tough&&m.widgets[m.hover].frame==2);m.button(true);check(m.widgets[m.hover].frame==4);m.motion(0,0);check(m.tough);m.motion(400,150);m.button(true);m.button(false);check(!m.tough);
 m.motion(60,150);m.button(true);check(m.widgets[m.hover].frame==2);m.button(false);check(m.destination==1);m.motion(400,250);m.button(false);check(m.destination==11);m.motion(290,350);m.button(false);m.motion(60,250);m.button(false);check(m.destination==21);
 m.motion(260,350);m.button(false);check(m.confirm&&m.help==originalText(346));m.answer(false);check(!m.confirm&&!m.quit);m.button(false);m.answer(true);check(m.quit);
 std::cout<<checks<<" native behavior checks passed\n";return 0;}
int soundEventTests(const fs::path&assets){Menu m(assets);std::vector<int>events;m.sound=[&](int id){events.push_back(id);};int checks=0;auto check=[&](bool b){require(b,"Menu sound hook check failed");checks++;};
 m.motion(60,150);m.motion(61,151);check(events==std::vector<int>{3});m.button(true);m.button(false);check(events==std::vector<int>({3,0,1}));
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
 auto config=home/"tests/settings-roundtrip.ini";m.saveSettings(config);Menu reread(home/"assets");reread.loadSettings(config);check(reread.fxVolume==0&&reread.musicVolume==47,"Local configuration roundtrip");{std::ofstream f(home/"tests/settings-invalid.ini");f<<"FXVOL=-1\nAUDIOVOL=101\n";}Menu invalid(home/"assets");invalid.loadSettings(home/"tests/settings-invalid.ini");check(invalid.fxVolume==75&&invalid.musicVolume==75,"Reject invalid persisted ranges");
 std::cout<<checks<<" Sound Options checks passed\n";return 0;}
// Interactive launches log locally; test/capture modes retain their piped output.
struct RuntimeLog {
 std::ofstream file;std::streambuf*out=nullptr,*err=nullptr;
 void open(const fs::path&p){file.open(p,std::ios::trunc);if(!file)throw std::runtime_error("Cannot open runtime log: "+p.string());out=std::cout.rdbuf(file.rdbuf());err=std::cerr.rdbuf(file.rdbuf());std::cout<<"Tanktics native menu startup\n"<<std::flush;}
 ~RuntimeLog(){if(out){std::cout.flush();std::cerr.flush();std::cout.rdbuf(out);std::cerr.rdbuf(err);}}
};
static void SDLCALL runtimeSDLLog(void*,int,SDL_LogPriority,const char*message){std::cerr<<message<<'\n';}
int main(int argc,char**argv){RuntimeLog log;bool interactive=true;for(int i=1;i<argc;i++){std::string arg=argv[i];if(arg=="--verify"||arg=="--verify-sound"||arg=="--self-test"||arg=="--sound-options-test"||arg=="--audio-test")interactive=false;}try{
 fs::path home=fs::absolute(argv[0]).parent_path().parent_path(),captures=home/"screenshots";bool verify=false,test=false,verifySound=false;if(interactive){log.open(home/"tanktics.log");SDL_SetLogOutputFunction(runtimeSDLLog,nullptr);}for(int i=1;i<argc;i++){if(std::string(argv[i])=="--verify")verify=true;if(std::string(argv[i])=="--verify-sound")verifySound=true;if(std::string(argv[i])=="--self-test")test=true;if(std::string(argv[i])=="--sound-options-test")return soundOptionsTests(home);if(std::string(argv[i])=="--audio-test")return audioTests(home);if(std::string(argv[i])=="--capture-dir"&&i+1<argc)captures=argv[++i];}
 Menu menu(home/"assets");if(test){selftest(menu);return soundEventTests(home/"assets");}if(!verify&&!verifySound)menu.loadSettings(home/"native-settings.ini");
 require(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());SDL_Window*window=nullptr;SDL_Renderer*renderer=nullptr;
 MenuAudio audio;audio.open(home/"assets/audio");audio.setVolume(menu.fxVolume);menu.sound=[&audio](int id){audio.event(id);};menu.volumeChanged=[&audio](int value){audio.setVolume(value);};
 int windowWidth=640,windowHeight=480;
 if(interactive){double scale=2.0;SDL_Rect usable{};if(SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(),&usable))scale=std::min({scale,std::max(1,usable.w-64)/640.0,std::max(1,usable.h-64)/480.0});windowWidth=int(640*scale);windowHeight=int(480*scale);}
 require(SDL_CreateWindowAndRenderer("Tanktics native menu | TEMPORARY HELP FONT | F12 capture",windowWidth,windowHeight,SDL_WINDOW_RESIZABLE,&window,&renderer),SDL_GetError());
 if(interactive){SDL_SetWindowPosition(window,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED);int width=0,height=0;require(SDL_GetWindowSize(window,&width,&height),SDL_GetError());std::cout<<"Window started: "<<width<<" x "<<height<<"; logical canvas: 640 x 480\n"<<std::flush;}
 require(SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());SDL_HideCursor();
 auto*texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,640,480);require(texture,SDL_GetError());SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 auto*cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,36,36);require(cursorTexture,SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
 std::vector<unsigned char>rgba(640*480*4),cursorRGBA(36*36*4);Uint64 lastTitle=SDL_GetTicks(),lastCursor=lastTitle,lastHeld=lastTitle;int verifyStep=0;bool capture=false;
 fs::create_directories(captures);
 while(!menu.quit){SDL_Event e;while(SDL_PollEvent(&e)){require(SDL_ConvertEventToRenderCoordinates(renderer,&e),SDL_GetError());if(e.type==SDL_EVENT_QUIT)menu.quit=true;else if(e.type==SDL_EVENT_MOUSE_MOTION)menu.motion(e.motion.x,e.motion.y);else if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP){menu.motion(e.button.x,e.button.y);if(e.button.button==SDL_BUTTON_LEFT)menu.button(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN);}else if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){menu.cancelDrag();menu.motion(-1,-1);}else if(e.type==SDL_EVENT_KEY_DOWN){if(e.key.key==SDLK_Y)menu.answer(true);if(e.key.key==SDLK_N)menu.answer(false);if(e.key.key==SDLK_F12)capture=true;}}
 Uint64 now=SDL_GetTicks();if(now-lastTitle>=75){menu.emblem=(menu.emblem+1)%10;lastTitle=now;}if(now-lastCursor>=75){menu.cursor=(menu.cursor+1)%10;lastCursor=now;}
 if(now-lastHeld>=20){menu.heldTick();lastHeld=now;}
 if(verify){menu.emblem=0;menu.cursor=0;if(verifyStep==0)menu.motion(320,240);if(verifyStep==1)menu.motion(60,150);if(verifyStep==2)menu.button(true);if(verifyStep==3){menu.button(false);menu.motion(400,150);menu.button(true);menu.button(false);}if(verifyStep==4){menu.motion(260,350);menu.button(false);}capture=true;}
 if(verifySound){menu.emblem=0;menu.cursor=0;if(verifyStep==0){menu.motion(400,250);menu.button(true);menu.button(false);menu.motion(320,240);}if(verifyStep==1)menu.motion(350,280);if(verifyStep==2){menu.button(true);menu.motion(365,280);menu.heldTick();}if(verifyStep==3){menu.button(false);menu.motion(480,280);menu.button(false);}if(verifyStep==4){menu.motion(150,280);menu.button(false);}if(verifyStep==5){menu.motion(250,195);menu.button(false);}if(verifyStep==6){menu.motion(290,350);menu.button(true);}if(verifyStep==7){menu.button(false);menu.motion(320,240);}capture=true;}
 auto indexed=menu.compose();for(size_t i=0;i<indexed.size();i++){for(int c=0;c<3;c++)rgba[i*4+c]=menu.palette[indexed[i]*3+c];rgba[i*4+3]=255;}
 require(SDL_UpdateTexture(texture,nullptr,rgba.data(),640*4),SDL_GetError());SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);SDL_RenderTexture(renderer,texture,nullptr,nullptr);
 // Explicit temporary approximation: centered 8x8 SDL debug font, not NEWHEAD.
 SDL_SetRenderDrawColor(renderer,252,252,0,255);SDL_Rect clip{90,424,466,40};SDL_SetRenderClipRect(renderer,&clip);SDL_RenderDebugText(renderer,323-float(menu.help.size()*4),440,menu.help.c_str());SDL_SetRenderClipRect(renderer,nullptr);
 if(!menu.notice.empty()){SDL_SetRenderDrawColor(renderer,0,0,0,240);SDL_FRect strip{0,464,640,16};SDL_RenderFillRect(renderer,&strip);SDL_SetRenderDrawColor(renderer,252,252,252,255);SDL_RenderDebugText(renderer,8,468,menu.notice.c_str());}
 for(size_t i=0;i<1296;i++){auto v=menu.cursors[menu.cursor][i];for(int c=0;c<3;c++)cursorRGBA[i*4+c]=menu.palette[v*3+c];cursorRGBA[i*4+3]=v?255:0;}SDL_UpdateTexture(cursorTexture,nullptr,cursorRGBA.data(),36*4);SDL_FRect cr{float(std::clamp(menu.mx,0,604)),float(std::clamp(menu.my,0,444)),36,36};if(menu.mx>=0&&menu.my>=0&&menu.mx<640&&menu.my<480)SDL_RenderTexture(renderer,cursorTexture,nullptr,&cr);
 if(capture){auto*surface=SDL_RenderReadPixels(renderer,nullptr);require(surface,SDL_GetError());auto name=captures/(verifySound?"sound_"+std::to_string(verifyStep)+".bmp":verify?"verify_"+std::to_string(verifyStep)+".bmp":"capture_"+std::to_string(now)+".bmp");require(SDL_SaveBMP(surface,name.string().c_str()),SDL_GetError());SDL_DestroySurface(surface);capture=false;}
 SDL_RenderPresent(renderer);if((verify||verifySound)&&++verifyStep==(verifySound?8:5))menu.quit=true;SDL_Delay(10);
 }
 SDL_ShowCursor();SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();if(!verify&&!verifySound)menu.saveSettings(home/"native-settings.ini");return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;if(interactive)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Tanktics startup error",e.what(),nullptr);return 1;}}
