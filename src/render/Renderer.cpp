#include "Renderer.h"
#include "NormalMap.h"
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
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_INFO_LOG_LENGTH 0x8B84
#define GL_FRAMEBUFFER 0x8D40
#define GL_FRAMEBUFFER_BINDING 0x8CA6
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_RENDERBUFFER 0x8D41
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_DEPTH_COMPONENT16 0x81A5
#ifndef GL_COLOR_ATTACHMENT1
#define GL_COLOR_ATTACHMENT1 0x8CE1
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_DEPTH_COMPONENT
#define GL_DEPTH_COMPONENT 0x1902
#endif
#ifndef GL_UNSIGNED_INT
#define GL_UNSIGNED_INT 0x1405
#endif
#ifndef GL_NEAREST
#define GL_NEAREST 0x2600
#endif
#ifndef GL_TEXTURE3
#define GL_TEXTURE3 0x84C3
#endif
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE1 0x84C1
#define GL_TEXTURE2 0x84C2
#define GL_RGBA16F 0x881A
#define GL_RGBA 0x1908
#define GL_RGBA8 0x8058
#define GL_UNSIGNED_BYTE 0x1401
#define GL_LINEAR 0x2601
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_TRIANGLE_STRIP 0x0005
#define GL_REPEAT 0x2901
#define GL_LINEAR_MIPMAP_LINEAR 0x2703

#define GFX_FN(ret, name, ...) \
  using PFN_##name = ret (GFX_APIENTRY*)(__VA_ARGS__); \
  static PFN_##name name = nullptr;

GFX_FN(void, glViewport, GLint, GLint, GLsizei, GLsizei)
GFX_FN(void, glClearColor, GLfloat, GLfloat, GLfloat, GLfloat)
GFX_FN(void, glClear, GLbitfield)
GFX_FN(void, glEnable, GLenum)
GFX_FN(void, glDisable, GLenum)
GFX_FN(void, glDrawArrays, GLenum, GLint, GLsizei)
GFX_FN(void, glDrawArraysInstanced, GLenum, GLint, GLsizei, GLsizei)
GFX_FN(void, glVertexAttribDivisor, GLuint, GLuint)
GFX_FN(void, glDeleteVertexArrays, GLsizei, const GLuint*)
GFX_FN(void, glDeleteBuffers, GLsizei, const GLuint*)
GFX_FN(GLboolean, glIsProgram, GLuint)
GFX_FN(void, glDeleteProgram, GLuint)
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
GFX_FN(void, glUniform1i, GLint, GLint)
GFX_FN(void, glUniform2f, GLint, GLfloat, GLfloat)
GFX_FN(void, glGetIntegerv, GLenum, GLint*)
GFX_FN(void, glGenFramebuffers, GLsizei, GLuint*)
GFX_FN(void, glDeleteFramebuffers, GLsizei, const GLuint*)
GFX_FN(void, glBindFramebuffer, GLenum, GLuint)
GFX_FN(GLenum, glCheckFramebufferStatus, GLenum)
GFX_FN(void, glFramebufferTexture2D, GLenum, GLenum, GLenum, GLuint, GLint)
GFX_FN(void, glFramebufferRenderbuffer, GLenum, GLenum, GLenum, GLuint)
GFX_FN(void, glDrawBuffers, GLsizei, const GLenum*)
GFX_FN(void, glGenRenderbuffers, GLsizei, GLuint*)
GFX_FN(void, glDeleteRenderbuffers, GLsizei, const GLuint*)
GFX_FN(void, glBindRenderbuffer, GLenum, GLuint)
GFX_FN(void, glRenderbufferStorage, GLenum, GLenum, GLsizei, GLsizei)
GFX_FN(void, glGenTextures, GLsizei, GLuint*)
GFX_FN(void, glDeleteTextures, GLsizei, const GLuint*)
GFX_FN(void, glBindTexture, GLenum, GLuint)
GFX_FN(void, glTexImage2D, GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)
GFX_FN(void, glTexParameteri, GLenum, GLenum, GLint)
GFX_FN(void, glActiveTexture, GLenum)
GFX_FN(void, glGenerateMipmap, GLenum)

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
  GFX_LOAD(glDrawArraysInstanced) GFX_LOAD(glVertexAttribDivisor)
  GFX_LOAD(glDeleteVertexArrays) GFX_LOAD(glDeleteBuffers) GFX_LOAD(glDeleteProgram) GFX_LOAD(glIsProgram)
  GFX_LOAD(glDrawArrays) GFX_LOAD(glGenVertexArrays) GFX_LOAD(glBindVertexArray)
  GFX_LOAD(glGenBuffers) GFX_LOAD(glBindBuffer) GFX_LOAD(glBufferData)
  GFX_LOAD(glEnableVertexAttribArray) GFX_LOAD(glVertexAttribPointer)
  GFX_LOAD(glCreateShader) GFX_LOAD(glShaderSource) GFX_LOAD(glCompileShader)
  GFX_LOAD(glGetShaderiv) GFX_LOAD(glGetShaderInfoLog) GFX_LOAD(glDeleteShader)
  GFX_LOAD(glCreateProgram) GFX_LOAD(glAttachShader) GFX_LOAD(glLinkProgram)
  GFX_LOAD(glGetProgramiv) GFX_LOAD(glGetProgramInfoLog) GFX_LOAD(glUseProgram)
  GFX_LOAD(glGetUniformLocation) GFX_LOAD(glUniformMatrix4fv) GFX_LOAD(glUniform3f)
  GFX_LOAD(glUniform1f) GFX_LOAD(glUniform1i) GFX_LOAD(glUniform2f) GFX_LOAD(glGetIntegerv)
  GFX_LOAD(glGenFramebuffers) GFX_LOAD(glDeleteFramebuffers) GFX_LOAD(glBindFramebuffer)
  GFX_LOAD(glCheckFramebufferStatus) GFX_LOAD(glFramebufferTexture2D) GFX_LOAD(glFramebufferRenderbuffer)
  GFX_LOAD(glGenRenderbuffers) GFX_LOAD(glDeleteRenderbuffers) GFX_LOAD(glBindRenderbuffer)
  GFX_LOAD(glRenderbufferStorage) GFX_LOAD(glDrawBuffers) GFX_LOAD(glGenTextures) GFX_LOAD(glDeleteTextures)
  GFX_LOAD(glBindTexture) GFX_LOAD(glTexImage2D) GFX_LOAD(glTexParameteri) GFX_LOAD(glActiveTexture) GFX_LOAD(glGenerateMipmap)
#undef GFX_LOAD
  return true;
}
}  // namespace
#endif

namespace {
#if defined(__ANDROID__)
const char* kHeader = "#version 300 es\nprecision highp float;\n";
#else
const char* kHeader = "#version 330 core\n";
#endif

const char* kVertBody = R"(
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
layout(location = 3) in vec4 aTree;
layout(location = 4) in vec4 aMat;
uniform float uTree;
uniform vec3 uSunDir, uSun, uAmbient;
uniform mat4 uViewProj;
out vec3 vWorld;
out vec3 vNormal;
out vec3 vColor;
out vec4 vMat;
void main() {
  vWorld = aPos;
  vNormal = aNormal;
  vColor = aColor;
  vMat = aMat;
  if (uTree > 0.0) {
    mat2 yaw = mat2(aTree.z, aTree.w, -aTree.w, aTree.z);
    vWorld.xz = yaw * aPos.xz + aTree.xy;
    vNormal.xz = yaw * aNormal.xz;
    float ao = uTree > 1.0 ? mix(0.55, 1.0, clamp(vWorld.y / 1.2, 0.0, 1.0)) : 1.0;
    vColor *= uAmbient * ao + uSun * (0.96 / 3.141593) * max(dot(vNormal, uSunDir), 0.0);
  }
  gl_Position = uViewProj * vec4(vWorld, 1.0);
}
)";

const char* kFragBody = R"(
in vec3 vWorld;
in vec3 vNormal;
in vec3 vColor;
uniform vec3 uEye;
uniform vec3 uFogColor;
uniform float uFogNear;
uniform float uFogFar;
uniform float uWetness;
layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec4 fragMask;  // r: yansıma maskesi, gba: normal (SSR için)
in vec4 vMat;
uniform sampler2D uNormalMap;
uniform vec3 uLightDir;
uniform vec3 uSunCol;
uniform vec3 uAmbCol;
uniform vec3 uBounceCol;
uniform float uPbrDetail;

// Pbr.cpp içindeki shadePbr'ın GPU karşılığı; formüller birebir aynı tutulur.
float ggxD(float ndh, float r) {
  float a = max(r, 0.04);
  a = a * a;
  float a2 = a * a;
  float d = ndh * ndh * (a2 - 1.0) + 1.0;
  return a2 / (3.14159265 * d * d);
}
float smithG1(float ndx, float r) {
  float k = max(r, 0.04) + 1.0;
  k = k * k / 8.0;
  return ndx / (ndx * (1.0 - k) + k);
}
vec3 fresnelF(float c, vec3 f0) {
  return f0 + (1.0 - f0) * pow(1.0 - clamp(c, 0.0, 1.0), 5.0);
}
// Kesme taş normal haritasını dünya koordinatlarından üç eksende örnekler (triplanar).
// Düz harita geometri normalini değiştirmez; bu yüzden yüzey ölçeği tanımsız kalmaz.
vec3 masonryNormal(vec3 p, vec3 n) {
  const float s = 1.0 / 1.2;
  vec3 w = pow(abs(n), vec3(4.0));
  w /= max(w.x + w.y + w.z, 1e-4);
  vec3 sx = texture(uNormalMap, p.zy * s).xyz * 2.0 - 1.0;
  vec3 sy = texture(uNormalMap, p.xz * s).xyz * 2.0 - 1.0;
  vec3 sz = texture(uNormalMap, p.xy * s).xyz * 2.0 - 1.0;
  float gx = n.x >= 0.0 ? 1.0 : -1.0;
  float gy = n.y >= 0.0 ? 1.0 : -1.0;
  float gz = n.z >= 0.0 ? 1.0 : -1.0;
  vec3 nX = vec3(sx.z * gx, sx.y, sx.x);
  vec3 nY = vec3(sy.x, sy.z * gy, sy.y);
  vec3 nZ = vec3(sz.x, sz.y, sz.z * gz);
  return nX * w.x + nY * w.y + nZ * w.z;
}

// Prosedürel gökyüzü radyansı: ufuk/zenit gradyanı, zemin ve güneş lobu.
// Renkler uFogColor'a göre ölçeklenir; böylece gece sahnesi karanlık kalır.
vec3 skyEnv(vec3 r) {
  float up = clamp(r.y, 0.0, 1.0);
  vec3 horizon = uFogColor * vec3(1.05, 1.02, 0.96);
  vec3 zenith = uFogColor * vec3(0.72, 0.86, 1.05);
  vec3 c = mix(horizon, zenith, pow(up, 0.6));
  vec3 ground = uBounceCol * 1.5;
  c = mix(ground, c, smoothstep(-0.05, 0.05, r.y));
  float s = max(dot(r, uLightDir), 0.0);
  c += uSunCol * (pow(s, 8.0) * 0.35 + pow(s, 400.0) * 4.0);
  return c;
}

vec3 shadeMaterial(vec3 albedo, vec3 p, vec3 n0, float metal, float rough, bool water, float masonry) {
  vec3 n = normalize(n0);
  vec3 v = normalize(uEye - p);
  if (masonry > 0.5 && uPbrDetail > 0.5) n = normalize(masonryNormal(p, n));
  if (water && n.y > 0.5 && uPbrDetail > 0.5) {
    // Su yüzeyinde iki çapraz dalga yönü (CPU'daki shadeAt ile aynı).
    float dx = 0.045 * cos(p.x * 3.2 + p.z * 1.7) + 0.025 * sin(p.x * 6.1 - p.z * 2.4);
    float dz = 0.045 * cos(p.z * 3.7 - p.x * 1.2) + 0.025 * sin(p.z * 5.4 + p.x * 2.1);
    n = normalize(n + vec3(dx, 0.0, dz));
  }
  float m = clamp(metal, 0.0, 1.0);
  float ndl = max(dot(n, uLightDir), 0.0);
  float ndv = max(dot(n, v), 1e-3);
  vec3 h = normalize(uLightDir + v);
  float ndh = max(dot(n, h), 0.0);
  float vdh = max(dot(v, h), 0.0);
  vec3 f0 = mix(vec3(0.04), albedo, m);
  vec3 F = fresnelF(vdh, f0);
  float D = ggxD(ndh, rough);
  float G = smithG1(ndv, rough) * smithG1(ndl, rough);
  float denom = max(4.0 * ndv * ndl, 1e-3);
  vec3 kd = (1.0 - F) * (1.0 - m) / 3.14159265;
  vec3 c = (kd * albedo + D * G * F / denom) * uSunCol * ndl;
  float ao = uPbrDetail > 0.5 ? 0.55 + 0.45 * clamp(p.y / 1.2, 0.0, 1.0) : 1.0;
  float sky = clamp(n.y * 0.5 + 0.5, 0.0, 1.0);
  vec3 amb = mix(uBounceCol, uAmbCol, sky);
  c += albedo * (1.0 - m) * amb * ao;
  // Metal ortam yansıması (yaklaşık; CPU shadePbr ile aynı).
  vec3 env = uPbrDetail > 0.5 ? skyEnv(reflect(-v, n)) : vec3(0.0);
  float ibl = m * (0.12 + 0.18 * (1.0 - clamp(rough, 0.0, 1.0)));
  c += albedo * ibl * ao * (0.5 + 0.5 * env);
  if (water) {
    float reflection = 0.85 * (0.02 + 0.98 * pow(1.0 - clamp(ndv, 0.0, 1.0), 5.0));
    c = c * (1.0 - reflection) + env * reflection;
  }
  return max(c, vec3(0.0));  // HDR: 1'in üstü bloom'a gider, ekranda kırpılır
}
void main() {
  // Overlay colors must remain unchanged.
  if (uFogNear < 0.0) {
    fragColor = vec4(vColor, 1.0);
    fragMask = vec4(0.0);
    return;
  }
  vec3 base = vColor;
  if (vMat.z > 0.5) base = shadeMaterial(vColor, vWorld, vNormal, vMat.x, vMat.y, vMat.z > 1.5, vMat.w);
  vec3 lit = pow(max(base, vec3(0.0)), vec3(0.72));
  // Subtle world-space surface grain, faded at distance to reduce aliasing.
  float grain = sin(vWorld.x * 19.0 + vWorld.z * 13.0) * sin(vWorld.y * 23.0 + vWorld.z * 17.0);
  float detailFade = 1.0 - smoothstep(12.0, 35.0, distance(vWorld, uEye));
  // Multi-scale mineral mottling and fine surface variation, stable in world space.
  vec3 p = vWorld;
  float broad = sin(p.x*2.7 + sin(p.z*1.9)) * sin(p.y*3.1 + p.z*2.3);
  float medium = sin(p.x*8.1 + p.y*5.7) * sin(p.z*7.3 - p.y*4.2);
  float fine = grain;
  float mineral = broad*0.055 + medium*0.035 + fine*0.018;
  float chroma = max(max(lit.r,lit.g),lit.b)-min(min(lit.r,lit.g),lit.b);
  float stoneWeight = 1.0-smoothstep(0.12,0.40,chroma);
  lit *= 1.0 + mineral * detailFade * (0.25+0.75*stoneWeight);

  // Orientation-aware micro relief cues. These are deliberately subtle albedo
  // variations (not a substitute for sampled normal maps) and are filtered by
  // screen-space derivatives to avoid shimmer on mobile GPUs.
  vec3 N = normalize(vNormal);
  vec3 axisWeight = pow(abs(N), vec3(3.0));
  axisWeight /= max(axisWeight.x + axisWeight.y + axisWeight.z, 0.001);
  float stoneA = sin(p.y*42.0 + sin(p.x*5.0)*1.7);
  float stoneB = sin(p.z*57.0 + sin(p.y*3.0)*1.3);
  float stoneC = sin(p.x*49.0 + sin(p.z*4.0)*1.5);
  float stoneRelief = stoneA*axisWeight.x + stoneB*axisWeight.y + stoneC*axisWeight.z;
  float stoneFilter = 1.0 - smoothstep(0.7, 3.5,
      fwidth(p.x*49.0) + fwidth(p.y*42.0) + fwidth(p.z*57.0));
  float pores = sin(p.x*113.0 + p.z*97.0) * sin(p.y*127.0 + p.x*71.0);
  pores *= 1.0 - smoothstep(0.8, 4.0,
      fwidth(p.x*113.0) + fwidth(p.y*127.0) + fwidth(p.z*97.0));
  lit *= 1.0 + detailFade * stoneWeight * stoneFilter *
      (0.022*stoneRelief + 0.010*pores);

  // Directional grain and woven threads, filtered by pixel footprint.
  float warm = smoothstep(0.025,0.15,lit.r-lit.b);
  float wood = warm * smoothstep(0.015,0.09,lit.r-lit.g) * (1.0-smoothstep(0.18,0.38,chroma));
  float fiberCoord = p.x*31.0+p.z*29.0+2.0*sin(p.y*3.0);
  float fiber = sin(fiberCoord)* (1.0-smoothstep(0.5,3.0,fwidth(fiberCoord)));
  float weaveCoord = p.y*75.0;
  float weave = sin(weaveCoord)*sin(p.z*65.0+p.x*65.0);
  weave *= 1.0-smoothstep(0.5,3.0,fwidth(weaveCoord)+fwidth(p.z*65.0+p.x*65.0));
  lit *= 1.0+detailFade*(wood*0.085*fiber+smoothstep(0.28,0.55,chroma)*0.035*weave);
  // Warm highlights, cooler shadows; preserve the existing CPU PBR lighting.
  float luminance = dot(lit, vec3(0.2126, 0.7152, 0.0722));
  lit *= mix(vec3(0.92, 0.97, 1.06), vec3(1.06, 1.02, 0.94), luminance);
  // Rain leaves a restrained reflective film on near-horizontal street surfaces.
  // This is a lightweight specular approximation, not screen-space reflection.
  float wetHeight = 1.0 - smoothstep(0.22, 1.15, abs(vWorld.y));
  float wetFacing = smoothstep(0.48, 0.92, abs(N.y));
  float wetMask = clamp(uWetness * wetHeight * wetFacing, 0.0, 1.0);
  vec3 V = normalize(uEye - vWorld);
  vec3 sunDir = normalize(vec3(0.42, 0.82, 0.31));
  vec3 reflectedSun = reflect(-sunDir, N);
  float wetGlint = pow(max(dot(reflectedSun, V), 0.0), 38.0);
  lit = mix(lit, lit * 0.84, wetMask * 0.28);
  lit += vec3(0.72, 0.79, 0.84) * wetGlint * wetMask * 0.24;

  float d = distance(vWorld, uEye);
  float distanceFog = smoothstep(uFogNear, uFogFar, d);

  // Height-aware aerial perspective: denser near the ground, thinner above.
  // Lightweight GLES 3.0 approximation; true volumetrics need a depth pass.
  float meanHeight = max(0.0, 0.5 * (uEye.y + vWorld.y));
  float heightDensity = exp(-meanHeight * 0.055);
  float aerialFog = 1.0 - exp(-d * 0.0028 * heightDensity);
  float f = max(distanceFog, aerialFog * 0.62);
  vec3 fogTint = mix(uFogColor, uFogColor * vec3(1.035, 1.015, 0.975), 0.18);
  // Forward-scattered sunlight in the haze (Henyey-Greenstein phase). The haze
  // glows toward the sun and stays neutral away from it. Analytic, not raymarched.
  vec3 rd = normalize(vWorld - uEye);
  float cosT = dot(rd, uLightDir);
  const float g = 0.55;
  float hg = (1.0 - g*g) / (4.0 * 3.14159265 * pow(1.0 + g*g - 2.0*g*cosT, 1.5));
  float sunScatter = 1.0 - exp(-d * 0.006 * heightDensity);
  fogTint += uSunCol * hg * 0.9 * sunScatter * uPbrDetail;
  float reflMask = vMat.z > 1.5 ? 1.0 : clamp(wetMask * 0.5 + (vMat.z > 0.5 ? vMat.x * 0.35 : 0.0), 0.0, 1.0);
  fragMask = vec4(reflMask, N * 0.5 + 0.5);
  fragColor = vec4(max(mix(lit, fogTint, f), vec3(0.0)), 1.0);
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

const char* kPostVert = R"(
layout(location = 0) in vec2 aPos;
out vec2 vUv;
void main() {
  vUv = aPos * 0.5 + 0.5;
  gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

const char* kBrightFrag = R"(
in vec2 vUv;
uniform sampler2D uSrc;
uniform float uThreshold;
out vec4 fragColor;
void main() {
  vec3 c = texture(uSrc, vUv).rgb;
  // Parlaklık luma ile ölçülür; gökyüzü gibi geniş açık alanlar eşiğin altında kalır.
  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
  fragColor = vec4(c * smoothstep(uThreshold, uThreshold + 0.10, l), 1.0);
}
)";

const char* kBlurFrag = R"(
in vec2 vUv;
uniform sampler2D uSrc;
uniform vec2 uDir;
out vec4 fragColor;
void main() {
  vec3 s = texture(uSrc, vUv).rgb * 0.2270270;
  s += texture(uSrc, vUv + uDir * 1.3846154).rgb * 0.3162162;
  s += texture(uSrc, vUv - uDir * 1.3846154).rgb * 0.3162162;
  s += texture(uSrc, vUv + uDir * 3.2307692).rgb * 0.0702703;
  s += texture(uSrc, vUv - uDir * 3.2307692).rgb * 0.0702703;
  fragColor = vec4(s, 1.0);
}
)";

const char* kSsrFrag = R"(
in vec2 vUv;
uniform sampler2D uScene;
uniform sampler2D uDepth;
uniform sampler2D uMask;
uniform mat4 uInvViewProj;
uniform mat4 uViewProj;
uniform vec3 uEye;
out vec4 fragColor;
vec3 worldAt(vec2 uv, float d) {
  vec4 w = uInvViewProj * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
  return w.xyz / w.w;
}
void main() {
  // Yalnızca yansıtıcı yüzeyler (su, ıslak zemin, metal) için ekran uzayı ışın izleme.
  vec4 m = texture(uMask, vUv);
  fragColor = vec4(0.0);
  if (m.r < 0.02) return;
  float d0 = texture(uDepth, vUv).r;
  if (d0 >= 0.9999) return;
  vec3 n = normalize(m.gba * 2.0 - 1.0);
  vec3 p = worldAt(vUv, d0);
  vec3 v = normalize(uEye - p);
  float ndv = max(dot(n, v), 0.0);
  vec3 r = reflect(-v, n);
  vec3 pos = p + n * 0.05;
  for (int i = 0; i < 48; ++i) {
    float stepLen = 0.25 * (1.0 + float(i) * 0.05);
    pos += r * stepLen;
    vec4 clip = uViewProj * vec4(pos, 1.0);
    if (clip.w <= 0.0) return;
    vec2 suv = clip.xy / clip.w * 0.5 + 0.5;
    if (any(lessThan(suv, vec2(0.0))) || any(greaterThan(suv, vec2(1.0)))) return;
    float sd = texture(uDepth, suv).r;
    if (sd >= 0.9999) continue;
    // Işın, sahnedeki yüzeyin arkasında ve kalınlık içindeyse isabet.
    float sceneDist = length(worldAt(suv, sd) - uEye);
    float rayDist = length(pos - uEye);
    // Kalınlık eşiği adım uzunluğuna bağlı: ışın ince bir duvarı iki örnek arasında geçmesin.
    if (rayDist > sceneDist && rayDist - sceneDist < stepLen * 1.5 + 0.3) {
      float fade = smoothstep(0.0, 0.1, min(min(suv.x, 1.0 - suv.x), min(suv.y, 1.0 - suv.y)));
      float fresnel = 0.04 + 0.96 * pow(1.0 - ndv, 5.0);
      fragColor = vec4(texture(uScene, suv).rgb, clamp(m.r * fresnel * fade, 0.0, 1.0));
      return;
    }
  }
}
)";

const char* kCompositeFrag = R"(
in vec2 vUv;
uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform sampler2D uSsr;
uniform float uStrength;
out vec4 fragColor;
void main() {
  // SSR yansıması sahne rengini (isabet varsa) örter; bloom ve kırpma sonra gelir.
  vec4 ssr = texture(uSsr, vUv);
  vec3 scene = mix(texture(uScene, vUv).rgb, ssr.rgb, ssr.a);
  // Ekran 1'de kırpılır (LDR ile aynı görünüm); HDR'nin farkı bloom'a yansır.
  vec3 c = min(scene, vec3(1.0)) + texture(uBloom, vUv).rgb * uStrength;
  fragColor = vec4(min(c, vec3(1.0)), 1.0);
}
)";

GLuint linkProgram(const char* vertBody, const char* fragBody) {
  GLuint vs = compileShader(GL_VERTEX_SHADER, vertBody);
  GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragBody);
  if (!vs || !fs) {
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    return 0;
  }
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
    glDeleteProgram(p);
    return 0;
  }
  return p;
}
GLuint buildProgram() { return linkProgram(kVertBody, kFragBody); }
}  // namespace

namespace urfa {

bool Renderer::init() {
#if !defined(__ANDROID__)
  if (!loadGl()) return false;
#endif
  // Resume can preserve the context or replace it. Release surviving names
  // before allocating anything in the current context.
  if (program_ && glIsProgram(program_)) shutdown();
  program_ = buildProgram();
  if (!program_) return false;

  uViewProj_ = glGetUniformLocation(program_, "uViewProj");
  uEye_ = glGetUniformLocation(program_, "uEye");
  uFogColor_ = glGetUniformLocation(program_, "uFogColor");
  uFogNear_ = glGetUniformLocation(program_, "uFogNear");
  uFogFar_ = glGetUniformLocation(program_, "uFogFar");
  uWetness_ = glGetUniformLocation(program_, "uWetness");

  uTree_ = glGetUniformLocation(program_, "uTree");
  uSunDir_ = glGetUniformLocation(program_, "uSunDir");
  uSun_ = glGetUniformLocation(program_, "uSun");
  uAmbient_ = glGetUniformLocation(program_, "uAmbient");
  uLightDir_ = glGetUniformLocation(program_, "uLightDir");
  uSunCol_ = glGetUniformLocation(program_, "uSunCol");
  uAmbCol_ = glGetUniformLocation(program_, "uAmbCol");
  uBounceCol_ = glGetUniformLocation(program_, "uBounceCol");
  uPbrDetail_ = glGetUniformLocation(program_, "uPbrDetail");
  uNormalMap_ = glGetUniformLocation(program_, "uNormalMap");
  for (int lod = 0; lod < 2; ++lod) {
    auto& batch = trees_[lod];
    const auto mesh = makeTreeMesh(lod != 0);
    batch.count = static_cast<int>(mesh.size());
    glGenVertexArrays(1, &batch.vao);
    glBindVertexArray(batch.vao);
    glGenBuffers(1, &batch.mesh);
    glBindBuffer(GL_ARRAY_BUFFER, batch.mesh);
    glBufferData(GL_ARRAY_BUFFER, mesh.size()*sizeof(TreeVertex), mesh.data(), GL_STATIC_DRAW);
    const size_t offsets[] = {offsetof(TreeVertex, position), offsetof(TreeVertex, normal),
                              offsetof(TreeVertex, color)};
    for (GLuint i = 0; i < 3; ++i) {
      glEnableVertexAttribArray(i);
      glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, sizeof(TreeVertex),
                            reinterpret_cast<const void*>(offsets[i]));
    }
    glGenBuffers(1, &batch.instances);
    glBindBuffer(GL_ARRAY_BUFFER, batch.instances);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(TreeInstance), nullptr);
    glVertexAttribDivisor(3, 1);
  }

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
  glEnableVertexAttribArray(4);  // malzeme: metalik, pürüzlülük, mod (ağaç VAO'sunda kapalı)
  glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void*>(9 * sizeof(float)));
  glEnable(GL_DEPTH_TEST);
  postOk_ = initPost();
  initNormalMap();
  return true;
}

// Prosedürel kesme taş normal haritası: RGBA8, doku tekrarlı, mipmap'li.
bool Renderer::initNormalMap() {
  constexpr int kSize = 256;
  const auto texels = makeMasonryNormalMap(kSize);
  glGenTextures(1, &normalTex_);
  glBindTexture(GL_TEXTURE_2D, normalTex_);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kSize, kSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, texels.data());
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glBindTexture(GL_TEXTURE_2D, 0);
  return normalTex_ != 0;
}

bool Renderer::initPost() {
  brightProgram_ = linkProgram(kPostVert, kBrightFrag);
  blurProgram_ = linkProgram(kPostVert, kBlurFrag);
  compositeProgram_ = linkProgram(kPostVert, kCompositeFrag);
  ssrProgram_ = linkProgram(kPostVert, kSsrFrag);
  if (!brightProgram_ || !blurProgram_ || !compositeProgram_ || !ssrProgram_) return false;
  uSsrScene_ = glGetUniformLocation(ssrProgram_, "uScene");
  uSsrDepth_ = glGetUniformLocation(ssrProgram_, "uDepth");
  uSsrMask_ = glGetUniformLocation(ssrProgram_, "uMask");
  uSsrInvVP_ = glGetUniformLocation(ssrProgram_, "uInvViewProj");
  uSsrVP_ = glGetUniformLocation(ssrProgram_, "uViewProj");
  uSsrEye_ = glGetUniformLocation(ssrProgram_, "uEye");
  uCompSsr_ = glGetUniformLocation(compositeProgram_, "uSsr");
  uBrightSrc_ = glGetUniformLocation(brightProgram_, "uSrc");
  uBrightThr_ = glGetUniformLocation(brightProgram_, "uThreshold");
  uBlurSrc_ = glGetUniformLocation(blurProgram_, "uSrc");
  uBlurDir_ = glGetUniformLocation(blurProgram_, "uDir");
  uCompScene_ = glGetUniformLocation(compositeProgram_, "uScene");
  uCompBloom_ = glGetUniformLocation(compositeProgram_, "uBloom");
  uCompStrength_ = glGetUniformLocation(compositeProgram_, "uStrength");
  glGenVertexArrays(1, &postVao_);
  glGenBuffers(1, &postVbo_);
  glBindVertexArray(postVao_);
  glBindBuffer(GL_ARRAY_BUFFER, postVbo_);
  const float quad[8] = {-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
  glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
  glBindVertexArray(0);
  return true;
}

// Sahne ve bloom hedefleri: RGBA8 renk + derinlik, yarı çözünürlükte iki bloom tamponu.
bool Renderer::ensureTargets() {
  if (sceneFbo_ && sceneW_ == width_ && sceneH_ == height_) return true;
  releaseTargets();
  sceneW_ = width_;
  sceneH_ = height_;
  bloomW_ = std::max(1, sceneW_ / 2);
  bloomH_ = std::max(1, sceneH_ / 2);
  hdr_ = buildTargets(true);
  if (!hdr_) hdr_ = buildTargets(false);
  return hdr_ || sceneFbo_ != 0;
}

// Sahne: hdr ise RGBA16F, değilse RGBA8. Bloom tamponları her zaman RGBA8.
// Tamamlanmazsa her şey serbest bırakılır ve false döner.
bool Renderer::buildTargets(bool hdr) {
  auto makeColor = [](GLuint& tex, int w, int h, GLint internal, GLenum type) {
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, GL_RGBA, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  };
  const GLint sceneFormat = hdr ? GL_RGBA16F : GL_RGBA8;
  const GLenum sceneType = hdr ? GL_FLOAT : GL_UNSIGNED_BYTE;
  makeColor(sceneColor_, sceneW_, sceneH_, sceneFormat, sceneType);
  makeColor(maskTex_, sceneW_, sceneH_, GL_RGBA8, GL_UNSIGNED_BYTE);
  // Derinlik dokusu: SSR sahneyi örnekleyebilsin diye renderbuffer yerine doku.
  glGenTextures(1, &sceneDepth_);
  glBindTexture(GL_TEXTURE_2D, sceneDepth_);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, sceneW_, sceneH_, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glGenFramebuffers(1, &sceneFbo_);
  glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo_);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneColor_, 0);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, maskTex_, 0);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, sceneDepth_, 0);
  const GLenum drawBufs[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
  glDrawBuffers(2, drawBufs);
  bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
  if (ok) {
    makeColor(ssrTex_, sceneW_, sceneH_, sceneFormat, sceneType);
    glGenFramebuffers(1, &ssrFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, ssrFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssrTex_, 0);
    ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
  }
  for (int i = 0; i < 2 && ok; ++i) {
    makeColor(bloomTex_[i], bloomW_, bloomH_, GL_RGBA8, GL_UNSIGNED_BYTE);
    glGenFramebuffers(1, &bloomFbo_[i]);
    glBindFramebuffer(GL_FRAMEBUFFER, bloomFbo_[i]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomTex_[i], 0);
    ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  if (!ok) {
    releaseGlTargets();
    return false;
  }
  return true;
}

void Renderer::releaseGlTargets() {
  if (bloomFbo_[0] || bloomFbo_[1]) glDeleteFramebuffers(2, bloomFbo_);
  if (ssrFbo_) glDeleteFramebuffers(1, &ssrFbo_);
  if (sceneFbo_) glDeleteFramebuffers(1, &sceneFbo_);
  if (sceneDepth_) glDeleteTextures(1, &sceneDepth_);
  if (sceneColor_) glDeleteTextures(1, &sceneColor_);
  if (maskTex_) glDeleteTextures(1, &maskTex_);
  if (ssrTex_) glDeleteTextures(1, &ssrTex_);
  ssrFbo_ = ssrTex_ = maskTex_ = 0;
  if (bloomTex_[0] || bloomTex_[1]) glDeleteTextures(2, bloomTex_);
  bloomFbo_[0] = bloomFbo_[1] = bloomTex_[0] = bloomTex_[1] = 0;
  sceneFbo_ = sceneDepth_ = sceneColor_ = 0;
}

void Renderer::releaseTargets() {
  releaseGlTargets();
  sceneW_ = sceneH_ = 0;
}

// Parlak bölgeleri ayıkla, yarı çözünürlükte iki geçişli gauss ile bulanıklaştır,
// sahneye ekleyip dış framebuffer'a yaz. Bu karede bir kez çalışır.
void Renderer::composite() {
  if (!sceneBound_ || composited_) return;
  composited_ = true;
  sceneBound_ = false;
  glDisable(GL_DEPTH_TEST);
  glBindVertexArray(postVao_);
  glActiveTexture(GL_TEXTURE0);

  // Ekran uzayı yansımaları: sahne, derinlik ve maske okunur, SSR hedefine yazılır.
  glBindFramebuffer(GL_FRAMEBUFFER, ssrFbo_);
  glViewport(0, 0, sceneW_, sceneH_);
  if (ssr_) {
    const Mat4 invVP = invert(viewProj_);
    glUseProgram(ssrProgram_);
    glUniform1i(uSsrScene_, 0);
    glUniform1i(uSsrDepth_, 1);
    glUniform1i(uSsrMask_, 2);
    glUniformMatrix4fv(uSsrInvVP_, 1, GL_FALSE, invVP.m);
    glUniformMatrix4fv(uSsrVP_, 1, GL_FALSE, viewProj_.m);
    glUniform3f(uSsrEye_, eye_.x, eye_.y, eye_.z);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneColor_);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, sceneDepth_);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, maskTex_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glActiveTexture(GL_TEXTURE0);
  } else {
    // SSR kapalıyken hedef temizlenir; composite yansıma eklemez.
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
  }

  glBindFramebuffer(GL_FRAMEBUFFER, bloomFbo_[0]);
  glViewport(0, 0, bloomW_, bloomH_);
  glUseProgram(brightProgram_);
  glBindTexture(GL_TEXTURE_2D, sceneColor_);
  glUniform1i(uBrightSrc_, 0);
  glUniform1f(uBrightThr_, 0.80f);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

  glUseProgram(blurProgram_);
  glUniform1i(uBlurSrc_, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, bloomFbo_[1]);
  glBindTexture(GL_TEXTURE_2D, bloomTex_[0]);
  glUniform2f(uBlurDir_, 1.0f / static_cast<float>(bloomW_), 0.0f);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

  glBindFramebuffer(GL_FRAMEBUFFER, bloomFbo_[0]);
  glBindTexture(GL_TEXTURE_2D, bloomTex_[1]);
  glUniform2f(uBlurDir_, 0.0f, 1.0f / static_cast<float>(bloomH_));
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

  glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(outerFbo_));
  glViewport(0, 0, width_, height_);
  glUseProgram(compositeProgram_);
  glUniform1i(uCompScene_, 0);
  glUniform1i(uCompBloom_, 1);
  glUniform1i(uCompSsr_, 3);
  glUniform1f(uCompStrength_, 0.50f);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, sceneColor_);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, bloomTex_[0]);
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_2D, ssrTex_);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  glActiveTexture(GL_TEXTURE0);
  glBindVertexArray(0);
  glEnable(GL_DEPTH_TEST);
}

void Renderer::shutdown() {
  if (!program_) return;
  releaseTargets();
  if (normalTex_) glDeleteTextures(1, &normalTex_);
  normalTex_ = 0;
  if (postVao_) glDeleteVertexArrays(1, &postVao_);
  if (postVbo_) glDeleteBuffers(1, &postVbo_);
  if (brightProgram_) glDeleteProgram(brightProgram_);
  if (blurProgram_) glDeleteProgram(blurProgram_);
  if (compositeProgram_) glDeleteProgram(compositeProgram_);
  if (ssrProgram_) glDeleteProgram(ssrProgram_);
  postVao_ = postVbo_ = brightProgram_ = blurProgram_ = compositeProgram_ = ssrProgram_ = 0;
  postOk_ = false;
  for (auto& batch : trees_) {
    glDeleteVertexArrays(1, &batch.vao);
    glDeleteBuffers(1, &batch.mesh);
    glDeleteBuffers(1, &batch.instances);
    batch = {};
  }
  glDeleteVertexArrays(1, &vao_);
  glDeleteBuffers(1, &vbo_);
  glDeleteProgram(program_);
  program_ = vao_ = vbo_ = 0;
}

void Renderer::tree(float x, float z, float phase) {
  if (overlay_) return;
  const float dx = x-eye_.x, dz = z-eye_.z;
  const int lod = treeLod(dx*dx+dz*dz, detail_);
  if (lod >= 0) trees_[lod].pending.push_back({x,z,std::cos(phase),std::sin(phase)});
}

void Renderer::resize(int widthPx, int heightPx) {
  width_ = widthPx > 1 ? widthPx : 1;
  height_ = heightPx > 1 ? heightPx : 1;
}

void Renderer::beginFrame(Vec3 eye, Vec3 target, Color sky) {
  verts_.clear();
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &outerFbo_);
  sceneBound_ = bloom_ && postOk_ && ensureTargets();
  composited_ = !sceneBound_;
  glBindFramebuffer(GL_FRAMEBUFFER, sceneBound_ ? sceneFbo_ : static_cast<GLuint>(outerFbo_));
  for (auto& batch : trees_) batch.pending.clear();
  eye_ = eye;
  fog_ = sky;
  const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
  viewProj_ = mul(perspective(0.95f, aspect, 0.1f, 200.0f),
                  lookAt(eye, target, Vec3{0.0f, 1.0f, 0.0f}));
  glViewport(0, 0, width_, height_);
  glClearColor(sky.r, sky.g, sky.b, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  // Draw a camera-facing sky backdrop before world geometry.
  if (sky.b > sky.r) {
    const Vec3 forward = normalize(target - eye);
    const Vec3 right = normalize(Vec3{forward.z, 0.0f, -forward.x});
    const Vec3 up{0.0f, 1.0f, 0.0f};
    const Vec3 center = eye + forward * 145.0f;
    const float halfWidth = 145.0f * (aspect + 1.0f);
    const bool oldLit = lit_;
    lit_ = false;
    for (int band = 0; band < 32; ++band) {
      const float a = band / 32.0f, b = (band + 1) / 32.0f;
      const float y0 = -145.0f + 290.0f * a, y1 = -145.0f + 290.0f * b;
      const Vec3 p0 = center - right * halfWidth + up * y0;
      const Vec3 p1 = center + right * halfWidth + up * y0;
      const Vec3 p2 = center + right * halfWidth + up * y1;
      const Vec3 p3 = center - right * halfWidth + up * y1;
      const Vec3 n[3] = {{0,0,-1},{0,0,-1},{0,0,-1}};
      const Color c{0.72f - 0.48f*a, 0.85f - 0.30f*a, 0.98f - 0.06f*a};
      const Vec3 t0[3] = {p0,p1,p2}, t1[3] = {p0,p2,p3};
      tri(t0,n,c); tri(t1,n,c);
    }
    // Soft cloud silhouettes built from feathered concentric elliptical patches.
    for (int cloud = 0; cloud < 5; ++cloud) {
      const float cx = -105.0f + cloud * 52.0f;
      const float cy = 48.0f + 12.0f * std::sin(cloud * 2.3f);
      for (int puff = 0; puff < 4; ++puff) {
        const Vec3 c = center - forward * 2.0f + right * (cx + puff * 8.0f) +
                       up * (cy + 3.0f * std::sin(puff * 2.0f));
        const float rx = 13.0f + 3.0f * std::sin(puff * 1.7f);
        const float ry = 5.0f + 2.0f * std::sin(puff * 1.3f);
        const Vec3 n[3] = {{0,0,-1},{0,0,-1},{0,0,-1}};
        for (int k = 0; k < 20; ++k) {
          const float a = k * 6.2831853f / 20.0f;
          const float b = (k+1) * 6.2831853f / 20.0f;
          const Vec3 p[3] = {c, c + right*(rx*std::cos(a)) + up*(ry*std::sin(a)),
                                 c + right*(rx*std::cos(b)) + up*(ry*std::sin(b))};
          tri(p,n,Color{0.90f,0.94f,0.98f});
        }
      }
    }
    // Use the ungraded overlay shader path without changing the world matrix.
    overlay_ = true;
    flush();
    overlay_ = false;
    lit_ = oldLit;
    glClear(GL_DEPTH_BUFFER_BIT);
  }
}

void Renderer::box(Vec3 c, Vec3 h, Color col) { obox(c, h, 0.0f, col); }

void Renderer::ramp(Vec3 c, Vec3 h, float rise, Color col) {
  // Sloped prism: z endpoints stay exact, and its top matches roofSurfaceAt.
  const Vec3 points[8] = {
    {c.x-h.x,c.y-h.y-rise*0.5f,c.z-h.z}, {c.x+h.x,c.y-h.y-rise*0.5f,c.z-h.z},
    {c.x+h.x,c.y-h.y+rise*0.5f,c.z+h.z}, {c.x-h.x,c.y-h.y+rise*0.5f,c.z+h.z},
    {c.x-h.x,c.y+h.y-rise*0.5f,c.z-h.z}, {c.x+h.x,c.y+h.y-rise*0.5f,c.z-h.z},
    {c.x+h.x,c.y+h.y+rise*0.5f,c.z+h.z}, {c.x-h.x,c.y+h.y+rise*0.5f,c.z+h.z}
  };
  const int faces[6][4] = {{0,1,2,3},{4,7,6,5},{0,4,5,1},{3,2,6,7},{0,3,7,4},{1,5,6,2}};
  for (const auto& f : faces) {
    const Vec3 n = normalize(cross(points[f[1]]-points[f[0]],points[f[2]]-points[f[0]]));
    const Vec3 ns[3]={n,n,n};
    const Vec3 a[3]={points[f[0]],points[f[1]],points[f[2]]};
    const Vec3 b[3]={points[f[0]],points[f[2]],points[f[3]]};
    tri(a,ns,col);tri(b,ns,col);
  }
}

void Renderer::ellipsoid(Vec3 c, Vec3 radii, float pitch, Color col) {
  constexpr int rings = 10;
  constexpr int sectors = 14;
  for (int lat = 0; lat < rings; ++lat) {
    const float v0 = -1.57079632679f + 3.14159265359f * static_cast<float>(lat) / rings;
    const float v1 = -1.57079632679f + 3.14159265359f * static_cast<float>(lat + 1) / rings;
    for (int lon = 0; lon < sectors; ++lon) {
      const float u0 = 6.28318530718f * static_cast<float>(lon) / sectors;
      const float u1 = 6.28318530718f * static_cast<float>(lon + 1) / sectors;
      auto point = [&](float v, float u, Vec3& p, Vec3& n) {
        const float cv = std::cos(v), sv = std::sin(v);
        const Vec3 local{radii.x * cv * std::cos(u), radii.y * sv, radii.z * cv * std::sin(u)};
        const Vec3 normal = normalize({cv * std::cos(u) / std::max(0.001f,radii.x),
                                       sv / std::max(0.001f,radii.y),
                                       cv * std::sin(u) / std::max(0.001f,radii.z)});
        p = c + rotPitch(local, pitch);
        n = rotPitch(normal, pitch);
      };
      Vec3 p[4], n[4];
      point(v0,u0,p[0],n[0]); point(v0,u1,p[1],n[1]);
      point(v1,u1,p[2],n[2]); point(v1,u0,p[3],n[3]);
      const Vec3 a[3]={p[0],p[1],p[2]}, na[3]={n[0],n[1],n[2]};
      const Vec3 b[3]={p[0],p[2],p[3]}, nb[3]={n[0],n[2],n[3]};
      tri(a,na,col); tri(b,nb,col);
    }
  }
}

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
      for (int k = 0; k < 6; ++k) {
        float p[3];
        p[axis] = static_cast<float>(sgn) * hs[axis];
        p[a1] = corners[k][0] * hs[a1];
        p[a2] = corners[k][1] * hs[a2];
        const Vec3 wp = c + rotPitch(Vec3{p[0], p[1], p[2]}, pitch);
        verts_.push_back({wp.x, wp.y, wp.z, wn.x, wn.y, wn.z, col.r, col.g, col.b,
                          surface_.metallic, surface_.roughness, modeValue(), surface_.masonry ? 1.0f : 0.0f});
      }
    }
  }
}

void Renderer::tri(const Vec3 p[3], const Vec3 n[3], Color col) {
  for (int k = 0; k < 3; ++k) {
    verts_.push_back({p[k].x, p[k].y, p[k].z, n[k].x, n[k].y, n[k].z, col.r, col.g, col.b,
                      surface_.metallic, surface_.roughness, modeValue(), surface_.masonry ? 1.0f : 0.0f});
  }
}

void Renderer::rain(Vec3 center, float time, int count) {
  if (overlay_ || count <= 0) return;
  const bool oldLit = lit_;
  lit_ = false;
  // Stable hash keeps each streak coherent between frames; time moves it downward.
  auto hash = [](unsigned int x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15;
    x *= 0x846ca68bu; x ^= x >> 16; return x;
  };
  const Vec3 normal[3] = {{0,1,0}, {0,1,0}, {0,1,0}};
  const float drift = time * 8.5f;
  for (int i = 0; i < count; ++i) {
    const unsigned int h0 = hash(static_cast<unsigned int>(i) * 0x9e3779b9u + 17u);
    const unsigned int h1 = hash(h0 + 0x68bc21ebu);
    const float x = (static_cast<float>(h0 & 0xffffu) / 65535.0f - 0.5f) * 22.0f;
    const float z0 = static_cast<float>((h1 >> 8) & 0xffffu) / 65535.0f * 34.0f;
    float z = center.z - 7.0f + std::fmod(z0 + drift, 34.0f);
    float y = 2.0f + static_cast<float>((h1 >> 24) & 0xffu) / 255.0f * 8.0f;
    y = 2.0f + std::fmod(y - 2.0f + drift * 0.72f, 10.0f);
    const Vec3 top{center.x + x, y, z};
    const Vec3 bottom{top.x - 0.10f, top.y - 0.62f, top.z + 0.12f};
    const Vec3 side{0.018f, 0.0f, 0.0f};
    const Vec3 a[3] = {top - side, top + side, bottom + side};
    const Vec3 b[3] = {top - side, bottom + side, bottom - side};
    const Color tint{0.58f, 0.70f, 0.78f};
    tri(a, normal, tint);
    tri(b, normal, tint);

    // Small surface rings suggest droplets striking the wet street/pool.
    if ((i % 5) == 0) {
      const float sx = center.x + x * 0.72f;
      const float sz = center.z - 5.0f + std::fmod(z0 + drift * 0.35f, 30.0f);
      const Vec3 c{sx, 0.035f, sz};
      const Vec3 ex{0.11f, 0.0f, 0.0f}, ez{0.0f, 0.0f, 0.11f};
      const Vec3 p0[3] = {c - ex, c + ex, c + ez};
      const Vec3 p1[3] = {c - ez, c + ez, c + ex};
      const Color splash{0.34f, 0.49f, 0.56f};
      tri(p0, normal, splash);
      tri(p1, normal, splash);
    }
  }
  lit_ = oldLit;
}

void Renderer::endFrame() {
  flush();
  composite();
}

void Renderer::beginOverlay(int widthPx, int heightPx) {
  flush();  // sahne çizildi
  composite();  // HUD bloom'dan etkilenmesin diye sahne önce birleştirilir
  overlay_ = true;
  lit_ = false;
  viewProj_ = orthographic(0.0f, static_cast<float>(widthPx), static_cast<float>(heightPx), 0.0f, -10.0f, 10.0f);
  glClear(GL_DEPTH_BUFFER_BIT);
  glDisable(GL_DEPTH_TEST);  // painter order: panels, buttons, text
}

void Renderer::endOverlay() {
  flush();
  glEnable(GL_DEPTH_TEST);
  overlay_ = false;
  lit_ = true;
}

void Renderer::flush() {
  const bool drawTrees = !overlay_ && (!trees_[0].pending.empty() || !trees_[1].pending.empty());
  if (verts_.empty() && !drawTrees) return;
  glUseProgram(program_);
  glUniformMatrix4fv(uViewProj_, 1, GL_FALSE, viewProj_.m);
  glUniform3f(uEye_, eye_.x, eye_.y, eye_.z);
  glUniform3f(uFogColor_, fog_.r, fog_.g, fog_.b);
  // Negative near distance explicitly disables world grading and fog for HUD.
  glUniform1f(uFogNear_, overlay_ ? -1.0f : 42.0f);
  glUniform1f(uFogFar_, overlay_ ? 1.0f : 135.0f);
  glUniform1f(uWetness_, overlay_ ? 0.0f : wetness_);
  glUniform3f(uLightDir_, light_.dir.x, light_.dir.y, light_.dir.z);
  glUniform3f(uSunCol_, light_.sun.r, light_.sun.g, light_.sun.b);
  glUniform3f(uAmbCol_, light_.ambient.r, light_.ambient.g, light_.ambient.b);
  glUniform3f(uBounceCol_, light_.bounce.r, light_.bounce.g, light_.bounce.b);
  glUniform1f(uPbrDetail_, detail_ ? 1.0f : 0.0f);
  glActiveTexture(GL_TEXTURE2);
  glBindTexture(GL_TEXTURE_2D, normalTex_);
  glUniform1i(uNormalMap_, 2);
  glActiveTexture(GL_TEXTURE0);
  if (drawTrees) {
    glUniform1f(uTree_, detail_ ? 2.f : 1.f);
    glUniform3f(uSunDir_, light_.dir.x, light_.dir.y, light_.dir.z);
    glUniform3f(uSun_, light_.sun.r, light_.sun.g, light_.sun.b);
    glUniform3f(uAmbient_, light_.ambient.r, light_.ambient.g, light_.ambient.b);
    for (auto& batch : trees_) {
      if (batch.pending.empty()) continue;
      glBindVertexArray(batch.vao);
      glBindBuffer(GL_ARRAY_BUFFER, batch.instances);
      glBufferData(GL_ARRAY_BUFFER, batch.pending.size()*sizeof(TreeInstance),
                   batch.pending.data(), GL_DYNAMIC_DRAW);
      glDrawArraysInstanced(GL_TRIANGLES, 0, batch.count, static_cast<GLsizei>(batch.pending.size()));
      batch.pending.clear();
    }
    glUniform1f(uTree_, 0.f);
  }
  if (verts_.empty()) return;
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts_.size() * sizeof(Vertex)),
               verts_.data(), GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts_.size()));
  verts_.clear();
}

}  // namespace urfa
