#include "Hud.h"
#include <algorithm>
#include <cstdio>
#include "../ui/Font.h"

namespace urfa {
namespace {
HudRect rect(float x, float y, float w, float h, HudKind k, ButtonId b = ButtonId::None, float v = 0.0f) {
  return {x, y, w, h, k, b, v};
}

struct PausePanelLayout {
  float x, y, w, h;
  float buttonX, buttonW, buttonTop, buttonH, gap;
};

PausePanelLayout pausePanelLayout(float W, float H, int buttonCount) {
  const float buttonH = std::clamp(H * 0.0583f, 48.0f, 56.0f);
  const float gap = std::clamp(H * 0.0167f, 8.0f, 14.0f);
  const float buttonTopInset = 88.0f;
  const float contentH = buttonCount * buttonH + (buttonCount - 1) * gap;
  const float panelH = buttonTopInset + contentH + 20.0f;
  const float panelY = std::max(8.0f, (H - panelH) * 0.5f);
  return {W * 0.10f, panelY, W * 0.80f, panelH,
          W * 0.18f, W * 0.64f, panelY + buttonTopInset, buttonH, gap};
}
}  // namespace

std::vector<HudRect> layoutHud(const HudState& s, float W, float H) {
  std::vector<HudRect> r;
  // Üst şerit: skor ve kaynaklar; duraklatma düğmesi geniş dokunma alanına sahiptir.
  r.push_back(rect(8, 8, W - 16, 56, HudKind::Panel));
  r.push_back(rect(16, 40, W * 0.4f, 8, HudKind::BarBg));
  const float scoreFill = std::clamp(s.score / 1000.0f, 0.0f, 1.0f);
  r.push_back(rect(16, 40, W * 0.4f * scoreFill, 8, HudKind::BarFill, ButtonId::None, scoreFill));
  const int goldIcons = std::clamp(s.gold, 0, 10);
  for (int i = 0; i < goldIcons; ++i)
    r.push_back(rect(16 + W * 0.45f + static_cast<float>(i) * 10.0f, 18, 7, 7, HudKind::Icon));
  const int isotIcons = std::clamp(s.isot, 0, 5);
  for (int i = 0; i < isotIcons; ++i)
    r.push_back(rect(16 + W * 0.45f + static_cast<float>(i) * 10.0f, 28, 7, 7, HudKind::Icon));
  r.push_back(rect(std::max(8.0f, W - 60.0f), 10, 48, 48, HudKind::Button, ButtonId::Pause));

  if (s.swimming) {
    const float g = std::clamp(s.swimGauge, 0.0f, 1.0f);
    r.push_back(rect(16, H - 40, W - 32, 12, HudKind::BarBg));
    r.push_back(rect(16, H - 40, (W - 32) * g, 12, HudKind::BarFill, ButtonId::None, g));
  }

  // Duraklatma/ölüm paneli: başlık ve tüm düğmeler aynı panel sınırları içinde kalır.
  if (s.paused || s.dead) {
    const int buttonCount = s.paused ? 3 : 2;
    const PausePanelLayout p = pausePanelLayout(W, H, buttonCount);
    r.push_back(rect(p.x, p.y, p.w, p.h, HudKind::Panel));
    float y = p.buttonTop;
    if (s.paused) {
      r.push_back(rect(p.buttonX, y, p.buttonW, p.buttonH, HudKind::Button, ButtonId::Resume));
      y += p.buttonH + p.gap;
    }
    r.push_back(rect(p.buttonX, y, p.buttonW, p.buttonH, HudKind::Button, ButtonId::Restart));
    y += p.buttonH + p.gap;
    r.push_back(rect(p.buttonX, y, p.buttonW, p.buttonH, HudKind::Button, ButtonId::Menu));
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
  add(16 + W * 0.45f, 24, 2.0f, "ISOT %d", s.isot);
  addFixed(16, H - 74, 2.0f, s.region ? s.region : "");
  if (s.swimming) addFixed(16, H - 62, 2.0f, "KULAÇ");

  if (s.paused || s.dead) {
    const int buttonCount = s.paused ? 3 : 2;
    const PausePanelLayout p = pausePanelLayout(W, H, buttonCount);
    const char* title = s.dead ? "OYUN BİTTİ" : "DURAKLATILDI";
    const float titleScale = std::min(4.0f, (p.w * 0.84f) /
        std::max(1.0f, ui::textWidth(title, 1.0f)));
    addFixed((W - ui::textWidth(title, titleScale)) * 0.5f, p.y + 12.0f, titleScale, title);
    const float statScale = std::min(2.5f, std::max(1.5f, H * 0.0026f));
    add(p.x + 18.0f, p.y + 43.0f, statScale, "SKOR %d", s.score);
    add(p.x + p.w * 0.53f, p.y + 43.0f, statScale, "REKOR %d", s.highScore);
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
