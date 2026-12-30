#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../asset/Glb.h"
#include "../game/Math.h"
#include "../render/Pbr.h"
#include "UrfaWorld.h"

namespace urfa {

// Çevre (ortam) GLB modelleri: palmiye, el arabası, kil testi.
// Dosyalar assets/models/env/ altındadır. Dosya yoksa ya da bozuksa o model yerleştirilmez; oyun çalışmaya devam eder.
enum class EnvProp : unsigned char { Palm, Cart, Jar, Count };
constexpr int kEnvPropCount = static_cast<int>(EnvProp::Count);
const char* envPropPath(EnvProp p);  // assets/ köküne göre, ör. "models/env/palm.glb"

struct EnvModel {
  bool ok = false;
  std::vector<SkinnedTri> tris;  // model uzayı, taban y = 0
  std::vector<Color> colors;     // üçgen başına taban rengi
  std::vector<PbrSurface> surfaces;
};

// GLB baytlarından model kurar: bağlama pozu, skinning (düğüm dönüşümleri) ve materyal değerleri.
bool buildEnvModel(const std::vector<uint8_t>& glb, EnvModel& out, std::string& err);

constexpr float kEnvGroundY = -0.5f;  // ground kutusunun üst yüzeyi: modeller buraya basar

struct EnvPlacement {
  EnvProp prop;
  Vec3 pos;   // dünya konumu (pos.y = kEnvGroundY)
  float yaw;  // y ekseni etrafında dönüş (rad)
};

// Chunk'a ait deterministik yerleşimler (aynı chunk her zaman aynı listeyi verir).
// Yerleşim yalnızca sokak dışındaki açık alana (x ±10.5..12) yapılır.
// Balıklıgöl chunk'ları ve landmark modelinin olduğu çift chunk'lar (Çarşı, Kale, Harran) atlanır.
void placeEnvProps(int chunk, std::vector<EnvPlacement>& out);

}  // namespace urfa
