#include "../src/game/GameLogic.h"
#include "../src/game/SaveData.h"
#include "../src/game/Catalog.h"
#include <cstdio>
#include <map>
#include <cmath>
#include <fstream>
#include <filesystem>
using namespace urfa;
#define CHECK(c) do { if(!(c)) { std::fprintf(stderr,"FAIL upgrade_test:%d: %s\n",__LINE__,#c); return 1; } } while(0)
int main() {
  for(unsigned seed=1;seed<=500;++seed) {
    GameLogic game(seed);
    for(float z: {0.f, 120.f, 480.f, 1000.f, 2500.f, 6000.f}) {
      game.teleport(z); game.update(0);
      std::map<float,unsigned> rows;
      for(const auto& o:game.obstacles()) rows[o.z]|=1u<<o.lane;
      float previous=-100.f;
      for(auto row:rows) {
        CHECK(row.second!=7u);
        CHECK(row.first-previous>=GameLogic::minimumRowGap(GameLogic::kMaxEffectiveSpeed)-0.01f);
        previous=row.first;
      }
    }
  }
  for(int c: {6,8,10,12,14,16,24,26,28,60,62,64,114,116}) {
    if(!isRoofChunk(c))continue;
    GameLogic game(7); game.teleport(c*kChunkLen+0.5f);
    bool jumped=false;
    for(int i=0;i<1000&&!game.isDead()&&game.runnerZ()<(c+1)*kChunkLen-0.5f;++i) {
      if(!jumped&&game.runnerZ()>=c*kChunkLen+8.f) {game.onJump();jumped=true;}
      game.update(1.f/120.f);
    }
    CHECK(jumped&&!game.isDead());
  }
  GameLogic armor(123); armor.setRunnerModifiers(1,1,1,1,true);armor.reset();
  armor.addObstacle(1,2.5f,ObstacleKind::Block);
  for(int i=0;i<60;++i)armor.update(1.f/120.f);
  CHECK(!armor.isDead()&&!armor.armorActive());
  GameLogic block(123);block.addObstacle(1,2.5f,ObstacleKind::Block);
  for(int i=0;i<60;++i)block.update(1.f/120.f);
  CHECK(block.isDead());
  auto s=defaultSave();refreshDaily(s,100);applyRun(s,{1200,110,650,3,4,3,500,500,7});
  CHECK(s.highScore==1200&&s.longestDistance==650&&s.totalGold==110&&relicCount(s.relicMask)==3);
  CHECK(claimMission(s,"daily_gold")&&!claimMission(s,"daily_gold"));
  CHECK(claimMission(s,"castle_500")&&castleUnlocked(s));
  CHECK(buyOutfit(s,1)&&selectOutfit(s,1));
  CHECK(buyBoostUpgrade(s));
  auto encoded=encodeSave(s);SaveData loaded;
  CHECK(decodeSave(encoded,loaded)&&loaded.gold==s.gold&&loaded.selectedOutfit==1&&loaded.boostLevel==1);
  encoded.back()='x';CHECK(!decodeSave(encoded,loaded));
  refreshDaily(s,99);CHECK(!claimMission(s,"daily_gold"));
  refreshDaily(s,101);applyRun(s,{2,100,5,0,0,3,0,0,0});CHECK(claimMission(s,"daily_gold"));
  const auto path=(std::filesystem::temp_directory_path()/"urfa_upgrade_test.save").string();
  std::remove(path.c_str());std::remove((path+".bak").c_str());
  CHECK(saveProgress(path,s));auto gold=s.gold;s.gold+=5;CHECK(saveProgress(path,s));
  {std::ofstream broken(path);broken<<"CORRUPT";}
  CHECK(loadProgress(path,loaded)&&loaded.gold==gold);
  std::remove(path.c_str());std::remove((path+".bak").c_str());
  std::puts("OK: 3000 parkur örneği, çatı, kalkan, görev, satın alma ve kayıt bütünlüğü");
}
