#pragma once
void trainingTextTests(const TrainingFont& font,const std::vector<std::string>& messages){
 int checks=0;auto check=[&](bool value,const char* why){if(!value)throw std::runtime_error(why);checks++;};
 check(font.lineHeight==21&&font.glyphs['A'].width==14&&font.glyphs['M'].width==17,"Recovered Training font metrics");
 check(font.layout("").empty()&&font.bounds("").width==0,"Empty message leaves the scene visible");
 check(font.width("AM")==31,"Proportional advance uses original glyph widths");
 for(const auto& message:messages){const auto lines=font.layout(message);const auto bounds=font.bounds(message);for(const auto& line:lines){check(line.width==font.width(line.text)&&line.width<=620,"Font width based Training wrapping");check(line.x==(640-line.width)/2,"Training message horizontally centered");check(bounds.contains(line.x,line.y),"Message bounds contain rendered lines");}if(!lines.empty())check(lines.front().y==(480-int(lines.size())*21)/2,"Training message vertically centered");}
 const auto two=font.layout("A\nM");check(two.size()==2&&two[1].y-two[0].y==21,"Explicit newline preserves original line height");
 const auto longWord=font.layout(std::string(200,'M'));check(longWord.size()>1&&std::all_of(longWord.begin(),longWord.end(),[](const auto& line){return line.width<=620;}),"Overlong words remain in the viewport");
 std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i);constexpr int stride=644;const uint32_t background=0xff804020u;
 std::vector<uint32_t> pixels(stride*480,background);font.draw("A",palette,pixels.data(),stride*4);const auto line=font.layout("A").front();const auto& glyph=font.glyphs['A'];
 for(int y=0;y<480;y++)for(int x=0;x<stride;x++){uint32_t expected=background;if(x>=line.x&&x<line.x+glyph.width&&y>=line.y&&y<line.y+glyph.height){const auto index=font.pixels[glyph.offset+size_t(y-line.y)*glyph.width+x-line.x];if(index)expected=palette[index];}check(pixels[size_t(y)*stride+x]==expected,"Original font texel coverage, colors and pitch");}
 std::cout<<checks<<" Training font/layout checks passed\n";
}
