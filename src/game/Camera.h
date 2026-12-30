#pragma once
#include "Math.h"

namespace urfa {

// Üçüncü şahıs takip kamerası. Koşu, yüzme ve çatı modları arasında sürekli karışır
// (ani geçiş yok); kare başına hareket kCamMaxSpeed ile sınırlıdır.
constexpr float kCamMaxSpeed = 24.0f;  // birim/sn
// Kamera karakterin içine ve çok yakına girmez (eye ile hedef arasındaki en küçük mesafe).
constexpr float kCamMinDist = 4.0f;

struct CameraInput {
  float x, y, z;       // oyuncu konumu
  float waterLevel;    // 0 koşu, 1 tam su
  float roofLevel;     // 0 zemin, 1 çatı yüksekliğinde
  float impact = 0.0f; // çarpışma anı 0..1: kısa sarsıntı ve geri tepme
  float dead = 0.0f;   // ölüm 0..1: yavaş geri çekilme
};

struct CameraRig {
  Vec3 eye{};
  Vec3 target{};
  float roof = 0.0f;  // yumuşatılmış çatı karışımı
  float deadMix = 0.0f;
  float impactAmt = 0.0f;  // sönen sarsıntı şiddeti
  float shakeT = 0.0f;
  bool ready = false;
};

void updateCamera(CameraRig& rig, const CameraInput& in, float dt);

}  // namespace urfa
