#pragma once
#include "../game/Math.h"
#include <vector>

namespace urfa {

struct TreeVertex {
  Vec3 position, normal;
  Color color;
};

// Rotation in the XZ plane. Translation and rotation fit in one attribute.
struct TreeInstance {
  float x, z, cosine, sine;
};
static_assert(sizeof(TreeInstance) == 4 * sizeof(float));

inline int treeLod(float distanceSquared, bool detail) {
  const float limit = detail ? 135.f : 78.f;
  const float nearEnd = detail ? 48.f : 25.f;
  if (distanceSquared > limit * limit) return -1;
  return distanceSquared > nearEnd * nearEnd ? 1 : 0;
}

// Built once per GL context. Both levels keep the same crown centres and height.
inline std::vector<TreeVertex> makeTreeMesh(bool distant) {
  std::vector<TreeVertex> mesh;
  const Color bark{0.31f, 0.19f, 0.095f};
  auto radial = [](int i, int count) {
    const float a = (i % count) * 6.2831853f / count;
    return Vec3{std::cos(a), 0, std::sin(a)};
  };
  const int sides = distant ? 5 : 9;
  // Tapered, slightly irregular trunk instead of a straight polygonal pole.
  for (int i = 0; i < sides; ++i) {
    const Vec3 a = radial(i, sides), b = radial(i+1, sides);
    const Vec3 loA{a.x*0.23f,0.0f,a.z*0.23f}, loB{b.x*0.23f,0.0f,b.z*0.23f};
    const Vec3 hiA{a.x*0.105f,3.15f,a.z*0.105f}, hiB{b.x*0.105f,3.15f,b.z*0.105f};
    const TreeVertex v0{loA,a,bark}, v1{hiA,a,bark}, v2{hiB,b,bark}, v3{loB,b,bark};
    mesh.insert(mesh.end(), {v0,v1,v2,v0,v2,v3});
  }
  // Low branches break the silhouette and visually connect the crown to the trunk.
  for (int branch=0; branch<4; ++branch) {
    const float a=branch*1.5707963f+0.35f;
    const Vec3 dir{std::cos(a),0,std::sin(a)};
    const Vec3 p0=dir*0.10f+Vec3{0,1.65f,0};
    const Vec3 p1=dir*0.78f+Vec3{0,2.55f,0};
    const Vec3 side{-dir.z*0.065f,0,dir.x*0.065f};
    const TreeVertex v0{p0-side,dir,bark},v1{p0+side,dir,bark};
    const TreeVertex v2{p1+side*0.55f,dir,bark},v3{p1-side*0.55f,dir,bark};
    mesh.insert(mesh.end(),{v0,v2,v1,v0,v3,v2});
  }

  const int sectors = distant ? 6 : 10;
  const int rings = distant ? 3 : 5;
  // Five overlapping organic crowns create a fuller, less geometric canopy.
  for (int j = 0; j < 5; ++j) {
    const float angle = 2.39996323f*j;
    const float spread = j==0 ? 0.0f : 0.57f;
    const Vec3 center{spread*std::cos(angle),3.05f+0.27f*(j%3),spread*std::sin(angle)};
    const float rx=0.78f+(j%2)*0.12f, ry=0.78f+((j+1)%2)*0.10f;
    const float rz=0.76f+(j%3)*0.07f;
    const float variation=0.94f+0.035f*j;
    const Color color{0.105f+0.018f*j,0.285f+0.025f*j,0.075f+0.012f*j};
    auto vertex=[&](int ring,int i)->TreeVertex {
      const float lat=(float(ring)/rings-0.5f)*3.14159265f;
      const float radius=(ring==0||ring==rings)?0.0f:std::cos(lat);
      const float a=6.2831853f*i/sectors;
      const float irregular=1.0f+0.045f*std::sin(3.0f*a+j*1.7f)*std::cos(lat*2.0f);
      const Vec3 d{std::cos(a)*radius*irregular,std::sin(lat),std::sin(a)*radius*irregular};
      const Vec3 pos=center+Vec3{rx*d.x*variation,ry*d.y,rz*d.z*variation};
      const Vec3 normal=normalize({d.x/rx,d.y/ry,d.z/rz});
      const float shade=0.90f+0.10f*(0.5f+0.5f*std::sin(a*3.0f+j*2.1f+lat));
      return {pos,normal,{color.r*shade,color.g*shade,color.b*shade}};
    };
    for(int ring=0;ring<rings;++ring) for(int i=0;i<sectors;++i) {
      const auto a=vertex(ring,i),b=vertex(ring,i+1);
      const auto c=vertex(ring+1,i),d=vertex(ring+1,i+1);
      if(ring!=0) mesh.insert(mesh.end(),{a,d,b});
      if(ring+1!=rings) mesh.insert(mesh.end(),{a,c,d});
    }
  }
  return mesh;
}

}  // namespace urfa
