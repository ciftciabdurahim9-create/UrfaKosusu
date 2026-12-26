#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cmath>
#include <cstdio>
#include "game/GameLogic.h"
#include "render/Renderer.h"

using namespace urfa;

namespace {
// Urfa paleti: gün batımı gökyüzü, sarı taş, kiremit kırmızısı
const Color kSky{0.98f, 0.76f, 0.50f};
const Color kRoad{0.80f, 0.66f, 0.45f};
const Color kGround{0.86f, 0.72f, 0.52f};
const Color kLaneMark{0.95f, 0.90f, 0.80f};
const Color kPillar{0.88f, 0.74f, 0.52f};
const Color kPillarTop{0.62f, 0.22f, 0.14f};
const Color kBlock{0.70f, 0.30f, 0.20f};
const Color kHurdle{0.45f, 0.30f, 0.16f};
const Color kCoin{1.00f, 0.82f, 0.20f};
const Color kShirt{0.18f, 0.32f, 0.55f};
const Color kScarf{0.80f, 0.18f, 0.14f};
const Color kSkin{0.92f, 0.72f, 0.56f};
const Color kPants{0.22f, 0.18f, 0.14f};

void drawScene(Renderer& r, const GameLogic& g, float t) {
  const float z = g.runnerZ();
  const float x = g.runnerX();
  const float y = g.runnerY();

  // Zemin ve yol
  r.box({0.0f, -0.8f, z + 60.0f}, {30.0f, 0.3f, 80.0f}, kGround);
  r.box({0.0f, -0.5f, z + 60.0f}, {3.6f, 0.5f, 70.0f}, kRoad);
  for (float lx : {-1.1f, 1.1f})
    r.box({lx, -0.45f, z + 60.0f}, {0.05f, 0.03f, 70.0f}, kLaneMark);

  // Yol kenarında taş sütunlar
  const float base = std::floor((z - 10.0f) / 12.0f) * 12.0f;
  for (int i = 0; i < 15; ++i) {
    const float pz = base + static_cast<float>(i) * 12.0f;
    for (float side : {-1.0f, 1.0f}) {
      r.box({side * 6.0f, 3.0f, pz}, {1.0f, 3.0f, 1.0f}, kPillar);
      r.box({side * 6.0f, 6.2f, pz}, {1.2f, 0.2f, 1.2f}, kPillarTop);
    }
  }

  // Engeller ve altınlar (görünür aralık)
  for (const auto& o : g.obstacles()) {
    if (o.z < z - 10.0f || o.z > z + 130.0f) continue;
    const float lx = GameLogic::laneX(o.lane);
    if (o.kind == ObstacleKind::Block)
      r.box({lx, 1.2f, o.z}, {1.0f, 1.2f, 0.5f}, kBlock);
    else
      r.box({lx, 0.4f, o.z}, {1.0f, 0.4f, 0.25f}, kHurdle);
  }
  for (const auto& c : g.coins()) {
    if (c.taken || c.z < z - 10.0f || c.z > z + 130.0f) continue;
    const float bob = 1.0f + 0.15f * std::sin(t * 3.0f + c.z);
    r.box({GameLogic::laneX(c.lane), bob, c.z}, {0.3f, 0.3f, 0.1f}, kCoin);
  }

  // Koşucu: basit parçalardan oluşan karakter
  const float phase = z * 1.6f;
  const float swing = std::sin(phase) * 0.3f;
  r.box({x - 0.18f, y + 0.45f, z + swing}, {0.14f, 0.45f, 0.14f}, kPants);
  r.box({x + 0.18f, y + 0.45f, z - swing}, {0.14f, 0.45f, 0.14f}, kPants);
  r.box({x, y + 1.2f, z}, {0.35f, 0.42f, 0.22f}, kShirt);
  r.box({x, y + 1.62f, z}, {0.27f, 0.06f, 0.25f}, kScarf);
  r.box({x, y + 1.9f, z}, {0.22f, 0.22f, 0.22f}, kSkin);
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

  GameLogic game(2024u);
  bool running = true;
  bool pointerDown = false;
  float px0 = 0.0f, py0 = 0.0f;
  float elapsed = 0.0f;
  Uint64 last = SDL_GetTicksNS();
  int frame = 0;
  char title[96];

  // Dokunma ve fare girdisi: işaretçi bırakıldığında kaydırma olarak yorumlanır.
  auto pointerUp = [&](float x, float y) {
    const float dx = x - px0, dy = y - py0;
    if (game.isDead()) {
      if (std::fabs(dx) < 40.0f && std::fabs(dy) < 40.0f) game.reset();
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
        case SDL_EVENT_KEY_DOWN:
          if (e.key.key == SDLK_LEFT) game.onMoveLeft();
          else if (e.key.key == SDLK_RIGHT) game.onMoveRight();
          else if (e.key.key == SDLK_UP || e.key.key == SDLK_SPACE) game.onJump();
          else if (e.key.key == SDLK_R && game.isDead()) game.reset();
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

    const Uint64 now = SDL_GetTicksNS();
    const float dt = static_cast<float>(now - last) * 1e-9f;
    last = now;
    elapsed += dt;
    game.update(dt);

    renderer.resize(w, h);
    renderer.beginFrame(game.cameraEye(), game.cameraTarget(), kSky);
    drawScene(renderer, game, elapsed);
    renderer.endFrame();
    SDL_GL_SwapWindow(window);

    // HUD yerine pencere başlığı: metin çizimi henüz yok.
    if (++frame % 30 == 0) {
      std::snprintf(title, sizeof(title), game.isDead() ? "URFA KOSUSU - Skor %d (R/dokun: yeniden)"
                                                       : "URFA KOSUSU - Skor %d",
                    game.score());
      SDL_SetWindowTitle(window, title);
    }
  }

  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
