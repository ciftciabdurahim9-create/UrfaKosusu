#include <cmath>
#include <cstdio>
#include <string>
#include "../src/game/Hud.h"
#include "../src/game/Screens.h"
#include "../src/game/SaveData.h"
#include "../src/ui/Font.h"
#include "../src/ui/Menu.h"

using namespace urfa;
using namespace urfa::ui;

static int failures = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      ++failures;                                                         \
    }                                                                     \
  } while (0)

int main() {
  // ---- Font ----
  // Türkçe büyük harfler ve küçük harf eşlemesi
  CHECK(hasGlyph(0x00C7) && hasGlyph(0x011E) && hasGlyph(0x0130));
  CHECK(hasGlyph(0x00D6) && hasGlyph(0x015E) && hasGlyph(0x00DC));
  CHECK(hasGlyph(0x00E7) && hasGlyph(0x011F) && hasGlyph(0x0131));  // küçük harfler büyük harfe çevrilir
  CHECK(hasGlyph('A') && hasGlyph('9') && hasGlyph(' '));
  CHECK(!hasGlyph(0x4E2D));  // Çince: yok
  // Genişlik: n karakter -> (6n-1)*scale
  CHECK(std::fabs(textWidth("ABC", 2.0f) - (3 * 6 - 1) * 2.0f) < 1e-4f);
  CHECK(textWidth("", 3.0f) == 0.0f);
  // UTF-8 Türkçe metin: karakter sayısına göre genişlik (2 bayt = 1 karakter)
  CHECK(std::fabs(textWidth("ŞANLIURFA", 1.0f) - (9 * 6 - 1)) < 1e-4f);
  // Çizim: dikdörtgenler scale'e uyar ve sınırlar içinde
  {
    std::vector<TextQuad> q;
    appendText(q, "ÇİÇEK", 10.0f, 20.0f, 3.0f);
    CHECK(!q.empty());
    for (const auto& r : q) {
      CHECK(r.w > 0 && r.h > 0);
      CHECK(std::fabs(r.h - 3.0f) < 1e-4f);
      CHECK(r.x >= 10.0f - 1e-4f && r.y >= 20.0f - 1e-4f);
    }
    // Boşluk çizim üretmez
    std::vector<TextQuad> sp;
    appendText(sp, "   ", 0, 0, 1.0f);
    CHECK(sp.empty());
  }

  // ---- Ana menü ----
  {
    auto b = layoutMainMenu(540.0f, 960.0f);
    CHECK(b.size() == 7);
    int enabled = 0;
    for (const auto& x : b) if (x.enabled) ++enabled;
    // Tüm ana menü düğmeleri çalışır: Oyna, Karakterler, Mağaza, Görevler, Koleksiyon, Ayarlar, Rekorlar.
    CHECK(enabled == 7);
    for (const auto& x : b) {
      CHECK(x.x >= 0 && x.x + x.w <= 540.0f);
      CHECK(x.y >= 0 && x.y + x.h <= 960.0f);
    }
    // Primary play action is emphasized; the six secondary actions form a non-overlapping grid.
    CHECK(b[0].h > b[1].h);
    CHECK(b[1].x < b[2].x && b[3].x < b[4].x && b[5].x < b[6].x);
    for (size_t i = 0; i < b.size(); ++i) {
      CHECK(b[i].w >= 48.0f && b[i].h >= 48.0f);
      for (size_t j = i + 1; j < b.size(); ++j) {
        const bool separated = b[i].x + b[i].w <= b[j].x || b[j].x + b[j].w <= b[i].x ||
                               b[i].y + b[i].h <= b[j].y || b[j].y + b[j].h <= b[i].y;
        CHECK(separated);
      }
    }
    const auto compact = layoutMainMenu(360.0f, 740.0f);
    for (const auto& x : compact) {
      CHECK(x.x >= 0 && x.x + x.w <= 360.0f + 1e-3f);
      CHECK(x.y >= 0 && x.y + x.h <= 740.0f + 1e-3f);
      CHECK(x.w >= 48.0f && x.h >= 48.0f);
    }
    // Oyna düğmesine dokunma
    CHECK(hitMenu(b, b[0].x + 5, b[0].y + 5) == MenuId::Play);
    // Karakterler düğmesi artık çalışır
    CHECK(hitMenu(b, b[1].x + 5, b[1].y + 5) == MenuId::Characters);
    CHECK(hitMenu(b, 0.0f, 0.0f) == MenuId::None);
  }
  // Alt ekran düğmeleri ve ayarlar
  {
    auto back = layoutBack(540.0f, 960.0f);
    CHECK(back.size() == 1 && back[0].id == MenuId::Back);
    auto set = layoutSettings(540.0f, 960.0f);
    CHECK(set.size() == 3);
    CHECK(hitMenu(set, set[2].x + 2, set[2].y + 2) == MenuId::QualityHigh);
  }
  // Görevler: yalnız tamamlanmış ve alınmamış görevde ödül düğmesi etkin
  {
    SaveData s = defaultSave();
    auto m = layoutMissions(s, 540.0f, 960.0f);
    CHECK(m.size() == s.missions.size());
    for (const auto& b : m) CHECK(!b.enabled);
    applyRun(s, {0, 100, 0, 0, 0});  // gold_100 tamamlandı
    m = layoutMissions(s, 540.0f, 960.0f);
    CHECK(m[0].enabled && std::string(m[0].label) == "AL");
    claimMission(s, "gold_100");
    m = layoutMissions(s, 540.0f, 960.0f);
    CHECK(!m[0].enabled && std::string(m[0].label) == "ALINDI");
  }

  // ---- HUD metinleri ----
  {
    HudState s{};
    s.score = 1234;
    s.gold = 7;
    s.isot = 2;
    s.region = "BALIKLIGÖL";
    s.highScore = 999;
    auto t = layoutHudText(s, 540.0f, 960.0f);
    bool score = false, region = false;
    for (const auto& h : t) {
      if (std::string(h.str()) == "SKOR 1234") score = true;
      if (std::string(h.str()) == "BALIKLIGÖL") region = true;
    }
    CHECK(score && region);
    // Duraklatma: başlık ve rekor görünür
    s.paused = true;
    t = layoutHudText(s, 540.0f, 960.0f);
    bool title = false, record = false;
    for (const auto& h : t) {
      if (std::string(h.str()) == "DURAKLATILDI") title = true;
      if (std::string(h.str()) == "REKOR 999") record = true;
    }
    CHECK(title && record);
    // Ölüm ekranı başlığı farklı
    HudState d{};
    d.dead = true;
    t = layoutHudText(d, 540.0f, 960.0f);
    bool over = false;
    for (const auto& h : t) if (std::string(h.str()) == "OYUN BİTTİ") over = true;
    CHECK(over);
  }
  // Duraklatma panelinde üç düğme (devam, yeniden, ana menü)
  {
    HudState s{};
    s.paused = true;
    auto r = layoutHud(s, 540.0f, 960.0f);
    int buttons = 0;
    for (const auto& q : r) if (q.kind == HudKind::Button) ++buttons;
    CHECK(buttons == 4);  // duraklat düğmesi + 3 panel düğmesi
    HudState d{};
    d.dead = true;
    r = layoutHud(d, 540.0f, 960.0f);
    int menu = 0;
    for (const auto& q : r) if (q.button == ButtonId::Menu) ++menu;
    CHECK(menu == 1);
  }

  // ---- Bölge bildirimi ----
  {
    RegionBanner b;
    CHECK(!b.visible());
    b.show("HARRAN");
    CHECK(b.visible() && std::string(b.text()) == "HARRAN");
    b.update(1.0f);  // kalan 1.5 sn
    CHECK(b.visible() && b.alpha() > 0.99f);
    b.update(1.2f);  // kalan 0.3 sn: son yarım saniyede solma
    CHECK(b.visible() && std::fabs(b.alpha() - 0.6f) < 1e-4f);
    b.update(1.0f);
    CHECK(!b.visible());
  }

  // ---- Ekran akışı: menüden oyuna ve geri ----
  {
    ScreenFlow f;
    CHECK(f.go(Screen::MainMenu));
    CHECK(f.go(Screen::Playing));
    CHECK(f.go(Screen::Paused));
    CHECK(f.go(Screen::MainMenu));
    CHECK(f.go(Screen::Missions));
    CHECK(f.go(Screen::MainMenu));
    CHECK(f.go(Screen::Playing));
    CHECK(f.go(Screen::GameOver));
    CHECK(f.go(Screen::MainMenu));
    CHECK(!f.go(Screen::Paused));  // menüden duraklatma ekranı yok
  }

  if (failures == 0) std::printf("OK: font, menu, HUD metin ve bolge bildirimi testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
