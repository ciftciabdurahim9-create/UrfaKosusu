#include "Menu.h"
#include <algorithm>
#include "../game/Catalog.h"
#include <algorithm>

namespace urfa::ui {

std::vector<Button> layoutMainMenu(float W, float H) {
  struct Item {
    MenuId id;
    bool enabled;
    const char* label;
  };
  const Item items[] = {
      {MenuId::Play, true, "OYNA"},
      {MenuId::Characters, true, "KARAKTERLER"},
      {MenuId::Shop, true, "MAĞAZA"},
      {MenuId::Missions, true, "GÖREVLER"},
      {MenuId::Collection, true, "KOLEKSİYON"},
      {MenuId::Settings, true, "AYARLAR"},
      {MenuId::Records, true, "REKORLAR"},
  };

  std::vector<Button> out;
  const float contentW = std::min(W * 0.86f, 460.0f);
  const float left = (W - contentW) * 0.5f;
  const float top = H * 0.315f;
  const float playH = std::max(64.0f, std::min(84.0f, H * 0.088f));
  const float gap = 12.0f;
  const float columnGap = 12.0f;
  const float tileW = (contentW - columnGap) * 0.5f;
  const float tileH = std::max(52.0f, std::min(74.0f, H * 0.078f));

  // Primary action gets the full width; secondary destinations use a balanced 2-column grid.
  out.push_back({left, top, contentW, playH, items[0].id, items[0].enabled, items[0].label});
  const float gridTop = top + playH + gap;
  for (int i = 1; i < 7; ++i) {
    const int gridIndex = i - 1;
    const int row = gridIndex / 2;
    const int column = gridIndex % 2;
    const float x = left + column * (tileW + columnGap);
    const float y = gridTop + row * (tileH + gap);
    out.push_back({x, y, tileW, tileH, items[i].id, items[i].enabled, items[i].label});
  }
  return out;
}

std::vector<Button> layoutBack(float W, float H) {
  return {{(W - W * 0.6f) * 0.5f, H - 96.0f, W * 0.6f, 56.0f, MenuId::Back, true, "GERİ"}};
}

std::vector<Button> layoutSettings(float W, float H) {
  std::vector<Button> out;
  const float bw = W * 0.26f, bh = 56.0f, gap = 12.0f;
  const float x0 = (W - (3 * bw + 2 * gap)) * 0.5f;
  out.push_back({x0, H * 0.42f, bw, bh, MenuId::QualityLow, true, "DÜŞÜK"});
  out.push_back({x0 + bw + gap, H * 0.42f, bw, bh, MenuId::QualityMedium, true, "ORTA"});
  out.push_back({x0 + 2 * (bw + gap), H * 0.42f, bw, bh, MenuId::QualityHigh, true, "YÜKSEK"});
  return out;
}

std::vector<Button> layoutMissions(const SaveData& s, float W, float H) {
  std::vector<Button> out;
  const float bw = W * 0.3f, bh = 44.0f;
  float y = H * 0.34f;
  int idx = 0;
  for (const Mission& m : s.missions) {
    const bool claimable = m.progress >= m.target && !m.claimed;
    out.push_back({W * 0.62f, y, bw, bh, static_cast<MenuId>(static_cast<int>(MenuId::ClaimBase) + idx),
                   claimable, m.claimed ? "ALINDI" : (claimable ? "AL" : "")});
    y += 90.0f;
    ++idx;
  }
  return out;
}

std::vector<Button> layoutRunners(const SaveData& s, float W, float H) {
  std::vector<Button> out;
  const float bw = W * 0.7f, bh = 56.0f, gap = 16.0f;
  float y = H * 0.34f;
  for (int i = 0; i < runnerCount(); ++i) {
    const bool owned = isRunnerOwned(s, i);
    out.push_back({(W - bw) * 0.5f, y, bw, bh, static_cast<MenuId>(static_cast<int>(MenuId::RunnerBase) + i),
                   owned, runnerSpec(i).name});
    y += bh + gap;
  }
  return out;
}

std::vector<Button> layoutShop(const SaveData& s, float W, float H) {
  std::vector<Button> out;
  const float bw = W * 0.7f, bh = 56.0f, gap = 16.0f;
  float y = H * 0.34f;
  for (int i = 0; i < runnerCount(); ++i) {
    const bool owned = isRunnerOwned(s, i);
    const bool canAfford = s.gold >= runnerSpec(i).cost;
    out.push_back({(W - bw) * 0.5f, y, bw, bh, static_cast<MenuId>(static_cast<int>(MenuId::BuyBase) + i),
                   !owned && canAfford, owned ? "SAHİP" : (canAfford ? "SATIN AL" : "ALTIN YETERSİZ")});
    y += bh + gap;
  }
  return out;
}

MenuId hitMenu(const std::vector<Button>& buttons, float x, float y) {
  for (const Button& b : buttons) {
    if (!b.enabled) continue;
    if (x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h) return b.id;
  }
  return MenuId::None;
}

}  // namespace urfa::ui
