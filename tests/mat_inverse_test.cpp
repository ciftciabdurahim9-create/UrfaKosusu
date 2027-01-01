#include <cmath>
#include "../src/game/Math.h"

using namespace urfa;

int main() {
  const Mat4 vp = mul(perspective(0.95f, 1.5f, 0.1f, 200.0f),
                      lookAt(Vec3{3.0f, 4.0f, -6.0f}, Vec3{0.0f, 1.0f, 2.0f}, Vec3{0.0f, 1.0f, 0.0f}));
  const Mat4 inv = invert(vp);
  const Mat4 id = mul(vp, inv);
  for (int c = 0; c < 4; ++c)
    for (int r = 0; r < 4; ++r) {
      const float want = (r == c) ? 1.0f : 0.0f;
      if (std::fabs(id.m[c * 4 + r] - want) > 1e-3f) return 1;
    }
  return 0;
}
