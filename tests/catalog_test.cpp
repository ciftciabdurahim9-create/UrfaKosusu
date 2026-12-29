#include <cstdio>
#include <string>
#include "../src/game/Catalog.h"
#include "../src/game/GameLogic.h"
#include "../src/game/SaveData.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                  \
  do {                                                               \
    if (!(cond)) {                                                   \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
      ++failures;                                                    \
    }                                                                \
  } while (0)

int main() {
  // Katalog ve başlangıç sahipliği
  CHECK(runnerCount() == 3);
  SaveData s = defaultSave();
  CHECK(isRunnerOwned(s, 0));
  CHECK(!isRunnerOwned(s, 1));
  CHECK(ownedRunnerCount(s) == 1);
  CHECK(selectedRunner(s).id == std::string("urfa"));

  // Geçersiz indeksler güvenli
  CHECK(!isRunnerOwned(s, -1) && !isRunnerOwned(s, 99));
  CHECK(runnerSpec(99).id == std::string("urfa"));
  CHECK(!buyRunner(s, 99) && !selectRunner(s, 99));

  // Yetersiz altınla satın alınamaz
  s.gold = 149;
  CHECK(!buyRunner(s, 1));
  CHECK(s.gold == 149 && !isRunnerOwned(s, 1));

  // Yeterli altınla satın alınır; bedel düşer
  s.gold = 400;
  CHECK(buyRunner(s, 1));
  CHECK(s.gold == 250);
  CHECK(isRunnerOwned(s, 1));
  CHECK(!buyRunner(s, 1));  // ikinci kez satın alınamaz
  CHECK(s.gold == 250);

  // Sahip olunmayan seçilemez; sahip olunan seçilir
  CHECK(!selectRunner(s, 2));
  CHECK(selectedRunner(s).id == std::string("urfa"));
  CHECK(selectRunner(s, 1));
  CHECK(selectedRunner(s).id == std::string("balikli"));

  // Kayıt gidiş-dönüşü: seçim ve sahiplik korunur
  SaveData r;
  CHECK(deserialize(serialize(s), r));
  CHECK(r.selectedRunner == 1);
  CHECK(isRunnerOwned(r, 1) && !isRunnerOwned(r, 2));

  // Bozuk kayıt: 0. koşucu her zaman sahip; seçim aralığa sıkıştırılır
  SaveData c;
  CHECK(deserialize("owned=0\nrunner=77\n", c));
  CHECK(isRunnerOwned(c, 0));
  CHECK(c.selectedRunner == 2);
  CHECK(selectedRunner(c).id == std::string("urfa"));  // 2. koşucu sahip değil: varsayılana düşer

  // Koşucu çarpanları oyun mantığına bağlanır ve sınırlanır
  GameLogic g;
  g.setRunnerModifiers(1.04f, 1.25f);
  CHECK(g.goldEarned() == 0);  // altın toplanmadan kazanç 0
  g.setRunnerModifiers(9.0f, 9.0f);  // aşırı değerler sınırlanır
  g.reset();
  CHECK(g.goldEarned() == 0);

  if (failures == 0) std::printf("OK: katalog ve kayit testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
