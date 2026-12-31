#include "GameLogic.h"
#include <algorithm>
#include <cmath>

namespace urfa {
namespace {
constexpr float kLaneWidth = 2.2f;
constexpr float kSpeedStart = 12.0f;
constexpr float kSpeedMax = 26.0f;
constexpr float kHurdleHeight = 0.8f;
// Dt en fazla 0.05 s olduğu için adım ~1.3 birim; çarpışma bandı bunu kapsar.
constexpr float kHitZ = 0.9f;
constexpr float kHitX = 0.98f;
constexpr float kSpawnAhead = 110.0f;
constexpr float kSpawnGapMin = 12.0f;
constexpr float kCullBehind = 8.0f;
constexpr float kFirstSpawnZ = 30.0f;
constexpr float kSwipeMinPx = 40.0f;
constexpr float kMaxDt = 0.05f;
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

GameLogic::GameLogic(uint32_t seed, MovementConfig config) : config_(config), seed_(seed ? seed : kDefaultSeed) {
  config_.laneTime = std::clamp(config_.laneTime, 0.12f, 0.22f);
  config_.jumpHeight = std::clamp(config_.jumpHeight, 1.25f, 1.9f);
  config_.jumpTime = std::clamp(config_.jumpTime, 0.72f, 0.85f);
  config_.slideTime = std::clamp(config_.slideTime, 0.55f, 0.75f);
  reset();
}

float GameLogic::minimumRowGap(float speedBound) {
  return 1.8f + std::clamp(speedBound, 0.0f, kMaxEffectiveSpeed) * (0.32f + 2.0f * 0.22f + 0.10f);
}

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
  effectiveSpeed_ = speed_;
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
  slidesDone_ = jumpsDone_ = 0;
  poolMeters_ = castleMeters_ = 0.0f;
  shieldTimer_ = 0.0f; armor_ = startsWithArmor_; lastFishChunk_ = -1; relicMask_ = 0u; relics_.clear();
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
  relics_.clear();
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

  const float previousX = x_, previousZ = z_;
  speed_ = kSpeedStart + (kSpeedMax-kSpeedStart) * (1.0f - std::exp(-std::max(0.0f,z_)/450.0f));
  const float mul = (boostTimer_ > 0.0f ? kBoostMul : 1.0f) * (1.0f - kWaterSlow * waterLevel_) *
                    (strokeTimer_ > 0.0f ? kStrokeMul : 1.0f) * speedMul_ *
                    (1.0f + (swimMul_ - 1.0f) * waterLevel_);
  effectiveSpeed_ = std::min(kMaxEffectiveSpeed, speed_ * mul);
  z_ += effectiveSpeed_ * dt;
  const Region here = regionOf(chunkAt(previousZ));
  if (here == Region::Balikligol) poolMeters_ += z_ - previousZ;
  if (here == Region::Kale) castleMeters_ += z_ - previousZ;
  shieldTimer_ = std::max(0.0f, shieldTimer_ - dt);
  // Balıklar yalnızca dekor: kıyıya yakın koşarken bölgesel bonus.
  const int ch = chunkAt(z_);
  if (here == Region::Balikligol && ch % 2 == 1 && ch != lastFishChunk_ && x_ < -1.5f && z_ - ch*kChunkLen > 5.0f) {
    shieldTimer_ = 3.0f; lastFishChunk_ = ch;
  }
  boostTimer_ = std::max(0.0f, boostTimer_ - dt);

  if (sliding_) {
    slideTimer_ -= dt;
    if (slideTimer_ <= 0.0f) {
      slideTimer_ = 0.0f;
      sliding_ = false;
    }
  }

  const float step = kLaneWidth / config_.laneTime * dt;
  x_ += std::clamp(laneX(lane_) - x_, -step, step);

  // Dikey hareket: havada yerçekimi, yerde destek yüksekliğine yaklaşma
  if (!onGround_) {
    const float gravity = 8.0f * config_.jumpHeight * jumpMul_ / (config_.jumpTime * config_.jumpTime);
    y_ += vy_ * dt - 0.5f * gravity * dt * dt;
    vy_ -= gravity * dt;
  }
  const float sup = supportAt(z_);
  // Çatıya girişte otomatik yükselme: önceki zıplama oyuncuyu platformun altında bırakmaz.
  if (zoneAt(previousZ) != ZoneKind::Roof && zoneAt(z_) == ZoneKind::Roof && sup == kRoofHeight) {
    y_ = sup; vy_ = 0.0f; onGround_ = true;
  }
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
  collide(previousX, previousZ);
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

void GameLogic::setRunnerModifiers(float speedMul, float coinMul, float jumpMul, float swimMul, bool armor, float boostDurationMul) {
  speedMul_ = std::clamp(speedMul, 0.5f, 1.5f);
  coinMul_ = std::clamp(coinMul, 0.5f, 2.0f);
  jumpMul_ = std::clamp(jumpMul, 1.0f, 1.2f);
  swimMul_ = std::clamp(swimMul, 1.0f, 1.2f);
  boostDurationMul_ = std::clamp(boostDurationMul, 1.0f, 1.5f);
  startsWithArmor_ = armor_ = armor;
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
  vy_ = 4.0f * config_.jumpHeight * jumpMul_ / config_.jumpTime;
  ++jumpsDone_;
  sliding_ = false;  // zıplama kaymayı iptal eder
  slideTimer_ = 0.0f;
}

void GameLogic::onSlide() {
  if (dead_ || paused_ || !onGround_ || sliding_ || waterLevel_ > 0.05f) return;
  sliding_ = true;
  slideTimer_ = config_.slideTime;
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
    if (zoneAt(z - 3.0f) == k && zoneAt(z + (k == ZoneKind::Ground ? 10.0f : 8.0f)) == k) {
      spawnRegion_ = regionOf(chunkAt(z));
      if (k == ZoneKind::Ground) spawnPattern(z);
      else if (k == ZoneKind::Swim) spawnSwimPattern(z);
      else spawnRoofCoins(z);
    }
    nextSpawnZ_ += minimumRowGap(kMaxEffectiveSpeed) + randRange(0.2f, 5.0f);
  }
}

void GameLogic::spawnPattern(float z) {
  const int a = randInt(kLanes);
  const int b = (a + 1) % kLanes;
  const int c = (a + 2) % kLanes;
  const float r = randRange(0.0f, 1.0f);
  int safe = c;
  if (r < 0.28f) addObstacle(a, z, ObstacleKind::Block);
  else if (r < 0.53f) addObstacle(a, z, ObstacleKind::Hurdle);
  else if (r < 0.75f) addObstacle(a, z, ObstacleKind::Overhead);
  else if (r < 0.95f && z > 70.0f) {
    addObstacle(a, z, ObstacleKind::Block);
    addObstacle(b, z, ObstacleKind::Block);
  } else safe = a;
  addCoinRow(safe, z + 3.0f);
  if (randRange(0.0f, 1.0f) < kBoostChance)
    boosts_.push_back({safe, z + 8.0f, false});
  if (spawnRegion_ == Region::Gobeklitepe) {
    unsigned bit = 1u << (static_cast<unsigned>(chunkAt(z)) % 6u);
    if (!(ownedRelics_ & bit) && !(relicMask_ & bit))
      relics_.push_back({safe, z + 3.0f, bit, false});
  }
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
  // Yüzme engellerinin arasındaki güvenli şeride ödül veren altın dizisi yeterli.

}

// Çatı: engel yok; boşlukların üstünde altın dizileri (adil ödül).
void GameLogic::spawnRoofCoins(float z) { addCoinRow(1, z + 3.0f); }

void GameLogic::addCoinRow(int lane, float z) {
  for (int i = 0; i < 5; ++i) coins_.push_back({lane, z + static_cast<float>(i) * 2.0f, false});
}

bool GameLogic::consumeShield() {
  if (shieldTimer_ > 0.0f) return true;
  if (armor_) { armor_ = false; shieldTimer_ = 0.7f; return true; }
  return false;
}

void GameLogic::collide(float previousX, float previousZ) {
  const auto touches = [&](int lane, float z, float radiusX, float radiusZ) {
    // Segment closest approach; works even during frame drops.
    if (z_ < z - radiusZ || previousZ > z + radiusZ) return false;
    const float u = z_ > previousZ ? std::clamp((z-previousZ)/(z_-previousZ), 0.0f, 1.0f) : 1.0f;
    const float x = previousX + (x_-previousX)*u;
    return std::fabs(x - laneX(lane)) < radiusX;
  };
  for (auto& c : coins_) {
    if (!c.taken && touches(c.lane, c.z, kHitX, kHitZ)) { c.taken = true; ++coinsCollected_; }
  }
  for (auto& b : boosts_) {
    if (!b.taken && touches(b.lane, b.z, kHitX, kHitZ)) {
      b.taken = true; ++boostsCollected_; boostTimer_ = kBoostTime * boostDurationMul_;
    }
  }
  for (auto& r : relics_) {
    if (!r.taken && touches(r.lane, r.z, kHitX, kHitZ)) { r.taken = true; relicMask_ |= r.bit; }
  }
  const float sup = supportAt(z_);
  const float rel = sup > kNoFloor * 0.5f ? y_ - sup : y_;
  for (auto& o : obstacles_) {
    const float radiusZ = o.kind == ObstacleKind::Block ? 0.82f : 0.55f;
    if (!touches(o.lane, o.z, kHitX, radiusZ)) continue;
    const bool hit = o.kind == ObstacleKind::Block ||
                     (o.kind == ObstacleKind::Hurdle && rel < kHurdleHeight) ||
                     (o.kind == ObstacleKind::Overhead && !sliding_);
    if (hit && !consumeShield()) { dead_ = true; return; }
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
  relics_.erase(std::remove_if(relics_.begin(), relics_.end(), [limit](const Relic& r) { return r.taken || r.z < limit; }), relics_.end());
  const float zlimit = z_ - kZoneCullBehind;
  zones_.erase(std::remove_if(zones_.begin(), zones_.end(),
                              [zlimit](const Zone& zn) { return zn.z1 < zlimit; }),
               zones_.end());
  gaps_.erase(std::remove_if(gaps_.begin(), gaps_.end(),
                             [zlimit](const Gap& g) { return g.z1 < zlimit; }),
              gaps_.end());
}

}  // namespace urfa
