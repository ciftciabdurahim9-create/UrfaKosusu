#include "NormalMap.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace urfa {
namespace {

float hash01(int x, int y) {
  uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return static_cast<float>((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f;
}

int wrap(int v, int n) { return ((v % n) + n) % n; }

// Sıra yüksekliği n/8, sıra başına 4 blok; sıralar yarım blok kaydırmalı.
// Derzler düşük, blok yüzeyleri hafif rastgele yükseklikli.
float height(int x, int y, int n) {
  x = wrap(x, n);
  y = wrap(y, n);
  const int rowH = n / 8;
  const int blockW = n / 4;
  const int row = y / rowH;
  const int shift = (row % 2) * (blockW / 2);
  const int xs = (x + shift) % n;
  const int col = xs / blockW % 4;
  const int ix = xs % blockW;
  const int iy = y % rowH;
  const int edge = std::min(std::min(ix, blockW - 1 - ix), std::min(iy, rowH - 1 - iy));
  const float chamfer = std::min(1.0f, static_cast<float>(edge) / 6.0f);
  const float blockLift = 0.05f * hash01(row * 4 + col, 7919);
  const float grain = 0.02f * (hash01(x, y) - 0.5f);
  return chamfer * (1.0f + blockLift + grain);
}

}  // namespace

std::vector<unsigned char> makeMasonryNormalMap(int size) {
  const int n = std::max(8, (size / 8) * 8);  // sıra sayısı tam olsun
  std::vector<unsigned char> out(static_cast<size_t>(n) * n * 4);
  const float strength = 3.0f;
  for (int y = 0; y < n; ++y) {
    for (int x = 0; x < n; ++x) {
      const float dhdx = 0.5f * (height(x + 1, y, n) - height(x - 1, y, n));
      const float dhdy = 0.5f * (height(x, y + 1, n) - height(x, y - 1, n));
      float nx = -dhdx * strength, ny = -dhdy * strength, nz = 1.0f;
      const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
      nx /= len;
      ny /= len;
      nz /= len;
      const size_t i = (static_cast<size_t>(y) * n + x) * 4;
      out[i + 0] = static_cast<unsigned char>(std::lround((nx * 0.5f + 0.5f) * 255.0f));
      out[i + 1] = static_cast<unsigned char>(std::lround((ny * 0.5f + 0.5f) * 255.0f));
      out[i + 2] = static_cast<unsigned char>(std::lround((nz * 0.5f + 0.5f) * 255.0f));
      out[i + 3] = 255;
    }
  }
  return out;
}

}  // namespace urfa
