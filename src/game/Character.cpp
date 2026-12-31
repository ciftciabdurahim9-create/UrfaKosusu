#include "Character.h"
#include <algorithm>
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
constexpr float kLandTime = 0.22f;

// (yukarı, ileri) düzlemi: a=0 aşağı, a>0 ileri. Uzuv yönü bu konvansiyonla eşleşir.
struct YZ {
  float y, z;
};
YZ dirOf(float a, float len) { return {-std::cos(a) * len, std::sin(a) * len}; }
YZ torsoDir(float lean, float len) { return {std::cos(lean) * len, std::sin(lean) * len}; }
YZ scale(YZ v, float k) { return {v.y * k, v.z * k}; }
Vec3 offset(Vec3 base, YZ d) { return {base.x, base.y + d.y, base.z + d.z}; }
float lerp(float a, float b, float t) { return a + (b - a) * t; }
}  // namespace

PoseAngles poseAngles(Pose pose, float phase, float airY) {
  PoseAngles A{};
  switch (pose) {
    case Pose::Idle:
      for (int s = 0; s < 2; ++s) {
        A.thigh[s] = 0.0f;
        A.shin[s] = 0.0f;
        // Nefes: omuzlar hafifçe açılır
        A.upper[s] = 0.12f + 0.03f * std::sin(phase);
        A.fore[s] = 0.30f + 0.02f * std::sin(phase);
      }
      A.lean = 0.02f;
      A.pelvisY = kStandPelvis + 0.01f * std::sin(phase);
      break;
    case Pose::Run:
      for (int s = 0; s < 2; ++s) {
        const float ts = phase + static_cast<float>(s) * kPi;
        A.thigh[s] = 0.6f * std::sin(ts);
        // Topuk geri kalkarken diz bükülür
        const float swing = std::max(0.0f, std::cos(ts));  // bacak öne savrulurken diz katlanır
        const float bend = 0.15f + 1.25f * swing * swing;
        A.shin[s] = A.thigh[s] - bend;
        // Kollar bacakların tersine salınır; dirsek öne bükülür
        A.upper[s] = -0.85f * std::sin(ts);
        A.fore[s] = A.upper[s] + 1.25f + 0.25f * std::sin(ts);
      }
      A.lean = 0.2f;
      A.pelvisY = kStandPelvis + 0.08f * std::fabs(std::cos(phase));
      break;
    case Pose::Jump:
      for (int s = 0; s < 2; ++s) {
        // Öndeki bacak çekik, arkadaki uzanık; yükseldikçe toplanır
        const float tuck = std::min(1.0f, std::max(0.0f, airY) * 0.6f);
        A.thigh[s] = s == 0 ? 0.8f + 0.5f * tuck : -0.2f + 0.6f * tuck;
        A.shin[s] = A.thigh[s] - (s == 0 ? 1.3f : 0.8f);
        A.upper[s] = s == 0 ? 2.5f : 1.6f;
        A.fore[s] = A.upper[s] + 0.4f;
      }
      A.lean = 0.05f;
      A.pelvisY = kStandPelvis + airY;
      break;
    case Pose::Swim:
      // Gövde öne yatar; kollar kulaç hareketiyle dönüşümlü, bacaklar çırpar
      for (int s = 0; s < 2; ++s) {
        const float ph = phase + static_cast<float>(s) * kPi;
        A.upper[s] = 2.2f + 0.8f * std::sin(ph);
        A.fore[s] = A.upper[s] + 0.5f;
        A.thigh[s] = 0.15f + 0.25f * std::sin(ph + kPi * 0.5f);
        A.shin[s] = A.thigh[s] - 0.2f;
      }
      A.lean = 1.4f;
      A.pelvisY = 0.55f + 0.03f * std::sin(phase);
      break;
    case Pose::Hit:
      // Darbe: gövde geriye savrulur, kollar yana açılır, diz hafif bükülür
      for (int s = 0; s < 2; ++s) {
        A.thigh[s] = 0.25f;
        A.shin[s] = -0.55f;
        A.upper[s] = -1.2f;
        A.fore[s] = -0.4f;
      }
      A.lean = -0.45f;
      A.pelvisY = kStandPelvis;  // ayaklar zemine basar
      break;
    case Pose::Fall:
      // Düşüş: kollar yukarı, bacaklar savrulmuş ve gevşek; gövde geride
      A.thigh[0] = 0.5f;  A.shin[0] = -0.9f;
      A.thigh[1] = -0.3f; A.shin[1] = -0.4f;
      for (int s = 0; s < 2; ++s) {
        A.upper[s] = 2.4f;
        A.fore[s] = 2.6f;
      }
      A.lean = -0.25f;
      A.pelvisY = kStandPelvis + 0.5f;  // düşüşte havada: ayaklar zemin altına inmez
      break;
    case Pose::Slide:
      for (int s = 0; s < 2; ++s) {
        A.thigh[s] = s == 0 ? 1.45f : 1.9f;  // bir bacak uzanır, diğeri bükülür
        A.shin[s] = s == 0 ? 1.45f : 0.5f;
        A.upper[s] = s == 0 ? 1.1f : -0.9f;  // arka el yere destek
        A.fore[s] = s == 0 ? 1.0f : -0.5f;
      }
      A.lean = -0.9f;
      A.pelvisY = 0.25f;
      break;
  }
  return A;
}

PoseAngles lerpAngles(const PoseAngles& a, const PoseAngles& b, float t) {
  PoseAngles r{};
  for (int s = 0; s < 2; ++s) {
    r.thigh[s] = lerp(a.thigh[s], b.thigh[s], t);
    r.shin[s] = lerp(a.shin[s], b.shin[s], t);
    r.upper[s] = lerp(a.upper[s], b.upper[s], t);
    r.fore[s] = lerp(a.fore[s], b.fore[s], t);
  }
  r.lean = lerp(a.lean, b.lean, t);
  r.pelvisY = lerp(a.pelvisY, b.pelvisY, t);
  return r;
}

std::vector<Part> buildFromAngles(const PoseAngles& A) {
  std::vector<Part> out;
  out.reserve(27);

  const Vec3 pelvis{0.0f, A.pelvisY, 0.0f};
  const YZ up = torsoDir(A.lean, 1.0f);
  const float bodyPitch = -A.lean;  // yerel +Y ekseni üst yöne bakar

  // ---- Çekirdek parçalar (0-15) ----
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

  // Omuz ve dirsek noktaları (kollar ve elleri için ortak)
  const Vec3 shoulderBase = offset(pelvis, scale(up, kTorso * 0.9f));
  Vec3 shoulder[2], elbow[2];
  YZ ud[2], fd[2];
  for (int s = 0; s < 2; ++s) {
    const float sx = (s == 0 ? -1.0f : 1.0f) * kShoulderX;
    shoulder[s] = {sx, shoulderBase.y, shoulderBase.z};
    ud[s] = dirOf(A.upper[s], kUpper);
    elbow[s] = offset(shoulder[s], ud[s]);
    fd[s] = dirOf(A.fore[s], kFore);
  }
  for (int s = 0; s < 2; ++s) {
    out.push_back({offset(shoulder[s], scale(ud[s], 0.5f)), {0.10f, kUpper * 0.5f, 0.10f},
                   A.upper[s], Material::Shirt});
    out.push_back({offset(elbow[s], scale(fd[s], 0.5f)), {0.09f, kFore * 0.5f, 0.09f}, A.fore[s],
                   Material::Skin});
  }

  // Bacak noktaları (diz ve ayak için ortak)
  Vec3 hip[2], knee[2], ankle[2];
  YZ td[2], sd[2];
  for (int s = 0; s < 2; ++s) {
    const float hx = (s == 0 ? -1.0f : 1.0f) * kHipX;
    hip[s] = {hx, pelvis.y, pelvis.z};
    td[s] = dirOf(A.thigh[s], kThigh);
    knee[s] = offset(hip[s], td[s]);
    sd[s] = dirOf(A.shin[s], kShin);
    ankle[s] = offset(knee[s], sd[s]);
  }
  for (int s = 0; s < 2; ++s) {
    out.push_back({offset(hip[s], scale(td[s], 0.5f)), {0.13f, kThigh * 0.5f, 0.13f}, A.thigh[s],
                   Material::Trousers});
    out.push_back({offset(knee[s], scale(sd[s], 0.5f)), {0.11f, kShin * 0.5f, 0.11f}, A.shin[s],
                   Material::Trousers});
    out.push_back({{ankle[s].x, ankle[s].y + 0.06f, ankle[s].z + 0.06f}, {0.13f, 0.06f, 0.20f},
                   0.0f, Material::Shoe});
  }

  // ---- Ayrıntı parçaları (16+) ----
  // 16: boyun
  out.push_back({offset(pelvis, scale(up, kTorso + 0.06f)), {0.10f, 0.07f, 0.10f}, bodyPitch,
                 Material::Skin});
  // 17: baş örtüsünün arkaya sarkan ucu
  {
    const Vec3 headC = offset(pelvis, scale(up, kTorso + 0.2f));
    out.push_back({{headC.x, headC.y - 0.12f, headC.z - 0.20f}, {0.20f, 0.12f, 0.03f}, bodyPitch,
                   Material::Kefiye});
  }
  // 18-19: yelek kenarındaki altın işlemeli şeritler
  {
    const Vec3 chest = offset(pelvis, scale(up, kTorso * 0.5f));
    for (float sx : {-0.22f, 0.22f})
      out.push_back({{chest.x + sx, chest.y, chest.z + 0.225f}, {0.03f, kTorso * 0.46f, 0.01f},
                     bodyPitch, Material::Trim});
  }
  // 20: kuşağın sarkan ucu
  out.push_back({{0.0f, pelvis.y + 0.15f - 0.10f, pelvis.z - 0.25f}, {0.05f, 0.20f, 0.04f}, 0.0f,
                 Material::Sash});
  // 21-22: eller (kol ucunda)
  for (int s = 0; s < 2; ++s)
    out.push_back({offset(elbow[s], scale(fd[s], kFore + 0.07f)), {0.08f, 0.07f, 0.08f}, 0.0f,
                   Material::Skin});
  // 23-24: dizler (eklem örtüsü)
  for (int s = 0; s < 2; ++s)
    out.push_back({knee[s], {0.12f, 0.10f, 0.12f}, A.thigh[s], Material::Trousers});
  // 25-26: şalvar paçası (üst bacağın geniş dış katmanı)
  for (int s = 0; s < 2; ++s)
    out.push_back({offset(hip[s], scale(td[s], 0.5f)), {0.16f, kThigh * 0.5f - 0.02f, 0.16f},
                   A.thigh[s], Material::Trousers});

  return out;
}

std::vector<Part> buildCharacter(Pose pose, float phase, float airY) {
  return buildFromAngles(poseAngles(pose, phase, airY));
}

void CharacterAnimator::setPose(Pose target) {
  if (target == to_) return;
  if (to_ == Pose::Jump && target == Pose::Run) land_ = kLandTime;
  if (target != Pose::Run) land_ = 0.0f;
  from_ = to_;
  to_ = target;
  t_ = 0.0f;
}

void CharacterAnimator::update(float dt) {
  land_ = std::max(0.0f, land_ - dt);
  if (t_ < 1.0f) t_ = std::min(1.0f, t_ + dt / kBlendTime);
}

float CharacterAnimator::blendWeight() const {
  const float t = t_;
  return t * t * (3.0f - 2.0f * t);  // smoothstep
}

std::vector<Part> CharacterAnimator::build(float phase, float airY) const {
  const PoseAngles a = poseAngles(from_, phase, airY);
  const PoseAngles b = poseAngles(to_, phase, airY);
  PoseAngles r = lerpAngles(a, b, blendWeight());
  if (land_ > 0.0f) {  // yere iniş: dizler kırılır, gövde alçalıp öne eğilir
    const float k = std::sin(kPi * (1.0f - land_ / kLandTime));
    r.pelvisY -= 0.22f * k;
    r.lean += 0.18f * k;
    for (int s = 0; s < 2; ++s) {
      r.thigh[s] += 0.45f * k;
      r.shin[s] -= 0.35f * k;
    }
  }
  return buildFromAngles(r);
}

}  // namespace urfa
