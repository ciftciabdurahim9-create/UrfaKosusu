#pragma once
#include <cstdint>
#include <vector>
#include "Math.h"

namespace urfa {

enum class ObstacleKind : unsigned char {
  Block,     // tam boy: şerit değiştirilir
  Hurdle,    // alçak: zıplanır
  Overhead,  // üst engel: altından kayılır
};

struct Obstacle {
  int lane;
  float z;
  ObstacleKind kind;
};

struct Coin {
  int lane;
  float z;
  bool taken;
};

// Çiğ köfte: toplandığında geçici hızlanma.
struct Boost {
  int lane;
  float z;
  bool taken;
};

// SDL'den bağımsız oyun mantığı. Koordinatlar: +Z ileri, +Y yukarı.
// Şerit 0 ekranın solunda, şerit 2 sağındadır.
class GameLogic {
public:
  static constexpr int kLanes = 3;
  static float laneX(int lane);

  explicit GameLogic(uint32_t seed = 12345u);

  void reset();
  void update(float dt);

  // Piksel cinsinden kaydırma: yukarı zıplama, aşağı kayma, yatay şerit.
  void onSwipe(float dx, float dy);
  void onMoveLeft();
  void onMoveRight();
  void onJump();
  void onSlide();
  void togglePause();

  void addObstacle(int lane, float z, ObstacleKind kind);
  void addBoost(int lane, float z);

  bool isDead() const { return dead_; }
  bool isPaused() const { return paused_; }
  bool isSliding() const { return sliding_; }
  bool boostActive() const { return boostTimer_ > 0.0f; }
  float runnerX() const { return x_; }
  float runnerY() const { return y_; }
  float runnerZ() const { return z_; }
  float speed() const { return speed_; }
  int coinsCollected() const { return coinsCollected_; }
  int boostsCollected() const { return boostsCollected_; }
  int slidesDone() const { return slidesDone_; }
  int score() const;
  const std::vector<Obstacle>& obstacles() const { return obstacles_; }
  const std::vector<Coin>& coins() const { return coins_; }
  const std::vector<Boost>& boosts() const { return boosts_; }

  Vec3 cameraEye() const;
  Vec3 cameraTarget() const;

private:
  uint32_t nextRand();
  float randRange(float a, float b);
  int randInt(int n);
  void spawnAhead();
  void spawnPattern(float z);
  void addCoinRow(int lane, float z);
  void collide();
  void cull();

  uint32_t seed_;
  uint32_t rng_ = 0;
  int lane_ = 1;
  float x_ = 0.0f, y_ = 0.0f, vy_ = 0.0f, z_ = 0.0f;
  float speed_ = 0.0f, nextSpawnZ_ = 0.0f;
  float slideTimer_ = 0.0f, boostTimer_ = 0.0f;
  bool onGround_ = true, dead_ = false, paused_ = false, sliding_ = false;
  int coinsCollected_ = 0, boostsCollected_ = 0, slidesDone_ = 0;
  std::vector<Obstacle> obstacles_;
  std::vector<Coin> coins_;
  std::vector<Boost> boosts_;
};

}  // namespace urfa
