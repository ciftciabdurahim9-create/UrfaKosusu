#pragma once
// Ses efektleri: dosya yok, lisans sorunu yok. Tüm sesler kod içinde sentezlenir
// (sinüs, süpürme, filtreli gürültü, zarf). SDL'den bağımsızdır; test edilebilir.
#include <array>
#include <cstddef>
#include <vector>

namespace urfa {

enum class Sfx : unsigned char { Jump = 0, Slide, Coin, Crash, Count };
constexpr int kSfxRate = 22050;  // mono, Hz

// Tek efektin örnekleri ([-1,1], sonlu, deterministik). rate: örnekleme hızı.
std::vector<float> synthSfx(Sfx s, int rate = kSfxRate);

// Dört efektin tamamı; oyun açılışında bir kez üretilir.
struct SfxBank {
  std::array<std::vector<float>, static_cast<std::size_t>(Sfx::Count)> data;
  static SfxBank make(int rate = kSfxRate);
};

// Aynı anda çalan en fazla kMaxVoices efekt; toplanır ve [-1,1] aralığına kırpılır.
class SfxVoices {
public:
  static constexpr int kMaxVoices = 8;
  void play(Sfx s, float gain = 0.7f);
  // out: frames adet mono örnek; önce sıfırlanır, sonra aktif sesler toplanır.
  void render(float* out, int frames, const SfxBank& bank);
  int active() const;

private:
  struct Voice {
    Sfx s = Sfx::Jump;
    std::size_t pos = 0;
    float gain = 0.0f;
    bool live = false;
  };
  Voice voices_[kMaxVoices]{};
  int next_ = 0;  // dolu değilse, en eski yuvanın yerine yazılır (döngüsel)
};

}  // namespace urfa
