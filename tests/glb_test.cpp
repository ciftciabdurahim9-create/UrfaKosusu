#include <cmath>
#include <cstdio>
#include "../src/asset/Glb.h"
#include "../src/asset/Json.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      ++failures;                                                         \
    }                                                                     \
  } while (0)

#ifndef URFA_FIXTURE_DIR
#define URFA_FIXTURE_DIR "tests/fixtures"
#endif

static bool near(Vec3 a, Vec3 b, float eps = 1e-3f) {
  return std::fabs(a.x - b.x) < eps && std::fabs(a.y - b.y) < eps && std::fabs(a.z - b.z) < eps;
}

static bool hasVertex(const std::vector<SkinnedTri>& tris, Vec3 v) {
  for (const auto& t : tris)
    for (int k = 0; k < 3; ++k)
      if (near(t.p[k], v)) return true;
  return false;
}

int main() {
  // JSON ayrıştırıcı
  {
    json::Value v;
    std::string err;
    CHECK(json::parse("{\"a\":[1,2.5,\"x\\n\"],\"b\":true,\"c\":null}", v, err));
    CHECK(v.find("a") && v.find("a")->arr.size() == 3);
    CHECK(std::fabs(v.find("a")->arr[1].n - 2.5) < 1e-9);
    CHECK(v.find("a")->arr[2].s == "x\n");
    CHECK(v.boolOr("b", false));
    CHECK(!json::parse("{\"a\":", v, err));
    CHECK(!json::parse("[1,2] x", v, err));
  }

  // Bozuk GLB reddedilmeli
  {
    std::vector<uint8_t> junk(64, 7);
    ModelData m;
    std::string err;
    CHECK(!loadGlb(junk, m, err));
    CHECK(!err.empty());
  }

  // Fikstür yükleme
  std::vector<uint8_t> bytes;
  CHECK(readFile(std::string(URFA_FIXTURE_DIR) + "/rig_bend.glb", bytes));
  ModelData m;
  std::string err;
  if (!loadGlb(bytes, m, err)) {
    std::printf("FAIL fikstur yuklenemedi: %s\n", err.c_str());
    return 1;
  }
  CHECK(m.nodes.size() == 3);
  CHECK(m.skins.size() == 1 && m.skins[0].joints.size() == 2);
  CHECK(m.clips.size() == 1 && m.clips[0].name == "bend");
  CHECK(findClip(m, "bend") == 0 && findClip(m, "yok") == -1);
  CHECK(std::fabs(m.clips[0].duration - 1.0f) < 1e-5f);
  CHECK(m.materials.size() == 1 && std::fabs(m.materials[0].base[0] - 0.8f) < 1e-5f);

  // Bağlama pozu: üst köşe yerinde
  std::vector<Mat4> g;
  std::vector<SkinnedTri> tris;
  evaluateGlobals(m, -1, 0.0f, g);
  skinModel(m, g, tris);
  CHECK(tris.size() == 4);
  CHECK(hasVertex(tris, {0.1f, 2.0f, 0.0f}));

  // t=1: bükülen üst kemik, köşeyi (0,1,0) çevresinde 1 rad döndürür
  evaluateGlobals(m, 0, 1.0f, g);
  skinModel(m, g, tris);
  CHECK(hasVertex(tris, {0.1f, 1.0f + std::cos(1.0f), std::sin(1.0f)}));
  CHECK(hasVertex(tris, {-0.1f, 1.0f + std::cos(1.0f), std::sin(1.0f)}));
  CHECK(!hasVertex(tris, {0.1f, 2.0f, 0.0f}));
  CHECK(hasVertex(tris, {-0.1f, 0.0f, 0.0f}));  // alt kemik sabit

  // Normaller birim uzunlukta
  for (const auto& t : tris)
    for (int k = 0; k < 3; ++k) {
      const float l = std::sqrt(t.n[k].x * t.n[k].x + t.n[k].y * t.n[k].y + t.n[k].z * t.n[k].z);
      CHECK(std::fabs(l - 1.0f) < 1e-3f);
    }

  // Ara kare: t=0.5 değerleri t=0 ve t=1 arasında
  evaluateGlobals(m, 0, 0.5f, g);
  skinModel(m, g, tris);
  CHECK(!hasVertex(tris, {0.1f, 2.0f, 0.0f}));
  CHECK(hasVertex(tris, {0.1f, 1.0f + std::cos(0.5f), std::sin(0.5f)}));

  if (failures == 0) std::printf("OK: GLB/JSON/skinning testleri gecti\n");
  return failures == 0 ? 0 : 1;
}
