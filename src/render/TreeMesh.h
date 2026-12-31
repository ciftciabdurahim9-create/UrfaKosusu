#pragma once
#include "../game/Math.h"
#include <vector>

namespace urfa {

struct TreeVertex {
  Vec3 position, normal;
  Color color;
};

// Rotation in the XZ plane. Translation and rotation fit in one attribute.
struct TreeInstance {
  float x, z, cosine, sine;
};
static_assert(sizeof(TreeInstance) == 4 * sizeof(float));

inline int treeLod(float distanceSquared, bool detail) {
  const float limit = detail ? 135.f : 78.f;
  const float nearEnd = detail ? 48.f : 25.f;
  if (distanceSquared > limit * limit) return -1;
  return distanceSquared > nearEnd * nearEnd ? 1 : 0;
}

// Built once per GL context. Both levels keep the same crown centres and height.
inline std::vector<TreeVertex> makeTreeMesh(bool distant) {
  std::vector<TreeVertex> mesh;
  const Color bark{0.36f, 0.23f, 0.12f};
  auto radial = [](int i, int count) {
    const float a = (i % count) * 6.2831853f / count;
    return Vec3{std::cos(a), 0, std::sin(a)};
  };
  const Vec3 top{0, 2.9f, 0};
  const int sides = distant ? 4 : 7;
  for (int i = 0; i < sides; ++i) {
    const Vec3 a = radial(i, sides), b = radial(i+1, sides);
    const TreeVertex loA{a*0.19f, a, bark}, loB{b*0.19f, b, bark};
    const TreeVertex hiA{top+a*0.11f, a, bark}, hiB{top+b*0.11f, b, bark};
    // Ends are inside the pavement and the crown.
    mesh.insert(mesh.end(), {loA, hiA, hiB, loA, hiB, loB});
  }

  const int sectors = distant ? 5 : 8;
  const int rings = distant ? 2 : 3;
  for (int j = 0; j < 3; ++j) {
    const float angle = 2.4f*j;
    const Vec3 center{0.58f*std::cos(angle), 3.f+0.42f*j, 0.58f*std::sin(angle)};
    const float rx = 0.98f-0.10f*j, ry = 0.88f-0.06f*j;
    const Color color{0.18f+0.04f*j, 0.36f+0.045f*j, 0.11f};
    auto vertex = [&](int ring, int i) -> TreeVertex {
      const float lat = (float(ring)/rings-0.5f)*3.14159265f;
      const float radius = (ring == 0 || ring == rings) ? 0.f : std::cos(lat);
      const Vec3 d = radial(i, sectors)*radius + Vec3{0, std::sin(lat), 0};
      return {center+Vec3{rx*d.x, ry*d.y, rx*d.z},
              normalize({d.x/rx, d.y/ry, d.z/rx}), color};
    };
    for (int r = 0; r < rings; ++r) {
      for (int i = 0; i < sectors; ++i) {
        const auto a = vertex(r,i), b = vertex(r,i+1);
        const auto c = vertex(r+1,i), d = vertex(r+1,i+1);
        // One triangle at each pole, two across a full quad.
        if (r != 0) mesh.insert(mesh.end(), {a,d,b});
        if (r+1 != rings) mesh.insert(mesh.end(), {a,c,d});
      }
    }
  }
  return mesh;
}

}  // namespace urfa
