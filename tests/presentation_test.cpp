#include <cmath>
#include <cstdio>
#include "../src/game/Camera.h"
#include "../src/game/Hud.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      ++failures;                                                         \
    }                                                                     \
  } while (0)

static float dist(Vec3 a, Vec3 b) {
  return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

int main() {
  // ---- Kamera ----
  {
    CameraRig rig;
    CameraInput in{0.0f, 0.0f, 10.0f, 0.0f, 0.0f};
    updateCamera(rig, in, 0.016f);
    CHECK(rig.ready);
    CHECK(rig.eye.z < in.z);                 // oyuncunun arkasında
    CHECK(rig.target.z > in.z);              // ileriye bakar
    CHECK(rig.eye.y > 2.0f && rig.eye.y < 5.0f);
  }
  // Kare başına hareket sınırı: sıçrama yok (zıplama/iniş dahil)
  {
    CameraRig rig;
    CameraInput a{0.0f, 0.0f, 10.0f, 0.0f, 0.0f};
    updateCamera(rig, a, 0.016f);
    CameraInput b{0.0f, 4.5f, 10.5f, 0.0f, 1.0f};  // çatıya çıkış
    for (int i = 0; i < 200; ++i) {
      const Vec3 before = rig.eye;
      updateCamera(rig, b, 0.016f);
      CHECK(dist(before, rig.eye) <= kCamMaxSpeed * 0.016f + 1e-4f);
    }
  }
  // Yakınsama: sabit girdide kamera hedefe oturur
  {
    CameraRig rig;
    CameraInput in{1.0f, 0.0f, 50.0f, 0.0f, 0.0f};
    updateCamera(rig, in, 0.016f);
    CameraInput moved{1.0f, 0.0f, 60.0f, 0.0f, 0.0f};
    for (int i = 0; i < 600; ++i) updateCamera(rig, moved, 0.016f);
    CHECK(std::fabs(rig.eye.z - (60.0f - 6.5f)) < 0.05f);
  }
  // Yüzmede kamera alçalır ve yakınlaşır
  {
    CameraRig run, swim;
    CameraInput r{0.0f, 0.0f, 10.0f, 0.0f, 0.0f}, s{0.0f, 0.0f, 10.0f, 1.0f, 0.0f};
    updateCamera(run, r, 0.016f);
    updateCamera(swim, s, 0.016f);
    for (int i = 0; i < 600; ++i) { updateCamera(run, r, 0.016f); updateCamera(swim, s, 0.016f); }
    CHECK(swim.eye.y < run.eye.y);
    CHECK(swim.eye.z > run.eye.z);  // daha yakın
  }
  // Çatıda kamera yükselir ve daha uzağa bakar
  {
    CameraRig ground, roof;
    CameraInput g{0.0f, 0.0f, 10.0f, 0.0f, 0.0f}, c{0.0f, 4.5f, 10.0f, 0.0f, 1.0f};
    updateCamera(ground, g, 0.016f);
    updateCamera(roof, c, 0.016f);
    for (int i = 0; i < 600; ++i) { updateCamera(ground, g, 0.016f); updateCamera(roof, c, 0.016f); }
    CHECK(roof.eye.y > ground.eye.y);
    CHECK(roof.target.z - 10.0f > ground.target.z - 10.0f);
  }
  // Çatı karışımı kademeli (ani değil)
  {
    CameraRig rig;
    CameraInput g{0.0f, 0.0f, 10.0f, 0.0f, 0.0f};
    updateCamera(rig, g, 0.016f);
    CameraInput c{0.0f, 0.0f, 10.0f, 0.0f, 1.0f};
    updateCamera(rig, c, 0.016f);
    CHECK(rig.roof > 0.0f && rig.roof < 0.2f);
  }

  // ---- HUD ----
  {
    HudState s{};
    s.score = 500;
    s.gold = 3;
    s.isot = 1;
    auto r = layoutHud(s, 540.0f, 960.0f);
    CHECK(!r.empty());
    bool pause = false;
    for (const auto& q : r) {
      CHECK(q.x >= 0 && q.y >= 0 && q.x + q.w <= 540.0f + 1e-3f && q.y + q.h <= 960.0f + 1e-3f);
      if (q.button == ButtonId::Pause) pause = true;
    }
    CHECK(pause);
    // Skor çubuğu oransal doldurulur
    for (const auto& q : r) if (q.kind == HudKind::BarFill && q.y == 40) CHECK(std::fabs(q.value - 0.5f) < 1e-4f);
    // Yüzme göstergesi yalnız suda
    int gauges = 0;
    for (const auto& q : r) if (q.y > 900.0f) ++gauges;
    CHECK(gauges == 0);
    s.swimming = true;
    s.swimGauge = 0.25f;
    r = layoutHud(s, 540.0f, 960.0f);
    gauges = 0;
    for (const auto& q : r) if (q.kind == HudKind::BarFill && q.y > 900.0f) { ++gauges; CHECK(std::fabs(q.value - 0.25f) < 1e-4f); }
    CHECK(gauges == 1);
  }
  // Duraklatma paneli: devam ve yeniden başla düğmeleri; hit testi
  {
    HudState s{};
    s.paused = true;
    auto r = layoutHud(s, 540.0f, 960.0f);
    int resume = 0, restart = 0;
    for (const auto& q : r) {
      if (q.button == ButtonId::Resume) ++resume;
      if (q.button == ButtonId::Restart) ++restart;
    }
    CHECK(resume == 1 && restart == 1);
    // Devam düğmesinin merkezine dokunma
    for (const auto& q : r)
      if (q.button == ButtonId::Resume)
        CHECK(hitButton(r, q.x + q.w * 0.5f, q.y + q.h * 0.5f) == ButtonId::Resume);
    CHECK(hitButton(r, 2.0f, 2.0f) == ButtonId::None);
  }
  // Ölüm: devam düğmesi yok, yeniden başla var
  {
    HudState s{};
    s.dead = true;
    auto r = layoutHud(s, 540.0f, 960.0f);
    int resume = 0, restart = 0;
    for (const auto& q : r) {
      if (q.button == ButtonId::Resume) ++resume;
      if (q.button == ButtonId::Restart) ++restart;
    }
    CHECK(resume == 0 && restart == 1);
  }
  // Duraklat düğmesine dokunma
  {
    HudState s{};
    auto r = layoutHud(s, 540.0f, 960.0f);
    for (const auto& q : r)
      if (q.button == ButtonId::Pause)
        CHECK(hitButton(r, q.x + 2.0f, q.y + 2.0f) == ButtonId::Pause);
  }

  // Kamera: çarpışma sarsıntısı söner; ölüm geri çekilmesi; minimum mesafe korunur
  {
    CameraRig rig;
    CameraInput calm{0.0f, 0.0f, 20.0f, 0.0f, 0.0f};
    updateCamera(rig, calm, 0.016f);
    const Vec3 base = rig.eye;
    CameraInput hit{0.0f, 0.0f, 20.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    updateCamera(rig, hit, 0.016f);
    CHECK(rig.impactAmt > 0.9f);
    // 1 sn sonra sarsıntı tamamen sönmüş olmalı
    for (int i = 0; i < 60; ++i) updateCamera(rig, calm, 0.016f);
    CHECK(rig.impactAmt < 1e-4f);
    CHECK(std::fabs(rig.eye.x - base.x) < 0.2f);
  }
  {
    CameraRig rig;
    CameraInput run{0.0f, 0.0f, 20.0f, 0.0f, 0.0f};
    updateCamera(rig, run, 0.016f);
    const float before = rig.eye.z;
    CameraInput dead{0.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    for (int i = 0; i < 240; ++i) updateCamera(rig, dead, 0.016f);
    CHECK(rig.deadMix > 0.9f);
    CHECK(rig.eye.z < before - 1.5f);  // geriye çekildi
  }
  // Minimum mesafe: zıplama, su, çatı ve ani şerit değişimlerinde karakter içine girilmez
  {
    CameraRig rig;
    bool safe = true;
    for (int i = 0; i < 900; ++i) {
      const float f = static_cast<float>(i);
      CameraInput in{std::sin(f * 0.05f) * 2.0f, 4.5f * (std::sin(f * 0.02f) > 0.0f ? 1.0f : 0.0f),
                     f * 0.3f, std::sin(f * 0.01f) > 0.5f ? 1.0f : 0.0f,
                     std::sin(f * 0.013f) > 0.0f ? 1.0f : 0.0f};
      updateCamera(rig, in, 0.016f);
      const Vec3 anchor{in.x, in.y + 1.0f, in.z};
      const Vec3 d = rig.eye - anchor;
      if (std::sqrt(dot(d, d)) < kCamMinDist - 0.01f) safe = false;
    }
    CHECK(safe);
  }

  if (failures == 0) std::printf("OK: kamera ve HUD testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
