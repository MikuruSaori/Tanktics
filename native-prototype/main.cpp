// Native menu prototype. Behavior evidence: ../main-menu-findings.md.
// Original indexed NEWHEAD help and FENDFNT1/FENDFNT2 credits.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "campaign-save.h"
#include "mission-results.h"
#include "high-scores.h"
#include <memory>
#include "campaign-save-tests.h"
#include "generated-menu.h"
#include "generated-sound-options.h"
#include "generated-campaign-credits.h"
#include "menu-audio.h"
#include "audio-tests.h"
#include "training-scene.h"
#ifdef TANKTICS_COOP_LAN
#include "coop-menu-overlay.h"
#undef near
#undef far
#endif
#include "menu-frame-mask.h"
#include "menu-button-art.h"
#include "crash-report.h"
#include "startup-movie.h"
#include "startup-movie-tests.h"
#include "menu-list-scroll.h"
namespace fs=std::filesystem;
struct MenuGlyph {int width=0,height=0;uint32_t offset=0;};
struct Widget { Def d; std::vector<std::vector<unsigned char>> frames; int frame=0,normalFrame=0; bool opaque=false,enabled=true; };
struct Menu : ModernizationSettings {
#ifdef TANKTICS_COOP_LAN
 std::function<void()> openCoop;
 void coopButtonFeedback(){}
 void addCoopEntry(){widgets.push_back(CoopMenuOverlay::buttonArt(*this,CoopMenuOverlay::EntryId,CoopMenuOverlay::entry()));}
#endif
 std::vector<Widget> widgets; std::vector<unsigned char> base,palette; std::array<std::vector<unsigned char>,10> cursors;
 int hover=-1,mx=320,my=240,emblem=0,cursor=0,pendingControllerAction=-1; std::array<int,64> controllerChoices=[](){std::array<int,64> ids;ids.fill(-1);return ids;}();bool controllerSeen=false,autoControllerFocus=false; bool tough=false,confirm=false,quit=false,left=false,hoverOverlay=true,widescreen=true,fullscreen=true;int wideFormat=1;
 std::string help,notice; int destination=-1;std::function<void(int)> sound;std::function<void(int)> volumeChanged,musicVolumeChanged,screenChanged;
 fs::path assetRoot,saveDirectory;int screen=0,musicVolume=75,fxVolume=75,dragKnob=-1;MenuListScroll optionsScroll{207,371,39};int optionsDragItem=-1;
 // Fresh-game progression: no completed era levels; training/time-trial use bit masks.
 std::array<unsigned,6> progress{{0,0,0,0,8,0}};std::array<uint8_t,6> nativeCampaignBytes{{99,99,99,99,99,99}};std::array<uint8_t,4> standardWins{},toughWins{};int selectedCampaign=4,selectedLevel=-1;int requestedLevel=-1;
 int slotReturnScreen=1,editingSaveSlot=-1,overwriteSaveSlot=-1;bool editControllerHeld=false;std::u16string saveEdit,loadedSaveLabel;std::array<NativeCampaignSave,10> saveSlots{};std::array<bool,10> slotPresent{};
 std::unique_ptr<NativeMissionResultTally> resultTally;std::array<std::array<bool,256>,4> resultCells{};std::vector<uint8_t> resultMeter;NativeHighScores highScores;int editingHighScore=-1;bool resultProgressPending=false;
 NativeHighScoreStore highScoreStore()const;void beginResults(const NativeMissionResults&);void beginTrialResults(const NativeMissionResults&);void prefillHighScoreName();bool highScoreControllerKey(SDL_GamepadButton,bool);void advanceResults();void openHighScores();void finishHighScore(bool);bool highScoreEditKey(SDL_Keycode);void highScoreEditText(const char*);void leaveResults();void resultText(std::vector<uint8_t>&,const Widget&,const std::u16string&,int)const;void drawResults(std::vector<uint8_t>&)const;
 void refreshSaveSlots();void openSaveSlots(int next);void leaveSaveSlots();void beginSaveName(int slot);void finishSaveName(bool commit);bool saveEditKey(SDL_Keycode key);void saveEditText(const char* text);int saveTextWidth(const std::u16string& text,int font)const;void drawSaveSlots(std::vector<unsigned char>& target)const;void loadCampaignSlot(int slot);
 // Explicit temporary testing access; never fabricates completed stages.
 bool unlockCampaign=false;
 bool sceneTough()const{return tough&&selectedCampaign>=0&&selectedCampaign<4;}
 // Normal starts use original sequential progression. Development access is explicit.
 void configureCampaignAccess(int argc,char** argv){unlockCampaign=false;for(int i=1;i<argc;i++){const std::string arg=argv[i];if(arg=="--unlock-campaign")unlockCampaign=true;else if(arg=="--lock-campaign")unlockCampaign=false;}}
 // The recovered Training level-select mask uses bit zero for level one.
 bool recordTrainingResult(int level,int winner,bool demo){if(demo||level<0||level>7||winner!=0)return false;progress[4]|=1u<<(level*4);return true;}
 //437a20 uses the same nibble-spaced completion bits for Time Trials.
 bool recordTrialResult(int level,int winner,bool demo){if(demo||level<0||level>7||winner!=0)return false;progress[5]|=1u<<(level*4);return true;}
 //437a20 advances only the current sequential stage; replays do not advance.
 bool recordCampaignResult(int campaign,int level,int winner,bool demo){if(demo||winner!=0||campaign<0||campaign>3||level<0||level>=6)return false;const auto before=campaignSave(u"").completionColor(campaign,level);const unsigned bit=1u<<level;bool changed=false;if(tough){changed=!(toughWins[campaign]&bit);toughWins[campaign]|=bit;}else if(!before){standardWins[campaign]|=bit;changed=true;}if(progress[campaign]==unsigned(level)){++progress[campaign];changed=true;}return changed;}
 NativeCampaignSave campaignSave(const std::u16string& name)const{NativeCampaignSave out;out.difficulty=uint8_t(tough);out.campaign=uint8_t(selectedCampaign);out.campaignBytes=nativeCampaignBytes;out.standardWins=standardWins;out.toughWins=toughWins;for(size_t i=0;i<progress.size();i++)out.progress[i]=progress[i];out.label(name);return out;}
 bool restoreCampaignSave(const NativeCampaignSave& record){if(record.difficulty>1||record.campaign>=6)return false;tough=record.difficulty!=0;selectedCampaign=record.campaign;nativeCampaignBytes=record.campaignBytes;standardWins=record.standardWins;toughWins=record.toughWins;for(size_t i=0;i<progress.size();i++)progress[i]=record.progress[i];loadedSaveLabel=record.label();return true;}
 struct CreditRow{int id=-1,y=0;};std::array<CreditRow,15>creditRows{};int nextCredit=360;Uint64 creditElapsed=0;
 // Original font0 maximum height18 plus one pixel; preserve uniform row insertion.
 static constexpr int creditPitch=19,creditTop=163;
 void resetCredits(){for(int i=0;i<15;i++)creditRows[i]={i<7?-1:352+i-7,creditTop+i*creditPitch};nextCredit=360;creditElapsed=0;}
 void advanceCredits(Uint64 elapsed){if(screen!=21)return;creditElapsed+=elapsed;while(creditElapsed>=50){creditElapsed-=50;for(auto&r:creditRows)--r.y;if(creditRows[0].y<=creditTop){if(nextCredit<546){for(int i=0;i<14;i++)creditRows[i]=creditRows[i+1];creditRows[14]={nextCredit++,creditRows[13].y+creditPitch};}else if(creditRows[14].y<=creditTop){const auto remainder=creditElapsed;resetCredits();creditElapsed=remainder;}}}}
 // Original level IDs identify supported scenes; progression stays independent.
 static int implementedLevel(int campaign,int level){return campaign==5&&level>=0&&level<8?32+level:campaign==4&&level>=0&&level<8?24+level:campaign==0&&level>=0&&level<6?level:campaign==1&&level>=0&&level<6?6+level:campaign==2&&level>=0&&level<6?12+level:campaign==3&&level>=0&&level<6?18+level:-1;}
 static bool sceneReplay(int result,int winner,bool requested,bool quitting,int level){return result==0&&winner>0&&requested&&!quitting&&level>=0;}
 int sceneReturnScreen(int result,int winner)const{return result==0&&winner>0?(selectedCampaign==4?2:selectedCampaign==5?24:selectedCampaign+3):0;}
 static int campaignForScreen(int n){return n==2?4:n==24?5:n>=3&&n<=6?n-3:-1;}
 bool campaignEnabled(int era)const{if(unlockCampaign&&implementedLevel(era,0)>=0)return true;if(era==4||era==5||era==0)return true;for(int i=era-1;i<3;i++)if(progress[i]>5)return true;return false;}
 void setupProgression(){if(screen==1){for(auto&w:widgets)if(w.d.type==13){int era=w.d.id==10?5:w.d.id==15?4:w.d.id-11;w.enabled=campaignEnabled(era);w.normalFrame=w.frame=w.enabled?0:3;const int completion=era<4?campaignSave(u"").completionColor(era):((progress[era]&0x11111111u)==0x11111111u?1:0);if(completion)MenuButtonArt::completedOutline(w.frames,palette,completion==2?MenuButtonArt::nearest(palette,255,144,0):209);}}
  int era=campaignForScreen(screen);if(era>=0){selectedCampaign=era;int first=screen==2?21:screen==24?315:41+(screen-3)*10;for(auto&w:widgets)if(w.d.type==12){int level=w.d.id-first;w.enabled=era>=4||unsigned(level)<=progress[era]||(unlockCampaign&&implementedLevel(era,level)>=0);const int completion=era>=4?((progress[era]&(1u<<(level*4)))!=0?1:0):campaignSave(u"").completionColor(era,level);bool complete=completion!=0;if(complete)w.enabled=true;if(completion==2)MenuButtonArt::toughCompletion(w.frames,palette);w.normalFrame=w.frame=!w.enabled?3:complete?0:4;}}}

 static std::vector<unsigned char> read(const fs::path&p,size_t n){std::ifstream f(p,std::ios::binary);std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{});if(b.size()!=n)throw std::runtime_error("Invalid asset: "+p.string());return b;}
 std::array<std::array<MenuGlyph,257>,2> creditGlyphs{};std::array<std::vector<unsigned char>,2> creditPixels;
 struct CreditText {std::string_view text;int font;};
 static CreditText creditText(std::string_view text){int font=0;if(!text.empty()&&text.front()=='*'){text.remove_prefix(1);font=1;if(!text.empty()&&text.front()=='0'){text.remove_prefix(1);font=0;}}return {text,font};}
 int creditWidth(CreditText row)const{int width=0;for(unsigned char c:row.text)width+=creditGlyphs[row.font][c].width;return width;}
 void drawSaveLabel(std::vector<unsigned char>& target,const std::u16string& text,int font,SDL_Rect box)const;
 void drawCredits(std::vector<unsigned char>& target)const{for(const auto& row:creditRows){if(row.id<0)continue;const auto label=creditText(campaignCreditsText(row.id));int left=55+(284>>1)-(creditWidth(label)>>1);for(unsigned char c:label.text){const auto& g=creditGlyphs[label.font][c];for(int y=0;y<g.height;y++)for(int x=0;x<g.width;x++){const int dx=left+x,dy=row.y+y;const auto index=creditPixels[label.font][g.offset+size_t(y)*g.width+x];if(index&&dx>=55&&dx<339&&dy>=191&&dy<350)target[size_t(dy)*640+dx]=index;}left+=g.width;}}}
 void loadCreditFonts(){for(size_t f=0;f<2;f++){const auto stem="credits-font-"+std::to_string(f);const auto metadata=read(assetRoot/(stem+"-glyphs.bin"),2056);creditPixels[f]=read(assetRoot/(stem+"-pixels.idx"),45954);int height=0;for(size_t c=0;c<257;c++){const auto* b=metadata.data()+c*8;auto& g=creditGlyphs[f][c];g={int(b[0])|(int(b[1])<<8),int(b[2])|(int(b[3])<<8),uint32_t(b[4])|(uint32_t(b[5])<<8)|(uint32_t(b[6])<<16)|(uint32_t(b[7])<<24)};if(g.width<1||g.width>64||g.height<1||g.height>64||g.offset>creditPixels[f].size()||size_t(g.width)*g.height>creditPixels[f].size()-g.offset)throw std::runtime_error("Invalid original credits glyph");height=std::max(height,g.height);}if(height+1!=creditPitch)throw std::runtime_error("Original credits line height changed");}}
 std::array<MenuGlyph,256> helpGlyphs{};std::vector<unsigned char> helpPixels;int helpLineHeight=0;
 #include "menu-options.h"
 int helpWidth(const std::string& text)const{int width=0;for(unsigned char c:text)width+=helpGlyphs[c].width;return width;}
 void drawHelp(std::vector<unsigned char>& target,const Def& strip)const{int left=strip.x+(strip.w>>1)-(helpWidth(help)>>1);const int top=strip.y+(strip.h>>1)-(helpLineHeight>>1);for(unsigned char c:help){const auto& glyph=helpGlyphs[c];for(int y=0;y<glyph.height;y++)for(int x=0;x<glyph.width;x++){const int dx=left+x,dy=top+y;const auto color=helpPixels[glyph.offset+size_t(y)*glyph.width+x];if(color&&dx>=std::max(0,strip.x)&&dx<std::min(640,strip.x+strip.w)&&dy>=std::max(0,strip.y)&&dy<std::min(480,strip.y+strip.h))target[size_t(dy)*640+dx]=color;}left+=glyph.width;}}
 explicit Menu(const fs::path&p):assetRoot(p),saveDirectory(p.parent_path()/"saves"){loadCreditFonts();const auto metadata=read(p/"newhead-glyphs.bin",2048);helpPixels=read(p/"newhead-pixels.idx",97604);for(size_t i=0;i<helpGlyphs.size();i++){const auto* b=metadata.data()+i*8;auto& glyph=helpGlyphs[i];glyph.width=int(b[0])|(int(b[1])<<8);glyph.height=int(b[2])|(int(b[3])<<8);glyph.offset=uint32_t(b[4])|(uint32_t(b[5])<<8)|(uint32_t(b[6])<<16)|(uint32_t(b[7])<<24);if(glyph.width<1||glyph.width>64||glyph.height<1||glyph.height>64||glyph.offset>helpPixels.size()||size_t(glyph.width)*glyph.height>helpPixels.size()-glyph.offset)throw std::runtime_error("Invalid original menu glyph");helpLineHeight=std::max(helpLineHeight,glyph.height);}palette=read(p/"palette.rgb",768);for(int i=0;i<10;i++)cursors[i]=read(p/("cursor_"+std::to_string(i)+".idx"),1296);loadScreen(0);}
 Widget& widget(int id){for(auto&w:widgets)if(w.d.id==id)return w;throw std::runtime_error("Missing widget");}
 int keyboardSelect=-1;
 void cancelDrag(){keyboardSelect=-1;left=false;dragKnob=-1;editControllerHeld=false;}
 void loadScreen(int next){rememberControllerChoice();if(next==11||(next>=30&&next<=33)){loadOptionsScreen(next);return;}requestedLevel=-1;cancelDrag();editingSaveSlot=overwriteSaveSlot=-1;confirm=false;screen=next;auto p=screen==11?assetRoot/"sound-options":screen==0?assetRoot:assetRoot/("screen-"+std::to_string(screen));base=read(p/"base.idx",640*480);widgets.clear();auto add=[&](Def d){Widget w;w.d=d;for(int i=0;i<d.count;i++)w.frames.push_back(read(p/("widget_"+std::to_string(d.id)+"_"+std::to_string(i)+".idx"),d.w*d.h));widgets.push_back(std::move(w));};if(screen==11){for(auto d:soundDefs)add(d);widget(101).d.x=186+int(208*musicVolume/100.0);widget(105).d.x=186+int(208*fxVolume/100.0);}else if(screen==0){for(auto d:defs)add(d);if(tough)widget(3).frame=2;
 }else{switch(screen){
 case 1:for(auto d:screen1Defs)add(d);
#ifdef TANKTICS_COOP_LAN
 if(openCoop)addCoopEntry();
#endif
 break;case 2:for(auto d:screen2Defs)add(d);break;case 3:for(auto d:screen3Defs)add(d);break;case 4:for(auto d:screen4Defs)add(d);break;case 5:for(auto d:screen5Defs)add(d);break;case 6:for(auto d:screen6Defs)add(d);break;case 8:for(auto d:screen8Defs)add(d);break;case 9:for(auto d:screen9Defs)add(d);break;case 10:for(auto d:screen10Defs)add(d);break;case 20:for(auto d:screen20Defs)add(d);break;case 21:for(auto d:screen21Defs)add(d);break;case 24:for(auto d:screen24Defs)add(d);break;default:throw std::runtime_error("Unsupported menu screen");}setupProgression();if(screen==21)resetCredits();if(screen==8||screen==9)refreshSaveSlots();}hover=-1;left=false;hoverOverlay=true;emblem=0;help.clear();notice.clear();if(screenChanged)screenChanged(screen);focusFirstControllerOption();}
 //4122c0 wraps at the current type16 widget frame count (10 or20).
 void advanceEmblem(){if(screen==20){for(auto& w:widgets)if(w.d.type==16)w.frame=(w.frame+1)%int(w.frames.size());return;}for(const auto& w:widgets)if(w.d.type==16){emblem=(emblem+1)%int(w.frames.size());return;}}
 int hit(float x,float y)const{auto contains=[&](size_t i){auto d=widgets[i].d;if(screen==32&&modernizationRow(d.id)&&!optionsScroll.contains(y))return false;return x>=d.x&&x<=d.x+d.w&&y>=d.y&&y<=d.y+d.h;};if(screen==11){for(size_t i=0;i<widgets.size();i++)if(widgets[i].d.type!=7&&contains(i))return int(i);for(size_t i=0;i<widgets.size();i++)if(widgets[i].d.type==7&&contains(i))return int(i);}else for(size_t i=0;i<widgets.size();i++)if(contains(i))return int(i);return -1;}
 bool clickable(int i)const{return editingHighScore<0&&!(screen==20&&resultTally&&!resultTally->complete())&&i>=0&&widgets[i].enabled&&widgets[i].d.id!=332&&widgets[i].d.type!=16&&widgets[i].d.type!=8;}
 //Locked era icons retain pointer/controller focus; progression still gates activation.
 bool highlightable(int i)const{return clickable(i)||(screen==1&&editingHighScore<0&&i>=0&&i<int(widgets.size())&&widgets[i].d.type==13);}
 void updateHelp(){if(editingHighScore>=0){help=campaignCreditsText(349);return;}if(confirm)return;if(hover<0)return;auto&w=widgets[hover];int id=w.d.id;
#ifdef TANKTICS_COOP_LAN
 if(screen==1&&id==CoopMenuOverlay::EntryId){help="CO-OP";return;}
#endif
 if(optionsScreen()){help=optionHelp(screen==31?332:id);return;}if(id==332&&(screen==8||screen==9))return;if(id==332)id=screen==0?323:screen==1?324:screen==2?325:screen==3?326:screen==4?327:screen==5?328:screen==6?329:screen==21?334:screen==20?281:screen==10?181:311;help=id==2&&screen==0?"OPTIONS":screen==11?soundText(id):screen==0?originalText(id==3&&tough?350:id):campaignCreditsText(id);}
 void motion(float x,float y){mx=int(x);my=int(y);if(dragKnob>=0||editingSaveSlot>=0)return;int next=hit(x,y);if(next!=hover){if(!confirm&&highlightable(next)&&sound)sound(3);if(highlightable(hover)){auto&w=widgets[hover];w.frame=w.d.type==1?(tough?2:0):w.normalFrame;w.opaque=w.d.type!=4&&w.d.type!=7;}hover=next;hoverOverlay=true;updateHelp();}}
 bool navigable(int i)const{return highlightable(i)&&widgets[i].d.type!=4&&widgets[i].d.type!=7;}
 bool focusMenuId(int id){revealModernization(id);for(int i=0;i<int(widgets.size());i++)if(widgets[i].d.id==id&&navigable(i)){const auto d=widgets[i].d;motion(float(d.x+d.w/2),float(d.y+d.h/2));return true;}return false;}
 void rememberControllerChoice(){if(autoControllerFocus&&screen>=0&&screen<int(controllerChoices.size())&&navigable(hover))controllerChoices[screen]=widgets[hover].d.id;}
 bool navigateAdjacent(int dx,int dy){
  const int id=widgets[hover].d.id;
  if(screen==11){static constexpr std::array<std::array<int,5>,9> links{{{{103,-1,102,-1,107}},{{102,103,302,-1,106}},{{302,102,-1,-1,410}},{{107,-1,106,103,412}},{{106,107,-1,102,410}},{{412,-1,410,107,413}},{{410,412,-1,106,411}},{{413,-1,411,412,-1}},{{411,413,-1,410,-1}}}};for(const auto& row:links)if(row[0]==id){const int target=row[dx<0?1:dx>0?2:dy<0?3:4];if(target>=0)focusMenuId(target);return true;}}
  if(screen==1&&dy){const auto origin=widgets[hover].d;int row=dy>0?INT_MAX:INT_MIN;for(int i=0;i<int(widgets.size());i++)if(navigable(i)&&(widgets[i].d.y-origin.y)*dy>0)row=dy>0?std::min(row,widgets[i].d.y):std::max(row,widgets[i].d.y);int target=-1,best=INT_MAX;for(int i=0;i<int(widgets.size());i++)if(navigable(i)&&widgets[i].d.y==row){const auto& d=widgets[i].d;const int distance=std::abs(d.x+d.w/2-origin.x-origin.w/2);if(distance<best||(distance==best&&target>=0&&d.x<widgets[target].d.x)){best=distance;target=i;}}if(target>=0)focusMenuId(widgets[target].d.id);return true;}
  return false;
 }
 void navigate(int dx,int dy){if(confirm||editingSaveSlot>=0||editingHighScore>=0)return;if(screen==32&&dy){const int current=navigable(hover)?widgets[hover].d.id:-1;const int at=modernizationRow(current)?current-710:current==302?modernizationCount:(dy>0?-1:0);const int next=(at+(dy>0?1:-1)+modernizationCount+1)%(modernizationCount+1);focusMenuId(next==modernizationCount?302:710+next);return;}int target=-1;const bool selected=navigable(hover);if(selected&&navigateAdjacent(dx,dy))return;if(selected&&screen==0&&dx!=0&&widgets[hover].d.id==4){const auto& d=widget(2).d;motion(float(d.x+d.w/2),float(d.y+d.h/2));return;}if(selected&&screen==0&&dx<0&&widgets[hover].d.id==2){const auto& d=widget(4).d;motion(float(d.x+d.w/2),float(d.y+d.h/2));return;}if(!selected&&optionsScreen()){const int first=screen==11?103:screen==30?500:screen==31?801:screen==32?710:402;const auto d=widget(first).d;motion(float(d.x+d.w/2),float(d.y+d.h/2));return;}if(selected&&dx&&((screen==1&&widgets[hover].d.type==13)||(campaignForScreen(screen)>=0&&widgets[hover].d.type==12))){const auto order=[&](const Widget& w){return screen==1?w.d.y*640+w.d.x:w.d.id;};const int current=order(widgets[hover]);int best=INT_MAX;for(int i=0;i<int(widgets.size());i++)if(navigable(i)&&widgets[i].d.type==widgets[hover].d.type){const int distance=(order(widgets[i])-current)*dx;if(distance>0&&distance<best){best=distance;target=i;}}if(target>=0){const auto& d=widgets[target].d;motion(float(d.x+d.w/2),float(d.y+d.h/2));}return;}const auto center=[&](int i){const auto& d=widgets[i].d;return std::array<int,2>{d.x+d.w/2,d.y+d.h/2};};if(!selected){for(int i=0;i<int(widgets.size());i++)if(navigable(i)){const auto p=center(i);if(target<0||p[1]<center(target)[1]||(p[1]==center(target)[1]&&p[0]<center(target)[0]))target=i;}}else{const auto origin=center(hover);int best=INT_MAX;for(int i=0;i<int(widgets.size());i++)if(i!=hover&&navigable(i)){const auto p=center(i);const int forward=dx?(p[0]-origin[0])*dx:(p[1]-origin[1])*dy,side=dx?std::abs(p[1]-origin[1]):std::abs(p[0]-origin[0]);if(forward<=0)continue;const int score=forward*forward+4*side*side;if(score<best){best=score;target=i;}}}if(target>=0){const auto p=center(target);motion(float(p[0]),float(p[1]));}}
 void focusFirstControllerOption(){if(autoControllerFocus&&!confirm&&editingSaveSlot<0&&!navigable(hover)){if(screen>=0&&screen<int(controllerChoices.size())&&focusMenuId(controllerChoices[screen]))return;navigate(0,1);}}
 void observeController(bool connected){if(connected&&!controllerSeen){controllerSeen=true;autoControllerFocus=true;focusFirstControllerOption();}}
 void controllerInput(){controllerSeen=true;autoControllerFocus=true;focusFirstControllerOption();}
 void cursorClicked(){autoControllerFocus=false;}
 bool activateKey(const SDL_Event& event){if((event.type!=SDL_EVENT_KEY_DOWN&&event.type!=SDL_EVENT_KEY_UP)||(event.key.key!=SDLK_RETURN&&event.key.key!=SDLK_KP_ENTER)||(event.key.mod&SDL_KMOD_ALT))return false;if(confirm||editingSaveSlot>=0||editingHighScore>=0)return false;if(event.type==SDL_EVENT_KEY_DOWN){if(event.key.repeat||keyboardSelect>=0)return true;if(navigable(hover)){keyboardSelect=widgets[hover].d.id;button(true);}}else{const int selected=keyboardSelect;keyboardSelect=-1;if(selected>=0&&navigable(hover)&&widgets[hover].d.id==selected&&left)button(false);else if(selected>=0)cancelDrag();}return true;}
 bool navigateKey(const SDL_Event& event){if(event.type!=SDL_EVENT_KEY_DOWN)return false;switch(event.key.key){case SDLK_ESCAPE:if(event.key.repeat)return true;cancelDrag();pendingControllerAction=-1;if(screen==0&&!confirm)action(5);else controllerBack();return true;case SDLK_UP:navigate(0,-1);break;case SDLK_DOWN:navigate(0,1);break;case SDLK_LEFT:navigate(-1,0);break;case SDLK_RIGHT:navigate(1,0);break;default:return false;}return true;}
 void controllerPress(){if(editingHighScore>=0){editControllerHeld=true;return;}if(editingSaveSlot>=0){editControllerHeld=true;return;}if(confirm)return;if(!navigable(hover))navigate(0,1);if(navigable(hover))button(true);}
 void controllerRelease(){if(editingHighScore>=0){if(editControllerHeld)finishHighScore(true);editControllerHeld=false;return;}if(editingSaveSlot>=0){if(editControllerHeld)finishSaveName(true);editControllerHeld=false;return;}if(confirm){answer(true);return;}if(left)button(false,true);}
 void commitControllerAction(){int id=pendingControllerAction;pendingControllerAction=-1;if(id>=0)action(id,true);}
 void controllerBack(){if(editingHighScore>=0){finishHighScore(false);return;}if(screen==20||screen==10){leaveResults();return;}if(optionsScreen()){optionsAction(109);return;}if(editingSaveSlot>=0){finishSaveName(false);return;}if(screen==8||screen==9){if(confirm)answer(false);else leaveSaveSlots();return;}if(confirm){answer(false);return;}if(screen==0)return;if(screen==1||screen==11||screen==21)loadScreen(0);else if(campaignForScreen(screen)>=0)loadScreen(1);}
 void bindSoundtrack(Soundtrack& music,const std::function<bool()>& ready={}){screenChanged=[&music,ready](int next){if(ready&&!ready()){music.stop();return;}music.menuScreen(next);};}
 void action(int id,bool fromController=false){ControllerFeedback::ui();notice.clear();
#ifdef TANKTICS_COOP_LAN
 if(screen==1&&id==CoopMenuOverlay::EntryId&&openCoop){openCoop();return;}
#endif
 if((screen==20&&id==292)||(screen==10&&id==182)){leaveResults();return;}if(optionsAction(id))return;if(screen==8||screen==9){if(id==(screen==8?121:141)){leaveSaveSlots();return;}const int slot=id-(screen==8?111:131);if(slot<0||slot>=10)return;if(screen==8){loadCampaignSlot(slot);return;}if(slotPresent[slot]&&!saveSlots[slot].label().empty()){overwriteSaveSlot=slot;confirm=true;help=fromController?"ARE YOU SURE? X/O":originalText(346);}else beginSaveName(slot);return;}if(screen==11){if(id==109)loadScreen(0);return;}
  if(screen==21){if(id==302)loadScreen(0);return;}
  if(screen==1){if(id==18){loadScreen(0);return;}if(id>=10&&id<=15){int era=id==10?5:id==15?4:id-11;if(!campaignEnabled(era))return;selectedCampaign=era;loadScreen(era==4?2:era==5?24:era+3);return;}if(id==16||id==17)openSaveSlots(id==16?8:9);return;}
  if(campaignForScreen(screen)>=0){int back=screen==2?29:screen==24?312:47+(screen-3)*10;if(id==back){loadScreen(1);return;}auto&w=widget(id);if(w.d.type==12){if(!w.enabled)return;selectedLevel=id-(screen==2?21:screen==24?315:41+(screen-3)*10);requestedLevel=implementedLevel(selectedCampaign,selectedLevel);if(requestedLevel<0)notice="This mission is not reconstructed yet.";}else {const int load=screen==2?31:screen==24?313:49+(screen-3)*10;const int save=screen==2?30:screen==24?314:48+(screen-3)*10;if(id==load||id==save)openSaveSlots(id==load?8:9);}if(!notice.empty())std::cout<<notice<<std::endl;return;}
  if(id==3){tough=!tough;updateHelp();}else if(id==5){confirm=true;help=fromController?"ARE YOU SURE? X/O":originalText(346);}else if(id==0||id==2||id==4){destination=id==0?1:id==2?11:21;loadScreen(destination);}}
 void button(bool down,bool deferAction=false){if(confirm||editingSaveSlot>=0)return;if(down&&screen==31&&hover>=0&&(widgets[hover].d.id==800||widgets[hover].d.id==803)){left=true;dragKnob=800;mouseSensitivityPointer();return;}if(!down&&dragKnob>=0){heldTick();cancelDrag();motion(float(mx),float(my));return;}left=down;if(down&&screen==11&&hover>=0&&(widgets[hover].d.id==101||widgets[hover].d.id==105))dragKnob=widgets[hover].d.id;if(!clickable(hover)){if(!down&&hover>=0&&!widgets[hover].enabled&&(widgets[hover].d.type==12||widgets[hover].d.type==13)&&sound)sound(2);return;}auto&w=widgets[hover];if(w.d.type==14||w.d.type==15){if(sound)sound(down?0:1);w.frame=down?2:w.normalFrame;hoverOverlay=!down;if(!down){if(deferAction)pendingControllerAction=w.d.id;else action(w.d.id);}return;}if(w.d.type==12||w.d.type==13){if(sound)sound(down?0:1);if(down){w.frame=w.d.type==12&&w.normalFrame==4?5:2;hoverOverlay=false;}else{int id=w.d.id;w.frame=w.normalFrame;hoverOverlay=true;if(deferAction)pendingControllerAction=id;else action(id);}return;}if(screen==11&&w.d.type!=0){if(!down){int id=w.d.id;if(w.d.type==5||w.d.type==6)adjustArrow(id==102||id==103?101:105,w.d.type==5?1:-1);if(w.d.type==7){int knob=id==104?101:105;setOptionSliderX(knob,optionSliderPointer(mx));adjustArrow(knob,1);}}return;}if(sound){if(down&&((w.d.type==0&&w.frame!=2)||(w.d.type==1&&(w.frame==0||w.frame==2))))sound(0);if(!down&&(w.d.type==0||(w.d.type==1&&(w.frame==3||w.frame==4))))sound(1);}hoverOverlay=!down;if(down){w.frame=w.d.type==1?(tough?4:3):2;}else{if(w.d.type==1)w.frame=tough?0:2;else w.frame=w.normalFrame;w.opaque=true;if(deferAction)pendingControllerAction=w.d.id;else action(w.d.id);}}
 void applyVolume(int knob,int value,bool preview){if(preview&&knob==105&&sound)sound(0);if(knob==105){fxVolume=std::clamp(value,0,100);if(volumeChanged)volumeChanged(fxVolume);}else {musicVolume=std::clamp(value,0,100);if(musicVolumeChanged)musicVolumeChanged(musicVolume);}}
 void adjustArrow(int knob,int dir){const int x=std::clamp(optionSliderX(knob)+dir*4,186,394);setOptionSliderX(knob,x);int v=(x-186+(dir>0?58:0))*100/266;applyVolume(knob,v,true);}
 void heldTick(){if(screen==31&&left&&dragKnob==800){mouseSensitivityPointer();return;}if(screen!=11||!left||dragKnob<0)return;int id=dragKnob;int x=std::clamp(optionSliderPointer(mx)-29,186,394);if(x!=optionSliderX(id)){setOptionSliderX(id,x);applyVolume(id,(x-186)*100/208,false);}}
 void loadSettings(const fs::path&p){std::ifstream f(p);std::string line;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();readModernization(line);if(line.rfind("MOUSESENSITIVITY=",0)==0){try{size_t used=0;const auto value=line.substr(17);const int n=std::stoi(value,&used);if(used==value.size()&&n>=25&&n<=300)mouseSensitivity=int(std::lround(n/5.0))*5;}catch(...) {}}if(line=="WIDE1610=0")wideFormat=0;else if(line=="WIDE1610=1")wideFormat=1;else if(line=="WIDEFORMAT=0")wideFormat=0;else if(line=="WIDEFORMAT=1")wideFormat=1;else if(line=="WIDEFORMAT=2")wideFormat=2;if(line=="FULLSCREEN=0")fullscreen=false;else if(line=="FULLSCREEN=1")fullscreen=true;if(line=="WIDESCREEN=0")widescreen=false;else if(line=="WIDESCREEN=1")widescreen=true;if(line=="SMOOTHMOTION=0")smoothMotion=false;else if(line=="SMOOTHMOTION=1")smoothMotion=true;for(auto key:{"FXVOL=","AUDIOVOL="})if(line.rfind(key,0)==0){auto value=line.substr(std::char_traits<char>::length(key));try{size_t used=0;int n=std::stoi(value,&used);if(used==value.size()&&n>=0&&n<=100){if(key[0]=='F')fxVolume=n;else musicVolume=n;}}catch(...) {}}}tankticsMouseSensitivityPercent=mouseSensitivity;}
 void saveSettings(const fs::path&p)const{std::ofstream f(p);if(!f)throw std::runtime_error("Cannot save prototype settings");f<<serializeModernizations()<<"[SOUND]\nFXVOL="<<fxVolume<<"\nAUDIOVOL="<<musicVolume<<"\n[DISPLAY]\nSMOOTHMOTION="<<(smoothMotion?1:0)<<"\nWIDESCREEN="<<(widescreen?1:0)<<"\nFULLSCREEN="<<(fullscreen?1:0)<<"\nWIDEFORMAT="<<wideFormat<<"\n[CONTROLS]\nMOUSESENSITIVITY="<<mouseSensitivity<<"\n";if(!f)throw std::runtime_error("Cannot write prototype settings");}
 void answer(bool yes){if(!confirm)return;confirm=false;if(overwriteSaveSlot>=0){const int slot=overwriteSaveSlot;overwriteSaveSlot=-1;if(yes)beginSaveName(slot);else updateHelp();return;}if(yes){quit=true;}else{help=originalText(5);notice.clear();}}
 static void blit(std::vector<unsigned char>&dst,const std::vector<unsigned char>&src,int x,int y,int w,int h,bool opaque,int clipTop=0,int clipBottom=480){for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){int dx=x+xx,dy=y+yy;auto v=src[yy*w+xx];if(dx>=0&&dx<640&&dy>=clipTop&&dy<clipBottom&&(opaque||v))dst[dy*640+dx]=v;}}
 std::vector<unsigned char> compose(bool withCursor=false)const{auto b=base;for(auto&w:widgets){int frame=w.d.type==16&&screen!=20?emblem:w.frame;blit(b,w.frames[frame],w.d.x,w.d.y,w.d.w,w.d.h,(optionsScreen()&&optionButtonCutout(w.d.id))?false:(w.opaque||(w.d.type==16&&frame!=0)),screen==32&&modernizationRow(w.d.id)?207:0,screen==32&&modernizationRow(w.d.id)?371:480);if(&w== (hover>=0?&widgets[hover]:nullptr)&&highlightable(hover)&&w.d.type!=7&&hoverOverlay)blit(b,w.frames[1],w.d.x,w.d.y,w.d.w,w.d.h,false,screen==32&&modernizationRow(w.d.id)?207:0,screen==32&&modernizationRow(w.d.id)?371:480);}if(optionsScreen())drawOptions(b);if(screen==8||screen==9)drawSaveSlots(b);for(const auto& w:widgets)if(w.d.id==332)drawHelp(b,w.d);if(screen==21)drawCredits(b);if(screen==20||screen==10)drawResults(b);if(withCursor)blit(b,cursors[cursor],std::clamp(mx,0,604),std::clamp(my,0,444),36,36,false);return b;}
};
// Requested input-safety modernization: drain the movie's queued gesture and
// wait for release before the menu may observe a new activation.
struct MenuStartupHandoff {
 bool waiting=false;Uint64 unlockAt=0;
 explicit MenuStartupHandoff(bool startup,Uint64 now):waiting(startup),unlockAt(now+350){}
 static bool activation(const SDL_Event& e){return e.type==SDL_EVENT_KEY_DOWN||e.type==SDL_EVENT_KEY_UP||e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP||e.type==SDL_EVENT_MOUSE_WHEEL||e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||e.type==SDL_EVENT_GAMEPAD_BUTTON_UP||e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION;}
 bool consume(const SDL_Event& e)const{return waiting&&activation(e);}
 void drained(Uint64 now,bool held){if(waiting&&now>=unlockAt&&!held)waiting=false;}
};
#include "campaign-save-menu.h"
#include "mission-results-menu.h"
struct MenuGamepadNavigation {
 SDL_Gamepad* pad=nullptr;int heldDirection=0;Uint64 repeatAt=0,startupUnlockAt=0;
 enum class ClickState {Idle,Pressed,ReleasePending,Released};
 ClickState click=ClickState::Idle;bool pressedPresented=false,releasedPresented=false,awaitingStartupRelease=false;
 explicit MenuGamepadNavigation(bool waitForRelease=false):awaitingStartupRelease(waitForRelease){scan();if(waitForRelease)startupUnlockAt=SDL_GetTicks()+350;}
 static bool releaseGate(bool& waiting,bool held,Uint64 now=0,Uint64 unlockAt=0){if(!waiting)return false;if(now<unlockAt)return true;if(!held)waiting=false;return true;}
 ~MenuGamepadNavigation(){if(pad)SDL_CloseGamepad(pad);}
 void scan(){if(pad&&SDL_GamepadConnected(pad))return;if(pad){SDL_CloseGamepad(pad);pad=nullptr;}heldDirection=0;int count=0;SDL_JoystickID* ids=SDL_GetGamepads(&count);for(int i=0;i<count&&!pad;i++)pad=SDL_OpenGamepad(ids[i]);SDL_free(ids);}
 bool event(const SDL_Event& e,Menu& menu,SDL_Window* window){if(e.type==SDL_EVENT_GAMEPAD_ADDED||e.type==SDL_EVENT_GAMEPAD_REMOVED){scan();menu.observeController(pad!=nullptr);return true;}if(e.type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e.type!=SDL_EVENT_GAMEPAD_BUTTON_UP&&e.type!=SDL_EVENT_GAMEPAD_AXIS_MOTION)return false;if(!pad||e.gbutton.which!=SDL_GetGamepadID(pad)||!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS))return true;if(awaitingStartupRelease)return true;if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||(e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&std::abs(int(e.gaxis.value))>10000))menu.controllerInput();if((e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||e.type==SDL_EVENT_GAMEPAD_BUTTON_UP)&&menu.highScoreControllerKey(SDL_GamepadButton(e.gbutton.button),e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN))return true;if(e.type==SDL_EVENT_GAMEPAD_BUTTON_UP){if(e.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH&&click==ClickState::Pressed)click=ClickState::ReleasePending;return true;}if(e.type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN||click!=ClickState::Idle)return true;switch(e.gbutton.button){case SDL_GAMEPAD_BUTTON_DPAD_UP:menu.navigate(0,-1);break;case SDL_GAMEPAD_BUTTON_DPAD_DOWN:menu.navigate(0,1);break;case SDL_GAMEPAD_BUTTON_DPAD_LEFT:menu.navigate(-1,0);break;case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:menu.navigate(1,0);break;case SDL_GAMEPAD_BUTTON_SOUTH:menu.controllerPress();click=ClickState::Pressed;pressedPresented=false;break;case SDL_GAMEPAD_BUTTON_EAST:menu.controllerBack();break;default:break;}return true;}
 void presented(){if(click==ClickState::Pressed||click==ClickState::ReleasePending)pressedPresented=true;else if(click==ClickState::Released)releasedPresented=true;}
 void cancel(Menu& menu){click=ClickState::Idle;pressedPresented=releasedPresented=false;menu.pendingControllerAction=-1;menu.cancelDrag();menu.motion(-1,-1);}
 void tick(Menu& menu,SDL_Window* window){menu.observeController(pad&&SDL_GamepadConnected(pad));if(pad&&!SDL_GamepadConnected(pad)){cancel(menu);scan();}if(!pad||!(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)){heldDirection=0;return;}if(click==ClickState::ReleasePending&&pressedPresented){menu.controllerRelease();click=ClickState::Released;releasedPresented=false;}else if(click==ClickState::Released&&releasedPresented){menu.commitControllerAction();click=ClickState::Idle;}if(click!=ClickState::Idle){heldDirection=0;return;}bool anyHeld=false;for(int button=0;button<SDL_GAMEPAD_BUTTON_COUNT;button++)anyHeld|=SDL_GetGamepadButton(pad,SDL_GamepadButton(button));if(releaseGate(awaitingStartupRelease,anyHeld,SDL_GetTicks(),startupUnlockAt)){heldDirection=0;return;}const double lx=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX),ly=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY),rx=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHTX),ry=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHTY);const bool right=std::hypot(rx,ry)>std::hypot(lx,ly);const double x=right?rx:lx,y=right?ry:ly;int direction=0;if(std::max(std::abs(x),std::abs(y))>10000)direction=std::abs(x)>std::abs(y)?(x>0?4:3):(y>0?2:1);if(!direction){heldDirection=0;return;}const Uint64 now=SDL_GetTicks();if(direction!=heldDirection||now>=repeatAt){menu.controllerInput();switch(direction){case 1:menu.navigate(0,-1);break;case 2:menu.navigate(0,1);break;case 3:menu.navigate(-1,0);break;case 4:menu.navigate(1,0);break;}tankticsControllerLastInput=true;repeatAt=now+(direction!=heldDirection?320:150);heldDirection=direction;}}
};
void require(bool ok,const char*message){if(!ok)throw std::runtime_error(message);}
void sceneRetryReturnTests(Menu& menu){
 int checks=0;auto check=[&](bool ok,const char* why){require(ok,why);++checks;};const int savedCampaign=menu.selectedCampaign;
 for(int campaign=0;campaign<6;campaign++){menu.selectedCampaign=campaign;const int expected=campaign==4?2:campaign==5?24:campaign+3;check(menu.sceneReturnScreen(0,1)==expected,"Declining a lost mission returns to its actual mission-selection screen");check(menu.sceneReturnScreen(0,0)==0&&menu.sceneReturnScreen(1,1)==0&&menu.sceneReturnScreen(0,-1)==0,"Victory, load errors and explicit pause exit retain their existing frontend route");}
 check(Menu::sceneReplay(0,1,true,false,26),"Yes re-enters the same valid Training3 scene constructor");for(const auto& row:std::array<std::array<int,5>,5>{{{{1,1,1,0,26}},{{0,0,1,0,26}},{{0,1,0,0,26}},{{0,1,1,1,26}},{{0,1,1,0,-1}}}})check(!Menu::sceneReplay(row[0],row[1],bool(row[2]),bool(row[3]),row[4]),"Error, victory, No, application quit or unknown level cannot trigger retry");
 menu.selectedCampaign=4;menu.selectedLevel=3;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==2&&menu.selectedCampaign==4,"Training4 loss No displays original training mission menu");menu.action(24);check(menu.requestedLevel==27&&menu.selectedLevel==3,"Training4 remains normally selectable after returning from loss");check(Menu::sceneReplay(0,1,true,false,27)&&!Menu::sceneReplay(0,1,false,false,27)&&!Menu::sceneReplay(0,1,true,true,27),"Training4 retry accepts Yes and rejects No or application quit");
 menu.selectedCampaign=4;menu.selectedLevel=4;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==2&&menu.selectedCampaign==4,"Training5 loss No displays original training mission menu");menu.action(25);check(menu.requestedLevel==28&&menu.selectedLevel==4,"Training5 remains normally selectable after returning from loss");check(Menu::sceneReplay(0,1,true,false,28)&&!Menu::sceneReplay(0,1,false,false,28)&&!Menu::sceneReplay(0,1,true,true,28),"Training5 retry accepts Yes and rejects No or application quit");
 menu.selectedCampaign=4;menu.selectedLevel=5;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==2&&menu.selectedCampaign==4,"Training6 loss No displays original training mission menu");menu.action(26);check(menu.requestedLevel==29&&menu.selectedLevel==5,"Training6 remains normally selectable after returning from loss");check(Menu::sceneReplay(0,1,true,false,29)&&!Menu::sceneReplay(0,1,false,false,29)&&!Menu::sceneReplay(0,1,true,true,29),"Training6 retry accepts Yes and rejects No or application quit");
 menu.selectedCampaign=4;menu.selectedLevel=6;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==2&&menu.selectedCampaign==4,"Training7 loss No displays original training mission menu");menu.action(27);check(menu.requestedLevel==30&&menu.selectedLevel==6,"Training7 remains normally selectable after returning from loss");check(Menu::sceneReplay(0,1,true,false,30)&&!Menu::sceneReplay(0,1,false,false,30)&&!Menu::sceneReplay(0,1,true,true,30),"Training7 retry accepts Yes and rejects No or application quit");
 menu.selectedCampaign=4;menu.selectedLevel=7;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==2&&menu.selectedCampaign==4,"Training8 loss No displays original training mission menu");menu.action(28);check(menu.requestedLevel==31&&menu.selectedLevel==7,"Training8 remains normally selectable after returning from loss");check(Menu::sceneReplay(0,1,true,false,31)&&!Menu::sceneReplay(0,1,false,false,31)&&!Menu::sceneReplay(0,1,true,true,31),"Training8 retry accepts Yes and rejects No or application quit");
 {const auto progress=menu.progress;menu.progress[0]=4;menu.selectedCampaign=0;menu.selectedLevel=4;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==3&&menu.selectedCampaign==0,"StoneAge5 loss No returns to the original Stone Age mission menu");menu.action(45);check(menu.requestedLevel==4&&menu.selectedLevel==4,"StoneAge5 remains selectable after declining retry");check(Menu::sceneReplay(0,1,true,false,4)&&!Menu::sceneReplay(0,1,false,false,4)&&!Menu::sceneReplay(0,1,true,true,4),"StoneAge5 retry accepts Yes and rejects No or application quit");menu.progress=progress;}
 {const auto progress=menu.progress;menu.progress[0]=5;menu.selectedCampaign=0;menu.selectedLevel=5;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==3&&menu.selectedCampaign==0,"StoneAge6 loss No returns to the original Stone Age mission menu");menu.action(46);check(menu.requestedLevel==5&&menu.selectedLevel==5,"StoneAge6 remains selectable after declining retry");check(Menu::sceneReplay(0,1,true,false,5)&&!Menu::sceneReplay(0,1,false,false,5)&&!Menu::sceneReplay(0,1,true,true,5),"StoneAge6 retry accepts Yes and rejects No or application quit");menu.progress=progress;}
 {const auto progress=menu.progress;menu.progress[3]=5;menu.selectedCampaign=3;menu.selectedLevel=5;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==6,"Future6 decline returns to Future mission selection");menu.action(76);check(menu.requestedLevel==23&&menu.selectedLevel==5,"Future6 is normally selectable after declining retry");check(Menu::sceneReplay(0,1,true,false,23)&&!Menu::sceneReplay(0,1,false,false,23),"Future6 Yes retries the same original mission and No does not");menu.progress=progress;}
 menu.selectedCampaign=4;menu.selectedLevel=2;menu.loadScreen(menu.sceneReturnScreen(0,1));check(menu.screen==2&&menu.selectedCampaign==4,"Training3 loss No displays original training mission menu");menu.action(23);check(menu.requestedLevel==26&&menu.selectedLevel==2,"Training3 remains normally selectable after returning from loss");menu.loadScreen(0);menu.selectedCampaign=savedCampaign;
 std::cout<<checks<<" mission retry admission and frontend return checks passed\n";
}
int selftest(Menu&m){nativeHighScoreTests();menuBoundedNameInputTests(m.assetRoot);missionResultMenuTests(m);campaignResultSaveContinuityTests(m.assetRoot);nativeMissionResultTests();sceneRetryReturnTests(m);tankticsInputModeTests();int checks=0;auto check=[&](bool b){require(b,"self-test failure");checks++;};
 {Menu completion(m.assetRoot);completion.loadScreen(1);const auto ordinary=completion.widget(15).frames;for(int lesson=0;lesson<7;lesson++)completion.recordTrainingResult(lesson,0,false);completion.loadScreen(1);check(completion.widget(15).frames==ordinary);completion.recordTrainingResult(7,0,false);completion.loadScreen(1);check(completion.widget(15).frames[0]!=ordinary[0]&&completion.widget(15).frames[1]==ordinary[1]&&completion.widget(15).frames[2]==ordinary[2]);for(size_t pixel=0;pixel<ordinary[0].size();pixel++)if(completion.widget(15).frames[0][pixel]!=ordinary[0][pixel])check(completion.widget(15).frames[0][pixel]==209);Menu restored(m.assetRoot);check(restored.restoreCampaignSave(completion.campaignSave(u"Complete training")));restored.loadScreen(1);check(restored.widget(15).frames==completion.widget(15).frames);}
 for(size_t i=0;i<m.widgets.size();i++){auto d=m.widgets[i].d;check(m.hit(d.x,d.y)==int(i));check(m.hit(d.x+d.w,d.y+d.h)==int(i));}
 check(m.hit(-1,-1)==-1);check(m.hit(640,480)==-1);
 m.motion(400,150);m.button(true);check(m.widgets[m.hover].frame==3);m.button(false);check(m.tough&&m.widgets[m.hover].frame==2);m.button(true);check(m.widgets[m.hover].frame==4);m.motion(0,0);check(m.tough);m.motion(400,150);m.button(true);m.button(false);check(!m.tough);
 m.motion(60,150);m.button(true);check(m.widgets[m.hover].frame==2);m.button(false);check(m.destination==1&&m.screen==1);m.motion(300,380);m.button(false);m.motion(400,250);m.button(false);check(m.destination==11);m.motion(540,219);m.button(false);m.motion(60,250);m.button(false);check(m.destination==21&&m.screen==21);m.motion(200,390);m.button(false);
 m.motion(260,350);m.button(false);check(m.confirm&&m.help==originalText(346));m.answer(false);check(!m.confirm&&!m.quit);m.button(false);m.answer(true);check(m.quit);
 std::cout<<checks<<" native behavior checks passed\n";return 0;}
int menuControllerTests(const fs::path& assets){Menu m(assets);int checks=0;auto check=[&](bool ok){if(!ok)throw std::runtime_error("Controller menu navigation check failed at "+std::to_string(checks+1));checks++;};auto id=[&](){return m.hover>=0?m.widgets[m.hover].d.id:-1;};std::vector<int> sounds;m.sound=[&](int event){sounds.push_back(event);};
 auto click=[&](){m.controllerPress();m.controllerRelease();m.commitControllerAction();};
 m.navigate(0,1);check(id()==0);m.navigate(1,0);check(id()==3);m.navigate(0,1);check(id()==2);sounds.clear();m.controllerPress();check(m.screen==0&&m.left&&m.widgets[m.hover].frame==2&&sounds==std::vector<int>{0});m.controllerRelease();check(m.screen==0&&!m.left&&m.pendingControllerAction==2&&sounds==std::vector<int>({0,1}));m.commitControllerAction();check(m.screen==11);m.navigate(0,1);check(id()==103);m.controllerBack();check(m.screen==0);
 m.navigate(0,1);click();check(m.screen==1);m.navigate(0,1);check(id()==15);click();check(m.screen==2);m.navigate(0,1);check(id()==21);m.navigate(1,0);check(id()==22);click();check(m.requestedLevel==25);m.controllerBack();check(m.screen==1&&m.requestedLevel<0);m.controllerBack();check(m.screen==0);
 {Menu numbered(assets);numbered.unlockCampaign=true;for(int screen:{2,3,24}){numbered.loadScreen(screen);std::vector<int> levels;for(const auto& w:numbered.widgets)if(w.d.type==12&&w.enabled)levels.push_back(w.d.id);std::sort(levels.begin(),levels.end());check(levels.size()>1);for(size_t i=0;i<levels.size();i++){const auto& d=numbered.widget(levels[i]).d;numbered.motion(float(d.x+d.w/2),float(d.y+d.h/2));SDL_Event right{};right.type=SDL_EVENT_KEY_DOWN;right.key.key=SDLK_RIGHT;check(numbered.navigateKey(right));check(numbered.widgets[numbered.hover].d.id==levels[std::min(i+1,levels.size()-1)]);SDL_Event left{};left.type=SDL_EVENT_KEY_DOWN;left.key.key=SDLK_LEFT;check(numbered.navigateKey(left));check(numbered.widgets[numbered.hover].d.id==levels[i+1<levels.size()?i:i-1]);}}}
 {Menu campaigns(assets);campaigns.unlockCampaign=true;campaigns.loadScreen(1);campaigns.navigate(0,1);const auto focused=[&](){return campaigns.hover>=0?campaigns.widgets[campaigns.hover].d.id:-1;};check(focused()==15);for(int expected:{10,11,12,13,14}){campaigns.navigate(1,0);check(focused()==expected&&campaigns.screen==1&&campaigns.requestedLevel<0);}campaigns.navigate(1,0);check(focused()==14&&campaigns.widget(14).enabled);for(int expected:{13,12,11,10,15}){campaigns.navigate(-1,0);check(focused()==expected);}campaigns.navigate(-1,0);check(focused()==15);campaigns.navigate(1,0);campaigns.navigate(1,0);campaigns.navigate(1,0);check(focused()==12);campaigns.controllerPress();campaigns.controllerRelease();campaigns.commitControllerAction();check(campaigns.screen==4&&campaigns.selectedCampaign==1);campaigns.unlockCampaign=false;campaigns.progress={};campaigns.loadScreen(1);campaigns.navigate(0,1);for(int expected:{10,11}){campaigns.navigate(1,0);check(focused()==expected);}for(int expected:{12,13,14}){campaigns.navigate(1,0);check(focused()==expected&&!campaigns.widget(expected).enabled&&campaigns.widget(expected).frame==3);const int era=campaigns.selectedCampaign;const auto progress=campaigns.progress;campaigns.hoverOverlay=false;const auto unlit=campaigns.compose();campaigns.hoverOverlay=true;check(campaigns.compose()!=unlit);campaigns.controllerPress();campaigns.controllerRelease();campaigns.commitControllerAction();check(campaigns.screen==1&&campaigns.requestedLevel<0&&campaigns.selectedCampaign==era&&campaigns.progress==progress&&campaigns.widget(expected).frame==3);}campaigns.navigate(-1,0);check(focused()==13);const auto& locked=campaigns.widget(12).d;campaigns.motion(float(locked.x+locked.w/2),float(locked.y+locked.h/2));check(focused()==12&&campaigns.highlightable(campaigns.hover)&&!campaigns.clickable(campaigns.hover));campaigns.button(true);campaigns.button(false);check(campaigns.screen==1&&campaigns.requestedLevel<0);}
 {MenuStartupHandoff gate(true,100);SDL_Event e{};
  for(Uint32 type:{SDL_EVENT_KEY_DOWN,SDL_EVENT_KEY_UP,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP,SDL_EVENT_MOUSE_WHEEL,SDL_EVENT_GAMEPAD_BUTTON_DOWN,SDL_EVENT_GAMEPAD_BUTTON_UP,SDL_EVENT_GAMEPAD_AXIS_MOTION}){e.type=type;check(gate.consume(e));}
  e.type=SDL_EVENT_QUIT;check(!gate.consume(e));e.type=SDL_EVENT_GAMEPAD_ADDED;check(!gate.consume(e));
  gate.drained(449,false);check(gate.waiting);gate.drained(450,true);check(gate.waiting);gate.drained(451,false);check(!gate.waiting);
  e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;check(!gate.consume(e));e.type=SDL_EVENT_KEY_DOWN;check(!gate.consume(e));e.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;check(!gate.consume(e));
  MenuStartupHandoff direct(false,0);check(!direct.consume(e));
  Menu guarded(assets);guarded.motion(60,150);MenuStartupHandoff clickGate(true,0);
  for(Uint32 type:{SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}){e.type=type;if(!clickGate.consume(e))guarded.button(type==SDL_EVENT_MOUSE_BUTTON_DOWN);}
  check(guarded.screen==0&&!guarded.left);clickGate.drained(350,false);
  guarded.button(true);guarded.button(false);check(guarded.screen==1);
 }
 {Menu keys(assets);SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_DOWN;keys.navigateKey(e);e.key.key=SDLK_RETURN;check(keys.activateKey(e)&&keys.left&&keys.screen==0);e.key.repeat=true;check(keys.activateKey(e)&&keys.screen==0);e.key.repeat=false;e.type=SDL_EVENT_KEY_UP;check(keys.activateKey(e)&&keys.screen==1&&!keys.left);check(keys.activateKey(e)&&keys.screen==1);keys.loadScreen(0);e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_DOWN;keys.navigateKey(e);e.key.key=SDLK_RETURN;e.key.mod=SDL_KMOD_ALT;check(!keys.activateKey(e)&&!keys.left&&keys.screen==0);e.key.mod=0;keys.confirm=true;check(!keys.activateKey(e)&&keys.confirm&&!keys.quit);keys.confirm=false;e.key.key=SDLK_KP_ENTER;check(keys.activateKey(e)&&keys.left);keys.cancelDrag();e.type=SDL_EVENT_KEY_UP;check(keys.activateKey(e)&&keys.screen==0);}
 {Menu keys(assets);SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_DOWN;check(keys.navigateKey(e)&&keys.widgets[keys.hover].d.id==0);e.key.key=SDLK_RIGHT;check(keys.navigateKey(e)&&keys.widgets[keys.hover].d.id==3);e.key.key=SDLK_DOWN;check(keys.navigateKey(e)&&keys.widgets[keys.hover].d.id==2);e.key.key=SDLK_UP;check(keys.navigateKey(e)&&keys.widgets[keys.hover].d.id==3);const int selected=keys.hover;keys.confirm=true;e.key.key=SDLK_LEFT;check(keys.navigateKey(e)&&keys.hover==selected&&keys.confirm&&!keys.quit);keys.confirm=false;keys.editingSaveSlot=0;check(keys.navigateKey(e)&&keys.hover==selected);keys.editingSaveSlot=-1;e.type=SDL_EVENT_KEY_UP;check(!keys.navigateKey(e)&&keys.hover==selected);e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_F12;check(!keys.navigateKey(e)&&keys.hover==selected);}
 {Menu keys(assets);keys.saveDirectory=fs::temp_directory_path()/("tanktics-escape-check-"+std::to_string(SDL_GetPerformanceCounter()));SDL_Event escape{};escape.type=SDL_EVENT_KEY_DOWN;escape.key.key=SDLK_ESCAPE;
  for(const auto route:std::array<std::array<int,2>,11>{{{{1,0}},{{2,1}},{{3,1}},{{4,1}},{{5,1}},{{6,1}},{{24,1}},{{21,0}},{{11,0}},{{30,11}},{{31,11}}}}){keys.loadScreen(route[0]);escape.key.repeat=false;check(keys.navigateKey(escape)&&keys.screen==route[1]&&!keys.confirm&&!keys.quit);escape.key.repeat=true;check(keys.navigateKey(escape)&&keys.screen==route[1]&&!keys.confirm&&!keys.quit);}
  keys.loadScreen(0);escape.key.repeat=false;check(keys.navigateKey(escape)&&keys.confirm&&!keys.quit&&keys.help==originalText(346));escape.key.repeat=true;check(keys.navigateKey(escape)&&keys.confirm&&!keys.quit);escape.key.repeat=false;check(keys.navigateKey(escape)&&!keys.confirm&&!keys.quit&&keys.screen==0);escape.type=SDL_EVENT_KEY_UP;check(!keys.navigateKey(escape)&&!keys.confirm);escape.type=SDL_EVENT_KEY_DOWN;
  for(int screen:{8,9}){keys.loadScreen(3);keys.openSaveSlots(screen);check(keys.navigateKey(escape)&&keys.screen==3&&!keys.confirm);}
  keys.loadScreen(3);keys.openSaveSlots(9);keys.overwriteSaveSlot=0;keys.confirm=true;check(keys.navigateKey(escape)&&keys.screen==9&&!keys.confirm&&keys.overwriteSaveSlot<0);check(keys.navigateKey(escape)&&keys.screen==3);
  keys.openSaveSlots(9);keys.beginSaveName(0);check(keys.saveEditKey(SDLK_ESCAPE)&&keys.editingSaveSlot<0&&keys.screen==9);escape.key.repeat=true;check(keys.navigateKey(escape)&&keys.screen==9);escape.key.repeat=false;check(keys.navigateKey(escape)&&keys.screen==3);
  keys.loadScreen(0);keys.navigate(0,1);SDL_Event enter{};enter.type=SDL_EVENT_KEY_DOWN;enter.key.key=SDLK_RETURN;check(keys.activateKey(enter)&&keys.left);keys.pendingControllerAction=0;check(keys.navigateKey(escape)&&keys.confirm&&!keys.left&&keys.keyboardSelect<0&&keys.pendingControllerAction<0);enter.type=SDL_EVENT_KEY_UP;check(!keys.activateKey(enter)&&keys.screen==0&&keys.confirm&&!keys.quit);keys.answer(false);keys.controllerBack();check(keys.screen==0&&!keys.confirm&&!keys.quit);
 }
 for(int direction:{-1,1}){m.loadScreen(0);const auto& d=m.widget(4).d;m.motion(float(d.x+d.w/2),float(d.y+d.h/2));check(id()==4);m.navigate(direction,0);check(id()==2);click();check(m.screen==11&&!m.confirm);m.controllerBack();check(m.screen==0);}
 m.loadScreen(0);{const auto& d=m.widget(2).d;m.motion(float(d.x+d.w/2),float(d.y+d.h/2));check(id()==2);m.navigate(-1,0);check(id()==4);click();check(m.screen==21&&!m.confirm);m.controllerBack();check(m.screen==0);}
 bool settling=true;check(MenuGamepadNavigation::releaseGate(settling,false,100,350)&&settling);check(MenuGamepadNavigation::releaseGate(settling,false,349,350)&&settling);check(MenuGamepadNavigation::releaseGate(settling,true,350,350)&&settling);check(MenuGamepadNavigation::releaseGate(settling,false,351,350)&&!settling);
 bool waiting=true;check(MenuGamepadNavigation::releaseGate(waiting,true)&&waiting);check(MenuGamepadNavigation::releaseGate(waiting,true)&&waiting);check(MenuGamepadNavigation::releaseGate(waiting,false)&&!waiting);check(!MenuGamepadNavigation::releaseGate(waiting,true));
 m.loadScreen(0);m.navigate(0,1);m.navigate(0,1);m.navigate(0,1);check(id()==5);click();check(m.confirm&&m.help=="ARE YOU SURE? X/O");m.controllerBack();check(!m.confirm&&!m.quit);click();click();check(m.quit);{
 auto focusCheck=[&](bool ok,const char* why){require(ok,why);++checks;};Menu automatic(assets);focusCheck(!automatic.autoControllerFocus&&automatic.hover<0,"Fresh session leaves mouse menus without forced controller focus");automatic.observeController(true);focusCheck(automatic.autoControllerFocus&&automatic.widgets[automatic.hover].d.id==0,"Connected controller highlights Play without a button press");
 for(auto page:std::array<std::pair<int,int>,8>{{{0,0},{11,103},{32,710},{33,402},{30,500},{31,801},{21,302},{2,21}}}){automatic.loadScreen(page.first);focusCheck(automatic.navigable(automatic.hover)&&automatic.widgets[automatic.hover].d.id==page.second,"Each controller-session page opens at its first selectable option");}
 automatic.observeController(false);automatic.loadScreen(11);focusCheck(automatic.widgets[automatic.hover].d.id==103,"Controller detection stays remembered for the session after disconnect");automatic.motion(-1,-1);automatic.loadScreen(33);focusCheck(automatic.navigable(automatic.hover),"Pointer movement alone does not disable next-page controller focus");automatic.cursorClicked();automatic.observeController(true);automatic.loadScreen(11);focusCheck(!automatic.autoControllerFocus&&automatic.hover<0,"Mouse click overrides auto-focus despite a still-connected controller");automatic.controllerInput();focusCheck(automatic.autoControllerFocus&&automatic.widgets[automatic.hover].d.id==103,"Actual controller input resumes focus without an extra navigation press");Menu restarted(assets);focusCheck(!restarted.autoControllerFocus&&!restarted.controllerSeen,"Controller focus policy is session-only");
 }
 {
 auto navCheck=[&](bool ok,const char* why){require(ok,why);++checks;};Menu nav(assets);nav.unlockCampaign=true;nav.loadScreen(11);
 for(const auto& move:std::array<std::array<int,4>,8>{{{{412,1,0,410}},{{410,-1,0,412}},{{413,1,0,411}},{{411,-1,0,413}},{{412,0,1,413}},{{410,0,1,411}},{{413,0,-1,412}},{{411,0,-1,410}}}}){nav.focusMenuId(move[0]);nav.navigate(move[1],move[2]);navCheck(nav.widgets[nav.hover].d.id==move[3],"Options grid travels directly to its horizontal/vertical neighbor");}
 nav.loadScreen(31);nav.focusMenuId(801);nav.navigate(1,0);navCheck(nav.widgets[nav.hover].d.id==802,"Controls minus navigates right to plus");
 nav.loadScreen(1);for(int top:{15,10,11,12}){nav.focusMenuId(top);nav.navigate(0,1);navCheck(nav.widgets[nav.hover].d.y==243,"Era down selects the adjacent middle row instead of skipping to footer");}for(int bottom:{17,18,16}){nav.focusMenuId(bottom);nav.navigate(0,-1);navCheck(nav.widgets[nav.hover].d.y==243,"Era up selects the adjacent middle row instead of skipping to top");}nav.unlockCampaign=false;nav.progress={};nav.loadScreen(1);nav.focusMenuId(11);nav.navigate(0,1);navCheck(!nav.widgets[nav.hover].enabled&&nav.widgets[nav.hover].d.y==243,"Locked era row keeps normal focus navigation while its campaign remains unavailable");
 Menu history(assets);history.unlockCampaign=true;history.observeController(true);auto activate=[&](int id){navCheck(history.focusMenuId(id),"History route has a selectable target");history.controllerPress();history.controllerRelease();history.commitControllerAction();};auto selected=[&](int id){return history.hover>=0&&history.widgets[history.hover].d.id==id;};
 activate(0);activate(14);navCheck(history.screen==6,"Controller route opens Future mission page");history.controllerBack();navCheck(history.screen==1&&selected(14),"Back restores the previous era selection");history.controllerBack();navCheck(history.screen==0&&selected(0),"Back restores Play on main menu");activate(2);activate(410);history.controllerBack();navCheck(history.screen==11&&selected(410),"Gallery Back restores its original Options button");activate(412);history.focusMenuId(713);history.controllerBack();navCheck(selected(412),"New Stuff Back restores New Stuff on Options");activate(412);navCheck(selected(713),"Revisited submenu restores its last controller choice");history.cursorClicked();history.controllerBack();navCheck(!history.autoControllerFocus&&history.hover<0,"Mouse-click ownership disables history highlight on page entry");history.controllerInput();navCheck(selected(412),"Controller input restores remembered menu focus after mouse override");
 }
 std::cout<<checks<<" controller menu navigation and selection checks passed\n";return 0;}
int soundEventTests(const fs::path&assets){Menu m(assets);std::vector<int>events;m.sound=[&](int id){events.push_back(id);};int checks=0;auto check=[&](bool b){require(b,"Menu sound hook check failed");checks++;};
 m.motion(60,150);m.motion(61,151);check(events==std::vector<int>{3});m.button(true);m.button(false);check(events==std::vector<int>({3,0,1}));m.loadScreen(0);
 events.clear();m.motion(280,40);m.motion(100,440);m.motion(0,0);check(events.empty());
 m.motion(400,150);m.button(true);m.button(false);check(events==std::vector<int>({3,0,1}));
 events.clear();m.button(true);m.motion(0,0);m.button(false);check(events==std::vector<int>{0});
 m.motion(260,350);m.button(true);m.button(false);events.clear();m.motion(60,150);m.button(true);m.button(false);check(events.empty());
 std::cout<<checks<<" menu sound event checks passed\n";return 0;}
int pcControlsTests(const fs::path& home){
 Menu m(home/"assets");int checks=0;const auto check=[&](bool ok,const char* why){++checks;require(ok,why);};const int saved=tankticsMouseSensitivityPercent;m.loadScreen(11);m.action(411);check(m.screen==31&&m.optionHelp(332)=="CONTROLS","Options opens Controls in former Music Gallery position");check(m.mouseSensitivity==150,"Mouse defaults to150percent");const auto click=[&](int id){const auto d=m.widget(id).d;m.motion(float(d.x+d.w/2),float(d.y+d.h/2));m.button(true);m.button(false);};click(802);check(m.mouseSensitivity==155&&tankticsMouseSensitivityPercent==155,"Plus changes actual gameplay preference by5percent");click(801);check(m.mouseSensitivity==150,"Minus changes by5percent");m.motion(300,300);m.button(true);m.motion(640,40);m.heldTick();check(m.dragKnob==800&&m.mouseSensitivity==300,"Captured sensitivity drag reaches upper limit outside its row");m.motion(0,470);m.button(false);check(m.dragKnob<0&&m.mouseSensitivity==25&&m.screen==31,"Release clamps lower limit without activating another button");m.motion(400,300);m.heldTick();check(m.mouseSensitivity==25,"Unpressed movement cannot change sensitivity");m.setMouseSensitivity(175);const auto file=home/"tests/pc-controls-settings.ini";fs::create_directories(file.parent_path());m.saveSettings(file);Menu loaded(home/"assets");loaded.loadSettings(file);check(loaded.mouseSensitivity==175&&tankticsMouseSensitivityPercent==175,"Mouse sensitivity survives settings reload");{std::ofstream f(file);f<<"MOUSESENSITIVITY=999\n";}Menu invalid(home/"assets");invalid.loadSettings(file);check(invalid.mouseSensitivity==150&&tankticsMouseSensitivityPercent==150,"Invalid preference preserves150percent default");m.setMouseSensitivity(150);const auto indices=m.compose();std::vector<uint8_t> rgba(indices.size()*4);for(size_t i=0;i<indices.size();i++){for(int ch=0;ch<3;ch++)rgba[4*i+ch]=m.palette[indices[i]*3+ch];rgba[4*i+3]=255;}auto* surface=SDL_CreateSurfaceFrom(640,480,SDL_PIXELFORMAT_RGBA32,rgba.data(),640*4);require(surface,SDL_GetError());fs::create_directories(home/"screenshots");require(SDL_SaveBMP(surface,(home/"screenshots/pc-controls.bmp").string().c_str()),SDL_GetError());SDL_DestroySurface(surface);m.controllerBack();check(m.screen==11,"Controls Back returns to Options");tankticsMouseSensitivityPercent=saved;std::cout<<checks<<" actual PC Controls input persistence and rendering checks passed\n";return 0;
}

int pcDisplayAspectTests(const fs::path& home){
 Menu m(home/"assets");int checks=0;auto check=[&](bool ok,const char* why){++checks;require(ok,why);};m.loadScreen(33);const auto file=home/"tests/pc-display-settings.ini";fs::create_directories(file.parent_path());require(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());auto* window=SDL_CreateWindow("Display regression",800,600,SDL_WINDOW_HIDDEN);require(window,SDL_GetError());
 for(int id:{405,402,403,406}){m.action(id);check(m.widescreen==(id!=405)&&m.wideFormat==(id==403?1:id==406?2:0),"Each display choice selects its independent aspect");m.saveSettings(file);Menu read(home/"assets");read.loadSettings(file);check(read.widescreen==m.widescreen&&read.wideFormat==m.wideFormat,"Every aspect survives settings reload");GameplayWindow::fit(window,m.widescreen,m.wideFormat);int w=0,h=0;require(SDL_GetWindowSize(window,&w,&h),SDL_GetError());const double ratio=!m.widescreen?4.0/3:m.wideFormat==2?21.0/9:m.wideFormat==1?16.0/10:16.0/9;check(w>0&&h>0&&std::abs(w-h*ratio)<=1,"Actual SDL window follows chosen aspect without stretching");}
 for(int id:{402,403,405,406,404}){const auto a=m.widget(id).d;check(a.x>=112&&a.x+a.w<=528&&a.y>=224&&a.y+a.h<=346,"Display choices stay centered and clear of footer");}
 const auto indices=m.compose();std::vector<uint8_t> rgba(indices.size()*4);for(size_t i=0;i<indices.size();i++){for(int c=0;c<3;c++)rgba[4*i+c]=m.palette[indices[i]*3+c];rgba[4*i+3]=255;}auto* image=SDL_CreateSurfaceFrom(640,480,SDL_PIXELFORMAT_RGBA32,rgba.data(),640*4);require(image,SDL_GetError());fs::create_directories(home/"screenshots");require(SDL_SaveBMP(image,(home/"screenshots/pc-main-display.bmp").string().c_str()),SDL_GetError());SDL_DestroySurface(image);SDL_DestroyWindow(window);std::cout<<checks<<" PC aspect selection, persistence, window sizing and layout checks passed\n";return 0;
}
int soundOptionsTests(const fs::path&home){Menu m(home/"assets");int checks=0;auto check=[&](bool b,const char*why){require(b,why);checks++;};const auto sx=[](int x){return 115+int(std::lround((x-186)*.7));};const auto sy=[](int y){return y<240?186+int(std::lround((y-178)*.7)):228+int(std::lround((y-262)*.7));};const auto move=[&](Menu& target,float x,float y){if(target.screen==11&&(target.dragKnob>=0||y<330)){x=float(sx(int(x)));y=float(sy(int(y)));}target.motion(x,y);};std::vector<int>sounds,volumes;m.sound=[&](int id){sounds.push_back(id);};m.volumeChanged=[&](int n){volumes.push_back(n);};
 m.tough=true;move(m,400,250);m.button(true);m.button(false);check(m.screen==11&&m.widgets.size()==15,"Navigation/resource structure");check(m.optionSliderX(101)==342&&m.optionSliderX(105)==342,"Initial percent positioning");
 check(m.hit(sx(342),sy(262))>=0&&m.widgets[m.hit(sx(342),sy(262))].d.id==105,"Knob priority over track");check(m.widgets[m.hit(sx(186),sy(178))].d.id==104,"Track hitbox");
 move(m,480,280);sounds.clear();m.button(true);m.button(false);check(m.optionSliderX(105)==346&&m.fxVolume==81,"Original up formula");check(sounds==std::vector<int>{0},"FX preview without invented button clicks");
 move(m,150,280);m.button(false);check(m.optionSliderX(105)==342&&m.fxVolume==58,"Original down formula differs from up");
 move(m,350,280);m.button(true);for(int x=350;x<=423;x++){move(m,float(x),280);m.heldTick();}check(m.fxVolume==100&&m.optionSliderX(105)==394,"Drag upper endpoint");m.button(false);
 move(m,400,280);m.button(true);for(int x=400;x>=215;x--){move(m,float(x),280);m.heldTick();}check(m.fxVolume==0&&m.optionSliderX(105)==186,"Drag lower endpoint");m.button(false);
 move(m,250,195);m.button(false);check(m.musicVolume==47&&m.optionSliderX(101)==254,"Track release position and original up formula");
 check(!volumes.empty()&&volumes.back()==0,"Live FX callback");check(MenuAudio::gainFor(0)==0.0f&&MenuAudio::gainFor(75)==(100.0f/127.0f)*(95.0f/127.0f),"Original gain quantization");
 m.motion(540,219);m.button(true);m.button(false);check(m.screen==0&&m.tough&&m.widget(3).frame==2,"Return preserves difficulty and original state");move(m,400,250);m.button(false);check(m.screen==11&&m.fxVolume==0&&m.musicVolume==47,"Return retains values");
 // Captured drag stays with the pressed knob regardless of vertical drift or hit target.
 for(int knob:{101,105}){Menu drag(home/"assets");drag.loadScreen(11);int y=knob==101?195:280;int other=knob==101?105:101;int otherValue=knob==101?drag.fxVolume:drag.musicVolume;
  move(drag,350,float(y));drag.button(true);move(drag,423,-100);drag.heldTick();check(drag.dragKnob==knob&&drag.optionSliderX(knob)==394,"Drag above knob and fast horizontal motion");
  move(drag,215,600);drag.heldTick();check(drag.optionSliderX(knob)==186,"Drag below screen to lower endpoint");
  move(drag,423,float(knob==101?280:195));drag.heldTick();check(drag.optionSliderX(knob)==394&&drag.optionSliderX(other)==342&&(knob==101?drag.fxVolume:drag.musicVolume)==otherValue,"Drag cannot switch to other slider");
  move(drag,300,float(y));drag.button(false);check(drag.dragKnob==-1&&!drag.left&&drag.optionSliderX(knob)==271&&(knob==101?drag.musicVolume:drag.fxVolume)==40,"Release applies final position without track action");
  move(drag,450,float(y));drag.heldTick();check(drag.optionSliderX(knob)==271,"Released drag stops updating");
  move(drag,290,float(y));drag.button(true);drag.motion(540,219);drag.button(false);check(drag.screen==11&&drag.dragKnob==-1,"Release over return does not activate it");
  move(drag,float(drag.optionSliderX(knob)+29),float(y));drag.button(true);int before=drag.optionSliderX(knob);drag.cancelDrag();move(drag,423,-1);drag.heldTick();check(drag.dragKnob==-1&&drag.optionSliderX(knob)==before,"Focus-loss cancellation stops drag");
  move(drag,float(before+29),float(y));drag.button(true);drag.loadScreen(0);check(drag.dragKnob==-1&&!drag.left,"Screen transition clears drag");
  Menu unpressed(home/"assets");unpressed.loadScreen(11);move(unpressed,350,float(y));move(unpressed,423,-100);unpressed.heldTick();check(unpressed.optionSliderX(knob)==342,"Hover without press does not drag");
 }
 auto config=home/"tests/settings-roundtrip.ini";check(m.smoothMotion,"New settings enable accepted smooth motion by default");check(m.widescreen&&m.fullscreen&&m.wideFormat,"New settings default to requested fullscreen16:10");m.widescreen=true;m.saveSettings(config);Menu reread(home/"assets");reread.loadSettings(config);check(reread.widescreen&&reread.fullscreen,"Saved widescreen/fullscreen settings survive frontend reload");reread.fullscreen=false;reread.widescreen=false;reread.saveSettings(config);Menu windowed(home/"assets");windowed.loadSettings(config);check(!windowed.fullscreen&&!windowed.widescreen,"Explicit windowed4:3 settings survive reload");windowed.widescreen=true;windowed.wideFormat=true;windowed.saveSettings(config);Menu ten(home/"assets");ten.loadSettings(config);check(ten.widescreen&&ten.wideFormat&&!ten.fullscreen,"16:10 selection persists independently of borderless fullscreen");ten.wideFormat=false;ten.saveSettings(config);Menu nine(home/"assets");nine.loadSettings(config);check(nine.widescreen&&!nine.wideFormat,"Selected16:9 survives saved settings reload without forcing16:10");check(reread.fxVolume==0&&reread.musicVolume==47,"Local configuration roundtrip");check(reread.smoothMotion,"Enabled smooth motion persists with existing sound settings");TrainingSceneHost settingsHost;settingsHost.smoothMotion=m.smoothMotion;settingsHost.smoothMotionChanged=[&](bool enabled){m.smoothMotion=enabled;m.saveSettings(config);};settingsHost.toggleSmoothMotion();Menu disabled(home/"assets");disabled.loadSettings(config);check(!disabled.smoothMotion&&disabled.fxVolume==0&&disabled.musicVolume==47,"Pause setting callback persists Off without changing audio");settingsHost.toggleSmoothMotion();Menu enabled(home/"assets");enabled.loadSettings(config);check(enabled.smoothMotion,"Pause setting callback can persist On again");{std::ofstream f(home/"tests/settings-invalid.ini");f<<"FXVOL=-1\nAUDIOVOL=101\nSMOOTHMOTION=2\nSMOOTHMOTION=-1\n";}Menu invalid(home/"assets");invalid.loadSettings(home/"tests/settings-invalid.ini");check(invalid.fxVolume==75&&invalid.musicVolume==75,"Reject invalid persisted ranges");check(invalid.smoothMotion,"Malformed smoothing values retain the enabled default");{std::ofstream f(home/"tests/settings-invalid.ini");f<<"FXVOL=35\r\nAUDIOVOL=45\r\n";}Menu legacy(home/"assets");legacy.loadSettings(home/"tests/settings-invalid.ini");check(legacy.smoothMotion&&legacy.fxVolume==35&&legacy.musicVolume==45,"Old sound-only settings upgrade to smoothing On without losing audio");
 {std::ofstream f(home/"tests/settings-invalid.ini");f<<"WIDESCREEN=1\nWIDE1610=0\nSMOOTHIMAGE=1\n";}Menu oldDisplay(home/"assets");oldDisplay.loadSettings(home/"tests/settings-invalid.ini");check(oldDisplay.widescreen&&!oldDisplay.wideFormat,"Legacy16:9 selection remains selected while removed image filtering stays ignored");
 {int notified=-1,fxNotified=-1;Menu live(home/"assets");live.musicVolumeChanged=[&](int value){notified=value;};live.volumeChanged=[&](int value){fxNotified=value;};live.loadScreen(11);live.applyVolume(101,0,false);check(notified==0&&fxNotified==-1,"Music mute reaches the dedicated music callback without changing FX");live.applyVolume(101,63,false);check(notified==63&&live.musicVolume==63,"Music adjustment reaches its live playback callback");live.applyVolume(105,42,false);check(fxNotified==42&&notified==63,"FX slider retains its separate live callback");}
 {Menu options(home/"assets");check(options.highlight&&options.smoothMotion&&options.skyboxes&&!options.zoom&&options.tankPartPushing&&options.groupSelection,"Fresh New Stuff defaults enable all features except camera zoom");options.skyboxes=false;options.tankPartPushing=false;options.groupSelection=false;options.loadScreen(11);const auto click=[&](int id){options.revealModernization(id);const auto d=options.widget(id).d;options.motion(float(d.x+d.w/2),float(d.y+d.h/2));options.button(true);options.button(false);};

 for(int id:{102,103,106,107,302,410,411,412,413}){
  const auto corners=[&](){const auto d=options.widget(id).d;const auto composed=options.compose();bool clear=true;for(auto point:{std::pair<int,int>{0,0},{d.w-1,0},{0,d.h-1},{d.w-1,d.h-1}}){const size_t i=size_t(d.y+point.second)*640+d.x+point.first;clear&=composed[i]==options.base[i];}return clear;};
  const auto d=options.widget(id).d;options.motion(float(d.x+d.w/2),float(d.y+d.h/2));check(corners(),"Nine button corners stay transparent on hover");options.button(true);check(corners(),"Nine button corners stay transparent while pressed");
  if(id>=410&&id<=413){const auto& pressed=options.widget(id).frames[2];const auto original=Menu::read(home/"assets/screen-21/widget_302_2.idx",40*40);check(pressed[size_t(d.h/2)*d.w+d.w/2]==original[8*40+10],"Large pressed face shares original X recessed shading");}
  options.button(false);if(options.screen!=11)options.loadScreen(11);options.motion(float(d.x+d.w/2),float(d.y+d.h/2));options.motion(320,180);check(corners(),"Nine button corners stay transparent after release and pointer leave");
 }

 for(int screen:{30,31,32,33}){
  std::vector<int> ids{302};if(screen==30)for(int id=500;id<507;id++)ids.push_back(id);if(screen==31){ids.push_back(801);ids.push_back(802);}
  options.loadScreen(screen);
  for(int id:ids){const auto d=options.widget(id).d;auto clearCorners=[&](){const auto image=options.compose();for(auto point:{std::pair<int,int>{0,0},{d.w-1,0},{0,d.h-1},{d.w-1,d.h-1}}){const size_t i=size_t(d.y+point.second)*640+d.x+point.first;if(image[i]!=options.base[i])return false;}return true;};
   options.motion(float(d.x+d.w/2),float(d.y+d.h/2));check(clearCorners(),"Submenu button corners stay transparent on hover");options.button(true);check(clearCorners(),"Submenu button corners stay transparent while pressed");options.button(false);if(options.screen!=screen)options.loadScreen(screen);options.motion(float(d.x+d.w/2),float(d.y+d.h/2));options.motion(320,180);check(clearCorners(),"Submenu button corners stay transparent after release and pointer leave");
  }
 }
 options.loadScreen(11);options.requestedMovie=-1;
 for(int frame=0;frame<3;frame++){const auto original=Menu::read(home/"assets/screen-21"/("widget_302_"+std::to_string(frame)+".idx"),40*40);check(options.widget(302).frames[frame][20*40+20]==original[20*40+20]&&options.widget(302).frames[frame][0]==0&&options.widget(302).frames[frame][39]==0&&options.widget(302).frames[frame][1599]==0,"Original X foreground remains intact with transparent corners in all states");}const auto originalCanvas=Menu::read(home/"assets/base.idx",640*480);check(std::equal(options.base.begin()+417*640,options.base.begin()+424*640,originalCanvas.begin()+417*640),"Complete original footer upper contour including thin dark-red edge is retained");const auto x=options.widget(302).d;options.motion(float(x.x+20),float(x.y+20));check(options.help=="RETURN TO MAIN MENU","X hover restores contextual footer help");options.button(true);check(options.widget(302).frame==2&&options.screen==11,"X visibly presses before returning");options.cancelDrag();options.widget(302).frame=0;options.motion(400,300);const auto transparentX=options.compose();check(transparentX[size_t(x.y)*640+x.x]==options.base[size_t(x.y)*640+x.x]&&transparentX[size_t(x.y+39)*640+x.x+39]==options.base[size_t(x.y+39)*640+x.x+39],"X corner transparency survives opaque widget state after hover");check(options.widget(332).d.y==424&&options.widget(332).d.h==40&&!options.clickable(options.hit(320,440)),"Original footer label is full size and not a Back button");
 for(int id:{102,103,106,107})for(const auto& frame:options.widget(id).frames){const auto d=options.widget(id).d;check(frame.front()==0&&frame[d.w-1]==0&&frame[size_t(d.h-1)*d.w]==0&&frame.back()==0,"All four arrow corners are transparent in every original frame");}check(options.widget(410).d.x+options.widget(410).d.w==640-options.widget(412).d.x&&options.widget(302).d.x+options.widget(302).d.w==640-options.widget(412).d.x,"Right buttons and X share symmetric inset with left controls");int galleryLoads=0;options.galleryLoadingFrame=[&](){check(options.screen==11,"Loading feedback is presented before gallery preparation changes the screen");++galleryLoads;};check(Menu::read(home/"assets/gallery-loading.idx",640*480).front()==1,"Original loading panel is available to normal frontend");
 check(std::none_of(options.widgets.begin(),options.widgets.end(),[](const Widget& w){return w.d.id==420||w.d.id==421;}),"New Stuff replaces both mode selectors");
 click(412);check(options.screen==32,"New Stuff opens its own submenu");const bool smooth=options.smoothMotion;click(711);check(options.smoothMotion!=smooth&&options.displaySettingsDirty,"Individual checkbox applies directly");click(712);check(options.skyboxes&&options.activeSkyboxes(),"Sky checkbox applies without a master mode");check(!options.activeTankPartPushing(),"Explicitly disabled part pushing stays off until toggled");click(714);check(options.activeTankPartPushing()&&options.widget(714).d.y+options.widget(714).d.h<424,"New fifth checkbox activates pushing and fits above footer");check(!options.activeGroupSelection(),"Explicitly disabled Group Selection stays off until toggled");options.focusMenuId(710);for(int n=0;n<5;++n)options.navigate(0,1);check(options.widgets[options.hover].d.id==715&&options.widget(715).d.y>=207&&options.widget(715).d.y+options.widget(715).d.h<=371,"Controller focus scrolls new last checkbox fully into view");click(715);check(options.activeGroupSelection(),"Group Selection has an independent saved toggle");options.focusMenuId(716);check(options.widget(716).d.y>=207&&options.widget(716).d.y+options.widget(716).d.h<=371,"Smart Tanks focus scrolls fully into main menu viewport");const bool smart=options.smartTanks;click(716);check(options.smartTanks!=smart,"Smart Tanks main menu toggle is independent");options.saveSettings(config);Menu savedChoices(home/"assets");savedChoices.loadSettings(config);check(savedChoices.bits()==options.bits(),"All modernization preferences survive restart");click(302);check(options.activeSkyboxes()&&options.activeSmoothMotion()==!smooth,"Back preserves edited choices");
 {Menu list(home/"assets");list.loadScreen(32);const auto before=list.compose();SDL_Event wheel{};wheel.type=SDL_EVENT_MOUSE_WHEEL;wheel.wheel.y=-2;check(list.optionsScrollEvent(wheel)&&list.optionsScroll.offset>0,"Mouse wheel scrolls New Stuff");const auto after=list.compose();bool fixed=true;for(int y=0;y<480;y++)if(y<207||y>=371)for(int x=0;x<640;x++)fixed&=before[y*640+x]==after[y*640+x];check(fixed,"Scrolling preserves fixed title Back and footer pixels");list.loadScreen(32);const auto original=list.bits();SDL_Event drag{};drag.type=SDL_EVENT_MOUSE_BUTTON_DOWN;drag.button.button=SDL_BUTTON_LEFT;drag.button.x=160;drag.button.y=245;check(list.optionsScrollEvent(drag),"List captures a potential touch scroll");drag.type=SDL_EVENT_MOUSE_MOTION;drag.motion.x=160;drag.motion.y=170;check(list.optionsScrollEvent(drag),"Dragging scrolls beyond the starting checkbox");drag.type=SDL_EVENT_MOUSE_BUTTON_UP;drag.button.button=SDL_BUTTON_LEFT;drag.button.x=160;drag.button.y=170;check(list.optionsScrollEvent(drag)&&list.bits()==original,"Scroll release cannot toggle a modernization");}
 click(413);check(options.screen==33&&options.widget(402).d.y==options.widget(403).d.y&&options.widget(404).d.y>options.widget(403).d.y,"Display choices remain separate with aspect pair above fullscreen");const bool full=options.fullscreen;click(404);check(options.fullscreen!=full,"Display submenu toggles shared fullscreen setting");click(402);check(options.widescreen&&!options.wideFormat,"16:9 selection shares pause semantics");click(403);check(options.widescreen&&options.wideFormat,"16:10 selection shares pause semantics");options.controllerBack();check(options.screen==11,"Display Back restores Options");
 click(410);check(galleryLoads==1&&options.widget(500).d.y==184&&options.screen==30&&options.galleryMovies==std::array<int,7>{{7,6,1,2,3,4,8}},"Animation gallery contains exactly the seven supplied clips");for(int i=0;i<7;i++)check(!options.galleryThumbs[i].empty(),"Actual supplied movie produces a thumbnail");click(502);check(options.requestedMovie==1&&options.screen==30,"Normal animation selection requests existing decoder without leaving gallery");options.requestedMovie=-1;options.controllerBack();check(options.screen==11,"Controller Back returns from animations to Options");click(411);check(galleryLoads==1&&options.screen==31&&options.optionHelp(332)=="CONTROLS","Controls replaces Music Gallery without media loading");click(802);check(options.mouseSensitivity==155,"Controls plus adjusts sensitivity by five percent");SDL_Event back{};back.type=SDL_EVENT_KEY_DOWN;back.key.key=SDLK_ESCAPE;check(options.navigateKey(back)&&options.screen==11,"Escape returns Controls to Options");click(302);check(options.screen==0,"Options Back returns to main menu");
 }
 std::cout<<checks<<" Sound Options checks passed\n";return 0;}
#include "campaign-credits-tests.h"
bool enterScene(Menu& menu,MenuAudio& audio,const fs::path& home,SDL_Window* window,SDL_Renderer* renderer,bool verifyOpening=false,bool flamethrowerDemo=false,const std::string& preview="",int smoothMotion=-1,Soundtrack* soundtrack=nullptr,bool toolboxCheck=false,bool iceBlasterCheck=false,const CoopCampaignHostRequest* coop=nullptr){
 for(;;){
 const bool trial=preview.empty()&&menu.requestedLevel>=32&&menu.requestedLevel<=39;const bool training=preview.empty()&&menu.requestedLevel==24;const bool training2=preview.empty()&&menu.requestedLevel==25;const bool training3=preview.empty()&&menu.requestedLevel==26;const bool training4=preview.empty()&&menu.requestedLevel==27;const bool training5=preview.empty()&&menu.requestedLevel==28;const bool training6=preview.empty()&&menu.requestedLevel==29;const bool training7=preview.empty()&&menu.requestedLevel==30;const bool training8=preview.empty()&&menu.requestedLevel==31;
 const std::string source=preview.empty()?(menu.requestedLevel>=0&&menu.requestedLevel<24&&Menu::implementedLevel(menu.requestedLevel/6,menu.requestedLevel%6)==menu.requestedLevel?"L:"+std::to_string(menu.requestedLevel):training?"L:24":training2?"L:25":training3?"L:26":training4?"L:27":training5?"L:28":training6?"L:29":training7?"L:30":training8?"L:31":trial?"L:"+std::to_string(menu.requestedLevel):""):preview;
 if(!training&&source.empty()){menu.requestedLevel=-1;menu.notice="This mission is not reconstructed yet.";return false;}
 const int mediaLevel=preview=="L:23"?23:menu.requestedLevel;menu.requestedLevel=-1;menu.cancelDrag();audio.stop();if(soundtrack)soundtrack->gameplay(mediaLevel>=0&&mediaLevel<24?mediaLevel/6:0,trial);
 TrainingSceneHost host{window,renderer,menu.fxVolume,verifyOpening,false,flamethrowerDemo,-1,{}};host.mouseSensitivityChanged=[&](int value){menu.mouseSensitivity=value;if(!verifyOpening)menu.saveSettings(home/"native-settings.ini");};host.bossFightSetup=preview=="L:23";if(coop)host.coopHost=*coop;host.toolboxCheck=toolboxCheck;host.iceBlasterCheck=iceBlasterCheck;host.tough=menu.sceneTough();host.mediaTick=[soundtrack](){if(soundtrack)soundtrack->pump();};host.weatherAmbienceGain=[soundtrack](float gain){if(soundtrack&&!soundtrack->setWeatherAmbience(gain))SDL_Log("Optional weather ambience gain unavailable: %s",SDL_GetError());};host.outcomeStarted=[soundtrack](){if(soundtrack)soundtrack->outcome();};host.pauseSound=[&audio](int event){audio.event(event);};host.fullscreen=menu.fullscreen;host.fullscreenChanged=[&](bool enabled){menu.fullscreen=enabled;if(!verifyOpening)menu.saveSettings(home/"native-settings.ini");};host.wideFormat=menu.wideFormat;host.widescreen=menu.widescreen;host.widescreenChanged=[&](bool enabled,int ten){menu.widescreen=enabled;menu.wideFormat=ten;GameplayWindow::fit(window,enabled,ten);if(!verifyOpening)menu.saveSettings(home/"native-settings.ini");};host.modernizations=menu;if(smoothMotion>=0)host.modernizations.smoothMotion=bool(smoothMotion);host.smoothMotion=host.modernizations.activeSmoothMotion();host.modernizationsChanged=[&](const ModernizationSettings& choices){static_cast<ModernizationSettings&>(menu)=choices;if(!verifyOpening)menu.saveSettings(home/"native-settings.ini");};
 const char* campaignNames[]={"Stone Age","Medieval","Industrial","Future"};const std::string campaignTitle=trial?"Tanktics - Time Trial "+std::to_string(mediaLevel-31):mediaLevel>=0&&mediaLevel<24?"Tanktics - "+std::string(campaignNames[mediaLevel/6])+" "+std::to_string(mediaLevel%6+1):"";
 SDL_SetWindowTitle(window,host.bossFightSetup?"Tanktics - Boss Fight Setup":iceBlasterCheck?"Tanktics - Ice Blaster check":toolboxCheck?"Tanktics - Toolbox check":training?"Tanktics - Training 1":training8?"Tanktics - Training 8":training7?"Tanktics - Training 7":training6?"Tanktics - Training 6":training5?"Tanktics - Training 5":training4?"Tanktics - Training 4":training3?"Tanktics - Training 3":training2?"Tanktics - Training 2":!campaignTitle.empty()?campaignTitle.c_str():source=="L:5"?"Tanktics - Stone Age 6":source=="L:4"?"Tanktics - Stone Age 5":source=="L:3"?"Tanktics - Stone Age 4":source=="L:2"?"Tanktics - Stone Age 3":source=="L:1"?"Tanktics - Stone Age 2":!source.empty()?"Tanktics - Stone Age 1":flamethrowerDemo?"Tanktics - Flamethrower demo":"Tanktics - Training 1");
 // Temporary pointer until the original crane ground-shadow targeting is ported.
 require(SDL_ShowCursor(),SDL_GetError());
 const int result=playLevelPreview(host,source,verifyOpening);static_cast<ModernizationSettings&>(menu)=host.modernizations;menu.widescreen=host.widescreen;menu.wideFormat=host.wideFormat;
 // The scene borrows this renderer and never destroys the frontend's SDL state.
 require(SDL_SetRenderTarget(renderer,nullptr),SDL_GetError());require(SDL_SetRenderViewport(renderer,nullptr),SDL_GetError());require(SDL_SetRenderClipRect(renderer,nullptr),SDL_GetError());
 require(SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());
 SDL_SetWindowTitle(window,"Tanktics");SDL_HideCursor();
 SDL_FlushEvents(SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP);
 const bool showTrialResults=result==0&&host.winner==0&&host.resultsReady&&preview.empty()&&trial;
 const bool showResults=!coop&&result==0&&host.winner==0&&host.resultsReady&&preview.empty()&&menu.selectedCampaign>=0&&menu.selectedCampaign<4&&!flamethrowerDemo&&!toolboxCheck&&!iceBlasterCheck;
 if(result==0&&(training||training2||training3||training4||training5||training6||training7||training8))menu.recordTrainingResult(menu.selectedLevel,host.winner,flamethrowerDemo||toolboxCheck||iceBlasterCheck);else if(!coop&&result==0&&preview.empty()&&!showResults)menu.recordCampaignResult(menu.selectedCampaign,menu.selectedLevel,host.winner,flamethrowerDemo||toolboxCheck||iceBlasterCheck);
 if(!coop&&result==0&&!host.quitRequested&&host.winner==0&&host.movie>=1){if(soundtrack)soundtrack->stop();const auto movieResult=playMediaMovie(window,renderer,home,host.movie,menu.fxVolume,[&](const SDL_Event& event){tankticsObserveInputDevice(event);return host.displayEvent(event);});if(movieResult==StartupResult::Quit)host.quitRequested=true;}
 if(!coop&&Menu::sceneReplay(result,host.winner,host.retryRequested,host.quitRequested,mediaLevel)){menu.requestedLevel=mediaLevel;audio.setVolume(menu.fxVolume);continue;}
 if(soundtrack&&!host.quitRequested)soundtrack->stop();
 const int returnScreen=!coop&&preview.empty()?menu.sceneReturnScreen(result,host.winner):0;
 if(showTrialResults&&!host.quitRequested)menu.beginTrialResults(host.results);else if(showResults&&!host.quitRequested)menu.beginResults(host.results);else menu.loadScreen(returnScreen);menu.motion(-1,-1);menu.quit=host.quitRequested;
 audio.setVolume(menu.fxVolume);
 if(result)menu.notice="World could not start: "+host.error;
 return result==0;
 }
}
void mediaSceneIntegrationTests(Menu& menu,MenuAudio& audio,const fs::path& home,SDL_Window* window,SDL_Renderer* renderer){
 const int savedTen=menu.wideFormat;menu.wideFormat=false; //Existing scripted pause sequence explicitly selects16:9.
 Soundtrack music;music.open(home.parent_path()/"game/data/audio/music",43);music.frontend();const auto progress=menu.progress;const int volume=menu.musicVolume;menu.musicVolume=43;for(int level:{24,0}){menu.requestedLevel=level;menu.selectedCampaign=level==24?4:0;menu.selectedLevel=0;require(enterScene(menu,audio,home,window,renderer,true,false,"",-1,&music),"Actual media-enabled Training/campaign scene returns normally");music.frontend();require(music.track==11&&!music.half&&music.stream&&menu.musicVolume==43&&menu.progress==progress,"Explicit ready handoff restores frontend music and preserves settings/progress");}menu.musicVolume=volume;menu.wideFormat=savedTen;std::cout<<"2 actual Training/campaign soundtrack callback and frontend return checks passed\n";
}
void gameplayWindowTests(SDL_Window* window){
 int checks=0;auto check=[&](bool ok,const char* why){require(ok,why);++checks;};
 int originalWidth=0,originalHeight=0;require(SDL_GetWindowSize(window,&originalWidth,&originalHeight),SDL_GetError());for(int aspect:{0,1,2,0,1,2}){const bool wide=aspect!=0,ten=aspect==2;GameplayWindow::apply(window,false,wide,ten);int width=0,height=0;check(SDL_GetWindowSize(window,&width,&height)&&std::abs(width-height*(wide?(ten?16.0/10:16.0/9):4.0/3))<=1&&height==originalHeight,"Repeated aspect switches preserve window height and selected proportions");}
 GameplayWindow::apply(window,true,true);check((SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0,"Actual SDL window enters desktop fullscreen");GameplayWindow::fit(window,true,true);GameplayWindow::apply(window,false,true);check(!(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN),"Fullscreen toggle restores a window");int width=0,height=0;check(SDL_GetWindowSize(window,&width,&height)&&std::abs(width-height*16.0/9)<=1&&height==originalHeight,"Leaving fullscreen after an aspect change restores window height and shape");
 SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_F11;check(GameplayWindow::fullscreenKey(e),"F11 toggles fullscreen");e.key.repeat=true;check(!GameplayWindow::fullscreenKey(e),"Held fullscreen key cannot flicker modes");e.key.repeat=false;e.key.key=SDLK_RETURN;e.key.mod=SDL_KMOD_ALT;check(GameplayWindow::fullscreenKey(e),"Alt Enter shares the fullscreen toggle");std::cout<<checks<<" native window aspect/fullscreen checks passed\n";
}
int levelIntegrationTests(Menu& menu,MenuAudio& audio,const fs::path& home,SDL_Window* window,SDL_Renderer* renderer){
 menu.wideFormat=true; // User-selected widescreen mode is the laptop16:10 aspect.
 gameplayWindowTests(window);
 int checks=0;auto check=[&](bool b,const char* why){require(b,why);++checks;};const auto progress=menu.progress;const auto id=SDL_GetWindowID(window);
 auto click=[&](int widget){const auto d=menu.widget(widget).d;menu.motion(float(d.x+d.w/2),float(d.y+d.h/2));menu.button(true);menu.button(false);};
 menu.fxVolume=37;menu.musicVolume=43;menu.tough=true;
 if(const char* scope=SDL_getenv("TANKTICS_STARTUP_LEVEL");scope&&(std::string(scope)=="L:32"||std::string(scope)=="L:33"||std::string(scope)=="L:34"||std::string(scope)=="L:35"||std::string(scope)=="L:36"||std::string(scope)=="L:37"||std::string(scope)=="L:38"||std::string(scope)=="L:39")){
  const int trialLevel=std::stoi(std::string(scope).substr(2))-32;click(0);click(10);check(menu.screen==24&&menu.widget(315+trialLevel).enabled,"Actual original trial menu exposes the reviewed course");click(315+trialLevel);check(menu.requestedLevel==32+trialLevel&&menu.selectedCampaign==5&&menu.selectedLevel==trialLevel&&Menu::implementedLevel(5,7)==39&&Menu::implementedLevel(5,8)<0,"Reviewed trial enters its own original source map and all eight original courses are admitted");check(enterScene(menu,audio,home,window,renderer,true),"Actual trial host executes original opening shared pause and menu return");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&menu.progress==progress,"Trial menu-return lifecycle preserves original progress");std::cout<<checks<<" focused actual TimeTrial"<<trialLevel+1<<" menu opening input pause and return checks passed\n";return 0;
 }
 if(const char* scope=SDL_getenv("TANKTICS_STARTUP_LEVEL");scope&&(std::string(scope)=="L:20"||std::string(scope)=="L:21"||std::string(scope)=="L:22"||std::string(scope)=="L:23"||(SDL_getenv("TANKTICS_ZOOM_TEST")&&(std::string(scope)=="L:6"||std::string(scope)=="L:12"||std::string(scope)=="L:18")))){
  const int index=std::stoi(std::string(scope).substr(2)),campaign=index/6,level=index%6,widget=41+campaign*10+level;menu.unlockCampaign=true;click(0);click(11+campaign);check(menu.screen==3+campaign&&menu.widget(widget).enabled,"Actual campaign menu exposes the reviewed mission");click(widget);check(menu.requestedLevel==index&&menu.selectedCampaign==campaign&&menu.selectedLevel==level,"Actual menu action requests the original campaign source scene");check(Menu::implementedLevel(3,5)==23,"Reviewed Future6 is admitted through its original campaign menu");check(enterScene(menu,audio,home,window,renderer,true),"Campaign normal scene executes opening pause and menu-return lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1,"Campaign scene returns cleanly to the same frontend");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&SDL_GetWindowID(window)==id&&audio.ready()&&!SDL_CursorVisible()&&!SDL_GetWindowRelativeMouseMode(window),"Campaign preserves progress settings window audio and cursor ownership");std::cout<<checks<<" focused campaign actual menu scene/pause/return lifecycle checks passed L:"<<index<<"; legacy StoneAge1 content suite not selected\n";return 0;
 }

 auto* probe=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,1,1);require(probe,SDL_GetError());
 for(int visit=0;visit<2;visit++){
  menu.tough=visit!=0;const auto bytes=menu.campaignSave(u"Profile launch").encode();NativeCampaignSave restored;menu.tough=!menu.tough;check(NativeCampaignSave::decode({bytes.begin(),bytes.end()},restored)&&menu.restoreCampaignSave(restored)&&menu.tough==(visit!=0),"Native saved Standard/Tough profile restores before normal campaign launch");
  check(menu.screen==0&&menu.requestedLevel<0,"Initial/returned main menu has no stale scene request");
  click(0);click(11);check(menu.screen==3&&menu.selectedCampaign==0,"Normal campaign navigation reaches Stone Age");
  click(42);check(menu.requestedLevel<0,"Locked Stone Age levels cannot enqueue a scene");
  click(41);check(menu.requestedLevel==0&&menu.selectedLevel==0&&menu.notice.empty(),"Normal Stone Age 1 release requests the source level");
  const bool started=enterScene(menu,audio,home,window,renderer,true);if(!started)throw std::runtime_error("Campaign-launched source simulation: "+menu.notice);check(started,"Campaign-launched source simulation runs and exits");
  check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1,"Source exit restores clean main menu input and consumes request");
  check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough==(visit!=0),"Source visits preserve progression/settings without awarding completion");
  check(SDL_GetWindowID(window)==id&&audio.ready()&&!SDL_CursorVisible()&&!SDL_GetWindowRelativeMouseMode(window),"Source visits retain frontend window/audio/custom cursor and restore absolute menu input");
  check(SDL_UpdateTexture(probe,nullptr,"\0\0\0\0",4)&&SDL_RenderTexture(renderer,probe,nullptr,nullptr)&&tanktics::present60(renderer),"Frontend texture survives source exit/re-entry");
 }
 check(!enterScene(menu,audio,home,window,renderer)&&menu.requestedLevel<0&&audio.ready(),"Empty scene request cannot reopen a stale source/Training level");
 SDL_DestroyTexture(probe);std::cout<<checks<<" original-level/menu lifecycle checks passed\n";return 0;
}
int trainingIntegrationTests(Menu& menu,MenuAudio& audio,const fs::path& home,SDL_Window* window,SDL_Renderer* renderer,bool smoothMotion=false){
 menu.wideFormat=false; // Keep this scripted9/off/on sequence explicit.
 int checks=0;auto check=[&](bool value,const char* why){require(value,why);checks++;};
 auto click=[&](int id){auto d=menu.widget(id).d;menu.motion(float(d.x+d.w/2),float(d.y+d.h/2));menu.button(true);menu.button(false);};
 menu.fxVolume=37;menu.musicVolume=43;menu.tough=true;const auto progress=menu.progress;
 {Menu outcome(home/"assets");const auto before=outcome.progress;check(outcome.recordTrainingResult(3,0,false)&&outcome.progress[4]==(before[4]|(1u<<12)),"Genuine Training4 win sets only its original completion bit");check(!outcome.recordTrainingResult(3,1,false)&&!outcome.recordTrainingResult(3,-1,false)&&!outcome.recordTrainingResult(3,0,true)&&!outcome.recordTrainingResult(8,0,false),"Training4 loss/exit/demo and invalid training index cannot award completion");}
 {Menu outcome(home/"assets");const auto before=outcome.progress;check(outcome.recordTrainingResult(4,0,false)&&outcome.progress[4]==(before[4]|(1u<<16)),"Genuine Training5 win sets only its original completion bit");check(!outcome.recordTrainingResult(4,1,false)&&!outcome.recordTrainingResult(4,-1,false)&&!outcome.recordTrainingResult(4,0,true)&&!outcome.recordTrainingResult(8,0,false),"Training5 loss/exit/demo and invalid training index cannot award completion");}
 {Menu outcome(home/"assets");const auto before=outcome.progress;check(outcome.recordTrainingResult(5,0,false)&&outcome.progress[4]==(before[4]|(1u<<20)),"Genuine Training6 win sets only its original completion bit");check(!outcome.recordTrainingResult(5,1,false)&&!outcome.recordTrainingResult(5,-1,false)&&!outcome.recordTrainingResult(5,0,true)&&!outcome.recordTrainingResult(8,0,false),"Training6 loss/exit/demo and invalid training index cannot award completion");}
 {Menu outcome(home/"assets");const auto before=outcome.progress;check(outcome.recordTrainingResult(6,0,false)&&outcome.progress[4]==(before[4]|(1u<<24)),"Genuine Training7 win sets only its original completion bit");check(!outcome.recordTrainingResult(6,1,false)&&!outcome.recordTrainingResult(6,-1,false)&&!outcome.recordTrainingResult(6,0,true)&&!outcome.recordTrainingResult(8,0,false),"Training7 loss/exit/demo and invalid training index cannot award completion");}
 {Menu outcome(home/"assets");const auto before=outcome.progress;check(outcome.recordTrainingResult(7,0,false)&&outcome.progress[4]==(before[4]|(1u<<28)),"Genuine Training8 win sets only its original completion bit");check(!outcome.recordTrainingResult(7,1,false)&&!outcome.recordTrainingResult(7,-1,false)&&!outcome.recordTrainingResult(7,0,true)&&!outcome.recordTrainingResult(8,0,false),"Training8 loss/exit/demo and invalid training index cannot award completion");}
 const Uint32 id=SDL_GetWindowID(window);SDL_Texture* probe=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,1,1);require(probe,SDL_GetError());
 for(int visit=0;visit<2;visit++){
  click(0);click(15);check(menu.screen==2&&menu.widget(28).enabled,"All eight recovered Training missions appear in the normal selection menu");
  click(21);check(menu.requestedLevel==24&&menu.selectedCampaign==4&&menu.selectedLevel==0,"Campaign menu requests only Training 1");
  check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Embedded Training opening and Escape return");
  check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1,"Return restores clean main menu input");
  check(!SDL_CursorVisible(),"Return restores the menu's custom cursor without a system pointer");
  check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough,"Return preserves settings/difficulty and awards no progress");
  check(SDL_GetWindowID(window)==id&&(SDL_WasInit(SDL_INIT_VIDEO)&SDL_INIT_VIDEO),"Training preserves frontend window and SDL video");
  check(SDL_UpdateTexture(probe,nullptr,"\0\0\0\0",4)&&SDL_RenderTexture(renderer,probe,nullptr,nullptr)&&tanktics::present60(renderer),"Frontend texture survives scene exit");
  check(audio.ready()&&audio.playClip(0),"Menu audio restored after scene audio closes");
 }
 for(int visit=0;visit<2;visit++){click(0);click(15);click(22);check(menu.requestedLevel==25&&menu.selectedCampaign==4&&menu.selectedLevel==1,"Original Training2 widget requests its own source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training2 original opening, shared sidebar/pause/Enter and menu handoff");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training2 exit restores same frontend window and clean menu input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training2 review visits preserve progression/settings and frontend audio/cursor ownership");}
 for(int visit=0;visit<2;visit++){click(0);click(15);click(23);check(menu.requestedLevel==26&&menu.selectedCampaign==4&&menu.selectedLevel==2,"Original Training3 widget requests its own recovered mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training3 original opening and shared sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training3 returns to the same frontend with clean input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training3 visits preserve progression/settings and frontend audio/cursor ownership");}
 for(int visit=0;visit<2;visit++){click(0);click(15);click(24);check(menu.requestedLevel==27&&menu.selectedCampaign==4&&menu.selectedLevel==3,"Original Training4 widget requests its own recovered mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training4 original opening and shared sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training4 returns to the same frontend with clean input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training4 visits preserve progression/settings and frontend audio/cursor ownership");}
 for(int visit=0;visit<2;visit++){click(0);click(15);click(25);check(menu.requestedLevel==28&&menu.selectedCampaign==4&&menu.selectedLevel==4,"Original Training5 widget requests its own recovered mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training5 original opening and shared sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training5 returns to the same frontend with clean input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training5 visits preserve progression/settings and frontend audio/cursor ownership");}
 for(int visit=0;visit<2;visit++){click(0);click(15);click(26);check(menu.requestedLevel==29&&menu.selectedCampaign==4&&menu.selectedLevel==5,"Original Training6 widget requests its own recovered mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training6 original opening and shared sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training6 returns to the same frontend with clean input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training6 visits preserve progression/settings and frontend audio/cursor ownership");}
 for(int visit=0;visit<2;visit++){click(0);click(15);click(27);check(menu.requestedLevel==30&&menu.selectedCampaign==4&&menu.selectedLevel==6,"Original Training7 widget requests its own recovered mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training7 original opening and shared sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training7 returns to the same frontend with clean input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training7 visits preserve progression/settings and frontend audio/cursor ownership");}
 for(int visit=0;visit<2;visit++){click(0);click(15);click(28);check(menu.requestedLevel==31&&menu.selectedCampaign==4&&menu.selectedLevel==7,"Original Training8 widget requests its own recovered mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Training8 original opening and shared sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Training8 returns to the same frontend with clean input");check(menu.progress==progress&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Training8 visits preserve progression/settings and frontend audio/cursor ownership");}
 {const auto before=menu.progress;menu.progress[0]=1;for(int visit=0;visit<2;visit++){click(0);click(11);click(42);check(menu.requestedLevel==1&&menu.selectedCampaign==0&&menu.selectedLevel==1,"Unlocked original second campaign widget requests its own source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"StoneAge2 actual briefing skip sidebar pause and menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Second campaign exits restore the same frontend window and clean input");check(menu.progress[0]==1&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Opening/exiting second campaign awards no win and retains frontend settings/audio/cursor");}menu.progress=before;}
 {const auto before=menu.progress;menu.progress[0]=2;for(int visit=0;visit<2;visit++){click(0);click(11);click(43);check(menu.requestedLevel==2&&menu.selectedCampaign==0&&menu.selectedLevel==2,"Unlocked original third campaign widget requests its own source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"StoneAge3 original opening Enter sidebar pause and menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Third campaign exits restore original frontend window and clean input");check(menu.progress[0]==2&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Opening and exiting third stage awards no win and preserves frontend audio settings cursor");}menu.progress=before;}
 {const auto before=menu.progress;menu.progress[0]=3;click(0);click(11);click(44);check(menu.requestedLevel==3&&menu.selectedCampaign==0&&menu.selectedLevel==3,"Fourth original campaign widget requests StoneAge4 source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"StoneAge4 original opening and normal sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Fourth campaign restores same frontend and clean input");check(menu.progress[0]==3&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"StoneAge4 test exit awards no victory and preserves settings audio and cursor");menu.progress=before;}
 {const auto before=menu.progress;menu.progress[0]=4;click(0);click(11);click(45);check(menu.requestedLevel==4&&menu.selectedCampaign==0&&menu.selectedLevel==4,"Fifth original campaign widget requests StoneAge5 source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"StoneAge5 original opening and normal sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Fifth campaign restores same frontend and clean input");check(menu.progress[0]==4&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"StoneAge5 test exit awards no victory and preserves settings audio and cursor");menu.progress=before;}
 {const auto before=menu.progress;menu.progress[0]=5;click(0);click(11);click(46);check(menu.requestedLevel==5&&menu.selectedCampaign==0&&menu.selectedLevel==5,"Sixth original campaign widget requests StoneAge6 source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"StoneAge6 original opening and normal sidebar pause/menu lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Sixth campaign restores same frontend and clean input");check(menu.progress[0]==5&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"StoneAge6 test exit awards no victory and preserves settings audio and cursor");menu.progress=before;}
 {const auto before=menu.progress;const bool priorAccess=menu.unlockCampaign;menu.unlockCampaign=true;for(int campaign:{1,2})for(int level=0;level<6;level++){click(0);click(11+campaign);click(41+campaign*10+level);const int scene=campaign*6+level;check(menu.requestedLevel==scene&&menu.selectedCampaign==campaign&&menu.selectedLevel==level,"Actual Medieval/Industrial menu click enqueues its distinct original scene");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Actual Medieval/Industrial menu request enters original gameplay and returns through pause");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&menu.notice.empty()&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Later campaign exits restore original frontend without an unconstructed mission notice");check(menu.progress==before&&menu.fxVolume==37&&menu.musicVolume==43&&menu.tough&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Later campaign menu-to-gameplay handoff preserves progress,settings,audio,cursor and window ownership");std::cout<<"Actual normal menu to original L:"<<scene<<" gameplay/pause/return passed\n";}menu.unlockCampaign=priorAccess;}
 {const auto before=menu.progress;const bool unlocked=menu.unlockCampaign;menu.unlockCampaign=true;click(0);click(14);click(73);check(menu.requestedLevel==20&&menu.selectedCampaign==3&&menu.selectedLevel==2,"Future3 original campaign widget requests its actual L20 source mission");check(enterScene(menu,audio,home,window,renderer,true,false,"",smoothMotion),"Future3 normal scene runs original opening sidebar pause and menu return lifecycle");check(menu.screen==0&&menu.requestedLevel<0&&!menu.quit&&!menu.left&&menu.dragKnob==-1&&SDL_GetWindowID(window)==id,"Future3 returns through the same frontend with clean input ownership");check(menu.progress==before&&audio.ready()&&!SDL_GetWindowRelativeMouseMode(window)&&!SDL_CursorVisible(),"Future3 scene review preserves progress audio and native cursor lifecycle");menu.unlockCampaign=unlocked;}
 SDL_Event close{};close.type=SDL_EVENT_QUIT;require(SDL_PushEvent(&close),SDL_GetError());
 menu.requestedLevel=24;menu.selectedCampaign=4;menu.selectedLevel=0;
 check(enterScene(menu,audio,home,window,renderer)&&menu.quit,"Window close requests application exit instead of reopening gameplay");
 check(menu.progress==progress&&SDL_GetWindowID(window)==id,"Window-close handoff preserves progress and frontend ownership");
  Menu outcome(home/"assets");const auto initial=outcome.progress[4];check(!outcome.recordTrainingResult(0,-1,false)&&!outcome.recordTrainingResult(0,1,false)&&!outcome.recordTrainingResult(0,0,true)&&outcome.progress[4]==initial,"Exit, loss and explicit combat demo award no Training progress");
  check(outcome.recordTrainingResult(0,0,false)&&outcome.progress[4]==(initial|1u),"Recovered player-zero win marks Training 1 complete in the source mask");outcome.loadScreen(2);check(outcome.widget(21).normalFrame==0,"Training 1 shows completed artwork after a genuine win result");check(!outcome.recordTrainingResult(1,-1,false)&&!outcome.recordTrainingResult(1,1,false)&&!outcome.recordTrainingResult(1,0,true),"Training2 exits/loss/demo cannot award completion");check(outcome.recordTrainingResult(1,0,false)&&outcome.progress[4]==(initial|0x11u),"Training2 genuine player-zero result marks its own original completion bit");outcome.loadScreen(2);check(outcome.widget(22).normalFrame==0,"Training2 completion uses original completed widget artwork");
 check(!outcome.recordTrainingResult(2,-1,false)&&!outcome.recordTrainingResult(2,1,false)&&!outcome.recordTrainingResult(2,0,true),"Training3 exit/loss/demo cannot award completion");check(outcome.recordTrainingResult(2,0,false)&&outcome.progress[4]==(initial|0x111u),"Training3 genuine win marks only its original completion bit");outcome.loadScreen(2);check(outcome.widget(23).normalFrame==0,"Training3 completion uses original completed artwork");
 SDL_DestroyTexture(probe);std::cout<<checks<<" menu/Training lifecycle checks passed\n";return 0;
}
int nativeVictoryResultSaveTests(const fs::path& home){const char* colorScope=SDL_getenv("TANKTICS_STARTUP_LEVEL");if(colorScope&&std::string(colorScope)=="difficulty-colors"){require(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());campaignDifficultyColorTests(home);SDL_Quit();return 0;}TrainingSceneHost victory;require(trainingSceneMedieval1StartupTest(&victory)==0,"Actual native campaign outcome fixture failed");require(SDL_Init(SDL_INIT_VIDEO),SDL_GetError());const char* scope=SDL_getenv("TANKTICS_STARTUP_LEVEL");if(scope&&std::string(scope)=="training1-native-result-save")actualTrainingVictorySaveTests(home/"assets",victory);else if(scope&&std::string(scope)=="trial1-native-result-save")actualTrialVictoryResultSaveTests(home/"assets",victory);else actualVictoryResultSaveTests(home/"assets",victory);SDL_Quit();return 0;}
// Interactive launches log locally; test/capture modes retain their piped output.
struct RuntimeLog {
 std::ofstream file;std::streambuf*out=nullptr,*err=nullptr;
 void open(const fs::path&p){file.open(p,std::ios::trunc);if(!file)throw std::runtime_error("Cannot open runtime log: "+p.string());out=std::cout.rdbuf(file.rdbuf());err=std::cerr.rdbuf(file.rdbuf());std::cout<<"Tanktics native menu startup\n"<<std::flush;}
 ~RuntimeLog(){if(out){std::cout.flush();std::cerr.flush();std::cout.rdbuf(out);std::cerr.rdbuf(err);}}
};
static void SDLCALL runtimeSDLLog(void*,int,SDL_LogPriority,const char*message){std::cerr<<message<<'\n';}
bool prepareMenuEntry(Menu& menu,MenuLevelBackdrop& backdrop,Soundtrack& soundtrack,SDL_Window* window,SDL_Renderer* renderer,const fs::path& home){
 if(!menu.activeMenuBackdrop()){backdrop.suspend();return true;}
 if(backdrop.state||backdrop.unavailable)return true;
 soundtrack.stop();
 while(!menu.quit){
  SDL_Event event{};while(SDL_PollEvent(&event)){tankticsObserveInputDevice(event);if(event.type==SDL_EVENT_QUIT){menu.quit=true;break;}if(GameplayWindow::fullscreenKey(event)){menu.fullscreen=!menu.fullscreen;GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wideFormat);menu.saveSettings(home/"native-settings.ini");}}
  if(menu.quit)return false;
  SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);
  if(backdrop.draw(renderer,0,menu.activeThunderstorms())||backdrop.unavailable)return true;
#ifdef __ANDROID__
  tankticsRenderPresent(renderer);
#else
  tanktics::present60(renderer);
#endif
  SDL_Delay(4);
 }
 return false;
}
void renderMenuPointer(SDL_Renderer* renderer,SDL_Texture* texture,float x,float y){
 SDL_FRect bounds{};if(!SDL_GetRenderLogicalPresentationRect(renderer,&bounds))throw std::runtime_error(SDL_GetError());
 int width,height;SDL_RendererLogicalPresentation mode;SDL_GetRenderLogicalPresentation(renderer,&width,&height,&mode);
 SDL_FRect target{bounds.x+x*bounds.w/640,bounds.y+y*bounds.h/480,36*bounds.w/640,36*bounds.h/480};
 SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);const bool drawn=SDL_RenderTexture(renderer,texture,nullptr,&target);SDL_SetRenderLogicalPresentation(renderer,width,height,mode);if(!drawn)throw std::runtime_error(SDL_GetError());
}
#ifdef TANKTICS_COOP_LAN
void coopFrontendTests(Menu& menu,SDL_Window* window,SDL_Renderer* renderer,const fs::path& captures){
 CoopMenuOverlay overlay;
 const auto savedSound=menu.sound;
 std::vector<int> sounds;
 menu.sound=[&](int cue){sounds.push_back(cue);};
 menu.openCoop=[&]{overlay.open();};
 menu.loadScreen(1);
 const auto entry=CoopMenuOverlay::entry();
 const auto render=[&](){auto pixels=menu.compose();overlay.compose(menu,pixels);return pixels;};
 const auto capture=[&](const char* name){
  const auto pixels=render();
  std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(
   SDL_CreateSurface(640,480,SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);
  if(!image)throw std::runtime_error(SDL_GetError());
  for(int y=0;y<480;++y)for(int x=0;x<640;++x){
   auto* pixel=static_cast<uint8_t*>(image->pixels)+y*image->pitch+x*4;
   const int index=pixels[y*640+x]*3;
   std::copy_n(menu.palette.data()+index,3,pixel);pixel[3]=255;
  }
  if(!SDL_SaveBMP(image.get(),(captures/name).string().c_str()))throw std::runtime_error(SDL_GetError());
 };
 {
  CoopMenuOverlay controller;
  controller.open(true);
  const auto focus=[&](int expected){
   if(controller.focusedCommand()!=expected)throw std::runtime_error("Co-op controller focus did not follow the displayed layout");
  };
  const auto button=[&](SDL_GamepadButton value){
   SDL_Event e{};e.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;e.gbutton.button=value;
   if(!controller.event(e,window,renderer,menu,true))throw std::runtime_error("Co-op controller input was not routed");
  };
  focus(2);
  button(SDL_GAMEPAD_BUTTON_DPAD_DOWN);focus(0);
  button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT);focus(1);
  button(SDL_GAMEPAD_BUTTON_DPAD_DOWN);focus(99);
  button(SDL_GAMEPAD_BUTTON_DPAD_UP);focus(1);
  button(SDL_GAMEPAD_BUTTON_DPAD_UP);focus(2);
  controller.open();
  focus(-1);
  button(SDL_GAMEPAD_BUTTON_DPAD_DOWN);focus(2);
  SDL_Event select{};select.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;select.gbutton.button=SDL_GAMEPAD_BUTTON_SOUTH;
  controller.event(select,window,renderer,menu,true);
  select.type=SDL_EVENT_GAMEPAD_BUTTON_UP;controller.event(select,window,renderer,menu,true);
  focus(0);
  sounds.clear();
 }
 capture("coop-menu-entry.bmp");
 menu.motion(float(entry.x+entry.w/2),float(entry.y+entry.h/2));
 menu.button(true);menu.button(false);
 if(!overlay.active()||sounds!=std::vector<int>({3,0,1}))throw std::runtime_error("Native Co-op entry must press, release and open");
 const auto mouse=[&](int x,int y,bool down){
  SDL_Event e{};e.type=down?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP;e.button.button=SDL_BUTTON_LEFT;
  if(!SDL_RenderCoordinatesToWindow(renderer,float(x),float(y),&e.button.x,&e.button.y)||
      !overlay.event(e,window,renderer,menu,true))throw std::runtime_error("Co-op menu input routing");
 };
 const auto click=[&](int x,int y){mouse(x,y,true);mouse(x,y,false);};
 const auto shown=render();
 mouse(200,245,true);
 if(render()==shown)throw std::runtime_error("Native Host depression did not change rendered pixels");
 mouse(200,245,false);
 if(overlay.level()!=0)throw std::runtime_error("Host form must default to Stone Age 1");
 capture("coop-menu-name.bmp");
 click(320,208);
 SDL_Event nameInput{};
 nameInput.type=SDL_EVENT_TEXT_INPUT;
 nameInput.text.text="Stone Patrol";
 if(!overlay.event(nameInput,window,renderer,menu,true)||overlay.lobbyName()!="Stone Patrol")
  throw std::runtime_error("Co-op lobby name field did not receive text");
 capture("coop-menu-name-editing.bmp");
 click(235,248);
 capture("coop-menu-eras.bmp");
 click(518,245);
 const auto savedProgress=menu.campaignSave(menu.loadedSaveLabel);
 auto progress=savedProgress;
 progress.progress[3]=0;
 progress.standardWins[3]=1;
 progress.toughWins[3]=2;
 if(!menu.restoreCampaignSave(progress))throw std::runtime_error("Cannot load co-op completion fixture");
 Menu singlePlayer(menu.assetRoot);
 if(!singlePlayer.restoreCampaignSave(progress))throw std::runtime_error("Cannot load campaign completion fixture");
 singlePlayer.loadScreen(6);
 const auto completion=render();
 const auto backdrop=completion[240*640+320];
 for(int y=235;y<=413;++y){
  const int leftEnd=y<324?203:250;
  const int rightStart=y<324?436:388;
  const auto pixel=[&](int x){return completion[y*640+x]==backdrop;};
  for(int x=42;x<leftEnd;++x)if(!pixel(x))throw std::runtime_error("Left co-op level recess is visible");
  for(int x=rightStart;x<601;++x)if(!pixel(x))throw std::runtime_error("Right co-op level recess is visible");
 }
 for(int id:{71,72}){
  const auto& widget=singlePlayer.widget(id);
  const auto& d=widget.d;
  for(int y=0;y<d.h;++y)for(int x=0;x<d.w;++x){
   const auto color=widget.frames[0][y*d.w+x];
   if(color&&completion[(d.y+y)*640+d.x+x]!=color)
    throw std::runtime_error("Co-op selector must preserve loaded campaign completion colors");
  }
 }
 capture("coop-menu-levels.bmp");
 click(382,276);
 if(overlay.level()!=23||overlay.lobbyName()!="Stone Patrol")
  throw std::runtime_error("A locked campaign level must remain selectable in the co-op host form");
 menu.restoreCampaignSave(savedProgress);
 capture("coop-menu-host-form.bmp");
 const auto hostForm=render();
 const auto cornerMatches=[&](int x,int y,int outside){return hostForm[y*640+x]==hostForm[y*640+outside];};
 const auto corners=[&](int nameTop,int levelTop,int createTop){
  return cornerMatches(139,nameTop,137)&&cornerMatches(500,nameTop,502)&&
         cornerMatches(139,levelTop,137)&&cornerMatches(330,levelTop,332)&&
         cornerMatches(343,levelTop,341)&&cornerMatches(500,levelTop,502)&&
         cornerMatches(205,createTop,203)&&cornerMatches(434,createTop,436);
 };
 if((!corners(190,244,298)&&!corners(184,222,298))||
    !cornerMatches(281,356,279))
  throw std::runtime_error("Co-op form corners must match the surrounding panel");
 // The wings of the full-size campaign X must be clickable too.
 click(288,390);click(352,390);
 sounds.erase(std::remove(sounds.begin(),sounds.end(),3),sounds.end());
 if(overlay.active()||sounds.size()!=16)throw std::runtime_error("Co-op menu Back or shared press/release sound pairing");
 for(size_t i=0;i<sounds.size();++i)if(sounds[i]!=int(i%2))throw std::runtime_error("Co-op native depression sound order");
 overlay.connectionLost();
 if(!overlay.active())throw std::runtime_error("A lost guest returns to the Join screen");
 const auto lost=render();
 capture("coop-menu-connection-lost.bmp");
 click(320,390);
 if(render()!=lost)throw std::runtime_error("Connection lost has only the Dismiss action");
 click(320,287);
 if(!overlay.active()||render()==lost)throw std::runtime_error("Connection lost notice can be dismissed in place");
#if defined(TANKTICS_COOP_INVITES) && defined(TANKTICS_COOP_INVITE_LOOPBACK)
 auto* environment=SDL_GetEnvironment();
 if(const auto* testOrigin=SDL_GetEnvironmentVariable(environment,"TANKTICS_TEST_COOP_ORIGIN")){
  const bool publicRoom=SDL_GetEnvironmentVariable(environment,"TANKTICS_TEST_PUBLIC_LOBBY")!=nullptr;
  const bool onlineOnly=SDL_GetEnvironmentVariable(environment,"TANKTICS_TEST_ONLINE_ONLY")!=nullptr;
  const bool offlineLan=SDL_GetEnvironmentVariable(environment,"TANKTICS_TEST_OFFLINE_LAN")!=nullptr;
  const bool staleLan=SDL_GetEnvironmentVariable(environment,"TANKTICS_TEST_STALE_LAN")!=nullptr;
  if(!SDL_SetEnvironmentVariable(environment,"TANKTICS_COOP_INVITE_ORIGIN",testOrigin,true))
   throw std::runtime_error(SDL_GetError());
  CoopMenuOverlay onlineHost,onlineGuest;
  CoopLanDiscovery localWitness,blockedDiscovery;
  if(!localWitness.start(onlineGuest.content(),false)||
     (onlineOnly&&!blockedDiscovery.start(onlineHost.content(),true)))
   throw std::runtime_error("Could not prepare co-op discovery test");
  const auto onlineClick=[&](CoopMenuOverlay& target,int x,int y){
   for(const SDL_EventType type:{SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}){
    SDL_Event event{};event.type=type;event.button.button=SDL_BUTTON_LEFT;
    if(!SDL_RenderCoordinatesToWindow(renderer,float(x),float(y),&event.button.x,&event.button.y)||
       !target.event(event,window,renderer,menu,true))
     throw std::runtime_error("Online co-op menu input routing");
   }
  };
  const auto until=[&](auto&& success,const char* failure){
   const auto deadline=SDL_GetTicks()+20000;
   while(SDL_GetTicks()<deadline){
    if(staleLan&&!onlineHost.inviteCode().empty())
     blockedDiscovery.advertise(0,39879,true,"Tanktics Lobby",true,onlineHost.inviteCode());
    localWitness.scan();onlineHost.scan();onlineGuest.scan();
    if(success())return;
    SDL_Delay(20);
   }
   throw std::runtime_error(failure);
  };
  onlineHost.open();onlineGuest.open();
  onlineClick(onlineHost,200,245);
  onlineClick(onlineHost,420,237);
  if(!publicRoom){
   onlineClick(onlineHost,320,276);
   SDL_Event hostCode{};
   hostCode.type=SDL_EVENT_TEXT_INPUT;
   hostCode.text.text="w1x2!9";
   if(!onlineHost.event(hostCode,window,renderer,menu,true))
    throw std::runtime_error("Host invite code field rejected text input");
  }
  onlineClick(onlineHost,320,318);
  onlineClick(onlineGuest,432,245);
  const auto firstListing=[&]{
   auto pixels=menu.compose();
   onlineGuest.compose(menu,pixels);
   return std::vector<uint8_t>(pixels.begin()+153*640,pixels.begin()+182*640);
  };
  const auto secondListing=[&]{
   auto pixels=menu.compose();
   onlineGuest.compose(menu,pixels);
   return std::vector<uint8_t>(pixels.begin()+248*640,pixels.begin()+274*640);
  };
  const auto emptyListing=firstListing();
  const auto emptySecond=secondListing();
  if(!offlineLan)until([&]{return !onlineHost.inviteCode().empty();},"Host menu did not publish the invite");
  const auto invite=onlineHost.inviteCode();
  if(publicRoom){
   if(!onlineOnly||staleLan)until([&]{
    const auto& games=localWitness.games();
    return std::any_of(games.begin(),games.end(),[&](const auto& game){return game.publicInvite==invite;});
   },"The public online room is also advertised on the LAN with its shared identity");
   until([&]{return firstListing()!=emptyListing;},"Public room never appeared in the online lobby list");
   if(secondListing()!=emptySecond)throw std::runtime_error("The same lobby appeared on two rows");
   onlineClick(onlineGuest,320,200);
   if(staleLan&&onlineGuest.online())throw std::runtime_error("The stale LAN case did not try the local route first");
  }else{
   if(invite!="W1X2")throw std::runtime_error("Host invite code must take at most four uppercase letters or digits");
   if(firstListing()!=emptyListing)throw std::runtime_error("A protected room appeared in the public lobby list");
   if(!localWitness.games().empty())throw std::runtime_error("A protected room exposed a local lobby");
   onlineClick(onlineGuest,220,330);
   SDL_Event submitted{};submitted.type=SDL_EVENT_TEXT_INPUT;submitted.text.text=invite.c_str();
   if(!onlineGuest.event(submitted,window,renderer,menu,true))throw std::runtime_error("Invite field rejected text");
   onlineClick(onlineGuest,446,330);
  }
  auto hostAction=CoopMenuOverlay::Action::None,guestAction=hostAction;
  const auto readyRow=[&](CoopMenuOverlay& target){
   auto pixels=menu.compose();
   target.compose(menu,pixels);
   return std::vector<uint8_t>(pixels.begin()+307*640,pixels.begin()+351*640);
  };
  const auto emptyGuest=readyRow(onlineGuest),emptyHost=readyRow(onlineHost);
  bool readyClicked=false,startClicked=false;
  until([&]{
   if(!readyClicked&&readyRow(onlineGuest)!=emptyGuest){onlineClick(onlineGuest,320,329);readyClicked=true;}
   if(!startClicked&&readyRow(onlineHost)!=emptyHost){onlineClick(onlineHost,320,329);startClicked=true;}
   if(hostAction==CoopMenuOverlay::Action::None)hostAction=onlineHost.takeAction();
   if(guestAction==CoopMenuOverlay::Action::None)guestAction=onlineGuest.takeAction();
   return hostAction!=CoopMenuOverlay::Action::None&&guestAction!=CoopMenuOverlay::Action::None;
  },"Invite lobby did not start the shared countdown");
  const auto hostPeer=onlineHost.takeSession(),guestPeer=onlineGuest.takeSession();
  if(hostAction!=CoopMenuOverlay::Action::Host||guestAction!=CoopMenuOverlay::Action::Join||
     !hostPeer||!guestPeer||hostPeer->level()!=0||guestPeer->level()!=0||
     !hostPeer->lobbyRules().tough||!guestPeer->lobbyRules().tough)
    throw std::runtime_error("Host setup did not hand both invite peers to Tough Stone Age 1");
  if(onlineHost.online()!=(!publicRoom||onlineOnly)||onlineGuest.online()!=onlineHost.online())
   throw std::runtime_error("Unified co-op chose the wrong path for the two peers");
  if(!onlineHost.active()||!onlineGuest.active())throw std::runtime_error("Both peers keep the launch page after countdown");
  onlineGuest.sessionEnded(guestPeer,false);onlineHost.sessionEnded(hostPeer,true);
  SDL_UnsetEnvironmentVariable(environment,"TANKTICS_COOP_INVITE_ORIGIN");
  std::cout<<"Online invite menus handed both peers to the normal Stone Age 1 campaign\n";
 }
#endif
 menu.sound=savedSound;menu.openCoop={};menu.loadScreen(0);
 std::cout<<"Co-op frontend icons, depression, native cues and Back checks passed\n";
}
#endif

int main(int argc,char**argv){RuntimeLog log;bool interactive=true;for(int i=1;i<argc;i++){std::string arg=argv[i];if(arg=="--pc-display-test"||arg=="--pc-controls-test"||arg=="--native-result-save-test"||arg=="--frontend-media-test"||arg=="--startup-test"||arg=="--level-loading-test"||arg=="--world-self-test"||arg=="--world-seeking-test"||arg=="--world-tree-combat-test"||arg=="--world-tank-audio-test"||arg=="--world-boat-navigation-test"||arg=="--world-command-queue-test"||arg=="--world-cannon-launch-test"||arg=="--world-factory-feedback-test"||arg=="--world-weapon9-test"||arg=="--world-medieval1-startup-test"||arg=="--world-difficulty-test"||arg=="--world-deployment-target-test"||arg=="--world-shield-test"||arg=="--world-common-cleanup-test"||arg=="--world-scenery-test"||arg=="--world-boulder-slope-test"||arg=="--world-motor-start-test"||arg=="--world-powerup-test"||arg=="--world-cargo-test"||arg=="--world-tank-response-test"||arg=="--world-cannon-approach-test"||arg=="--world-cannon-factory-test"||arg=="--training4-course-test"||arg=="--training5-course-test"||arg=="--training5-catapult-course-test"||arg=="--training6-course-test"||arg=="--training7-course-test"||arg=="--training8-course-test"||arg=="--world-ambient-profile-test"||arg=="--world-training4-pickup-test"||arg=="--world-training-retirement-test"||arg=="--world-mud-graphic-test"||arg=="--world-foreign-expiry-test"||arg=="--world-powerup-delivery-test"||arg=="--world-powerup-contact-test"||arg=="--stoneage2-course-test"||arg=="--stoneage4-combat-test"||arg=="--stoneage6-mission-test"||arg=="--stoneage5-mission-test"||arg=="--stoneage5-outcome-test"||arg=="--stoneage5-paired-combat-test"||arg=="--stoneage3-mission-test"||arg=="--world-weapon18-test"||arg=="--training-integration-test"||arg=="--menus-test"||arg=="--verify-menus"||arg=="--verify"||arg=="--verify-sound"||arg=="--self-test"||arg=="--sound-options-test"||arg=="--audio-test")interactive=false;}try{
  GameplayCrashReport::executable=fs::absolute(argv[0]);fs::path home=fs::absolute(argv[0]).parent_path().parent_path(),captures=home/"screenshots";std::string previewLevel;int smoothMotion=-1;for(int i=1;i<argc;i++){if(std::string(argv[i])=="--smooth-motion")smoothMotion=1;if(std::string(argv[i])=="--no-smooth-motion")smoothMotion=0;}bool frontendMediaTest=false,levelTest=false,startupTest=false,previewRequested=false;bool verify=false,test=false,verifySound=false,verifyMenus=false,integrationTest=false,flamethrowerDemo=false,toolboxCheck=false,iceBlasterCheck=false;if(interactive){log.open(home/"tanktics.log");SDL_SetLogOutputFunction(runtimeSDLLog,nullptr);}for(int i=1;i<argc;i++){if(std::string(argv[i])=="--level-preview"){require(i+1<argc,"Expected original level selector");previewLevel=argv[++i];require(previewLevel=="L:0"||previewLevel=="L:1"||previewLevel=="L:2"||previewLevel=="L:24","Unsupported level preview");previewRequested=true;}if(std::string(argv[i])=="--frontend-media-test")frontendMediaTest=true;if(std::string(argv[i])=="--startup-test")startupTest=true;if(std::string(argv[i])=="--level-loading-test")levelTest=true;if(std::string(argv[i])=="--world-self-test")return trainingSceneSelfTest();if(std::string(argv[i])=="--world-seeking-test")return trainingSceneSelfTest(true);if(std::string(argv[i])=="--world-tree-combat-test")return trainingSceneCombatTest();if(std::string(argv[i])=="--world-tank-audio-test")return trainingSceneTankAudioTest();if(std::string(argv[i])=="--world-boat-navigation-test")return trainingSceneBoatNavigationTest();if(std::string(argv[i])=="--world-command-queue-test")return trainingSceneCommandQueueTest();if(std::string(argv[i])=="--world-cannon-launch-test")return trainingSceneCannonLaunchTest();if(std::string(argv[i])=="--world-factory-feedback-test")return trainingSceneFactoryFeedbackTest();if(std::string(argv[i])=="--world-weapon9-test")return trainingSceneWeapon9Test();if(std::string(argv[i])=="--native-result-save-test")return nativeVictoryResultSaveTests(home);if(std::string(argv[i])=="--world-medieval1-startup-test")return trainingSceneMedieval1StartupTest();if(std::string(argv[i])=="--world-difficulty-test")return trainingSceneDifficultyTest();if(std::string(argv[i])=="--world-deployment-target-test")return trainingSceneDeploymentTargetTest();if(std::string(argv[i])=="--world-shield-test")return trainingSceneShieldTest();if(std::string(argv[i])=="--world-common-cleanup-test")return trainingSceneCommonCleanupTest();if(std::string(argv[i])=="--world-scenery-test")return trainingSceneSceneryTest();if(std::string(argv[i])=="--world-boulder-slope-test")return trainingSceneBoulderSlopeTest();if(std::string(argv[i])=="--world-motor-start-test")return trainingSceneMotorStartTest();if(std::string(argv[i])=="--world-powerup-test")return trainingScenePowerupTest();if(std::string(argv[i])=="--world-cargo-test")return trainingSceneCargoTest();if(std::string(argv[i])=="--world-tank-response-test")return trainingSceneTankResponseTest();if(std::string(argv[i])=="--world-cannon-approach-test")return trainingSceneCannonApproachTest();if(std::string(argv[i])=="--world-cannon-factory-test")return trainingSceneCannonFactoryTest();if(std::string(argv[i])=="--training4-course-test")return trainingSceneTraining4CourseTest();if(std::string(argv[i])=="--world-mud-graphic-test")return trainingSceneMudGraphicTest();if(std::string(argv[i])=="--world-foreign-expiry-test")return trainingSceneForeignExpiryTest();if(std::string(argv[i])=="--world-powerup-delivery-test")return trainingScenePowerupDeliveryTest();if(std::string(argv[i])=="--world-powerup-contact-test")return trainingScenePowerupContactTest();if(std::string(argv[i])=="--world-training-retirement-test")return trainingSceneRetirementTest();if(std::string(argv[i])=="--world-training4-pickup-test")return trainingSceneTraining4PickupTest();if(std::string(argv[i])=="--world-ambient-profile-test")return trainingSceneAmbientProfileTest();if(std::string(argv[i])=="--training7-course-test")return trainingSceneTraining7CourseTest();if(std::string(argv[i])=="--training8-course-test")return trainingSceneTraining8CourseTest();if(std::string(argv[i])=="--training6-course-test")return trainingSceneTraining6CourseTest();if(std::string(argv[i])=="--training5-course-test")return trainingSceneTraining5CourseTest();if(std::string(argv[i])=="--training5-catapult-course-test")return trainingSceneTraining5CatapultTest();if(std::string(argv[i])=="--stoneage2-course-test")return trainingSceneStoneAge2CourseTest();if(std::string(argv[i])=="--stoneage5-paired-combat-test")return trainingSceneStoneAge5PairedCombatTest();if(std::string(argv[i])=="--stoneage5-outcome-test")return trainingSceneStoneAge5OutcomeTest();if(std::string(argv[i])=="--stoneage6-mission-test")return trainingSceneStoneAge6MissionTest();if(std::string(argv[i])=="--stoneage5-mission-test")return trainingSceneStoneAge5MissionTest();if(std::string(argv[i])=="--stoneage4-combat-test")return trainingSceneStoneAge4CombatTest();if(std::string(argv[i])=="--stoneage3-mission-test")return trainingSceneStoneAge3MissionTest();if(std::string(argv[i])=="--world-weapon18-test")return trainingSceneWeapon18Test();if(std::string(argv[i])=="--training-integration-test")integrationTest=true;if(std::string(argv[i])=="--flamethrower-demo")flamethrowerDemo=true;if(std::string(argv[i])=="--toolbox-check")toolboxCheck=true;if(std::string(argv[i])=="--ice-blaster-check")iceBlasterCheck=true;if(std::string(argv[i])=="--boss-fight"){previewLevel="L:23";previewRequested=true;}if(std::string(argv[i])=="--menus-test")return campaignCreditsTests(home);if(std::string(argv[i])=="--verify-menus")verifyMenus=true;if(std::string(argv[i])=="--verify")verify=true;if(std::string(argv[i])=="--verify-sound")verifySound=true;if(std::string(argv[i])=="--self-test")test=true;if(std::string(argv[i])=="--pc-display-test")return pcDisplayAspectTests(home);if(std::string(argv[i])=="--pc-controls-test")return pcControlsTests(home);if(std::string(argv[i])=="--sound-options-test")return soundOptionsTests(home);if(std::string(argv[i])=="--audio-test")return audioTests(home);if(std::string(argv[i])=="--capture-dir"&&i+1<argc)captures=argv[++i];}
 Menu menu(home/"assets");if(verifyMenus){menu.saveDirectory=fs::temp_directory_path()/("tanktics-empty-slot-capture-"+std::to_string(SDL_GetPerformanceCounter()));require(!fs::exists(menu.saveDirectory),"Static menu capture requires an unoccupied read-only fixture");}menu.configureCampaignAccess(argc,argv);if(levelTest)menu.unlockCampaign=false;if(test){selftest(menu);menuControllerTests(home/"assets");return soundEventTests(home/"assets");}if(interactive){menu.loadSettings(home/"native-settings.ini");std::cout<<"Campaign development access="<<(menu.unlockCampaign?"unlocked":"locked")<<" executable="<<fs::absolute(argv[0]).string()<<std::endl;}if(smoothMotion>=0)menu.smoothMotion=bool(smoothMotion);
 require(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD),SDL_GetError());SDL_Window*window=nullptr;SDL_Renderer*renderer=nullptr;
 MenuAudio audio;audio.open(home/"assets/audio");audio.setVolume(menu.fxVolume);menu.sound=[&audio](int id){audio.event(id);};menu.volumeChanged=[&audio](int value){audio.setVolume(value);};
 int windowWidth=640,windowHeight=480;
 if(interactive){double scale=2.0;SDL_Rect usable{};if(SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(),&usable))scale=std::min({scale,std::max(1,usable.w-64)/640.0,std::max(1,usable.h-64)/480.0});windowWidth=int(640*scale);windowHeight=int(480*scale);}
 require(SDL_CreateWindowAndRenderer("Tanktics | F12 capture",windowWidth,windowHeight,SDL_WINDOW_RESIZABLE|((integrationTest||levelTest||startupTest||frontendMediaTest)?SDL_WINDOW_HIDDEN:0),&window,&renderer),SDL_GetError());
 if(interactive){GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wideFormat);SDL_SetWindowPosition(window,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED);int width=0,height=0;require(SDL_GetWindowSize(window,&width,&height),SDL_GetError());std::cout<<"Window started: "<<width<<" x "<<height<<"; logical canvas: 640 x 480\n"<<std::flush;}
 require(SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());SDL_HideCursor();
 auto*texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,640,480);require(texture,SDL_GetError());SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 auto*cursorTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,36,36);require(cursorTexture,SDL_GetError());SDL_SetTextureBlendMode(cursorTexture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(cursorTexture,SDL_SCALEMODE_NEAREST);
 if(frontendMediaTest){fs::create_directories(captures);const int result=frontendMediaFixTests(menu,window,renderer,home);
#ifdef TANKTICS_COOP_LAN
 if(!result)coopFrontendTests(menu,window,renderer,captures);
#endif
 SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();return result;}
 if(startupTest){mediaSceneIntegrationTests(menu,audio,home,window,renderer);const int result=startupMovieTests(window,renderer,home);SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();return result;}
 Soundtrack soundtrack;if(interactive){soundtrack.open(home.parent_path()/"game/data/audio/music",menu.musicVolume);menu.musicVolumeChanged=[&](int value){if(!soundtrack.setVolume(value))throw std::runtime_error(SDL_GetError());};menu.bindSoundtrack(soundtrack);}
 {MenuLevelBackdrop backdrop;if(interactive)menu.bindSoundtrack(soundtrack,[&](){return !menu.activeMenuBackdrop()||bool(backdrop.state)||backdrop.unavailable;});
 if(interactive&&menu.activeMenuBackdrop()&&!previewRequested&&!flamethrowerDemo&&!toolboxCheck&&!iceBlasterCheck)backdrop.prepare(renderer);
 bool startupPlayed=false;
 if(interactive&&!previewRequested&&!flamethrowerDemo&&!toolboxCheck&&!iceBlasterCheck){const auto result=playStartup(window,renderer,home,menu.fxVolume,[&](const SDL_Event& event){tankticsObserveInputDevice(event);if(GameplayWindow::fullscreenKey(event)){menu.fullscreen=!menu.fullscreen;GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wideFormat);menu.saveSettings(home/"native-settings.ini");}return false;},[&](){if(menu.activeMenuBackdrop())backdrop.prepare(renderer);});if(result==StartupResult::Quit)menu.quit=true;startupPlayed=true;}
 bool frontendMusicPending=true;int pendingMenuTrack=-1;bool pendingMenuHalf=false;
 const auto ensureMenuEntry=[&](){const bool waiting=interactive&&menu.activeMenuBackdrop()&&!backdrop.state&&!backdrop.unavailable;if(waiting)frontendMusicPending=true;if(interactive&&!prepareMenuEntry(menu,backdrop,soundtrack,window,renderer,home))return false;if(interactive&&!menu.quit&&frontendMusicPending){if(pendingMenuTrack>=0)soundtrack.play(pendingMenuTrack,pendingMenuHalf);else{soundtrack.frontend();if(menu.screenChanged)menu.screenChanged(menu.screen);else soundtrack.menuScreen(menu.screen);}pendingMenuTrack=-1;frontendMusicPending=false;}return !menu.quit;};
 if(!ensureMenuEntry())menu.quit=true;
 std::vector<unsigned char>rgba(640*480*4),cursorRGBA(36*36*4);Uint64 lastTitle=SDL_GetTicks(),lastCursor=lastTitle,lastHeld=lastTitle,lastCredits=lastTitle;int verifyStep=0;bool capture=false;
 fs::create_directories(captures);
  if(levelTest){const int result=levelIntegrationTests(menu,audio,home,window,renderer);SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();return result;}
  if(integrationTest){const int result=trainingIntegrationTests(menu,audio,home,window,renderer,menu.smoothMotion);SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();return result;}
  if(flamethrowerDemo||toolboxCheck||iceBlasterCheck){menu.requestedLevel=0;menu.selectedCampaign=0;menu.selectedLevel=menu.requestedLevel;}
 const auto menuFrameCoverage=MenuFrameMask::coverage(Menu::read(home/"assets/base.idx",640*480),menu.palette,true);SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);MenuGamepadNavigation menuPad(startupPlayed);MenuStartupHandoff startupHandoff(startupPlayed,SDL_GetTicks());bool textInput=false;
 menu.galleryLoadingFrame=[&](){const auto panel=Menu::read(home/"assets/gallery-loading.idx",640*480);for(size_t i=0;i<panel.size();i++){for(int c=0;c<3;c++)rgba[i*4+c]=menu.palette[panel[i]*3+c];rgba[i*4+3]=255;}require(SDL_UpdateTexture(texture,nullptr,rgba.data(),640*4),SDL_GetError());SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);SDL_RenderTexture(renderer,texture,nullptr,nullptr);tanktics::present60(renderer);menuPad.cancel(menu);startupHandoff=MenuStartupHandoff(true,SDL_GetTicks());};
#ifdef TANKTICS_COOP_LAN
 CoopMenuOverlay coopMenu;
 menu.openCoop=[&]{coopMenu.open(tankticsControllerLastInput);};
 if(menu.screen==1)menu.addCoopEntry();
#endif
 GameplayFramePacing menuPacing(interactive,renderer);while(!menu.quit){if(!ensureMenuEntry())break;SDL_Event e;while(SDL_PollEvent(&e)){if(tanktics::desktopFpsKey(e,window))continue;tankticsObserveInputDevice(e);if(menu.confirm)menu.help=tankticsControllerLastInput?"ARE YOU SURE? X/O":originalText(346);if(startupHandoff.consume(e))continue;
#ifdef TANKTICS_COOP_LAN
 if(coopMenu.event(e,window,renderer,menu,interactive&&menu.screen==1&&!menu.confirm)){
  if(e.type==SDL_EVENT_MOUSE_MOTION){float x=0,y=0;if(SDL_RenderCoordinatesFromWindow(renderer,e.motion.x,e.motion.y,&x,&y))menu.motion(x,y);}
  continue;
 }
#endif
 if(menuPad.event(e,menu,window))continue;if(e.type==SDL_EVENT_TEXT_INPUT){menu.saveEditText(e.text.text);continue;}if(e.type==SDL_EVENT_KEY_DOWN&&menu.saveEditKey(e.key.key))continue;if(menu.activateKey(e)||menu.navigateKey(e))continue;if(GameplayWindow::fullscreenKey(e)){menu.fullscreen=!menu.fullscreen;GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wideFormat);if(interactive)menu.saveSettings(home/"native-settings.ini");continue;}require(SDL_ConvertEventToRenderCoordinates(renderer,&e),SDL_GetError());if(menu.optionsScrollEvent(e))continue;if(e.type==SDL_EVENT_QUIT)menu.quit=true;else if(e.type==SDL_EVENT_MOUSE_MOTION)menu.motion(e.motion.x,e.motion.y);else if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN||e.type==SDL_EVENT_MOUSE_BUTTON_UP){if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN)menu.cursorClicked();menu.motion(e.button.x,e.button.y);if(e.button.button==SDL_BUTTON_LEFT)menu.button(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN);}else if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST)menuPad.cancel(menu);else if(e.type==SDL_EVENT_KEY_DOWN){if(e.key.key==SDLK_Y)menu.answer(true);if(e.key.key==SDLK_N)menu.answer(false);if(!interactive&&e.key.key==SDLK_F12)capture=true;if(e.key.key==SDLK_F8&&!previewLevel.empty())previewRequested=true;}}if(startupHandoff.waiting){int count=0;const bool* keys=SDL_GetKeyboardState(&count);bool held=SDL_GetMouseState(nullptr,nullptr)!=0;for(int i=0;i<count;i++)held|=keys[i];if(menuPad.pad)for(int button=0;button<SDL_GAMEPAD_BUTTON_COUNT;button++)held|=SDL_GetGamepadButton(menuPad.pad,SDL_GamepadButton(button));startupHandoff.drained(SDL_GetTicks(),held);}else menuPad.tick(menu,window);if(textInput!=(menu.editingSaveSlot>=0||menu.editingHighScore>=0)){textInput=menu.editingSaveSlot>=0||menu.editingHighScore>=0;if(textInput)SDL_StartTextInput(window);else SDL_StopTextInput(window);}menu.advanceResults();audio.pump();if(interactive)soundtrack.pump();
  if(menu.controlsSettingsDirty){if(interactive)menu.saveSettings(home/"native-settings.ini");menu.controlsSettingsDirty=false;}
  if(menu.displaySettingsDirty){GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wideFormat);if(interactive)menu.saveSettings(home/"native-settings.ini");menu.displaySettingsDirty=false;}
  if(menu.requestedMovie>=0){backdrop.suspend();const int movie=menu.requestedMovie;menu.requestedMovie=-1;const int track=soundtrack.track;const bool half=soundtrack.half;soundtrack.stop();const auto soundDeadline=SDL_GetTicks()+audio.duration(0)+audio.duration(1)+20;do{audio.pump();if(!audio.busy())break;SDL_Delay(1);}while(SDL_GetTicks()<soundDeadline);if(menu.galleryLoadingFrame)menu.galleryLoadingFrame();try{const auto result=playMediaMovie(window,renderer,home,movie,menu.fxVolume,[&](const SDL_Event& event){if(!GameplayWindow::fullscreenKey(event))return false;menu.fullscreen=!menu.fullscreen;GameplayWindow::apply(window,menu.fullscreen,menu.widescreen,menu.wideFormat);if(interactive)menu.saveSettings(home/"native-settings.ini");return true;});if(result==StartupResult::Quit)menu.quit=true;}catch(const std::exception& error){menu.notice="This animation could not be opened.";std::cerr<<error.what()<<std::endl;}if(track>=0){pendingMenuTrack=track;pendingMenuHalf=half;frontendMusicPending=true;}menuPad.cancel(menu);startupHandoff=MenuStartupHandoff(true,SDL_GetTicks());lastTitle=lastCursor=lastHeld=lastCredits=SDL_GetTicks();}
  if(previewRequested){backdrop.suspend();frontendMusicPending=true;pendingMenuTrack=-1;enterScene(menu,audio,home,window,renderer,false,false,previewLevel,menu.smoothMotion,interactive?&soundtrack:nullptr);previewRequested=false;lastTitle=lastCursor=lastHeld=lastCredits=SDL_GetTicks();}
#ifdef TANKTICS_COOP_LAN
  coopMenu.scan();
  if(const auto action=coopMenu.takeAction();action!=CoopMenuOverlay::Action::None){
   backdrop.suspend();
   frontendMusicPending=true;pendingMenuTrack=-1;
   menuPad.cancel(menu);
   const auto session=coopMenu.takeSession();
   const auto drawLaunch=[&]{coopMenu.drawLaunch(menu,renderer,texture,rgba);};
   drawLaunch();
   if(action==CoopMenuOverlay::Action::SplitScreen){
    CoopCampaignHostRequest request;
    if(prepareLocalCoop(request,coopMenu.level(),menu.notice,!tankticsControllerLastInput)){
     request.loadingFrame=drawLaunch;
     menu.requestedLevel=coopMenu.level();
     enterScene(menu,audio,home,window,renderer,false,false,"",menu.smoothMotion,&soundtrack,false,false,&request);
    }
   }else if(action==CoopMenuOverlay::Action::Host){
    CoopCampaignHostRequest request;request.established=session;
    request.loadingFrame=drawLaunch;
    request.port=coopMenu.online()?0:CoopMenuOverlay::Port;request.content=coopMenu.content();request.lobbyName=coopMenu.lobbyName();
    menu.requestedLevel=coopMenu.level();
    enterScene(menu,audio,home,window,renderer,false,false,"",menu.smoothMotion,&soundtrack,false,false,&request);
   }else{
    audio.stop();soundtrack.stop();
    TrainingSceneHost host;
    host.window=window;host.renderer=renderer;host.fxVolume=menu.fxVolume;
    host.modernizations=static_cast<const ModernizationSettings&>(menu);
    host.widescreen=menu.widescreen;host.wideFormat=menu.wideFormat;
    host.smoothMotion=menu.smoothMotion;
    host.pauseSound=[&audio](int event){audio.event(event);};
    host.fullscreen=menu.fullscreen;
    const auto saveOptions=[&]{menu.saveSettings(home/"native-settings.ini");};
    host.fullscreenChanged=[&](bool enabled){menu.fullscreen=enabled;saveOptions();};
    host.modernizationsChanged=[&](const ModernizationSettings& choices){
        static_cast<ModernizationSettings&>(menu)=choices;
        saveOptions();
    };
    host.mouseSensitivityChanged=[&](int value){menu.mouseSensitivity=value;saveOptions();};
    host.widescreenChanged=[&](bool enabled,int format){
        menu.widescreen=enabled;menu.wideFormat=format;
        GameplayWindow::fit(window,enabled,format);saveOptions();
    };
    CoopCampaignGuestRequest request;request.established=session;
    request.loadingFrame=drawLaunch;
    if(playCoopGuest(host,request)!=0)menu.notice=host.error;
    if(host.coopConnectionLost)coopMenu.connectionLost();
    menu.quit=host.quitRequested;
    require(SDL_SetRenderTarget(renderer,nullptr),SDL_GetError());
    require(SDL_SetRenderViewport(renderer,nullptr),SDL_GetError());
    require(SDL_SetRenderClipRect(renderer,nullptr),SDL_GetError());
    require(SDL_SetRenderLogicalPresentation(renderer,640,480,SDL_LOGICAL_PRESENTATION_LETTERBOX),SDL_GetError());
    audio.setVolume(menu.fxVolume);
   }
   if(coopMenu.sessionEnded(session,action==CoopMenuOverlay::Action::Host))menu.loadScreen(1);
   SDL_FlushEvents(SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP);
   lastTitle=lastCursor=lastHeld=lastCredits=SDL_GetTicks();
  }
#endif
  if(menu.requestedLevel>=0){backdrop.suspend();frontendMusicPending=true;pendingMenuTrack=-1;enterScene(menu,audio,home,window,renderer,false,flamethrowerDemo,"",menu.smoothMotion,interactive?&soundtrack:nullptr,toolboxCheck,iceBlasterCheck);flamethrowerDemo=false;toolboxCheck=false;iceBlasterCheck=false;lastTitle=lastCursor=lastHeld=lastCredits=SDL_GetTicks();}
 Uint64 now=SDL_GetTicks();if(!verifyMenus)menu.advanceCredits(now-lastCredits);lastCredits=now;if(now-lastTitle>=75){menu.advanceEmblem();lastTitle=now;}if(now-lastCursor>=75){menu.cursor=(menu.cursor+1)%10;lastCursor=now;}
 if(now-lastHeld>=20){menu.heldTick();lastHeld=now;}
 if(verify){menu.emblem=0;menu.cursor=0;if(verifyStep==0)menu.motion(320,240);if(verifyStep==1)menu.motion(60,150);if(verifyStep==2)menu.button(true);if(verifyStep==3){menu.motion(0,0);menu.button(false);menu.motion(400,150);menu.button(true);menu.button(false);}if(verifyStep==4){menu.motion(260,350);menu.button(false);}capture=true;}
 if(verifySound){menu.emblem=0;menu.cursor=0;if(verifyStep==0){menu.motion(400,250);menu.button(true);menu.button(false);menu.motion(320,240);}if(verifyStep==1)menu.motion(350,280);if(verifyStep==2){menu.button(true);menu.motion(365,280);menu.heldTick();}if(verifyStep==3){menu.button(false);menu.motion(480,280);menu.button(false);}if(verifyStep==4){menu.motion(150,280);menu.button(false);}if(verifyStep==5){menu.motion(250,195);menu.button(false);}if(verifyStep==6){const auto d=menu.widget(412).d;menu.motion(float(d.x+d.w/2),float(d.y+d.h/2));menu.button(true);}if(verifyStep==7){menu.button(false);menu.motion(320,240);}capture=true;}
 if(verifyMenus){static constexpr int order[]={1,2,3,4,5,6,21,24,21,8,9,11,30,31};menu.loadScreen(order[verifyStep]);menu.emblem=0;menu.cursor=0;menu.motion(320,240);if(verifyStep==8)menu.advanceCredits(10000);capture=true;}
 if(!ensureMenuEntry())break;SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);if(!menu.activeMenuBackdrop())backdrop.suspend();const bool liveBackdrop=interactive&&menu.activeMenuBackdrop()&&backdrop.draw(renderer,menu.fxVolume,menu.activeThunderstorms());auto indexed=menu.compose();
#ifdef TANKTICS_COOP_LAN
 if(interactive&&menu.screen==1&&!menu.confirm)coopMenu.compose(menu,indexed);
#endif
 for(size_t i=0;i<indexed.size();i++){for(int c=0;c<3;c++)rgba[i*4+c]=menu.palette[indexed[i]*3+c];rgba[i*4+3]=!interactive||menuFrameCoverage[i]?255:0;}
 require(SDL_UpdateTexture(texture,nullptr,rgba.data(),640*4),SDL_GetError());SDL_RenderTexture(renderer,texture,nullptr,nullptr);
#ifdef TANKTICS_COOP_LAN

#endif
 if(!menu.notice.empty()){SDL_SetRenderDrawColor(renderer,0,0,0,240);SDL_FRect strip{0,464,640,16};SDL_RenderFillRect(renderer,&strip);SDL_SetRenderDrawColor(renderer,252,252,252,255);SDL_RenderDebugText(renderer,8,468,menu.notice.c_str());}
 for(size_t i=0;i<1296;i++){auto v=menu.cursors[menu.cursor][i];for(int c=0;c<3;c++)cursorRGBA[i*4+c]=menu.palette[v*3+c];cursorRGBA[i*4+3]=v?255:0;}SDL_UpdateTexture(cursorTexture,nullptr,cursorRGBA.data(),36*4);if(!tankticsControllerLastInput&&SDL_GetMouseFocus()==window)renderMenuPointer(renderer,cursorTexture,float(menu.mx),float(menu.my));
 if(capture){auto*surface=SDL_RenderReadPixels(renderer,nullptr);require(surface,SDL_GetError());auto name=captures/(verifyMenus?"menu_"+std::to_string(verifyStep)+".bmp":verifySound?"sound_"+std::to_string(verifyStep)+".bmp":verify?"verify_"+std::to_string(verifyStep)+".bmp":"capture_"+std::to_string(now)+".bmp");require(SDL_SaveBMP(surface,name.string().c_str()),SDL_GetError());SDL_DestroySurface(surface);capture=false;}
 tanktics::present60(renderer);menuPad.presented();if((verify||verifySound||verifyMenus)&&++verifyStep==(verifyMenus?14:verifySound?8:5))menu.quit=true;if(!interactive)SDL_Delay(10);
 }}
 soundtrack.close();SDL_ShowCursor();SDL_DestroyTexture(cursorTexture);SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);audio.close();SDL_Quit();if(interactive)menu.saveSettings(home/"native-settings.ini");return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;if(interactive){GameplayCrashReport crash((fs::path(SDL_GetBasePath())/"../..").lexically_normal(),"frontend/startup");const auto report=crash.save(e.what());if(!report.empty())std::cerr<<"Crash report saved: "<<report<<std::endl;}if(interactive)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Tanktics startup error",e.what(),nullptr);return 1;}}
