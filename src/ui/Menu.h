#pragma once
#include <vector>
#include "../game/SaveData.h"

namespace urfa::ui {

// Ana menü ve alt ekran düğmeleri. Çalışmayan bölümler enabled=false ile işaretlenir
// ve "YAKINDA" olarak gösterilir.
enum class MenuId : int {
  None = 0,
  Play, Characters, Shop, Missions, Collection, Settings, Records,  // ana menü
  Back,                                                            // alt ekranlar
  QualityLow, QualityMedium, QualityHigh,                          // ayarlar
  ClaimBase = 100,                                                 // görev ödülü: 100 + index
};

struct Button {
  float x, y, w, h;
  MenuId id;
  bool enabled;
  const char* label;
};

constexpr const char* kTitle = "URFA KOŞUSU";
constexpr const char* kSubtitle = "ŞANLIURFA";

std::vector<Button> layoutMainMenu(float screenW, float screenH);
std::vector<Button> layoutBack(float screenW, float screenH);
std::vector<Button> layoutSettings(float screenW, float screenH);
// Görev satırları: her görev için bir ödül düğmesi (yalnızca tamamlanmış ve alınmamışlar etkin).
std::vector<Button> layoutMissions(const SaveData& s, float screenW, float screenH);
MenuId hitMenu(const std::vector<Button>& buttons, float x, float y);

}  // namespace urfa::ui
