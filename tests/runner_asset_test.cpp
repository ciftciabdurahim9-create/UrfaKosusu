#include "../src/asset/Glb.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
using namespace urfa;
int main() {
  std::vector<uint8_t> bytes; ModelData m; std::string error;
  if(!readFile(std::string(URFA_ASSET_DIR)+"/models/runner_fallback.glb",bytes) ||
    !loadGlb(bytes,m,error)) { std::printf("GLB fallback: %s\n",error.c_str()); return 1; }
  if(m.skins.empty() || m.skins[0].joints.size()<12) return 1;
  std::vector<Mat4> globals;std::vector<SkinnedTri> tris;
  for(const char* name:{"idle","run","jump","slide","swim","hit","fall"}) {
    const int i=findClip(m,name);
    if(i<0 || m.clips[i].duration<=0.0f) return 1;
    for(int frame=0;frame<=10;++frame) {
      evaluateGlobals(m,i,m.clips[i].duration*frame/10.0f,globals);
      skinModel(m,globals,tris);
      if(tris.size()<2000 || tris.size()>12000) return 1;
      float low=100,high=-100;
      for(const auto& t:tris) for(auto p:t.p) {
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||std::fabs(p.x)>2||std::fabs(p.z)>2) return 1;
        low=std::min(low,p.y);high=std::max(high,p.y);
      }
      if(low<-1.2f||high>2.7f||high-low>2.8f) return 1;
    }
  }
  std::printf("PASS: 7 clips, %zu joints, %zu triangles, 77 sampled frames\n",m.skins[0].joints.size(),tris.size());
}
