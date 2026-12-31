#pragma once
#include <vector>
#include "../game/Math.h"
#include "Pbr.h"

namespace urfa {


// Basit, stilize aydınlatmalı kutu çizici (OpenGL ES 3.0 / OpenGL 3.3 core).
class Renderer {
public:
  bool init();  // GL bağlamı hazırken çağrılır
  void resize(int widthPx, int heightPx);
  void beginFrame(Vec3 eye, Vec3 target, Color sky);
  void box(Vec3 center, Vec3 half, Color color);
  void ellipsoid(Vec3 center, Vec3 half, float pitch, Color color, int segments = 10);
  void arch(Vec3 center, float radius, float depth, float thickness, Color color, int segments = 12);
  void cone(Vec3 center, Vec3 half, Color color, int segments = 12);
  void setAtmosphere(float time, float fogFar) { time_ = time; fogFar_ = fogFar; }
  void obox(Vec3 center, Vec3 half, float pitch, Color color);  // X ekseni döndürmeli
  void tri(const Vec3 p[3], const Vec3 n[3], Color color);  // skin'lenmiş üçgen
  void endFrame();
  // HUD katmanı: 3D sahneden sonra piksel koordinatlarında (0,0 sol üst) çizilir.
  void beginOverlay(int widthPx, int heightPx);
  void endOverlay();
  // Sonraki çizimlerin yüzey parametreleri (metalik, pürüzlülük, su).
  void setSurface(const PbrSurface& s) { surface_ = s; }
  // Kalite: ortam kapanması ve su yansıması (Low'da kapalı).
  void setDetail(bool on) { detail_ = on; }

private:
  struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float r, g, b;
    float water, edge;
  };

  std::vector<Vertex> verts_;
  unsigned vao_ = 0, vbo_ = 0, program_ = 0;
  int uViewProj_ = -1, uEye_ = -1, uFogColor_ = -1, uFogNear_ = -1, uFogFar_ = -1;
  Mat4 viewProj_;
  int uTime_ = -1, uDetail_ = -1, uOverlay_ = -1;
  float time_ = 0.0f, fogFar_ = 120.0f;
  Vec3 eye_;
  Color fog_{0, 0, 0};
  int width_ = 1, height_ = 1;
  bool overlay_ = false;
  bool lit_ = true;      // false: HUD (ışıklandırma yok)
  bool detail_ = true;
  PbrSurface surface_{0.0f, 0.9f, false};
  Light light_ = defaultLight();
  void flush();
  Color shadeAt(Color albedo, Vec3 p, Vec3 n) const;
};

}  // namespace urfa
