#pragma once
// SDL3 ses çıkışı: tek bir akış, sesler karıştırılıp kuyruğa yazılır.
// Ses cihazı açılamazsa sessiz devam eder (open() false döner, oyun çalışır).
#include "../audio/Synth.h"

struct SDL_AudioStream;

namespace urfa {

class AudioOut {
public:
  AudioOut() = default;
  AudioOut(const AudioOut&) = delete;
  AudioOut& operator=(const AudioOut&) = delete;
  ~AudioOut() { close(); }

  bool open();      // SDL ses alt sistemi + varsayılan çıkış akışı
  void close();
  bool ok() const { return stream_ != nullptr; }
  void play(Sfx s, float gain = 0.7f) { if (ok()) voices_.play(s, gain); }
  void pump();      // her karede çağrılır: kuyruk kısaysa karıştırılmış örnek ekler

private:
  SDL_AudioStream* stream_ = nullptr;
  SfxBank bank_;
  SfxVoices voices_;
};

}  // namespace urfa
