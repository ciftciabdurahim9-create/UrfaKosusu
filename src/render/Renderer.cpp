#include "Renderer.h"
#include <cstddef>
#include <cstdio>
#include <algorithm>
#include <cmath>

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
const char* kHeader = "#version 300 es\nprecision highp float;\n";
#else
const char* kHeader = "#version 330 core\n";
#endif

const char* kVertBody = R"(
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
layout(location = 3) in vec2 aWater;
uniform mat4 uViewProj;
out vec3 vWorld;
out vec3 vNormal;
out vec3 vColor;
out vec2 vWater;
void main() {
  vWorld = aPos;
  vNormal = aNormal;
  vColor = aColor;
  vWater = aWater;
  gl_Position = uViewProj * vec4(aPos, 1.0);
}
)";

const char* kFragBody = R"(
in vec3 vWorld;
in vec3 vNormal;
in vec3 vColor;
in vec2 vWater;
uniform float uTime;
uniform float uDetail;
uniform float uOverlay;
uniform vec3 uEye;
uniform vec3 uFogColor;
uniform float uFogNear;
uniform float uFogFar;
out vec4 fragColor;
void main() {
  vec3 n = normalize(vNormal);
  vec3 L = normalize(vec3(0.65, 0.82, 0.35));
  vec3 lit = vColor;
  if (uOverlay < 0.5 && vWater.x > 0.5 && n.y > 0.5) {
    float a = vWorld.x * 2.4 + uTime * 1.4;
    float b = vWorld.z * 1.8 - uTime * 0.8;
    float crossWave = dot(vWorld.xz, vec2(3.7, 2.9)) + uTime * 1.15;
    float fineWave = dot(vWorld.xz, vec2(-6.1, 4.3)) - uTime * 1.9;
    vec3 wn = normalize(vec3(-0.065*cos(a)-0.035*cos(crossWave),
                             1.0, -0.055*cos(b)-0.025*cos(fineWave)));
    vec3 v = normalize(uEye - vWorld);
    float fr = 0.02 + 0.80*pow(1.0-max(dot(v,wn),0.0),5.0);
    vec3 refl = reflect(-v,wn);
    vec3 sky = mix(vec3(0.95,0.66,0.35), vec3(0.22,0.54,0.75), clamp(refl.y,0.0,1.0));
    lit = mix(vec3(0.035,0.31,0.34), vec3(0.14,0.55,0.53), 0.5+0.5*sin(a+b)*0.18);
    if(uDetail > 0.5) {
      lit = mix(lit, sky, fr);
      lit += vec3(1.0,0.81,0.48)*pow(max(dot(wn,normalize(v+L)),0.0),48.0)*0.30;
      float foam = (1.0-smoothstep(0.0,0.17,vWater.y))*(0.15+0.085*sin(a+b));
      lit = mix(lit,vec3(0.75,0.91,0.85),foam);
    }
  } else if (uOverlay < 0.5 && uDetail > 0.5) {
    // Subtle world-space limestone/fabric texture, no texture allocation.
    float grit = fract(sin(dot(floor(vWorld*13.0),vec3(12.9898,78.233,29.71)))*43758.5453);
    float mottling = sin(vWorld.x*2.1 + sin(vWorld.z*1.7)) *
                     sin(vWorld.y*3.3 + vWorld.z*1.4);
    float fade = 1.0 - smoothstep(8.0, 28.0, distance(vWorld,uEye));
    lit *= 1.0 + fade * (0.075*mottling + 0.09*(grit-0.5));
  }
  if (uOverlay > 0.5) { fragColor = vec4(vColor,1.0); return; }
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

  uViewProj_ = glGetUniformLocation(program_, "uViewProj");
  uEye_ = glGetUniformLocation(program_, "uEye");
  uFogColor_ = glGetUniformLocation(program_, "uFogColor");
  uFogNear_ = glGetUniformLocation(program_, "uFogNear");
  uFogFar_ = glGetUniformLocation(program_, "uFogFar");
  uTime_ = glGetUniformLocation(program_, "uTime");
  uDetail_ = glGetUniformLocation(program_, "uDetail");
  uOverlay_ = glGetUniformLocation(program_, "uOverlay");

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
  glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride,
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
      if (lit_ && surface_.water && axis==1 && sgn==1 && pitch==0 && h.x>0.5f && h.z>0.5f) {
        // Kıyı şeridinde dalga köpüğü için gerçek kenar mesafesini enterpole et.
        const float xs[4]{-h.x,-h.x+0.30f,h.x-0.30f,h.x};
        const float zs[4]{-h.z,-h.z+0.30f,h.z-0.30f,h.z};
        for(int x=0;x<3;++x) for(int z=0;z<3;++z) for(int k=0;k<6;++k) {
          float px=xs[x+(corners[k][0]>0)],pZ=zs[z+(corners[k][1]>0)];
          Vec3 wp=c+Vec3{px,h.y,pZ};
          float edge=std::min(h.x-std::fabs(px),h.z-std::fabs(pZ));
          verts_.push_back({wp.x,wp.y,wp.z,0,1,0,col.r,col.g,col.b,1,edge});
        }
        continue;
      }
      for (int k = 0; k < 6; ++k) {
        float p[3];
        p[axis] = static_cast<float>(sgn) * hs[axis];
        p[a1] = corners[k][0] * hs[a1];
        p[a2] = corners[k][1] * hs[a2];
        const Vec3 wp = c + rotPitch(Vec3{p[0], p[1], p[2]}, pitch);
        const Color sc = shadeAt(col, wp, wn);
        verts_.push_back({wp.x, wp.y, wp.z, wn.x, wn.y, wn.z, sc.r, sc.g, sc.b, lit_ && surface_.water ? 1.0f : 0.0f, 10.0f});
      }
    }
  }
}

void Renderer::tri(const Vec3 p[3], const Vec3 n[3], Color col) {
  for (int k = 0; k < 3; ++k) {
    const Color sc = shadeAt(col, p[k], n[k]);
    verts_.push_back({p[k].x, p[k].y, p[k].z, n[k].x, n[k].y, n[k].z, sc.r, sc.g, sc.b, lit_ && surface_.water ? 1.0f : 0.0f, 10.0f});
  }
}

void Renderer::ellipsoid(Vec3 c, Vec3 h, float pitch, Color col, int segments) {
  constexpr float pi = 3.14159265f;
  const int n = std::clamp(segments, 6, 16), rings = n/2;
  auto point = [&](int u, int v) {
    const float a = 2*pi*static_cast<float>(u)/n;
    const float b = pi*static_cast<float>(v)/rings;
    return Vec3{std::cos(a)*std::sin(b), std::cos(b), std::sin(a)*std::sin(b)};
  };
  auto face = [&](Vec3 a, Vec3 b, Vec3 d) {
    Vec3 p[3], normal[3]; Vec3 q[3]{a,b,d};
    for (int k=0;k<3;++k) {
      p[k] = c + rotPitch({q[k].x*h.x,q[k].y*h.y,q[k].z*h.z},pitch);
      normal[k] = normalize(rotPitch({q[k].x/h.x,q[k].y/h.y,q[k].z/h.z},pitch));
    }
    tri(p,normal,col);
  };
  for(int v=0;v<rings;++v) for(int u=0;u<n;++u) {
    const Vec3 a=point(u,v), b=point(u+1,v), d=point(u,v+1), e=point(u+1,v+1);
    if(v!=0) face(a,b,d);
    if(v!=rings-1) face(b,e,d);
  }
}

void Renderer::arch(Vec3 c, float radius, float depth, float thickness, Color col, int segments) {
  constexpr float pi=3.14159265f;
  segments=std::clamp(segments,6,16);
  auto point=[&](int i,float r,float z) {
    float a=pi*static_cast<float>(i)/segments;
    return c+Vec3{r*std::cos(a),r*std::sin(a),z};
  };
  auto face=[&](Vec3 a,Vec3 b,Vec3 d,Vec3 e) {
    Vec3 n=normalize(cross(b-a,d-a));
    Vec3 p1[3]{a,b,d},p2[3]{a,d,e},nn[3]{n,n,n};
    tri(p1,nn,col);tri(p2,nn,col);
  };
  for(int i=0;i<segments;++i) {
    float r=radius, R=radius+thickness;
    face(point(i,r,-depth),point(i,R,-depth),point(i+1,R,-depth),point(i+1,r,-depth));
    face(point(i,r,depth),point(i+1,r,depth),point(i+1,R,depth),point(i,R,depth));
    face(point(i,R,-depth),point(i,R,depth),point(i+1,R,depth),point(i+1,R,-depth));
    face(point(i,r,-depth),point(i+1,r,-depth),point(i+1,r,depth),point(i,r,depth));
  }
}
void Renderer::cone(Vec3 c, Vec3 h, Color col, int segments) {
  constexpr float pi=3.14159265f;
  for(int i=0;i<segments;++i) {
    float a=2*pi*i/segments,b=2*pi*(i+1)/segments;
    Vec3 p[3]{{c.x+h.x*std::cos(a),c.y-h.y,c.z+h.z*std::sin(a)},
              {c.x,c.y+h.y,c.z},
              {c.x+h.x*std::cos(b),c.y-h.y,c.z+h.z*std::sin(b)}};
    Vec3 n=normalize(cross(p[1]-p[0],p[2]-p[0])); Vec3 nn[3]{n,n,n};
    tri(p,nn,col);
  }
}

void Renderer::endFrame() { flush(); }

void Renderer::beginOverlay(int widthPx, int heightPx) {
  flush();  // sahne çizildi
  overlay_ = true;
  lit_ = false;
  viewProj_ = orthographic(0.0f, static_cast<float>(widthPx), static_cast<float>(heightPx), 0.0f, -10.0f, 10.0f);
  glDisable(GL_DEPTH_TEST);  // UI is an ordered painter layer; later elements must appear on top.
  glClear(GL_DEPTH_BUFFER_BIT);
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
  glUniform1f(uFogNear_, fogFar_ * 0.30f);
  glUniform1f(uFogFar_, fogFar_);
  glUniform1f(uTime_, time_);
  glUniform1f(uDetail_, detail_ ? 1.0f : 0.0f);
  glUniform1f(uOverlay_, overlay_ ? 1.0f : 0.0f);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts_.size() * sizeof(Vertex)),
               verts_.data(), GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts_.size()));
  verts_.clear();
}

}  // namespace urfa
