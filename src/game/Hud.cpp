#include "Hud.h"
#include <algorithm>
#include <cstdio>
#include "../ui/Font.h"

namespace urfa {
namespace {
HudRect rect(float x, float y, float w, float h, HudKind k, ButtonId b = ButtonId::None, float v = 0.0f) {
  return {x, y, w, h, k, b, v};
}
}  // namespace

std::vector<HudRect> layoutHud(const HudState& s, float W, float H) {
  std::vector<HudRect> r;
  // Üst şerit: skor ve altın çubukları, sağda duraklat düğmesi
  r.push_back(rect(8,8,W-16,76,HudKind::Panel));
  r.push_back(rect(16,65,W*0.4f,6,HudKind::BarBg));
  r.push_back(rect(16,65,W*0.4f*std::clamp(s.score/1000.f,0.f,1.f),6,HudKind::BarFill));
  r.push_back(rect(W-57,16,45,50,HudKind::Button,ButtonId::Pause));
  // Yüzme göstergesi (alt)
  if (s.swimming) {
    const float g = std::clamp(s.swimGauge, 0.0f, 1.0f);
    r.push_back(rect(16, H - 40, W - 32, 12, HudKind::BarBg));
    r.push_back(rect(16, H - 40, (W - 32) * g, 12, HudKind::BarFill, ButtonId::None, g));
  }

  // Duraklatma veya ölüm paneli: düğmeler ekran ortasında
  if (s.paused || s.dead) {
    r.push_back(rect(W * 0.1f, H * 0.28f, W * 0.8f, H * 0.46f, HudKind::Panel));
    float y = H * 0.46f;
    if (s.paused) {
      r.push_back(rect(W * 0.2f, y, W * 0.6f, H*.058f, HudKind::Button, ButtonId::Resume));
      y += H*.072f;
    }
    r.push_back(rect(W * 0.2f, y, W * 0.6f, H*.058f, HudKind::Button, ButtonId::Restart));
    y += H*.072f;
    r.push_back(rect(W * 0.2f, y, W * 0.6f, H*.058f, HudKind::Button, ButtonId::Menu));
  }
  return r;
}

ButtonId hitButton(const std::vector<HudRect>& rects, float x, float y) {
  // Son eklenen (en üstteki) düğme öncelikli
  for (auto it = rects.rbegin(); it != rects.rend(); ++it) {
    if (it->kind != HudKind::Button) continue;
    if (x >= it->x && x <= it->x + it->w && y >= it->y && y <= it->y + it->h) return it->button;
  }
  return ButtonId::None;
}

}  // namespace urfa

namespace urfa {

std::vector<HudText> layoutHudText(const HudState& s, float W, float H) {
  std::vector<HudText> t;
  auto add = [&](float x, float y, float sc, const char* fmt, int v) {
    HudText h{};
    h.x = x;
    h.y = y;
    h.scale = sc;
    std::snprintf(h.buf, sizeof(h.buf), fmt, v);
    t.push_back(h);
  };
  auto addFixed = [&](float x, float y, float sc, const char* str) {
    HudText h{};
    h.x = x;
    h.y = y;
    h.scale = sc;
    std::snprintf(h.buf, sizeof(h.buf), "%s", str ? str : "");
    t.push_back(h);
  };
  add(16, 12, 2.5f, "SKOR %d", s.score);
  add(16 + W * 0.45f, 12, 2.5f, "ALTIN %d", s.gold);
  add(16,35,2.0f,"MESAFE %d M",s.distance);
  add(16+W*.45f,35,2.0f,"REKOR %d",s.highScore);
  if(s.shield)addFixed(16,H-112,2.2f,"KALKAN AKTİF");
  if(s.boost)addFixed(W*.55f,H-112,2.2f,"HIZ ARTIŞI");
  addFixed(16, H - 85, 2.0f, s.region ? s.region : "");
  if (s.swimming) addFixed(16, H - 61, 2.0f, "KULAÇ");

  if (s.paused || s.dead) {
    const float sc = 4.0f;
    float y = H * 0.30f;
    const char* title = s.dead ? "OYUN BİTTİ" : "DURAKLATILDI";
    addFixed((W - ui::textWidth(title, sc)) * 0.5f, y, sc, title);
    HudText sc2{};
    sc2.x = W * 0.5f - 60.0f;
    sc2.y = H * 0.36f - 20.0f;
    sc2.scale = 2.5f;
    std::snprintf(sc2.buf, sizeof(sc2.buf), "SKOR %d", s.score);
    t.push_back(sc2);
    HudText rc{};
    rc.x = W * 0.5f - 60.0f;
    rc.y = H * 0.36f + 4.0f;
    rc.scale = 2.0f;
    std::snprintf(rc.buf, sizeof(rc.buf), "REKOR %d", s.highScore);
    t.push_back(rc);
    if(s.dead)add(W*.5f-75.0f,H*.395f,2.1f,"KAZANILAN %d ALTIN",s.gold);
  }
  return t;
}

void RegionBanner::show(const char* name) {
  std::snprintf(name_, sizeof(name_), "%s", name ? name : "");
  timer_ = 2.5f;
}

void RegionBanner::update(float dt) {
  if (timer_ > 0.0f) timer_ = std::max(0.0f, timer_ - dt);
}

float RegionBanner::alpha() const {
  return timer_ >= 0.5f ? 1.0f : timer_ / 0.5f;
}

}  // namespace urfa
