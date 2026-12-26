#include "UrfaWorld.h"
#include <cmath>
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

void buildChunk(int i, std::vector<Prim>& o, int lod) {
  const float z0 = static_cast<float>(i) * kChunkLen;
  const float zc = z0 + kChunkLen * 0.5f;
  const float hl = kChunkLen * 0.5f;

  // Sokak zemini ve yan duvarlar
  o.push_back({{0.0f, -0.3f, zc}, {kStreetHalf + 0.8f, 0.3f, hl}, Material::Pavement});
  for (float s : {-1.0f, 1.0f})
    o.push_back({{s * kWallX, 2.2f, zc}, {0.6f, 2.2f, hl}, Material::Stone});

  // Kemerli geçit: üç parçada bir
  if (i % 3 == 0) {
    for (float s : {-1.0f, 1.0f})
      o.push_back({{s * kStreetHalf, 1.6f, z0 + 1.0f}, {0.45f, 1.6f, 0.45f}, Material::Stone});
    for (int k = 0; k < 5; ++k) {
      const float x = -3.4f + static_cast<float>(k) * 1.7f;
      const float y = 3.0f + 0.5f * (1.0f - (x * x) / (3.4f * 3.4f));
      o.push_back({{x, y, z0 + 1.0f}, {0.5f, 0.3f, 0.45f}, Material::Stone});
    }
    if (lod == 0)  // kemer anahtar taşı
      o.push_back({{0.0f, 3.55f, z0 + 1.0f}, {0.3f, 0.2f, 0.5f}, Material::Stone});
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
  if (i % 2 != 1) return;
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

}  // namespace urfa
