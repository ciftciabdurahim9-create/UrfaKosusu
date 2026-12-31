#pragma once
#include "SaveData.h"

namespace urfa {

// Koşucu katalogu. Her koşucunun oyun etkisi vardır (hız ve altın çarpanı).
struct RunnerSpec {
  const char* id;
  const char* name;
  int cost;        // altın bedeli (0: başlangıçta sahip)
  float speedMul;  // koşu hızı çarpanı
  float coinMul;   // altın kazanç çarpanı
  float jumpMul, swimMul;
  bool armor;
};

int runnerCount();
bool buyOutfit(SaveData& s, int index);
bool selectOutfit(SaveData& s, int index);
bool buyBoostUpgrade(SaveData& s);
int boostUpgradeCost(const SaveData& s);
const char* outfitName(int index);
const RunnerSpec& runnerSpec(int index);  // geçersiz indekste ilk koşucuyu döner
bool isRunnerOwned(const SaveData& s, int index);
int ownedRunnerCount(const SaveData& s);
// Altınla satın alır. Sahipse, yetersiz altınsa veya geçersizse false döner.
bool buyRunner(SaveData& s, int index);
// Yalnızca sahip olunan koşucu seçilebilir.
bool selectRunner(SaveData& s, int index);
const RunnerSpec& selectedRunner(const SaveData& s);

}  // namespace urfa
