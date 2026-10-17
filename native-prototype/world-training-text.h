#pragma once
// Original normal font3, highlighted cursor font7 and top-left message rectangle.
// Panel mode starts at x170; full-width inspection starts at x10.
#include <functional>
struct TrainingGlyph {int width=0,height=0;uint32_t offset=0;};
struct TrainingTextLine {std::string text;int x=0,y=0,width=0;};
struct TrainingTextRect {int x=0,y=0,width=0,height=0;bool contains(double px,double py)const{return px>=x&&py>=y&&px<x+width&&py<y+height;}};
struct TrainingFont {
 std::array<TrainingGlyph,256> glyphs{},cursorGlyphs{};std::vector<uint8_t> pixels,cursorPixels;int lineHeight=0;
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
struct TrainingNarration {
 struct Entry {std::string text;size_t shown=0;};
 int message=-1,lifetime=0;uint64_t revision=0;std::string text,lastValue;std::vector<Entry> entries;std::function<void()> typing;
 void refresh(){text.clear();for(const auto& entry:entries){if(!text.empty())text+='\n';text+=entry.text;}}
 void reset(){message=-1;revision=0;lifetime=0;text.clear();lastValue.clear();entries.clear();}
 bool sync(int id,uint64_t nextRevision,const std::string& value){if(message==id&&revision==nextRevision&&lastValue==value)return false;message=id;revision=nextRevision;lastValue=value;if(id<0)return true;if(entries.size()==4)entries.erase(entries.begin());entries.push_back({value,0});lifetime=200;refresh();return true;}
 bool complete()const{return std::all_of(entries.begin(),entries.end(),[](const auto& e){return e.shown>=e.text.size();});}
 size_t visible()const{size_t shown=0;for(size_t i=0;i<entries.size();i++){if(i)shown++;shown+=entries[i].shown;if(entries[i].shown<entries[i].text.size())break;}return shown;}
 void finish(){for(auto& entry:entries)entry.shown=entry.text.size();}
 bool step(){if(entries.empty())return false;if(lifetime<=0){entries.clear();text.clear();return false;}lifetime--;bool sounded=false;for(auto& entry:entries){if(entry.shown>=entry.text.size())continue;if(typing)typing();sounded=true;entry.shown=std::min(entry.text.size(),entry.shown+2);if(entry.shown<entry.text.size())break;}return sounded;}
};
