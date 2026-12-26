#pragma once
#include <vector>
#include "../game/Materials.h"
#include "../game/Math.h"

namespace urfa {

// Balıklıgöl esinli sonsuz çevre: her parça (chunk) z ekseninde kZ uzunluğunda.
struct Prim {
  Vec3 center;
  Vec3 half;
  Material mat;
};

constexpr float kChunkLen = 24.0f;

int chunkAt(float z);
// Verilen chunk indeksinin kutularını out'a ekler. Aynı indeks her zaman aynı çıktıyı üretir.
// lod 0: tam detay; lod 1: uzak parçalar (fener, dükkân sırtı, sütun ve anahtar taşı yok).
void buildChunk(int index, std::vector<Prim>& out, int lod = 0);
// Havuz balıkları (yalnızca havuzlu çift parçalarda). t: zaman (sn).
void buildPoolFish(int index, float t, std::vector<Prim>& out);

}  // namespace urfa
