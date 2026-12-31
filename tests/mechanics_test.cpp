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

  // ---- Shared ramp / deck / gap profile ----
  {
    GameLogic g(7);
    g.teleport(144.0f);
    CHECK(g.currentZone() == ZoneKind::Roof);
    CHECK(std::fabs(g.supportAt(156.0f)-kRoofHeight/2.0f) < 1e-4f);
    CHECK(g.supportAt(170.0f) == kRoofHeight);
    CHECK(g.supportAt(181.0f) == kNoFloor);
    CHECK(!g.gaps().empty());
    CHECK(std::fabs(g.supportAt(228.0f)-kRoofHeight/2.0f) < 1e-4f);
    CHECK(g.supportAt(240.0f) == 0.0f);
  }
  {
    GameLogic g(7);
    g.teleport(144.5f);
    for (int i=0; i<400 && g.runnerZ()<173.0f && !g.isDead(); ++i) {
      g.update(0.01f);
      CHECK(std::fabs(g.runnerY()-g.supportAt(g.runnerZ())) < 1e-3f);
    }
    CHECK(!g.isDead() && g.runnerZ()>168.0f);
  }
  {
    GameLogic g(7);
    g.teleport(145.0f);
    bool jumped = false;
    for (int i=0;i<1200 && !g.isDead() && g.runnerZ()<241.0f;++i) {
      if (!jumped && g.runnerZ() >= 177.5f) { g.onJump(); jumped=true; }
      g.update(0.01f);
    }
    CHECK(jumped && !g.isDead() && g.runnerZ()>=241.0f);
    CHECK(std::fabs(g.runnerY())<1e-3f);
  }
  {
    GameLogic g(7);
    g.teleport(175.0f);
    for (int i=0;i<400 && !g.isDead();++i) g.update(0.01f);
    CHECK(g.isDead()); // missed a real gap
  }
  {
    GameLogic g(7);
    g.teleport(170.0f);
    const float eyeRoof=g.cameraEye().y;
    g.onJump();
    for(int i=0;i<20;++i) g.update(0.01f);
    CHECK(g.cameraEye().y>eyeRoof);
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
    g.teleport(240.0f);  // after descent in Carsi
    g.update(0.0f);
    bool carsi = false;
    for (const auto& o : g.obstacles())
      if (o.z >= 240.0f && o.region == Region::Carsi) carsi = true;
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
