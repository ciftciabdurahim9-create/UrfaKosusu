#include <cmath>
#include <cstdio>
#include "../src/game/GameLogic.h"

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
  CHECK(std::fabs(GameLogic::laneX(1)) < 1e-6f);
  CHECK(GameLogic::laneX(0) > 0.0f);
  CHECK(GameLogic::laneX(2) < 0.0f);

  {  // Sola kaydırma: sol şeride (lane 0) geçer ve sınırda kalır
    GameLogic g(7);
    g.onSwipe(-100.0f, 0.0f);
    g.onSwipe(-100.0f, 0.0f);
    for (int i = 0; i < 10; ++i) g.update(0.02f);
    CHECK(g.runnerX() > 2.1f);
    CHECK(!g.isDead());
  }
  {  // Sağa kaydırma: orta şeride döner
    GameLogic g(7);
    g.onSwipe(-100.0f, 0.0f);
    for (int i = 0; i < 10; ++i) g.update(0.02f);
    g.onSwipe(100.0f, 0.0f);
    for (int i = 0; i < 10; ++i) g.update(0.02f);
    CHECK(std::fabs(g.runnerX()) < 0.01f);
  }
  {  // Şerit 1'deki blok ölümcül
    GameLogic g(7);
    g.addObstacle(1, 0.3f, ObstacleKind::Block);
    g.update(0.0f);
    CHECK(g.isDead());
  }
  {  // Şerit değiştiren oyuncu bloğu geçer
    GameLogic g(7);
    g.addObstacle(1, 3.0f, ObstacleKind::Block);
    g.onSwipe(-100.0f, 0.0f);
    for (int i = 0; i < 20; ++i) g.update(0.02f);
    CHECK(!g.isDead());
    CHECK(g.runnerZ() > 3.5f);
  }
  {  // Zıplamadan alçak engel ölümcül
    GameLogic g(7);
    g.addObstacle(1, 3.0f, ObstacleKind::Hurdle);
    for (int i = 0; i < 20; ++i) g.update(0.02f);
    CHECK(g.isDead());
  }
  {  // Zıplayan oyuncu alçak engeli geçer
    GameLogic g(7);
    g.addObstacle(1, 3.0f, ObstacleKind::Hurdle);
    g.onJump();
    for (int i = 0; i < 20; ++i) g.update(0.02f);
    CHECK(!g.isDead());
  }
  {  // Zıplama yüksekliği ve iniş
    GameLogic g(7);
    g.onJump();
    for (int i = 0; i < 12; ++i) g.update(0.02f);
    CHECK(g.runnerY() > 0.8f);
    for (int i = 0; i < 100; ++i) g.update(0.02f);
    CHECK(g.runnerY() < 1e-6f);
  }
  {  // Aynı tohum, aynı sonuç
    GameLogic a(99), b(99);
    bool same = true;
    for (int i = 0; i < 200; ++i) {
      a.update(0.05f);
      b.update(0.05f);
      if (a.score() != b.score() || a.isDead() != b.isDead()) same = false;
    }
    CHECK(same);
  }
  {  // Hız artar
    GameLogic g(5);
    const float s0 = g.speed();
    for (int i = 0; i < 100 && !g.isDead(); ++i) g.update(0.02f);
    CHECK(g.speed() > s0);
    CHECK(g.speed() <= 26.0f + 1e-4f);
  }

  if (failures == 0) std::printf("OK: tum logic testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
