#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "asset/Glb.h"
#include "game/Character.h"
#include "game/GameLogic.h"
#include "game/SaveData.h"
#include "platform/Assets.h"
#include "platform/Storage.h"
#include "render/Palette.h"
#include "render/Renderer.h"
#include "world/UrfaWorld.h"

using namespace urfa;

namespace {
constexpr int kChunksBehind = 1;
constexpr const char* kRunnerPath = "models/runner.glb";  // assets/ köküne göre

// Yüklü GLB karakteri ve klip indeksleri. ok=false ise geometrik yedek kullanılır.
struct Runner {
  ModelData model;
  bool ok = false;
  int clipRun = -1, clipJump = -1, clipSlide = -1, clipIdle = -1;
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
}

int clipFor(const Runner& r, Pose p) {
  switch (p) {
    case Pose::Idle: return r.clipIdle;
    case Pose::Run: return r.clipRun;
    case Pose::Jump: return r.clipJump;
    case Pose::Slide: return r.clipSlide;
  }
  return -1;
}

// PBR yaklaşımı: metalik yüzeyler daha koyu; doku ve normal map henüz çözülmüyor.
Color materialColor(const ModelData& m, int idx) {
  if (idx < 0 || idx >= static_cast<int>(m.materials.size())) return {0.8f, 0.8f, 0.8f};
  const MaterialInfo& mi = m.materials[idx];
  const float k = 1.0f - 0.5f * mi.metallic;
  return {mi.base[0] * k, mi.base[1] * k, mi.base[2] * k};
}

void drawWorld(Renderer& r, float z, float t, std::vector<Prim>& scratch, const QualityPreset& q) {
  scratch.clear();
  const int c = chunkAt(z);
  for (int i = c - kChunksBehind; i <= c + q.chunksAhead; ++i) {
    const int lod = (i > c + q.lodFrom || i < c) ? 1 : 0;
    buildChunk(i, scratch, lod);
    if (lod == 0 && q.fish) buildPoolFish(i, t, scratch);
  }
  for (const auto& p : scratch) r.box(p.center, p.half, colorOf(p.mat));
}

void drawPlayer(Renderer& r, const GameLogic& g, float t, const Runner& runner,
                std::vector<SkinnedTri>& skin) {
  const float x = g.runnerX(), y = g.runnerY(), z = g.runnerZ();
  Pose pose = Pose::Run;
  if (g.isDead()) pose = Pose::Idle;
  else if (y > 0.01f) pose = Pose::Jump;
  else if (g.isSliding()) pose = Pose::Slide;
  r.box({x, 0.01f, z}, {0.5f, 0.01f, 0.4f}, colorOf(Material::Shadow));

  if (runner.ok) {
    const int clip = clipFor(runner, pose);
    const float dur = (clip >= 0 && runner.model.clips[clip].duration > 0.0f)
                          ? runner.model.clips[clip].duration : 1.0f;
    std::vector<Mat4> globals;
    evaluateGlobals(runner.model, clip, std::fmod(t, dur), globals);
    skinModel(runner.model, globals, skin);
    const Vec3 off{x, 0.0f, z};
    for (const SkinnedTri& st : skin) {
      const Vec3 p[3] = {st.p[0] + off, st.p[1] + off, st.p[2] + off};
      r.tri(p, st.n, materialColor(runner.model, st.material));
    }
    return;
  }

  for (const Part& p : buildCharacter(pose, z * 0.9f, y))
    r.obox({x + p.center.x, p.center.y, z + p.center.z}, p.half, p.pitch, colorOf(p.mat));
}

void drawScene(Renderer& r, const GameLogic& g, float t, std::vector<Prim>& scratch,
               const Runner& runner, std::vector<SkinnedTri>& skin, const QualityPreset& q) {
  const float z = g.runnerZ();
  r.box({0.0f, -0.8f, z + 60.0f}, {30.0f, 0.3f, 80.0f}, colorOf(Material::Ground));
  drawWorld(r, z, t, scratch, q);

  for (const auto& o : g.obstacles()) {
    if (o.z < z - 10.0f || o.z > z + 130.0f) continue;
    const float lx = GameLogic::laneX(o.lane);
    switch (o.kind) {
      case ObstacleKind::Block:
        r.box({lx, 1.2f, o.z}, {1.0f, 1.2f, 0.5f}, colorOf(Material::Clay));
        break;
      case ObstacleKind::Hurdle:
        r.box({lx, 0.4f, o.z}, {1.0f, 0.4f, 0.25f}, colorOf(Material::Wood));
        break;
      case ObstacleKind::Overhead:
        r.box({lx, 2.0f, o.z}, {1.0f, 0.2f, 0.3f}, colorOf(Material::Wood));
        break;
    }
  }
  for (const auto& b : g.boosts()) {
    if (b.taken || b.z < z - 10.0f || b.z > z + 130.0f) continue;
    r.box({GameLogic::laneX(b.lane), 0.6f, b.z}, {0.25f, 0.2f, 0.25f}, colorOf(Material::Kofte));
  }
  for (const auto& c : g.coins()) {
    if (c.taken || c.z < z - 10.0f || c.z > z + 130.0f) continue;
    const float bob = 1.0f + 0.15f * std::sin(t * 3.0f + c.z);
    r.box({GameLogic::laneX(c.lane), bob, c.z}, {0.3f, 0.3f, 0.1f}, colorOf(Material::Gold));
  }
  drawPlayer(r, g, t, runner, skin);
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

  // Kayıt: yükle (yoksa varsayılan)
  const std::string savefile = savePath();
  SaveData save = defaultSave();
  std::string savedText;
  if (readTextFile(savefile, savedText)) deserialize(savedText, save);
  const QualityPreset preset = presetFor(save.quality);

  Runner runner;
  loadRunner(runner);

  GameLogic game(2024u);
  bool running = true;
  bool appPaused = false;  // uygulama arka planda
  bool wasDead = false;
  bool pointerDown = false;
  float px0 = 0.0f, py0 = 0.0f;
  float elapsed = 0.0f;
  Uint64 last = SDL_GetTicksNS();
  int frame = 0;
  char title[128];
  std::vector<Prim> scratch;
  scratch.reserve(512);
  std::vector<SkinnedTri> skinScratch;

  // Dokunma: parmak kaldırıldığında kaydırma yönüne göre hareket; küçük hareket = dokunma.
  auto pointerUp = [&](float x, float y) {
    const float dx = x - px0, dy = y - py0;
    const bool tap = std::fabs(dx) < 40.0f && std::fabs(dy) < 40.0f;
    if (game.isDead()) {
      if (tap) game.reset();
    } else if (game.isPaused()) {
      if (tap) game.togglePause();
    } else {
      game.onSwipe(dx, dy);
    }
  };

  while (running) {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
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
        case SDL_EVENT_KEY_DOWN:
          if (e.key.key == SDLK_LEFT) game.onMoveLeft();
          else if (e.key.key == SDLK_RIGHT) game.onMoveRight();
          else if (e.key.key == SDLK_UP || e.key.key == SDLK_SPACE) game.onJump();
          else if (e.key.key == SDLK_DOWN) game.onSlide();
          else if (e.key.key == SDLK_P) game.togglePause();
          else if (e.key.key == SDLK_R && (game.isDead() || game.isPaused())) game.reset();
          break;
        case SDL_EVENT_FINGER_DOWN:
          pointerDown = true;
          px0 = e.tfinger.x * static_cast<float>(w);
          py0 = e.tfinger.y * static_cast<float>(h);
          break;
        case SDL_EVENT_FINGER_UP:
          if (pointerDown) pointerUp(e.tfinger.x * static_cast<float>(w),
                                     e.tfinger.y * static_cast<float>(h));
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
    game.update(dt);

    // Ölüm anında koşu sonucunu kaydet (bir kez)
    if (game.isDead() && !wasDead) {
      applyRun(save, makeRunStats(game));
      writeTextFile(savefile, serialize(save));
    }
    wasDead = game.isDead();

    renderer.resize(w, h);
    renderer.beginFrame(game.cameraEye(), game.cameraTarget(), Color{0.98f, 0.76f, 0.50f});
    drawScene(renderer, game, elapsed, scratch, runner, skinScratch, preset);
    renderer.endFrame();
    SDL_GL_SwapWindow(window);

    // HUD yerine pencere başlığı: metin çizimi henüz yok.
    if (++frame % 30 == 0) {
      const char* state = game.isDead() ? "OYUN BITTI (R/dokun)"
                          : game.isPaused() ? "DURAKLATILDI (P/dokun)" : "";
      std::snprintf(title, sizeof(title), "URFA KOSUSU - Skor %d - Rekor %d - Altin %d %s",
                    game.score(), save.highScore, save.gold, state);
      SDL_SetWindowTitle(window, title);
    }
  }

  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
