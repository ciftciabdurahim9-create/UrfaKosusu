#include "SaveData.h"
#include <algorithm>
#include <cstdlib>

namespace urfa {
namespace {
bool parseInt(const std::string& s, int& out) {
  if (s.empty()) return false;
  char* end = nullptr;
  const long v = std::strtol(s.c_str(), &end, 10);
  if (end == s.c_str() || *end != '\0') return false;
  out = static_cast<int>(v);
  return true;
}
}  // namespace

SaveData defaultSave() {
  SaveData s;
  s.missions = {
      {"gold_100", 100, 0, 50, false},
      {"distance_1000", 1000, 0, 80, false},
      {"boost_3", 3, 0, 40, false},
      {"slide_20", 20, 0, 30, false},
  };
  return s;
}

std::string serialize(const SaveData& s) {
  std::string o;
  o += "highScore=" + std::to_string(s.highScore) + "\n";
  o += "gold=" + std::to_string(s.gold) + "\n";
  o += "isot=" + std::to_string(s.isot) + "\n";
  o += "runs=" + std::to_string(s.runs) + "\n";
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
    else if (key == "quality" && parseInt(val, v)) out.quality = static_cast<Quality>(std::clamp(v, 0, 2));
    else if (key == "runner" && parseInt(val, v)) out.selectedRunner = std::clamp(v, 0, 2);
    else if (key == "owned" && parseInt(val, v)) out.ownedRunners = static_cast<unsigned>(std::max(0, v)) | 1u;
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
  ++s.runs;
  s.highScore = std::max(s.highScore, r.score);
  s.gold += std::max(0, r.gold);
  for (auto& m : s.missions) {
    int add = 0;
    if (m.id == "gold_100") add = r.gold;
    else if (m.id == "distance_1000") add = r.distance;
    else if (m.id == "boost_3") add = r.boosts;
    else if (m.id == "slide_20") add = r.slides;
    m.progress = std::min(m.target, m.progress + std::max(0, add));
  }
}

bool claimMission(SaveData& s, const std::string& id) {
  for (auto& m : s.missions) {
    if (m.id != id) continue;
    if (m.claimed || m.progress < m.target) return false;
    m.claimed = true;
    s.gold += m.reward;
    return true;
  }
  return false;
}

QualityPreset presetFor(Quality q) {
  switch (q) {
    case Quality::Low: return {3, 1, false, false, false};
    case Quality::Medium: return {4, 2, true, true, true};
    case Quality::High: return {5, 3, true, true, true};
  }
  return {4, 2, true, true, true};
}

}  // namespace urfa
