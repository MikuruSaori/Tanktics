#pragma once
// Original font3 glyphs and widths; centered presentation follows the user's request.
// The original4175c0 log instead lays out left aligned inside a620px wide rectangle.
struct TrainingGlyph {int width=0,height=0;uint32_t offset=0;};
struct TrainingTextLine {std::string text;int x=0,y=0,width=0;};
struct TrainingTextRect {int x=0,y=0,width=0,height=0;bool contains(double px,double py)const{return px>=x&&py>=y&&px<x+width&&py<y+height;}};
struct TrainingFont {
 std::array<TrainingGlyph,256> glyphs{};std::vector<uint8_t> pixels;int lineHeight=0;
 int width(const std::string& text)const{int n=0;for(unsigned char c:text)n+=glyphs[c].width;return n;}
 std::vector<TrainingTextLine> layout(const std::string& text,int screenWidth=640,int screenHeight=480)const{
  std::vector<TrainingTextLine> lines;std::string line,word;const int maximum=std::max(1,screenWidth-20);
  auto push=[&](){lines.push_back({line,0,0,width(line)});line.clear();};
  auto append=[&](){if(word.empty())return;const int gap=line.empty()?0:glyphs[' '].width;if(!line.empty()&&width(line)+gap+width(word)>maximum)push();
   if(!line.empty())line+=' ';
   for(unsigned char c:word){if(!line.empty()&&width(line)+glyphs[c].width>maximum)push();line+=char(c);}word.clear();};
  for(char c:text){if(c==' '||c=='\t'||c=='\r'||c=='\n'){append();if(c=='\n')push();}else word+=c;}append();if(!line.empty())push();
  const int top=(screenHeight-int(lines.size())*lineHeight)/2;for(size_t i=0;i<lines.size();i++){lines[i].x=(screenWidth-lines[i].width)/2;lines[i].y=top+int(i)*lineHeight;}return lines;
 }
 TrainingTextRect bounds(const std::string& text,int screenWidth=640,int screenHeight=480)const{const auto lines=layout(text,screenWidth,screenHeight);if(lines.empty())return {};int left=screenWidth,right=0;for(const auto& line:lines){left=std::min(left,line.x);right=std::max(right,line.x+line.width);}return {left,lines.front().y,right-left,int(lines.size())*lineHeight};}
 void draw(const std::string& text,const std::vector<uint32_t>& palette,void* target,int pitch,int screenWidth=640,int screenHeight=480)const{
  if(palette.size()!=256||!target||pitch<screenWidth*4)throw std::runtime_error("Invalid Training text render target");
  for(const auto& line:layout(text,screenWidth,screenHeight)){int left=line.x;for(unsigned char c:line.text){const auto& g=glyphs[c];for(int y=0;y<g.height;y++){const int dy=line.y+y;if(dy<0||dy>=screenHeight)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(target)+size_t(dy)*pitch);for(int x=0;x<g.width;x++){const int dx=left+x;const auto index=pixels[g.offset+size_t(y)*g.width+x];if(index&&dx>=0&&dx<screenWidth)row[dx]=palette[index];}}left+=g.width;}}
 }
};
TrainingFont decodeTrainingFont(const std::vector<uint8_t>& b){
 if(b.size()<2068||std::memcmp(b.data(),"TNTF",4)||le32(b.data()+4)!=1||le32(b.data()+8)!=256||le32(b.data()+12)!=21||le32(b.data()+16)!=38835||b.size()!=2068+38835)throw std::runtime_error("Invalid Training font cache");
 TrainingFont out;out.lineHeight=21;out.pixels.assign(b.begin()+2068,b.end());
 for(size_t i=0;i<256;i++){const auto* p=b.data()+20+i*8;const int width=int(p[0])|(int(p[1])<<8),height=int(p[2])|(int(p[3])<<8);const uint32_t offset=le32(p+4);if(width<1||width>64||height<1||height>21||offset>out.pixels.size()||size_t(width)*height>out.pixels.size()-offset)throw std::runtime_error("Invalid Training glyph bounds");out.glyphs[i]={width,height,offset};}return out;
}
TrainingFont loadTrainingFont(){std::ifstream f(std::string(SDL_GetBasePath())+"world-assets/training1-font.bin",std::ios::binary);if(!f)throw std::runtime_error("Missing Training font cache; run build-world.ps1");return decodeTrainingFont(std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{}));}
