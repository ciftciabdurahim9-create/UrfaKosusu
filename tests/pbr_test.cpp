#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <cstdio>
#include "../src/render/Pbr.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      ++failures;                                                         \
    }                                                                     \
  } while (0)

static bool inUnit(Color c) {
  return c.r >= 0 && c.r <= 1 && c.g >= 0 && c.g <= 1 && c.b >= 0 && c.b <= 1 &&
         std::isfinite(c.r) && std::isfinite(c.g) && std::isfinite(c.b);
}

int main() {
  const Light L = defaultLight();
  const Vec3 up{0, 1, 0};
  const Color env{0.98f, 0.76f, 0.50f};
  const Color white{0.8f, 0.8f, 0.8f};

  // Işık yönü birim ve yukarıda
  CHECK(std::fabs(dot(L.dir, L.dir) - 1.0f) < 1e-4f && L.dir.y > 0.5f);

  // GGX: düşük pürüzlülükte tepe daha yüksek
  CHECK(ggxDistribution(1.0f, 0.1f) > ggxDistribution(1.0f, 0.9f));
  // Fresnel: eğik açıda daha yansıtıcı
  CHECK(fresnelSchlick(0.1f, 0.04f) > fresnelSchlick(1.0f, 0.04f));
  CHECK(std::fabs(fresnelSchlick(1.0f, 0.04f) - 0.04f) < 1e-5f);

  // Çıktı her zaman [0,1] ve sonlu
  for (Material m : {Material::Stone, Material::Wood, Material::Cloth, Material::Copper,
                     Material::Water, Material::Gold, Material::Ground}) {
    for (float ndl : {-1.0f, 0.0f, 0.5f, 1.0f}) {
      Vec3 n = normalize(Vec3{ndl * 0.3f, std::sqrt(std::max(0.0f, 1 - ndl * ndl * 0.09f)), 0.0f});
      CHECK(inUnit(shadePbr(pbrOf(m), white, n, up, L, 1.0f, env)));
    }
  }

  // Metalik yüzey difüz rengi bastırır: bakır, aynı albedo ile taştan farklı
  {
    const Color stone = shadePbr({0.0f, 0.9f, false}, white, up, up, L, 1.0f, Color{0, 0, 0});
    const Color metal = shadePbr({1.0f, 0.9f, false}, white, up, up, L, 1.0f, Color{0, 0, 0});
    CHECK(stone.r > metal.r);
  }
  // Kaba yüzey parlak noktayı yaymalı: düz yüzeyin en parlak yansıması daha keskin
  // Tepede (ndh=1) pürüzsüz yüzey daha parlak; tepeden uzakta kaba yüzey daha geniş yayılır
  CHECK(ggxDistribution(1.0f, 0.05f) > ggxDistribution(1.0f, 0.9f));
  CHECK(ggxDistribution(0.9f, 0.05f) < ggxDistribution(0.9f, 0.9f));
  // Ortam kapanması: zemine yakın (ao küçük) daha karanlık
  {
    const Color top = shadePbr(pbrOf(Material::Stone), white, up, up, L, aoFromHeight(2.0f), Color{0, 0, 0});
    const Color bottom = shadePbr(pbrOf(Material::Stone), white, up, up, L, aoFromHeight(0.0f), Color{0, 0, 0});
    CHECK(bottom.r < top.r);
    CHECK(aoFromHeight(0.0f) >= 0.55f - 1e-5f && aoFromHeight(5.0f) <= 1.0f + 1e-5f);
  }
  // Su: gökyüzü yansıması eğik bakışta belirgin; env yoksa yansıma yok
  {
    const PbrSurface w = pbrOf(Material::Water);
    const Vec3 grazing = normalize(Vec3{0.98f, 0.05f, 0.0f});
    const Color dark{0.05f, 0.1f, 0.15f};
    const Color withEnv = shadePbr(w, dark, up, grazing, L, 1.0f, env);
    const Color noEnv = shadePbr(w, dark, up, grazing, L, 1.0f, Color{0, 0, 0});
    CHECK(withEnv.r > noEnv.r);
    const Color normalView = shadePbr(w, dark, up, up, L, 1.0f, env);
    const Color grazView = shadePbr(w, dark, up, grazing, L, 1.0f, env);
    CHECK(grazView.r > normalView.r);
  }
  // Yarımküre ortam: üst yüz gökyüzü (mavi), alt yüz zemin (sıcak) tonu alır
  {
    Light amb = L;
    amb.sun = {0, 0, 0};
    amb.ambient = {0.39f, 0.43f, 0.49f};
    amb.bounce = {0.30f, 0.22f, 0.15f};
    const PbrSurface s = pbrOf(Material::Stone);
    const Color top = shadePbr(s, white, up, up, amb, 1.0f, Color{0, 0, 0});
    const Color under = shadePbr(s, white, Vec3{0, -1, 0}, up, amb, 1.0f, Color{0, 0, 0});
    CHECK(top.b > under.b);
    CHECK(under.r > under.b);
  }

  // Materyal tablosu: sınıf özellikleri
  CHECK(pbrOf(Material::Water).roughness < pbrOf(Material::Stone).roughness);
  CHECK(pbrOf(Material::Water).water && !pbrOf(Material::Stone).water);
  CHECK(pbrOf(Material::Copper).metallic == 1.0f);
  CHECK(pbrOf(Material::Cloth).roughness > 0.8f);
  CHECK(pbrOf(Material::Wood).roughness < pbrOf(Material::Cloth).roughness);
  for (int i = 0; i <= static_cast<int>(Material::Copper); ++i) {
    const PbrSurface s = pbrOf(static_cast<Material>(i));
    CHECK(s.metallic >= 0.0f && s.metallic <= 1.0f);
    CHECK(s.roughness >= 0.0f && s.roughness <= 1.0f);
  }

  if (failures == 0) std::printf("OK: PBR testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
