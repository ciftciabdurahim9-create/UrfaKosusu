#include <cmath>
#include <cstdio>
#include <string>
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
    CHECK(a.size() >= 10 && a.size() <= 180);  // mobil bütçe; özel cepheler farklı sayıda prim üretir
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
    CHECK(fish.size() == 9);
    for (const auto& f : fish) {
      CHECK(f.mat == Material::Fish);
      CHECK(f.center.x > -12.6f && f.center.x < -6.6f);
      CHECK(f.center.z > kChunkLen + 1.0f && f.center.z < 2 * kChunkLen - 1.0f);
    }
    std::vector<Prim> none;
    buildPoolFish(2, t, none);
    CHECK(none.empty());
  }

  // Bölge seçimi: 6 chunk'lık dilimler, 9 bölge sırayla, negatifler Balıklıgöl
  CHECK(regionOf(-3) == Region::Balikligol);
  CHECK(regionOf(0) == Region::Balikligol && regionOf(5) == Region::Balikligol);
  CHECK(regionOf(6) == Region::Carsi && regionOf(11) == Region::Carsi);
  CHECK(regionOf(12) == Region::Kale);
  CHECK(regionOf(48) == Region::Kizilkoyun && regionOf(53) == Region::Kizilkoyun);
  CHECK(regionOf(54) == Region::Balikligol);  // tur tamamlanır
  for (int r = 0; r < kRegionCount; ++r)
    CHECK(std::string(regionName(static_cast<Region>(r))).size() > 0);

  // Her bölge: sayı bütçesi, sınırlar, deterministik çıktı
  for (int i = 0; i <= 60; ++i) {
    std::vector<Prim> a, b;
    buildChunk(i, a, 0);
    buildChunk(i, b, 0);
    CHECK(a.size() >= 10 && a.size() <= 180);
    CHECK(a.size() == b.size());
    const float z0 = static_cast<float>(i) * kChunkLen;
    for (size_t k = 0; k < a.size() && k < b.size(); ++k) {
      CHECK(a[k].center.z == b[k].center.z && a[k].mat == b[k].mat);
      CHECK(std::fabs(a[k].center.x) <= 13.0f);
      CHECK(a[k].center.z >= z0 - 0.5f && a[k].center.z <= z0 + kChunkLen + 0.5f);
    }
  }

  // Bölgelere özgü malzemeler
  auto hasMat = [](const std::vector<Prim>& v, Material m) {
    for (const auto& p : v) if (p.mat == m) return true;
    return false;
  };
  {
    std::vector<Prim> c, k, g, h, hf, bk, kz;
    buildChunk(6, c);    // Çarşı
    buildChunk(13, k);   // Kale
    buildChunk(18, g);   // Göbeklitepe (14..17 değil; 18 = 3. bölge başı)
    buildChunk(24, h);   // Harran
    buildChunk(30, hf);  // Halfeti
    buildChunk(42, bk);  // Bakırcılar
    buildChunk(48, kz);  // Kızılkoyun
    CHECK(hasMat(c, Material::Cloth));
    CHECK(hasMat(k, Material::Basalt));
    CHECK(!hasMat(g, Material::Water));
    CHECK(hasMat(h, Material::Adobe));
    CHECK(hasMat(hf, Material::Water));
    CHECK(hasMat(bk, Material::Copper));
    CHECK(hasMat(kz, Material::StoneDark));
  }

  // Bina çeşitliliği: aynı bölgede farklı ev yükseklikleri
  {
    std::vector<Prim> c;
    buildChunk(13, c);
    std::vector<float> tops;
    for (const auto& p : c)
      if (p.mat == Material::Basalt && p.half.y > 1.0f) tops.push_back(p.half.y);
    bool varied = false;
    for (size_t a = 1; a < tops.size(); ++a)
      if (std::fabs(tops[a] - tops[0]) > 0.05f) varied = true;
    CHECK(varied);
  }

  // Balıklıgöl dışında havuz balığı yok
  {
    std::vector<Prim> f;
    buildPoolFish(7, 1.0f, f);
    CHECK(f.empty());
  }

  // Su dalgası: sınırlı genlik, zamanla değişir, yalnız Balıklıgöl havuz parçalarında
  for (float t = 0.0f; t < 10.0f; t += 0.37f)
    for (float x = -12.0f; x <= -7.0f; x += 0.9f)
      for (float z = 24.0f; z <= 48.0f; z += 1.7f)
        CHECK(std::fabs(poolWaveHeight(x, z, t)) <= 0.04f);
  {
    std::vector<Prim> w0, w1, none;
    buildPoolWaves(1, 0.0f, w0);
    buildPoolWaves(1, 1.3f, w1);
    buildPoolWaves(2, 0.0f, none);
    CHECK(w0.size() == 24 && w1.size() == 24);
    CHECK(none.empty());
    bool moved = false;
    for (size_t k = 0; k < w0.size(); ++k)
      if (std::fabs(w0[k].center.y - w1[k].center.y) > 1e-4f) moved = true;
    CHECK(moved);
    for (const auto& p : w0) CHECK(p.mat == Material::Water);
  }
  // Balık kuyrukları: üç parça, havuz içinde
  {
    std::vector<Prim> tails;
    buildPoolFishTails(1, 2.0f, tails);
    CHECK(tails.size() == 3);
    std::vector<Prim> none;
    buildPoolFishTails(0, 2.0f, none);
    CHECK(none.empty());
  }
  // Every ramp/deck is traced at 10 cm intervals against physics in every region.
  // Gap contains no walkable roof mesh, and LOD cannot remove support.
  CHECK(isRoofChunk(6) && isRoofChunk(7) && isRoofChunk(8) && isRoofChunk(9));
  CHECK(!isRoofChunk(5) && !isRoofChunk(10));
  for(int i=0;i<108;++i) if(isRoofChunk(i)) {
    for(int lod=0;lod<2;++lod) {
      std::vector<Prim> c;
      buildChunk(i,c,lod);
      for(int n=1;n<240;++n) {
        const float z=i*kChunkLen+n*0.1f+0.025f;
        int deck=0;
        for(const auto& p:c) {
          if(p.half.x<3.5f || std::fabs(p.half.y-0.15f)>0.001f ||
              std::fabs(p.center.x)>0.001f || z<p.center.z-p.half.z || z>=p.center.z+p.half.z) continue;
          ++deck;
          const float top=p.center.y+p.half.y+p.rise*(z-p.center.z)/(2*p.half.z);
          CHECK(std::fabs(top-roofSurfaceAt(z))<0.001f);
        }
        CHECK(deck==(isRoofGapAt(z)?0:1));
      }
    }
    const float edge=(i+1)*kChunkLen;
    CHECK(std::fabs(roofSurfaceAt(edge)-roofSurfaceAt(edge-0.001f))<0.002f);
  }

  if (failures == 0) std::printf("OK: dunya testleri gecti (en fazla %zu kutu/parca)\n", maxCount);
  return failures == 0 ? 0 : 1;
}
