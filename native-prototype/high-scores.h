#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
#include <stdexcept>

//426480/426830: ten rows, three300-byte UTF16LE cells, eight banks/era.
struct NativeHighScores {
 static constexpr size_t bankBytes=9000,cellBytes=300;
 std::array<uint8_t,bankBytes> bytes{};
 static size_t bank(int campaign,int level){if(campaign<0||campaign>5||level<0||level>7)throw std::runtime_error("Invalid original high-score bank");return size_t((campaign<4?campaign*8:32)+level);}
 static std::u16string wide(const std::string& text){return {text.begin(),text.end()};}
 std::u16string cell(int row,int column)const{if(row<0||row>=10||column<0||column>=3)throw std::runtime_error("Invalid high-score cell");std::u16string out;const size_t base=size_t(row)*900+column*300;for(size_t n=0;n<150;++n){const char16_t c=char16_t(uint16_t(bytes[base+n*2])|(uint16_t(bytes[base+n*2+1])<<8));if(!c)return out;out+=c;}throw std::runtime_error("Unterminated high-score cell");}
 void cell(int row,int column,const std::u16string& text){if(row<0||row>=10||column<0||column>=3||text.size()>=150)throw std::runtime_error("Invalid high-score text");const size_t base=size_t(row)*900+column*300;for(size_t n=0;n<300;++n)bytes[base+n]=0;for(size_t n=0;n<text.size();++n){bytes[base+n*2]=uint8_t(text[n]);bytes[base+n*2+1]=uint8_t(uint16_t(text[n])>>8);}}
 uint32_t score(int row)const{const auto text=cell(row,1);std::string ascii;for(char16_t c:text){if(c>127)throw std::runtime_error("Invalid original decimal score");ascii+=char(c);}return uint32_t(std::strtoul(ascii.c_str(),nullptr,10));}
 //426230 compares strictly; equal scores do not displace an equal row.
 int insert(uint32_t value,uint32_t ticks){int row=0;while(row<10&&score(row)>=value)++row;if(row==10)return -1;for(int n=9;n>row;--n)for(int col=0;col<3;++col)cell(n,col,cell(n-1,col));for(int col=0;col<3;++col)cell(row,col,u"");cell(row,1,wide(std::to_string(value)));const uint32_t seconds=ticks/20;cell(row,2,wide(std::to_string(seconds/60)+"mins "+std::to_string(seconds%60)+"secs"));return row;}
 //425da0 parses decimal minutes at0 and seconds at byte5 of the English text.
 //Both comparisons must pass: strictly greater remaining time AND nonlower score.
 static uint32_t trialTime(const std::u16string& text){std::string ascii;for(char16_t c:text){if(c>127)throw std::runtime_error("Invalid original trial time");ascii+=char(c);}return uint32_t(std::strtoul(ascii.c_str(),nullptr,10))*60u+uint32_t(std::strtoul(ascii.c_str()+std::min(size_t(5),ascii.size()),nullptr,10));}
 int insertTrial(uint32_t value,uint32_t ticks){const auto seconds=ticks/20;const auto time=wide(std::to_string(seconds/60)+"mins "+std::to_string(seconds%60)+"secs");const auto remaining=trialTime(time);int row=0;while(row<10&&!(trialTime(cell(row,2))<remaining&&score(row)<=value))++row;if(row==10)return -1;for(int n=9;n>row;--n)for(int col=0;col<3;++col)cell(n,col,cell(n-1,col));cell(row,0,u"");cell(row,1,wide(std::to_string(value)));cell(row,2,time);return row;}
};

//Never modify the supplied game/data/hstable. A first write copies it into
//the port's save directory; subsequent writes patch only the selected bank.
struct NativeHighScoreStore {
 std::filesystem::path baseline,writable;
 NativeHighScores read(size_t bank)const{std::ifstream file(std::filesystem::exists(writable)?writable:baseline,std::ios::binary);if(!file)throw std::runtime_error("Missing original high-score table");file.seekg(std::streamoff(bank*9000));NativeHighScores table;if(!file.read(reinterpret_cast<char*>(table.bytes.data()),9000))throw std::runtime_error("Truncated original high-score bank");for(int row=0;row<10;++row)for(int col=0;col<3;++col)table.cell(row,col);return table;}
 bool write(size_t bank,const NativeHighScores& table)const{std::error_code error;if(!std::filesystem::exists(writable)){std::filesystem::create_directories(writable.parent_path(),error);if(error)return false;std::filesystem::copy_file(baseline,writable,std::filesystem::copy_options::none,error);if(error)return false;}std::fstream file(writable,std::ios::binary|std::ios::in|std::ios::out);if(!file)return false;file.seekp(std::streamoff(bank*9000));file.write(reinterpret_cast<const char*>(table.bytes.data()),9000);file.flush();return bool(file);}
};

inline void nativeHighScoreTests(){int checks=0;const auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};for(int era=0;era<6;++era)for(int level=0;level<8;++level)check(NativeHighScores::bank(era,level)==size_t((era<4?era*8:32)+level),"Original high-score banks retain campaign and level identity");NativeHighScores scores;for(int row=0;row<10;++row){scores.cell(row,0,u"DMA DESIGN");scores.cell(row,1,NativeHighScores::wide(std::to_string(10000-row*100)));scores.cell(row,2,u"59mins 59secs");}const auto original=scores.bytes;check(scores.insert(9000,0)<0&&scores.bytes==original,"Nonqualifying scores preserve every original byte");const int row=scores.insert(9500,((2*3600+3*60+4)*20));check(row==6&&scores.score(5)==9500&&scores.score(6)==9500&&scores.score(7)==9400,"Equal score stays above a new row and only lower rows shift");check(scores.cell(row,0).empty()&&scores.cell(row,2)==u"123mins 4secs","Qualified row starts unnamed and retains native total-minutes formatting");scores.cell(row,0,u"Player");check(scores.cell(row,0)==u"Player"&&scores.score(row)==9500,"Name editing cannot rewrite score or neighboring records");scores.cell(row,0,u"");check(scores.cell(row,0).empty()&&scores.score(row)==9500,"Native Escape clears the name while keeping the scored row");NativeHighScores trial;for(int i=0;i<10;++i){trial.cell(i,0,u"ORIGINAL");trial.cell(i,1,u"100");trial.cell(i,2,u"0mins 20secs");}const auto unchanged=trial.bytes;check(trial.insertTrial(100,20*20)<0&&trial.bytes==unchanged,"Equal remaining time cannot displace an original trial row");check(trial.insertTrial(99,30*20)<0&&trial.bytes==unchanged,"Better time with lower score cannot displace a trial row");check(trial.insertTrial(100,30*20)==0&&trial.score(0)==100&&trial.cell(0,2)==u"0mins 30secs"&&trial.cell(1,0)==u"ORIGINAL","Greater time and equal score qualify and shift complete original rows");check(trial.insertTrial(101,25*20)==1&&trial.score(0)==100&&trial.score(1)==101,"Original trial comparison requires both terms rather than a time-only or score-only sort");check(NativeHighScores::trialTime(u"1mins 2secs")==62&&NativeHighScores::trialTime(u"0mins 35secs")==35,"Original English trial time parses decimal fields at byte0 and5");std::cout<<checks<<" original high-score bank qualification ordering text and clock checks passed\n";}
