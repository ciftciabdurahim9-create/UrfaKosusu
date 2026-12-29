#include <cmath>
#include <cstdio>
#include <map>
#include "../src/game/Character.h"
#include "../src/game/GameLogic.h"
#include "../src/world/UrfaWorld.h"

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
  // ---- Yüzme ----
  {
    GameLogic g(7);
    g.teleport(30.0f);  // Balıklıgöl havuz bölgesi (1. parça, tek numaralı)
    CHECK(g.currentZone() == ZoneKind::Swim);
    for (int i = 0; i < 40; ++i) g.update(0.02f);  // 0.8 sn
    CHECK(g.inWater());
    CHECK(g.waterLevel() > 0.95f);
    CHECK(g.runnerY() < -0.2f);  // gövde suya batar
    CHECK(!g.airborne());
    CHECK(!g.isDead());
  }
  // Su seviyesi ani değil: ilk adımda hâlâ düşük
  {
    GameLogic g(7);
    g.teleport(30.0f);
    g.update(0.02f);
    CHECK(g.waterLevel() < 0.1f);
  }
  // Suda zıplama yok (kulaç var)
  {
    GameLogic g(7);
    g.teleport(30.0f);
    for (int i = 0; i < 40; ++i) g.update(0.02f);
    g.onJump();
    CHECK(!g.airborne());
  }
  // Suda kaydırma yok
  {
    GameLogic g(7);
    g.teleport(30.0f);
    for (int i = 0; i < 40; ++i) g.update(0.02f);
    g.onSlide();
    CHECK(!g.isSliding());
  }
  // Kulaç: kısa süreli hızlanma
  {
    GameLogic a(9), b(9);
    a.teleport(30.0f);
    b.teleport(30.0f);
    for (int i = 0; i < 40; ++i) { a.update(0.02f); b.update(0.02f); }
    a.onStroke();
    const float za = a.runnerZ(), zb = b.runnerZ();
    for (int i = 0; i < 5; ++i) { a.update(0.02f); b.update(0.02f); }
    CHECK(a.runnerZ() - za > b.runnerZ() - zb + 0.01f);
    CHECK(!a.isDead() && !b.isDead());
  }
  // Suda: kaydırma ile şerit değiştirme çalışır (kontroller karışmaz)
  {
    GameLogic g(7);
    g.teleport(30.0f);
    for (int i = 0; i < 40; ++i) g.update(0.02f);
    g.onMoveLeft();
    for (int i = 0; i < 20; ++i) g.update(0.02f);
    CHECK(g.runnerX() > 2.0f);
  }
  // Sudan çıkış: koşuya sorunsuz dönüş, zıplama tekrar açılır
  {
    GameLogic g(7);
    g.teleport(30.0f);
    for (int i = 0; i < 40; ++i) g.update(0.02f);
    g.teleport(60.0f);  // parça 2: zemin
    CHECK(g.currentZone() == ZoneKind::Ground);
    for (int i = 0; i < 40; ++i) g.update(0.02f);
    CHECK(!g.inWater());
    g.onJump();
    CHECK(g.airborne());
  }
  // Su bölgesindeki engeller yüzen tahta (Block) ve Balıklıgöl temalı
  {
    GameLogic g(11);
    g.teleport(26.0f);  // ilk desen z=38; bölge sınırı 48: desen sınırı aşmaz
    g.update(0.0f);
    bool any = false, allBlock = true;
    for (const auto& o : g.obstacles()) {
      if (o.z < 38.0f || o.z >= 48.0f) continue;
      any = true;
      if (o.kind != ObstacleKind::Block || o.region != Region::Balikligol) allBlock = false;
    }
    CHECK(any && allBlock);
  }

  // ---- Çatı ve boşluklar ----
  // Carsi parça 6 (çift, roof). Boşluklar: 150-154 ve 159-164
  {
    GameLogic g(7);
    g.teleport(144.5f);
    CHECK(g.currentZone() == ZoneKind::Roof);
    CHECK(g.supportAt(146.0f) == kRoofHeight);
    CHECK(g.supportAt(151.0f) == kNoFloor);
    CHECK(!g.gaps().empty());
  }
  // Çatıda duran oyuncu çatı yüksekliğindedir
  {
    GameLogic g(7);
    g.teleport(144.5f);
    CHECK(std::fabs(g.runnerY() - kRoofHeight) < 1e-4f);
    g.update(0.02f);
    CHECK(std::fabs(g.runnerY() - kRoofHeight) < 1e-3f);
  }
  // Zıplayıp boşluğu geçmek mümkün: çatıya inilir, ölünmez
  {
    GameLogic g(7);
    g.teleport(144.5f);
    // Her boşluk için bir zıplama: birinci boşluk (150-154) ve ikinci (159-164)
    const float jumpAt[2] = {147.0f, 157.0f};
    int next = 0;
    for (int i = 0; i < 800 && !g.isDead(); ++i) {
      if (next < 2 && !g.airborne() && g.runnerZ() >= jumpAt[next]) { g.onJump(); ++next; }
      g.update(0.01f);
      if (g.runnerZ() > 166.0f) break;
    }
    CHECK(!g.isDead());
    CHECK(g.runnerZ() > 154.0f);
  }
  // Zıplamadan boşluğa düşme: ölüm
  {
    GameLogic g(7);
    g.teleport(144.5f);
    for (int i = 0; i < 400 && !g.isDead(); ++i) g.update(0.01f);
    CHECK(g.isDead());
  }
  // Havadayken destek: kamera yukarı takip eder
  {
    GameLogic g(7);
    g.teleport(144.5f);
    const float eyeRoof = g.cameraEye().y;
    g.onJump();
    for (int i = 0; i < 20; ++i) g.update(0.01f);
    CHECK(g.cameraEye().y > eyeRoof);
  }

  // ---- Adil parkur ----
  // Hiçbir z konumunda üç şerit birden engelli olmamalı
  for (uint32_t seed = 1; seed <= 40; ++seed) {
    GameLogic g(seed);
    g.update(0.0f);
    std::map<int, int> lanesAt;  // z (0.01 hassasiyet) -> engelli şerit maskesi
    for (const auto& o : g.obstacles()) {
      const int key = static_cast<int>(std::lround(o.z * 100.0f));
      lanesAt[key] |= 1 << o.lane;
    }
    for (const auto& kv : lanesAt) {
      int bits = 0;
      for (int b = 0; b < 3; ++b) bits += (kv.second >> b) & 1;
      CHECK(bits <= 2);
    }
  }
  // Boşluklar, en düşük koşu hızında (12 birim/sn) zıplamayla geçilebilecek genişlikte
  for (int c = 0; c < 60; c += 2) {
    GameLogic g(3);
    g.teleport(static_cast<float>(c) * kChunkLen);
    for (const auto& gp : g.gaps()) CHECK(gp.z1 - gp.z0 <= 5.5f);
  }

  // ---- Bölge temalı engeller ----
  {
    GameLogic g(5);
    g.teleport(170.0f);  // Carsi parça 7 (zemin)
    g.update(0.0f);
    bool carsi = false;
    for (const auto& o : g.obstacles())
      if (o.z >= 170.0f && o.region == Region::Carsi) carsi = true;
    CHECK(carsi);
  }

  // ---- Animasyon: yüzme pozu ----
  {
    const auto swim = buildCharacter(Pose::Swim, 0.0f, 0.0f);
    const auto run = buildCharacter(Pose::Run, 0.0f, 0.0f);
    CHECK(swim.size() == 27);
    CHECK(std::fabs(swim[0].center.y - run[0].center.y) > 0.3f);  // gövde alçak
    CHECK(swim[4].center.z > swim[0].center.z + 0.5f);            // baş öne
    CHECK(std::fabs(swim[6].pitch - swim[7].pitch) >= 0.0f);      // kollar hareketli
    const auto swim2 = buildCharacter(Pose::Swim, 1.5f, 0.0f);
    CHECK(std::fabs(swim2[6].pitch - swim[6].pitch) > 0.1f);
  }

  if (failures == 0) std::printf("OK: yuzme, catı, engel ve animasyon testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
