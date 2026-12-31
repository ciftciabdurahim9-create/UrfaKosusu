#pragma once
#include "Math.h"

namespace urfa {

// Üçüncü şahıs takip kamerası. Koşu, yüzme ve çatı modları arasında sürekli karışır
// (ani geçiş yok); kare başına hareket kCamMaxSpeed ile sınırlıdır.
constexpr float kCamMaxSpeed = 80.0f;  // birim/sn

struct CameraInput {
  float x, y, z;       // oyuncu konumu
  float waterLevel;    // 0 koşu, 1 tam su
  float roofLevel;     // 0 zemin, 1 çatı yüksekliğinde
};

struct CameraRig {
  Vec3 eye{};
  Vec3 target{};
  float roof = 0.0f;  // yumuşatılmış çatı karışımı
  bool ready = false;
  float previousZ = 0.0f;
};

void updateCamera(CameraRig& rig, const CameraInput& in, float dt);

}  // namespace urfa
