#include <cstdio>
#include "../src/game/FrameLimiter.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                  \
  do {                                                               \
    if (!(cond)) {                                                   \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
      ++failures;                                                    \
    }                                                                \
  } while (0)

int main() {
  // 60 FPS bütçesi ~16.67 ms
  CHECK(targetFpsFor(Quality::Low) == 30);
  CHECK(targetFpsFor(Quality::Medium) == 60);
  CHECK(targetFpsFor(Quality::High) == 60);

  // Kare hiç harcanmadıysa bekleme bütçenin tamamı (16 ms, tam taşmadan)
  CHECK(frameDelayMs(0, 60) == 16);
  // Kare bütçeyi aşmışsa bekleme yok
  CHECK(frameDelayMs(20000000ull, 60) == 0);
  CHECK(frameDelayMs(16666667ull, 60) == 0);
  // Yarım bütçe harcanmışsa kalan ~8 ms
  CHECK(frameDelayMs(8000000ull, 60) == 8);
  // 30 FPS: bütçe 33 ms
  CHECK(frameDelayMs(0, 30) == 33);
  // Geçersiz hedef: bekleme yok (sıfıra bölme olmaz)
  CHECK(frameDelayMs(0, 0) == 0);
  CHECK(frameDelayMs(0, -5) == 0);

  if (failures == 0) std::printf("OK: kare sınırlayıcı testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
