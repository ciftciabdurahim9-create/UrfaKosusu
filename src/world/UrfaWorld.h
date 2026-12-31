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
  float rise = 0.0f;  // top surface height difference from -Z to +Z
};

constexpr float kChunkLen = 24.0f;

// Bölgeler: her bölge 6 chunk sürer, sırayla tekrarlanır. Balıklıgöl başlangıçtır.
enum class Region : unsigned char {
  Balikligol, Carsi, Kale, Gobeklitepe, Harran, Halfeti, GumrukHani, Bakircilar, Kizilkoyun,
};
constexpr int kRegionCount = 9;
constexpr int kChunksPerRegion = 6;

Region regionOf(int chunk);
const char* regionName(Region r);  // Türkçe ad

// Çatı parkuru: çatı yüzeyinin yüksekliği ve çatı parçalarındaki boşluklar (mantık ve görünüm aynı veriyi kullanır).
constexpr float kRoofTop = 4.5f;
struct RoofGap {
  float z0, z1;
};
bool isRoofChunk(int chunk);
float roofSurfaceAt(float z);
bool isRoofGapAt(float z);
// Ramp, deck and gap sections are continuous in world geometry and simulation.
std::vector<RoofGap> roofGapsOf(int chunk);

// Balıklıgöl su yüzeyi: animasyonlu dalga yüksekliği (|h| <= 0.04) ve yüzey karoları.
float poolWaveHeight(float x, float z, float t);
void buildPoolWaves(int index, float t, std::vector<Prim>& out);
// Balık kuyrukları (buildPoolFish gövdelerine ek).
void buildPoolFishTails(int index, float t, std::vector<Prim>& out);

int chunkAt(float z);
// Verilen chunk indeksinin kutularını out'a ekler. Aynı indeks her zaman aynı çıktıyı üretir.
// lod 0: tam detay; lod 1: uzak parçalar (fener, dükkân sırtı, sütun ve anahtar taşı yok).
void buildChunk(int index, std::vector<Prim>& out, int lod = 0);
// Havuz balıkları (yalnızca havuzlu çift parçalarda). t: zaman (sn).
void buildPoolFish(int index, float t, std::vector<Prim>& out);

}  // namespace urfa
