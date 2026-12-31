#pragma once
#include <string>
#include <vector>

namespace urfa {

enum class Quality : unsigned char { Low = 0, Medium = 1, High = 2 };

struct Mission {
  std::string id;
  int target;
  int progress;
  int reward;  // altın ödülü
  bool claimed;
};

struct SaveData {
  int highScore = 0;
  int gold = 0;
  int isot = 0;
  int runs = 0;
  int totalGold = 0, longestDistance = 0, dailyDay = 0;
  int musicVolume = 70, effectsVolume = 85;
  unsigned relicMask = 0u;
  unsigned ownedOutfits = 1u;
  int selectedOutfit = 0;
  int boostLevel = 0;
  bool batterySaver = false;
  Quality quality = Quality::Medium;
  int selectedRunner = 0;        // Catalog indeksi
  unsigned ownedRunners = 1u;    // bit i: i. koşucuya sahip (0. başlangıçta sahip)
  std::vector<Mission> missions;
};

// Bir koşunun sonuçları.
struct RunStats {
  int score;
  int gold;      // toplanan altın
  int distance;  // metre benzeri birim
  int boosts;    // toplanan çiğ köfte
  int slides;    // yapılan kayma
  int jumps = 0;
  int poolMeters = 0;
  int castleMeters = 0;
  unsigned relicMask = 0u;
};

// Grafik kalitesine göre çizim parametreleri.
struct QualityPreset {
  int chunksAhead;  // ileri görünen parça sayısı
  int lodFrom;      // bu uzaklıktan sonra düşük detay
  bool fish;        // havuz balıkları
  bool waves;       // animasyonlu su yüzeyi
  bool pbrDetail;   // ortam kapanması ve su yansıması
  float fogFar;
  int particles;
  int meshDetail;
};

SaveData defaultSave();
void refreshDaily(SaveData& s, int day);
std::string encodeSave(const SaveData& s);
bool decodeSave(const std::string& text, SaveData& out);
bool loadProgress(const std::string& path, SaveData& out);
bool saveProgress(const std::string& path, const SaveData& s);
bool castleUnlocked(const SaveData& s);
int relicCount(unsigned mask);
std::string serialize(const SaveData& s);
bool deserialize(const std::string& text, SaveData& out);
void applyRun(SaveData& s, const RunStats& r);
bool claimMission(SaveData& s, const std::string& id);
QualityPreset presetFor(Quality q);

}  // namespace urfa
