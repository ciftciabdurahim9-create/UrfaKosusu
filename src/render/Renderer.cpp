#include "Renderer.h"
#include <cstddef>
#include <cstdio>

#if defined(__ANDROID__)
#include <GLES3/gl3.h>
#else
#include <SDL3/SDL.h>
#ifdef _WIN32
#define GFX_APIENTRY __stdcall
#else
#define GFX_APIENTRY
#endif

// Desktop: GL 3.3 fonksiyonları çalışma zamanında SDL üzerinden yüklenir.
// Gl başlıkları eklenmez; sabitler ve tipler burada tanımlanır.
using GLuint = unsigned int;
using GLint = int;
using GLenum = unsigned int;
using GLsizei = int;
using GLsizeiptr = std::ptrdiff_t;
using GLfloat = float;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLchar = char;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_FLOAT 0x1406
#define GL_TRIANGLES 0x0004
#define GL_COLOR_BUFFER_BIT 0x00004000u
#define GL_DEPTH_BUFFER_BIT 0x00000100u
#define GL_DEPTH_TEST 0x0B71
#define GL_ARRAY_BUFFER 0x8892
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84

#define GFX_FN(ret, name, ...) \
  using PFN_##name = ret (GFX_APIENTRY*)(__VA_ARGS__); \
  static PFN_##name name = nullptr;

GFX_FN(void, glViewport, GLint, GLint, GLsizei, GLsizei)
GFX_FN(void, glClearColor, GLfloat, GLfloat, GLfloat, GLfloat)
GFX_FN(void, glClear, GLbitfield)
GFX_FN(void, glEnable, GLenum)
GFX_FN(void, glDisable, GLenum)
GFX_FN(void, glDrawArrays, GLenum, GLint, GLsizei)
GFX_FN(void, glGenVertexArrays, GLsizei, GLuint*)
GFX_FN(void, glBindVertexArray, GLuint)
GFX_FN(void, glGenBuffers, GLsizei, GLuint*)
GFX_FN(void, glBindBuffer, GLenum, GLuint)
GFX_FN(void, glBufferData, GLenum, GLsizeiptr, const void*, GLenum)
GFX_FN(void, glEnableVertexAttribArray, GLuint)
GFX_FN(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)
GFX_FN(GLuint, glCreateShader, GLenum)
GFX_FN(void, glShaderSource, GLuint, GLsizei, const GLchar* const*, const GLint*)
GFX_FN(void, glCompileShader, GLuint)
GFX_FN(void, glGetShaderiv, GLuint, GLenum, GLint*)
GFX_FN(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei*, GLchar*)
GFX_FN(void, glDeleteShader, GLuint)
GFX_FN(GLuint, glCreateProgram, void)
GFX_FN(void, glAttachShader, GLuint, GLuint)
GFX_FN(void, glLinkProgram, GLuint)
GFX_FN(void, glGetProgramiv, GLuint, GLenum, GLint*)
GFX_FN(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei*, GLchar*)
GFX_FN(void, glUseProgram, GLuint)
GFX_FN(GLint, glGetUniformLocation, GLuint, const GLchar*)
GFX_FN(void, glUniformMatrix4fv, GLint, GLsizei, GLboolean, const GLfloat*)
GFX_FN(void, glUniform3f, GLint, GLfloat, GLfloat, GLfloat)
GFX_FN(void, glUniform1f, GLint, GLfloat)

namespace {
template <typename T>
bool loadFn(T& out, const char* name) {
  out = reinterpret_cast<T>(SDL_GL_GetProcAddress(name));
  return out != nullptr;
}

bool loadGl() {
#define GFX_LOAD(fn)                                                          \
  if (!loadFn(fn, #fn)) {                                                     \
    std::fprintf(stderr, "GL fonksiyonu yuklenemedi: %s\n", #fn);            \
    return false;                                                             \
  }
  GFX_LOAD(glViewport) GFX_LOAD(glClearColor) GFX_LOAD(glClear) GFX_LOAD(glEnable) GFX_LOAD(glDisable)
  GFX_LOAD(glDrawArrays) GFX_LOAD(glGenVertexArrays) GFX_LOAD(glBindVertexArray)
  GFX_LOAD(glGenBuffers) GFX_LOAD(glBindBuffer) GFX_LOAD(glBufferData)
  GFX_LOAD(glEnableVertexAttribArray) GFX_LOAD(glVertexAttribPointer)
  GFX_LOAD(glCreateShader) GFX_LOAD(glShaderSource) GFX_LOAD(glCompileShader)
  GFX_LOAD(glGetShaderiv) GFX_LOAD(glGetShaderInfoLog) GFX_LOAD(glDeleteShader)
  GFX_LOAD(glCreateProgram) GFX_LOAD(glAttachShader) GFX_LOAD(glLinkProgram)
  GFX_LOAD(glGetProgramiv) GFX_LOAD(glGetProgramInfoLog) GFX_LOAD(glUseProgram)
  GFX_LOAD(glGetUniformLocation) GFX_LOAD(glUniformMatrix4fv) GFX_LOAD(glUniform3f)
  GFX_LOAD(glUniform1f)
#undef GFX_LOAD
  return true;
}
}  // namespace
#endif

namespace {
#if defined(__ANDROID__)
const char* kHeader = "#version 300 es\nprecision mediump float;\n";
#else
const char* kHeader = "#version 330 core\n";
#endif

const char* kVertBody = R"(
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
uniform mat4 uViewProj;
layout(location = 3) in float aPattern;
out highp vec3 vWorld;
out float vPattern;
out vec3 vNormal;
out vec3 vColor;
void main() {
  vWorld = aPos;
  vNormal = aNormal;
  vColor = aColor;
  vPattern = aPattern;
  gl_Position = uViewProj * vec4(aPos, 1.0);
}
)";

const char* kFragBody = R"(
in highp vec3 vWorld;
in float vPattern;
in vec3 vNormal;
in vec3 vColor;
uniform vec3 uEye;
uniform vec3 uFogColor;
uniform float uFogNear;
uniform float uFogFar;
out vec4 fragColor;
float hash(highp vec2 p) { return fract(sin(dot(mod(p, 97.0), vec2(12.9898, 78.233))) * 43758.5); }
// Derzli örgü: taş başına ton farkı, derz koyu, üst kenarda ışık pahı
float blocks(highp vec2 uv, vec2 size, float gap) {
  highp vec2 q = uv / size;
  q.x += 0.5 * mod(floor(q.y), 2.0);
  vec2 f = fract(q) * size;
  float edge = min(min(f.x, size.x - f.x), min(f.y, size.y - f.y));
  float tone = 0.86 + 0.24 * hash(floor(q));
  float bevel = 1.0 + 0.10 * step(size.y - 3.0 * gap, f.y);
  return mix(0.62, tone * bevel, smoothstep(gap * 0.5, gap * 1.5, edge));
}
float noise(highp vec2 p) {
  highp vec2 i = floor(p);
  vec2 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
             mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float surfaceTex(int id, vec3 n) {
  highp vec3 p = vWorld;
  highp vec2 uv = abs(n.y) > 0.7 ? p.xz : (abs(n.x) > 0.7 ? p.zy : p.xy);
  float grain = (0.95 + 0.10 * hash(floor(uv * 14.0))) * (0.86 + 0.28 * noise(uv * 1.7));  // aşınma lekeleri
  if (id == 1) return blocks(uv, vec2(0.90, 0.42), 0.025) * grain;
  if (id == 2) return blocks(uv, vec2(0.46, 0.18), 0.015) * grain;
  if (id == 3) return blocks(uv, vec2(0.62, 0.62), 0.025) * grain;
  if (id == 4) return (0.86 + 0.20 * hash(vec2(floor(uv.x / 0.18), 3.0))) * grain;
  if (id == 5) return blocks(uv, vec2(0.28, 0.34), 0.02);
  return 1.0;
}
void main() {
  vec3 n = normalize(vNormal);
  int id = int(vPattern + 0.5);
  vec3 lit = id > 0 ? vColor * surfaceTex(id, n) : vColor;  // ışıklandırma CPU'da (PBR, src/render/Pbr.cpp)
  if (uFogNear < 1000.0 && n.y > 0.7 && vWorld.y < 0.05) {  // sahne zemini: duvar diplerine gölge
    lit *= 1.0 - 0.34 * smoothstep(1.8, 4.6, vWorld.x) - 0.14 * smoothstep(2.8, 4.8, -vWorld.x);
  }
  float d = distance(vWorld, uEye);
  float f = clamp((d - uFogNear) / (uFogFar - uFogNear), 0.0, 1.0);
  fragColor = vec4(mix(lit, uFogColor, f), 1.0);
}
)";

GLuint compileShader(GLenum type, const char* body) {
  const char* src[2] = {kHeader, body};
  GLuint s = glCreateShader(type);
  glShaderSource(s, 2, src, nullptr);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[1024];
    glGetShaderInfoLog(s, sizeof(log), nullptr, log);
    std::fprintf(stderr, "Shader hatasi: %s\n", log);
    glDeleteShader(s);
    return 0;
  }
  return s;
}

GLuint buildProgram() {
  GLuint vs = compileShader(GL_VERTEX_SHADER, kVertBody);
  GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFragBody);
  if (!vs || !fs) return 0;
  GLuint p = glCreateProgram();
  glAttachShader(p, vs);
  glAttachShader(p, fs);
  glLinkProgram(p);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint ok = 0;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[1024];
    glGetProgramInfoLog(p, sizeof(log), nullptr, log);
    std::fprintf(stderr, "Program link hatasi: %s\n", log);
    return 0;
  }
  return p;
}
}  // namespace

namespace urfa {

bool Renderer::init() {
#if !defined(__ANDROID__)
  if (!loadGl()) return false;
#endif
  program_ = buildProgram();
  if (!program_) return false;
  verts_.reserve(120000);  // kare başına yeniden ayırmayı önler

  uViewProj_ = glGetUniformLocation(program_, "uViewProj");
  uEye_ = glGetUniformLocation(program_, "uEye");
  uFogColor_ = glGetUniformLocation(program_, "uFogColor");
  uFogNear_ = glGetUniformLocation(program_, "uFogNear");
  uFogFar_ = glGetUniformLocation(program_, "uFogFar");

  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  const GLsizei stride = sizeof(Vertex);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(0));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(3 * sizeof(float)));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(6 * sizeof(float)));
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(9 * sizeof(float)));
  glEnable(GL_DEPTH_TEST);
  return true;
}

void Renderer::resize(int widthPx, int heightPx) {
  width_ = widthPx > 1 ? widthPx : 1;
  height_ = heightPx > 1 ? heightPx : 1;
}

void Renderer::beginFrame(Vec3 eye, Vec3 target, Color sky) {
  verts_.clear();
  eye_ = eye;
  fog_ = sky;
  const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
  viewProj_ = mul(perspective(0.95f, aspect, 0.1f, 200.0f),
                  lookAt(eye, target, Vec3{0.0f, 1.0f, 0.0f}));
  glViewport(0, 0, width_, height_);
  glClearColor(sky.r, sky.g, sky.b, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

Color Renderer::shadeAt(Color albedo, Vec3 p, Vec3 n) const {
  if (!lit_) return albedo;  // HUD: düz renk
  const Vec3 v = normalize(eye_ - p);
  const float ao = detail_ ? aoFromHeight(p.y) : 1.0f;
  const Color env = detail_ ? fog_ : Color{0.0f, 0.0f, 0.0f};  // su yansıması: gökyüzü
  return shadePbr(surface_, albedo, normalize(n), v, light_, ao, env);
}

void Renderer::box(Vec3 c, Vec3 h, Color col) { obox(c, h, 0.0f, col); }

void Renderer::obox(Vec3 c, Vec3 h, float pitch, Color col) {
  const float hs[3] = {h.x, h.y, h.z};
  // Her yüz için iki üçgen; arka yüz eleme kapalı olduğundan sarım önemli değil.
  const float corners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
  for (int axis = 0; axis < 3; ++axis) {
    const int a1 = (axis + 1) % 3;
    const int a2 = (axis + 2) % 3;
    for (int sgn = -1; sgn <= 1; sgn += 2) {
      float nl[3] = {0.0f, 0.0f, 0.0f};
      nl[axis] = static_cast<float>(sgn);
      const Vec3 wn = rotPitch(Vec3{nl[0], nl[1], nl[2]}, pitch);
      const Vec3 fc = c + rotPitch(Vec3{nl[0] * hs[0], nl[1] * hs[1], nl[2] * hs[2]}, pitch);
      if (lit_ && dot(wn, eye_ - fc) <= 0.0f) continue;  // arka yüz: ışık hesabı ve çizim yok
      for (int k = 0; k < 6; ++k) {
        float p[3];
        p[axis] = static_cast<float>(sgn) * hs[axis];
        p[a1] = corners[k][0] * hs[a1];
        p[a2] = corners[k][1] * hs[a2];
        const Vec3 wp = c + rotPitch(Vec3{p[0], p[1], p[2]}, pitch);
        const Color sc = shadeAt(col, wp, wn);
        verts_.push_back({wp.x, wp.y, wp.z, wn.x, wn.y, wn.z, sc.r, sc.g, sc.b, lit_ ? surface_.pattern : 0.0f});
      }
    }
  }
}

void Renderer::tri(const Vec3 p[3], const Vec3 n[3], Color col) {
  for (int k = 0; k < 3; ++k) {
    const Color sc = shadeAt(col, p[k], n[k]);
    verts_.push_back({p[k].x, p[k].y, p[k].z, n[k].x, n[k].y, n[k].z, sc.r, sc.g, sc.b, lit_ ? surface_.pattern : 0.0f});
  }
}

void Renderer::triCulled(const Vec3 p[3], const Vec3 n[3], Color col) {
  if (dot(n[0], eye_ - p[0]) > 0.0f) tri(p, n, col);
}

void Renderer::endFrame() { flush(); }

void Renderer::beginOverlay(int widthPx, int heightPx) {
  flush();  // sahne çizildi
  overlay_ = true;
  lit_ = false;
  glDisable(GL_DEPTH_TEST);
  viewProj_ = orthographic(0.0f, static_cast<float>(widthPx), static_cast<float>(heightPx), 0.0f, -10.0f, 10.0f);
  glClear(GL_DEPTH_BUFFER_BIT);  // HUD her zaman üstte
}

void Renderer::endOverlay() {
  flush();
  overlay_ = false;
  lit_ = true;
  glEnable(GL_DEPTH_TEST);
}

void Renderer::flush() {
  if (verts_.empty()) return;
  glUseProgram(program_);
  glUniformMatrix4fv(uViewProj_, 1, GL_FALSE, viewProj_.m);
  glUniform3f(uEye_, eye_.x, eye_.y, eye_.z);
  glUniform3f(uFogColor_, fog_.r, fog_.g, fog_.b);
  // HUD'da sis kapalı: çok uzak eşikler
  glUniform1f(uFogNear_, overlay_ ? 1.0e6f : 35.0f);
  glUniform1f(uFogFar_, overlay_ ? 1.0e6f + 1.0f : 150.0f);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts_.size() * sizeof(Vertex)),
               verts_.data(), GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts_.size()));
  verts_.clear();
}

}  // namespace urfa
