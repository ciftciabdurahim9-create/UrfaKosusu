#pragma once
#include "../game/Materials.h"
#include "../game/Math.h"

namespace urfa {

// Yüzey (materyal) parametreleri. Albedo (renk) çağıran tarafından verilir.
struct PbrSurface {
  float metallic;
  float roughness;
  bool water;  // su: Fresnel yansıması (gökyüzü rengi)
  bool masonry = false;  // kesme taş normal haritası (triplanar)
};

// Güneş ve ortam ışığı. dir: yüzeyden ışığa doğru birim vektör.
struct Light {
  Vec3 dir;
  Color sun;
  Color ambient;  // gökyüzünden gelen (soğuk) ortam ışığı
  Color bounce;   // zeminden yansıyan (sıcak) ortam ışığı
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
