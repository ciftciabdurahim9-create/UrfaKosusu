#include "AudioManager.h"
#include "../platform/Assets.h"
#include <algorithm>
#include <cmath>
namespace urfa {
namespace {
constexpr int kRate = 16000;
constexpr int kBlock = 320;
constexpr int kFade = 16000;
float sampleLoop(const std::vector<uint8_t>& loop, size_t& at) {
  if (loop.empty()) return 0.0f;
  const float s = (static_cast<int>(loop[at % loop.size()])-128)/128.0f;
  at=(at+1)%loop.size(); return s;
}
float effectSample(SoundCue kind, float t) {
  constexpr float pi=3.14159265f;
  const float noise=std::sin(t*113013.0f+std::sin(t*743.0f)*6.0f);
  switch (kind) {
    case SoundCue::Coin: return 0.35f*std::exp(-t*20.0f)*(std::sin(2*pi*1440*t)+0.42f*std::sin(2*pi*2160*t));
    case SoundCue::Jump: return 0.2f*std::exp(-t*14.0f)*std::sin(2*pi*(220*t+800*t*t));
    case SoundCue::Slide: return 0.18f*std::exp(-t*9.0f)*noise;
    case SoundCue::Hit: return 0.4f*std::exp(-t*17.0f)*(std::sin(2*pi*82*t)+0.3f*noise);
    case SoundCue::Splash: return 0.22f*std::exp(-t*8.0f)*noise*std::sin(t*85.0f);
  }
  return 0.0f;
}
}
bool AudioManager::init() {
  const char* names[]={"audio/balikligol.pcm","audio/carsi.pcm","audio/kale.pcm","audio/harran.pcm"};
  for (int i=0;i<4;++i) readAssetFile(names[i],loops_[i]);
  SDL_AudioSpec spec{};
  spec.format=SDL_AUDIO_F32;spec.channels=1;spec.freq=kRate;
  stream_=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
  if(!stream_) return false;
  SDL_ResumeAudioStreamDevice(stream_);return true;
}
void AudioManager::shutdown(){if(stream_) SDL_DestroyAudioStream(stream_);stream_=nullptr;}
void AudioManager::pause(bool paused){if(!stream_)return;if(paused)SDL_PauseAudioStreamDevice(stream_);else SDL_ResumeAudioStreamDevice(stream_);}
void AudioManager::setRegion(int r){
  const int next=r==0?0:r==1||r==6||r==7?1:r==2||r==8?2:3;
  if(next==region_)return;
  previousRegion_=region_; previousCursor_=cursor_;region_=next;cursor_=0;fade_=kFade;
}
void AudioManager::setVolumes(int music,int effects){music_=std::clamp(music,0,100)/100.0f;effects_=std::clamp(effects,0,100)/100.0f;}
void AudioManager::cue(SoundCue sound){if(cues_.size()<8)cues_.push_back({sound,0});}
void AudioManager::update(){
  if(!stream_)return;
  // Queue at most ~60 ms; this limits effects latency and avoids runaway buffering.
  while(SDL_GetAudioStreamQueued(stream_) >= 0 && SDL_GetAudioStreamQueued(stream_) < kBlock*static_cast<int>(sizeof(float))*2){
    float block[kBlock]{};
    for(float& s:block){
      float m=sampleLoop(loops_[region_],cursor_);
      if(fade_>0){float f=static_cast<float>(fade_--)/kFade;m=m*(1-f)+sampleLoop(loops_[previousRegion_],previousCursor_)*f;}
      s=m*music_*0.50f;
      for(auto& e:cues_) if(e.sample<kRate/2){s+=effectSample(e.cue,static_cast<float>(e.sample++)/kRate)*effects_;}
      s=std::clamp(s,-0.95f,0.95f);
    }
    cues_.erase(std::remove_if(cues_.begin(),cues_.end(),[](const Effect& e){return e.sample>=kRate/2;}),cues_.end());
    if(!SDL_PutAudioStreamData(stream_,block,sizeof(block)))break;
  }
}
}
