#pragma once
#include <vector>
#include "../game/Math.h"
#include "Pbr.h"
#include "TreeMesh.h"

namespace urfa {


// Basit, stilize aydınlatmalı kutu çizici (OpenGL ES 3.0 / OpenGL 3.3 core).
class Renderer {
public:
  bool init();  // GL bağlamı hazırken çağrılır
  void shutdown();
  void tree(float x, float z, float phase);
  void resize(int widthPx, int heightPx);
  void beginFrame(Vec3 eye, Vec3 target, Color sky);
  void box(Vec3 center, Vec3 half, Color color);
  void ramp(Vec3 center, Vec3 half, float rise, Color color);
  void obox(Vec3 center, Vec3 half, float pitch, Color color);  // X ekseni döndürmeli
  void ellipsoid(Vec3 center, Vec3 radii, float pitch, Color color);  // yumuşak anatomik hacim
  void tri(const Vec3 p[3], const Vec3 n[3], Color color);  // skin'lenmiş üçgen
  void rain(Vec3 center, float time, int count);  // hafif, deterministik yağmur parçacıkları
  void setWetness(float amount) { wetness_ = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount); }
  void endFrame();
  // HUD katmanı: 3D sahneden sonra piksel koordinatlarında (0,0 sol üst) çizilir.
  void beginOverlay(int widthPx, int heightPx);
  void endOverlay();
  // Sonraki çizimlerin yüzey parametreleri (metalik, pürüzlülük, su).
  void setSurface(const PbrSurface& s) { surface_ = s; }
  // Kalite: ortam kapanması ve su yansıması (Low'da kapalı).
  void setDetail(bool on) { detail_ = on; }
  // Bloom (parlak bölge yumuşatma): kapalıyken sahne doğrudan çizilir.
  void setBloom(bool on) { bloom_ = on; }
  // Ekran uzayı yansımaları (SSR). DENEYSEL ve varsayılan kapalı: ışın isabetlerinde
  // su yüzeyinde öz-isabet görülüyor. Yalnızca bloom/HDR hedefi açıkken etkilidir.
  void setSsr(bool on) { ssr_ = on; }
  // Sahne hedefi yüksek dinamik aralıklı (RGBA16F) mi.
  bool hdrActive() const { return hdr_; }
  bool ssrEnabled() const { return ssr_; }

private:
  struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float r, g, b;
    float metallic, roughness, mode;  // mode: 0 düz/ışıksız, 1 PBR, 2 su
    float masonry;                    // 1: kesme taş normal haritası
  };

  struct TreeBatch {
    unsigned vao = 0, mesh = 0, instances = 0;
    int count = 0;
    std::vector<TreeInstance> pending;
  };
  TreeBatch trees_[2];
  int uTree_ = -1, uSunDir_ = -1, uSun_ = -1, uAmbient_ = -1;
  int uLightDir_ = -1, uSunCol_ = -1, uAmbCol_ = -1, uBounceCol_ = -1, uPbrDetail_ = -1;
  int uNormalMap_ = -1;
  unsigned normalTex_ = 0;
  bool initNormalMap();
  std::vector<Vertex> verts_;
  unsigned vao_ = 0, vbo_ = 0, program_ = 0;
  int uViewProj_ = -1, uEye_ = -1, uFogColor_ = -1, uFogNear_ = -1, uFogFar_ = -1, uWetness_ = -1;
  Mat4 viewProj_;
  Vec3 eye_;
  Color fog_{0, 0, 0};
  int width_ = 1, height_ = 1;
  bool overlay_ = false;
  bool lit_ = true;      // false: HUD (ışıklandırma yok)
  bool detail_ = true;
  float wetness_ = 0.0f;
  PbrSurface surface_{0.0f, 0.9f, false};
  Light light_ = defaultLight();
  void flush();
  bool initPost();
  bool ensureTargets();
  bool buildTargets(bool hdr);
  void releaseTargets();
  void releaseGlTargets();
  bool hdr_ = false;  // sahne hedefi RGBA16F mi (yoksa RGBA8 geri dönüşü)
  void composite();
  bool bloom_ = true, postOk_ = false;
  bool sceneBound_ = false, composited_ = true;
  int outerFbo_ = 0;  // çağıranın framebuffer'ı (genelde 0)
  // sceneDepth_ artık bir derinlik dokusu (SSR okuyabilsin); maskTex_ yansıma maskesi (MRT #1).
  unsigned sceneFbo_ = 0, sceneColor_ = 0, sceneDepth_ = 0, maskTex_ = 0;
  unsigned ssrFbo_ = 0, ssrTex_ = 0, ssrProgram_ = 0;
  int uSsrScene_ = -1, uSsrDepth_ = -1, uSsrMask_ = -1, uSsrInvVP_ = -1, uSsrVP_ = -1, uSsrEye_ = -1;
  int uCompSsr_ = -1;
  bool ssr_ = false;  // deneysel: öz-isabet sorunu çözülene kadar varsayılan kapalı
  unsigned bloomFbo_[2] = {0, 0}, bloomTex_[2] = {0, 0};
  int sceneW_ = 0, sceneH_ = 0, bloomW_ = 0, bloomH_ = 0;
  unsigned postVao_ = 0, postVbo_ = 0, brightProgram_ = 0, blurProgram_ = 0, compositeProgram_ = 0;
  int uBrightSrc_ = -1, uBrightThr_ = -1, uBlurSrc_ = -1, uBlurDir_ = -1;
  int uCompScene_ = -1, uCompBloom_ = -1, uCompStrength_ = -1;
  float modeValue() const { return !lit_ ? 0.0f : (surface_.water ? 2.0f : 1.0f); }
};

}  // namespace urfa
