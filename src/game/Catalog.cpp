#include "Catalog.h"

namespace urfa {
namespace {
constexpr RunnerSpec kRunners[] = {
    {"urfa", "URFA KOŞUCUSU", 0, 1.00f, 1.00f, 1.00f, 1.00f, false},
    {"balikli", "BALIKLIGÖL YÜZÜCÜSÜ", 150, 0.97f, 1.25f, 1.00f, 1.20f, false},
    {"kale", "KALE MUHAFIZI", 0, 1.04f, 1.00f, 1.10f, 1.00f, true},
};
constexpr int kCount = static_cast<int>(sizeof(kRunners) / sizeof(kRunners[0]));

bool validIndex(int i) { return i >= 0 && i < kCount; }
}  // namespace

int runnerCount() { return kCount; }

const RunnerSpec& runnerSpec(int index) {
  return kRunners[validIndex(index) ? index : 0];
}

bool isRunnerOwned(const SaveData& s, int index) {
  if (!validIndex(index)) return false;
  return (s.ownedRunners >> index) & 1u;
}

int ownedRunnerCount(const SaveData& s) {
  int n = 0;
  for (int i = 0; i < kCount; ++i) n += isRunnerOwned(s, i) ? 1 : 0;
  return n;
}

bool buyRunner(SaveData& s, int index) {
  if (!validIndex(index) || index == 2 || isRunnerOwned(s, index)) return false;
  const RunnerSpec& spec = kRunners[index];
  if (s.gold < spec.cost) return false;
  s.gold -= spec.cost;
  s.ownedRunners |= 1u << index;
  return true;
}

bool selectRunner(SaveData& s, int index) {
  if (!isRunnerOwned(s, index)) return false;
  s.selectedRunner = index;
  return true;
}

const RunnerSpec& selectedRunner(const SaveData& s) {
  return runnerSpec(isRunnerOwned(s, s.selectedRunner) ? s.selectedRunner : 0);
}

const char* outfitName(int index) {
  constexpr const char* names[] = {"GELENEKSEL", "TURKUAZ KUŞAK", "İSOT KIRMIZISI"};
  return index >= 0 && index < 3 ? names[index] : names[0];
}
bool buyOutfit(SaveData& s, int index) {
  if (index < 1 || index > 2 || (s.ownedOutfits & (1u << index))) return false;
  const int cost = 80 + 40 * index;
  if (s.gold < cost) return false;
  s.gold -= cost; s.ownedOutfits |= 1u << index; return true;
}
bool selectOutfit(SaveData& s, int index) {
  if (index < 0 || index >= 3 || !(s.ownedOutfits & (1u << index))) return false;
  s.selectedOutfit = index; return true;
}
int boostUpgradeCost(const SaveData& s) { return 100 + 80 * s.boostLevel; }
bool buyBoostUpgrade(SaveData& s) {
  if (s.boostLevel >= 3 || s.gold < boostUpgradeCost(s)) return false;
  s.gold -= boostUpgradeCost(s); ++s.boostLevel; return true;
}
}  // namespace urfa
