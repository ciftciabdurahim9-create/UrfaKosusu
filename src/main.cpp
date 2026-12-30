#include "world/Shapes.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "asset/Glb.h"
#include "game/Camera.h"
#include "game/Character.h"
#include "game/Hud.h"
#include "game/Screens.h"
#include "game/GameLogic.h"
#include "game/SaveData.h"
#include "platform/Assets.h"
#include "platform/Audio.h"
#include "platform/Storage.h"
#include "render/Palette.h"
#include "render/Renderer.h"
#include "world/EnvProps.h"
#include "ui/Font.h"
#include "ui/Menu.h"
#include "world/UrfaWorld.h"

using namespace urfa;

namespace {
constexpr int kChunksBehind = 1;
constexpr const char* kRunnerPath = "models/runner.glb";  // assets/ köküne göre

// Yüklü GLB karakteri ve klip indeksleri. ok=false ise geometrik yedek kullanılır.
struct Runner {
  ModelData model;
  bool ok = false;
  int clipRun = -1, clipJump = -1, clipSlide = -1, clipIdle = -1, clipSwim = -1;
};

void loadRunner(Runner& r) {
  std::vector<uint8_t> bytes;
  if (!readAssetFile(kRunnerPath, bytes)) return;  // dosya yoksa yedek kullanılır
  std::string err;
  r.ok = loadGlb(bytes, r.model, err);
  if (!r.ok) {
    std::fprintf(stderr, "runner.glb yuklenemedi, yedek kullaniliyor: %s\n", err.c_str());
    return;
  }
  r.clipRun = findClip(r.model, "run");
  r.clipJump = findClip(r.model, "jump");
  r.clipSlide = findClip(r.model, "slide");
  r.clipIdle = findClip(r.model, "idle");
  r.clipSwim = findClip(r.model, "swim");
}

int clipFor(const Runner& r, Pose p) {
  switch (p) {
    case Pose::Idle: return r.clipIdle;
    case Pose::Run: return r.clipRun;
    case Pose::Jump: return r.clipJump;
    case Pose::Slide: return r.clipSlide;
    case Pose::Swim: return r.clipSwim;
    // Hit/Fall için GLB klibi tanımlı değil: idle'a düşer (geometrik karakter Hit/Fall'ı kendi pozuyla çizer)
    case Pose::Hit: case Pose::Fall: return r.clipIdle;
  }
  return -1;
}

// PBR yaklaşımı: metalik yüzeyler daha koyu; doku ve normal map henüz çözülmüyor.
Color materialColor(const ModelData& m, int idx) {
  if (idx < 0 || idx >= static_cast<int>(m.materials.size())) return {0.8f, 0.8f, 0.8f};
  const MaterialInfo& mi = m.materials[idx];
  return {mi.base[0], mi.base[1], mi.base[2]};  // metalik/pürüzlülük PBR'da uygulanır
}

// GLB materyalinin PBR yüzey parametreleri (metalik ve pürüzlülük).
PbrSurface glbSurface(const ModelData& m, int idx) {
  if (idx < 0 || idx >= static_cast<int>(m.materials.size())) return {0.0f, 0.9f, false};
  const MaterialInfo& mi = m.materials[idx];
  return {mi.metallic, mi.roughness, false};
}

void drawWorld(Renderer& r, float z, float t, std::vector<Prim>& scratch, const QualityPreset& q) {
  scratch.clear();
  const int c = chunkAt(z);
  for (int i = c - kChunksBehind; i <= c + q.chunksAhead; ++i) {
    const int lod = (i > c + q.lodFrom || i < c) ? 1 : 0;
    buildChunk(i, scratch, lod);
    if (lod != 0) continue;
    if (q.fish) {
      buildPoolFish(i, t, scratch);
      buildPoolFishTails(i, t, scratch);
    }
    if (q.waves) buildPoolWaves(i, t, scratch);  // su yüzeyi dalgası (base su kutusunun üstünde)
  }
  for (const auto& p : scratch) {
    if (p.center.z + p.half.z < z - 10.0f) continue;  // kameranın arkası
    r.setSurface(pbrOf(p.mat));
    if (p.shape == Shape::Box) {
      Color c = colorOf(p.mat);
      if (p.mat == Material::Water) {  // hafif parıltı: her karo farklı fazda, ucuz (CPU'da renk çarpanı)
        const float sh = 1.0f + 0.07f * std::sin(t * 2.3f + p.center.x * 2.7f + p.center.z * 1.9f);
        c = Color{std::min(1.0f, c.r * sh), std::min(1.0f, c.g * sh), std::min(1.0f, c.b * sh + 0.02f)};
      }
      r.box(p.center, p.half, c);
    } else {
      const Color base = colorOf(p.mat);
      const bool yakin = p.center.z - z < 40.0f;  // uzakta daha az dilim
      emitShape(p, yakin ? 11 : 7, [&](const Vec3* v, const Vec3* n, float tone) {
        r.triCulled(v, n, Color{base.r * tone, base.g * tone, base.b * tone});
      });
    }
  }
}

// Çevre modelleri (assets/models/env/). Dosyası olmayan model boş kalır ve yerleştirilmez.
std::vector<EnvModel>& envModels() {
  static std::vector<EnvModel> list = [] {
    std::vector<EnvModel> v(kEnvPropCount);
    for (int k = 0; k < kEnvPropCount; ++k) {
      const char* path = envPropPath(static_cast<EnvProp>(k));
      std::vector<uint8_t> bytes;
      std::string err;
      if (!readAssetFile(path, bytes)) continue;
      if (!buildEnvModel(bytes, v[k], err)) std::fprintf(stderr, "%s yuklenemedi: %s\n", path, err.c_str());
    }
    return v;
  }();
  return list;
}

// Tam detaylı chunk'lardaki (lod 0) çevre modellerini dünya konumuna döndürüp çizer.
void drawEnvProps(Renderer& r, float z, const QualityPreset& q) {
  if (!q.envProps) return;
  const int c = chunkAt(z);
  const std::vector<EnvModel>& models = envModels();
  static std::vector<EnvPlacement> placed;
  placed.clear();
  for (int i = c; i <= c + q.lodFrom; ++i) placeEnvProps(i, placed);
  for (const EnvPlacement& p : placed) {
    const EnvModel& m = models[static_cast<int>(p.prop)];
    if (!m.ok || p.pos.z < z - 4.0f) continue;
    const float cs = std::cos(p.yaw), sn = std::sin(p.yaw);
    auto rot = [&](Vec3 v) { return Vec3{cs * v.x + sn * v.z, v.y, -sn * v.x + cs * v.z}; };
    for (size_t k = 0; k < m.tris.size(); ++k) {
      const SkinnedTri& t = m.tris[k];
      const Vec3 a[3] = {rot(t.p[0]) + p.pos, rot(t.p[1]) + p.pos, rot(t.p[2]) + p.pos};
      const Vec3 n[3] = {rot(t.n[0]), rot(t.n[1]), rot(t.n[2])};
      r.setSurface(m.surfaces[k]);
      r.tri(a, n, m.colors[k]);
    }
  }
}

void drawPlayer(Renderer& r, const GameLogic& g, float t, const Runner& runner,
                std::vector<SkinnedTri>& skin, CharacterAnimator& anim, float dt, float deathAge) {
  const float x = g.runnerX(), y = g.runnerY(), z = g.runnerZ();
  Pose pose = Pose::Run;
  if (g.isDead()) pose = deathAge < 0.35f ? Pose::Hit : Pose::Fall;  // darbe, sonra düşüş
  else if (g.airborne() && y > 0.01f) pose = Pose::Jump;
  else if (g.inWater()) pose = Pose::Swim;
  else if (g.isSliding()) pose = Pose::Slide;
  // Yükseklik: destek (zemin 0, çatı 4.5) + bağıl yükseklik. Poz iskeleti yalnızca
  // zıplamada bağıl yüksekliği kullanır; diğer durumlarda kök doğrudan kaydırılır.
  const float sup = g.supportAt(z);
  const float base = sup > kNoFloor * 0.5f ? sup : 0.0f;
  const float rel = y - base;
  const float rootDy = pose == Pose::Jump ? 0.0f : rel;
  r.setSurface(pbrOf(Material::Shadow));
  r.box({x, base + 0.01f, z}, {0.5f, 0.01f, 0.4f}, colorOf(Material::Shadow));

  if (runner.ok) {
    const int clip = clipFor(runner, pose);
    const float dur = (clip >= 0 && runner.model.clips[clip].duration > 0.0f)
                          ? runner.model.clips[clip].duration : 1.0f;
    std::vector<Mat4> globals;
    evaluateGlobals(runner.model, clip, std::fmod(t, dur), globals);
    skinModel(runner.model, globals, skin);
    const Vec3 off{x, y, z};  // GLB modeli kendi kökünü mutlak yükseklikte kullanır
    for (const SkinnedTri& st : skin) {
      const Vec3 p[3] = {st.p[0] + off, st.p[1] + off, st.p[2] + off};
      r.setSurface(glbSurface(runner.model, st.material));
      r.tri(p, st.n, materialColor(runner.model, st.material));
    }
    return;
  }

  anim.setPose(pose);  // oyun durumu -> poz; geçişler animatörde yumuşatılır
  anim.update(dt);
  const float wl = g.waterLevel();
  if (wl > 0.02f && wl < 0.98f) {  // su geçişi: etrafa sıçrama damlaları
    for (int k = 0; k < 6; ++k) {
      const float a = static_cast<float>(k) * 1.05f + t * 7.0f;
      const float rad = 0.7f + 0.3f * std::sin(t * 9.0f + static_cast<float>(k));
      const float hgt = 0.05f + 0.35f * std::fabs(std::sin(t * 8.0f + static_cast<float>(k)));
      r.setSurface(pbrOf(Material::Water));
      r.box({x + rad * std::cos(a), -0.1f + hgt, z + rad * std::sin(a)}, {0.06f, 0.06f, 0.06f},
            colorOf(Material::Water));
    }
  }
  // Kulaç: suda faz zamana göre; karada adım mesafeye göre
  const float phase = g.inWater() ? t * 6.0f : z * 0.9f;
  static float prevX = 0.0f, tilt = 0.0f;
  if (dt > 0.0f) {
    const float want = std::clamp((x - prevX) / dt * 0.022f, -0.28f, 0.28f);
    tilt += (want - tilt) * std::min(1.0f, dt * 14.0f);
    prevX = x;
  }
  for (const Part& p : anim.build(phase, rel)) {
    r.setSurface(pbrOf(p.mat));
    const Vec3 c{x + p.center.x + tilt * (p.center.y - 0.5f), p.center.y + base + rootDy, z + p.center.z};
    const Color col = colorOf(p.mat);
    if (std::min(p.half.x, std::min(p.half.y, p.half.z)) < 0.05f) {
      r.obox(c, p.half, p.pitch, col);  // ince şeritler kutu kalır
    } else {
      emitLimb(c, p.half, p.pitch, [&](const Vec3* v, const Vec3* n) { r.triCulled(v, n, col); });
    }
  }
}

// Bölgeye özgü engel malzemesi: tezgâh, kerpiç, taş, bakır, kaya...
Material obstacleMaterial(ObstacleKind k, Region r) {
  if (k == ObstacleKind::Overhead) return r == Region::Bakircilar ? Material::Copper : Material::Wood;
  if (k == ObstacleKind::Hurdle) {
    switch (r) {
      case Region::Carsi: return Material::Cloth;   // sepet/tezgâh
      case Region::Harran: return Material::Clay;   // küp
      case Region::Bakircilar: return Material::Copper;
      default: return Material::Wood;
    }
  }
  switch (r) {
    case Region::Balikligol: return Material::Wood;   // iskele/tahta
    case Region::Carsi: return Material::Wood;        // tezgâh
    case Region::Kale: return Material::Basalt;       // taş engel
    case Region::Gobeklitepe: return Material::Stone; // dikili taş
    case Region::Harran: return Material::Adobe;      // kerpiç duvar
    case Region::Halfeti: return Material::Wood;      // tekne çevresi
    case Region::GumrukHani: return Material::Stone;  // avlu eşyası
    case Region::Bakircilar: return Material::Copper; // dükkân tezgâhı
    case Region::Kizilkoyun: return Material::StoneDark; // kaya oluşumu
  }
  return Material::Clay;
}

// İsteğe bağlı statik GLB yapıları. Dosya yoksa hiçbir şey çizilmez.
struct Landmark {
  Region region;
  const char* path;
  std::vector<SkinnedTri> tris;
  std::vector<Color> colors;
  std::vector<PbrSurface> surfaces;
};

std::vector<Landmark>& landmarks() {
  static std::vector<Landmark> list = [] {
    std::vector<Landmark> v = {{Region::Balikligol, "models/balikligol.glb", {}, {}, {}},
                               {Region::Carsi, "models/carsi.glb", {}, {}, {}},
                               {Region::Kale, "models/kale.glb", {}, {}, {}},
                               {Region::Harran, "models/harran.glb", {}, {}, {}}};
    for (Landmark& l : v) {
      std::vector<uint8_t> bytes;
      ModelData m;
      std::string err;
      if (!readAssetFile(l.path, bytes)) continue;
      if (!loadGlb(bytes, m, err)) {
        std::fprintf(stderr, "%s yuklenemedi: %s\n", l.path, err.c_str());
        continue;
      }
      std::vector<Mat4> globals;
      evaluateGlobals(m, -1, 0.0f, globals);
      skinModel(m, globals, l.tris);  // bir kez hesaplanır
      for (const SkinnedTri& t : l.tris) {
        l.colors.push_back(materialColor(m, t.material));
        l.surfaces.push_back(glbSurface(m, t.material));
      }
    }
    return v;
  }();
  return list;
}

void drawLandmarks(Renderer& r, float z) {
  const int c = chunkAt(z);
  for (int i = c; i <= c + 3; ++i) {
    if (i % 2 != 0) continue;
    for (const Landmark& l : landmarks()) {
      if (l.region != regionOf(i)) continue;
      const Vec3 off{9.0f, 0.0f, static_cast<float>(i) * kChunkLen + 12.0f};
      for (size_t k = 0; k < l.tris.size(); ++k) {
        const SkinnedTri& t = l.tris[k];
        const Vec3 p[3] = {t.p[0] + off, t.p[1] + off, t.p[2] + off};
        r.setSurface(l.surfaces[k]);
        r.tri(p, t.n, l.colors[k]);
      }
    }
  }
}

void drawScene(Renderer& r, const GameLogic& g, float t, float deathAge, std::vector<Prim>& scratch,
               const Runner& runner, std::vector<SkinnedTri>& skin, const QualityPreset& q,
               CharacterAnimator& anim, float dt) {
  const float z = g.runnerZ();
  r.setSurface(pbrOf(Material::Ground));
  // Zemin, çizilen chunk penceresini tamamen kaplar: yolun ucu görünmez (sonsuz yol).
  const int c = chunkAt(z);
  const float zA = static_cast<float>(c - kChunksBehind - 1) * kChunkLen;
  const float zB = static_cast<float>(c + q.chunksAhead + 1) * kChunkLen;
  r.box({0.0f, -0.8f, 0.5f * (zA + zB)}, {30.0f, 0.3f, 0.5f * (zB - zA)}, colorOf(Material::Ground));
  drawWorld(r, z, t, scratch, q);
  drawEnvProps(r, z, q);
  drawLandmarks(r, z);

  for (const auto& o : g.obstacles()) {
    if (o.z < z - 10.0f || o.z > z + 130.0f) continue;
    const float lx = GameLogic::laneX(o.lane);
    const Color col = colorOf(obstacleMaterial(o.kind, o.region));
    r.setSurface(pbrOf(obstacleMaterial(o.kind, o.region)));
    // Temas gölgesi
    r.setSurface(pbrOf(Material::Shadow));
    if (o.kind != ObstacleKind::Overhead && o.region != Region::Balikligol)
      r.box({lx + 0.12f, 0.01f, o.z + 0.2f}, {1.1f, 0.01f, 0.75f}, colorOf(Material::Shadow));
    r.setSurface(pbrOf(obstacleMaterial(o.kind, o.region)));
    switch (o.kind) {
      case ObstacleKind::Block:
        if (o.region == Region::Balikligol)  // yüzen tahta: su seviyesinde, alçak
          r.box({lx, 0.15f, o.z}, {1.0f, 0.15f, 0.6f}, col);
        else
          r.box({lx, 1.2f, o.z}, {1.0f, 1.2f, 0.5f}, col);
        break;
      case ObstacleKind::Hurdle:
        r.box({lx, 0.4f, o.z}, {1.0f, 0.4f, 0.25f}, col);
        break;
      case ObstacleKind::Overhead:
        r.box({lx, 2.0f, o.z}, {1.0f, 0.2f, 0.3f}, col);
        break;
    }
  }
  for (const auto& b : g.boosts()) {
    if (b.taken || b.z < z - 10.0f || b.z > z + 130.0f) continue;
    r.setSurface(pbrOf(Material::Kofte));
    r.box({GameLogic::laneX(b.lane), 0.6f, b.z}, {0.25f, 0.2f, 0.25f}, colorOf(Material::Kofte));
  }
  for (const auto& c : g.coins()) {
    if (c.taken || c.z < z - 10.0f || c.z > z + 130.0f) continue;
    const float bob = 1.0f + 0.15f * std::sin(t * 3.0f + c.z);
    // Kendi ekseninde dönen altın para: dönüşte genişlik kosinüse göre daralır
    const float spin = t * 2.6f + c.z * 0.5f;
    const float cs = std::fabs(std::cos(spin)), sn = std::fabs(std::sin(spin));
    const Vec3 half{0.30f * cs + 0.10f * sn, 0.30f, 0.10f * cs + 0.30f * sn};
    r.setSurface(pbrOf(Material::Gold));
    r.box({GameLogic::laneX(c.lane), bob, c.z}, half, colorOf(Material::Gold));
  }
  drawPlayer(r, g, t, runner, skin, anim, dt, deathAge);
}

std::string savePath() {
  char* pref = SDL_GetPrefPath("UrfaStudio", "UrfaKosusu");
  std::string base = pref ? pref : "";
  if (pref) SDL_free(pref);
  return base + "save.txt";
}

RunStats makeRunStats(const GameLogic& g) {
  return {g.score(), g.coinsCollected(), static_cast<int>(g.runnerZ()),
          g.boostsCollected(), g.slidesDone()};
}
// ---- Metin ve düğme çizimi (bitmap font, dikdörtgen olarak) ----
std::vector<ui::TextQuad> gQuads;

void drawText(Renderer& r, const char* s, float x, float y, float sc, Color c) {
  gQuads.clear();
  ui::appendText(gQuads, s, x, y, sc);
  for (const auto& q : gQuads)
    r.box({q.x + q.w * 0.5f, q.y + q.h * 0.5f, 0.0f}, {q.w * 0.5f, q.h * 0.5f, 0.5f}, c);
}

void drawTextCentered(Renderer& r, const char* s, float cx, float y, float sc, Color c) {
  drawText(r, s, cx - ui::textWidth(s, sc) * 0.5f, y, sc, c);
}

void drawRect(Renderer& r, float x, float y, float w, float h, Color c) {
  r.box({x + w * 0.5f, y + h * 0.5f, 0.0f}, {w * 0.5f, h * 0.5f, 0.5f}, c);
}

const Color kCream{0.98f, 0.93f, 0.82f};
const Color kGold{1.00f, 0.80f, 0.20f};
// Gündüz gökyüzü: açık mavi; gökyüzü, sis ve temizleme rengi aynıdır (uzak nesneler gökyüzüne karışır).
const Color kSkyDay{0.56f, 0.76f, 0.93f};
const Color kPanel{0.12f, 0.09f, 0.07f};
const Color kShadow{0.10f, 0.06f, 0.03f};
// Ana menü arka planı: gündüz gökyüzü (üstte mavi) ile sıcak taş/toprak tonu (altta) bantları
void drawMenuBackdrop(Renderer& r, float W, float H) {
  const int bands = 12;
  for (int i = 0; i < bands; ++i) {
    const float k = static_cast<float>(i) / static_cast<float>(bands - 1);
    const Color top{0.42f, 0.66f, 0.90f}, low{0.92f, 0.82f, 0.64f};
    const Color c{top.r + (low.r - top.r) * k, top.g + (low.g - top.g) * k, top.b + (low.b - top.b) * k};
    drawRect(r, 0, H * static_cast<float>(i) / bands, W, H / bands + 1.0f, c);
  }
}
const Color kAccent{0.66f, 0.18f, 0.12f};
const Color kDisabled{0.30f, 0.28f, 0.26f};

// Görev adları (kimlik -> Türkçe metin)
const char* missionTitle(const std::string& id) {
  if (id == "gold_100") return "100 ALTIN TOPLA";
  if (id == "distance_1000") return "1000 METRE KOŞ";
  if (id == "boost_3") return "3 ÇİĞ KÖFTE TOPLA";
  if (id == "slide_20") return "20 KEZ KAY";
  return "GÖREV";
}

void drawButton(Renderer& r, const ui::Button& b, Color panel, const char* tag) {
  drawRect(r, b.x, b.y, b.w, b.h, b.enabled ? panel : kDisabled);
  drawTextCentered(r, b.label, b.x + b.w * 0.5f, b.y + b.h * 0.5f - 14.0f, 4.0f,
                   b.enabled ? kCream : Color{0.6f, 0.58f, 0.56f});
  if (tag) drawText(r, tag, b.x + b.w - ui::textWidth(tag, 1.5f) - 8.0f, b.y + b.h - 12.0f, 1.5f, kGold);
}

}  // namespace

int main(int, char**) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::fprintf(stderr, "SDL_Init hata: %s\n", SDL_GetError());
    return 1;
  }

  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#if defined(__ANDROID__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#endif

  SDL_Window* window = SDL_CreateWindow("URFA KOSUSU", 540, 960,
                                        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
  if (!window) {
    std::fprintf(stderr, "Pencere hata: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  SDL_GLContext ctx = SDL_GL_CreateContext(window);
  if (!ctx) {
    std::fprintf(stderr, "GL baglam hata: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }
  SDL_GL_SetSwapInterval(1);

  Renderer renderer;
  if (!renderer.init()) {
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }

  // Kayıt
  const std::string savefile = savePath();
  SaveData save = defaultSave();
  std::string savedText;
  if (readTextFile(savefile, savedText)) deserialize(savedText, save);

  Runner runner;
  loadRunner(runner);

  GameLogic game(2024u);
  ScreenFlow flow;
  RegionBanner banner;
  CharacterAnimator anim;
  CameraRig camRig;
  std::vector<HudRect> hudRects;      // son karedeki HUD yerleşimi (dokunma için)
  std::vector<ui::Button> menuButtons;
  std::vector<Prim> scratch;
  scratch.reserve(512);
  std::vector<SkinnedTri> skinScratch;

  // Ses: cihaz açılamazsa sessiz devam edilir. Kenar takibi: yalnızca yeni olaylarda çalar.
  AudioOut audio;
  const bool audioOk = audio.open();
  if (!audioOk) std::fprintf(stderr, "Ses cihazı açılamadı; oyun sessiz çalışacak.\n");
  int sfxCoins = 0;
  float deathAge = 0.0f;  // ölümden beri geçen süre (sn)
  bool sfxAir = false, sfxSlide = false, sfxDead = false;

  bool running = true;
  bool appPaused = false;  // uygulama arka planda
  bool pointerDown = false;
  float px0 = 0.0f, py0 = 0.0f;
  float elapsed = 0.0f;
  float splashLeft = 1.6f;
  float W = 540.0f, H = 960.0f;
  int lastRegion = -1;
  Uint64 last = SDL_GetTicksNS();
  int frame = 0;
  char title[128];

  auto savePathNow = [&]() { writeTextFile(savefile, serialize(save)); };
  auto startRun = [&]() {
    game.reset();
    lastRegion = -1;
    flow.go(Screen::Playing);
  };
  auto toMenu = [&]() { flow.go(Screen::MainMenu); };
  auto inside = [](const ui::Button& b, float x, float y) {
    return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h;
  };

  // Dokunma: önce ekrana göre düğmeler; oyunda kaydırma
  auto pointerUp = [&](float x, float y) {
    const float dx = x - px0, dy = y - py0;
    const bool tap = std::fabs(dx) < 40.0f && std::fabs(dy) < 40.0f;
    switch (flow.current()) {
      case Screen::Splash:
        flow.go(Screen::MainMenu);
        return;
      case Screen::MainMenu: {
        const ui::MenuId id = ui::hitMenu(menuButtons, x, y);
        if (id == ui::MenuId::Play) startRun();
        else if (id == ui::MenuId::Missions) flow.go(Screen::Missions);
        else if (id == ui::MenuId::Settings) flow.go(Screen::Settings);
        else if (id == ui::MenuId::Records) flow.go(Screen::Records);
        else
          for (const auto& b : menuButtons)
            if (!b.enabled && inside(b, x, y)) banner.show("YAKINDA");
        return;
      }
      case Screen::Missions: {
        const auto back = ui::layoutBack(W, H);
        if (ui::hitMenu(back, x, y) == ui::MenuId::Back) { toMenu(); return; }
        const auto mb = ui::layoutMissions(save, W, H);
        const ui::MenuId id = ui::hitMenu(mb, x, y);
        const int idx = static_cast<int>(id) - static_cast<int>(ui::MenuId::ClaimBase);
        if (idx >= 0 && idx < static_cast<int>(save.missions.size())) {
          if (claimMission(save, save.missions[idx].id)) savePathNow();
        }
        return;
      }
      case Screen::Settings: {
        const auto back = ui::layoutBack(W, H);
        if (ui::hitMenu(back, x, y) == ui::MenuId::Back) { toMenu(); return; }
        const ui::MenuId id = ui::hitMenu(ui::layoutSettings(W, H), x, y);
        if (id == ui::MenuId::QualityLow) save.quality = Quality::Low;
        else if (id == ui::MenuId::QualityMedium) save.quality = Quality::Medium;
        else if (id == ui::MenuId::QualityHigh) save.quality = Quality::High;
        if (id != ui::MenuId::None) savePathNow();
        return;
      }
      case Screen::Records: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) toMenu();
        return;
      }
      case Screen::Playing: {
        if (hitButton(hudRects, x, y) == ButtonId::Pause) {
          game.togglePause();
          flow.go(Screen::Paused);
          return;
        }
        if (tap) return;
        game.onSwipe(dx, dy);
        return;
      }
      case Screen::Paused: {
        const ButtonId b = hitButton(hudRects, x, y);
        if (b == ButtonId::Resume) { game.togglePause(); flow.go(Screen::Playing); }
        else if (b == ButtonId::Restart) startRun();
        else if (b == ButtonId::Menu) { game.reset(); toMenu(); }
        return;
      }
      case Screen::GameOver: {
        const ButtonId b = hitButton(hudRects, x, y);
        if (b == ButtonId::Restart) startRun();
        else if (b == ButtonId::Menu) toMenu();
        return;
      }
      default:
        return;
    }
  };

  while (running) {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    W = static_cast<float>(w);
    H = static_cast<float>(h);

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      const Screen cur = flow.current();
      switch (e.type) {
        case SDL_EVENT_QUIT:
          running = false;
          break;
        case SDL_EVENT_WILL_ENTER_BACKGROUND:
          appPaused = true;
          break;
        case SDL_EVENT_DID_ENTER_FOREGROUND:
          // GL bağlamı arka planda kaybolmuş olabilir: nesneleri yeniden kur.
          appPaused = false;
          last = SDL_GetTicksNS();
          if (!renderer.init()) running = false;
          break;
        case SDL_EVENT_KEY_DOWN: {
          const SDL_Keycode k = e.key.key;
          if (cur == Screen::Playing) {
            if (k == SDLK_LEFT) game.onMoveLeft();
            else if (k == SDLK_RIGHT) game.onMoveRight();
            else if (k == SDLK_UP || k == SDLK_SPACE) game.onJump();
            else if (k == SDLK_DOWN) game.onSlide();
            else if (k == SDLK_P || k == SDLK_ESCAPE) { game.togglePause(); flow.go(Screen::Paused); }
          } else if (cur == Screen::Paused) {
            if (k == SDLK_P || k == SDLK_ESCAPE) { game.togglePause(); flow.go(Screen::Playing); }
            else if (k == SDLK_R) startRun();
          } else if (cur == Screen::GameOver) {
            if (k == SDLK_R) startRun();
            else if (k == SDLK_ESCAPE) toMenu();
          } else if (cur != Screen::MainMenu && cur != Screen::Splash) {
            if (k == SDLK_ESCAPE) toMenu();
          }
          break;
        }
        case SDL_EVENT_FINGER_DOWN:
          pointerDown = true;
          px0 = e.tfinger.x * W;
          py0 = e.tfinger.y * H;
          break;
        case SDL_EVENT_FINGER_UP:
          if (pointerDown) pointerUp(e.tfinger.x * W, e.tfinger.y * H);
          pointerDown = false;
          break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
          // Dokunmadan üretilen fare olaylarını yoksay (çift işlemeyi önler)
          if (e.button.which == SDL_TOUCH_MOUSEID) break;
          pointerDown = true;
          px0 = e.button.x;
          py0 = e.button.y;
          break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
          if (e.button.which == SDL_TOUCH_MOUSEID) break;
          if (pointerDown) pointerUp(e.button.x, e.button.y);
          pointerDown = false;
          break;
        default:
          break;
      }
    }

    if (appPaused) {
      SDL_Delay(100);
      continue;
    }
    const Uint64 now = SDL_GetTicksNS();
    const float dt = static_cast<float>(now - last) * 1e-9f;
    last = now;
    elapsed += dt;
    banner.update(dt);

    audio.pump();  // ses kuyruğunu doldur (sessizlikte de çağrılır)
    deathAge = game.isDead() ? deathAge + dt : 0.0f;  // ölümden beri geçen süre (poz ve kamera)

    // Ekran mantığı
    const Screen cur = flow.current();
    if (cur == Screen::Splash) {
      splashLeft -= dt;
      if (splashLeft <= 0.0f) flow.go(Screen::MainMenu);
    }
    if (cur == Screen::Playing) {
      game.update(dt);
      // Ses olayları (kenar tetiklemeli)
      const int coins = game.coinsCollected();
      if (coins < sfxCoins) sfxCoins = coins;  // yeni koşu: sayaç sıfırlandı
      else if (coins > sfxCoins) { audio.play(Sfx::Coin); sfxCoins = coins; }
      if (game.airborne() && !sfxAir) audio.play(Sfx::Jump);
      if (game.isSliding() && !sfxSlide) audio.play(Sfx::Slide);
      sfxAir = game.airborne();
      sfxSlide = game.isSliding();
      if (game.isDead() && !sfxDead) audio.play(Sfx::Crash, 0.8f);
      sfxDead = game.isDead();
      if (game.isDead()) {  // ölüm: koşu sonucu kaydı (bir kez), ölüm ekranı
        applyRun(save, makeRunStats(game));
        savePathNow();
        flow.go(Screen::GameOver);
      }
      const int region = static_cast<int>(regionOf(chunkAt(game.runnerZ())));
      if (region != lastRegion) {
        if (lastRegion >= 0) banner.show(regionName(static_cast<Region>(region)));
        lastRegion = region;
      }
    }
    const QualityPreset preset = presetFor(save.quality);
    renderer.setDetail(preset.pbrDetail);
    menuButtons = ui::layoutMainMenu(W, H);

    // Çizim: dünya ekranları 3D sahne + HUD; menüler düz arka plan
    const Screen now2 = flow.current();
    const bool worldScreen = now2 == Screen::Playing || now2 == Screen::Paused || now2 == Screen::GameOver;
    renderer.resize(w, h);
    if (worldScreen) {
      const float sup = game.supportAt(game.runnerZ());
      // Çarpışma anında sarsıntı (0.3 sn içinde söner), ölümde yavaş geri çekilme
      const float impact = game.isDead() ? std::max(0.0f, 1.0f - deathAge * 4.0f) : 0.0f;
      const float deadK = game.isDead() ? std::min(1.0f, deathAge * 1.5f) : 0.0f;
      CameraInput cin{game.runnerX(), game.runnerY(), game.runnerZ(), game.waterLevel(),
                      (sup > kNoFloor * 0.5f && sup > 1.0f) ? 1.0f : 0.0f, impact, deadK};
      updateCamera(camRig, cin, dt);
      renderer.beginFrame(camRig.eye, camRig.target, kSkyDay);
      drawScene(renderer, game, elapsed, deathAge, scratch, runner, skinScratch, preset, anim, dt);
    } else {
      renderer.beginFrame(Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 0.0f, 1.0f}, kSkyDay);
    }
    renderer.endFrame();

    // Arayüz katmanı
    renderer.beginOverlay(w, h);
    if (now2 == Screen::Splash) {
      drawRect(renderer, 0, H * 0.25f, W, H * 0.3f, kPanel);
      drawTextCentered(renderer, ui::kTitle, W * 0.5f, H * 0.32f, 6.0f, kGold);
      drawTextCentered(renderer, ui::kSubtitle, W * 0.5f, H * 0.32f + 60.0f, 3.0f, kCream);
      drawTextCentered(renderer, "DOKUNUN", W * 0.5f, H * 0.7f, 2.5f, kCream);
    } else if (now2 == Screen::MainMenu) {
      drawMenuBackdrop(renderer, W, H);
      // Başlık plakası: koyu zemin üstünde gölgeli büyük yazı (okunaklılık)
      drawRect(renderer, W * 0.5f - 230.0f, H * 0.06f, 460.0f, 150.0f, kPanel);
      drawTextCentered(renderer, ui::kTitle, W * 0.5f + 3.0f, H * 0.095f + 3.0f, 6.0f, kShadow);
      drawTextCentered(renderer, ui::kTitle, W * 0.5f, H * 0.095f, 6.0f, kGold);
      drawTextCentered(renderer, ui::kSubtitle, W * 0.5f, H * 0.095f + 74.0f, 3.0f, kCream);
      for (const auto& b : menuButtons) drawButton(renderer, b, kAccent, b.enabled ? nullptr : "YAKINDA");
      drawRect(renderer, W * 0.5f - 230.0f, H * 0.90f, 460.0f, 52.0f, kPanel);
      std::snprintf(title, sizeof(title), "REKOR %d    ALTIN %d", save.highScore, save.gold);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.90f + 14.0f, 2.8f, kCream);
    } else if (now2 == Screen::Missions) {
      drawTextCentered(renderer, "GÖREVLER", W * 0.5f, H * 0.12f, 4.5f, kGold);
      float y = H * 0.34f;
      for (size_t i = 0; i < save.missions.size(); ++i) {
        const Mission& m = save.missions[i];
        drawText(renderer, missionTitle(m.id), W * 0.08f, y, 2.5f, kCream);
        std::snprintf(title, sizeof(title), "%d / %d", m.progress, m.target);
        drawText(renderer, title, W * 0.08f, y + 26.0f, 2.2f, kGold);
        y += 90.0f;
      }
      for (const auto& b : ui::layoutMissions(save, W, H)) drawButton(renderer, b, kAccent, nullptr);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Settings) {
      drawTextCentered(renderer, "AYARLAR", W * 0.5f, H * 0.12f, 4.5f, kGold);
      drawTextCentered(renderer, "GRAFİK KALİTESİ", W * 0.5f, H * 0.32f, 2.5f, kCream);
      const auto qs = ui::layoutSettings(W, H);
      for (const auto& b : qs) drawButton(renderer, b, kAccent, nullptr);
      const char* cur_q = save.quality == Quality::Low ? "DÜŞÜK" : save.quality == Quality::Medium ? "ORTA" : "YÜKSEK";
      std::snprintf(title, sizeof(title), "SEÇİLİ: %s", cur_q);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.56f, 2.5f, kGold);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Records) {
      drawTextCentered(renderer, "REKORLAR", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "EN YÜKSEK SKOR %d", save.highScore);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.34f, 2.8f, kCream);
      std::snprintf(title, sizeof(title), "KOŞU SAYISI %d", save.runs);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.42f, 2.8f, kCream);
      std::snprintf(title, sizeof(title), "ALTIN %d", save.gold);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.50f, 2.8f, kCream);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else {
      // Oyun ekranları: HUD çubukları ve düğmeler
      HudState hs{};
      hs.score = game.score();
      hs.gold = game.coinsCollected();
      hs.isot = save.isot;
      hs.distance = static_cast<int>(game.runnerZ());
      hs.swimGauge = game.waterLevel();
      hs.swimming = game.inWater();
      hs.paused = game.isPaused();
      hs.dead = game.isDead();
      hs.region = regionName(regionOf(chunkAt(game.runnerZ())));
      hs.highScore = save.highScore;
      hudRects = layoutHud(hs, W, H);
      for (const HudRect& q : hudRects) {
        if (q.kind == HudKind::Panel) drawRect(renderer, q.x, q.y, q.w, q.h, kPanel);
        else if (q.kind == HudKind::BarBg) drawRect(renderer, q.x, q.y, q.w, q.h, Color{0.25f, 0.20f, 0.15f});
        else if (q.kind == HudKind::BarFill) drawRect(renderer, q.x, q.y, q.w, q.h, Color{0.90f, 0.60f, 0.20f});
        else if (q.kind == HudKind::Icon) drawRect(renderer, q.x, q.y, q.w, q.h, kGold);
        else if (q.kind == HudKind::Button) {
          drawRect(renderer, q.x, q.y, q.w, q.h, kAccent);
          const char* label = q.button == ButtonId::Pause ? "II"
                              : q.button == ButtonId::Resume ? "DEVAM ET"
                              : q.button == ButtonId::Restart ? "YENİDEN BAŞLA" : "ANA MENÜ";
          drawTextCentered(renderer, label, q.x + q.w * 0.5f, q.y + q.h * 0.5f - 14.0f, 3.0f, kCream);
        }
      }
      for (const HudText& t : layoutHudText(hs, W, H)) {
        const bool titleLine = t.scale >= 4.0f;
        drawText(renderer, t.str(), t.x, t.y, t.scale, titleLine ? kGold : kCream);
      }
      if (banner.visible()) {
        const float a = banner.alpha();
        drawTextCentered(renderer, banner.text(), W * 0.5f, H * 0.2f, 3.5f,
                         Color{kGold.r * a, kGold.g * a, kGold.b * a});
      }
    }
    if (now2 == Screen::Playing)  // koşulan mesafe
      drawTextCentered(renderer, (std::to_string(static_cast<int>(game.runnerZ())) + " M").c_str(), W * 0.5f, H * 0.93f, 3.0f,
                       Color{0.98f, 0.93f, 0.80f});
    renderer.endOverlay();
    SDL_GL_SwapWindow(window);

    if (++frame % 30 == 0) {
      std::snprintf(title, sizeof(title), "URFA KOSUSU - Skor %d - Rekor %d", game.score(), save.highScore);
      SDL_SetWindowTitle(window, title);
    }
  }

  audio.close();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
