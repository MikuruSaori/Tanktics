#pragma once
// Original normal font3, highlighted cursor font7 and top-left message rectangle.
// Panel mode starts at x170; full-width inspection starts at x10.
#include <functional>
#include "indexed-font-scale.h"
struct TrainingGlyph {int width=0,height=0;uint32_t offset=0;};
struct TrainingTextLine {std::string text;int x=0,y=0,width=0;};
struct TrainingTextRect {int x=0,y=0,width=0,height=0;bool contains(double px,double py)const{return px>=x&&py>=y&&px<x+width&&py<y+height;}};
struct TrainingFont {
 std::array<TrainingGlyph,256> glyphs{},cursorGlyphs{};std::vector<uint8_t> pixels,cursorPixels;int lineHeight=0;
 TrainingFont enlarged(int numerator=8,int denominator=7)const{auto out=*this;scaleIndexedFont(out.glyphs,out.pixels,numerator,denominator);scaleIndexedFont(out.cursorGlyphs,out.cursorPixels,numerator,denominator);out.lineHeight=(lineHeight*numerator+denominator/2)/denominator;return out;}
 int width(const std::string& text)const{int n=0;for(unsigned char c:text)n+=glyphs[c].width;return n;}
 std::vector<TrainingTextLine> layout(const std::string& text,int screenWidth=640,int screenHeight=480,int leftEdge=10)const{
  std::vector<TrainingTextLine> lines;std::string line,word;const int maximum=std::max(1,screenWidth-10-leftEdge);
  auto push=[&](){lines.push_back({line,0,0,width(line)});line.clear();};
  auto append=[&](){if(word.empty())return;const int gap=line.empty()?0:glyphs[' '].width;if(!line.empty()&&width(line)+gap+width(word)>maximum)push();
   if(!line.empty())line+=' ';
   for(unsigned char c:word){if(!line.empty()&&width(line)+glyphs[c].width>maximum)push();line+=char(c);}word.clear();};
  for(char c:text){if(c==' '||c=='\t'||c=='\r'||c=='\n'){append();if(c=='\n')push();}else word+=c;}append();if(!line.empty())push();
  (void)screenHeight;const int top=10;for(size_t i=0;i<lines.size();i++){lines[i].x=leftEdge;lines[i].y=top+int(i)*lineHeight;}return lines;
 }
 TrainingTextRect bounds(const std::string& text,int screenWidth=640,int screenHeight=480,int leftEdge=10)const{const auto lines=layout(text,screenWidth,screenHeight,leftEdge);if(lines.empty())return {};int left=screenWidth,right=0;for(const auto& line:lines){left=std::min(left,line.x);right=std::max(right,line.x+line.width);}return {left,lines.front().y,right-left,std::max(0,std::min(std::min(screenHeight,250)-10,int(lines.size())*lineHeight))};}
 void draw(const std::string& text,const std::vector<uint32_t>& palette,void* target,int pitch,int screenWidth=640,int screenHeight=480,size_t visible=std::string::npos,int leftEdge=10)const{
  if(palette.size()!=256||!target||pitch<screenWidth*4)throw std::runtime_error("Invalid Training text render target");
  auto paint=[&](const TrainingGlyph& g,const std::vector<uint8_t>& source,int left,int top){for(int y=0;y<g.height;y++){const int dy=top+y;if(dy<0||dy>=std::min(screenHeight,250))continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(dy)*pitch);for(int x=0;x<g.width;x++){const int dx=left+x;const auto index=source[g.offset+size_t(y)*g.width+x];if(index&&dx>=leftEdge&&dx<screenWidth-10)row[dx]=palette[index];}}};
  size_t sourcePosition=0;for(const auto& line:layout(text,screenWidth,screenHeight,leftEdge)){int left=line.x;for(unsigned char c:line.text){sourcePosition=text.find(char(c),sourcePosition);if(sourcePosition==std::string::npos)throw std::runtime_error("Training text layout lost its source position");const bool cursor=sourcePosition==visible,shown=sourcePosition<=visible;sourcePosition++;const auto& g=cursor?cursorGlyphs[c]:glyphs[c];if(shown)paint(g,cursor?cursorPixels:pixels,left,line.y);if(cursor)paint(cursorGlyphs['_'],cursorPixels,left+g.width,line.y);left+=glyphs[c].width;}}
 }
};
TrainingFont decodeTrainingFont(const std::vector<uint8_t>& b){
 if(b.size()!=81778||std::memcmp(b.data(),"TNTF",4)||le32(b.data()+4)!=2||le32(b.data()+8)!=256||le32(b.data()+12)!=21||le32(b.data()+16)!=38835||le32(b.data()+20)!=38823)throw std::runtime_error("Invalid Training font cache");
 TrainingFont out;out.lineHeight=21;out.pixels.assign(b.begin()+4120,b.begin()+42955);out.cursorPixels.assign(b.begin()+42955,b.end());
 for(int font=0;font<2;font++)for(size_t i=0;i<256;i++){const auto* p=b.data()+24+font*2048+i*8;const int width=int(p[0])|(int(p[1])<<8),height=int(p[2])|(int(p[3])<<8);const uint32_t offset=le32(p+4);const auto& source=font?out.cursorPixels:out.pixels;if(width<1||width>64||height<1||height>21||offset>source.size()||size_t(width)*height>source.size()-offset)throw std::runtime_error("Invalid Training glyph bounds");(font?out.cursorGlyphs:out.glyphs)[i]={width,height,offset};}return out;
}
TrainingFont loadTrainingFont(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-font.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing Training font cache; run build-world.ps1");return decodeTrainingFont(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
// 4175c0 advances by two UTF16 units per display call; verified Training English
// contains only printable ASCII, so byte count matches that recovered unit count.
// The viewer supplies its display clock; original render-rate equivalence is unproved.
// Intentional mobile lesson presentation: separate screens and synchronized authored markers.
// Keep original record identities, objective logic and nonmobile scripts unchanged.
template<class Program> void mobileTraining1Opening(Program& program){
 if(program.records.size()!=356||program.text.size()!=66||program.text.at(6)!="Then drop this radar on top of the other two parts to bring your creation to life.")throw std::runtime_error("Unrecognized mobile Training1 opening");
 const auto has=[&](int record,int opcode,std::vector<int> args){const auto& list=program.records.at(record).yes;return std::any_of(list.begin(),list.end(),[&](const auto& c){return c.opcode==opcode&&c.args==args;});};
 if(!has(44,73,{64})||!has(47,63,{2,7})||!has(48,73,{6})||!has(51,73,{7})||!has(52,64,{2}))throw std::runtime_error("Unrecognized mobile Training1 marker sequence");
 // One extra ten-second screen; all earlier countdown intervals remain unchanged.
 for(int record=25;record<=51;++record){auto& r=program.records[record];for(auto* list:{&r.conditions,&r.yes,&r.no})for(auto& c:*list)if((c.opcode==85||c.opcode==53)&&c.args.size()==2&&c.args[0]==1)c.args[1]+=10;}
 // Index66 was an unresolved original end-of-course message: retain its empty display.
 program.text.resize(68);program.text[67]="Move your crane by dragging your finger anywhere in the play area.";
 program.records[44].yes={{64,false,{1}},{25,false,{2}},{63,false,{2,7}},{73,false,{6}},{18,false,{44}},{18,false,{43}}};
 program.records[47].yes={{64,false,{2}},{24,false,{}},{18,false,{47}},{18,false,{46}}};
 program.records[48].yes={{73,false,{67}},{18,false,{48}}};
 program.records[51].yes={{73,false,{64}},{15,false,{31}},{17,false,{356}},{17,false,{357}},{18,false,{51}},{18,false,{50}}};
 // Original final six seconds retain the build-wait screen and input/GO handoff.
 program.records[52].yes={{73,false,{7}},{18,false,{356}},{18,false,{357}},{15,false,{31}},{18,false,{52}}};
 // New screen uses the original input predicate/timer commands and one-second guard.
 // Appended records preserve all original record references; cleanup cannot leak into later lessons.
 auto arm=program.records[53];arm.conditions={{85,false,{1,15}}};arm.yes={{14,false,{31}},{18,false,{356}}};arm.no.clear();program.records.push_back(arm);
 auto advance=program.records[54];advance.conditions={{36,false,{}},{1,false,{31}}};advance.yes={{56,false,{1}},{53,false,{1,6}},{55,false,{1}},{73,false,{7}},{18,false,{52}},{18,false,{356}},{15,false,{31}},{18,false,{357}}};advance.no.clear();program.records.push_back(advance);
 program.records[0].yes.push_back({18,false,{356}});program.records[0].yes.push_back({18,false,{357}});
}
//User-approved controller wording; original script text is retained verbatim.
std::string mobileTrainingControlText(const std::string& text){
 const std::pair<const char*,const char*> instructions[]={
  {"Left-click above your tank to select it.","Move your crane above your tank, then tap the play area to select it."},
  {"Then left-click above the switch to order your tank to move onto it.","Move your crane above the switch, then tap the play area to order your tank onto it."},
  {"To speed this process up, use the Cruise Control 'C' key or the Thrust 'V' key.","To move faster, use the on-screen joystick."},
  {"To burn trees, hold down the 'CTRL' key and left-click above the tree to force your tank to attack.","Select your tank and move the crane above the tree. Place two fingers on the play area to show the attack cursor. Lift both fingers to order the force attack at the crane."},
  {"Use the magnet to pick up objects, toggle the magnet on and off by clicking the right mouse button.","To pick up an object, move your crane over it, then tap the Magnet button."},
  {"When you are above an enemy, your cursor will change to the attack cursor.","Move your crane above an enemy. Your cursor will change to the attack cursor."},
  {"With the attack cursor displayed, left-click to order your tank to attack.","With the attack cursor displayed, tap the play area to order your tank to attack."},
  {"By pressing the 'TAB' key you can toggle between HEALTH mode and Part-o-Matic LINE mode.","Tap the Part-o-Matic supply panel to switch between HEALTH mode and Part-o-Matic LINE mode."},
  {"To move a block, select your tank then move your crane over the resource block.","Select your tank, then slide a finger across the play area to move your crane above the resource block."},
  {"When the cursor changes to a grabbing claw, left-click to order your tank to pick up the block.","When the cursor changes to a grabbing claw, tap the play area to order your tank to pick up the block."}
 };
 for(const auto& instruction:instructions)if(text==instruction.first)return instruction.second;
 return text;
}
std::string trainingControlText(std::string text,bool controller,bool touch=false){if(touch)return mobileTrainingControlText(text);if(!controller)return text;const auto replace=[&](const std::string& from,const std::string& to){size_t pos=0;while((pos=text.find(from,pos))!=std::string::npos){text.replace(pos,from.size(),to);pos+=to.size();}};replace("Cruise Control 'C' key or the Thrust 'V' key","Thrust R1 button");replace("'TAB' key","R2 button");replace("'CTRL' key","L1 button");replace("clicking the right mouse button","pressing Square");replace("Left-click","Press Cross");replace("left-click","press Cross");return text;}
struct TrainingNarration {
 int message=-1,lifetime=0;uint64_t revision=0;size_t shown=0;std::string text,lastValue;bool controllerInput=false,touchInput=false;std::function<void()> typing;
 void reset(){message=-1;revision=0;lifetime=0;shown=0;text.clear();lastValue.clear();}
 // User correction: each dialogue event replaces the previous instruction.
 bool sync(int id,uint64_t nextRevision,const std::string& value){if(message==id&&revision==nextRevision&&lastValue==value)return false;message=id;revision=nextRevision;lastValue=value;text=id<0?"":trainingControlText(value,controllerInput,touchInput);shown=0;lifetime=id<0?0:200;return true;}
 bool complete()const{return text.empty()||shown>=lastValue.size();}
 size_t visible()const{return lastValue.empty()?0:std::min(text.size(),shown*text.size()/lastValue.size());}
 void refreshControls(bool controller,bool touch=false){if(controllerInput==controller&&touchInput==touch)return;controllerInput=controller;touchInput=touch;if(!text.empty())text=trainingControlText(lastValue,controllerInput,touchInput);}
 void finish(){shown=lastValue.size();}
 bool step(){if(text.empty())return false;if(lifetime<=0){text.clear();shown=0;return false;}lifetime--;if(complete())return false;if(typing)typing();shown=std::min(lastValue.size(),shown+2);return true;}
};
