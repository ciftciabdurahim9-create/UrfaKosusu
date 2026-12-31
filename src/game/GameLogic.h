#pragma once
#include <cstdint>
#include <vector>
#include "Math.h"
#include "../world/UrfaWorld.h"

namespace urfa {

enum class ObstacleKind : unsigned char {
  Block,     // tam boy: şerit değiştirilir (yüzme bölgesinde yüzen tahta/iskele)
  Hurdle,    // alçak: zıplanır
  Overhead,  // üst engel: altından kayılır
};

struct Obstacle {
  int lane;
  float z;
  ObstacleKind kind;
  Region region = Region::Balikligol;  // görsel tema için
};

struct Relic { int lane; float z; unsigned bit; bool taken; };

struct MovementConfig {
  float laneTime = 0.18f;
  float jumpHeight = 1.50f;
  float jumpTime = 0.76f;
  float slideTime = 0.65f;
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

// Parkur bölgeleri: koşu (zemin), yüzme (Balıklıgöl havuzu), çatı (ev damları).
enum class ZoneKind : unsigned char { Ground, Swim, Roof };
struct Zone {
  float z0, z1;
  ZoneKind kind;
};
// Çatıdaki boşluk: zıplanmadan geçilemez.
struct Gap {
  float z0, z1;
};

constexpr float kRoofHeight = kRoofTop;  // çatı yüzeyinin yüksekliği (UrfaWorld ile aynı)
constexpr float kNoFloor = -1.0e9f;  // boşlukta destek yok

// SDL'den bağımsız oyun mantığı. Koordinatlar: +Z ileri, +Y yukarı.
// Şerit 0 ekranın solunda, şerit 2 sağındadır.
class GameLogic {
public:
  static constexpr int kLanes = 3;
  static float laneX(int lane);

  explicit GameLogic(uint32_t seed = 12345u, MovementConfig config = {});
  static constexpr float kMaxEffectiveSpeed = 32.0f;
  static float minimumRowGap(float speedBound);

  void reset();
  void update(float dt);

  // Piksel cinsinden kaydırma: yukarı zıplama/kulaç, aşağı kayma, yatay şerit.
  void onSwipe(float dx, float dy);
  void onMoveLeft();
  void onMoveRight();
  void onJump();    // yerde: zıplama; suda: kulaç
  void onSlide();   // suda etkisiz
  void onStroke();  // yalnızca suda: kısa ileri atılım
  void togglePause();

  void addObstacle(int lane, float z, ObstacleKind kind);
  void addBoost(int lane, float z);

  // Hata ayıklama ve testler için: konumu z'ye taşır, parkuru yeniden kurar.
  // Engel, altın ve çiğ köfteleri temizler.
  void teleport(float z);

  bool isDead() const { return dead_; }
  bool isPaused() const { return paused_; }
  bool isSliding() const { return sliding_; }
  bool airborne() const { return !onGround_; }
  bool boostActive() const { return boostTimer_ > 0.0f; }
  bool inWater() const { return waterLevel_ > 0.5f; }
  float waterLevel() const { return waterLevel_; }
  ZoneKind zoneAt(float z) const;
  ZoneKind currentZone() const { return zoneAt(z_); }
  // z konumundaki destek yüksekliği (boşlukta kNoFloor)
  float supportAt(float z) const;

  float runnerX() const { return x_; }
  float runnerY() const { return y_; }
  float runnerZ() const { return z_; }
  float speed() const { return speed_; }
  float effectiveSpeed() const { return effectiveSpeed_; }
  float shieldTime() const { return shieldTimer_; }
  bool shieldActive() const { return shieldTimer_ > 0.0f || armor_; }
  bool armorActive() const { return armor_; }
  float boostTime() const { return boostTimer_; }
  float strokeTime() const { return strokeTimer_; }
  int jumpsDone() const { return jumpsDone_; }
  int poolMeters() const { return static_cast<int>(poolMeters_); }
  int castleMeters() const { return static_cast<int>(castleMeters_); }
  unsigned relicMask() const { return relicMask_; }
  const std::vector<Relic>& relics() const { return relics_; }
  void setOwnedRelics(unsigned mask) { ownedRelics_ = mask & 63u; }
  int coinsCollected() const { return coinsCollected_; }
  // Seçilen koşucunun etkisi: hız çarpanı ve altın kazanç çarpanı (yeniden başlatmada korunur).
  void setRunnerModifiers(float speedMul, float coinMul, float jumpMul = 1.0f, float swimMul = 1.0f, bool armor = false, float boostDurationMul = 1.0f);
  int goldEarned() const;  // toplanan altın * kazanç çarpanı
  int boostsCollected() const { return boostsCollected_; }
  int slidesDone() const { return slidesDone_; }
  int score() const;
  const std::vector<Obstacle>& obstacles() const { return obstacles_; }
  const std::vector<Coin>& coins() const { return coins_; }
  const std::vector<Boost>& boosts() const { return boosts_; }
  const std::vector<Zone>& zones() const { return zones_; }
  const std::vector<Gap>& gaps() const { return gaps_; }

  Vec3 cameraEye() const;
  Vec3 cameraTarget() const;

private:
  uint32_t nextRand();
  float randRange(float a, float b);
  int randInt(int n);
  void ensureZones();
  void spawnAhead();
  void spawnPattern(float z);
  void spawnSwimPattern(float z);
  void spawnRoofCoins(float z);
  void addCoinRow(int lane, float z);
  void collide(float previousX, float previousZ);
  bool consumeShield();
  void cull();

  MovementConfig config_;
  uint32_t seed_;
  uint32_t rng_ = 0;
  int lane_ = 1;
  int zonesChunk_ = 0;  // bir sonraki üretilecek parça
  Region spawnRegion_ = Region::Balikligol;
  float x_ = 0.0f, y_ = 0.0f, vy_ = 0.0f, z_ = 0.0f;
  float speed_ = 0.0f, effectiveSpeed_ = 0.0f, nextSpawnZ_ = 0.0f;
  float slideTimer_ = 0.0f, boostTimer_ = 0.0f, strokeTimer_ = 0.0f;
  float waterLevel_ = 0.0f;
  bool onGround_ = true, dead_ = false, paused_ = false, sliding_ = false;
  int coinsCollected_ = 0, boostsCollected_ = 0, slidesDone_ = 0;
  float speedMul_ = 1.0f, coinMul_ = 1.0f, jumpMul_ = 1.0f, swimMul_ = 1.0f, boostDurationMul_ = 1.0f;
  float shieldTimer_ = 0.0f, poolMeters_ = 0.0f, castleMeters_ = 0.0f;
  int lastFishChunk_ = -1, jumpsDone_ = 0;
  bool armor_ = false, startsWithArmor_ = false;
  unsigned relicMask_ = 0u, ownedRelics_ = 0u;
  std::vector<Relic> relics_;
  std::vector<Obstacle> obstacles_;
  std::vector<Coin> coins_;
  std::vector<Boost> boosts_;
  std::vector<Zone> zones_;
  std::vector<Gap> gaps_;
};

}  // namespace urfa
