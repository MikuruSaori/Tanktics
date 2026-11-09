#pragma once
#include "world-native-number.h"
//477eb0 shared magnet4/weapon6 recursion. Emission records the same source
//draw boundary; graphics ownership stays with each original caller.
struct NativeElectricalStripGeometry {
 using Point=std::array<int32_t,3>;
 static int32_t add(int32_t first,int32_t second){return int32_t(uint32_t(first)+uint32_t(second));}
 template<class Draw,class Emit>static void branch(Point previous,Point from,Point& target,int count,Draw& draw,Emit& emit){if(!count)return;Point delta,next;for(int axis=0;axis<3;axis++)delta[axis]=add(target[axis],int32_t(0u-uint32_t(from[axis])));const auto step=nativeFixedVectorSpacing(delta,count);for(int axis=0;axis<3;axis++)next[axis]=add(add(from[axis],step[axis]),-32768+int(draw()&32767u)*2);emit(previous,from,next);if((draw()&3u)>2u){branch(from,next,target,count-1,draw,emit);for(int axis=0;axis<3;axis++)target[axis]=add(next[axis],-131072+int(draw()&32767u)*8);branch(from,next,target,count>>1,draw,emit);}else branch(from,next,target,count-1,draw,emit);}
};
//477d50/477eb0: transient electrical strips between magnet and attracted body.
// These are presentation geometry, with no actor, contact or pickup identity.
struct MagnetStreaks {
 using Point=std::array<int32_t,3>;
 struct Strip {Point previous,from,to;};
 std::vector<Strip> strips;uint64_t revision=0;
 void clear(){if(!strips.empty()){strips.clear();++revision;}}
 void branch(const Point& previous,const Point& from,Point& to,int count,const std::function<int()>& random){auto emit=[&](const Point& p,const Point& f,const Point& t){strips.push_back({p,f,t});};NativeElectricalStripGeometry::branch(previous,from,to,count,random,emit);}
 void emit(Point from,Point to,const std::function<int()>& random){clear();if(!random)return;branch(from,from,to,4,random);++revision;}
 PartMesh mesh(Point& origin)const{
  PartMesh out{};out.model=-1;if(strips.empty())return out;origin=strips.front().from;
  auto vertex=[&](const Point& p,int side){out.vertices.push_back({(int64_t(p[0])-origin[0]+side*6553)/65536.0,(int64_t(p[1])-origin[1])/65536.0,(int64_t(p[2])-origin[2]+side*6553)/65536.0});return int(out.vertices.size()-1);};
  auto triangle=[&](int a,int b,int c,int color){PartMeshFace f{};f.color=color;f.texture=-1;f.count=3;f.indices={a,b,c,0};out.faces.push_back(f);};
  //46b2d0/46ae70: alternating gray108 and blue27 wedges, width0x1999,
  // draw context6008. The shared rasterizer already accepts both windings.
  for(const auto& strip:strips){const Point points[]={strip.previous,strip.from,strip.to};for(int segment=0;segment<2;segment++){const auto& a=points[segment];const auto& b=points[segment+1];const int ac=vertex(a,0),bc=vertex(b,0),ap=vertex(a,1),am=vertex(a,-1),bp=vertex(b,1),bm=vertex(b,-1);if(!segment){triangle(ap,am,bc,108);triangle(ac,bm,bp,27);}else{triangle(bp,bm,ac,108);triangle(bc,ap,am,27);}}}
  return out;
 }
};
const std::vector<uint8_t>& magnetStreakBlend(){static const auto blend=decodeSpriteEffects(spriteEffectBytes()).blend;return blend;}
void magnetStreakTests(){
 int checks=0;auto check=[&](bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);};MagnetStreaks effect;MagnetStreaks::Point from{655360,524288,655360},to{655360,131072,655360};int draws=0;effect.emit(from,to,[&](){++draws;return 16384;});check(draws==16&&effect.strips.size()==4,"Native unbranched electrical strip uses four random draws per recursion");
 check(effect.strips.front().from==from&&effect.strips.front().to==MagnetStreaks::Point{655360,425984,655360}&&effect.strips.back().to==to,"Native zero-jitter strip divides the remaining vector into four exact steps");
 MagnetStreaks::Point origin{};const auto mesh=effect.mesh(origin);check(origin==from&&mesh.faces.size()==16&&mesh.vertices.size()==48,"Native three-point strips preserve both alternating ribbon wedges");bool colors=true;for(size_t i=0;i<mesh.faces.size();i++)colors&=mesh.faces[i].color==(i%2?27:108)&&mesh.faces[i].texture==-1;check(colors,"Electrical strips use exact original flat gray and blue palette indices");PartMeshes meshes;MagnetStreaks diagonal;diagonal.emit(from,{786432,131072,655360},[](){return 16384;});MagnetStreaks::Point diagonalOrigin{};const auto image=rasterPartMeshGeometry(meshes,diagonal.mesh(diagonalOrigin),0,0,0);check(std::count(image.sprite.coverage.begin(),image.sprite.coverage.end(),1)>10,"Recovered electrical geometry produces covered pixels through shared rasterization");
 MagnetStreaks distant;distant.emit(from,{from[0]+80*65536,from[1],from[2]+80*65536},[](){return 16384;});MagnetStreaks::Point distantOrigin{};const auto distantMesh=distant.mesh(distantOrigin);const std::array<int,4> localViewport{-512,-512,512,512};const auto bounded=rasterPartMeshGeometry(meshes,distantMesh,0,0,0,{1,1,1},false,1024,nullptr,0,-std::numeric_limits<double>::infinity(),nullptr,&localViewport);check(distantMesh.vertices.size()==48&&bounded.sprite.width<=1024&&bounded.sprite.height<=1024,"Cross-map magnet seeking remains renderable after an instant factory return");
 MagnetStreaks fractional;fractional.emit({0,0,0},{7,-6,5},[](){return 16384;});check(fractional.strips.front().to==MagnetStreaks::Point{2,-2,1},"41fc70 magnet spacing preserves signed fractional FILD and nearest-even calls rather than truncation");check(nativeFixedVectorSpacing({6,-6,10},4)==std::array<int32_t,3>{2,-2,2},"Original positive and negative half ties round to even");MagnetStreaks wrapped;wrapped.emit({INT32_MAX-3,INT32_MIN+4,10},{INT32_MIN+4,INT32_MAX-3,-9},[](){return 16384;});check(wrapped.strips.front().to==MagnetStreaks::Point{INT32_MAX-1,INT32_MIN+2,5},"Original electrical word subtraction and position addition wrap before source spacing");
 uint32_t seed=0;auto random=[&](){seed=seed*0x41c64e6bu+0x3039u;return int(seed>>16)&32767;};effect.emit(from,to,random);const auto first=effect.strips;const auto after=seed;seed=0;MagnetStreaks repeat;repeat.emit(from,to,random);bool exact=first.size()==repeat.strips.size();for(size_t i=0;i<first.size()&&exact;i++)exact=first[i].previous==repeat.strips[i].previous&&first[i].from==repeat.strips[i].from&&first[i].to==repeat.strips[i].to;check(exact&&seed==after,"Native branch generation is reproducible from the shared LCG");
 const auto revision=effect.revision;effect.clear();check(effect.strips.empty()&&effect.revision==revision+1,"Next source update retires prior electrical geometry");effect.clear();check(effect.revision==revision+1,"Empty clearing cannot invent render invalidation");check(magnetStreakBlend().size()==65536,"Electrical draw context retains recovered17:2 palette blending");std::cout<<checks<<" native magnet electrical geometry and lifecycle checks passed\n";
}
