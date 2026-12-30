#pragma once
// Kutu olmayan mimari parçaların üçgen üretimi (GL gerektirmez, testlenebilir).
#include <cmath>
#include "UrfaWorld.h"

namespace urfa {

// emit(p[3], n[3], ton): ton, taş başına renk çarpanı.
template <typename Emit>
void emitShape(const Prim& q, int seg, Emit&& emit) {
  auto tri = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 n, float tone) {
    const Vec3 p[3] = {a, b, c};
    const Vec3 ns[3] = {n, n, n};
    emit(p, ns, tone);
  };
  auto quad = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 n, float tone) {
    tri(a, b, c, n, tone);
    tri(a, c, d, n, tone);
  };
  const Vec3 c = q.center, h = q.half;
  constexpr float kPi = 3.14159265f;

  if (q.shape == Shape::Arch) {
    // Yarım eliptik taş kemer; açıklık uzun yatay eksen boyunca.
    const bool alongX = h.x > h.z;
    const float span = alongX ? h.x : h.z;
    const float depth = alongX ? h.z : h.x;
    const float base = c.y - h.y, rise = 2.0f * h.y;
    const float thick = 0.28f * (span < rise ? span : rise);
    auto at = [&](float u, float v, float d) {
      return alongX ? Vec3{c.x + u, base + v, c.z + d} : Vec3{c.x + d, base + v, c.z + u};
    };
    auto dir = [&](float u, float v, float d) {
      return alongX ? Vec3{u, v, d} : Vec3{d, v, u};
    };
    for (int k = 0; k < seg; ++k) {
      const float a0 = kPi * static_cast<float>(k) / static_cast<float>(seg);
      const float a1 = kPi * static_cast<float>(k + 1) / static_cast<float>(seg);
      const float tone = (2 * k + 1 == seg) ? 1.14f : (k % 2 ? 0.86f : 1.0f);  // kilit taşı açık
      const float ou0 = span * std::cos(a0), ov0 = rise * std::sin(a0);
      const float ou1 = span * std::cos(a1), ov1 = rise * std::sin(a1);
      const float iu0 = (span - thick) * std::cos(a0), iv0 = (rise - thick) * std::sin(a0);
      const float iu1 = (span - thick) * std::cos(a1), iv1 = (rise - thick) * std::sin(a1);
      for (float s : {-1.0f, 1.0f})
        quad(at(ou0, ov0, s * depth), at(ou1, ov1, s * depth), at(iu1, iv1, s * depth),
             at(iu0, iv0, s * depth), dir(0, 0, s), tone);
      const float am = 0.5f * (a0 + a1);
      const Vec3 out = dir(std::cos(am), std::sin(am), 0);
      quad(at(iu0, iv0, -depth), at(iu1, iv1, -depth), at(iu1, iv1, depth), at(iu0, iv0, depth),
           out * -1.0f, tone * 0.8f);
      quad(at(ou0, ov0, -depth), at(ou1, ov1, -depth), at(ou1, ov1, depth), at(ou0, ov0, depth), out, tone);
    }
  } else if (q.shape == Shape::Dome) {
    // Kubbe: half.x yarıçap, 2*half.y yükseklik (Harran konisi ve revak kubbesi).
    constexpr int kRings = 4;
    const float base = c.y - h.y;
    auto at = [&](int ring, int k) {
      const float t = 0.5f * kPi * static_cast<float>(ring) / kRings;
      const float a = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(seg);
      return Vec3{c.x + h.x * std::cos(t) * std::cos(a), base + 2.0f * h.y * std::sin(t),
                  c.z + h.z * std::cos(t) * std::sin(a)};
    };
    for (int r = 0; r < kRings; ++r) {
      const float t = 0.5f * kPi * (static_cast<float>(r) + 0.5f) / kRings;
      for (int k = 0; k < seg; ++k) {
        const float a = 2.0f * kPi * (static_cast<float>(k) + 0.5f) / static_cast<float>(seg);
        const Vec3 n{std::cos(t) * std::cos(a), std::sin(t), std::cos(t) * std::sin(a)};
        const float tone = r % 2 ? 0.92f : 1.0f;
        quad(at(r, k), at(r, k + 1), at(r + 1, k + 1), at(r + 1, k), n, tone);
      }
    }
  } else if (q.shape == Shape::Roof) {
    // Beşik çatı: mahya z ekseni boyunca, kiremit sıraları değişen tonda.
    const float y0 = c.y - h.y, y1 = c.y + h.y;
    for (float s : {-1.0f, 1.0f}) {
      const float len = std::sqrt(h.x * h.x + 4.0f * h.y * h.y);
      const Vec3 n{s * 2.0f * h.y / len, h.x / len, 0.0f};
      for (int k = 0; k < 4; ++k) {
        const float f0 = static_cast<float>(k) / 4.0f, f1 = static_cast<float>(k + 1) / 4.0f;
        const float x0 = c.x + s * h.x * (1 - f0), x1 = c.x + s * h.x * (1 - f1);
        const float v0 = y0 + (y1 - y0) * f0, v1 = y0 + (y1 - y0) * f1;
        quad({x0, v0, c.z - h.z}, {x0, v0, c.z + h.z}, {x1, v1, c.z + h.z}, {x1, v1, c.z - h.z}, n,
             k % 2 ? 0.84f : 1.0f);
      }
      tri({c.x - h.x, y0, c.z + s * h.z}, {c.x + h.x, y0, c.z + s * h.z}, {c.x, y1, c.z + s * h.z},
          {0, 0, s}, 0.9f);
    }
  }
}

// Yuvarlatılmış uzuv: yerel Y ekseninde 8 kenarlı, uçları daralan prizma.
template <typename Emit>
void emitLimb(Vec3 c, Vec3 h, float pitch, Emit&& emit) {
  constexpr int kSides = 8;
  const float ys[4] = {-1.0f, -0.6f, 0.6f, 1.0f}, rs[4] = {0.72f, 1.08f, 1.08f, 0.72f};
  auto at = [&](int ring, int k) {
    const float a = 6.2831853f * static_cast<float>(k) / kSides;
    return c + rotPitch(Vec3{h.x * rs[ring] * std::cos(a), h.y * ys[ring], h.z * rs[ring] * std::sin(a)}, pitch);
  };
  auto normal = [&](int k, float y) {
    const float a = 6.2831853f * static_cast<float>(k) / kSides;
    return rotPitch(normalize(Vec3{std::cos(a), y, std::sin(a)}), pitch);
  };
  const float ny[4] = {-0.6f, -0.15f, 0.15f, 0.6f};
  for (int r = 0; r < 3; ++r)
    for (int k = 0; k < kSides; ++k) {
      const Vec3 p0[3] = {at(r, k), at(r, k + 1), at(r + 1, k + 1)};
      const Vec3 n0[3] = {normal(k, ny[r]), normal(k + 1, ny[r]), normal(k + 1, ny[r + 1])};
      const Vec3 p1[3] = {at(r, k), at(r + 1, k + 1), at(r + 1, k)};
      const Vec3 n1[3] = {normal(k, ny[r]), normal(k + 1, ny[r + 1]), normal(k, ny[r + 1])};
      emit(p0, n0);
      emit(p1, n1);
    }
  for (int end : {0, 3}) {  // kapaklar
    const Vec3 mid = c + rotPitch(Vec3{0.0f, h.y * ys[end], 0.0f}, pitch);
    const Vec3 up = rotPitch(Vec3{0.0f, ys[end], 0.0f}, pitch);
    for (int k = 0; k < kSides; ++k) {
      const Vec3 p[3] = {mid, at(end, k), at(end, k + 1)};
      const Vec3 n[3] = {up, up, up};
      emit(p, n);
    }
  }
}

}  // namespace urfa
