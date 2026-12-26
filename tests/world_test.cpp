#include <cmath>
#include <cstdio>
#include <vector>
#include "../src/world/UrfaWorld.h"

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
  CHECK(chunkAt(0.0f) == 0);
  CHECK(chunkAt(23.9f) == 0);
  CHECK(chunkAt(24.0f) == 1);

  size_t maxCount = 0;
  for (int i = -1; i <= 20; ++i) {
    std::vector<Prim> a, b;
    buildChunk(i, a);
    buildChunk(i, b);
    CHECK(a.size() >= 20 && a.size() <= 120);  // mobil bütçe
    if (a.size() > maxCount) maxCount = a.size();

    // Deterministik çıktı
    CHECK(a.size() == b.size());
    bool same = a.size() == b.size();
    for (size_t k = 0; same && k < a.size(); ++k)
      if (a[k].center.z != b[k].center.z || a[k].mat != b[k].mat) same = false;
    CHECK(same);

    // Chunk sınırları ve yatay alan
    const float z0 = static_cast<float>(i) * kChunkLen;
    for (const auto& p : a) {
      CHECK(p.center.z >= z0 - 0.5f && p.center.z <= z0 + kChunkLen + 0.5f);
      CHECK(std::fabs(p.center.x) <= 13.0f);
      CHECK(p.half.x > 0 && p.half.y > 0 && p.half.z > 0);
    }
  }
  CHECK(maxCount > 0);

  // Balıklı havuz çift parçalarda var, tek parçalarda yok
  {
    std::vector<Prim> odd, even;
    buildChunk(1, odd);
    buildChunk(2, even);
    bool oddWater = false, evenWater = false;
    for (const auto& p : odd) if (p.mat == Material::Water) oddWater = true;
    for (const auto& p : even) if (p.mat == Material::Water) evenWater = true;
    CHECK(oddWater);
    CHECK(!evenWater);
  }

  // Kemerli geçit üç parçada bir (0 indeksinde üst kemer yüksekliği)
  {
    std::vector<Prim> c0;
    buildChunk(0, c0);
    bool arch = false;
    for (const auto& p : c0) if (p.center.y > 3.0f && p.mat == Material::Stone) arch = true;
    CHECK(arch);
  }

  // LOD: uzak parça daha az kutu
  for (int i : {0, 1}) {
    std::vector<Prim> full, far;
    buildChunk(i, full, 0);
    buildChunk(i, far, 1);
    CHECK(far.size() < full.size());
    CHECK(far.size() >= 10);
  }

  // Balıklar havuz sınırları içinde ve yalnızca havuzlu parçalarda
  for (float t = 0.0f; t < 20.0f; t += 0.7f) {
    std::vector<Prim> fish;
    buildPoolFish(1, t, fish);
    CHECK(fish.size() == 3);
    for (const auto& f : fish) {
      CHECK(f.mat == Material::Fish);
      CHECK(f.center.x > -12.6f && f.center.x < -6.6f);
      CHECK(f.center.z > kChunkLen + 1.0f && f.center.z < 2 * kChunkLen - 1.0f);
    }
    std::vector<Prim> none;
    buildPoolFish(2, t, none);
    CHECK(none.empty());
  }

  if (failures == 0) std::printf("OK: dunya testleri gecti (en fazla %zu kutu/parca)\n", maxCount);
  return failures == 0 ? 0 : 1;
}
