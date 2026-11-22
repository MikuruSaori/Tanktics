#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include <stdexcept>
#include <vector>
#include <utility>

// Presentation-only nearest-neighbour scaling retains indexed ink and zero coverage.
template<class Glyph,size_t Count>
void scaleIndexedFont(std::array<Glyph,Count>& glyphs,std::vector<uint8_t>& pixels,int numerator,int denominator){
 if(numerator<1||denominator<1||numerator>16||denominator>16)throw std::runtime_error("Invalid font scale");
 if(numerator==denominator)return;
 const auto sourceGlyphs=glyphs;const auto source=pixels;std::vector<uint8_t> scaled;
 for(size_t i=0;i<Count;i++){
  const auto& old=sourceGlyphs[i];if(old.width<1||old.height<1||uint64_t(old.offset)+uint64_t(old.width)*old.height>source.size())throw std::runtime_error("Invalid indexed glyph span");
  auto& next=glyphs[i];next.width=std::max(1,(old.width*numerator+denominator/2)/denominator);next.height=std::max(1,(old.height*numerator+denominator/2)/denominator);next.offset=uint32_t(scaled.size());
  for(int y=0;y<next.height;y++)for(int x=0;x<next.width;x++)scaled.push_back(source[old.offset+size_t(y*old.height/next.height)*old.width+x*old.width/next.width]);
 }
 pixels=std::move(scaled);
}
