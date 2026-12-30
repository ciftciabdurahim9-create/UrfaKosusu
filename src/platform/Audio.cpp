#include "Audio.h"
#include <SDL3/SDL.h>

namespace urfa {

bool AudioOut::open() {
  if (stream_) return true;
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
  SDL_AudioSpec spec{};
  spec.format = SDL_AUDIO_F32;  // mono, kSfxRate; SDL gerekirse cihaz hızına çevirir
  spec.channels = 1;
  spec.freq = kSfxRate;
  stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
  if (!stream_) {
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return false;
  }
  bank_ = SfxBank::make();
  SDL_ResumeAudioStreamDevice(stream_);
  return true;
}

void AudioOut::pump() {
  if (!stream_) return;
  // Hedef kuyruk ~200 ms: gecikme düşük, kesinti yok. Her parça 512 örnek.
  constexpr int kChunk = 512;
  const int target = kSfxRate / 5 * static_cast<int>(sizeof(float));
  float buf[kChunk];
  while (SDL_GetAudioStreamQueued(stream_) < target) {
    voices_.render(buf, kChunk, bank_);
    SDL_PutAudioStreamData(stream_, buf, static_cast<int>(sizeof(buf)));
  }
}

void AudioOut::close() {
  if (stream_) {
    SDL_DestroyAudioStream(stream_);
    stream_ = nullptr;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
  }
}

}  // namespace urfa
