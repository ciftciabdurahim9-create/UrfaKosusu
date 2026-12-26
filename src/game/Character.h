#pragma once
#include <vector>
#include "Materials.h"
#include "Math.h"

namespace urfa {

enum class Pose : unsigned char { Idle, Run, Jump, Slide };

// Bir uzuv/gövde parçası. Kutu, pitch (X ekseni) ile döndürülür.
struct Part {
  Vec3 center;
  Vec3 half;
  float pitch;
  Material mat;
};

// Karakter kökü (kalça) dünya koordinatında x=0, z=0'dadır.
// Parça sırası: 0 kalça, 1 gömlek, 2 yelek, 3 kuşak, 4 baş, 5 kefiye,
// 6-7 sol kol (üst, ön), 8-9 sağ kol, 10-12 sol bacak (üst, alt, ayakkabı),
// 13-15 sağ bacak.
std::vector<Part> buildCharacter(Pose pose, float phase, float airY);

}  // namespace urfa
