#pragma once
#include <vector>

namespace urfa {

// Ekran HUD'u: metin yok (font altyapısı yok); skor, altın, isot ve bölge
// yalnızca çubuk/simge olarak gösterilir. Bölge adı pencere başlığında da yer alır.
struct HudState {
  int score;
  int gold;
  int isot;
  float swimGauge;  // 0..1, suda iken gösterilir
  bool swimming;
  bool paused;
  bool dead;
  const char* region;  // bölge adı (Türkçe)
  int highScore;
  int distance = 0;  // koşulan mesafe (metre, tam sayı)
};

enum class HudKind : unsigned char { Panel, BarBg, BarFill, Button, Icon };
enum class ButtonId : int { None = 0, Pause = 1, Resume = 2, Restart = 3, Menu = 4 };

struct HudRect {
  float x, y, w, h;
  HudKind kind;
  ButtonId button;  // yalnızca Button türünde anlamlı
  float value;      // BarFill: 0..1 doluluk
};

// Dikey telefon ekranı için yerleşim (piksel). Ekran dışına taşmaz.
std::vector<HudRect> layoutHud(const HudState& s, float screenW, float screenH);
// Dokunulan düğme; yoksa ButtonId::None.
ButtonId hitButton(const std::vector<HudRect>& rects, float x, float y);

// Metin öğeleri (font ile çizilir). scale: font pikseli boyutu.
struct HudText {
  float x, y, scale;
  char buf[48];  // metin yapının içinde tutulur (kopyalanınca işaretçi sarkmaz)
  const char* str() const { return buf; }
};
std::vector<HudText> layoutHudText(const HudState& s, float screenW, float screenH);

// Kısa süreli bölge adı bildirimi (örn. "HALFETİ" ~2.5 sn).
class RegionBanner {
public:
  void show(const char* name);
  void update(float dt);
  bool visible() const { return timer_ > 0.0f; }
  const char* text() const { return name_; }
  float alpha() const;  // son 0.5 sn'de solar
private:
  char name_[32] = {0};
  float timer_ = 0.0f;
};

}  // namespace urfa
