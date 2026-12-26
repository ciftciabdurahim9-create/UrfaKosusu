#include "GameLogic.h"
#include <algorithm>
#include <cmath>

namespace urfa {
namespace {
constexpr float kLaneWidth = 2.2f;
constexpr float kSpeedStart = 12.0f;
constexpr float kSpeedMax = 26.0f;
constexpr float kSpeedGainPerSec = 0.35f;
constexpr float kLaneSwitchSpeed = 14.0f;
constexpr float kJumpVelocity = 8.5f;
constexpr float kGravity = 24.0f;
constexpr float kHurdleHeight = 0.8f;
// Dt en fazla 0.05 s olduğu için adım ~1.3 birim; çarpışma bandı bunu kapsar.
constexpr float kHitZ = 0.9f;
constexpr float kHitX = kLaneWidth * 0.5f;
constexpr float kSpawnAhead = 110.0f;
constexpr float kSpawnGapMin = 12.0f;
constexpr float kSpawnGapMax = 22.0f;
constexpr float kCullBehind = 8.0f;
constexpr float kFirstSpawnZ = 30.0f;
constexpr float kSwipeMinPx = 40.0f;
constexpr float kMaxDt = 0.05f;
constexpr float kSlideTime = 0.6f;
constexpr float kBoostTime = 5.0f;
constexpr float kBoostMul = 1.45f;
constexpr float kBoostChance = 0.12f;
constexpr int kCoinPoints = 5;
constexpr uint32_t kDefaultSeed = 12345u;
}  // namespace

float GameLogic::laneX(int lane) { return static_cast<float>(1 - lane) * kLaneWidth; }

GameLogic::GameLogic(uint32_t seed) : seed_(seed ? seed : kDefaultSeed) { reset(); }

void GameLogic::reset() {
  rng_ = seed_;
  lane_ = 1;
  x_ = laneX(1);
  y_ = 0.0f;
  vy_ = 0.0f;
  z_ = 0.0f;
  speed_ = kSpeedStart;
  onGround_ = true;
  dead_ = false;
  paused_ = false;
  sliding_ = false;
  slideTimer_ = 0.0f;
  boostTimer_ = 0.0f;
  coinsCollected_ = 0;
  boostsCollected_ = 0;
  slidesDone_ = 0;
  nextSpawnZ_ = kFirstSpawnZ;
  obstacles_.clear();
  coins_.clear();
  boosts_.clear();
}

void GameLogic::update(float dt) {
  dt = std::clamp(dt, 0.0f, kMaxDt);
  if (dead_ || paused_) return;

  speed_ = std::min(kSpeedMax, speed_ + kSpeedGainPerSec * dt);
  const float mul = boostTimer_ > 0.0f ? kBoostMul : 1.0f;
  z_ += speed_ * mul * dt;
  boostTimer_ = std::max(0.0f, boostTimer_ - dt);

  if (sliding_) {
    slideTimer_ -= dt;
    if (slideTimer_ <= 0.0f) {
      slideTimer_ = 0.0f;
      sliding_ = false;
    }
  }

  const float step = kLaneSwitchSpeed * dt;
  x_ += std::clamp(laneX(lane_) - x_, -step, step);

  if (!onGround_) {
    vy_ -= kGravity * dt;
    y_ += vy_ * dt;
    if (y_ <= 0.0f) {
      y_ = 0.0f;
      vy_ = 0.0f;
      onGround_ = true;
    }
  }

  spawnAhead();
  collide();
  cull();
}

void GameLogic::onSwipe(float dx, float dy) {
  if (std::fabs(dx) < kSwipeMinPx && std::fabs(dy) < kSwipeMinPx) return;
  if (std::fabs(dy) > std::fabs(dx)) {
    if (dy < 0.0f) onJump();
    else onSlide();
  } else if (dx < 0.0f) {
    onMoveLeft();
  } else {
    onMoveRight();
  }
}

void GameLogic::onMoveLeft() {
  if (!dead_ && !paused_ && lane_ > 0) --lane_;
}

void GameLogic::onMoveRight() {
  if (!dead_ && !paused_ && lane_ < kLanes - 1) ++lane_;
}

void GameLogic::onJump() {
  if (dead_ || paused_ || !onGround_) return;
  onGround_ = false;
  vy_ = kJumpVelocity;
  sliding_ = false;  // zıplama kaymayı iptal eder
  slideTimer_ = 0.0f;
}

void GameLogic::onSlide() {
  if (dead_ || paused_ || !onGround_ || sliding_) return;
  sliding_ = true;
  slideTimer_ = kSlideTime;
  ++slidesDone_;
}

void GameLogic::togglePause() {
  if (!dead_) paused_ = !paused_;
}

void GameLogic::addObstacle(int lane, float z, ObstacleKind kind) {
  obstacles_.push_back({lane, z, kind});
}

void GameLogic::addBoost(int lane, float z) { boosts_.push_back({lane, z, false}); }

int GameLogic::score() const {
  return static_cast<int>(z_) + coinsCollected_ * kCoinPoints;
}

Vec3 GameLogic::cameraEye() const { return {x_ * 0.6f, 3.4f + y_ * 0.4f, z_ - 6.5f}; }

Vec3 GameLogic::cameraTarget() const { return {x_ * 0.6f, 1.3f, z_ + 6.0f}; }

uint32_t GameLogic::nextRand() {
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

float GameLogic::randRange(float a, float b) {
  return a + (b - a) * (static_cast<float>(nextRand()) / 4294967295.0f);
}

int GameLogic::randInt(int n) { return static_cast<int>(nextRand() % static_cast<uint32_t>(n)); }

void GameLogic::spawnAhead() {
  while (nextSpawnZ_ < z_ + kSpawnAhead) {
    spawnPattern(nextSpawnZ_);
    nextSpawnZ_ += randRange(kSpawnGapMin, kSpawnGapMax);
  }
}

void GameLogic::spawnPattern(float z) {
  const int a = randInt(kLanes);
  const int b = (a + 1) % kLanes;
  const int c = (a + 2) % kLanes;
  const float r = randRange(0.0f, 1.0f);
  if (r < 0.35f) {
    addObstacle(a, z, ObstacleKind::Block);
    addCoinRow(randInt(2) == 0 ? b : c, z + 4.0f);
  } else if (r < 0.65f) {
    addObstacle(a, z, ObstacleKind::Hurdle);
    addCoinRow(b, z + 4.0f);
  } else if (r < 0.85f) {
    addObstacle(a, z, ObstacleKind::Block);
    addObstacle(b, z, ObstacleKind::Block);
    addCoinRow(c, z + 4.0f);
  } else if (r < 0.93f) {
    addObstacle(a, z, ObstacleKind::Overhead);
    addCoinRow(randInt(2) == 0 ? b : c, z + 4.0f);
  } else {
    addCoinRow(a, z);
  }
  if (randRange(0.0f, 1.0f) < kBoostChance)
    boosts_.push_back({randInt(kLanes), z + 9.0f, false});
}

void GameLogic::addCoinRow(int lane, float z) {
  for (int i = 0; i < 5; ++i) coins_.push_back({lane, z + static_cast<float>(i) * 2.0f, false});
}

void GameLogic::collide() {
  for (auto& c : coins_) {
    if (c.taken) continue;
    if (std::fabs(c.z - z_) < kHitZ && std::fabs(x_ - laneX(c.lane)) < kHitX) {
      c.taken = true;
      ++coinsCollected_;
    }
  }
  for (auto& b : boosts_) {
    if (b.taken) continue;
    if (std::fabs(b.z - z_) < kHitZ && std::fabs(x_ - laneX(b.lane)) < kHitX) {
      b.taken = true;
      ++boostsCollected_;
      boostTimer_ = kBoostTime;
    }
  }
  for (const auto& o : obstacles_) {
    if (std::fabs(o.z - z_) >= kHitZ) continue;
    if (std::fabs(x_ - laneX(o.lane)) >= kHitX) continue;
    bool hit = false;
    switch (o.kind) {
      case ObstacleKind::Block: hit = true; break;
      case ObstacleKind::Hurdle: hit = y_ < kHurdleHeight; break;
      case ObstacleKind::Overhead: hit = !sliding_; break;
    }
    if (hit) {
      dead_ = true;
      return;
    }
  }
}

void GameLogic::cull() {
  const float limit = z_ - kCullBehind;
  obstacles_.erase(std::remove_if(obstacles_.begin(), obstacles_.end(),
                                  [limit](const Obstacle& o) { return o.z < limit; }),
                   obstacles_.end());
  coins_.erase(std::remove_if(coins_.begin(), coins_.end(),
                              [limit](const Coin& c) { return c.taken || c.z < limit; }),
               coins_.end());
  boosts_.erase(std::remove_if(boosts_.begin(), boosts_.end(),
                               [limit](const Boost& b) { return b.taken || b.z < limit; }),
                boosts_.end());
}

}  // namespace urfa
