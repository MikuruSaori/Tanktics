#pragma once
//423870: shared original grounded hop / airborne spin arithmetic. Callers own
//their actual ground contact, velocity integration and random stream.
struct SheepPanicMotion {
 struct Result {int spin,yaw;std::array<int32_t,3> velocity{};};
 template<class Random,class Forward> static Result step(bool grounded,int yaw,int spin,Random random,Forward forward){
  Result out{spin,yaw};if(grounded){out.spin=int(random()&1u)+1;const int32_t speed=int32_t(((random()%5u)<<16)/20u+0xcccu);const auto horizontal=forward(yaw&4095,speed);out.velocity[0]=horizontal[0];out.velocity[2]=horizontal[1];out.velocity[1]=int32_t(((random()%3u)<<16)/4u+0x4000u);}
  else{const int turn=(int(random()%3u)+1)*128;if(uint8_t(spin)==1)out.yaw+=turn;else if(uint8_t(spin)==2)out.yaw-=turn;out.yaw&=4095;}return out;
 }
};
//4230a0: directional coarse-bucket search. The scene callback supplies the
//first eligible white sheep in native bucket-link order; it must reject self,
//non-resource/private-category/subtype mismatches and nonzero conversion.
//Only a fully converted32767 hunter may search. No random draw is involved.
struct SheepPreySearch {
 static constexpr int signs[8][2]={{-1,1},{1,1},{1,1},{1,-1},{1,-1},{-1,-1},{-1,-1},{-1,1}};
 static constexpr int offsets[3][17][2]={
  {{0,0},{0,1},{0,2},{1,1},{-1,1},{1,0},{-1,0},{0,3},{1,2},{-1,2},{0,4},{1,3},{-1,3},{2,3},{-2,3},{2,2},{-2,2}},
  {{0,0},{1,0},{2,0},{1,1},{1,-1},{0,1},{0,-1},{3,0},{2,1},{2,-1},{4,0},{3,1},{3,-1},{3,2},{3,-2},{2,2},{2,-2}},
  {{0,0},{1,1},{1,0},{0,1},{1,-1},{-1,1},{2,2},{2,1},{1,2},{2,0},{0,2},{3,2},{2,3},{3,1},{1,3},{3,0},{0,3}}
 };
 template<class Query> static int search(int32_t x,int32_t z,int direction,int colorProgress,int columns,int rows,Query query){
  if(direction<0||direction>=8||columns<1||columns>64||rows<1||rows>64)throw std::runtime_error("Invalid native sheep prey search");
  if(colorProgress!=32767)return -1;
  const auto cell=[](int32_t n){const int whole=n/65536;return whole>=0?whole/2:-((-whole+1)/2);};
  const int cellX=cell(x),cellZ=cell(z),table=(direction&1)?2:(direction==0||direction==4)?0:1;
  for(const auto& offset:offsets[table]){const int bx=cellX+offset[0]*signs[direction][0],bz=cellZ+offset[1]*signs[direction][1];if(bx<0||bz<0||bx>=columns||bz>=rows)continue;const int actor=query(bx,bz);if(actor>=0)return actor;}
  return -1;
 }
};
//422ad0/422c10/422ea0: native sheep destination choice. The scene adapter
//supplies native cell admission, material and prey queries; this is not A*.
struct SheepNavigation {
 struct Queries {
  std::function<bool(int,int)> open;
  std::function<int(int,int)> material; //16.16 world coordinates, unlike open cell coordinates
  std::function<bool(int)> prey;
 };
 struct Choice {int direction=-1,x=0,z=0,timer=0,animation=0;bool valid()const{return direction>=0&&direction<8;}};
 static constexpr int delta[8][2]={{0,2},{2,2},{2,0},{2,-2},{0,-2},{-2,-2},{-2,0},{-2,2}};
 static bool clearStep(int x,int z,int direction,int dimension,const Queries& q){
  auto open=[&](int d){const int xx=x+delta[d][0],zz=z+delta[d][1];return xx>=0&&zz>=0&&xx<dimension&&zz<dimension&&q.open(xx,zz);};
  return open(direction)&&(!(direction&1)||(open((direction+1)&7)&&open((direction+7)&7)));
 }
 static Choice search(int32_t fixedX,int32_t fixedZ,int dimension,int previous,int colorProgress,int mode,int wantedMaterial,const Queries& q,const std::function<uint32_t()>& random){
  const int x=((fixedX/65536)&~1)+1,z=((fixedZ/65536)&~1)+1;
  int direction=mode==2?previous:((int(random()%7)+previous-3)&7);
  const int sign=(random()&1)?1:-1;
  for(int visit=0;visit<8;visit++,direction=(direction+sign)&7){
   const auto& step=delta[direction];
   if((x<4&&step[0]<0)||(x>=dimension-4&&step[0]>0)||(z<4&&step[1]<0)||(z>=dimension-4&&step[1]>0))continue;
   const int xx=x+step[0],zz=z+step[1];
   if(mode==1){if(!clearStep(x,z,direction,dimension,q))continue;if(wantedMaterial==1&&!colorProgress&&q.material(xx*65536,zz*65536)!=1)continue;}
   else if(mode==2){if(!clearStep(x,z,direction,dimension,q)||!q.prey(direction))continue;}
   return {direction,xx*65536,zz*65536};
  }
  return {};
 }
 static Choice initialize(int32_t x,int32_t z,int dimension,int previous,int colorProgress,const Queries& q,const std::function<uint32_t()>& random){
  const int material=q.material(x,z);Choice next;
  if(!colorProgress&&material==1)next=search(x,z,dimension,previous,colorProgress,1,1,q,random);
  else if(colorProgress)next=search(x,z,dimension,previous,colorProgress,2,6,q,random);
  if(!next.valid())next=search(x,z,dimension,previous,colorProgress,1,!colorProgress&&material==1?6:material,q,random);
  if(!next.valid())next=search(x,z,dimension,previous,colorProgress,0,material,q,random);
  if(!next.valid())return next;
  const int difference=(next.direction-previous)&7;
  if(difference==0||difference==4){next.timer=28;next.animation=(random()&1)?0x4022:0x4021;}
  else{next.timer=14;next.animation=difference<5?0x4022:0x4021;}
  return next;
 }
 static int angleDistance(int target,int current){int difference=std::abs((target&65535)-(current&65535))&4095;return difference>2048?4096-difference:difference;}
 static int turnSign(int target,int current,const std::function<uint32_t()>& random){const int difference=std::abs(target-current)&4095;if(difference<2048)return (target>current)-(target<current);if(difference==2048)return (random()&1)?-1:1;return (target<current)-(target>current);}
 static int turnStep(int target,int current,const std::function<uint32_t()>& random){const int size=int(random()%35)+68;return size*turnSign(target,current,random);}
};
inline void sheepPreySearchTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};constexpr uint32_t hashes[8]={0xaf7dae7du,0xe34a6e40u,0x5a874dcbu,0xc51380c0u,0x09955805u,0x32ff3442u,0xcce4455bu,0xb465f5c2u};constexpr int edgeCounts[8]={11,15,11,5,2,1,2,5};
 for(int direction=0;direction<8;direction++){uint32_t hash=2166136261u;int visits=0;check(SheepPreySearch::search(20*65536+32768,20*65536+32768,direction,32767,64,64,[&](int x,int z){++visits;hash=(hash^uint32_t(z*64+x))*16777619u;return -1;})==-1&&visits==17&&hash==hashes[direction],"All directional prey buckets match independent original-byte order goldens");visits=0;SheepPreySearch::search(0,0,direction,32767,64,64,[&](int x,int z){check(x>=0&&z>=0&&x<64&&z<64,"Prey callbacks stay inside original coarse map");++visits;return -1;});check(visits==edgeCounts[direction],"Native corner scan skips outside buckets without clamping or reordering");for(int match=0;match<17;match++){visits=0;const int actor=SheepPreySearch::search(20*65536,20*65536,direction,32767,64,64,[&](int,int){return visits++==match?37:-1;});check(actor==37&&visits==match+1,"First eligible bucket ends search immediately and preserves returned actor identity");}}
 for(int color:{0,54,32766}){int visits=0;check(SheepPreySearch::search(20*65536,20*65536,0,color,64,64,[&](int,int){++visits;return 1;})==-1&&!visits,"Ordinary and incompletely converted sheep cannot acquire prey");}
 int visits=0;check(SheepPreySearch::search(-32768,-32768,1,32767,64,64,[&](int x,int z){++visits;check(x==0&&z==0,"Native fixed-point truncation precedes half-cell selection");return 0;})==0&&visits==1,"Actor slot zero is a valid prey result");visits=0;SheepPreySearch::search(-3*32768,-3*32768,1,32767,64,64,[&](int x,int z){check(x>=0&&z>=0,"Negative odd cells use original floor after fixed truncation");++visits;return -1;});check(visits>0,"Negative edge origin can still scan neighboring in-bounds buckets");
 visits=0;SheepPreySearch::search(8*65536,4*65536,2,32767,5,3,[&](int x,int z){check(x<5&&z<3,"Rectangular source maps use independent coarse dimensions");++visits;return -1;});check(visits>0&&visits<17,"Rectangular edge scan retains only native in-bounds candidates");bool rejected=false;try{SheepPreySearch::search(0,0,8,32767,64,64,[](int,int){return -1;});}catch(const std::runtime_error&){rejected=true;}check(rejected,"Unsupported prey direction refuses without indexing tables");std::cout<<checks<<" original black-sheep directional prey search checks passed\n";
}
inline void sheepNavigationTests(){sheepPreySearchTests();
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};
 for(int direction=0;direction<8;direction++){
  SheepNavigation::Queries q{[](int,int){return true;},[](int,int){return 1;},[](int){return true;}};int calls=0;auto random=[&](){++calls;return uint32_t(0);};
  auto next=SheepNavigation::search(20*65536,20*65536,127,direction,32767,2,6,q,random);
  check(next.valid()&&next.direction==direction&&next.x==(21+SheepNavigation::delta[direction][0])*65536&&next.z==(21+SheepNavigation::delta[direction][1])*65536&&calls==1,"Native prey search starts in previous direction on odd two-cell centers with one sign draw");
  for(int denied=0;denied<8;denied++){q.open=[&](int x,int z){return x!=21+SheepNavigation::delta[denied][0]||z!=21+SheepNavigation::delta[denied][1];};const bool expected=denied!=direction&&(!(direction&1)||(denied!=((direction+1)&7)&&denied!=((direction+7)&7)));check(SheepNavigation::clearStep(21,21,direction,127,q)==expected,"Diagonal sheep cell admission preserves both adjacent cardinal checks");}
 }
 for(int x:{1,3,123,125})for(int z:{1,3,123,125})for(int previous=0;previous<8;previous++){
  SheepNavigation::Queries q{[](int,int){return false;},[](int,int){return 7;},[](int){return false;}};int calls=0;auto random=[&](){++calls;return uint32_t(0);};auto next=SheepNavigation::initialize(x*65536,z*65536,127,previous,0,q,random);
  check(next.valid()&&next.x>=0&&next.z>=0&&next.x<127*65536&&next.z<127*65536,"Original unfiltered fallback stays inside native edge direction masks");check(calls>=4&&calls<=5,"Blocked terrain fallback preserves the native search and turn RNG stages");
 }
 {SheepNavigation::Queries q{[](int,int){return true;},[](int,int){return 1;},[](int){return true;}};int calls=0;auto random=[&](){++calls;return uint32_t(0);};auto next=SheepNavigation::initialize(20*65536,20*65536,127,0,0,q,random);check(next.direction==5&&next.timer==14&&next.animation==0x4021&&calls==2,"Ordinary grazing-material destination preserves initial random heading and turn program");calls=0;next=SheepNavigation::initialize(20*65536,20*65536,127,2,32767,q,random);check(next.direction==2&&next.timer==28&&next.animation==0x4021&&calls==2,"Other-color prey destination preserves same-direction dwell and independent turn-sequence draw");}
 {int materialQueries=0;SheepNavigation::Queries q{[](int,int){return true;},[&](int x,int z){++materialQueries;check(x>=19*65536&&z>=19*65536&&x<=23*65536&&z<=23*65536,"Sheep material callbacks always receive fixed world coordinates");return 1;},[](int){return false;}};auto random=[](){return uint32_t(0);};check(SheepNavigation::initialize(20*65536,20*65536,127,0,0,q,random).valid()&&materialQueries==2,"Current and candidate material use the same world-coordinate query");}
 for(int target=0;target<4096;target+=128)for(int current=0;current<4096;current+=128){int calls=0;auto random=[&](){++calls;return uint32_t(34);};const int distance=SheepNavigation::angleDistance(target,current);const int step=SheepNavigation::turnStep(target,current,random);check(distance>=0&&distance<=2048&&std::abs(step)==(target==current?0:102),"Native sheep turn distance wraps and randomized step remains68 through102 units");check(calls==(distance==2048?2:1),"Exactly opposite sheep turn consumes a second random draw after step-size selection");}
 std::cout<<checks<<" original sheep destination and turn policy checks passed\n";
}
