#include <cmath>
#include <cstdio>
#include <vector>
#include "../src/world/Shapes.h"

using namespace urfa;

int main() {
  std::vector<Prim> all;
  for (int i = 0; i < kRegionCount * kChunksPerRegion; ++i) buildChunk(i, all, 0);
  int counts[4] = {0, 0, 0, 0};
  for (const auto& p : all) {
    ++counts[static_cast<int>(p.shape)];
    if (p.shape == Shape::Box) continue;
    int tris = 0;
    bool ok = true;
    emitShape(p, 9, [&](const Vec3* v, const Vec3*, float) {
      ++tris;
      for (int k = 0; k < 3; ++k) {
        ok = ok && std::isfinite(v[k].x) && std::fabs(v[k].x - p.center.x) <= p.half.x + 1e-3f &&
             std::fabs(v[k].y - p.center.y) <= p.half.y + 1e-3f &&
             std::fabs(v[k].z - p.center.z) <= p.half.z + 1e-3f;
      }
    });
    if (!ok || tris == 0) return std::puts("FAIL: shape sinir disi"), 1;
  }
  if (!counts[1] || !counts[2] || !counts[3]) return std::puts("FAIL: eksik sekil"), 1;
  int limbTris = 0;
  emitLimb(Vec3{0, 0, 0}, Vec3{0.1f, 0.3f, 0.1f}, 0.5f, [&](const Vec3*, const Vec3*) { ++limbTris; });
  if (limbTris != 64) return std::puts("FAIL: uzuv"), 1;
  std::printf("shapes OK: kutu %d kemer %d kubbe %d cati %d\n", counts[0], counts[1], counts[2], counts[3]);
  return 0;
}
