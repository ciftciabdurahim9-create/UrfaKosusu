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
constexpr float kWaterRate = 2.0f;     // su seviyesi değişim hızı (1/sn): ~0.5 sn geçiş
constexpr float kWaterSlow = 0.25f;    // yüzerken hız kaybı
constexpr float kWaterSink = 0.5f;     // tam suda gövdenin batma miktarı
constexpr float kStrokeTime = 0.4f;
constexpr float kStrokeMul = 1.25f;
constexpr float kClimbRate = 12.0f;    // zemin/çatı yüksekliğine yumuşak yaklaşma (birim/sn)
constexpr float kLedge = 0.6f;         // çatı kenarından tutunma toleransı
constexpr float kFallDeath = -6.0f;
constexpr float kZoneCullBehind = 40.0f;
constexpr int kCoinPoints = 5;
constexpr uint32_t kDefaultSeed = 12345u;

}  // namespace

float GameLogic::laneX(int lane) { return static_cast<float>(1 - lane) * kLaneWidth; }

GameLogic::GameLogic(uint32_t seed) : seed_(seed ? seed : kDefaultSeed) { reset(); }

void GameLogic::reset() {
  rng_ = seed_;
  lane_ = 1;
  zonesChunk_ = 0;
  spawnRegion_ = Region::Balikligol;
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
  strokeTimer_ = 0.0f;
  waterLevel_ = 0.0f;
  coinsCollected_ = 0;
  boostsCollected_ = 0;
  slidesDone_ = 0;
  nextSpawnZ_ = kFirstSpawnZ;
  obstacles_.clear();
  coins_.clear();
  boosts_.clear();
  zones_.clear();
  gaps_.clear();
}

void GameLogic::teleport(float z) {
  z_ = z;
  ensureZones();  // destek hesabından önce bölgeler hazır olmalı
  zonesChunk_ = std::max(zonesChunk_, 0);
  obstacles_.clear();
  coins_.clear();
  boosts_.clear();
  nextSpawnZ_ = z + kSpawnGapMin;
  const float s = supportAt(z);
  waterLevel_ = 0.0f;  // su geçişi update() içinde yumuşatılır
  if (s > kNoFloor * 0.5f) {
    onGround_ = true;
    vy_ = 0.0f;
    y_ = s;
  } else {
    onGround_ = false;
    vy_ = 0.0f;
  }
}

// Parkur bölgelerini parça (chunk) sırasıyla üretir. Yalnızca rng'ye bağlı değildir;
// böylece aynı chunk her zaman aynı bölgeyi verir.
void GameLogic::ensureZones() {
  const int last = chunkAt(z_ + kSpawnAhead) + 1;
  while (zonesChunk_ <= last) {
    const int c = zonesChunk_++;
    const float z0 = static_cast<float>(c) * kChunkLen;
    const float z1 = z0 + kChunkLen;
    const Region r = regionOf(c);
    if (r == Region::Balikligol && c % 2 == 1) {
      zones_.push_back({z0, z1, ZoneKind::Swim});
    } else if (isRoofChunk(c)) {
      zones_.push_back({z0, z1, ZoneKind::Roof});
      for (const auto& rg : roofGapsOf(c)) gaps_.push_back({rg.z0, rg.z1});
    }
  }
}

ZoneKind GameLogic::zoneAt(float z) const {
  for (const auto& zn : zones_)
    if (z >= zn.z0 && z < zn.z1) return zn.kind;
  return ZoneKind::Ground;
}

float GameLogic::supportAt(float z) const {
  if (zoneAt(z) != ZoneKind::Roof) return 0.0f;
  for (const auto& g : gaps_)
    if (z >= g.z0 && z < g.z1) return kNoFloor;
  return kRoofHeight;
}

void GameLogic::update(float dt) {
  dt = std::clamp(dt, 0.0f, kMaxDt);
  if (dead_ || paused_) return;
  ensureZones();

  // Su seviyesi: bölgeye göre yumuşakça değişir (ani geçiş yok)
  const float waterTarget = zoneAt(z_) == ZoneKind::Swim ? 1.0f : 0.0f;
  const float wstep = kWaterRate * dt;
  waterLevel_ += std::clamp(waterTarget - waterLevel_, -wstep, wstep);
  strokeTimer_ = std::max(0.0f, strokeTimer_ - dt);

  speed_ = std::min(kSpeedMax, speed_ + kSpeedGainPerSec * dt);
  const float mul = (boostTimer_ > 0.0f ? kBoostMul : 1.0f) * (1.0f - kWaterSlow * waterLevel_) *
                    (strokeTimer_ > 0.0f ? kStrokeMul : 1.0f) * speedMul_;
  const float previousZ = z_;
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

  // Dikey hareket: havada yerçekimi, yerde destek yüksekliğine yaklaşma
  if (!onGround_) {
    vy_ -= kGravity * dt;
    y_ += vy_ * dt;
  }
  const float sup = supportAt(z_);
  const bool hasFloor = sup > kNoFloor * 0.5f;
  if (!onGround_) {
    if (hasFloor && vy_ <= 0.0f && y_ <= sup && y_ >= sup - kLedge) {
      y_ = sup;  // kenara tutunma / iniş
      vy_ = 0.0f;
      onGround_ = true;
    } else if (hasFloor && vy_ <= 0.0f && y_ < sup - kLedge) {
      dead_ = true;  // duvara çarpma: destek çok aşağıda
    } else if (y_ < kFallDeath) {
      dead_ = true;  // boşluğa düşme
    }
  } else {
    if (!hasFloor) {
      onGround_ = false;  // boşluk: düşmeye başla
      vy_ = 0.0f;
      sliding_ = false;
    } else {
      const float goal = sup - kWaterSink * waterLevel_;
      const float s = kClimbRate * dt;
      y_ += std::clamp(goal - y_, -s, s);
    }
  }

  spawnAhead();
  collide(previousZ);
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

void GameLogic::setRunnerModifiers(float speedMul, float coinMul) {
  speedMul_ = std::clamp(speedMul, 0.5f, 1.5f);
  coinMul_ = std::clamp(coinMul, 0.5f, 2.0f);
}

int GameLogic::goldEarned() const {
  return static_cast<int>(std::lround(static_cast<float>(coinsCollected_) * coinMul_));
}

void GameLogic::onMoveLeft() {
  if (!dead_ && !paused_ && lane_ > 0) --lane_;
}

void GameLogic::onMoveRight() {
  if (!dead_ && !paused_ && lane_ < kLanes - 1) ++lane_;
}

void GameLogic::onJump() {
  if (dead_ || paused_) return;
  if (inWater()) {  // yüzmede yukarı kaydırma kulaç atar; zıplama olmaz
    onStroke();
    return;
  }
  if (!onGround_ || waterLevel_ > 0.05f) return;
  onGround_ = false;
  vy_ = kJumpVelocity;
  sliding_ = false;  // zıplama kaymayı iptal eder
  slideTimer_ = 0.0f;
}

void GameLogic::onSlide() {
  if (dead_ || paused_ || !onGround_ || sliding_ || waterLevel_ > 0.05f) return;
  sliding_ = true;
  slideTimer_ = kSlideTime;
  ++slidesDone_;
}

void GameLogic::onStroke() {
  if (dead_ || paused_ || !inWater()) return;
  strokeTimer_ = kStrokeTime;
}

void GameLogic::togglePause() {
  if (!dead_) paused_ = !paused_;
}

void GameLogic::addObstacle(int lane, float z, ObstacleKind kind) {
  obstacles_.push_back({lane, z, kind, spawnRegion_});
}

void GameLogic::addBoost(int lane, float z) { boosts_.push_back({lane, z, false}); }

int GameLogic::score() const {
  return static_cast<int>(z_) + coinsCollected_ * kCoinPoints;
}

Vec3 GameLogic::cameraEye() const { return {x_ * 0.6f, 3.4f + y_ * 0.4f, z_ - 6.5f}; }

Vec3 GameLogic::cameraTarget() const { return {x_ * 0.6f, 1.3f + y_ * 0.3f, z_ + 6.0f}; }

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
    const float z = nextSpawnZ_;
    const ZoneKind k = zoneAt(z);
    // Bölge sınırına taşan desen üretilmez (adil geçiş)
    if (zoneAt(z + 8.0f) == k) {
      spawnRegion_ = regionOf(chunkAt(z));
      if (k == ZoneKind::Ground) spawnPattern(z);
      else if (k == ZoneKind::Swim) spawnSwimPattern(z);
      else spawnRoofCoins(z);
    }
    // Reserve time for two lane changes even with the fastest runner and boost.
    const float maxTravelSpeed = kSpeedMax * kBoostMul * 1.5f;
    const float safeGap = maxTravelSpeed * (2.0f * kLaneWidth / kLaneSwitchSpeed + 0.25f) + 2.0f * kHitZ;
    nextSpawnZ_ += randRange(std::max(kSpawnGapMin, safeGap), std::max(kSpawnGapMax, safeGap + 8.0f));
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

// Yüzme: yüzen tahta/iskele engelleri; her desende en az bir şerit boş kalır.
void GameLogic::spawnSwimPattern(float z) {
  const int a = randInt(kLanes);
  const int b = (a + 1) % kLanes;
  const int c = (a + 2) % kLanes;
  const float r = randRange(0.0f, 1.0f);
  if (r < 0.5f) {
    addObstacle(a, z, ObstacleKind::Block);
    addCoinRow(b, z + 4.0f);
  } else if (r < 0.8f) {
    addObstacle(a, z, ObstacleKind::Block);
    addObstacle(b, z, ObstacleKind::Block);
    addCoinRow(c, z + 4.0f);
  } else {
    addCoinRow(a, z);
  }
  if (randRange(0.0f, 1.0f) < kBoostChance)
    boosts_.push_back({randInt(kLanes), z + 9.0f, false});
}

// Çatı: engel yok; boşlukların üstünde altın dizileri (adil ödül).
void GameLogic::spawnRoofCoins(float z) { addCoinRow(1, z + 3.0f); }

void GameLogic::addCoinRow(int lane, float z) {
  for (int i = 0; i < 5; ++i) coins_.push_back({lane, z + static_cast<float>(i) * 2.0f, false});
}

void GameLogic::collide(float previousZ) {
  // Sweep the longitudinal interval so fast runners cannot skip hit bands.
  const auto overlapsZ = [this, previousZ](float objectZ) {
    return objectZ > previousZ - kHitZ && objectZ < z_ + kHitZ;
  };
  for (auto& c : coins_) {
    if (c.taken) continue;
    if (overlapsZ(c.z) && std::fabs(x_ - laneX(c.lane)) < kHitX) {
      c.taken = true;
      ++coinsCollected_;
    }
  }
  for (auto& b : boosts_) {
    if (b.taken) continue;
    if (overlapsZ(b.z) && std::fabs(x_ - laneX(b.lane)) < kHitX) {
      b.taken = true;
      ++boostsCollected_;
      boostTimer_ = kBoostTime;
    }
  }
  const float sup = supportAt(z_);
  const float rel = (sup > kNoFloor * 0.5f) ? y_ - sup : y_;  // destekten yükseklik
  for (const auto& o : obstacles_) {
    if (!overlapsZ(o.z)) continue;
    if (std::fabs(x_ - laneX(o.lane)) >= kHitX) continue;
    bool hit = false;
    switch (o.kind) {
      case ObstacleKind::Block: hit = true; break;
      case ObstacleKind::Hurdle: hit = rel < kHurdleHeight; break;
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
  const float zlimit = z_ - kZoneCullBehind;
  zones_.erase(std::remove_if(zones_.begin(), zones_.end(),
                              [zlimit](const Zone& zn) { return zn.z1 < zlimit; }),
               zones_.end());
  gaps_.erase(std::remove_if(gaps_.begin(), gaps_.end(),
                             [zlimit](const Gap& g) { return g.z1 < zlimit; }),
              gaps_.end());
}

}  // namespace urfa
