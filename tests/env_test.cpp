#include <cmath>
#include <cstdio>
#include <vector>
#include "../src/asset/Glb.h"
#include "../src/world/EnvProps.h"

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
  // 1) Çevre GLB dosyaları yüklenir ve makul üçgen sayısına sahiptir.
  for (int k = 0; k < kEnvPropCount; ++k) {
    const std::string path = std::string(URFA_ASSET_DIR) + "/" + envPropPath(static_cast<EnvProp>(k));
    std::vector<uint8_t> bytes;
    CHECK(readFile(path, bytes));
    EnvModel m;
    std::string err;
    CHECK(buildEnvModel(bytes, m, err));
    CHECK(m.ok);
    CHECK(m.tris.size() >= 20 && m.tris.size() <= 600);
    CHECK(m.colors.size() == m.tris.size() && m.surfaces.size() == m.tris.size());
    for (const SkinnedTri& t : m.tris)
      for (int v = 0; v < 3; ++v)
        CHECK(std::isfinite(t.p[v].x) && std::isfinite(t.p[v].y) && std::isfinite(t.p[v].z));
  }

  // 2) Bozuk GLB reddedilir; model yerleştirilmez.
  {
    EnvModel m;
    std::string err;
    const std::vector<uint8_t> junk = {'n', 'o', 'p', 'e', 0, 0, 0, 0, 0, 0, 0, 0};
    CHECK(!buildEnvModel(junk, m, err));
    CHECK(!m.ok);
  }

  // 3) Yerleşim kuralları: 0..299 chunk aralığında.
  size_t total = 0;
  for (int c = 0; c < 300; ++c) {
    std::vector<EnvPlacement> ps;
    placeEnvProps(c, ps);
    CHECK(ps.size() <= 4);
    total += ps.size();
    if (regionOf(c) == Region::Balikligol) CHECK(ps.empty());
    const bool landmark = c % 2 == 0 && (regionOf(c) == Region::Carsi || regionOf(c) == Region::Kale ||
                                         regionOf(c) == Region::Harran);
    if (landmark) CHECK(ps.empty());
    for (const EnvPlacement& p : ps) {
      CHECK(std::fabs(p.pos.x) >= 10.4f && std::fabs(p.pos.x) <= 12.1f);  // sokak ve landmark dışında
      CHECK(p.pos.y == kEnvGroundY);
      CHECK(p.pos.z >= c * kChunkLen && p.pos.z < (c + 1) * kChunkLen);
      CHECK(std::isfinite(p.yaw));
      CHECK(static_cast<int>(p.prop) < kEnvPropCount);
    }
    // Deterministik: aynı chunk aynı sonucu verir.
    std::vector<EnvPlacement> again;
    placeEnvProps(c, again);
    CHECK(again.size() == ps.size());
    for (size_t k = 0; k < ps.size() && k < again.size(); ++k)
      CHECK(again[k].pos.x == ps[k].pos.x && again[k].pos.z == ps[k].pos.z && again[k].prop == ps[k].prop);
  }
  CHECK(total > 100);  // yeterince yerleşim var

  // 4) Sonsuz yol: her chunk iki şerit sınırında kesikli boya taşır (8 Trim kutusu, lod 0 ve 1).
  for (int c = -2; c < 200; ++c) {
    for (int lod = 0; lod <= 1; ++lod) {
      std::vector<Prim> prims;
      buildChunk(c, prims, lod);
      int marks = 0;
      for (const Prim& p : prims)
        if (p.mat == Material::Trim && p.shape == Shape::Box && std::fabs(std::fabs(p.center.x) - 1.1f) < 1e-4f)
          ++marks;
      CHECK(marks == 8);
    }
  }

  if (failures) {
    std::printf("env: %d hata\n", failures);
    return 1;
  }
  std::printf("env OK: %zu yerlesim (0..299 chunk), %d model\n", total, kEnvPropCount);
  return 0;
}
