#pragma once
#include <cstdint>
#include "SaveData.h"

namespace urfa {

// Kalite ayarına göre hedef kare hızı (Low: 30, Medium/High: 60).
int targetFpsFor(Quality q);

// Bu karede kalan bekleme süresi (ms). elapsedNs: karenin başından beri geçen süre.
// Hedef kare süresi dolmuşsa 0 döner; asla hedefin üstüne bekleme eklemez.
uint32_t frameDelayMs(uint64_t elapsedNs, int targetFps);

}  // namespace urfa
