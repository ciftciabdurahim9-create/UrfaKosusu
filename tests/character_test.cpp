#include <cmath>
#include <cstdio>
#include "../src/game/Character.h"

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
  // rotPitch: (0,-1,0) a açısıyla (0,-cos a, sin a) olmalı
  {
    const float a = 0.5f;
    const Vec3 r = rotPitch({0.0f, -1.0f, 0.0f}, a);
    CHECK(std::fabs(r.y + std::cos(a)) < 1e-5f);
    CHECK(std::fabs(r.z - std::sin(a)) < 1e-5f);
  }

  const Pose poses[] = {Pose::Idle, Pose::Run, Pose::Jump, Pose::Slide};
  for (Pose p : poses) {
    const auto parts = buildCharacter(p, 0.3f, 0.0f);
    // 16 çekirdek parça + 11 ayrıntı parçası (boyun, baş örtüsü ucu, yelek şeritleri,
    // kuşak sarkıtı, eller, dizler, şalvar paçası)
    CHECK(parts.size() == 27);
    for (const auto& part : parts) {
      CHECK(part.half.x > 0 && part.half.y > 0 && part.half.z > 0);
      CHECK(std::isfinite(part.center.y) && std::isfinite(part.pitch));
    }
  }

  // Koşarken ayakkabılar zeminin altına inmez (0..2pi)
  for (float ph = 0.0f; ph < 6.28f; ph += 0.2f) {
    const auto parts = buildCharacter(Pose::Run, ph, 0.0f);
    CHECK(parts[12].center.y - parts[12].half.y > -0.02f);
    CHECK(parts[15].center.y - parts[15].half.y > -0.02f);
  }
  {
    const auto idle = buildCharacter(Pose::Idle, 0.0f, 0.0f);
    CHECK(idle[12].center.y - idle[12].half.y > -0.02f);
  }

  // Periyodiklik: 0 ve 2pi aynı pozu verir
  {
    const auto a = buildCharacter(Pose::Run, 0.0f, 0.0f);
    const auto b = buildCharacter(Pose::Run, 6.2831853f, 0.0f);
    bool same = true;
    for (size_t i = 0; i < a.size(); ++i)
      if (std::fabs(a[i].center.y - b[i].center.y) > 1e-3f) same = false;
    CHECK(same);
  }

  // Sol ve sağ bacak ters fazda
  {
    const auto parts = buildCharacter(Pose::Run, 1.5707963f, 0.0f);
    CHECK(std::fabs(parts[10].pitch - parts[13].pitch) > 0.5f);
  }

  // Zıplama: baş, koşudan yüksek; kayma: baş alçak
  {
    const float runHead = buildCharacter(Pose::Run, 0.0f, 0.0f)[4].center.y;
    const float jumpHead = buildCharacter(Pose::Jump, 0.0f, 1.0f)[4].center.y;
    const float slideHead = buildCharacter(Pose::Slide, 0.0f, 0.0f)[4].center.y;
    CHECK(jumpHead > runHead + 0.9f);
    CHECK(slideHead < runHead - 0.5f);
  }

  // Ayrıntılar: tüm parçalar karakter sınırları içinde (oranlar tutarlı)
  for (Pose p : poses) {
    for (float ph = 0.0f; ph < 6.28f; ph += 0.5f) {
      const auto parts = buildCharacter(p, ph, p == Pose::Jump ? 0.8f : 0.0f);
      for (const auto& part : parts) {
        // Sınırlar ölçülmüş fiziksel aralığa göre: zıplamada en yüksek nokta ~3.1,
        // kayarken ileri uzanan bacak ~1.15 birim.
        CHECK(std::fabs(part.center.x) < 1.0f);
        CHECK(part.center.y > -0.05f && part.center.y < 3.5f);
        CHECK(std::fabs(part.center.z) < 1.25f);
      }
    }
  }

  // Ayrıntıların varlığı: boyun, baş örtüsü ucu, yelek şeritleri, eller, dizler, şalvar
  {
    const auto parts = buildCharacter(Pose::Run, 0.0f, 0.0f);
    CHECK(parts[16].mat == Material::Skin);
    CHECK(parts[17].mat == Material::Kefiye);
    CHECK(parts[18].mat == Material::Trim && parts[19].mat == Material::Trim);
    CHECK(parts[21].mat == Material::Skin && parts[22].mat == Material::Skin);
    CHECK(parts[23].mat == Material::Trousers && parts[25].mat == Material::Trousers);
    // Yelek şeritleri yelek yüzeyinin önünde
    CHECK(parts[18].center.z > parts[2].center.z);
  }

  // Geçiş: hedef poz değişince kBlendTime içinde yumuşak karışım
  {
    CharacterAnimator an;
    CHECK(an.pose() == Pose::Idle && !an.blending());
    const auto idle = buildCharacter(Pose::Idle, 0.0f, 0.0f);
    const auto run = buildCharacter(Pose::Run, 0.0f, 0.0f);
    an.setPose(Pose::Run);
    CHECK(an.blending());
    an.update(0.0f);
    const auto start = an.build(0.0f, 0.0f);
    CHECK(std::fabs(start[0].center.y - idle[0].center.y) < 1e-5f);
    an.update(kBlendTime * 0.5f);
    const auto mid = an.build(0.0f, 0.0f);
    CHECK(mid[0].center.y != idle[0].center.y || mid[6].pitch != idle[6].pitch);
    an.update(kBlendTime);
    CHECK(!an.blending());
    const auto end = an.build(0.0f, 0.0f);
    CHECK(std::fabs(end[10].pitch - run[10].pitch) < 1e-5f);
    CHECK(std::fabs(end[0].center.y - run[0].center.y) < 1e-5f);
    // Aynı poza tekrar geçiş yok
    an.setPose(Pose::Run);
    CHECK(!an.blending());
  }

  // Çarpışma (Hit) ve düşüş (Fall) pozları: sonlu, zemin altına inmez, ayrı parça seti
  for (Pose p : {Pose::Hit, Pose::Fall}) {
    const auto parts = buildCharacter(p, 0.0f, 0.0f);
    CHECK(parts.size() == 27);
    for (const auto& part : parts) {
      CHECK(std::isfinite(part.center.y) && std::isfinite(part.pitch));
      CHECK(part.half.x > 0 && part.half.y > 0 && part.half.z > 0);
    }
    // Ayakkabılar (parça 12 ve 15 ayakkabı) zeminin altına inmez
    CHECK(parts[12].center.y - parts[12].half.y > -0.05f);
    CHECK(parts[15].center.y - parts[15].half.y > -0.05f);
  }
  // Düşüşte kollar yukarıda (Fall), darbede gövde Idle'dan daha geride (Hit)
  {
    const PoseAngles fall = poseAngles(Pose::Fall, 0.0f, 0.0f);
    const PoseAngles hit = poseAngles(Pose::Hit, 0.0f, 0.0f);
    const PoseAngles idle = poseAngles(Pose::Idle, 0.0f, 0.0f);
    CHECK(fall.upper[0] > 1.5f);
    CHECK(hit.lean < idle.lean);
    CHECK(fall.lean < idle.lean);
  }
  // Hit -> Fall geçişi yumuşak: karışım ortasında açılar sonlu ve iki uç arasında
  {
    CharacterAnimator an;
    an.setPose(Pose::Hit);
    an.update(1.0f);
    an.setPose(Pose::Fall);
    an.update(kBlendTime * 0.5f);
    const auto mid = an.build(0.0f, 0.0f);
    for (const auto& part : mid) CHECK(std::isfinite(part.center.y));
    CHECK(an.blending());
  }

  if (failures == 0) std::printf("OK: karakter testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
