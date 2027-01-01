#include "UrfaWorld.h"
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace urfa {
namespace {
constexpr float kStreetHalf = 4.2f;
constexpr float kWallX = 5.7f;
constexpr float kPoolX = -9.6f;

uint32_t hashInt(int i, uint32_t salt) {
  uint32_t h = static_cast<uint32_t>(i) * 2654435761u ^ (salt * 0x9E3779B9u);
  h ^= h >> 15;
  h *= 0x85EBCA6Bu;
  h ^= h >> 13;
  return h;
}

float frand(int i, uint32_t salt) {
  return static_cast<float>(hashInt(i, salt) & 0xFFFFu) / 65535.0f;
}
}  // namespace

int chunkAt(float z) { return static_cast<int>(std::floor(z / kChunkLen)); }

void buildBalikligolChunk(int i, std::vector<Prim>& o, int lod) {
  const float z0 = static_cast<float>(i) * kChunkLen;
  const float zc = z0 + kChunkLen * 0.5f;
  const float hl = kChunkLen * 0.5f;

  // Sokak zemini ve yan duvarlar
  const bool poolSideOpen = i >= 0 && i % 2 == 1;
  if (poolSideOpen) {
    o.push_back({{0.0f, -0.08f, zc}, {3.45f, 0.04f, hl}, Material::Water});
    for (float side : {-1.0f, 1.0f})
      o.push_back({{side * 4.23f, -0.3f, zc}, {0.77f, 0.3f, hl}, Material::Pavement});
  } else {
    o.push_back({{0.0f, -0.3f, zc}, {kStreetHalf + 0.8f, 0.3f, hl}, Material::Pavement});
  }
  for (float s : {-1.0f, 1.0f}) {
    const bool open = poolSideOpen && s * kPoolX > 0.0f;
    const float h = open ? 0.42f : 2.2f;
    o.push_back({{s * kWallX, h, zc}, {0.6f, h, hl}, Material::Stone});
    if (open) o.push_back({{s*kWallX, 0.88f, zc}, {0.72f,0.08f,hl}, Material::Stone});
  }

  // Staggered limestone paving joints, kept below the collision surface.
  if (lod == 0 && !poolSideOpen) {
    for (int row = 0; row < 10; ++row) {
      const float z = z0 + (row + 0.5f) * kChunkLen / 10.0f;
      o.push_back({{0.0f, 0.004f, z}, {4.15f, 0.004f, 0.012f}, Material::StoneDark});
      for (int col = -2; col <= 2; ++col) {
        const float x = col * 1.65f + (row % 2 ? 0.82f : 0.0f);
        o.push_back({{x, 0.004f, z + kChunkLen / 20.0f}, {0.012f, 0.004f, kChunkLen / 20.0f}, Material::StoneDark});
      }
    }
  }
  // Distant minaret silhouettes behind the street facade.
  if (i % 4 == 0) {
    const float x = 10.5f;
    const float z = z0 + 12.0f;
    o.push_back({{x, 4.5f, z}, {0.48f, 4.5f, 0.48f}, Material::Stone});
    o.push_back({{x, 7.1f, z}, {0.75f, 0.18f, 0.75f}, Material::StoneDark});
    for (int k = 0; k < 5; ++k) {
      const float w = 0.45f - k * 0.075f;
      o.push_back({{x, 9.2f + k * 0.32f, z}, {w, 0.17f, w}, Material::Stone});
    }
  }

  // Kemerli geçit: üç parçada bir
  if (i % 3 == 0) {
    for (float s : {-1.0f, 1.0f})
      o.push_back({{s * kStreetHalf, 2.5f, z0 + 1.0f}, {0.45f, 2.5f, 0.45f}, Material::Stone});
    for (int k = 0; k < 5; ++k) {
      const float x = -3.4f + static_cast<float>(k) * 1.7f;
      const float y = 5.2f + 0.5f * (1.0f - (x * x) / (3.4f * 3.4f));
      o.push_back({{x, y, z0 + 1.0f}, {0.5f, 0.3f, 0.45f}, Material::Stone});
    }
    if (lod == 0)  // kemer anahtar taşı
      o.push_back({{0.0f, 5.75f, z0 + 1.0f}, {0.3f, 0.2f, 0.5f}, Material::Stone});
  }

  // Dükkânlar: iki yuvada, iki yanda; tezgâh, tente, dükkân sırtı
  for (int s = 0; s < 2; ++s) {
    const float zs = z0 + 5.0f + static_cast<float>(s) * 10.0f + frand(i, 11u + s) * 1.5f;
    for (float side : {-1.0f, 1.0f}) {
      if (poolSideOpen && side*kPoolX > 0.0f) continue;
      o.push_back({{side * 4.1f, 0.5f, zs}, {0.4f, 0.5f, 0.8f}, Material::Wood});
      o.push_back({{side * 4.0f, 2.15f, zs}, {0.95f, 0.06f, 1.15f}, Material::Awning});
      if (lod == 0)
        o.push_back({{side * 5.2f, 1.5f, zs}, {0.3f, 1.5f, 0.8f}, Material::StoneDark});
    }
  }

  if (lod == 0) {
    for (float side : {-1.0f, 1.0f}) {
      if (poolSideOpen && side*kPoolX > 0.0f) continue;
      for (int k = 0; k < 4; ++k) {
        const float z = z0 + 3.0f + k * 6.0f;
        o.push_back({{side * 5.06f, 2.1f, z}, {0.07f, 2.1f, 0.20f}, Material::StoneDark});
        o.push_back({{side * 5.03f, 4.2f, z}, {0.16f, 0.12f, 0.36f}, Material::Stone});
      }
      o.push_back({{side * 5.04f, 3.65f, zc}, {0.10f, 0.10f, hl}, Material::StoneDark});
    }
  }

  // Duvar fenerleri
  for (int s = 0; s < 3 && lod == 0; ++s) {
    const float zl = z0 + 2.5f + static_cast<float>(s) * 8.0f;
    for (float side : {-1.0f, 1.0f})
      o.push_back({{side * 4.6f, 2.7f, zl}, {0.12f, 0.18f, 0.12f}, Material::Lantern});
  }

  // Balıklı havuz: çift parçalarda
  if (i % 2 == 1) {
    o.push_back({{kPoolX, -0.25f, zc}, {3.0f, 0.05f, hl - 1.0f}, Material::Water});
    for (float s : {-1.0f, 1.0f})
      o.push_back({{kPoolX + s * 3.3f, 0.1f, zc}, {0.3f, 0.25f, hl - 1.0f}, Material::Stone});
    for (float s : {-1.0f, 1.0f})
      o.push_back({{kPoolX, 0.1f, zc + s * (hl - 1.0f)}, {3.0f, 0.25f, 0.3f}, Material::Stone});
    // Colonnade behind the water, leaving the pool itself unobstructed.
    const float farX = kPoolX + std::copysign(3.3f,kPoolX);
    for (int k=0;k<6;++k) {
      const float z=z0+(k+0.5f)*kChunkLen/6.0f;
      o.push_back({{farX,1.7f,z},{0.24f,1.7f,0.24f},Material::Stone});
      o.push_back({{farX,3.35f,z},{0.38f,0.16f,0.38f},Material::Stone});
    }
    o.push_back({{farX,3.65f,zc},{0.45f,0.18f,hl},Material::Stone});
  }
}

void buildPoolFish(int i, float t, std::vector<Prim>& o) {
  if (i % 2 != 1 || regionOf(i) != Region::Balikligol) return;
  const float z0 = static_cast<float>(i) * kChunkLen;
  const float zc = z0 + kChunkLen * 0.5f;
  for (int k = 0; k < 3; ++k) {
    const float ph = static_cast<float>(k) * 2.1f;
    const float fx = kPoolX + 1.8f * std::sin(t * 0.6f + ph);
    const float fz = zc + 8.0f * std::sin(t * 0.35f + ph * 1.7f);
    const float fy = -0.12f + 0.03f * std::sin(t * 2.0f + ph);
    // Fish travel along Z, so the long body axis and tail must also follow Z.
    const float swim = std::cos(t * 0.35f + ph * 1.7f);
    const float yaw = swim >= 0.0f ? 1.0f : -1.0f;
    const float bob = 0.025f * std::sin(t * 3.2f + ph);
    o.push_back({{fx, fy, fz}, {0.12f, 0.075f, 0.34f}, Material::Fish});
    o.push_back({{fx, fy + 0.012f, fz - yaw * 0.25f}, {0.17f, 0.035f, 0.10f}, Material::Fish});
    o.push_back({{fx, fy + 0.085f + bob, fz + yaw * 0.02f}, {0.055f, 0.045f, 0.12f}, Material::Fish});
  }
}


// ---- Bölge üretimi ----------------------------------------------------------
namespace {

struct Style {
  Material floor, wall, roof, accent, awning;
  float hMin, hMax, wMin, wMax;
  int perSide;  // her yanda ev sayısı
};

Style styleOf(Region r) {
  switch (r) {
    case Region::Carsi:        return {Material::Pavement, Material::Stone, Material::Stone, Material::Wood, Material::Cloth, 3.0f, 5.0f, 2.2f, 3.2f, 2};
    case Region::Kale:         return {Material::Stone, Material::Basalt, Material::Basalt, Material::StoneDark, Material::Awning, 5.0f, 8.0f, 2.5f, 3.0f, 2};
    case Region::Gobeklitepe:  return {Material::Ground, Material::Stone, Material::Stone, Material::StoneDark, Material::Awning, 1.2f, 2.0f, 2.0f, 2.6f, 1};
    case Region::Harran:       return {Material::Ground, Material::Adobe, Material::Adobe, Material::Wood, Material::Awning, 2.5f, 4.0f, 2.0f, 3.0f, 2};
    case Region::Halfeti:      return {Material::Pavement, Material::Stone, Material::Clay, Material::Wood, Material::Awning, 3.0f, 6.0f, 2.2f, 3.0f, 3};
    case Region::GumrukHani:   return {Material::Pavement, Material::Stone, Material::Stone, Material::Wood, Material::Awning, 4.0f, 6.0f, 2.8f, 3.6f, 2};
    case Region::Bakircilar:   return {Material::Pavement, Material::Brick, Material::Brick, Material::Copper, Material::Copper, 3.0f, 4.5f, 2.2f, 3.0f, 2};
    case Region::Kizilkoyun:   return {Material::Ground, Material::Clay, Material::Clay, Material::Basalt, Material::Awning, 2.0f, 3.0f, 2.0f, 2.6f, 2};
    case Region::Balikligol:   break;
  }
  return {Material::Pavement, Material::Stone, Material::Stone, Material::Wood, Material::Awning, 3.0f, 5.0f, 2.5f, 3.0f, 2};
}

// Ev: gövde, düz çatı parapeti, sokağa bakan kapı, bazen pencere ve kemerli kapı üstü.
void addHouse(std::vector<Prim>& o, float x, float zc, float w, float d, float h, const Style& s,
              int i, uint32_t salt) {
  o.push_back({{x, h * 0.5f, zc}, {w * 0.5f, h * 0.5f, d * 0.5f}, s.wall});
  o.push_back({{x, h + 0.08f, zc}, {w * 0.5f + 0.05f, 0.08f, d * 0.5f + 0.05f}, s.roof});
  const float doorX = x - std::copysign(w * 0.5f + 0.02f, x);  // sokak yüzü
  o.push_back({{doorX, 0.9f, zc}, {0.03f, 0.9f, 0.3f}, s.accent});
  if (frand(i, salt) > 0.4f)
    o.push_back({{doorX, h * 0.6f, zc + d * 0.25f}, {0.03f, 0.25f, 0.25f}, Material::StoneDark});
  if (frand(i, salt + 1) > 0.5f)
    o.push_back({{doorX, 1.9f, zc}, {0.04f, 0.12f, 0.4f}, Material::Stone});
}

void addSideHouses(std::vector<Prim>& o, int i, float z0, const Style& s) {
  const float L = kChunkLen;
  for (float side : {-1.0f, 1.0f}) {
    for (int k = 0; k < s.perSide; ++k) {
      const uint32_t salt = 100u + static_cast<uint32_t>(k) * 7u + (side > 0 ? 3u : 0u);
      const float zc = z0 + (static_cast<float>(k) + 0.5f) * (L / static_cast<float>(s.perSide)) +
                       (frand(i, salt) - 0.5f) * 1.2f;
      const float w = s.wMin + frand(i, salt + 1) * (s.wMax - s.wMin);
      const float h = s.hMin + frand(i, salt + 2) * (s.hMax - s.hMin);
      const float d = 2.6f + frand(i, salt + 3) * 1.0f;
      addHouse(o, side * 5.6f, zc, w, d, h, s, i, salt + 4);
    }
  }
}

// Sokak üstü kemer (Balıklıgöl ile aynı biçim, bölge malzemesiyle)
void addStreetArch(std::vector<Prim>& o, float z0, Material m) {
  for (float s : {-1.0f, 1.0f})
    o.push_back({{s * kStreetHalf, 2.5f, z0 + 1.0f}, {0.45f, 2.5f, 0.45f}, m});
  for (int k = 0; k < 5; ++k) {
    const float x = -3.4f + static_cast<float>(k) * 1.7f;
    const float y = 5.2f + 0.5f * (1.0f - (x * x) / (3.4f * 3.4f));
    o.push_back({{x, y, z0 + 1.0f}, {0.5f, 0.3f, 0.45f}, m});
  }
}

void addRegionExtras(std::vector<Prim>& o, Region r, int i, float z0, bool detail) {
  const float zc = z0 + kChunkLen * 0.5f;
  const float hl = kChunkLen * 0.5f;
  switch (r) {
    case Region::Carsi:  // tezgâhlar ve kumaş tentesi
      if (detail)
        for (int s = 0; s < 2; ++s) {
          const float zs = z0 + 6.0f + static_cast<float>(s) * 12.0f + frand(i, 40u + s) * 2.0f;
          for (float side : {-1.0f, 1.0f}) {
            o.push_back({{side * 4.0f, 2.3f, zs}, {0.6f, 0.05f, 0.9f}, Material::Cloth});
            o.push_back({{side * 4.5f, 0.45f, zs}, {0.35f, 0.45f, 0.6f}, Material::Wood});
          }
        }
      if (i % 3 == 0 && !isRoofChunk(i)) addStreetArch(o, z0, Material::Stone);
      break;
    case Region::Kale:  // kule ve surlar
      for (float side : {-1.0f, 1.0f})
        o.push_back({{side * 4.6f, 1.0f, zc}, {0.3f, 1.0f, hl}, Material::Basalt});  // sur duvarı
      for (int s = 0; s < 2; ++s) {
        const float zt = z0 + 3.0f + static_cast<float>(s) * 15.0f;
        const float th = 4.5f + frand(i, 50u + s) * 2.5f;
        for (float side : {-1.0f, 1.0f}) {
          o.push_back({{side * 7.0f, th * 0.5f, zt}, {1.1f, th * 0.5f, 1.1f}, Material::Basalt});
          o.push_back({{side * 7.0f, th + 0.15f, zt}, {1.3f, 0.15f, 1.3f}, Material::StoneDark});
        }
      }
      break;
    case Region::Gobeklitepe:  // T biçimli dikili taşlar
      for (int k = 0; k < 4; ++k) {
        const float zt = z0 + 3.0f + static_cast<float>(k) * 6.0f;
        const float ph = 1.5f + frand(i, 60u + k) * 0.3f;
        for (float side : {-1.0f, 1.0f}) {
          o.push_back({{side * 4.0f, ph, zt}, {0.25f, ph, 0.25f}, Material::Stone});
          o.push_back({{side * 4.0f, ph * 2.0f + 0.1f, zt}, {0.6f, 0.15f, 0.2f}, Material::StoneDark});
        }
      }
      break;
    case Region::Harran:  // kil küpler
      if (detail)
        for (int s = 0; s < 2; ++s)
          for (float side : {-1.0f, 1.0f})
            o.push_back({{side * 3.8f, 0.25f, z0 + 5.0f + static_cast<float>(s) * 12.0f},
                         {0.2f, 0.25f, 0.2f}, Material::Clay});
      break;
    case Region::Halfeti:  // Fırat kenarı: su, teraslar ve taş yol
      o.push_back({{-9.5f, -0.25f, zc}, {2.5f, 0.05f, hl}, Material::Water});
      o.push_back({{-7.0f, 0.2f, zc}, {0.5f, 0.2f, hl}, Material::Stone});
      for (int st = 0; st < 3; ++st)
        o.push_back({{8.5f, 0.3f + static_cast<float>(st) * 0.6f, zc}, {1.0f, 0.3f, hl},
                     Material::StoneDark});
      if (detail && i % 3 == 0 && !isRoofChunk(i)) addStreetArch(o, z0, Material::Stone);
      break;
    case Region::GumrukHani:  // avlu, çeşme ve kemerli giriş
      o.push_back({{-9.5f, 0.3f, zc}, {1.2f, 0.3f, 1.2f}, Material::Stone});
      o.push_back({{-9.5f, 0.62f, zc}, {0.9f, 0.05f, 0.9f}, Material::Water});
      if (detail) {
        for (float side : {-1.0f, 1.0f})
          o.push_back({{side * 7.5f, 2.5f, z0 + 12.0f}, {0.5f, 2.5f, 0.5f}, Material::Stone});
      }
      if (i % 3 == 0 && !isRoofChunk(i)) addStreetArch(o, z0, Material::Stone);
      break;
    case Region::Bakircilar:  // bakır tentelar ve örslər
      for (int s = 0; s < 2; ++s) {
        const float zs = z0 + 8.0f + static_cast<float>(s) * 8.0f;
        for (float side : {-1.0f, 1.0f}) {
          o.push_back({{side * 4.0f, 2.3f, zs}, {0.6f, 0.05f, 0.8f}, Material::Copper});
          if (detail)
            o.push_back({{side * 4.3f, 0.35f, zs}, {0.3f, 0.35f, 0.2f}, Material::Wood});
        }
      }
      break;
    case Region::Kizilkoyun:  // oyma kaya mezarları
      for (int s = 0; s < 2; ++s) {
        const float zt = z0 + 6.0f + static_cast<float>(s) * 12.0f;
        const float rh = 2.5f + frand(i, 70u + s);
        for (float side : {-1.0f, 1.0f}) {
          o.push_back({{side * 7.0f, rh, zt}, {1.2f, rh, 2.0f}, Material::StoneDark});
          o.push_back({{side * 5.75f, 0.9f, zt}, {0.05f, 0.6f, 0.5f}, Material::Basalt});
        }
      }
      break;
    case Region::Balikligol:
      break;
  }
}

// Çatı geçidi: boşluklar arasında ahşap/kerpiç kaplı yüzey ve destek sütunları.
void addRoofWalk(std::vector<Prim>& o, int i, const Style& s) {
  const float z0 = static_cast<float>(i) * kChunkLen;
  auto segment = [&](float a, float b) {
    if (b <= a) return;
    const float h0 = roofSurfaceAt(a);
    const float h1 = roofSurfaceAt(b);
    o.push_back({{0.0f, (h0 + h1) * 0.5f - 0.15f, (a + b) * 0.5f},
                 {3.6f, 0.15f, (b-a)*0.5f}, s.roof, h1-h0});
    for (float p = a + 2.0f; p < b - 0.5f; p += 6.0f) {
      const float h = roofSurfaceAt(p) - 0.30f;
      if (h > 0.1f) for (float x : {-3.4f, 3.4f})
        o.push_back({{x,h*0.5f,p},{0.2f,h*0.5f,0.2f},s.wall});
    }
  };
  float a = z0;
  for (const auto& g : roofGapsOf(i)) {
    segment(a, g.z0);
    a = g.z1;
  }
  segment(a, z0+kChunkLen);
}

void buildRegionChunk(Region r, int i, std::vector<Prim>& o, int lod) {
  const float z0 = static_cast<float>(i) * kChunkLen;
  const float zc = z0 + kChunkLen * 0.5f;
  const Style s = styleOf(r);
  o.push_back({{0.0f, isRoofChunk(i) ? -0.32f : -0.3f, zc}, {5.0f, 0.3f, kChunkLen * 0.5f}, s.floor});
  // Çarşı and Harran use dedicated facade/rounded-house meshes in main.cpp.
  // Keep the generic box-house generator for the other regions only.
  if (r != Region::Carsi && r != Region::Harran)
    addSideHouses(o, i, z0, s);
  addRegionExtras(o, r, i, z0, lod == 0);
  if (isRoofChunk(i)) addRoofWalk(o, i, s);
  // Decorative street furniture stays outside the playable lanes.
  if (lod == 0) {
    for (float side : {-1.0f, 1.0f}) {
      for (int k = 0; k < 4; ++k) {
        const float z = z0 + 2.0f + k * 6.0f;
        o.push_back({{side * 4.75f, 0.07f, z}, {0.18f, 0.07f, 2.7f}, s.wall});
      }
      // Harran beehive houses are drawn as smooth elliptical meshes in main.cpp.
      if (r == Region::Carsi || r == Region::Bakircilar || r == Region::GumrukHani) {
        for (int k = 0; k < 2; ++k) {
          const float z = z0 + 5.0f + k * 12.0f;
          o.push_back({{side * 4.55f, 0.65f, z}, {0.32f, 0.08f, 0.75f}, Material::Wood});
          for (int j = 0; j < 3; ++j) {
            const float zz = z + (j - 1) * 0.42f;
            o.push_back({{side * 4.55f, 0.82f, zz}, {0.18f, 0.10f, 0.18f}, Material::Copper});
          }
          o.push_back({{side * 5.0f, 1.45f, z}, {0.05f, 0.7f, 0.65f}, Material::Cloth});
        }
      }
    }
  }
}

}  // namespace

Region regionOf(int chunk) {
  if (chunk < 0) return Region::Balikligol;
  return static_cast<Region>((chunk / kChunksPerRegion) % kRegionCount);
}

bool isRoofChunk(int c) {
  if (c < 0 || c % kChunksPerRegion >= 4) return false;
  const Region r = regionOf(c);
  return r == Region::Carsi || r == Region::Harran || r == Region::Halfeti || r == Region::Bakircilar;
}

float roofSurfaceAt(float z) {
  const int c = chunkAt(z);
  if (!isRoofChunk(c)) return 0.0f;
  const float u = std::clamp((z - c*kChunkLen)/kChunkLen, 0.0f, 1.0f);
  const int part = c % kChunksPerRegion;
  return part == 0 ? kRoofTop*u : part == 3 ? kRoofTop*(1.0f-u) : kRoofTop;
}

std::vector<RoofGap> roofGapsOf(int c) {
  // One clearly visible gap per 96 m sequence, with a full ramp on both sides.
  // 2.6 m is safely below minimum travel in one jump even at 0.5x speed.
  if (!isRoofChunk(c) || c % kChunksPerRegion != 1) return {};
  const float start = c*kChunkLen+12.0f;
  return {{start, start+2.6f}};
}

bool isRoofGapAt(float z) {
  const int c = chunkAt(z);
  const float start = c*kChunkLen+12.0f;
  return isRoofChunk(c) && c % kChunksPerRegion == 1 && z >= start && z < start+2.6f;
}

float poolWaveHeight(float x, float z, float t) {
  return 0.035f * (std::sin(x * 2.1f + t * 1.7f) + 0.6f * std::sin(z * 1.3f - t * 1.1f)) / 1.6f;
}

const char* regionName(Region r) {
  switch (r) {
    case Region::Balikligol: return "Balıklıgöl";
    case Region::Carsi: return "Urfa Çarşısı";
    case Region::Kale: return "Urfa Kalesi";
    case Region::Gobeklitepe: return "Göbeklitepe";
    case Region::Harran: return "Harran";
    case Region::Halfeti: return "Halfeti";
    case Region::GumrukHani: return "Gümrük Hanı";
    case Region::Bakircilar: return "Bakırcılar Çarşısı";
    case Region::Kizilkoyun: return "Kızılkoyun Nekropolü";
  }
  return "";
}

void buildChunk(int i, std::vector<Prim>& o, int lod) {
  const Region r = regionOf(i);
  if (r == Region::Balikligol) buildBalikligolChunk(i, o, lod);
  else buildRegionChunk(r, i, o, lod);
}

void buildPoolWaves(int i, float t, std::vector<Prim>& o) {
  if (i % 2 != 1 || regionOf(i) != Region::Balikligol) return;
  const float zc = static_cast<float>(i) * kChunkLen + kChunkLen * 0.5f;
  for (int ix = 0; ix < 4; ++ix) {
    const float x = kPoolX - 2.25f + static_cast<float>(ix) * 1.5f;
    for (int iz = 0; iz < 6; ++iz) {
      const float z = zc - 10.0f + static_cast<float>(iz) * 4.0f;
      o.push_back({{x, -0.2f + poolWaveHeight(x, z, t), z}, {0.74f, 0.012f, 1.95f}, Material::Water});
    }
  }
}

void buildPoolFishTails(int i, float t, std::vector<Prim>& o) {
  if (i % 2 != 1 || regionOf(i) != Region::Balikligol) return;
  const float z0 = static_cast<float>(i) * kChunkLen;
  const float zc = z0 + kChunkLen * 0.5f;
  for (int k = 0; k < 3; ++k) {
    const float ph = static_cast<float>(k) * 2.1f;
    const float fx = kPoolX + 1.8f * std::sin(t * 0.6f + ph);
    const float fz = zc + 8.0f * std::sin(t * 0.35f + ph * 1.7f);
    const float fy = -0.12f + 0.03f * std::sin(t * 2.0f + ph);
    const float dir = std::cos(t * 0.35f + ph * 1.7f) >= 0.0f ? -1.0f : 1.0f;
    const float wag = 0.07f * std::sin(t * 7.0f + ph);
    // Tail fin trails behind the swimming direction and gently oscillates.
    o.push_back({{fx + wag, fy, fz + dir * 0.43f}, {0.10f, 0.075f, 0.16f}, Material::Fish});
  }
}

}  // namespace urfa