#pragma once
#include "../game/Materials.h"
#include "Renderer.h"

namespace urfa {

// Urfa paleti: sıcak taş tonları, kiremit, kırmızı kuşak, gün batımı ışığı.
inline Color colorOf(Material m) {
  switch (m) {
    case Material::Skin:      return {0.86f, 0.66f, 0.50f};
    case Material::Shirt:     return {0.92f, 0.90f, 0.84f};
    case Material::Vest:      return {0.11f, 0.26f, 0.30f};
    case Material::Sash:      return {0.72f, 0.12f, 0.10f};
    case Material::Trousers:  return {0.10f, 0.16f, 0.27f};
    case Material::Shoe:      return {0.20f, 0.14f, 0.10f};
    case Material::Kefiye:    return {0.96f, 0.95f, 0.92f};
    case Material::Stone:     return {0.86f, 0.76f, 0.58f};
    case Material::StoneDark: return {0.66f, 0.55f, 0.40f};
    case Material::Pavement:  return {0.74f, 0.66f, 0.52f};
    case Material::Water:     return {0.07f, 0.47f, 0.46f};
    case Material::Awning:    return {0.70f, 0.20f, 0.16f};
    case Material::Wood:      return {0.42f, 0.27f, 0.15f};
    case Material::Lantern:   return {1.00f, 0.75f, 0.35f};
    case Material::Clay:      return {0.66f, 0.30f, 0.18f};
    case Material::Gold:      return {1.00f, 0.82f, 0.20f};
    case Material::Shadow:    return {0.10f, 0.07f, 0.05f};
    case Material::Ground:    return {0.86f, 0.72f, 0.52f};
    case Material::Fish:      return {0.90f, 0.42f, 0.14f};
    case Material::Kofte:     return {0.55f, 0.18f, 0.10f};
    case Material::Trim:      return {0.88f, 0.68f, 0.28f};
    case Material::Adobe:     return {0.82f, 0.66f, 0.44f};
    case Material::Basalt:    return {0.30f, 0.30f, 0.32f};
    case Material::Brick:     return {0.62f, 0.28f, 0.20f};
    case Material::Cloth:     return {0.78f, 0.20f, 0.25f};
    case Material::Leaf: return {0.19f,0.37f,0.19f};
    case Material::Pepper: return {0.68f,0.065f,0.046f};
    case Material::Copper:    return {0.72f, 0.42f, 0.22f};
  }
  return {1.0f, 0.0f, 1.0f};
}

}  // namespace urfa
