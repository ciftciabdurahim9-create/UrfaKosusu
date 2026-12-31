#include "../src/render/TreeMesh.h"
#include <cstdio>

using namespace urfa;

int main() {
  if (treeLod(24*24, false) != 0 || treeLod(30*30, false) != 1 ||
      treeLod(30*30, true) != 0 || treeLod(79*79, false) != -1 ||
      treeLod(90*90, true) != 1 || treeLod(136*136, true) != -1) return 1;
  for (bool distant : {false,true}) {
    const auto mesh = makeTreeMesh(distant);
    if (mesh.size() != 3u*(distant ? 38u : 110u)) return 2;
    int top = 0, bottom = 0;
    for (size_t i = 0; i < mesh.size(); i += 3) {
      const auto& a = mesh[i];
      const auto& b = mesh[i+1];
      const auto& c = mesh[i+2];
      const Vec3 face = cross(b.position-a.position, c.position-a.position);
      if (!(dot(face,a.normal+b.normal+c.normal) > 1e-5f)) return 3;
      for (const auto& v : {a,b,c}) {
        if (!(std::abs(dot(v.normal,v.normal)-1.f) < 1e-5f)) return 4;
        if (v.normal.y > 0.999f) ++top;
        if (v.normal.y < -0.999f) ++bottom;
      }
    }
    if (top != 3*(distant ? 5 : 8) || top != bottom) return 5;
  }
  std::puts("PASS: tree LOD, winding, normals and closed canopy poles");
}
