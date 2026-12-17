#pragma once
void trainingTextTests(const TrainingFont& font,const std::vector<std::string>& messages){
 int checks=0;auto check=[&](bool value,const char* why){if(!value)throw std::runtime_error(why);checks++;};
 check(font.lineHeight==21&&font.glyphs['A'].width==14&&font.glyphs['M'].width==17,"Recovered Training font metrics");
 check(font.layout("").empty()&&font.bounds("").width==0,"Empty message leaves the scene visible");
 check(font.width("AM")==31,"Proportional advance uses original glyph widths");
 for(const auto& message:messages){const auto lines=font.layout(message);const auto bounds=font.bounds(message);for(const auto& line:lines){check(line.width==font.width(line.text)&&line.width<=620,"Font width based Training wrapping");check(line.x==10,"Training message uses original left margin");check(bounds.contains(line.x,line.y),"Message bounds contain rendered lines");}if(!lines.empty())check(lines.front().y==10,"Training message anchored at the top");}
 const auto two=font.layout("A\nM");check(two.size()==2&&two[1].y-two[0].y==21,"Explicit newline preserves original line height");
 const auto longWord=font.layout(std::string(200,'M'));check(longWord.size()>1&&std::all_of(longWord.begin(),longWord.end(),[](const auto& line){return line.width<=620;}),"Overlong words remain in the viewport");
 for(const auto& message:messages)for(const auto& line:font.layout(message,640,480,170))check(line.x==170&&line.width<=460,"Original enabled panel leaves a460pixel tutorial text region");
 std::vector<uint32_t> palette(256);for(int i=0;i<256;i++)palette[i]=0xff000000u|uint32_t(i);constexpr int stride=644;const uint32_t background=0xff804020u;
 std::vector<uint32_t> pixels(stride*480,background);font.draw("A",palette,pixels.data(),stride*4);const auto line=font.layout("A").front();const auto& glyph=font.glyphs['A'];
 for(int y=0;y<480;y++)for(int x=0;x<stride;x++){uint32_t expected=background;if(x>=line.x&&x<line.x+glyph.width&&y>=line.y&&y<line.y+glyph.height){const auto index=font.pixels[glyph.offset+size_t(y-line.y)*glyph.width+x-line.x];if(index)expected=palette[index];}check(pixels[size_t(y)*stride+x]==expected,"Original font texel coverage, colors and pitch");}
 std::fill(pixels.begin(),pixels.end(),background);
 constexpr int paneLeft=200,paneRight=436;
 const auto narrow=font.layout("A\nM",paneRight,480,paneLeft);
 font.draw("A\nM",palette,pixels.data(),stride*4,paneRight,480,std::string::npos,paneLeft);
 bool leftAlignedAndClipped=true;
 for(int y=0;y<480;++y)for(int x=0;x<stride;++x){
  uint32_t expected=background;
  for(const auto& line:narrow){
   const auto& g=font.glyphs[uint8_t(line.text.front())];
   const int left=paneLeft;
   if(x>=left&&x<left+g.width&&y>=line.y&&y<line.y+g.height){
    const auto index=font.pixels[g.offset+size_t(y-line.y)*g.width+x-left];
    if(index)expected=palette[index];
   }
  }
  leftAlignedAndClipped&=pixels[size_t(y)*stride+x]==expected;
 }
 check(leftAlignedAndClipped,"Split-screen text uses normal left alignment within the visible pane");
 TrainingNarration narration;int sounds=0;narration.typing=[&](){sounds++;};check(!narration.step()&&sounds==0,"No message has no typing sound");
 check(narration.sync(0,1,"ABCDE")&&narration.visible()==0,"New narration starts unrevealed");
 check(narration.step()&&narration.visible()==2&&sounds==1,"Original two-character reveal event");
 check(!narration.sync(0,1,"ABCDE")&&narration.visible()==2,"Same message does not restart on rendering");
 check(narration.step()&&narration.visible()==4&&!narration.complete(),"Second reveal preserves incomplete state");
 check(narration.step()&&narration.visible()==5&&narration.complete()&&sounds==3,"Odd length ends on the final character");
 check(!narration.step()&&sounds==3,"Completed narration does not repeat sound");
 check(narration.sync(0,2,"ABCDE")&&narration.visible()==0&&narration.text=="ABCDE","Repeated script message revision replaces and restarts the instruction");
 narration.finish();check(narration.complete()&&!narration.step()&&sounds==3,"Skipping reveal has no invented sound");
 narration.sync(1,3,"  ");check(narration.step()&&sounds==4,"Original reveal sound is not filtered for spaces");
 narration.reset();check(narration.message==-1&&narration.visible()==0&&narration.text.empty()&&!narration.step(),"Narration reset drops stale state");
 for(const auto& message:messages){narration.reset();narration.sync(0,1,message);int count=0;while(narration.step())count++;check(narration.visible()==message.size()&&count==int((message.size()+1)/2),"All original messages finish with bounded original reveal increments");}
 narration.reset();for(int i=0;i<5;i++)narration.sync(i,i+1,std::string(1,char('A'+i)));check(narration.visible()==0&&narration.text=="E","Advancing dialogue shows only the newest instruction");
 narration.finish();for(int i=0;i<200;i++)narration.step();check(!narration.text.empty(),"Current instruction remains through its final lifetime call");narration.step();check(narration.text.empty()&&narration.visible()==0,"Message lifetime clears the current instruction");check(!narration.sync(4,5,"E"),"Expired message does not reappear without a new script event");
 std::fill(pixels.begin(),pixels.end(),background);font.draw("AM",palette,pixels.data(),stride*4,640,480,0);const auto pairLine=font.layout("AM").front();const auto& cursor=font.cursorGlyphs['A'];int cursorTexels=0;
 auto underscore=[&](uint32_t expected,int x,int y,int left){const auto& g=font.cursorGlyphs['_'];if(x>=left&&x<left+g.width&&y>=pairLine.y&&y<pairLine.y+g.height){const auto index=font.cursorPixels[g.offset+size_t(y-pairLine.y)*g.width+x-left];if(index)expected=palette[index];}return expected;};
 for(int y=0;y<480;y++)for(int x=0;x<stride;x++){uint32_t expected=background;if(x>=pairLine.x&&x<pairLine.x+cursor.width&&y>=pairLine.y&&y<pairLine.y+cursor.height){const auto index=font.cursorPixels[cursor.offset+size_t(y-pairLine.y)*cursor.width+x-pairLine.x];if(index){expected=palette[index];cursorTexels++;}}expected=underscore(expected,x,y,pairLine.x+cursor.width);check(pixels[size_t(y)*stride+x]==expected,"Original font7 highlights the next unrevealed character");}check(cursorTexels>0,"Typing cursor contains source font pixels");
 std::fill(pixels.begin(),pixels.end(),background);font.draw("AM",palette,pixels.data(),stride*4,640,480,1);int visibleTexels=0;const auto& nextCursor=font.cursorGlyphs['M'];
 for(int y=0;y<480;y++)for(int x=0;x<stride;x++){uint32_t expected=background;if(x>=pairLine.x&&x<pairLine.x+glyph.width&&y>=pairLine.y&&y<pairLine.y+glyph.height){const auto index=font.pixels[glyph.offset+size_t(y-pairLine.y)*glyph.width+x-pairLine.x];if(index){expected=palette[index];visibleTexels++;}}if(x>=pairLine.x+glyph.width&&x<pairLine.x+glyph.width+nextCursor.width&&y>=pairLine.y&&y<pairLine.y+nextCursor.height){const auto index=font.cursorPixels[nextCursor.offset+size_t(y-pairLine.y)*nextCursor.width+x-pairLine.x-glyph.width];if(index)expected=palette[index];}expected=underscore(expected,x,y,pairLine.x+glyph.width+nextCursor.width);check(pixels[size_t(y)*stride+x]==expected,"Original text prefix and highlighted next character share stable layout");}check(visibleTexels>0,"Partial reveal draws original font pixels");
 const std::string cruise="To speed this process up, use the Cruise Control 'C' key or the Thrust 'V' key.",tab="By pressing the 'TAB' key you can toggle between HEALTH mode and Part-o-Matic LINE mode.";
 check(trainingControlText(cruise,false)==cruise&&trainingControlText(tab,false)==tab,"Keyboard training retains original Cruise and Tab text");check(trainingControlText(cruise,true)=="To speed this process up, use the Thrust R1 button.","Controller training omits Cruise Control and names R1 Thrust");check(trainingControlText(tab,true)=="By pressing the R2 button you can toggle between HEALTH mode and Part-o-Matic LINE mode.","Controller sidebar instruction names the approved R2 binding");check(trainingControlText("Left-click, left-click, hold the 'CTRL' key and left-click; toggle by clicking the right mouse button.",true)=="Press Cross, press Cross, hold the L1 button and press Cross; toggle by pressing Square.","Existing controller click and modifier substitutions use approved buttons");
 narration.sync(99,99,cruise);narration.step();const auto shown=narration.shown;const auto life=narration.lifetime;const int beforeSounds=sounds;narration.refreshControls(true);check(narration.text.find("Cruise")==std::string::npos&&narration.text.find("R1")!=std::string::npos&&narration.shown==shown&&narration.lifetime==life&&sounds==beforeSounds,"Hot swapping controls keeps original reveal clock lifetime and audio progress");narration.refreshControls(false);check(narration.text==cruise&&narration.shown==shown,"Keyboard or mouse restores original wording without restarting narration");narration.refreshControls(true);narration.finish();check(narration.complete()&&narration.visible()==narration.text.size(),"Completed controller wording is fully visible on the original source clock");for(int i=0;i<201;i++)narration.step();narration.refreshControls(false);check(narration.text.empty(),"Control hot swap cannot resurrect expired instructions");
 std::cout<<checks<<" Training font/layout checks passed\n";
}
