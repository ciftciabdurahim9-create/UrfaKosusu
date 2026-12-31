#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cmath>
#include <algorithm>
#include <ctime>
#include "audio/AudioManager.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "asset/Glb.h"
#include "game/Camera.h"
#include "game/Character.h"
#include "game/Catalog.h"
#include "game/FrameLimiter.h"
#include "game/Hud.h"
#include "game/Screens.h"
#include "game/GameLogic.h"
#include "game/SaveData.h"
#include "platform/Assets.h"
#include "platform/Storage.h"
#include "render/Palette.h"
#include "render/Renderer.h"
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
    case Pose::Fall: return -1;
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
    // Water is animated in the GPU shader, without disconnected wave tiles.
    (void)q.waves;  // su yüzeyi dalgası (base su kutusunun üstünde)
  }
  for (const auto& p : scratch) {
    r.setSurface(pbrOf(p.mat));
    const Color color = colorOf(p.mat);
    switch(p.shape) {
      case PrimShape::Arch: r.arch(p.center,p.half.x,p.half.z,p.half.y,color,q.meshDetail?12:8); break;
      case PrimShape::Cone: r.cone(p.center,p.half,color,q.meshDetail?12:8); break;
      case PrimShape::Sphere: r.ellipsoid(p.center,p.half,0.0f,color,q.meshDetail?10:6); break;
      case PrimShape::Box: r.box(p.center,p.half,color); break;
    }
  }
}

void drawPlayer(Renderer& r, const GameLogic& g, float t, const Runner& runner,
                std::vector<SkinnedTri>& skin, CharacterAnimator& anim, float dt, int character, int outfit, float deathAge, int detail) {
  const float x = g.runnerX(), y = g.runnerY(), z = g.runnerZ();
  Pose pose = Pose::Run;
  if (g.isDead()) pose = Pose::Fall;
  else if (g.airborne() && y > 0.01f) pose = Pose::Jump;
  else if (g.inWater()) pose = Pose::Swim;
  else if (g.isSliding()) pose = Pose::Slide;
  // Yükseklik: destek (zemin 0, çatı 4.5) + bağıl yükseklik. Poz iskeleti yalnızca
  // zıplamada bağıl yüksekliği kullanır; diğer durumlarda kök doğrudan kaydırılır.
  const float sup = g.supportAt(z);
  const float base = sup > kNoFloor * 0.5f ? sup : 0.0f;
  const float rel = y - base;
  const float rootDy = pose == Pose::Jump ? 0.0f : (pose == Pose::Fall ? std::max(-0.12f,rel*(1.0f-deathAge)) : rel);
  r.setSurface(pbrOf(Material::Shadow));
  if(!g.inWater()) r.ellipsoid({x, base + 0.015f, z}, {0.50f, 0.018f, 0.42f},0,colorOf(Material::Shadow),10);

  if (runner.ok && pose != Pose::Swim && pose != Pose::Fall && clipFor(runner,pose)>=0 && character==0 && outfit==0) {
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
  anim.update(pose == Pose::Fall ? dt*0.34f : dt);
  const float wl = g.waterLevel();
  if (wl > 0.02f && !g.isDead()) {  // su geçişi: etrafa sıçrama damlaları
    for (int k = 0; k < (detail==0?3:8); ++k) {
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
  int index=0;
  for (const Part& p : anim.build(phase, rel)) {
    r.setSurface(pbrOf(p.mat));
    Color col=colorOf(p.mat);
    if (p.mat == Material::Vest && character==1) col={0.10f,0.40f,0.43f};
    if (p.mat == Material::Vest && character==2) col={0.19f,0.14f,0.11f};
    if (p.mat == Material::Sash && (outfit==1 || (outfit==0 && character==1))) col={0.05f,0.54f,0.46f};
    if (p.mat == Material::Sash && outfit==2) col={0.80f,0.09f,0.08f};
    const Vec3 center{x+p.center.x,p.center.y+base+rootDy,z+p.center.z};
    float pitch=p.pitch+(index==20?0.24f*std::sin(phase):0.0f);
    if(index==3 || index==17 || index==18 || index==19 || index==20) r.obox(center,p.half,pitch,col);
    else r.ellipsoid(center,p.half,pitch,col,detail==0?6:detail==1?8:10);
    ++index;
  }
  if(g.shieldActive() && !g.isDead()) {
    r.setSurface(pbrOf(Material::Trim));
    for(int i=0;i<10;++i){float a=0.6283185f*i+t*1.7f;
      r.ellipsoid({x+std::sin(a)*0.67f,base+0.85f+0.12f*std::sin(t*3+a),z+std::cos(a)*0.67f},
        {0.055f,0.09f,0.055f},0,{0.20f,0.90f,0.88f},6);}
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

void drawScene(Renderer& r, const GameLogic& g, float t, std::vector<Prim>& scratch,
               const Runner& runner, std::vector<SkinnedTri>& skin, const QualityPreset& q,
               CharacterAnimator& anim, float dt, int character, int outfit, float deathAge, float sparkle) {
  const float z = g.runnerZ();
  r.setSurface(pbrOf(Material::Ground));
  r.box({0.0f, -0.8f, z + 60.0f}, {30.0f, 0.3f, 80.0f}, colorOf(Material::Ground));
  drawWorld(r, z, t, scratch, q);

  for (const auto& o : g.obstacles()) {
    if (o.z < z - 10.0f || o.z > z + 130.0f) continue;
    const float lx = GameLogic::laneX(o.lane);
    const Color col = colorOf(obstacleMaterial(o.kind, o.region));
    r.setSurface(pbrOf(obstacleMaterial(o.kind, o.region)));
    switch (o.kind) {
      case ObstacleKind::Block:
        if (g.zoneAt(o.z)==ZoneKind::Swim) {
          r.box({lx, 0.15f, o.z}, {1.0f, 0.15f, 0.6f}, col);
          for(float d : {-0.35f,0.35f}) r.box({lx,0.34f,o.z+d},{0.95f,0.055f,0.07f},{0.74f,0.46f,0.21f});
        } else if(o.region==Region::Carsi || o.region==Region::Balikligol) {
          r.box({lx,0.78f,o.z},{0.95f,0.75f,0.48f},colorOf(Material::Wood));
          r.box({lx,1.58f,o.z},{1.03f,0.12f,0.57f},colorOf(Material::StoneDark));
          for (float d : {-0.49f,0.49f}) r.ellipsoid({lx+d,1.91f,o.z},{0.36f,0.25f,0.37f},0,colorOf(Material::Pepper),8);
        } else {
          r.box({lx,1.15f,o.z},{0.95f,1.15f,0.50f},col);
          r.box({lx,2.32f,o.z},{0.98f,0.12f,0.53f},colorOf(Material::StoneDark));
        }
        break;
      case ObstacleKind::Hurdle:
        r.box({lx, 0.36f, o.z}, {0.95f, 0.36f, 0.28f}, colorOf(Material::Stone));
        r.box({lx,0.77f,o.z},{0.98f,0.09f,0.31f},colorOf(Material::StoneDark));
        break;
      case ObstacleKind::Overhead:
        r.box({lx,1.72f,o.z},{0.96f,0.30f,0.3f},colorOf(Material::Awning));
        r.box({lx-0.99f,0.87f,o.z},{0.07f,0.87f,0.25f},colorOf(Material::Wood));
        r.box({lx+0.99f,0.87f,o.z},{0.07f,0.87f,0.25f},colorOf(Material::Wood));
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
    const float sup=g.supportAt(c.z);
    const float bob = (sup>1.0f?sup:0.0f) + 0.95f + 0.14f * std::sin(t * 3.0f + c.z);
    r.setSurface(pbrOf(Material::Gold));
    r.ellipsoid({GameLogic::laneX(c.lane),bob,c.z},{0.29f,0.31f,0.075f},0,colorOf(Material::Gold),10);
  }
  for(const auto& relic:g.relics()) {
    if(relic.taken || relic.z<z-5 || relic.z>z+110)continue;
    const float x=GameLogic::laneX(relic.lane);
    r.setSurface(pbrOf(Material::Trim));
    r.box({x,0.95f,relic.z},{0.14f,0.38f,0.12f},{0.82f,0.68f,0.38f});
    r.box({x,1.37f,relic.z},{0.42f,0.13f,0.16f},{0.91f,0.80f,0.55f});
  }
  if(sparkle>0.0f) {
    r.setSurface(pbrOf(Material::Gold));
    for(int i=0;i<q.particles/4;++i) {
      float a=i*2.39f; float radius=(1.0f-sparkle/0.35f)*0.65f;
      r.ellipsoid({g.runnerX()+radius*std::sin(a),g.runnerY()+1.4f+radius*std::cos(a),z+radius*std::sin(a*0.6f)},
           {0.055f,0.055f,0.055f},0,colorOf(Material::Gold),6);
    }
  }
  drawPlayer(r, g, t, runner, skin, anim, dt, character, outfit, deathAge, q.meshDetail);
}

std::string savePath() {
  char* pref = SDL_GetPrefPath("UrfaStudio", "UrfaKosusu");
  std::string base = pref ? pref : "";
  if (pref) SDL_free(pref);
  return base + "save.txt";
}

RunStats makeRunStats(const GameLogic& g) {
  return {g.score(), g.goldEarned(), static_cast<int>(g.runnerZ()),
          g.boostsCollected(), g.slidesDone(), g.jumpsDone(), g.poolMeters(), g.castleMeters(), g.relicMask()};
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
const Color kPanel{0.07f, 0.14f, 0.16f};
const Color kAccent{0.14f, 0.33f, 0.34f};
const Color kDisabled{0.30f, 0.28f, 0.26f};

// Görev adları (kimlik -> Türkçe metin)
const char* missionTitle(const std::string& id) {
  if (id == "gold_100") return "100 ALTIN TOPLA";
  if (id == "distance_1000") return "1000 METRE KOŞ";
  if (id == "boost_3") return "3 ÇİĞ KÖFTE TOPLA";
  if (id == "slide_20") return "20 KEZ KAY";
  if (id == "castle_500") return "KALEDE 500 M KOŞ";
  if (id == "daily_gold") return "GÜNLÜK: 100 ALTIN";
  if (id == "daily_jump") return "GÜNLÜK: 3 ZIPLA";
  if (id == "daily_pool") return "GÜNLÜK: GÖLDE 500 M";
  return "GÖREV";
}

void drawButton(Renderer& r, const ui::Button& b, Color panel, const char* tag) {
  drawRect(r,b.x,b.y,b.w,b.h,b.enabled?kGold:kDisabled);
  const Color fill=b.enabled?panel:(std::string(b.label)=="ALTIN YETERSİZ"?Color{0.35f,0.12f,0.12f}:kDisabled);
  drawRect(r,b.x+2,b.y+2,b.w-4,b.h-4,fill);
  drawTextCentered(r, b.label, b.x + b.w * 0.5f, b.y + b.h * 0.5f - 11.0f, std::min(3.2f,(b.w-14.0f)/std::max(1.0f,ui::textWidth(b.label,1.0f))),
                   b.enabled ? kCream : Color{0.6f, 0.58f, 0.56f});
  if (tag) drawText(r, tag, b.x + b.w - ui::textWidth(tag, 1.5f) - 8.0f, b.y + b.h - 12.0f, 1.5f, kGold);
}

}  // namespace

int main(int, char**) {
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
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

  SDL_Window* window = SDL_CreateWindow("URFA KOŞUSU", 540, 960,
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
  loadProgress(savefile, save);
  if(!isRunnerOwned(save,save.selectedRunner)) save.selectedRunner=0;
  if(!(save.ownedOutfits & (1u << save.selectedOutfit))) save.selectedOutfit=0;
  refreshDaily(save,static_cast<int>(std::time(nullptr)/86400));
  AudioManager audio; audio.init();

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

  bool running = true;
  bool appPaused = false;  // uygulama arka planda
  bool pointerDown = false, swipeUsed=false;
  SDL_FingerID activeFinger=0;
  float deathAge=0.0f, accumulator=0.0f, sparkle=0.0f, transition=0.0f;
  int lastCoins=0,lastJumps=0,lastSlides=0; bool wasSwimming=false, runRecorded=false;
  unsigned lastRelics=0;
  float px0 = 0.0f, py0 = 0.0f;
  float elapsed = 0.0f;
  float splashLeft = 1.6f;
  float W = 540.0f, H = 960.0f;
  int lastRegion = -1;
  Uint64 last = SDL_GetTicksNS();
  int frame = 0;
  char title[128];

  auto savePathNow = [&]() { if(!saveProgress(savefile,save)) banner.show("KAYIT HATASI"); };
  auto startRun = [&]() {
    game = GameLogic(static_cast<uint32_t>(SDL_GetTicksNS()));
    anim=CharacterAnimator{};camRig=CameraRig{};deathAge=0;accumulator=0;sparkle=0;lastCoins=lastJumps=lastSlides=0;lastRelics=0;wasSwimming=false;runRecorded=false;
    refreshDaily(save,static_cast<int>(std::time(nullptr)/86400));
    const RunnerSpec& rs = selectedRunner(save);
    game.setRunnerModifiers(rs.speedMul,rs.coinMul,rs.jumpMul,rs.swimMul,rs.armor,1.0f+0.15f*save.boostLevel);
    game.setOwnedRelics(save.relicMask);
    audio.setRegion(0);
    banner.show("KAYDIR VE KOŞ");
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
    const bool tap = std::fabs(dx) < 33.0f && std::fabs(dy) < 33.0f;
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
        else if (id == ui::MenuId::Characters) flow.go(Screen::Characters);
        else if (id == ui::MenuId::Shop) flow.go(Screen::Shop);
        else if (id == ui::MenuId::Collection) flow.go(Screen::Collection);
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
          if (claimMission(save, save.missions[idx].id)) { savePathNow(); banner.show("ÖDÜL ALINDI"); audio.cue(SoundCue::Coin); }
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
        if(y>=H*0.61f && y<=H*0.65f) save.musicVolume=std::clamp(static_cast<int>((x-W*.16f)/(W*.68f)*100),0,100);
        if(y>=H*0.73f && y<=H*0.77f) save.effectsVolume=std::clamp(static_cast<int>((x-W*.16f)/(W*.68f)*100),0,100);
        if(y>=H*0.81f && y<=H*0.86f)save.batterySaver=!save.batterySaver;
        savePathNow();
        return;
      }
      case Screen::Characters: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) { toMenu(); return; }
        const ui::MenuId id = ui::hitMenu(ui::layoutRunners(save, W, H), x, y);
        const int idx = static_cast<int>(id) - static_cast<int>(ui::MenuId::RunnerBase);
        if (idx >= 0 && idx < runnerCount() && selectRunner(save, idx)) savePathNow();
        if(y>=H*.77f && y<=H*.83f){for(int n=1,first=save.selectedOutfit;n<=3;++n)if(selectOutfit(save,(first+n)%3))break; savePathNow();}
        return;
      }
      case Screen::Shop: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) { toMenu(); return; }
        const ui::MenuId id = ui::hitMenu(ui::layoutShop(save, W, H), x, y);
        const int idx = static_cast<int>(id) - static_cast<int>(ui::MenuId::BuyBase);
        if (idx>=0 && idx<runnerCount() && buyRunner(save,idx)){savePathNow();banner.show("SATIN ALINDI");audio.cue(SoundCue::Coin);}
        if(y>=H*.62f && y<=H*.68f){if(buyOutfit(save,1)){selectOutfit(save,1);savePathNow();banner.show("KUŞAK ALINDI");}else banner.show("SAHİP VEYA ALTIN YETERSİZ");}
        if(y>=H*.70f && y<=H*.76f){if(buyOutfit(save,2)){selectOutfit(save,2);savePathNow();banner.show("KUŞAK ALINDI");}else banner.show("SAHİP VEYA ALTIN YETERSİZ");}
        if(y>=H*.78f && y<=H*.84f){if(buyBoostUpgrade(save)){savePathNow();banner.show("GÜÇ YÜKSELTİLDİ");}else banner.show("ALTIN YETERSİZ VEYA TAM");}
        return;
      }
      case Screen::Collection: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) toMenu();
        return;
      }
      case Screen::Records: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) toMenu();
        return;
      }
      case Screen::Playing: {
        if (game.isDead()) return;
        if (tap && hitButton(hudRects, x, y) == ButtonId::Pause) {
          game.togglePause();
          flow.go(Screen::Paused);
          return;
        }
        if (tap || swipeUsed) return;
        game.onSwipe(dx*1.3f, dy*1.3f);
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

  auto swipeMotion=[&](float x,float y){
    if(!pointerDown||swipeUsed||flow.current()!=Screen::Playing||game.isDead()) return;
    const float dx=x-px0, dy=y-py0;
    if(std::max(std::fabs(dx),std::fabs(dy))>=33.0f){
      game.onSwipe(dx*1.3f,dy*1.3f);swipeUsed=true;
    }
  };
  while (running) {
    const Uint64 frameStart = SDL_GetTicksNS();
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    W = 540.0f;
    H = std::clamp(540.0f*static_cast<float>(h)/std::max(1,w),720.0f,1400.0f);

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      const Screen cur = flow.current();
      switch (e.type) {
        case SDL_EVENT_QUIT:
          running = false;
          break;
        case SDL_EVENT_WILL_ENTER_BACKGROUND:
          appPaused = true; pointerDown=false; audio.pause(true); savePathNow();
          if (cur==Screen::Playing&&!game.isDead()){game.togglePause();flow.go(Screen::Paused);}
          break;
        case SDL_EVENT_DID_ENTER_FOREGROUND:
          // GL bağlamı arka planda kaybolmuş olabilir: nesneleri yeniden kur.
          appPaused = false; audio.pause(false);
          last = SDL_GetTicksNS();
          if (!renderer.init()) running = false;
          break;
        case SDL_EVENT_KEY_DOWN: {
          const SDL_Keycode k = e.key.key;
          if (cur == Screen::Playing && !game.isDead()) {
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
          if(pointerDown)break;
          pointerDown=true;swipeUsed=false;activeFinger=e.tfinger.fingerID;
          px0=e.tfinger.x*W;py0=e.tfinger.y*H;
          break;
        case SDL_EVENT_FINGER_MOTION:
          if(activeFinger==e.tfinger.fingerID)swipeMotion(e.tfinger.x*W,e.tfinger.y*H);
          break;
        case SDL_EVENT_FINGER_UP:
          if(activeFinger!=e.tfinger.fingerID)break;
          if(pointerDown&&!swipeUsed)pointerUp(e.tfinger.x*W,e.tfinger.y*H);
          pointerDown=false;
          break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
          // Dokunmadan üretilen fare olaylarını yoksay (çift işlemeyi önler)
          if (e.button.which == SDL_TOUCH_MOUSEID) break;
          pointerDown = true; swipeUsed=false;
          px0 = e.button.x*W/std::max(1,w);
          py0 = e.button.y*H/std::max(1,h);
          break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
          if (e.button.which == SDL_TOUCH_MOUSEID) break;
          if (pointerDown&&!swipeUsed) pointerUp(e.button.x*W/std::max(1,w), e.button.y*H/std::max(1,h));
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
    const float dt = std::clamp(static_cast<float>(now-last)*1e-9f,0.0f,0.12f);
    last = now;
    elapsed += dt;
    banner.update(dt);

    // Ekran mantığı
    const Screen cur = flow.current();
    if (cur == Screen::Splash) {
      splashLeft -= dt;
      if (splashLeft <= 0.0f) flow.go(Screen::MainMenu);
    }
    if (cur == Screen::Playing) {
      if(!game.isDead()) {
        accumulator+=dt;
        constexpr float step=1.0f/120.0f;
        while(accumulator>=step&&!game.isDead()){game.update(step);accumulator-=step;}
      }
      if(game.coinsCollected()>lastCoins){audio.cue(SoundCue::Coin);lastCoins=game.coinsCollected();sparkle=0.35f;}
      if(game.jumpsDone()>lastJumps){audio.cue(SoundCue::Jump);lastJumps=game.jumpsDone();}
      if(game.slidesDone()>lastSlides){audio.cue(SoundCue::Slide);lastSlides=game.slidesDone();}
      if(game.inWater()!=wasSwimming){audio.cue(SoundCue::Splash);wasSwimming=game.inWater();}
      if(game.relicMask()!=lastRelics){lastRelics=game.relicMask();banner.show("YENİ HATIRA!");audio.cue(SoundCue::Coin);}
      if (game.isDead()) {
        if(!runRecorded) {
          audio.cue(SoundCue::Hit);applyRun(save,makeRunStats(game));savePathNow();runRecorded=true;
        }
        deathAge+=dt;
        if(deathAge>=1.0f)flow.go(Screen::GameOver);
      }
      const int region=static_cast<int>(regionOf(chunkAt(game.runnerZ())));
      if(region!=lastRegion) {
        if(lastRegion>=0){banner.show(regionName(static_cast<Region>(region)));transition=1.0f;}
        audio.setRegion(region);lastRegion=region;
      }
    }
    sparkle=std::max(0.0f,sparkle-dt);
    transition=std::max(0.0f,transition-dt);
    audio.setVolumes(save.musicVolume,save.effectsVolume);audio.update();
    const QualityPreset preset = presetFor(save.quality);
    renderer.setDetail(preset.pbrDetail);
    renderer.setAtmosphere(elapsed,preset.fogFar);
    menuButtons = ui::layoutMainMenu(W, H);

    // Çizim: dünya ekranları 3D sahne + HUD; menüler düz arka plan
    const Screen now2 = flow.current();
    const bool worldScreen = now2 == Screen::Playing || now2 == Screen::Paused || now2 == Screen::GameOver;
    renderer.resize(w, h);
    if (worldScreen) {
      const float sup = game.supportAt(game.runnerZ());
      CameraInput cin{game.runnerX(), game.runnerY(), game.runnerZ(), game.waterLevel(),
                      (sup > kNoFloor * 0.5f && sup > 1.0f) ? 1.0f : 0.0f};
      updateCamera(camRig, cin, dt);
      Color sky{0.72f,0.67f,0.57f};
      if(lastRegion==0)sky={0.49f,0.70f,0.77f};
      if(lastRegion==2)sky={0.54f,0.58f,0.67f};
      if(lastRegion==4)sky={0.91f,0.68f,0.42f};
      if(transition>0.0f){float v=transition*0.5f;sky={sky.r*(1-v)+0.92f*v,sky.g*(1-v)+0.52f*v,sky.b*(1-v)+0.26f*v};}
      renderer.beginFrame(camRig.eye,camRig.target,sky);
      drawScene(renderer,game,elapsed,scratch,runner,skinScratch,preset,anim,
        now2==Screen::Paused?0.0f:(game.isDead()&&deathAge<0.25f?dt*0.35f:dt),
        save.selectedRunner,save.selectedOutfit,deathAge,sparkle);
    } else {
      renderer.beginFrame(Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 0.0f, 1.0f}, Color{0.075f,0.17f,0.18f});
    }
    renderer.endFrame();

    // Arayüz katmanı
    renderer.beginOverlay(static_cast<int>(W),static_cast<int>(H));
    if (now2 == Screen::Splash) {
      drawRect(renderer, 0, H * 0.25f, W, H * 0.3f, kPanel);
      drawTextCentered(renderer, ui::kTitle, W * 0.5f, H * 0.32f, 6.0f, kGold);
      drawTextCentered(renderer, ui::kSubtitle, W * 0.5f, H * 0.32f + 60.0f, 3.0f, kCream);
      drawTextCentered(renderer, "DOKUNUN", W * 0.5f, H * 0.7f, 2.5f, kCream);
    } else if (now2 == Screen::MainMenu) {
      drawTextCentered(renderer, ui::kTitle, W * 0.5f, H * 0.12f, 6.0f, kGold);
      drawTextCentered(renderer, ui::kSubtitle, W * 0.5f, H * 0.12f + 52.0f, 3.0f, kCream);
      for (const auto& b : menuButtons) drawButton(renderer, b, kAccent, b.enabled ? nullptr : "YAKINDA");
      std::snprintf(title,sizeof(title),"REKOR %d  |  ALTIN %d",save.highScore,save.gold);
      drawTextCentered(renderer,title,W*.5f,H*.92f,2.4f,kCream);
    } else if (now2 == Screen::Missions) {
      drawTextCentered(renderer, "GÖREVLER", W * 0.5f, H * 0.12f, 4.5f, kGold);
      float y = H * 0.24f;
      const float missionGap=H*.075f;
      for (size_t i = 0; i < save.missions.size(); ++i) {
        const Mission& m = save.missions[i];
        drawText(renderer, missionTitle(m.id), W * 0.06f, y, 2.0f, kCream);
        std::snprintf(title, sizeof(title), "%d / %d", m.progress, m.target);
        drawText(renderer,title,W*.06f,y+17,1.8f,kGold);
        drawRect(renderer,W*.06f,y+33,W*.48f,4,kDisabled);
        drawRect(renderer,W*.06f,y+33,W*.48f*m.progress/std::max(1,m.target),4,kGold);
        y+=missionGap;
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
      drawTextCentered(renderer,title,W*.5f,H*.52f,2.5f,kGold);
      auto volume=[&](const char* name,int value,float y){
        std::snprintf(title,sizeof(title),"%s %d%%",name,value);
        drawTextCentered(renderer,title,W*.5f,y-H*.036f,2.5f,kCream);
        drawRect(renderer,W*.16f,y,W*.68f,H*.025f,kDisabled);
        drawRect(renderer,W*.16f,y,W*.68f*value/100.0f,H*.025f,kGold);
      };
      volume("MÜZİK",save.musicVolume,H*.62f);volume("EFEKT",save.effectsVolume,H*.74f);
      drawTextCentered(renderer,save.batterySaver?"PİL TASARRUFU: AÇIK":"PİL TASARRUFU: KAPALI",W*.5f,H*.82f,2.3f,kCream);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Characters) {
      drawTextCentered(renderer, "KARAKTERLER", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "SEÇİLİ: %s", selectedRunner(save).name);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.26f, 2.4f, kCream);
      int i=0;
      for(const auto& b:ui::layoutRunners(save,W,H)) {
        const auto& rs=runnerSpec(i);
        drawButton(renderer,b,i==save.selectedRunner?Color{0.51f,0.36f,0.12f}:kAccent,nullptr);
        std::snprintf(title,sizeof(title),"HIZ %.2F  ZIPLA %.2F  ALTIN %.2F",rs.speedMul,rs.jumpMul,rs.coinMul);
        drawTextCentered(renderer,title,W*.5f,b.y+b.h+3,1.7f,kCream);
        ++i;
      }
      drawTextCentered(renderer,outfitName(save.selectedOutfit),W*.5f,H*.78f,2.5f,kGold);
      drawTextCentered(renderer,"KIYAFETİ DEĞİŞTİR",W*.5f,H*.82f,1.8f,kCream);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Shop) {
      drawTextCentered(renderer, "MAĞAZA", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "ALTIN %d", save.gold);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.24f, 2.8f, kCream);
      int index=0;
      for(const auto& b:ui::layoutShop(save,W,H)){
        drawTextCentered(renderer,runnerSpec(index).name,W*.5f,b.y-17,2.0f,kCream);
        drawButton(renderer,b,isRunnerOwned(save,index)?Color{0.14f,0.40f,0.22f}:kAccent,nullptr);
        ++index;
      }
      const char* labels[]={ (save.ownedOutfits&2u)?"TURKUAZ KUŞAK - SAHİP":"TURKUAZ KUŞAK - 120 ALTIN",
                            (save.ownedOutfits&4u)?"KIRMIZI KUŞAK - SAHİP":"KIRMIZI KUŞAK - 160 ALTIN"};
      for(int i=0;i<2;++i){float yy=H*(.62f+.08f*i);drawRect(renderer,W*.12f,yy,W*.76f,H*.055f,kAccent);drawTextCentered(renderer,labels[i],W*.5f,yy+12,2.0f,kCream);}
      if(save.boostLevel==3)std::snprintf(title,sizeof(title),"GÜÇ SEVİYESİ 3/3");
      else std::snprintf(title,sizeof(title),"GÜÇ %d/3 - %d ALTIN",save.boostLevel,boostUpgradeCost(save));
      drawRect(renderer,W*.12f,H*.78f,W*.76f,H*.055f,kAccent);drawTextCentered(renderer,title,W*.5f,H*.78f+12,2.0f,kGold);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Collection) {
      drawTextCentered(renderer, "KOLEKSİYON", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title,sizeof(title),"GÖBEKLİTEPE HATIRALARI  %d / 6",relicCount(save.relicMask));
      drawTextCentered(renderer,title,W*.5f,H*.23f,2.3f,kGold);
      drawRect(renderer,W*.14f,H*.28f,W*.72f,8,kDisabled);
      drawRect(renderer,W*.14f,H*.28f,W*.72f*relicCount(save.relicMask)/6.0f,8,kGold);
      for(int i=0;i<6;++i){float xx=W*(.14f+.25f*(i%3)),yy=H*(.33f+.18f*(i/3));
        const bool owned=(save.relicMask&(1u<<i))!=0;
        drawRect(renderer,xx,yy,W*.20f,H*.14f,owned?kAccent:kDisabled);
        drawRect(renderer,xx+W*.085f,yy+H*.035f,W*.035f,H*.07f,owned?kGold:kCream);
        drawRect(renderer,xx+W*.052f,yy+H*.025f,W*.10f,H*.024f,owned?kGold:kCream);
      }
      drawTextCentered(renderer,"T BİÇİMLİ TEMSİLİ TAŞLAR",W*.5f,H*.70f,2.2f,kCream);
      drawTextCentered(renderer,"TAŞA İŞLENMİŞ TARİH",W*.5f,H*.74f,2.0f,kCream);
      drawTextCentered(renderer,"KAYNAK: UNESCO",W*.5f,H*.78f,1.7f,kGold);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Records) {
      drawTextCentered(renderer, "REKORLAR", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "EN YÜKSEK SKOR %d", save.highScore);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.34f, 2.8f, kCream);
      std::snprintf(title, sizeof(title), "KOŞU SAYISI %d", save.runs);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.42f, 2.8f, kCream);
      std::snprintf(title,sizeof(title),"TOPLAM ALTIN %d",save.totalGold);
      drawTextCentered(renderer,title,W*.5f,H*.50f,2.8f,kCream);
      std::snprintf(title,sizeof(title),"EN UZUN MESAFE %d M",save.longestDistance);
      drawTextCentered(renderer,title,W*.5f,H*.58f,2.5f,kCream);
      std::snprintf(title,sizeof(title),"BAKİYE %d ALTIN",save.gold);
      drawTextCentered(renderer,title,W*.5f,H*.66f,2.5f,kGold);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else {
      // Oyun ekranları: HUD çubukları ve düğmeler
      HudState hs{};
      hs.score = game.score();
      hs.gold = game.goldEarned();
      hs.distance=static_cast<int>(game.runnerZ());
      hs.shield=game.shieldActive();hs.boost=game.boostActive();
      hs.isot = save.isot;
      hs.swimGauge = game.waterLevel();
      hs.swimming = game.inWater();
      hs.paused = game.isPaused();
      hs.dead = now2==Screen::GameOver;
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
    if(!worldScreen&&banner.visible()) {
      drawRect(renderer,W*.06f,H*.058f,W*.88f,36,kPanel);
      drawTextCentered(renderer,banner.text(),W*.5f,H*.069f,2.1f,kGold);
    }
    renderer.endOverlay();
    SDL_GL_SwapWindow(window);

    if (++frame % 30 == 0) {
      std::snprintf(title, sizeof(title), "URFA KOŞUSU - Skor %d - Rekor %d", game.score(), save.highScore);
      SDL_SetWindowTitle(window, title);
    }

    // Kare hızı sınırı: pil ve ısınma için hedef kare süresine kadar bekle
    const uint32_t waitMs = frameDelayMs(SDL_GetTicksNS() - frameStart, save.batterySaver?30:targetFpsFor(save.quality));
    if (waitMs > 0) SDL_Delay(waitMs);
  }

  audio.shutdown();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
