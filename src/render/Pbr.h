#pragma once
#include "../game/Materials.h"
#include "../game/Math.h"

namespace urfa {

// Yüzey (materyal) parametreleri. Albedo (renk) çağıran tarafından verilir.
struct PbrSurface {
  float metallic;
  float roughness;
  bool water;  // su: Fresnel yansıması (gökyüzü rengi)
  float pattern = 0.0f;  // prosedürel doku: 1 kesme taş, 2 tuğla/kerpiç, 3 parke, 4 ahşap, 5 kiremit
};

// Güneş ve ortam ışığı. dir: yüzeyden ışığa doğru birim vektör.
struct Light {
  Vec3 dir;
  Color sun;
  Color ambient;
};

Light defaultLight();
PbrSurface pbrOf(Material m);

// Yarı gerçekçi PBR (GGX dağılımı, Smith geometri, Schlick Fresnel, Lambert difüz).
// ao: 0..1 ortam kapanması (yakın zemin köşeleri); env: su yansıması için gökyüzü rengi.
Color shadePbr(const PbrSurface& s, Color albedo, Vec3 n, Vec3 v, const Light& L, float ao, Color env);

// Yükseklikten basit ortam kapanması (zemine yakın yüzeyler karanlık).
float aoFromHeight(float y);
float ggxDistribution(float ndh, float roughness);
float fresnelSchlick(float cosTheta, float f0);

}  // namespace urfa
