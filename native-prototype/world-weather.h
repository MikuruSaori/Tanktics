#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Authored presentation modernization; owns no simulation state or native RNG.
struct WorldThunderstorm {
 double time=0,nextFlash=4,flashAt=-100,thunderAt=-1;uint32_t rainSeed=1,randomState=0x71c39e25u;bool active=false;SDL_AudioStream* stream=nullptr;
 WorldThunderstorm()=default;WorldThunderstorm(const WorldThunderstorm&)=delete;WorldThunderstorm& operator=(const WorldThunderstorm&)=delete;
 ~WorldThunderstorm(){if(stream)SDL_DestroyAudioStream(stream);}
 uint32_t random(){randomState^=randomState<<13;randomState^=randomState>>17;randomState^=randomState<<5;return randomState;}
 static const std::vector<float>& thunder(){static const auto sound=[](){std::vector<float> out(22050*3);uint32_t seed=0x419e45u;double low=0,body=0;for(size_t i=0;i<out.size();++i){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;const double t=i/22050.,noise=(double(seed)/4294967295.)*2-1;low+=.018*(noise-low);body+=.15*(noise-body);const double envelope=(1-std::exp(-t*65))*std::exp(-t*1.5);out[i]=float(std::clamp((low*5+body*.5)*envelope,-.8,.8));}return out;}();return sound;}
 void advance(bool enabled,double dt,int volume,uint32_t seed=1,bool paused=false){
  if(!enabled){active=false;time=0;nextFlash=4;flashAt=-100;thunderAt=-1;if(stream)SDL_ClearAudioStream(stream);return;}
  if(!active){active=true;rainSeed=randomState=seed?seed:1;nextFlash=3+random()%400/100.;(void)thunder();}
  if(stream){SDL_SetAudioStreamGain(stream,std::clamp(volume/128.f,0.f,1.f)*.45f);if(paused)SDL_PauseAudioStreamDevice(stream);else SDL_ResumeAudioStreamDevice(stream);}
  if(paused)return;time+=std::clamp(dt,0.,.1);
  if(time>=nextFlash){flashAt=time;thunderAt=time+.45+random()%110/100.;nextFlash=time+7+random()%900/100.;}
  if(thunderAt>=0&&time>=thunderAt){thunderAt=-1;if(volume>0){if(!stream&&(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)){SDL_AudioSpec spec{SDL_AUDIO_F32,1,22050};stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);}if(stream){SDL_ClearAudioStream(stream);SDL_SetAudioStreamGain(stream,std::clamp(volume/128.f,0.f,1.f)*.45f);const auto& clip=thunder();SDL_PutAudioStreamData(stream,clip.data(),int(clip.size()*sizeof(float)));SDL_ResumeAudioStreamDevice(stream);}}}
 }
 double flash()const{const double age=time-flashAt;return age>=0&&age<.09?.48*(1-age/.09):age>=.14&&age<.27?.3*(1-(age-.14)/.13):0;}
 static uint32_t hash(uint32_t n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
 void draw(void* pixels,int pitch,SDL_Rect view)const{
  if(!active||!pixels||view.w<=0||view.h<=0)return;const int flashValue=int(flash()*256),keep=256-flashValue;
  for(int y=view.y;y<view.y+view.h;++y){auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(y)*pitch);for(int x=view.x;x<view.x+view.w;++x){const auto c=row[x];const int r=(((c>>16)&255)*154/256*keep+216*flashValue)/256,g=(((c>>8)&255)*168/256*keep+230*flashValue)/256,b=((c&255)*190/256*keep+255*flashValue)/256;row[x]=(c&0xff000000u)|(r<<16)|(g<<8)|b;}}
  // Sparse slanted streaks: native-sized pixels, clipped to the actual world aperture.
  const int count=std::max(16,view.w*view.h/2400);for(int i=0;i<count;++i){const auto h=hash(uint32_t(i)+rainSeed);const double phase=double(h&65535)/65536.;const int y=int(std::fmod(phase*(view.h+24)+time*(280+(h>>24)),double(view.h+24)))-16,x=int((h>>16)%uint32_t(view.w+24))-12;for(int k=0;k<9;++k){const int xx=view.x+x+k/3,yy=view.y+y+k;if(xx<view.x||xx>=view.x+view.w||yy<view.y||yy>=view.y+view.h)continue;auto* row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(pixels)+size_t(yy)*pitch);const auto c=row[xx];row[xx]=(c&0xff000000u)|((((c>>16)&255)*3+137)/4<<16)|((((c>>8)&255)*3+168)/4<<8)|(((c&255)*3+196)/4);}}
 }
};
