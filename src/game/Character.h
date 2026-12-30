#pragma once
#include <vector>
#include "Materials.h"
#include "Math.h"

namespace urfa {

// Hit: çarpışma anı (kısa, geriye savrulma); Fall: düşüş (ölüm sonrası, kollar yukarı).
enum class Pose : unsigned char { Idle, Run, Jump, Slide, Swim, Hit, Fall };

// Bir uzuv/gövde parçası. Kutu, pitch (X ekseni) ile döndürülür.
struct Part {
  Vec3 center;
  Vec3 half;
  float pitch;
  Material mat;
};

// Eklem açıları ve gövde durumu. Pozlar arasında karıştırmak için kullanılır.
struct PoseAngles {
  float thigh[2], shin[2], upper[2], fore[2];
  float lean, pelvisY;
};

// Parça sırası (ilk 16 parça sabit; API uyumluluğu için):
//  0 kalça, 1 gömlek, 2 yelek, 3 kuşak, 4 baş, 5 kefiye,
//  6-7 sol kol (üst, ön), 8-9 sağ kol, 10-12 sol bacak (üst, alt, ayakkabı), 13-15 sağ bacak.
// Ayrıntı parçaları (16+): boyun, baş örtüsü ucu, yelek şeritleri, kuşak sarkıtı,
// eller, dizler, şalvar paçası.
constexpr int kCoreParts = 16;

PoseAngles poseAngles(Pose pose, float phase, float airY);
PoseAngles lerpAngles(const PoseAngles& a, const PoseAngles& b, float t);
std::vector<Part> buildFromAngles(const PoseAngles& a);
std::vector<Part> buildCharacter(Pose pose, float phase, float airY);

// Pozlar arasında yumuşak geçiş. Hedef poz değişince kBlendTime saniyede karışır.
constexpr float kBlendTime = 0.15f;

class CharacterAnimator {
public:
  // Hedef pozu ayarlar; aynı poz tekrar verilirse hiçbir şey yapmaz.
  void setPose(Pose target);
  void update(float dt);
  Pose pose() const { return to_; }
  bool blending() const { return t_ < 1.0f; }
  // Geçiş ilerlemesi 0..1 (smoothstep ile yumuşatılmış)
  float blendWeight() const;
  std::vector<Part> build(float phase, float airY) const;

private:
  Pose from_ = Pose::Idle;
  Pose to_ = Pose::Idle;
  float t_ = 1.0f;
  float land_ = 0.0f;  // iniş çömelmesinin kalan süresi (sn)
};

}  // namespace urfa
