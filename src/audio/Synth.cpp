#include "Synth.h"
#include <algorithm>
#include <cmath>

namespace urfa {
namespace {
constexpr float kTwoPi = 6.28318530f;

// Sabit tohumlu basit LCG: her çalıştırmada aynı gürültü, testler kararlı.
struct Noise {
  unsigned s = 0x1234567u;
  float next() {
    s = s * 1664525u + 1013904223u;
    return static_cast<float>(s >> 8) * (1.0f / 8388608.0f) - 1.0f;  // [-1,1)
  }
};

// Hızlı yükselen, üssel sönen zarf (t saniye)
float envelope(float t, float attack, float decay) {
  return std::min(1.0f, t / attack) * std::exp(-decay * t);
}

// Son ~10 ms'de lineer sönümleme: örnek bitişinde tıkırtı (ani kesilme) olmaz.
void fadeOutTail(std::vector<float>& v, int rate) {
  const std::size_t n = static_cast<std::size_t>(0.010f * static_cast<float>(rate));
  const std::size_t len = std::min(n, v.size());
  for (std::size_t k = 0; k < len; ++k) {
    const float g = static_cast<float>(len - k) / static_cast<float>(len);
    v[v.size() - len + k] *= g;
  }
}

void normalizePeak(std::vector<float>& v, float peak) {
  float m = 0.0f;
  for (float x : v) m = std::max(m, std::fabs(x));
  if (m > 0.0f)
    for (float& x : v) x *= peak / m;
}

std::vector<float> makeJump(int rate) {
  const float dur = 0.22f;
  const int n = static_cast<int>(dur * rate);
  std::vector<float> v(static_cast<std::size_t>(n));
  float phase = 0.0f;
  for (int i = 0; i < n; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(rate);
    const float f = 320.0f + 440.0f * (t / dur);  // yukarı süpürme
    phase += kTwoPi * f / static_cast<float>(rate);
    v[static_cast<std::size_t>(i)] = std::sin(phase) * envelope(t, 0.004f, 9.0f);
  }
  normalizePeak(v, 0.6f);
  return v;
}

std::vector<float> makeSlide(int rate) {
  const float dur = 0.30f;
  const int n = static_cast<int>(dur * rate);
  std::vector<float> v(static_cast<std::size_t>(n));
  Noise rng;
  float lp = 0.0f, phase = 0.0f;
  for (int i = 0; i < n; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(rate);
    lp += 0.15f * (rng.next() - lp);  // tek kutuplu alçak geçiren: sürtünme sesi
    phase += kTwoPi * 180.0f / static_cast<float>(rate);
    v[static_cast<std::size_t>(i)] =
        (lp * 0.9f + 0.2f * std::sin(phase)) * envelope(t, 0.01f, 6.0f);
  }
  normalizePeak(v, 0.5f);
  return v;
}

std::vector<float> makeCoin(int rate) {
  // İki nota: ~988 Hz (B5), sonra ~1319 Hz (E6) - kısa, parlak "tın"
  struct Note { float f, start, dur; };
  const Note notes[] = {{988.0f, 0.00f, 0.07f}, {1319.0f, 0.06f, 0.14f}};
  const float total = 0.20f;
  const int n = static_cast<int>(total * rate);
  std::vector<float> v(static_cast<std::size_t>(n), 0.0f);
  for (const Note& nt : notes) {
    const int i0 = static_cast<int>(nt.start * rate);
    const int cnt = static_cast<int>(nt.dur * rate);
    for (int k = 0; k < cnt && i0 + k < n; ++k) {
      const float lt = static_cast<float>(k) / static_cast<float>(rate);
      const float ph = kTwoPi * nt.f * lt;
      const float s = std::sin(ph) + 0.3f * std::sin(2.0f * ph);  // hafif üst ton
      v[static_cast<std::size_t>(i0 + k)] += s * envelope(lt, 0.002f, 25.0f);
    }
  }
  normalizePeak(v, 0.5f);
  return v;
}

std::vector<float> makeCrash(int rate) {
  const float dur = 0.70f;
  const int n = static_cast<int>(dur * rate);
  std::vector<float> v(static_cast<std::size_t>(n));
  Noise rng;
  float lp = 0.0f, phase = 0.0f;
  for (int i = 0; i < n; ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(rate);
    lp += 0.3f * (rng.next() - lp);  // gürültü patlaması
    const float f = 130.0f * std::exp(-2.0f * t);  // düşen, derin gövde sesi
    phase += kTwoPi * f / static_cast<float>(rate);
    v[static_cast<std::size_t>(i)] = lp * envelope(t, 0.002f, 4.0f) * 0.9f +
                                     std::sin(phase) * envelope(t, 0.002f, 3.0f) * 0.8f;
  }
  normalizePeak(v, 0.7f);
  return v;
}
}  // namespace

std::vector<float> synthSfx(Sfx s, int rate) {
  if (rate <= 0) return {};
  std::vector<float> v;
  switch (s) {
    case Sfx::Jump: v = makeJump(rate); break;
    case Sfx::Slide: v = makeSlide(rate); break;
    case Sfx::Coin: v = makeCoin(rate); break;
    case Sfx::Crash: v = makeCrash(rate); break;
    case Sfx::Count: return {};
  }
  fadeOutTail(v, rate);
  return v;
}

SfxBank SfxBank::make(int rate) {
  SfxBank b;
  for (std::size_t i = 0; i < b.data.size(); ++i) b.data[i] = synthSfx(static_cast<Sfx>(i), rate);
  return b;
}

void SfxVoices::play(Sfx s, float gain) {
  // Boş yuva varsa onu kullan; yoksa sıradakini ez (en eski ses).
  for (Voice& v : voices_)
    if (!v.live) {
      v = Voice{s, 0, gain, true};
      return;
    }
  voices_[next_] = Voice{s, 0, gain, true};
  next_ = (next_ + 1) % kMaxVoices;
}

void SfxVoices::render(float* out, int frames, const SfxBank& bank) {
  std::fill(out, out + frames, 0.0f);
  for (Voice& v : voices_) {
    if (!v.live) continue;
    const std::vector<float>& d = bank.data[static_cast<std::size_t>(v.s)];
    for (int i = 0; i < frames && v.pos < d.size(); ++i) out[i] += v.gain * d[v.pos++];
    if (v.pos >= d.size()) v.live = false;
  }
  for (int i = 0; i < frames; ++i) out[i] = std::clamp(out[i], -1.0f, 1.0f);
}

int SfxVoices::active() const {
  int c = 0;
  for (const Voice& v : voices_) c += v.live ? 1 : 0;
  return c;
}

}  // namespace urfa
