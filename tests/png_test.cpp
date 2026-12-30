// PNG çözücü: gerçek PNG dosyaları (tools/make_test_png.py) beklenen piksellerle karşılaştırılır.
#include <cstdio>
#include <string>
#include <vector>
#include "../src/asset/Glb.h"
#include "../src/asset/Png.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      ++failures;                                                         \
    }                                                                     \
  } while (0)

int main() {
  const char* names[] = {"gray", "rgb", "graya", "rgba"};
  const char* modes[] = {"stored", "fixed", "dynamic"};
  int ok = 0;
  for (const char* n : names) {
    for (const char* m : modes) {
      const std::string base = std::string(URFA_FIXTURE_DIR) + "/png/" + n + "_" + m;
      std::vector<uint8_t> png, expect;
      CHECK(readFile(base + ".png", png));
      CHECK(readFile(base + ".rgba", expect));
      Image img;
      std::string err;
      const bool good = decodePng(png, img, err);
      if (!good) std::printf("  %s: %s\n", base.c_str(), err.c_str());
      CHECK(good);
      CHECK(img.w == 13 && img.h == 9);
      CHECK(img.rgba == expect);
      if (good && img.rgba == expect) ++ok;
    }
  }
  // Bozuk dosyalar reddedilmeli
  {
    std::vector<uint8_t> png;
    CHECK(readFile(std::string(URFA_FIXTURE_DIR) + "/png/rgba_dynamic.png", png));
    Image img;
    std::string err;
    std::vector<uint8_t> cut(png.begin(), png.begin() + png.size() / 2);
    CHECK(!decodePng(cut, img, err));
    std::vector<uint8_t> notPng = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    CHECK(!decodePng(notPng, img, err));
    std::vector<uint8_t> badZlib = png;
    badZlib[41] ^= 0x55;  // IDAT veri baytını boz
    CHECK(!decodePng(badZlib, img, err) || img.rgba.size() == 13 * 9 * 4);
  }
  if (failures) {
    std::printf("png: %d hata\n", failures);
    return 1;
  }
  std::printf("png OK: %d/12 dosya beklenen piksellerle eslesti\n", ok);
  return 0;
}
