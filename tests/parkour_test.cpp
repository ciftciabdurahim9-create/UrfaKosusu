#include "../src/game/GameLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace urfa;
static bool run(uint32_t seed, float speedMul, float dt, float goal, bool stressBoost, int& crossed) {
  GameLogic g(seed);
  g.setRunnerModifiers(speedMul,1.0f);
  float lastGap = -1.0f;
  float previousZ=0, previousY=0;
  int steps=0;
  while(g.runnerZ()<goal && !g.isDead() && ++steps<2500000) {
    const float z=g.runnerZ();
    // A real playable strategy: take an unobstructed lane in the upcoming row.
    float row=std::numeric_limits<float>::infinity();
    unsigned mask=0;
    for(const auto& o:g.obstacles()) if(o.z>z-1.1f) row=std::min(row,o.z);
    for(const auto& o:g.obstacles()) if(std::fabs(o.z-row)<0.01f) mask|=1u<<o.lane;
    if(mask==7) return false;
    if(row-z>1.1f && row-z<g.travelSpeed()*0.65f+3.0f && (mask&(1u<<g.targetLane()))) {
      int dest=-1;
      for(int lane=0;lane<3;++lane) if(!(mask&(1u<<lane)) &&
        (dest<0 || std::abs(lane-g.targetLane())<std::abs(dest-g.targetLane()))) dest=lane;
      while(g.targetLane()<dest) g.onMoveRight();
      while(g.targetLane()>dest) g.onMoveLeft();
    }
    for(const auto& gap:g.gaps()) {
      if(gap.z0==lastGap || gap.z0<z) continue;
      const float lead=std::max(0.8f,g.travelSpeed()*0.16f);
      if(gap.z0-z<=lead && !g.airborne()) {
        g.onJump();
        lastGap=gap.z0;
        ++crossed;
        break;
      }
    }
    // Stress the fastest configuration with real in-game boost collection.
    if(stressBoost && !g.boostActive() && g.currentZone()!=ZoneKind::Swim &&
        std::fabs(g.runnerX()-GameLogic::laneX(g.targetLane()))<0.1f)
      g.addBoost(g.targetLane(), z);
    g.update(dt);
    if(!std::isfinite(g.runnerZ()) || !std::isfinite(g.runnerY()) ||
        g.runnerZ()<previousZ || std::fabs(g.runnerY()-previousY)>g.travelSpeed()*dt+1.0f ||
        g.obstacles().size()>40 || g.coins().size()>100 || g.boosts().size()>30 ||
        g.zones().size()>20 || g.gaps().size()>20) return false;
    const float sup=g.supportAt(g.runnerZ());
    if(!g.airborne() && !g.isDead() && (sup==kNoFloor || g.runnerY()>sup+0.001f ||
        g.runnerY()<sup-0.501f)) return false;
    previousZ=g.runnerZ();previousY=g.runnerY();
  }
  if(g.isDead() || g.runnerZ()<goal) {
    std::printf("FAIL seed=%u mul=%.2f dt=%.4f boost=%d z=%.3f y=%.3f speed=%.3f lane=%d gap=%.2f\n",
      seed,speedMul,dt,stressBoost,g.runnerZ(),g.runnerY(),g.travelSpeed(),g.targetLane(),lastGap);
    return false;
  }
  return true;
}

int main() {
  int crossed=0, runs=0;
  for(uint32_t seed=1;seed<=10;++seed) for(float mul:{0.5f,1.0f,1.5f}) {
    if(!run(seed,mul,1.0f/(seed%3==0?30.0f:seed%3==1?60.0f:120.0f),6500.0f,mul==1.5f,crossed)) return 1;
    ++runs;
  }
  // Same fixed input at different frame times yields the same state.
  GameLogic a(99),b(99);
  a.onMoveLeft();b.onMoveLeft();a.onJump();b.onJump();
  for(int i=0;i<60;++i) a.update(1.0f/60.0f);
  for(int i=0;i<30;++i) b.update(1.0f/30.0f);
  if(std::fabs(a.runnerZ()-b.runnerZ())>0.0001f || std::fabs(a.runnerX()-b.runnerX())>0.0001f ||
     std::fabs(a.runnerY()-b.runnerY())>0.0001f || a.score()!=b.score()) return 1;
  std::printf("PASS: %d runs / %d world units / %d roof gap jumps; 30/60/120Hz\n",runs,runs*6500,crossed);
  return 0;
}
