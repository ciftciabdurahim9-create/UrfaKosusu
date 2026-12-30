#include "UrfaWorld.h"
#include <cmath>
#include <cstdint>

namespace urfa {
namespace {
constexpr float kStreetHalf = 4.2f;
constexpr float kWallX = 5.7f;
constexpr float kPoolX = -9.6f;
constexpr float kLaneMarkX = 1.1f;  // 3 şeritli yolun iç sınırları (şerit genişliği 2.2)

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

// Sokağa bakan kemerli açıklık: koyu niş, iki üzengi taşı, kilit taşı (pencerede ayrıca denizlik).
void addArch(std::vector<Prim>& o, float fx, float y0, float z, float hw, float h, bool window) {
  const float top = y0 + h;
  if (window) {
    o.push_back({{fx, y0 + h * 0.5f, z}, {0.03f, h * 0.5f, hw}, Material::Shadow});
    o.push_back({{fx, y0 - 0.05f, z}, {0.12f, 0.05f, hw + 0.10f}, Material::StoneDark});
  }
  if (window) {  // ahşap doğrama: orta dikme, yatay kayıt, taş söveler
    o.push_back({{fx, y0 + h * 0.5f, z}, {0.06f, h * 0.5f, 0.025f}, Material::Wood});
    o.push_back({{fx, y0 + h * 0.55f, z}, {0.06f, 0.025f, hw}, Material::Wood});
    for (float side : {-1.0f, 1.0f})
      o.push_back({{fx, y0 + h * 0.5f, z + side * (hw + 0.05f)}, {0.09f, h * 0.5f, 0.05f}, Material::Stone});
  }
  o.push_back({{fx, top + 0.15f, z}, {0.10f, 0.17f, hw + 0.12f}, Material::Stone, Shape::Arch});
}

// Harran konik kubbe evi: küp gövde üstünde daralan kerpiç halkalar.
void addBeehive(std::vector<Prim>& o, float x, float z) {
  o.push_back({{x, 1.1f, z}, {1.5f, 1.1f, 1.5f}, Material::Adobe});
  o.push_back({{x, 3.5f, z}, {1.45f, 1.3f, 1.45f}, Material::Adobe, Shape::Dome});
  o.push_back({{x, 0.7f, z - 1.52f}, {0.35f, 0.7f, 0.04f}, Material::Shadow});
  o.push_back({{x, 1.5f, z - 1.55f}, {0.5f, 0.2f, 0.08f}, Material::Wood, Shape::Arch});
}

// Balıklıgöl kıyısı: kemerli revak ve kubbeli köşk.
void addRevak(std::vector<Prim>& o, float z0) {
  for (int k = 0; k < 5; ++k) {
    const float z = z0 + 3.0f + static_cast<float>(k) * 4.5f;
    o.push_back({{-12.4f, 1.1f, z}, {0.22f, 1.1f, 0.22f}, Material::Stone});
    if (k < 4) {
      addArch(o, -12.4f, 0.0f, z + 2.25f, 2.0f, 2.1f, false);
      o.push_back({{-12.4f, 2.55f, z + 2.25f}, {0.3f, 0.2f, 2.25f}, Material::Stone});
    }
  }
  o.push_back({{-11.9f, 3.35f, z0 + 12.0f}, {1.2f, 0.6f, 1.2f}, Material::StoneDark, Shape::Dome});
}

// Urfa Kalesi'nin iki yüksek sütunu.
void addCastleColumns(std::vector<Prim>& o, float z0) {
  o.push_back({{-10.5f, 1.5f, z0 + 12.0f}, {2.4f, 1.5f, 8.0f}, Material::StoneDark});
  for (float dz : {-2.5f, 2.5f}) {
    o.push_back({{-10.0f, 8.0f, z0 + 12.0f + dz}, {0.55f, 5.0f, 0.55f}, Material::Stone});
    o.push_back({{-10.0f, 13.25f, z0 + 12.0f + dz}, {0.85f, 0.35f, 0.85f}, Material::Stone});
  }
}

// Yol şeritleri: iki şerit sınırı (x = ±1.1) boyunca kesikli boya. Her chunk kendi şeridini çizer,
// böylece yol kameranın önünde sonsuz uzanır.
void addRoadMarks(std::vector<Prim>& o, int i) {
  const float z0 = static_cast<float>(i) * kChunkLen;
  for (float x : {-kLaneMarkX, kLaneMarkX})
    for (int k = 0; k < 4; ++k)
      o.push_back({{x, 0.01f, z0 + 3.0f + static_cast<float>(k) * 6.0f}, {0.06f, 0.01f, 1.5f}, Material::Trim});
}

}  // namespace

int chunkAt(float z) { return static_cast<int>(std::floor(z / kChunkLen)); }

void buildBalikligolChunk(int i, std::vector<Prim>& o, int lod) {
  const float z0 = static_cast<float>(i) * kChunkLen;
  const float zc = z0 + kChunkLen * 0.5f;
  const float hl = kChunkLen * 0.5f;

  // Sokak zemini ve yan duvarlar
  o.push_back({{0.0f, -0.3f, zc}, {kStreetHalf + 0.8f, 0.3f, hl}, Material::Pavement});
  for (float s : {-1.0f, 1.0f})
    o.push_back({{s * kWallX, 2.2f, zc}, {0.6f, 2.2f, hl}, Material::Stone});

  for (float s : {-1.0f, 1.0f}) {
    o.push_back({{s * kWallX, 4.52f, zc}, {0.75f, 0.12f, hl}, Material::StoneDark});  // harpuşta
    for (int k = 0; k < 3 && lod == 0; ++k)
      addArch(o, s * (kWallX - 0.62f), 2.5f, z0 + 6.5f + static_cast<float>(k) * 6.0f, 0.42f, 0.8f, true);
  }

  // Kemerli geçit: üç parçada bir
  if (i % 3 == 0) {
    for (float s : {-1.0f, 1.0f})
      o.push_back({{s * kStreetHalf, 1.6f, z0 + 1.0f}, {0.45f, 1.6f, 0.45f}, Material::Stone});
    o.push_back({{0.0f, 3.15f, z0 + 1.0f}, {4.65f, 0.55f, 0.45f}, Material::Stone, Shape::Arch});
  }

  // Dükkânlar: iki yuvada, iki yanda; tezgâh, tente, dükkân sırtı
  for (int s = 0; s < 2; ++s) {
    const float zs = z0 + 5.0f + static_cast<float>(s) * 10.0f + frand(i, 11u + s) * 1.5f;
    for (float side : {-1.0f, 1.0f}) {
      o.push_back({{side * 4.1f, 0.5f, zs}, {0.4f, 0.5f, 0.8f}, Material::Wood});
      o.push_back({{side * 4.0f, 2.15f, zs}, {0.95f, 0.06f, 1.15f}, Material::Awning});
      if (lod == 0)
        o.push_back({{side * 5.2f, 1.5f, zs}, {0.3f, 1.5f, 0.8f}, Material::StoneDark});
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
    if (lod == 0) addRevak(o, z0);
    o.push_back({{kPoolX, -0.25f, zc}, {3.0f, 0.05f, hl - 1.0f}, Material::Water});
    for (float s : {-1.0f, 1.0f})
      o.push_back({{kPoolX + s * 3.3f, 0.1f, zc}, {0.3f, 0.25f, hl - 1.0f}, Material::Stone});
    for (float s : {-1.0f, 1.0f})
      o.push_back({{kPoolX, 0.1f, zc + s * (hl - 1.0f)}, {3.0f, 0.25f, 0.3f}, Material::Stone});
    for (int k = 0; k < 3 && lod == 0; ++k)
      o.push_back({{kPoolX, 1.2f, z0 + 4.0f + static_cast<float>(k) * 8.0f},
                   {0.3f, 1.2f, 0.3f}, Material::Stone});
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
    o.push_back({{fx, fy, fz}, {0.35f, 0.1f, 0.12f}, Material::Fish});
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
              int i, uint32_t salt, bool detail) {
  o.push_back({{x, h * 0.5f, zc}, {w * 0.5f, h * 0.5f, d * 0.5f}, s.wall});
  o.push_back({{x, h + 0.08f, zc}, {w * 0.5f + 0.05f, 0.08f, d * 0.5f + 0.05f}, s.roof});
  const float doorX = x - std::copysign(w * 0.5f + 0.02f, x);  // sokak yüzü
  o.push_back({{doorX, 0.9f, zc}, {0.03f, 0.9f, 0.3f}, s.accent});
  if (!detail) return;
  if (s.roof == Material::Clay && h > 3.5f) {  // kiremit beşik çatı
    o.push_back({{x, h + 0.55f, zc}, {w * 0.5f + 0.2f, 0.4f, d * 0.5f + 0.1f}, Material::Clay, Shape::Roof});
  } else {  // düz damlı Urfa evi: taş korkuluk dişleri
    for (int k = -1; k <= 1; ++k)
      o.push_back({{doorX, h + 0.3f, zc + static_cast<float>(k) * d * 0.36f}, {0.12f, 0.15f, d * 0.11f}, s.wall});
  }
  const float toStreet = x > 0 ? -1.0f : 1.0f;
  o.push_back({{x + toStreet * 0.06f, h - 0.12f, zc}, {w * 0.5f + 0.08f, 0.07f, d * 0.5f}, Material::StoneDark});  // saçak
  addArch(o, doorX, 0.0f, zc, 0.36f, 1.8f, false);
  if (h > 2.9f) addArch(o, doorX, h * 0.52f, zc + (frand(i, salt) - 0.5f) * d * 0.5f, 0.28f, 0.55f, true);
}

void addSideHouses(std::vector<Prim>& o, int i, float z0, const Style& s, bool detail) {
  const float L = kChunkLen;
  for (float side : {-1.0f, 1.0f}) {
    for (int k = 0; k < s.perSide; ++k) {
      const uint32_t salt = 100u + static_cast<uint32_t>(k) * 7u + (side > 0 ? 3u : 0u);
      const float zc = z0 + (static_cast<float>(k) + 0.5f) * (L / static_cast<float>(s.perSide)) +
                       (frand(i, salt) - 0.5f) * 1.2f;
      const float w = s.wMin + frand(i, salt + 1) * (s.wMax - s.wMin);
      const float h = s.hMin + frand(i, salt + 2) * (s.hMax - s.hMin);
      const float d = 2.6f + frand(i, salt + 3) * 1.0f;
      addHouse(o, side * 5.6f, zc, w, d, h, s, i, salt + 4, detail);
    }
  }
}

// Sokak üstü kemer (Balıklıgöl ile aynı biçim, bölge malzemesiyle)
void addStreetArch(std::vector<Prim>& o, float z0, Material m) {
  for (float s : {-1.0f, 1.0f})
    o.push_back({{s * kStreetHalf, 1.6f, z0 + 1.0f}, {0.45f, 1.6f, 0.45f}, m});
  o.push_back({{0.0f, 3.15f, z0 + 1.0f}, {4.65f, 0.55f, 0.45f}, m, Shape::Arch});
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
      if (i % 3 == 0) addStreetArch(o, z0, Material::Stone);
      break;
    case Region::Kale:  // kule ve surlar
      if (i % 3 == 1) addCastleColumns(o, z0);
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
        for (float side : {-1.0f, 1.0f}) addBeehive(o, side * 9.0f, z0 + (side < 0 ? 7.0f : 17.0f));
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
      if (detail && i % 3 == 0) addStreetArch(o, z0, Material::Stone);
      break;
    case Region::GumrukHani:  // avlu, çeşme ve kemerli giriş
      o.push_back({{-9.5f, 0.3f, zc}, {1.2f, 0.3f, 1.2f}, Material::Stone});
      o.push_back({{-9.5f, 0.62f, zc}, {0.9f, 0.05f, 0.9f}, Material::Water});
      if (detail) {
        for (float side : {-1.0f, 1.0f})
          o.push_back({{side * 7.5f, 2.5f, z0 + 12.0f}, {0.5f, 2.5f, 0.5f}, Material::Stone});
      }
      if (i % 3 == 0) addStreetArch(o, z0, Material::Stone);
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
  const float top = kRoofTop;
  auto segment = [&](float a, float b) {
    if (b - a < 0.2f) return;
    o.push_back({{0.0f, top - 0.15f, (a + b) * 0.5f}, {3.6f, 0.15f, (b - a) * 0.5f}, s.roof});
    for (float p = a + 1.0f; p < b - 0.5f; p += 6.0f)
      for (float x : {-3.4f, 3.4f})
        o.push_back({{x, top * 0.5f, p}, {0.2f, top * 0.5f, 0.2f}, s.wall});
  };
  float a = static_cast<float>(i) * kChunkLen;
  for (const auto& g : roofGapsOf(i)) {
    segment(a, g.z0);
    a = g.z1;
  }
  segment(a, static_cast<float>(i) * kChunkLen + kChunkLen);
}

void buildRegionChunk(Region r, int i, std::vector<Prim>& o, int lod) {
  const float z0 = static_cast<float>(i) * kChunkLen;
  const float zc = z0 + kChunkLen * 0.5f;
  const Style s = styleOf(r);
  o.push_back({{0.0f, -0.3f, zc}, {5.0f, 0.3f, kChunkLen * 0.5f}, s.floor});
  addSideHouses(o, i, z0, s, lod == 0);
  addRegionExtras(o, r, i, z0, lod == 0);
  if (isRoofChunk(i)) addRoofWalk(o, i, s);
}

}  // namespace

Region regionOf(int chunk) {
  if (chunk < 0) return Region::Balikligol;
  return static_cast<Region>((chunk / kChunksPerRegion) % kRegionCount);
}

bool isRoofChunk(int c) {
  if (c < 0 || c % 2 != 0) return false;
  const Region r = regionOf(c);
  return r == Region::Carsi || r == Region::Harran || r == Region::Halfeti || r == Region::Bakircilar;
}

std::vector<RoofGap> roofGapsOf(int c) {
  std::vector<RoofGap> g;
  if (!isRoofChunk(c)) return g;
  const float z0 = static_cast<float>(c) * kChunkLen;
  for (int k = 0; k < 2; ++k) {
    const float g0 = z0 + 6.0f + static_cast<float>(k) * 9.0f;
    const float w = 4.0f + static_cast<float>((c + k) % 2);  // 4-5 birim: zıplamayla geçilir
    g.push_back({g0, g0 + w});
  }
  return g;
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
  addRoadMarks(o, i);
}

void buildPoolWaves(int i, float t, std::vector<Prim>& o) {
  if (i % 2 != 1 || regionOf(i) != Region::Balikligol) return;
  const float zc = static_cast<float>(i) * kChunkLen + kChunkLen * 0.5f;
  for (int ix = 0; ix < 4; ++ix) {
    const float x = kPoolX - 2.25f + static_cast<float>(ix) * 1.5f;
    for (int iz = 0; iz < 6; ++iz) {
      const float z = zc - 10.0f + static_cast<float>(iz) * 4.0f;
      o.push_back({{x, -0.2f + poolWaveHeight(x, z, t), z}, {0.7f, 0.03f, 2.0f}, Material::Water});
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
    const float dir = std::cos(t * 0.35f + ph * 1.7f) >= 0.0f ? -1.0f : 1.0f;  // kuyruk hareket yönünün arkasında
    o.push_back({{fx, fy, fz + dir * 0.4f}, {0.12f, 0.08f, 0.1f}, Material::Fish});
  }
}

}  // namespace urfa