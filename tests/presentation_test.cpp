#include <cmath>
#include <cstdio>
#include <utility>
#include <initializer_list>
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

  // High-speed forward tracking at common display refresh rates.
  for (float dt : {1.0f / 30.0f, 1.0f / 60.0f, 1.0f / 120.0f}) {
    CameraRig rig;
    CameraInput in{0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    updateCamera(rig, in, dt);
    for (int i = 0; i < 600; ++i) {
      in.z += 35.0f * dt;
      const Vec3 before = rig.eye;
      updateCamera(rig, in, dt);
      CHECK(dist(before, rig.eye) <= kCamMaxSpeed * dt + 0.002f);
      CHECK(std::fabs(in.z - rig.eye.z - 6.5f) < 0.02f);
    }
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
      if (q.kind == HudKind::Button) CHECK(q.w >= 48.0f && q.h >= 48.0f);
      if (q.button == ButtonId::Pause) {
        pause = true;
        CHECK(std::fabs(q.w - 48.0f) < 1e-4f && std::fabs(q.h - 48.0f) < 1e-4f);
      }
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
  // Responsive pause/game-over panel: portrait and landscape layouts keep every touch target inside the panel.
  for (const auto& size : {std::pair<float, float>{360.0f, 640.0f},
                           std::pair<float, float>{540.0f, 960.0f},
                           std::pair<float, float>{960.0f, 540.0f}}) {
    HudState paused{};
    paused.paused = true;
    auto r = layoutHud(paused, size.first, size.second);
    const HudRect* panel = nullptr;
    int buttons = 0;
    for (const auto& q : r) {
      if (q.kind == HudKind::Panel && q.h > 100.0f) panel = &q;
      if (q.kind == HudKind::Button && q.button != ButtonId::Pause) {
        ++buttons;
        CHECK(q.w >= 48.0f && q.h >= 48.0f);
      }
    }
    CHECK(panel != nullptr);
    CHECK(buttons == 3);
    if (panel) {
      for (const auto& q : r) {
        if (q.kind != HudKind::Button || q.button == ButtonId::Pause) continue;
        CHECK(q.x >= panel->x && q.y >= panel->y);
        CHECK(q.x + q.w <= panel->x + panel->w + 1e-3f);
        CHECK(q.y + q.h <= panel->y + panel->h + 1e-3f);
      }
    }

    HudState dead{};
    dead.dead = true;
    r = layoutHud(dead, size.first, size.second);
    buttons = 0;
    panel = nullptr;
    for (const auto& q : r) {
      if (q.kind == HudKind::Panel && q.h > 100.0f) panel = &q;
      if (q.kind == HudKind::Button && q.button != ButtonId::Pause) {
        ++buttons;
        CHECK(q.w >= 48.0f && q.h >= 48.0f);
      }
    }
    CHECK(panel != nullptr);
    CHECK(buttons == 2);
    if (panel) {
      for (const auto& q : r) {
        if (q.kind != HudKind::Button || q.button == ButtonId::Pause) continue;
        CHECK(q.x >= panel->x && q.y >= panel->y);
        CHECK(q.x + q.w <= panel->x + panel->w + 1e-3f);
        CHECK(q.y + q.h <= panel->y + panel->h + 1e-3f);
      }
    }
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

  if (failures == 0) std::printf("OK: kamera ve HUD testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
