#include "Pbr.h"
#include <algorithm>
#include <cmath>

namespace urfa {
namespace {
constexpr float kPi = 3.14159265f;
float clamp01(float x) { return std::clamp(x, 0.0f, 1.0f); }
}  // namespace

Light defaultLight() {
  // Daylight: warm direct sun and cool skylight.
  Light L;
  L.dir = normalize(Vec3{0.45f, 1.0f, 0.25f});
  L.sun = {1.00f, 0.96f, 0.86f};
  L.ambient = {0.39f, 0.43f, 0.49f};
  L.bounce = {0.30f, 0.22f, 0.15f};  // zeminden sıcak yansıma
  return L;
}

PbrSurface pbrOf(Material m) {
  switch (m) {
    case Material::Skin:      return {0.0f, 0.6f, false};
    case Material::Shirt:     return {0.0f, 0.9f, false};   // pamuk gömlek
    case Material::Vest:      return {0.0f, 0.8f, false};   // deri yelek
    case Material::Sash:      return {0.0f, 0.85f, false};  // yün kuşak
    case Material::Trousers:  return {0.0f, 0.9f, false};   // şalvar kumaşı
    case Material::Shoe:      return {0.0f, 0.7f, false};
    case Material::Kefiye:    return {0.0f, 0.95f, false};  // kumaş
    case Material::Stone:     return {0.0f, 0.9f, false, true};   // kireçtaşı
    case Material::StoneDark: return {0.0f, 0.85f, false, true};
    case Material::Pavement:  return {0.0f, 0.85f, false, true};
    case Material::Water:     return {0.0f, 0.05f, true};   // durgun su
    case Material::Awning:    return {0.0f, 0.9f, false};   // tente bezi
    case Material::Wood:      return {0.0f, 0.7f, false};
    case Material::Lantern:   return {0.3f, 0.3f, false};   // pirinç fener
    case Material::Clay:      return {0.0f, 0.9f, false};
    case Material::Gold:      return {1.0f, 0.3f, false};
    case Material::Shadow:    return {0.0f, 1.0f, false};
    case Material::Ground:    return {0.0f, 0.95f, false};
    case Material::Fish:      return {0.0f, 0.4f, false};
    case Material::Kofte:     return {0.0f, 0.6f, false};
    case Material::Trim:      return {0.6f, 0.35f, false};  // işleme şerit
    case Material::Adobe:     return {0.0f, 0.95f, false, true};
    case Material::Basalt:    return {0.0f, 0.8f, false, true};
    case Material::Brick:     return {0.0f, 0.9f, false, true};
    case Material::Cloth:     return {0.0f, 0.95f, false};
    case Material::Copper:    return {1.0f, 0.35f, false};  // bakır
  }
  return {0.0f, 0.9f, false};
}

float ggxDistribution(float ndh, float roughness) {
  const float a = std::max(roughness, 0.04f) * std::max(roughness, 0.04f);
  const float a2 = a * a;
  const float d = ndh * ndh * (a2 - 1.0f) + 1.0f;
  return a2 / (kPi * d * d);
}

float fresnelSchlick(float cosTheta, float f0) {
  return f0 + (1.0f - f0) * std::pow(1.0f - clamp01(cosTheta), 5.0f);
}

float aoFromHeight(float y) {
  // 0.55 (zemin) .. 1.0 (1.2 birim ve üstü)
  return 0.55f + 0.45f * clamp01(y / 1.2f);
}

namespace {
float smithG1(float ndx, float roughness) {
  const float r = std::max(roughness, 0.04f) + 1.0f;
  const float k = r * r / 8.0f;  // doğrudan ışık için Schlick-GGX
  return ndx / (ndx * (1.0f - k) + k);
}
}  // namespace

Color shadePbr(const PbrSurface& s, Color albedo, Vec3 n, Vec3 v, const Light& L, float ao, Color env) {
  const float ndl = std::max(dot(n, L.dir), 0.0f);
  const float ndv = std::max(dot(n, v), 1e-3f);
  const Vec3 h = normalize(L.dir + v);
  const float ndh = std::max(dot(n, h), 0.0f);
  const float vdh = std::max(dot(v, h), 0.0f);
  const float metal = clamp01(s.metallic);

  // Metalik yüzeyde F0 = albedo; dielektrikte 0.04
  const float f0r = 0.04f * (1.0f - metal) + albedo.r * metal;
  const float f0g = 0.04f * (1.0f - metal) + albedo.g * metal;
  const float f0b = 0.04f * (1.0f - metal) + albedo.b * metal;
  const float D = ggxDistribution(ndh, s.roughness);
  const float G = smithG1(ndv, s.roughness) * smithG1(ndl, s.roughness);
  const float denom = std::max(4.0f * ndv * ndl, 1e-3f);
  const float Fr = fresnelSchlick(vdh, f0r), Fg = fresnelSchlick(vdh, f0g), Fb = fresnelSchlick(vdh, f0b);
  const float specR = D * G * Fr / denom, specG = D * G * Fg / denom, specB = D * G * Fb / denom;

  // Difüz (metalik yüzey difüz vermez; yüzey enerjisi F'nin dışında kalır)
  const float kdR = (1.0f - Fr) * (1.0f - metal) / kPi;
  const float kdG = (1.0f - Fg) * (1.0f - metal) / kPi;
  const float kdB = (1.0f - Fb) * (1.0f - metal) / kPi;

  Color c;
  c.r = (kdR * albedo.r + specR) * L.sun.r * ndl;
  c.g = (kdG * albedo.g + specG) * L.sun.g * ndl;
  c.b = (kdB * albedo.b + specB) * L.sun.b * ndl;

  // Ortam ışığı (kapanma ile)
  // Yarımküre ortam: üst yüzler gökyüzünü, alt yüzler zemin yansımasını alır.
  const float sky = clamp01(n.y * 0.5f + 0.5f);
  const float ambR = albedo.r * (1.0f - metal) * (L.bounce.r + (L.ambient.r - L.bounce.r) * sky) * ao;
  const float ambG = albedo.g * (1.0f - metal) * (L.bounce.g + (L.ambient.g - L.bounce.g) * sky) * ao;
  const float ambB = albedo.b * (1.0f - metal) * (L.bounce.b + (L.ambient.b - L.bounce.b) * sky) * ao;
  c.r += ambR;
  c.g += ambG;
  c.b += ambB;

  // Approximate roughness-dependent environment reflection for metallic surfaces.
  // Prevent gold and copper from appearing black outside the direct highlight.
  const float ibl = metal * (0.12f + 0.18f * (1.0f - clamp01(s.roughness)));
  c.r += albedo.r * ibl * ao * (0.5f + 0.5f * env.r);
  c.g += albedo.g * ibl * ao * (0.5f + 0.5f * env.g);
  c.b += albedo.b * ibl * ao * (0.5f + 0.5f * env.b);

  // Su: gökyüzü yansıması (Fresnel); env sıfırsa etkisiz
  if (s.water) {
    const float F = fresnelSchlick(ndv, 0.02f);
    const float reflection = 0.85f * F;
    c.r = c.r * (1.0f - reflection) + env.r * reflection;
    c.g = c.g * (1.0f - reflection) + env.g * reflection;
    c.b = c.b * (1.0f - reflection) + env.b * reflection;
  }
  c.r = clamp01(c.r);
  c.g = clamp01(c.g);
  c.b = clamp01(c.b);
  return c;
}

}  // namespace urfa
