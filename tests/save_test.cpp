#include <cstdio>
#include <cstdlib>
#include <string>
#include "../src/game/SaveData.h"
#include "../src/platform/Storage.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      ++failures;                                                         \
    }                                                                     \
  } while (0)

static const Mission* find(const SaveData& s, const std::string& id) {
  for (const auto& m : s.missions) if (m.id == id) return &m;
  return nullptr;
}

int main() {
  // Serileştirme gidiş-dönüş
  {
    SaveData s = defaultSave();
    s.highScore = 1234;
    s.gold = 77;
    s.isot = 5;
    s.runs = 3;
    s.quality = Quality::High;
    applyRun(s, {1234, 20, 900, 1, 4});
    SaveData r;
    CHECK(deserialize(serialize(s), r));
    CHECK(r.highScore == 1234 && r.gold == 97 && r.isot == 5 && r.runs == 4);
    CHECK(r.quality == Quality::High);
    CHECK(find(r, "distance_1000") && find(r, "distance_1000")->progress == 900);
  }
  // Bozuk veya eksik satırlar güvenle atlanır
  {
    SaveData r;
    CHECK(deserialize("gold=abc\nquality=99\nxyz\nmission.gold_100=5000,1\n", r));
    CHECK(r.gold == 0);
    CHECK(r.quality == Quality::High);  // 99 -> 2 ile sınırlanır
    CHECK(find(r, "gold_100")->progress == 100);  // hedefe sınırlanır
    CHECK(find(r, "gold_100")->claimed);
  }
  // Rekor yalnızca yükselir
  {
    SaveData s = defaultSave();
    applyRun(s, {500, 0, 0, 0, 0});
    applyRun(s, {300, 0, 0, 0, 0});
    CHECK(s.highScore == 500);
    CHECK(s.runs == 2);
  }
  // Görev ilerlemesi hedefi aşmaz
  {
    SaveData s = defaultSave();
    applyRun(s, {0, 999, 0, 0, 0});
    CHECK(find(s, "gold_100")->progress == 100);
  }
  // Ödül yalnızca bir kez ve yalnızca tamamlanınca
  {
    SaveData s = defaultSave();
    CHECK(!claimMission(s, "gold_100"));
    applyRun(s, {0, 100, 0, 0, 0});
    const int g0 = s.gold;
    CHECK(claimMission(s, "gold_100"));
    CHECK(s.gold == g0 + 50);
    CHECK(!claimMission(s, "gold_100"));
    CHECK(s.gold == g0 + 50);
    CHECK(!claimMission(s, "yok"));
  }
  // Kalite ön ayarları artan kalitede daha fazla detay
  {
    const QualityPreset lo = presetFor(Quality::Low), hi = presetFor(Quality::High);
    CHECK(lo.chunksAhead < hi.chunksAhead);
    CHECK(!lo.fish && hi.fish);
    CHECK(lo.lodFrom < hi.lodFrom);
  }
  // Dosya yazma ve okuma
  {
    const std::string path = "urfa_save_test.tmp";
    CHECK(writeTextFile(path, "highScore=42\n"));
    std::string back;
    CHECK(readTextFile(path, back));
    CHECK(back == "highScore=42\n");
    std::remove(path.c_str());
    CHECK(!readTextFile("olmayan_dosya_xyz.tmp", back));
  }

  if (failures == 0) std::printf("OK: kayit, gorev, kalite testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
