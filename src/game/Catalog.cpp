#include "Catalog.h"

namespace urfa {
namespace {
constexpr RunnerSpec kRunners[] = {
    {"urfa", "URFA KOŞUCUSU", 0, 1.00f, 1.00f},
    {"balikli", "BALIKLIGÖL YÜZÜCÜSÜ", 150, 0.97f, 1.25f},
    {"kale", "KALE MUHAFIZI", 300, 1.04f, 1.00f},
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
  if (!validIndex(index) || isRunnerOwned(s, index)) return false;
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

}  // namespace urfa
