// Gerçek oyuncu modeli (assets/models/runner.glb) sözleşme testi.
// Oyunun GLB yükleyicisiyle yükler; iskelet, deri ağırlıkları, materyaller, klipler,
// bağlama pozu ölçüleri, zemin teması, döngü sürekliliği ve determinizmi doğrular.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../src/asset/Glb.h"

using namespace urfa;

static int gFail = 0;
#define CHECK(cond, msg)                                        \
  do {                                                          \
    if (!(cond)) {                                              \
      std::printf("FAIL: %s (satir %d)\n", msg, __LINE__);      \
      ++gFail;                                                  \
    }                                                           \
  } while (0)

struct Bounds {
  float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f, minz = 1e9f, maxz = -1e9f;
  bool finite = true;
};

static Bounds boundsOf(const std::vector<SkinnedTri>& tris) {
  Bounds b;
  for (const SkinnedTri& t : tris) {
    for (int k = 0; k < 3; ++k) {
      const Vec3 p = t.p[k];
      const float v[3] = {p.x, p.y, p.z};
      for (int c = 0; c < 3; ++c)
        if (!std::isfinite(v[c])) b.finite = false;
      b.minx = std::min(b.minx, p.x); b.maxx = std::max(b.maxx, p.x);
      b.miny = std::min(b.miny, p.y); b.maxy = std::max(b.maxy, p.y);
      b.minz = std::min(b.minz, p.z); b.maxz = std::max(b.maxz, p.z);
    }
  }
  return b;
}

static std::vector<SkinnedTri> poseAt(const ModelData& m, int clip, float t) {
  std::vector<Mat4> globals;
  evaluateGlobals(m, clip, t, globals);
  std::vector<SkinnedTri> tris;
  skinModel(m, globals, tris);
  return tris;
}

static float maxDiff(const std::vector<SkinnedTri>& a, const std::vector<SkinnedTri>& b) {
  if (a.size() != b.size()) return 1e9f;
  float d = 0.0f;
  for (size_t i = 0; i < a.size(); ++i)
    for (int k = 0; k < 3; ++k) {
      d = std::max(d, std::fabs(a[i].p[k].x - b[i].p[k].x));
      d = std::max(d, std::fabs(a[i].p[k].y - b[i].p[k].y));
      d = std::max(d, std::fabs(a[i].p[k].z - b[i].p[k].z));
    }
  return d;
}

int main() {
  const std::string path = std::string(URFA_ASSET_DIR) + "/models/runner.glb";
  std::vector<uint8_t> bytes;
  CHECK(readFile(path, bytes), "runner.glb okunamadi");
  if (bytes.empty()) return 1;

  ModelData m;
  std::string err;
  CHECK(loadGlb(bytes, m, err), "runner.glb yuklenemedi");
  if (!err.empty()) std::printf("yukleyici hatasi: %s\n", err.c_str());

  // ---- iskelet ----
  CHECK(m.skins.size() == 1, "tek skin bekleniyor");
  if (m.skins.empty()) return 1;
  const Skin& sk = m.skins[0];
  CHECK(sk.joints.size() >= 18 && sk.joints.size() <= 32, "eklem sayisi 18..32 olmali");
  CHECK(sk.invBind.size() == sk.joints.size(), "ters baglama matrisi sayisi eklem sayisina esit olmali");
  int skinnedNodes = 0, tris = 0, verts = 0;
  for (const Node& n : m.nodes) {
    if (n.mesh >= 0 && n.skin >= 0) ++skinnedNodes;
  }
  CHECK(skinnedNodes == 1, "tek skinned mesh dugumu bekleniyor");

  // ---- mesh: butce, agirlik ve eklem sinirlari ----
  for (const Mesh& mesh : m.meshes) {
    for (const Primitive& pr : mesh.prims) {
      verts += static_cast<int>(pr.verts.size());
      tris += static_cast<int>(pr.indices.size() / 3);
      CHECK((pr.material >= 0 && pr.material < static_cast<int>(m.materials.size())) || m.materials.empty(),
            "primitive materyal indeksi gecerli olmali");
      for (const SkinVertex& v : pr.verts) {
        float sum = 0.0f;
        for (int k = 0; k < 4; ++k) {
          sum += v.weights[k];
          if (v.weights[k] > 0.0f) CHECK(v.joints[k] < sk.joints.size(), "eklem indeksi sinir disi");
        }
        CHECK(std::fabs(sum - 1.0f) < 0.01f, "agirlik toplami 1 olmali");
      }
    }
  }
  std::printf("runner.glb: %d ucgen, %d kose, %zu materyal, %zu eklem, %zu klip, %zu bayt\n", tris, verts,
              m.materials.size(), sk.joints.size(), m.clips.size(), bytes.size());
  CHECK(tris >= 2000 && tris <= 12000, "ucgen sayisi mobil butcede (2000..12000) olmali");
  CHECK(verts >= 1000 && verts <= 9000, "kose sayisi butcede olmali");
  CHECK(m.materials.size() >= 10 && m.materials.size() <= 24, "materyal sayisi 10..24 olmali");
  CHECK(bytes.size() <= 800u * 1024u, "dosya boyutu 800 KB altinda olmali");

  // Materyal cesitliligi: metalik altin, mat kumas, ten; renkler [0,1]
  bool hasMetal = false, hasMatte = false;
  for (const MaterialInfo& mi : m.materials) {
    hasMetal = hasMetal || mi.metallic > 0.5f;
    hasMatte = hasMatte || mi.metallic < 0.1f;
    for (int c = 0; c < 3; ++c) CHECK(mi.base[c] >= 0.0f && mi.base[c] <= 1.0f, "renk [0,1] araliginda olmali");
    CHECK(mi.roughness >= 0.0f && mi.roughness <= 1.0f, "puruzluluk [0,1] araliginda olmali");
  }
  CHECK(hasMetal, "metalik materyal (altin isleme) olmali");
  CHECK(hasMatte, "mat kumas materyali olmali");

  // ---- klipler ----
  struct ClipSpec { const char* name; float dur; bool loop; };
  const ClipSpec specs[] = {
      {"idle", 2.40f, true}, {"run", 0.72f, true}, {"jump", 0.90f, false}, {"slide", 0.70f, true},
      {"swim", 1.10f, true}, {"hit", 0.45f, false}, {"fall", 0.90f, true},
  };
  int clipIdx[7];
  int si = 0;
  for (const ClipSpec& s : specs) {
    const int ci = findClip(m, s.name);
    clipIdx[si++] = ci;
    if (ci < 0) {
      std::printf("FAIL: '%s' klibi yok\n", s.name);
      ++gFail;
      continue;
    }
    const Clip& c = m.clips[ci];
    CHECK(std::fabs(c.duration - s.dur) < 0.02f, "klip suresi beklenen degerde olmali");
    CHECK(c.channels.size() >= 8, "klip yeterli kanal icermeli");
    bool anyRot = false, anyTrans = false;
    for (const Channel& ch : c.channels) {
      anyRot = anyRot || ch.path == 1;
      anyTrans = anyTrans || ch.path == 0;
      CHECK(ch.times.size() >= 2, "kanal en az 2 anahtar icermeli");
      CHECK(std::fabs(ch.times.front()) < 1e-4f, "ilk anahtar t=0 olmali");
      CHECK(std::fabs(ch.times.back() - c.duration) < 1e-3f, "son anahtar klip suresinde olmali");
    }
    CHECK(anyRot, "klip donus kanali icermeli");
    CHECK(anyTrans, "klip kok yukseklik (ceviri) kanali icermeli");
  }
  const int iIdle = clipIdx[0], iRun = clipIdx[1], iJump = clipIdx[2], iSlide = clipIdx[3], iSwim = clipIdx[4],
            iHit = clipIdx[5], iFall = clipIdx[6];

  // ---- baglama pozu: boy, zemin, simetri, yon ----
  const std::vector<SkinnedTri> rest = poseAt(m, -1, 0.0f);
  CHECK(!rest.empty(), "baglama pozu bos olmamali");
  const Bounds rb = boundsOf(rest);
  std::printf("baglama pozu: boy=%.3f x[%.3f,%.3f] y[%.3f,%.3f] z[%.3f,%.3f]\n", rb.maxy - rb.miny, rb.minx, rb.maxx,
              rb.miny, rb.maxy, rb.minz, rb.maxz);
  CHECK(rb.finite, "baglama pozu sonlu olmali");
  CHECK(rb.maxy - rb.miny > 1.85f && rb.maxy - rb.miny < 2.10f, "karakter boyu ~1.96 olmali");
  CHECK(rb.miny > -0.03f && rb.miny < 0.03f, "ayaklar zemin y=0'da olmali");
  CHECK(std::fabs(rb.minx + rb.maxx) < 0.03f, "karakter x ekseninde simetrik olmali");
  CHECK(rb.maxz > 0.18f && rb.minz < -0.18f, "bakis +Z, arka salim -Z tarafinda olmali");
  CHECK(std::fabs(rb.maxy - 1.98f) < 0.08f, "tepe yuksekligi ~1.98 olmali");

  // ---- klipler: zemin temasi, dongu, hareket ve farklilik ----
  for (int i = 0; i < 7; ++i) {
    if (clipIdx[i] < 0) continue;
    const Clip& c = m.clips[clipIdx[i]];
    float worstMinY = 1e9f, worstMaxY = -1e9f, motion = 0.0f;
    for (int k = 0; k < 16; ++k) {
      const float t = c.duration * static_cast<float>(k) / 15.0f;
      const std::vector<SkinnedTri> tr = poseAt(m, clipIdx[i], t);
      const Bounds b = boundsOf(tr);
      CHECK(b.finite, "klip pozu sonlu olmali");
      worstMinY = std::min(worstMinY, b.miny);
      worstMaxY = std::max(worstMaxY, b.maxy);
      motion = std::max(motion, maxDiff(tr, rest));
    }
    std::printf("klip %-5s min_y=%+.3f max_y=%.3f baglama gore en buyuk hareket=%.3f\n", specs[i].name, worstMinY,
                worstMaxY, motion);
    CHECK(worstMinY > -0.05f, "ayaklar zemine gomulmemeli");
    CHECK(worstMaxY < 2.25f && worstMaxY > 1.30f, "klip yuksekligi makul olmali");
    if (std::strcmp(specs[i].name, "idle") == 0) CHECK(motion > 0.02f, "idle hafif hareket etmeli");
    else if (std::strcmp(specs[i].name, "swim") != 0) CHECK(motion > 0.08f, "klip baglama pozundan yeterince farkli olmali");
    if (specs[i].loop) {
      const std::vector<SkinnedTri> a = poseAt(m, clipIdx[i], 0.0f);
      const std::vector<SkinnedTri> b = poseAt(m, clipIdx[i], c.duration);
      CHECK(maxDiff(a, b) < 5e-3f, "dongu klibi baslangic ve bitis ayni olmali");
      const std::vector<SkinnedTri> mid = poseAt(m, clipIdx[i], c.duration * 0.37f);
      CHECK(maxDiff(a, mid) > 1e-3f, "dongu klibi sabit olmamali");
    }
  }
  // Run kosu: belirgin bacak/kol salinimi; idle: kucuk nefes
  {
    float runMin = 1e9f, runMax = -1e9f, idleMax = 0.0f;
    if (iRun >= 0)
      for (int k = 0; k < 16; ++k) {
        const Bounds b = boundsOf(poseAt(m, iRun, m.clips[iRun].duration * k / 16.0f));
        runMin = std::min(runMin, b.minz);
        runMax = std::max(runMax, b.maxz);
      }
    if (iIdle >= 0)
      for (int k = 0; k < 8; ++k)
        idleMax = std::max(idleMax, maxDiff(poseAt(m, iIdle, m.clips[iIdle].duration * k / 8.0f), rest));
    std::printf("run z araligi=%.3f..%.3f  idle en buyuk hareket=%.3f\n", runMin, runMax, idleMax);
    CHECK(runMax - runMin > 0.9f, "kosu klibi genis adim acmali");
    CHECK(idleMax > 0.01f && idleMax < 0.20f, "idle hafif nefes hareketi olmali");
  }
  // Klipler birbirinden farkli; Hit ve Fall ayri
  {
    auto midOf = [&](int ci) { return ci >= 0 ? poseAt(m, ci, m.clips[ci].duration * 0.35f) : std::vector<SkinnedTri>{}; };
    const auto pRun = midOf(iRun), pJump = midOf(iJump), pSlide = midOf(iSlide), pSwim = midOf(iSwim),
               pHit = midOf(iHit), pFall = midOf(iFall);
    if (!pRun.empty() && !pSlide.empty()) CHECK(maxDiff(pRun, pSlide) > 0.25f, "run ve slide belirgin farkli olmali");
    if (!pJump.empty() && !pFall.empty()) CHECK(maxDiff(pJump, pFall) > 0.25f, "jump ve fall belirgin farkli olmali");
    if (!pHit.empty() && !pFall.empty()) CHECK(maxDiff(pHit, pFall) > 0.10f, "hit ve fall ayri pozlar olmali");
    if (!pSwim.empty() && !pRun.empty()) CHECK(maxDiff(pSwim, pRun) > 0.4f, "swim yatay su pozu olmali");
  }
  // Determinizm: ayni klip, ayni zaman -> ayni sonuc
  {
    if (iRun >= 0) {
      const float t = m.clips[iRun].duration * 0.42f;
      CHECK(maxDiff(poseAt(m, iRun, t), poseAt(m, iRun, t)) == 0.0f, "skinning deterministik olmali");
    }
  }

  if (gFail == 0) {
    std::printf("runner_model: TUM KONTROLLER GECTI\n");
    return 0;
  }
  std::printf("runner_model: %d kontrol basarisiz\n", gFail);
  return 1;
}
