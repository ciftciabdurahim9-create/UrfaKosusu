#include "Character.h"
#include <cmath>

namespace urfa {
namespace {
constexpr float kPi = 3.14159265f;
constexpr float kThigh = 0.55f;
constexpr float kShin = 0.55f;
constexpr float kUpper = 0.38f;
constexpr float kFore = 0.34f;
constexpr float kHipX = 0.18f;
constexpr float kShoulderX = 0.40f;
constexpr float kTorso = 0.78f;
constexpr float kStandPelvis = 1.1f;

// (yukarı, ileri) düzlemi: a=0 aşağı, a>0 ileri. Uzuv yönü bu konvansiyonla eşleşir.
struct YZ {
  float y, z;
};
YZ dirOf(float a, float len) { return {-std::cos(a) * len, std::sin(a) * len}; }
YZ torsoDir(float lean, float len) { return {std::cos(lean) * len, std::sin(lean) * len}; }
YZ scale(YZ v, float k) { return {v.y * k, v.z * k}; }
Vec3 offset(Vec3 base, YZ d) { return {base.x, base.y + d.y, base.z + d.z}; }

struct Angles {
  float thigh[2], shin[2], upper[2], fore[2];
  float lean, pelvisY;
};

Angles anglesFor(Pose pose, float phase, float airY) {
  Angles A{};
  switch (pose) {
    case Pose::Idle:
      for (int s = 0; s < 2; ++s) {
        A.thigh[s] = 0.0f;
        A.shin[s] = 0.0f;
        A.upper[s] = 0.12f;
        A.fore[s] = 0.3f;
      }
      A.lean = 0.02f;
      A.pelvisY = kStandPelvis + 0.01f * std::sin(phase);
      break;
    case Pose::Run:
      for (int s = 0; s < 2; ++s) {
        const float ts = phase + static_cast<float>(s) * kPi;
        A.thigh[s] = 0.6f * std::sin(ts);
        const float bend = 0.7f * (0.5f - 0.5f * std::cos(ts));
        A.shin[s] = A.thigh[s] - bend;
        A.upper[s] = -0.5f * std::sin(ts);
        A.fore[s] = A.upper[s] + 0.6f;
      }
      A.lean = 0.1f;
      A.pelvisY = kStandPelvis + 0.03f * std::fabs(std::sin(phase));
      break;
    case Pose::Jump:
      for (int s = 0; s < 2; ++s) {
        A.thigh[s] = 1.0f;
        A.shin[s] = 0.3f;
        A.upper[s] = 2.4f;
        A.fore[s] = 2.6f;
      }
      A.lean = 0.05f;
      A.pelvisY = kStandPelvis + airY;
      break;
    case Pose::Slide:
      for (int s = 0; s < 2; ++s) {
        A.thigh[s] = 1.45f;
        A.shin[s] = 1.45f;
        A.upper[s] = 1.1f;
        A.fore[s] = 1.0f;
      }
      A.lean = -0.9f;
      A.pelvisY = 0.25f;
      break;
  }
  return A;
}
}  // namespace

std::vector<Part> buildCharacter(Pose pose, float phase, float airY) {
  const Angles A = anglesFor(pose, phase, airY);
  std::vector<Part> out;
  out.reserve(16);

  const Vec3 pelvis{0.0f, A.pelvisY, 0.0f};
  const YZ up = torsoDir(A.lean, 1.0f);
  const float bodyPitch = -A.lean;  // yerel +Y ekseni üst yöne bakar

  out.push_back({pelvis, {0.30f, 0.14f, 0.20f}, bodyPitch, Material::Trousers});
  out.push_back({offset(pelvis, scale(up, kTorso * 0.5f)), {0.32f, kTorso * 0.5f, 0.18f},
                 bodyPitch, Material::Shirt});
  out.push_back({offset(pelvis, scale(up, kTorso * 0.5f)), {0.34f, kTorso * 0.47f, 0.22f},
                 bodyPitch, Material::Vest});
  out.push_back({offset(pelvis, scale(up, 0.2f)), {0.35f, 0.08f, 0.24f}, bodyPitch, Material::Sash});
  out.push_back({offset(pelvis, scale(up, kTorso + 0.2f)), {0.20f, 0.20f, 0.20f}, bodyPitch,
                 Material::Skin});
  out.push_back({offset(pelvis, scale(up, kTorso + 0.4f)), {0.24f, 0.07f, 0.25f}, bodyPitch,
                 Material::Kefiye});

  // Kollar
  for (int s = 0; s < 2; ++s) {
    const float sx = (s == 0 ? -1.0f : 1.0f) * kShoulderX;
    const Vec3 shoulder{sx, offset(pelvis, scale(up, kTorso * 0.9f)).y,
                        offset(pelvis, scale(up, kTorso * 0.9f)).z};
    const YZ ud = dirOf(A.upper[s], kUpper);
    out.push_back({offset(shoulder, scale(ud, 0.5f)), {0.10f, kUpper * 0.5f, 0.10f},
                   A.upper[s], Material::Shirt});
    const Vec3 elbow = offset(shoulder, ud);
    const YZ fd = dirOf(A.fore[s], kFore);
    out.push_back({offset(elbow, scale(fd, 0.5f)), {0.09f, kFore * 0.5f, 0.09f}, A.fore[s],
                   Material::Skin});
  }

  // Bacaklar
  for (int s = 0; s < 2; ++s) {
    const float hx = (s == 0 ? -1.0f : 1.0f) * kHipX;
    const Vec3 hip{hx, pelvis.y, pelvis.z};
    const YZ td = dirOf(A.thigh[s], kThigh);
    const Vec3 knee = offset(hip, td);
    out.push_back({offset(hip, scale(td, 0.5f)), {0.13f, kThigh * 0.5f, 0.13f}, A.thigh[s],
                   Material::Trousers});
    const YZ sd = dirOf(A.shin[s], kShin);
    const Vec3 ankle = offset(knee, sd);
    out.push_back({offset(knee, scale(sd, 0.5f)), {0.11f, kShin * 0.5f, 0.11f}, A.shin[s],
                   Material::Trousers});
    out.push_back({{ankle.x, ankle.y + 0.06f, ankle.z + 0.06f}, {0.13f, 0.06f, 0.20f}, 0.0f,
                   Material::Shoe});
  }
  return out;
}

}  // namespace urfa
