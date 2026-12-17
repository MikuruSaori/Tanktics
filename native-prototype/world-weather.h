#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <utility>

// Authored presentation modernization; owns no simulation state or native RNG.
struct WorldThunderstorm {
 double time=0,nextFlash=4,flashAt=-100,thunderAt=-1,intensity=0,rainTravel=0,rainPhase=0,exitWet=0,impactTravelOrigin=0;uint32_t rainSeed=1,randomState=0x71c39e25u;bool active=false,departing=false;mutable bool impactsArrived=false;SDL_AudioStream* stream=nullptr;SDL_AudioStream* rainStream=nullptr;
 bool forecastReady=false,forecastOption=false;double forecastClock=0,nextStorm=0,stormUntil=0;uint32_t forecastRandom=1;
 uint32_t thunderSerial=0;
 struct TankDrip{int slot,emitter;uint64_t generation;int64_t cycle;double born,x,y,ground;};std::vector<TankDrip> tankDrips;
 std::array<double,3> tankDripPoint(int slot,uint64_t generation,int emitter,int64_t cycle,double age,double x,double y,double ground){auto found=std::find_if(tankDrips.begin(),tankDrips.end(),[&](const auto& p){return p.slot==slot&&p.generation==generation&&p.emitter==emitter&&p.cycle==cycle;});if(found==tankDrips.end()){tankDrips.push_back({slot,emitter,generation,cycle,time-age,x,y,ground});return {x,y,ground};}return {found->x,found->y,found->ground};}
 const TankDrip* existingTankDrip(int slot,uint64_t generation,int emitter,int64_t cycle)const{auto found=std::find_if(tankDrips.begin(),tankDrips.end(),[&](const auto& p){return p.slot==slot&&p.generation==generation&&p.emitter==emitter&&p.cycle==cycle;});return found==tankDrips.end()?nullptr:&*found;}
 // Smoothly varying flow probability: independent droplets overlap rather
 // than all outlets sharing a timed on/off gate. Existing drops finish falling.
 static double runoffRate(uint32_t ownerSeed,double born){const auto h=hash(ownerSeed^0x7315b2u);const double period=1.8+(h&255)/255.*1.6,clock=born/period+((h>>8)&65535)/65535.*7;const int64_t cycle=int64_t(std::floor(clock));const double fraction=clock-cycle,t=fraction*fraction*(3-2*fraction);const auto rate=[&](int64_t n){return .25+.7*(hash(h^uint32_t(n)*0x9e3779b9u)&65535)/65535.;};return rate(cycle)*(1-t)+rate(cycle+1)*t;}
 static bool runoffBirth(uint32_t ownerSeed,uint32_t dropSeed,double born,bool moving){return (hash(dropSeed^0x374bd9u)&65535)<runoffRate(ownerSeed,born)*65536&&(!moving||(hash(dropSeed^0x512a91u)&65535)<32768);}
 uint32_t forecastDraw(){forecastRandom^=forecastRandom<<13;forecastRandom^=forecastRandom>>17;forecastRandom^=forecastRandom<<5;return forecastRandom;}
 void configureForecast(uint32_t seed,bool enabled){forecastReady=true;forecastOption=enabled;forecastClock=stormUntil=0;forecastRandom=hash(seed)?hash(seed):1;nextStorm=600+forecastDraw()%3001;SDL_Log("Weather forecast initialized enabled=%d next=%.1f",enabled,nextStorm);}
 void update(bool enabled,double dt,int volume,uint32_t seed=1,bool paused=false){
  if(!forecastReady)configureForecast(seed^uint32_t(SDL_GetPerformanceCounter()),enabled);const double step=paused?0:std::clamp(dt,0.,.1);if(enabled)forecastClock+=step;
  if(enabled&&!forecastOption){stormUntil=forecastClock+240+forecastDraw()%361;nextStorm=0;SDL_Log("Weather storm started reason=option-enabled clock=%.1f",forecastClock);}else if(!enabled&&forecastOption){stormUntil=0;nextStorm=forecastClock+600+forecastDraw()%3001;}
  forecastOption=enabled;if(enabled&&stormUntil>0&&forecastClock>=stormUntil){stormUntil=0;nextStorm=-1;}if(enabled&&stormUntil==0&&nextStorm>=0&&forecastClock>=nextStorm){stormUntil=forecastClock+240+forecastDraw()%361;nextStorm=0;SDL_Log("Weather storm started reason=forecast clock=%.1f",forecastClock);}
  advance(enabled&&stormUntil>forecastClock,dt,volume,seed^hash(forecastRandom),paused);
  if(enabled&&stormUntil==0&&nextStorm<0&&!active)nextStorm=forecastClock+600+forecastDraw()%3001;
 }
 WorldThunderstorm()=default;WorldThunderstorm(const WorldThunderstorm&)=delete;WorldThunderstorm& operator=(const WorldThunderstorm&)=delete;
 ~WorldThunderstorm(){if(rainStream)SDL_DestroyAudioStream(rainStream);if(stream)SDL_DestroyAudioStream(stream);}
 uint32_t random(){randomState^=randomState<<13;randomState^=randomState>>17;randomState^=randomState<<5;return randomState;}
 static const std::vector<float>& thunder(){static const auto sound=[](){std::vector<float> out(22050*5);uint32_t seed=0x419e45u;double bass=0,body=0;for(size_t i=0;i<out.size();++i){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;const double t=i/22050.,noise=(double(seed)/4294967295.)*2-1;bass+=.006*(noise-bass);body+=.022*(noise-body);const double growl=.82+.18*std::sin(t*17)*std::sin(t*3.1),envelope=(1-std::exp(-t*9))*std::exp(-t*.75)*std::min(1.,(5-t)/.3);out[i]=float(std::clamp((bass*9+body*1.1)*envelope*growl,-.8,.8));}return out;}();return sound;}
 static const std::vector<float>& rainfall(){static const auto sound=[](){constexpr int count=22050*4;std::vector<float> noise(count),out(count);uint32_t seed=0x735c392u;for(auto& sample:noise){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;sample=float(double(seed)/4294967295.*2-1);}double low=0,soft=0;for(int pass=0;pass<3;++pass)for(int i=0;i<count;++i){low+=.025*(noise[i]-low);soft+=.18*(noise[i]-soft);out[i]=float((noise[i]-low)*.18+soft*.3);}return out;}();return sound;}
 void rainAudio(float volume,bool paused){if(!active||paused||volume<=0){if(rainStream){SDL_PauseAudioStreamDevice(rainStream);if(!active||volume<=0)SDL_ClearAudioStream(rainStream);}return;}if(!rainStream&&(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)){SDL_AudioSpec spec{SDL_AUDIO_F32,1,22050};rainStream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);}if(rainStream){SDL_SetAudioStreamGain(rainStream,std::clamp(volume/128.f,0.f,1.f)*.10f);if(SDL_GetAudioStreamQueued(rainStream)<22050*int(sizeof(float))/2){const auto& clip=rainfall();SDL_PutAudioStreamData(rainStream,clip.data(),int(clip.size()*sizeof(float)));}SDL_ResumeAudioStreamDevice(rainStream);}}
 void inherit(WorldThunderstorm& other){if(stream)SDL_DestroyAudioStream(stream);if(rainStream)SDL_DestroyAudioStream(rainStream);time=other.time;nextFlash=other.nextFlash;flashAt=other.flashAt;thunderAt=other.thunderAt;intensity=other.intensity;rainTravel=other.rainTravel;rainPhase=other.rainPhase;exitWet=other.exitWet;departing=other.departing;impactTravelOrigin=other.impactTravelOrigin;impactsArrived=other.impactsArrived;rainSeed=other.rainSeed;randomState=other.randomState;active=other.active;forecastReady=other.forecastReady;forecastOption=other.forecastOption;forecastClock=other.forecastClock;nextStorm=other.nextStorm;stormUntil=other.stormUntil;forecastRandom=other.forecastRandom;stream=std::exchange(other.stream,nullptr);rainStream=std::exchange(other.rainStream,nullptr);tankDrips.clear();other.active=false;}
 // Finish the six-second darkening, hold three seconds, then fade rain in.
 double rainIntensity()const{return rainPhase<=9.+1e-8?0:std::min(intensity,std::clamp((rainPhase-9.)/6.,0.,1.));}
 double rainTravelRate()const{const double wet=rainIntensity();return wet>0?.3+.7*wet:0;}
 // Hold all storm shading while rain stops, then fade lighting back to clear.
 double wetLightingIntensity()const{return departing?exitWet*intensity:rainIntensity();}
 // Ease rainfall without quantizing quiet menu volumes.
 double rainAudioEnvelope()const{const double wet=rainIntensity();return wet*wet*(3-2*wet);}
 void advance(bool enabled,double dt,int volume,uint32_t seed=1,bool paused=false){
  if(enabled&&!active){impactsArrived=false;impactTravelOrigin=rainTravel;active=true;rainSeed=randomState=seed?seed:1;nextFlash=time+3+random()%400/100.;(void)thunder();}
  const double step=paused?0:std::clamp(dt,0.,.1);if(enabled){if(departing&&rainIntensity()<=0){rainPhase=6*intensity;impactsArrived=false;impactTravelOrigin=rainTravel;}departing=false;intensity=std::min(1.,intensity+step/6);}else{if(!departing){exitWet=intensity>0?rainIntensity()/intensity:0;departing=true;}if(rainIntensity()>0)rainPhase=std::max(9.,std::min(15.,rainPhase)-step);else intensity=std::max(0.,intensity-step/8);}if(intensity<1e-9)intensity=0;if(intensity>1-1e-9)intensity=1;
  if(!enabled&&intensity<=0){active=false;tankDrips.clear();time=rainTravel=rainPhase=exitWet=impactTravelOrigin=0;departing=false;impactsArrived=false;nextFlash=4;flashAt=-100;thunderAt=-1;if(stream)SDL_ClearAudioStream(stream);rainAudio(0,true);return;}
  const int effective=int(std::lround(volume*intensity));if(stream){SDL_SetAudioStreamGain(stream,std::clamp(effective/128.f,0.f,1.f)*.45f);if(paused)SDL_PauseAudioStreamDevice(stream);else SDL_ResumeAudioStreamDevice(stream);}rainAudio(float(volume*rainAudioEnvelope()),paused);if(paused)return;
  time+=step;if(enabled)rainPhase+=step;rainTravel+=step*rainTravelRate();tankDrips.erase(std::remove_if(tankDrips.begin(),tankDrips.end(),[&](const auto& p){return time-p.born>.5;}),tankDrips.end());
  if(enabled&&rainIntensity()>0&&time>=nextFlash){flashAt=time;thunderAt=time+.45+random()%110/100.;nextFlash=time+7+random()%900/100.;}
  if(thunderAt>=0&&time>=thunderAt){thunderAt=-1;++thunderSerial;playThunder(effective);}
 }
 void playThunder(int effective){
  if(effective<=0)return;
  if(!stream&&(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)){
   SDL_AudioSpec spec{SDL_AUDIO_F32,1,22050};
   stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
  }
  if(!stream)return;
  SDL_ClearAudioStream(stream);
  SDL_SetAudioStreamGain(stream,std::clamp(effective/128.f,0.f,1.f)*.45f);
  const auto& clip=thunder();
  SDL_PutAudioStreamData(stream,clip.data(),int(clip.size()*sizeof(float)));
  SDL_ResumeAudioStreamDevice(stream);
 }
 double flash()const{const double age=(time-flashAt)*.75;return age>=0&&age<.09?1-age/.09:age>=.14&&age<.27?.65*(1-(age-.14)/.13):0;}
 // Authored storm material treatment, scoped to Future motors and boss body graphics.
 static bool bossLightPixel(uint32_t c){const int r=(c>>16)&255,g=(c>>8)&255,b=c&255;return detailLightPixel(c)||(std::min({r,g,b})>=128&&std::max({r,g,b})>=176)||(r>=24&&r>=g&&r>=b+16)||(std::min({r,g,b})>=64&&std::max({r,g,b})-std::min({r,g,b})<=64&&r+8>=g);}
 static bool buttonLightPixel(uint32_t c){const int r=(c>>16)&255,g=(c>>8)&255,b=c&255,high=std::max({r,g,b}),low=std::min({r,g,b});return (high>=80&&high-low>=48)||low>=208;}
 static constexpr uint8_t flameMaterial=7;
 static bool flameLightPixel(uint32_t color){
  const int r=(color>>16)&255,g=(color>>8)&255,b=color&255;
  return (r>=176&&g>=110&&r+24>=g&&g>=b+24)||
         (r>=208&&g>=190&&b>=160&&r+16>=b);
 }
 static bool detailLightPixel(uint32_t c){const int r=(c>>16)&255,g=(c>>8)&255,b=c&255,high=std::max({r,g,b}),low=std::min({r,g,b});return (high>=192&&high-low>=80)||low>=240;}
 static uint32_t hash(uint32_t n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
 // A deterministic field in projected map coordinates. Moving the view only
 // changes which existing drops are visible; it never reseeds or wraps them.
 static constexpr double rainXSpeed=110,rainYSpeed=330;
 template<class Visit> void rainDrops(SDL_Rect view,double worldX,double worldY,double scale,Visit visit)const{
  if(!active||rainIntensity()<=0||view.w<=0||view.h<=0||!std::isfinite(worldX)||!std::isfinite(worldY)||!std::isfinite(scale)||scale<=0)return;
  const double dx=rainTravel*rainXSpeed,dy=rainTravel*rainYSpeed;
  const int left=int(std::floor((worldX-dx-12)/128)),right=int(std::floor((worldX+view.w/scale-dx+12)/128));
  const int top=int(std::floor((worldY-dy-12)/128)),bottom=int(std::floor((worldY+view.h/scale-dy+12)/128));
  for(int ty=top;ty<=bottom;++ty)for(int tx=left;tx<=right;++tx){const auto tile=hash(uint32_t(tx)*0x9e3779b9u^uint32_t(ty)*0x85ebca6bu^rainSeed);for(int i=0;i<8;++i){const auto h=hash(tile+uint32_t(i)*0x27d4eb2du);if(double(hash(h^0x73e5u)&65535)/65535.>rainIntensity())continue;const double x=tx*128.+(h&65535)/512.+dx,y=ty*128.+(h>>16)/512.+dy;visit(tx,ty,i,x,y,view.x+(x-worldX)*scale,view.y+(y-worldY)*scale);}}
 }
 // First rain must traverse the source viewport before ground impacts appear.
 // Latch arrival so a later zoom/resize does not hide established splashes.
 bool impactsReady(int sourceHeight)const{if(!impactsArrived&&(rainTravel-impactTravelOrigin)*rainYSpeed>=sourceHeight)impactsArrived=true;return impactsArrived;}
 // Tiny airborne flecks at impact points, not expanding water rings.
 template<class Plot> void impactPixels(SDL_Rect view,double worldX,double worldY,Plot plot)const{
  if(!active||rainIntensity()<=0||view.w<=0||view.h<=0||!impactsReady(view.h))return;const int left=int(std::floor((worldX-4)/64)),right=int(std::floor((worldX+view.w+4)/64)),top=int(std::floor((worldY-4)/64)),bottom=int(std::floor((worldY+view.h+4)/64));
  for(int ty=top;ty<=bottom;++ty)for(int tx=left;tx<=right;++tx)for(int spot=0;spot<6;++spot){const auto tile=hash(uint32_t(tx)*0x27d4eb2du^uint32_t(ty)*0x85ebca6bu^rainSeed^uint32_t(spot)*0x9e3779b9u);if(double(hash(tile^0x1851u)&65535)/65535.>rainIntensity())continue;const double period=.72+(tile&255)/640.,clock=time+(tile>>8)%1000/1000.;const int cycle=int(std::floor(clock/period));const double age=clock-cycle*period;if(age>=.20)continue;const auto h=hash(tile^uint32_t(cycle)*0x9e3779b9u);const int x=int(std::lround(view.x+tx*64.+(h&65535)/1024.-worldX)),y=int(std::lround(view.y+ty*64.+(h>>16)/1024.-worldY));const auto pixel=[&](int px,int py){if(px>=view.x&&px<view.x+view.w&&py>=view.y&&py<view.y+view.h)plot(px,py,age/.20);};if(age<.045)pixel(x,y);else{pixel(x-1,y-(age>.125?2:1));pixel(x+1,y-(age>.125?2:1));if(age<.125)pixel(x,y);}}
 }
 // Classic indexed-color rain: one byte lookup per blended destination.
 mutable std::vector<uint32_t> rainPalette;mutable std::vector<uint8_t> rainNearest;mutable std::array<uint8_t,256> rainBlend{},rainBlendRaw{},rainBlendSplash{};mutable int rainBlendOpacity=-1,rainBlendShade=-1;
 static constexpr uint32_t rainColor=0xff1878f8u;
 // Infer underlying brightness before storm shade; snow must not be mistaken for dark ground.
 // All rain colors and blends still resolve through the original indexed palette.
 static uint32_t rainTintFor(uint32_t background,int lightingShade=256){const int shaded=int((((background>>16)&255)*54+((background>>8)&255)*183+(background&255)*19)/256),light=std::min(255,shaded*256/std::max(1,lightingShade)),contrast=std::clamp((light-96)*256/80,0,256);uint32_t out=0xff000000u;constexpr uint32_t dark=0xff083890u;for(int shift:{0,8,16})out|=uint32_t((((rainColor>>shift)&255)*(256-contrast)+((dark>>shift)&255)*contrast)/256)<<shift;return out;}
 static std::array<uint8_t,2> impactColors(const std::vector<uint32_t>& palette){std::array<uint8_t,2> out{};for(int shade=0;shade<2;shade++){uint32_t target=0;for(int shift:{0,8,16})target|=uint32_t(((rainColor>>shift)&255)*(shade?208:256)/256)<<shift;const auto key=colorKey(target);const int rgb[]{int((key>>10&31)*255/31),int((key>>5&31)*255/31),int((key&31)*255/31)};int best=0x7fffffff;for(int i=0;i<int(palette.size());i++){int distance=0;for(int k=0;k<3;k++){const int d=rgb[k]-int(palette[i]>>((2-k)*8)&255);distance+=d*d;}if(distance<best){best=distance;out[shade]=uint8_t(i);}}}return out;}
 static unsigned colorKey(uint32_t c){return ((c>>19)&31)*1024+((c>>11)&31)*32+((c>>3)&31);}
 void prepareRainPalette(const std::vector<uint32_t>& palette,int opacity,int lightingShade=256)const{
  if(rainPalette!=palette){rainPalette=palette;rainNearest.resize(32768);rainBlendOpacity=-1;for(unsigned n=0;n<32768;n++){const int rgb[]{int((n>>10&31)*255/31),int((n>>5&31)*255/31),int((n&31)*255/31)};int best=0x7fffffff;for(int slot=0;slot<256;slot++){int distance=0;for(int k=0;k<3;k++){const int d=rgb[k]-int(palette[slot]>>((2-k)*8)&255);distance+=d*d;}if(distance<best){best=distance;rainNearest[n]=uint8_t(slot);}}}}
  if(rainBlendOpacity==opacity&&rainBlendShade==lightingShade)return;rainBlendOpacity=opacity;rainBlendShade=lightingShade;for(int style=0;style<3;style++){auto& table=style==0?rainBlend:style==1?rainBlendRaw:rainBlendSplash;const int shade=style==0?lightingShade:style==1?256:256-(256-lightingShade)*3/4;for(int slot=0;slot<256;slot++){const auto blue=palette[rainNearest[colorKey(rainTintFor(palette[slot],shade))]];uint32_t mixed=0;for(int shift:{0,8,16})mixed|=uint32_t((((palette[slot]>>shift)&255)*(256-opacity)+((blue>>shift)&255)*opacity)/256)<<shift;table[slot]=rainNearest[colorKey(mixed)];}}
 }
 void draw(void* pixels,int pitch,SDL_Rect view,double worldX=0,double worldY=0,double scale=1,const std::vector<uint8_t>* emission=nullptr,int emissionWidth=0,SDL_Rect emissionSource={},const std::vector<uint32_t>* palette=nullptr)const{
  if(!active||!pixels||view.w<=0||view.h<=0)return;const int flashValue=int(flash()*256);const double darkness=intensity*(1-flashValue/256.);
  // Lightning lifts the storm tint back to the unmodified scene, never white.
  const double wetDarkness=30*wetLightingIntensity()*(1-flashValue/256.);const int shade=256-int(std::lround(88*darkness+wetDarkness));const int opacity=int(std::lround(152*rainIntensity()));if(palette&&palette->size()==256)prepareRainPalette(*palette,opacity,shade);else palette=nullptr;
  const bool masked=emission&&emissionWidth>0&&emissionSource.w>0&&emissionSource.h>0;
  const int maskHeight=masked?int(emission->size()/emissionWidth):0;
  const bool maskInside=masked&&emissionSource.x>=0&&emissionSource.y>=0&&
     emissionSource.x+emissionSource.w<=emissionWidth&&emissionSource.y+emissionSource.h<=maskHeight;
  const bool sameSize=maskInside&&emissionSource.w==view.w&&emissionSource.h==view.h;
  std::vector<int> scaledColumns;
  if(masked&&!sameSize){
   scaledColumns.resize(view.w);
   for(int column=0;column<view.w;++column){
    const int x=emissionSource.x+column*emissionSource.w/view.w;
    scaledColumns[column]=x>=0&&x<emissionWidth?x:-1;
   }
  }
  const auto maskRow=[&](int row)->const uint8_t*{
   if(!masked)return nullptr;
   const int y=emissionSource.y+(sameSize?row:row*emissionSource.h/view.h);
   if(y<0||y>=maskHeight)return nullptr;
   return emission->data()+size_t(y)*emissionWidth+(sameSize?emissionSource.x:0);
  };
  const auto coverage=[&](int x,int y)->uint8_t{
   const auto* row=maskRow(y-view.y);
   if(!row)return 0;
   const int column=sameSize?x-view.x:scaledColumns[x-view.x];
   return column>=0?row[column]:0;
  };
  // Red and blue can share a multiply because their eight-bit products fit
  // separately in the two 16-bit lanes. Coverage 6 is a partly lit splash.
  const int splashShade=256-(256-shade)*3/4;
  const auto dim=[](uint32_t color,unsigned light){
   return (color&0xff000000u)|(((color&0x00ff00ffu)*light>>8)&0x00ff00ffu)|
          (((color&0x0000ff00u)*light>>8)&0x0000ff00u);
  };
  if(shade!=256)for(int y=0;y<view.h;++y){
   auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(view.y+y)*pitch)+view.x;
   const auto* mask=maskRow(y);
   if(!mask){for(int x=0;x<view.w;++x)row[x]=dim(row[x],shade);continue;}
   if(sameSize){
    for(int x=0;x<view.w;++x)if(!mask[x]||mask[x]==6)row[x]=dim(row[x],mask[x]==6?splashShade:shade);
   }else{
    for(int x=0;x<view.w;++x){
     const int column=scaledColumns[x];
     const auto kind=column>=0?mask[column]:0;
     if(!kind||kind==6)row[x]=dim(row[x],kind==6?splashShade:shade);
    }
   }
  }
  if(opacity<=0)return;
  rainDrops(view,worldX,worldY,scale,[&](int,int,int,double,double,double x,double y){const int length=std::max(2,int(std::lround(14*scale)));for(int k=0;k<length;++k){const double tail=(length-1-k);const int xx=int(std::lround(x-tail*rainXSpeed/rainYSpeed)),yy=int(std::lround(y-tail));if(xx<view.x||xx>=view.x+view.w||yy<view.y||yy>=view.y+view.h)continue;const auto kind=coverage(xx,yy);if(kind==2)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(yy)*pitch);const auto c=row[xx];if(palette){const auto& table=kind==6?rainBlendSplash:kind?rainBlendRaw:rainBlend;row[xx]=(*palette)[table[rainNearest[colorKey(c)]]];continue;}const auto ink=rainTintFor(c,kind==6?256-(256-shade)*3/4:kind?256:shade);row[xx]=(c&0xff000000u)|((((c>>16)&255)*(256-opacity)+((ink>>16)&255)*opacity)/256<<16)|((((c>>8)&255)*(256-opacity)+((ink>>8)&255)*opacity)/256<<8)|(((c&255)*(256-opacity)+(ink&255)*opacity)/256);}});
 }
};
