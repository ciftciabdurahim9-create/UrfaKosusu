// Offscreen GLES 3 kontrolü: bloom açıkken parlak bir kutunun etrafı daha parlak olmalı.
// Başlık dosyası gerekmez; EGL fonksiyonları libEGL ile, GL fonksiyonları eglGetProcAddress ile bağlanır.
// Derleme (Linux, Mesa EGL/GLES gerekir):
//   g++ -std=c++17 -O1 -Itools/sdl_stub -Isrc tools/gl_check/bloom_check.cpp
//       src/render/Renderer.cpp src/render/Pbr.cpp -lEGL -o build/bloom_check
// Çalıştırma: ./build/bloom_check
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include <SDL3/SDL.h>
#include "render/Palette.h"
#include "render/Renderer.h"

using EGLDisplayT = void*;
using EGLConfigT = void*;
using EGLSurfaceT = void*;
using EGLContextT = void*;
using EGLIntT = int;
extern "C" {
EGLDisplayT eglGetDisplay(void*);
unsigned eglInitialize(EGLDisplayT, EGLIntT*, EGLIntT*);
unsigned eglChooseConfig(EGLDisplayT, const EGLIntT*, EGLConfigT*, EGLIntT, EGLIntT*);
unsigned eglBindAPI(unsigned);
EGLSurfaceT eglCreatePbufferSurface(EGLDisplayT, EGLConfigT, const EGLIntT*);
EGLContextT eglCreateContext(EGLDisplayT, EGLConfigT, EGLContextT, const EGLIntT*);
unsigned eglMakeCurrent(EGLDisplayT, EGLSurfaceT, EGLSurfaceT, EGLContextT);
void* eglGetProcAddress(const char*);
}

// GL fonksiyonları eglGetProcAddress ile yüklenir (masaüstü GL 3.3 core bağlamı için).
using PFNBindFramebuffer = void (*)(unsigned, unsigned);
using PFNGenFramebuffers = void (*)(int, unsigned*);
using PFNGenRenderbuffers = void (*)(int, unsigned*);
using PFNBindRenderbuffer = void (*)(unsigned, unsigned);
using PFNRenderbufferStorage = void (*)(unsigned, unsigned, int, int);
using PFNFramebufferRenderbuffer = void (*)(unsigned, unsigned, unsigned, unsigned);
using PFNReadPixels = void (*)(int, int, int, int, unsigned, unsigned, void*);
PFNBindFramebuffer glBindFramebuffer;
PFNGenFramebuffers glGenFramebuffers;
PFNGenRenderbuffers glGenRenderbuffers;
PFNBindRenderbuffer glBindRenderbuffer;
PFNRenderbufferStorage glRenderbufferStorage;
PFNFramebufferRenderbuffer glFramebufferRenderbuffer;
PFNReadPixels glReadPixels;

// Renderer masaüstü yolunda GL fonksiyonlarını bu işlevle yükler.
SDL_FunctionPointer SDL_GL_GetProcAddress(const char* proc) {
  return reinterpret_cast<SDL_FunctionPointer>(eglGetProcAddress(proc));
}

namespace {
constexpr int W = 320, H = 480;
constexpr unsigned kGlFramebuffer = 0x8D40, kGlRgba = 0x1908, kGlRgba8 = 0x8058, kGlUnsignedByte = 0x1401;

bool makeContext() {
  // Yüzeysiz (surfaceless) bağlam: çıktı harness'in kendi FBO'suna yazılır.
  using GetPlatformDisplayFn = EGLDisplayT (*)(unsigned, void*, const EGLIntT*);
  auto getPlatformDisplay = reinterpret_cast<GetPlatformDisplayFn>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
  if (!getPlatformDisplay) return false;
  EGLDisplayT dpy = getPlatformDisplay(0x31DD /*PLATFORM_DEVICE_EXT*/, nullptr, nullptr);
  if (!dpy || !eglInitialize(dpy, nullptr, nullptr)) return false;
  eglBindAPI(0x30A2 /*OPENGL_API*/);
  const EGLIntT ctxAttr[] = {0x3098 /*MAJOR_VERSION*/, 3, 0x30FB /*MINOR_VERSION*/, 3,
                             0x30FD /*PROFILE_MASK*/, 0x1 /*CORE*/, 0x3038};
  EGLContextT ctx = eglCreateContext(dpy, nullptr, nullptr, ctxAttr);
  if (!ctx || !eglMakeCurrent(dpy, nullptr, nullptr, ctx)) return false;
  glBindFramebuffer = reinterpret_cast<PFNBindFramebuffer>(eglGetProcAddress("glBindFramebuffer"));
  glGenFramebuffers = reinterpret_cast<PFNGenFramebuffers>(eglGetProcAddress("glGenFramebuffers"));
  glGenRenderbuffers = reinterpret_cast<PFNGenRenderbuffers>(eglGetProcAddress("glGenRenderbuffers"));
  glBindRenderbuffer = reinterpret_cast<PFNBindRenderbuffer>(eglGetProcAddress("glBindRenderbuffer"));
  glRenderbufferStorage = reinterpret_cast<PFNRenderbufferStorage>(eglGetProcAddress("glRenderbufferStorage"));
  glFramebufferRenderbuffer = reinterpret_cast<PFNFramebufferRenderbuffer>(eglGetProcAddress("glFramebufferRenderbuffer"));
  glReadPixels = reinterpret_cast<PFNReadPixels>(eglGetProcAddress("glReadPixels"));
  return glBindFramebuffer && glGenFramebuffers && glGenRenderbuffers && glBindRenderbuffer &&
         glRenderbufferStorage && glFramebufferRenderbuffer && glReadPixels;
}

// Harness'in çıktı hedefi: RGBA8 renk + derinlik tamponlu bir FBO.
unsigned makeTargetFbo() {
  unsigned fbo = 0, color = 0, depth = 0;
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(kGlFramebuffer, fbo);
  glGenRenderbuffers(1, &color);
  glBindRenderbuffer(0x8D41, color);
  glRenderbufferStorage(0x8D41, kGlRgba8, W, H);
  glFramebufferRenderbuffer(kGlFramebuffer, 0x8CE0, 0x8D41, color);
  glGenRenderbuffers(1, &depth);
  glBindRenderbuffer(0x8D41, depth);
  glRenderbufferStorage(0x8D41, 0x81A5 /*DEPTH_COMPONENT16*/, W, H);
  glFramebufferRenderbuffer(kGlFramebuffer, 0x8D00, 0x8D41, depth);
  return fbo;
}

std::vector<unsigned char> renderScene(urfa::Renderer& r, bool bloom, bool masonry = true, bool ssr = true) {
  using namespace urfa;
  const unsigned fbo = makeTargetFbo();
  glBindFramebuffer(kGlFramebuffer, fbo);
  r.setDetail(true);
  r.setBloom(bloom);
  r.setSsr(ssr);
  r.resize(W, H);
  // Kamera biraz yukarıda: beyaz kutunun güneşli üst yüzü görünür (parlayan yüzey).
  const Vec3 eye{0.0f, 3.0f, 0.0f}, target{0.0f, 1.0f, 10.0f};
  r.beginFrame(eye, target, Color{0.30f, 0.30f, 0.32f});
  PbrSurface stone = pbrOf(Material::Stone);
  stone.masonry = masonry;
  r.setSurface(stone);
  r.box({0.0f, 1.0f, 10.0f}, {0.9f, 1.0f, 0.9f}, Color{1.0f, 1.0f, 1.0f});
  // Su (mod 2) ve metal (Gold) yüzeyleri de aynı karede: GPU yolu bunları da kapsamalı.
  r.setSurface(pbrOf(Material::Water));
  r.box({-2.2f, 0.25f, 7.0f}, {0.8f, 0.25f, 0.8f}, colorOf(Material::Water));
  r.setSurface(pbrOf(Material::Gold));
  r.box({2.2f, 1.0f, 12.0f}, {0.7f, 1.0f, 0.7f}, colorOf(Material::Gold));
  r.endFrame();
  std::vector<unsigned char> px(static_cast<size_t>(W) * H * 4);
  glBindFramebuffer(kGlFramebuffer, fbo);
  glReadPixels(0, 0, W, H, kGlRgba, kGlUnsignedByte, px.data());
  return px;
}

double rowsLuminance(const std::vector<unsigned char>& px, int y0, int y1) {
  double s = 0.0;
  for (int y = y0; y < y1; ++y)
    for (int x = 0; x < W; ++x) {
      const size_t i = (static_cast<size_t>(y) * W + x) * 4;
      s += px[i] + px[i + 1] + px[i + 2];
    }
  return s / ((y1 - y0) * W);
}

double luminanceSum(const std::vector<unsigned char>& px) {
  double s = 0.0;
  for (size_t i = 0; i + 3 < px.size(); i += 4) s += px[i] + px[i + 1] + px[i + 2];
  return s;
}
}  // namespace

int main() {
  if (!makeContext()) {
    std::puts("SKIP: EGL/GLES3 baglami olusturulamadi");
    return 0;
  }
  urfa::Renderer r;
  if (!r.init()) {
    std::puts("FAIL: Renderer::init");
    return 1;
  }
  const auto off = renderScene(r, false);
  const auto on = renderScene(r, true);
  std::printf("hdr scene target: %s\n", r.hdrActive() ? "RGBA16F" : "RGBA8 (geri donus)");
  const auto plain = renderScene(r, true, false);
  // SSR'ın etkisini bloom'dan ayırmak için aynı kareyi SSR kapalı render et.
  const auto noSsr = renderScene(r, true, true, false);
  {
    long changed = 0; int maxd = 0;
    for (size_t i = 0; i < on.size(); i += 4) {
      int d = 0;
      for (int c = 0; c < 3; ++c) d = std::max(d, std::abs(int(on[i + c]) - int(noSsr[i + c])));
      if (d > 2) ++changed;
      maxd = std::max(maxd, d);
    }
    std::printf("ssr effect: changed pixels=%ld max channel diff=%d\n", changed, maxd);
    if (std::FILE* f = std::fopen("/tmp/bloom_nossr.rgba", "wb")) {
      std::fwrite(noSsr.data(), 1, noSsr.size(), f);
      std::fclose(f);
    }
  }
  const double sOff = luminanceSum(off), sOn = luminanceSum(on);
  std::printf("luminance off=%.0f on=%.0f ratio=%.4f\n", sOff, sOn, sOn / sOff);
  // İnceleme için ham RGBA dosyaları (alt satır üstte olacak şekilde okunur).
  for (const auto& [name, px] : {std::pair<const char*, const std::vector<unsigned char>*>{"off", &off},
                                  {"on", &on}}) {
    if (std::FILE* f = std::fopen((std::string("/tmp/bloom_") + name + ".rgba").c_str(), "wb")) {
      std::fwrite(px->data(), 1, px->size(), f);
      std::fclose(f);
    }
  }
  r.shutdown();
  // Gökyüzü (üst satırlar) bloom ile yıkanmamalı; parlak yüzey etrafı ise aydınlanmalı.
  const double skyOff = rowsLuminance(off, 0, 40), skyOn = rowsLuminance(on, 0, 40);
  std::printf("sky off=%.1f on=%.1f\n", skyOff, skyOn);
  if (!(sOn > sOff * 1.002)) {
    std::puts("FAIL: bloom acikken parlaklik artmadi");
    return 1;
  }
  if (std::fabs(skyOn - skyOff) > skyOff * 0.03) {
    std::puts("FAIL: bloom gokyuzunu yikadi");
    return 1;
  }
  // Normal haritası taş yüzeyde ayrıntı eklemeli; gökyüzü etkilenmemeli.
  double mapDiff = 0.0;
  for (size_t i = 0; i < on.size(); ++i) mapDiff += std::fabs(static_cast<double>(on[i]) - plain[i]);
  mapDiff /= static_cast<double>(on.size());
  std::printf("normal map mean diff=%.3f\n", mapDiff);
  if (!(mapDiff > 0.05)) {
    std::puts("FAIL: kesme taş normal haritası etkisiz");
    return 1;
  }
  std::puts("OK: bloom parlak yuzeyi aydinlatiyor, gokyuzu korunuyor, normal harita uygulaniyor");
  return 0;
}
