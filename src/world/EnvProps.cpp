#include "EnvProps.h"
#include <cmath>
#include <cstdint>

namespace urfa {
namespace {

uint32_t hashI(int i, uint32_t salt) {
  uint32_t h = static_cast<uint32_t>(i) * 2654435761u ^ (salt * 0x9E3779B9u);
  h ^= h >> 15;
  h *= 0x85EBCA6Bu;
  h ^= h >> 13;
  return h;
}

float frandI(int i, uint32_t salt) {
  return static_cast<float>(hashI(i, salt) & 0xFFFFu) / 65535.0f;
}

// Landmark modeli çift chunk'larda çizilir (drawLandmarks ile aynı kural).
bool landmarkChunk(int c) {
  const Region r = regionOf(c);
  return c % 2 == 0 && (r == Region::Carsi || r == Region::Kale || r == Region::Harran);
}

}  // namespace

const char* envPropPath(EnvProp p) {
  switch (p) {
    case EnvProp::Palm: return "models/env/palm.glb";
    case EnvProp::Cart: return "models/env/cart.glb";
    case EnvProp::Jar: return "models/env/jar.glb";
    case EnvProp::Count: break;
  }
  return "";
}

bool buildEnvModel(const std::vector<uint8_t>& glb, EnvModel& out, std::string& err) {
  ModelData m;
  if (!loadGlb(glb, m, err)) return false;
  std::vector<Mat4> globals;
  evaluateGlobals(m, -1, 0.0f, globals);
  skinModel(m, globals, out.tris);
  if (out.tris.empty()) {
    err = "model icinde ucgen yok";
    return false;
  }
  out.colors.clear();
  out.surfaces.clear();
  for (const SkinnedTri& t : out.tris) {
    Color c{0.8f, 0.8f, 0.8f};
    PbrSurface s{0.0f, 0.9f, false};
    if (t.material >= 0 && t.material < static_cast<int>(m.materials.size())) {
      const MaterialInfo& mi = m.materials[t.material];
      c = Color{mi.base[0], mi.base[1], mi.base[2]};
      s = PbrSurface{mi.metallic, mi.roughness, false};
    }
    out.colors.push_back(c);
    out.surfaces.push_back(s);
  }
  out.ok = true;
  return true;
}

void placeEnvProps(int c, std::vector<EnvPlacement>& out) {
  if (regionOf(c) == Region::Balikligol || landmarkChunk(c)) return;
  const float z0 = static_cast<float>(c) * kChunkLen;
  for (int s = 0; s < 2; ++s) {        // iki yan
    for (int k = 0; k < 2; ++k) {      // yan başına en çok iki yuva (chunk'ın yarısı başına bir)
      const uint32_t salt = 300u + static_cast<uint32_t>(s * 2 + k) * 13u;
      if (frandI(c, salt) > 0.55f) continue;  // yaklaşık %55 doluluk
      const float side = s == 0 ? -1.0f : 1.0f;
      EnvPlacement p;
      p.prop = static_cast<EnvProp>(hashI(c, salt + 1) % kEnvPropCount);
      const float along = (static_cast<float>(k) + 0.5f + (frandI(c, salt + 3) - 0.5f) * 0.6f) * (kChunkLen * 0.5f);
      p.pos = Vec3{side * (10.5f + 1.5f * frandI(c, salt + 2)), kEnvGroundY, z0 + along};
      p.yaw = 6.2831853f * frandI(c, salt + 4);
      out.push_back(p);
    }
  }
}

}  // namespace urfa
