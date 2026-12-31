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
  const Vec3 wantEye{in.x * 0.6f, up + in.y * 0.85f, in.z - back};
  const Vec3 wantTarget{in.x * 0.6f, lookY + in.y * 0.85f, in.z + lookAhead};

  if (!rig.ready) {
    rig.eye = wantEye;
    rig.target = wantTarget;
    rig.ready = true;
    rig.previousZ = in.z;
    return;
  }
  const float dz = std::clamp(in.z - rig.previousZ, 0.0f, 40.0f * dt);
  rig.previousZ = in.z;
  rig.eye.z += dz;
  rig.target.z += dz;
  const float alpha = 1.0f - std::exp(-dt * 7.0f);
  rig.eye = rig.eye + limitStep((wantEye - rig.eye) * alpha, std::max(0.0f, kCamMaxSpeed * dt - dz));
  rig.target = rig.target + limitStep((wantTarget - rig.target) * alpha, kCamMaxSpeed * dt);
}

}  // namespace urfa
