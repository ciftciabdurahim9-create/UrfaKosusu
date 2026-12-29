#include "FrameLimiter.h"

namespace urfa {

int targetFpsFor(Quality q) {
  return q == Quality::Low ? 30 : 60;
}

uint32_t frameDelayMs(uint64_t elapsedNs, int targetFps) {
  if (targetFps <= 0) return 0;
  const uint64_t budgetNs = 1000000000ull / static_cast<uint64_t>(targetFps);
  if (elapsedNs >= budgetNs) return 0;
  return static_cast<uint32_t>((budgetNs - elapsedNs) / 1000000ull);
}

}  // namespace urfa
