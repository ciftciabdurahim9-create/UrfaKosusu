#include "Camera.h"
#include <algorithm>
#include <cmath>

namespace urfa {
namespace {
float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// Hedef vektörünü en fazla maxLen uzunluğunda değiştirir.
Vec3 limitStep(Vec3 d, float maxLen) {
  const float l = std::sqrt(dot(d, d));
  return l > maxLen ? d * (maxLen / l) : d;
}
}  // namespace

void updateCamera(CameraRig& rig, const CameraInput& in, float dt) {
  dt = std::clamp(dt, 0.0f, 0.05f);
  const float w = std::clamp(in.waterLevel, 0.0f, 1.0f);
  const float roofGoal = std::clamp(in.roofLevel, 0.0f, 1.0f);
  rig.roof += (roofGoal - rig.roof) * (1.0f - std::exp(-dt * 3.0f));

  // Moda göre ofsetler: su → daha alçak ve yakın; çatı → daha yüksek ve ileriye bakar
  float back = lerpf(6.5f, 5.0f, w);
  back = lerpf(back, 7.2f, rig.roof);
  float up = lerpf(3.4f, 2.6f, w);
  up = lerpf(up, 4.8f, rig.roof);
  const float lookAhead = lerpf(lerpf(6.0f, 6.0f, w), 9.0f, rig.roof);
  const float lookY = lerpf(lerpf(1.3f, 0.9f, w), 1.6f, rig.roof);

  // Dikey takip yumuşatılmış (zıplamada kamera sarsılmaz)
  // Ölüm: yavaş geri çekilme ve hafif yükselme (oyun sonu kadrajı)
  rig.deadMix += (std::clamp(in.dead, 0.0f, 1.0f) - rig.deadMix) * (1.0f - std::exp(-dt * 2.0f));
  back += 2.5f * rig.deadMix;
  up += 0.8f * rig.deadMix;

  // Çarpışma sarsıntısı: yeni darbe hemen uygulanır, sonra ~0.4 sn'de söner
  rig.impactAmt = std::max(std::clamp(in.impact, 0.0f, 1.0f), rig.impactAmt - dt * 2.5f);
  rig.shakeT += dt;
  const float shakeX = 0.12f * rig.impactAmt * std::sin(rig.shakeT * 47.0f);
  const float shakeY = 0.08f * rig.impactAmt * std::sin(rig.shakeT * 39.0f);

  Vec3 wantEye{in.x * 0.6f + shakeX, up + in.y * 0.3f + shakeY, in.z - back};
  const Vec3 wantTarget{in.x * 0.6f + shakeX, lookY + in.y * 0.15f + shakeY, in.z + lookAhead};

  if (!rig.ready) {
    rig.eye = wantEye;
    rig.target = wantTarget;
    rig.ready = true;
    return;
  }
  const float alpha = 1.0f - std::exp(-dt * 7.0f);
  rig.eye = rig.eye + limitStep((wantEye - rig.eye) * alpha, kCamMaxSpeed * dt);
  rig.target = rig.target + limitStep((wantTarget - rig.target) * alpha, kCamMaxSpeed * dt);

  // Karakterin içine girme koruması: göz noktası, karakter gövdesinden en az kCamMinDist uzakta
  const Vec3 anchor{in.x, in.y + 1.0f, in.z};
  const Vec3 away = rig.eye - anchor;
  const float d = std::sqrt(dot(away, away));
  if (d < kCamMinDist && d > 1e-4f) rig.eye = anchor + away * (kCamMinDist / d);
}

}  // namespace urfa
