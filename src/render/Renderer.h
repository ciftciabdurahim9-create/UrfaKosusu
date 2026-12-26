#pragma once
#include <vector>
#include "../game/Math.h"

namespace urfa {

struct Color {
  float r, g, b;
};

// Basit, stilize aydınlatmalı kutu çizici (OpenGL ES 3.0 / OpenGL 3.3 core).
class Renderer {
public:
  bool init();  // GL bağlamı hazırken çağrılır
  void resize(int widthPx, int heightPx);
  void beginFrame(Vec3 eye, Vec3 target, Color sky);
  void box(Vec3 center, Vec3 half, Color color);
  void obox(Vec3 center, Vec3 half, float pitch, Color color);  // X ekseni döndürmeli
  void tri(const Vec3 p[3], const Vec3 n[3], Color color);  // skin'lenmiş üçgen
  void endFrame();

private:
  struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float r, g, b;
  };

  std::vector<Vertex> verts_;
  unsigned vao_ = 0, vbo_ = 0, program_ = 0;
  int uViewProj_ = -1, uEye_ = -1, uFogColor_ = -1, uFogNear_ = -1, uFogFar_ = -1;
  Mat4 viewProj_;
  Vec3 eye_;
  Color fog_{0, 0, 0};
  int width_ = 1, height_ = 1;
};

}  // namespace urfa
