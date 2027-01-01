#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../src/render/NormalMap.h"

using namespace urfa;

int main() {
  const int size = 128;
  const auto px = makeMasonryNormalMap(size);
  if (px.size() != static_cast<size_t>(size) * size * 4) return 1;
  int tilted = 0;
  for (size_t i = 0; i < px.size(); i += 4) {
    const float x = px[i] / 255.0f * 2.0f - 1.0f;
    const float y = px[i + 1] / 255.0f * 2.0f - 1.0f;
    const float z = px[i + 2] / 255.0f * 2.0f - 1.0f;
    const float len = std::sqrt(x * x + y * y + z * z);
    if (std::fabs(len - 1.0f) > 0.02f) return 2;  // kodlanmış normal birim olmalı
    if (z < 0.0f) return 3;                        // yüzeyin dışına bakmamalı
    if (std::fabs(x) + std::fabs(y) > 0.05f) ++tilted;
    if (px[i + 3] != 255) return 4;
  }
  // Derzler eğimli olmalı; tamamen düz harita kabul edilmez.
  if (tilted == 0) return 5;
  // Döşenebilirlik: sarma kenarı (son sütun -> ilk sütun) iç komşu farkları kadar sürekli olmalı.
  int maxAdj = 0;
  for (int y = 0; y < size; ++y)
    for (int x = 0; x + 1 < size; ++x) {
      const size_t a = (static_cast<size_t>(y) * size + x) * 4;
      const size_t b = a + 4;
      for (int c = 0; c < 2; ++c)
        maxAdj = std::max(maxAdj, std::abs(static_cast<int>(px[a + c]) - static_cast<int>(px[b + c])));
    }
  for (int y = 0; y < size; ++y) {
    const size_t a = (static_cast<size_t>(y) * size + size - 1) * 4;
    const size_t b = (static_cast<size_t>(y) * size + 0) * 4;
    for (int c = 0; c < 2; ++c)
      if (std::abs(static_cast<int>(px[a + c]) - static_cast<int>(px[b + c])) > maxAdj + 1) return 6;
  }
  std::puts("PASS: normal map birim, yuzeyin disina bakmiyor ve doseniyor");
  return 0;
}
