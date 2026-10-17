#pragma once
// 417920 -> 408bd0: each partial-line render replaces the centered response
// channel with a randomized typing clip. Original RNG is shared with gameplay;
// this bounded adapter keeps its own sequence to avoid changing simulation RNG.
struct TrainingTypingRequest {int sample=0,rate=0,volume=0;};
struct TrainingTypingAudio {
 WorldAudio& audio;uint32_t seed=1;TrainingTypingRequest last{};Uint64 requests=0;
 explicit TrainingTypingAudio(WorldAudio& source):audio(source){}
 void reset(){seed=1;last={};requests=0;}
 int random(){seed=seed*214013u+2531011u;return int((seed>>16)&32767);}
 TrainingTypingRequest next(){TrainingTypingRequest out;out.sample=random()%2?93:94;out.rate=21000+random()%1000;out.volume=80+random()%25;return out;}
 bool tick(){last=next();requests++;return audio.playResponse(4,last.sample,last.volume/127.0f,last.rate);}
};
