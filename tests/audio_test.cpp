// Ses sentezi ve karıştırıcı testleri (SDL gerektirmez).
#include <cmath>
#include <cstdio>
#include "audio/Synth.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                    \
  do {                                                                 \
    if (!(cond)) {                                                     \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
      ++failures;                                                      \
    }                                                                  \
  } while (0)

static float peakOf(const std::vector<float>& v) {
  float m = 0.0f;
  for (float x : v) m = std::fmax(m, std::fabs(x));
  return m;
}

int main() {
  const Sfx all[] = {Sfx::Jump, Sfx::Slide, Sfx::Coin, Sfx::Crash};
  for (Sfx s : all) {
    const std::vector<float> v = synthSfx(s);
    CHECK(!v.empty());
    bool finite = true;
    for (float x : v) finite = finite && std::isfinite(x) && x >= -1.0f && x <= 1.0f;
    CHECK(finite);                       // sonlu ve [-1,1]
    CHECK(peakOf(v) > 0.3f);             // gerçekten duyulabilir seviyede
    CHECK(peakOf(v) <= 1.0f);
    CHECK(v.back() == v.back());         // NaN yok (son örnek)
    CHECK(std::fabs(v.back()) < 0.05f);  // sonunda sönmüş (kesilme tıkırtısı yok)
    CHECK(synthSfx(s) == v);             // deterministik
  }

  // Süreler: çarpışma en uzun, para en kısa
  const std::size_t nJump = synthSfx(Sfx::Jump).size();
  const std::size_t nCoin = synthSfx(Sfx::Coin).size();
  const std::size_t nCrash = synthSfx(Sfx::Crash).size();
  CHECK(nCoin < nJump);
  CHECK(nJump < nCrash);
  CHECK(std::fabs(static_cast<double>(synthSfx(Sfx::Coin, 44100).size()) / static_cast<double>(nCoin) - 2.0) < 0.01);  // 2x oran
  CHECK(synthSfx(Sfx::Coin, 0).empty());

  // Karıştırıcı: boş iken sessiz, çalınca dolu, bitince yeniden sessiz
  const SfxBank bank = SfxBank::make();
  SfxVoices vox;
  float buf[256];
  vox.render(buf, 256, bank);
  CHECK(peakOf(std::vector<float>(buf, buf + 256)) == 0.0f);
  CHECK(vox.active() == 0);

  vox.play(Sfx::Coin);
  vox.render(buf, 256, bank);
  CHECK(peakOf(std::vector<float>(buf, buf + 256)) > 0.0f);
  CHECK(vox.active() == 1);
  // Sesin tamamını tüket
  int guard = 0;
  while (vox.active() > 0 && guard++ < 10000) vox.render(buf, 256, bank);
  CHECK(vox.active() == 0);
  CHECK(guard < 10000);

  // Çok sayıda eşzamanlı ses: yuva sınırı aşılmaz, çıkış kırpılır
  SfxVoices many;
  for (int i = 0; i < 40; ++i) many.play(Sfx::Crash, 1.0f);
  CHECK(many.active() <= SfxVoices::kMaxVoices);
  float out[512];
  many.render(out, 512, bank);
  bool clipped = true;
  for (float x : out) clipped = clipped && x >= -1.0f && x <= 1.0f;
  CHECK(clipped);

  if (failures == 0) std::printf("OK: ses sentezi ve karistirici testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
