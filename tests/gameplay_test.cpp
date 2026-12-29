#include <cmath>
#include <cstdio>
#include <string>
#include "../src/game/GameLogic.h"
#include "../src/game/Screens.h"
#include "../src/game/Strings.h"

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
  // Üst engel: ayakta ölüm, kayarken güvenli
  {
    GameLogic g(7);
    g.addObstacle(1, 3.0f, ObstacleKind::Overhead);
    for (int i = 0; i < 20; ++i) g.update(0.02f);
    CHECK(g.isDead());
  }
  {
    GameLogic g(7);
    g.addObstacle(1, 3.0f, ObstacleKind::Overhead);
    g.onSlide();
    CHECK(g.isSliding());
    for (int i = 0; i < 20; ++i) g.update(0.02f);
    CHECK(!g.isDead());
  }
  // Kayma süresi dolunca biter; zıplama kaymayı iptal eder
  {
    GameLogic g(7);
    g.onSlide();
    for (int i = 0; i < 35; ++i) g.update(0.02f);
    CHECK(!g.isSliding());
    CHECK(g.slidesDone() == 1);
  }
  {
    GameLogic g(7);
    g.onSlide();
    g.onJump();
    CHECK(!g.isSliding());
  }
  // Havadayken kayma yok
  {
    GameLogic g(7);
    g.onJump();
    g.onSlide();
    CHECK(!g.isSliding());
  }
  // Aşağı kaydırma kayma tetikler
  {
    GameLogic g(7);
    g.onSwipe(0.0f, 100.0f);
    CHECK(g.isSliding());
    CHECK(g.slidesDone() == 1);
  }
  // Duraklatma: zaman donar, devam eder
  {
    GameLogic g(7);
    g.togglePause();
    const float z0 = g.runnerZ();
    for (int i = 0; i < 10; ++i) g.update(0.05f);
    CHECK(g.isPaused());
    CHECK(std::fabs(g.runnerZ() - z0) < 1e-6f);
    g.togglePause();
    for (int i = 0; i < 10; ++i) g.update(0.05f);
    CHECK(g.runnerZ() > z0);
  }
  // Çiğ köfte: toplanınca hızlanma, sonra biter
  {
    GameLogic a(9), b(9);
    a.addBoost(1, 0.3f);
    a.update(0.0f);
    CHECK(a.boostsCollected() == 1);
    CHECK(a.boostActive());
    for (int i = 0; i < 10; ++i) { a.update(0.02f); b.update(0.02f); }
    CHECK(a.runnerZ() > b.runnerZ() + 0.1f);
    for (int i = 0; i < 300; ++i) a.update(0.02f);
    // Koşucu süre dolmadan ölebilir; ölüyken zamanlayıcı durur.
    CHECK(!a.boostActive() || a.isDead());
  }
  // Yeniden başlatma durumu sıfırlar
  {
    GameLogic g(7);
    g.togglePause();
    g.addBoost(0, 0.0f);
    g.reset();
    CHECK(!g.isPaused());
    CHECK(g.boosts().empty());
    CHECK(g.boostsCollected() == 0);
  }
  // Ölüyken duraklatma yok
  {
    GameLogic g(7);
    g.addObstacle(1, 0.3f, ObstacleKind::Block);
    g.update(0.0f);
    g.togglePause();
    CHECK(g.isDead() && !g.isPaused());
  }

  // Ekran akışı
  {
    ScreenFlow f;
    CHECK(f.current() == Screen::Splash);
    CHECK(!f.go(Screen::Playing));
    CHECK(f.go(Screen::MainMenu));
    CHECK(f.go(Screen::Shop));
    CHECK(!f.go(Screen::Playing));  // alt ekrandan doğrudan oyuna geçilmez
    CHECK(f.go(Screen::MainMenu));
    CHECK(f.go(Screen::Playing));
    CHECK(f.go(Screen::Paused));
    CHECK(f.go(Screen::MainMenu));
    CHECK(f.go(Screen::Playing));
    CHECK(f.go(Screen::GameOver));
    CHECK(f.go(Screen::Playing));
  }

  // Metinler: her kimlik için dolu metin
  for (int i = 0; i < static_cast<int>(Text::Count); ++i)
    CHECK(std::string(text(static_cast<Text>(i))).size() > 0);

  if (failures == 0) std::printf("OK: oynanis, ekran ve metin testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
