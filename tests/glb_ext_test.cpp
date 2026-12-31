// GLB genişletmeleri: node matrix, sparse accessor, STEP interpolasyonu, CUBICSPLINE reddi.
// GLB dosyaları bellekte üretilir; böylece her özellik tek başına doğrulanır.
#include <cmath>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/asset/Glb.h"

using namespace urfa;

static int failures = 0;
#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      ++failures;                                                         \
    }                                                                     \
  } while (0)

static std::vector<uint8_t> makeGlb(std::string js, std::vector<uint8_t> bin) {
  while (js.size() % 4) js.push_back(' ');
  while (bin.size() % 4) bin.push_back(0);
  std::vector<uint8_t> b;
  auto u32 = [&](uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
  };
  const uint32_t total = static_cast<uint32_t>(12 + 8 + js.size() + 8 + bin.size());
  u32(0x46546C67);
  u32(2);
  u32(total);
  u32(static_cast<uint32_t>(js.size()));
  u32(0x4E4F534A);
  b.insert(b.end(), js.begin(), js.end());
  u32(static_cast<uint32_t>(bin.size()));
  u32(0x004E4942);
  b.insert(b.end(), bin.begin(), bin.end());
  return b;
}

static std::vector<uint8_t> bytesOf(const std::vector<float>& f) {
  std::vector<uint8_t> b(f.size() * 4);
  std::memcpy(b.data(), f.data(), b.size());
  return b;
}

static bool near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

int main() {
  // 1) node.matrix: column-major çeviri (m[12..14]) pozisyona uygulanır.
  {
    std::vector<float> pos = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    std::vector<uint8_t> bin = bytesOf(pos);
    const std::string js =
        R"({"asset":{"version":"2.0"},"nodes":[{"mesh":0,"matrix":[1,0,0,0, 0,1,0,0, 0,0,1,0, 1,2,3,1]}],)"
        R"("meshes":[{"primitives":[{"attributes":{"POSITION":0}}]}],)"
        R"("accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"}],)"
        R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":36}],"buffers":[{"byteLength":36}]})";
    ModelData m;
    std::string err;
    CHECK(loadGlb(makeGlb(js, bin), m, err));
    std::vector<Mat4> g;
    evaluateGlobals(m, -1, 0.0f, g);
    CHECK(near(g[0].m[12], 1.0f) && near(g[0].m[13], 2.0f) && near(g[0].m[14], 3.0f));
    std::vector<SkinnedTri> tris;
    skinModel(m, g, tris);
    CHECK(tris.size() == 1);
    CHECK(near(tris[0].p[0].x, 1.0f) && near(tris[0].p[0].y, 2.0f) && near(tris[0].p[0].z, 3.0f));
    CHECK(near(tris[0].p[1].x, 2.0f));
  }

  // 2) sparse accessor: taban sıfır, tek indeks (1) değerle (5,6,7) değiştirilir.
  {
    std::vector<float> vals = {5, 6, 7};
    std::vector<uint8_t> bin = bytesOf(vals);
    bin.push_back(1);  // indeks = 1 (uint8), 12. bayt
    const std::string js =
        R"({"asset":{"version":"2.0"},"nodes":[{"mesh":0}],)"
        R"("meshes":[{"primitives":[{"attributes":{"POSITION":0}}]}],)"
        R"("accessors":[{"componentType":5126,"count":3,"type":"VEC3",)"
        R"("sparse":{"count":1,"indices":{"bufferView":1,"componentType":5121},"values":{"bufferView":0}}}],)"
        R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":12},{"buffer":0,"byteOffset":12,"byteLength":1}],)"
        R"("buffers":[{"byteLength":16}]})";
    ModelData m;
    std::string err;
    CHECK(loadGlb(makeGlb(js, bin), m, err));
    std::vector<Mat4> g;
    evaluateGlobals(m, -1, 0.0f, g);
    std::vector<SkinnedTri> tris;
    skinModel(m, g, tris);
    CHECK(tris.size() == 1);
    CHECK(near(tris[0].p[0].x, 0.0f));  // indekslenmeyen köşeler sıfır kalır
    CHECK(near(tris[0].p[1].x, 5.0f) && near(tris[0].p[1].y, 6.0f) && near(tris[0].p[1].z, 7.0f));
    CHECK(near(tris[0].p[2].x, 0.0f));
  }

  // 3) sparse indeks sınır dışıysa reddedilir.
  {
    std::vector<float> vals = {5, 6, 7};
    std::vector<uint8_t> bin = bytesOf(vals);
    bin.push_back(9);  // count=3 için geçersiz indeks
    const std::string js =
        R"({"asset":{"version":"2.0"},"nodes":[{"mesh":0}],)"
        R"("meshes":[{"primitives":[{"attributes":{"POSITION":0}}]}],)"
        R"("accessors":[{"componentType":5126,"count":3,"type":"VEC3",)"
        R"("sparse":{"count":1,"indices":{"bufferView":1,"componentType":5121},"values":{"bufferView":0}}}],)"
        R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":12},{"buffer":0,"byteOffset":12,"byteLength":1}],)"
        R"("buffers":[{"byteLength":16}]})";
    ModelData m;
    std::string err;
    CHECK(!loadGlb(makeGlb(js, bin), m, err));
  }

  // 4) STEP animasyonu: 0..1 arasında değer sabit kalır, t=1'de sıçrar.
  {
    std::vector<float> data = {0.0f, 1.0f, 0, 0, 0, 1, 0, 0};  // zamanlar, sonra konumlar
    std::vector<uint8_t> bin = bytesOf(data);
    const std::string js =
        R"({"asset":{"version":"2.0"},"nodes":[{"name":"n"}],)"
        R"("accessors":[{"bufferView":0,"componentType":5126,"count":2,"type":"SCALAR"},)"
        R"({"bufferView":1,"componentType":5126,"count":2,"type":"VEC3"}],)"
        R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":8},{"buffer":0,"byteOffset":8,"byteLength":24}],)"
        R"("animations":[{"channels":[{"sampler":0,"target":{"node":0,"path":"translation"}}],)"
        R"("samplers":[{"input":0,"output":1,"interpolation":"STEP"}]}],)"
        R"("buffers":[{"byteLength":32}]})";
    ModelData m;
    std::string err;
    CHECK(loadGlb(makeGlb(js, bin), m, err));
    std::vector<Mat4> g;
    evaluateGlobals(m, 0, 0.5f, g);
    CHECK(near(g[0].m[12], 0.0f));
    evaluateGlobals(m, 0, 0.99f, g);
    CHECK(near(g[0].m[12], 0.0f));  // lineer olsaydı 0.99 olurdu
    evaluateGlobals(m, 0, 1.0f, g);
    CHECK(near(g[0].m[12], 1.0f));
  }

  // 5) CUBICSPLINE açıkça reddedilir.
  {
    std::vector<float> data = {0.0f, 1.0f, 0, 0, 0, 1, 0, 0};
    std::vector<uint8_t> bin = bytesOf(data);
    const std::string js =
        R"({"asset":{"version":"2.0"},"nodes":[{"name":"n"}],)"
        R"("accessors":[{"bufferView":0,"componentType":5126,"count":2,"type":"SCALAR"},)"
        R"({"bufferView":1,"componentType":5126,"count":2,"type":"VEC3"}],)"
        R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":8},{"buffer":0,"byteOffset":8,"byteLength":24}],)"
        R"("animations":[{"channels":[{"sampler":0,"target":{"node":0,"path":"translation"}}],)"
        R"("samplers":[{"input":0,"output":1,"interpolation":"CUBICSPLINE"}]}],)"
        R"("buffers":[{"byteLength":32}]})";
    ModelData m;
    std::string err;
    CHECK(!loadGlb(makeGlb(js, bin), m, err));
  }

  // 6) Normal-map materyal metadata: texture index, TEXCOORD set ve scale korunur.
  {
    const std::string js =
        R"({"asset":{"version":"2.0"},"images":[{"uri":"normal.png"}],)"
        R"("textures":[{"source":0}],)"
        R"("materials":[{"name":"stone-normal","normalTexture":{"index":0,"texCoord":1,"scale":0.65}}]})";
    ModelData m;
    std::string err;
    CHECK(loadGlb(makeGlb(js, {}), m, err));
    CHECK(m.materials.size() == 1);
    CHECK(m.materials[0].normalTexture == 0);
    CHECK(m.materials[0].normalTexCoord == 1);
    CHECK(near(m.materials[0].normalScale, 0.65f));
    CHECK(m.imageUris.size() == 1 && m.imageUris[0] == "normal.png");
  }

  // 7) TEXCOORD_1 ve TANGENT vertex alanlari dogru okunur.
  {
    std::vector<float> data = {
      0,0,0, 1,0,0, 0,1,0,
      0.25f,0.5f, 0.75f,0.5f, 0.25f,1.0f,
      1,0,0,1, 1,0,0,1, 1,0,0,1
    };
    std::vector<uint8_t> bin = bytesOf(data);
    const std::string js =
        R"({"asset":{"version":"2.0"},"nodes":[{"mesh":0}],)"
        R"("meshes":[{"primitives":[{"attributes":{"POSITION":0,"TEXCOORD_1":1,"TANGENT":2}}]}],)"
        R"("accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},)"
        R"({"bufferView":1,"componentType":5126,"count":3,"type":"VEC2"},)"
        R"({"bufferView":2,"componentType":5126,"count":3,"type":"VEC4"}],)"
        R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":36},)"
        R"({"buffer":0,"byteOffset":36,"byteLength":24},)"
        R"({"buffer":0,"byteOffset":60,"byteLength":48}],)"
        R"("buffers":[{"byteLength":108}]})";
    ModelData m;
    std::string err;
    CHECK(loadGlb(makeGlb(js, bin), m, err));
    CHECK(m.meshes.size() == 1 && m.meshes[0].prims.size() == 1);
    const auto& v = m.meshes[0].prims[0].verts;
    CHECK(v.size() == 3);
    CHECK(near(v[0].uv1[0], 0.25f) && near(v[0].uv1[1], 0.5f));
    CHECK(near(v[1].uv1[0], 0.75f) && near(v[1].uv1[1], 0.5f));
    CHECK(near(v[2].uv1[1], 1.0f));
    CHECK(near(v[0].tangent[0], 1.0f) && near(v[0].tangent[3], 1.0f));
  }

  if (failures) {
    std::printf("glb_ext: %d hata\n", failures);
    return 1;
  }
  std::printf("glb_ext OK: matrix, sparse, STEP, CUBICSPLINE reddi\n");
  return 0;
}
