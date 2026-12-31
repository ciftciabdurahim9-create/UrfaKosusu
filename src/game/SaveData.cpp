#include "SaveData.h"
#include <algorithm>
#include <cstdlib>
#include <cerrno>
#include <climits>
#include <cstdint>
#include "../platform/Storage.h"

namespace urfa {
namespace {
bool parseInt(const std::string& s, int& out) {
  if (s.empty()) return false;
  char* end = nullptr;
  errno = 0;
  const long v = std::strtol(s.c_str(), &end, 10);
  if (errno == ERANGE || v < INT_MIN || v > INT_MAX || end == s.c_str() || *end != '\0') return false;
  out = static_cast<int>(v);
  return true;
}
int addSafe(int a, int b) {
  return a + std::min(INT_MAX - a, std::max(0, b));
}
uint32_t checksum(const std::string& s) {
  uint32_t hash = 2166136261u;
  for (unsigned char c : s) { hash ^= c; hash *= 16777619u; }
  return hash;
}
}  // namespace

SaveData defaultSave() {
  SaveData s;
  s.missions = {
      {"gold_100", 100, 0, 50, false},
      {"distance_1000", 1000, 0, 80, false},
      {"boost_3", 3, 0, 40, false},
      {"slide_20", 20, 0, 30, false},
      {"castle_500", 500, 0, 150, false},
      {"daily_gold", 100, 0, 60, false},
      {"daily_jump", 3, 0, 25, false},
      {"daily_pool", 500, 0, 80, false},
  };
  return s;
}

std::string serialize(const SaveData& s) {
  std::string o;
  o += "highScore=" + std::to_string(s.highScore) + "\n";
  o += "gold=" + std::to_string(s.gold) + "\n";
  o += "isot=" + std::to_string(s.isot) + "\n";
  o += "runs=" + std::to_string(s.runs) + "\n";
  o += "totalGold=" + std::to_string(s.totalGold) + "\n";
  o += "longest=" + std::to_string(s.longestDistance) + "\n";
  o += "dailyDay=" + std::to_string(s.dailyDay) + "\n";
  o += "music=" + std::to_string(s.musicVolume) + "\n";
  o += "effects=" + std::to_string(s.effectsVolume) + "\n";
  o += "relics=" + std::to_string(s.relicMask) + "\n";
  o += "outfits=" + std::to_string(s.ownedOutfits) + "\n";
  o += "outfit=" + std::to_string(s.selectedOutfit) + "\n";
  o += "boostLevel=" + std::to_string(s.boostLevel) + "\n";
  o += "battery=" + std::to_string(s.batterySaver ? 1 : 0) + "\n";
  o += "quality=" + std::to_string(static_cast<int>(s.quality)) + "\n";
  o += "runner=" + std::to_string(s.selectedRunner) + "\n";
  o += "owned=" + std::to_string(s.ownedRunners) + "\n";
  for (const auto& m : s.missions)
    o += "mission." + m.id + "=" + std::to_string(m.progress) + "," + (m.claimed ? "1" : "0") + "\n";
  return o;
}

bool deserialize(const std::string& text, SaveData& out) {
  out = defaultSave();
  size_t pos = 0;
  while (pos < text.size()) {
    size_t eol = text.find('\n', pos);
    if (eol == std::string::npos) eol = text.size();
    const std::string line = text.substr(pos, eol - pos);
    pos = eol + 1;
    const size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string key = line.substr(0, eq);
    const std::string val = line.substr(eq + 1);
    int v = 0;
    if (key == "highScore" && parseInt(val, v)) out.highScore = std::max(0, v);
    else if (key == "gold" && parseInt(val, v)) out.gold = std::max(0, v);
    else if (key == "isot" && parseInt(val, v)) out.isot = std::max(0, v);
    else if (key == "runs" && parseInt(val, v)) out.runs = std::max(0, v);
    else if (key == "totalGold" && parseInt(val, v)) out.totalGold = std::max(0, v);
    else if (key == "longest" && parseInt(val, v)) out.longestDistance = std::max(0, v);
    else if (key == "dailyDay" && parseInt(val, v)) out.dailyDay = std::max(0, v);
    else if (key == "music" && parseInt(val, v)) out.musicVolume = std::clamp(v, 0, 100);
    else if (key == "effects" && parseInt(val, v)) out.effectsVolume = std::clamp(v, 0, 100);
    else if (key == "relics" && parseInt(val, v)) out.relicMask = static_cast<unsigned>(std::max(0, v)) & 63u;
    else if (key == "outfits" && parseInt(val, v)) out.ownedOutfits = (static_cast<unsigned>(std::max(0, v)) & 7u) | 1u;
    else if (key == "outfit" && parseInt(val, v)) out.selectedOutfit = std::clamp(v, 0, 2);
    else if (key == "boostLevel" && parseInt(val, v)) out.boostLevel = std::clamp(v, 0, 3);
    else if (key == "battery" && parseInt(val, v)) out.batterySaver = v != 0;
    else if (key == "quality" && parseInt(val, v)) out.quality = static_cast<Quality>(std::clamp(v, 0, 2));
    else if (key == "runner" && parseInt(val, v)) out.selectedRunner = std::clamp(v, 0, 2);
    else if (key == "owned" && parseInt(val, v)) out.ownedRunners = (static_cast<unsigned>(std::max(0, v)) & 7u) | 1u;
    else if (key.rfind("mission.", 0) == 0) {
      const std::string id = key.substr(8);
      const size_t comma = val.find(',');
      if (comma == std::string::npos) continue;
      int prog = 0;
      if (!parseInt(val.substr(0, comma), prog)) continue;
      for (auto& m : out.missions)
        if (m.id == id) {
          m.progress = std::clamp(prog, 0, m.target);
          m.claimed = val.substr(comma + 1) == "1";
        }
    }
  }
  return true;
}

void applyRun(SaveData& s, const RunStats& r) {
  s.runs = addSafe(s.runs, 1);
  s.highScore = std::max(s.highScore, r.score);
  s.gold = addSafe(s.gold, r.gold);
  s.totalGold = addSafe(s.totalGold, r.gold);
  s.longestDistance = std::max(s.longestDistance, r.distance);
  s.relicMask |= r.relicMask & 63u;
  for (auto& m : s.missions) {
    int add = 0;
    if (m.id == "gold_100") add = r.gold;
    else if (m.id == "distance_1000") add = r.distance;
    else if (m.id == "boost_3") add = r.boosts;
    else if (m.id == "slide_20") add = r.slides;
    else if (m.id == "castle_500") add = r.castleMeters;
    else if (m.id == "daily_gold") add = r.gold;
    else if (m.id == "daily_jump") add = r.jumps;
    else if (m.id == "daily_pool") add = r.poolMeters;
    m.progress = std::min(m.target, addSafe(m.progress, add));
  }
}

bool claimMission(SaveData& s, const std::string& id) {
  for (auto& m : s.missions) {
    if (m.id != id) continue;
    if (m.claimed || m.progress < m.target) return false;
    m.claimed = true;
    s.gold = addSafe(s.gold, m.reward);
    s.totalGold = addSafe(s.totalGold, m.reward);
    if (id == "castle_500") s.ownedRunners |= 4u;
    return true;
  }
  return false;
}

QualityPreset presetFor(Quality q) {
  switch (q) {
    case Quality::Low: return {3, 1, false, false, false, 45.0f, 12, 0};
    case Quality::Medium: return {4, 2, true, true, true, 80.0f, 28, 1};
    case Quality::High: return {5, 3, true, true, true, 120.0f, 48, 2};
  }
  return {4, 2, true, true, true, 80.0f, 28, 1};
}

void refreshDaily(SaveData& s, int day) {
  if (day <= s.dailyDay) return; // time rollback does not duplicate same-day reward
  s.dailyDay = day;
  for (auto& m : s.missions) if (m.id.rfind("daily_", 0) == 0) {
    m.progress = 0; m.claimed = false;
  }
}

bool castleUnlocked(const SaveData& s) { return (s.ownedRunners & 4u) != 0; }
int relicCount(unsigned mask) {
  int count = 0;
  for (unsigned b = 1; b <= 32; b <<= 1) if (mask & b) ++count;
  return count;
}

std::string encodeSave(const SaveData& s) {
  const std::string body = serialize(s);
  return "URFA_SAVE_2\n" + std::to_string(checksum(body)) + "\n" + body;
}
bool decodeSave(const std::string& text, SaveData& out) {
  const std::string magic = "URFA_SAVE_2\n";
  if (text.rfind(magic, 0) != 0 || text.size() > 65536) return false;
  const size_t pos = text.find('\n', magic.size());
  if (pos == std::string::npos) return false;
  const std::string body = text.substr(pos + 1);
  if (text.substr(magic.size(), pos - magic.size()) != std::to_string(checksum(body))) return false;
  SaveData candidate;
  if (!deserialize(body, candidate) || serialize(candidate) != body) return false;
  out = candidate;
  return true;
}
bool loadProgress(const std::string& path, SaveData& out) {
  std::string data;
  if (readTextFile(path, data) && decodeSave(data, out)) return true;
  if (readTextFile(path + ".bak", data) && decodeSave(data, out)) return true;
  // Legacy save only, never reinterpret corrupted versioned data as legacy.
  if (readTextFile(path, data) && data.rfind("highScore=", 0) == 0 && data.size() <= 65536) {
    if (!deserialize(data, out)) return false;
    out.totalGold = std::max(out.totalGold, out.gold);
    return true;
  }
  return false;
}
bool saveProgress(const std::string& path, const SaveData& s) {
  // Never back up corrupted data over a known-good backup.
  std::string previous;
  SaveData valid;
  if (readTextFile(path, previous) && decodeSave(previous, valid)) {
    if (!writeTextFileAtomic(path + ".bak", previous)) return false;
  }
  return writeTextFileAtomic(path, encodeSave(s));
}

}  // namespace urfa
