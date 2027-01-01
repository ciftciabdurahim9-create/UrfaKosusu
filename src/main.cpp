#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cmath>
#include <algorithm>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "asset/Glb.h"
#include "game/Camera.h"
#include "game/Character.h"
#include "game/Catalog.h"
#include "game/FrameLimiter.h"
#include "game/Hud.h"
#include "game/Screens.h"
#include "game/GameLogic.h"
#include "game/SaveData.h"
#include "platform/Assets.h"
#include "platform/Storage.h"
#include "render/Palette.h"
#include "render/Renderer.h"
#include "ui/Font.h"
#include "ui/Menu.h"
#include "world/UrfaWorld.h"

using namespace urfa;

namespace {
constexpr int kChunksBehind = 1;
constexpr const char* kRunnerPath = "models/runner.glb";  // assets/ köküne göre

// Yüklü GLB karakteri ve klip indeksleri. ok=false ise geometrik yedek kullanılır.
struct Runner {
  ModelData model;
  bool ok = false;
  bool fallback = false;
  int clipRun = -1, clipJump = -1, clipSlide = -1, clipIdle = -1, clipSwim = -1, clipHit = -1, clipFall = -1;
  int lastClip = -999, variant = 0;
  float clipTime = 0.0f, blendTime = 0.0f, lastZ = -1.0f, deathAge = 0.0f;
  Pose lastPose = Pose::Idle;
  std::vector<SkinnedTri> previous, displayed;
  std::vector<Mat4> globals;
  void resetAnimation() {
    lastClip=-999;lastPose=Pose::Idle;lastZ=-1.0f;deathAge=0.0f;
    clipTime=blendTime=0.0f;previous.clear();displayed.clear();
  }
};

void loadRunner(Runner& r) {
  std::vector<uint8_t> bytes;
  std::string err;
  if (readAssetFile(kRunnerPath, bytes)) r.ok=loadGlb(bytes,r.model,err);
  if (!r.ok) {
    // Use the bundled rigged Urfa runner if a custom runner.glb is not installed.
    bytes.clear();
    err.clear();
    if (readAssetFile("models/runner_fallback.glb", bytes))
      r.ok = loadGlb(bytes, r.model, err);
    r.fallback = r.ok;
  }
  if (!r.ok) {
    std::fprintf(stderr, "Karakter GLB dosyalari yuklenemedi; procedural yedek etkin: %s\\n", err.c_str());
    return;
  }
  r.clipRun = findClip(r.model, "run");
  // The free Vinish base bodies ship with Idle, Walk, Run and Wave.
  // Use Walk as the run-cycle fallback when a dedicated Run clip is absent.
  if (r.clipRun < 0) r.clipRun = findClip(r.model, "walk");
  r.clipJump = findClip(r.model, "jump");
  r.clipSlide = findClip(r.model, "slide");
  r.clipIdle = findClip(r.model, "idle");
  r.clipSwim = findClip(r.model, "swim");
  r.clipHit = findClip(r.model, "hit");
  r.clipFall = findClip(r.model, "fall");
}

int clipFor(const Runner& r, Pose p) {
  switch (p) {
    case Pose::Idle: return r.clipIdle;
    case Pose::Run: return r.clipRun;
    case Pose::Jump: return r.clipJump;
    case Pose::Slide: return r.clipSlide;
    case Pose::Swim: return r.clipSwim;
    case Pose::Hit: return r.clipHit;
    case Pose::Fall: return r.clipFall;
  }
  return -1;
}

// PBR yaklaşımı: metalik yüzeyler daha koyu; doku ve normal map henüz çözülmüyor.
Color materialColor(const ModelData& m, int idx, int variant = 0) {
  if (idx < 0 || idx >= static_cast<int>(m.materials.size())) return {0.8f, 0.8f, 0.8f};
  const MaterialInfo& mi = m.materials[idx];
  if (variant != 0 && mi.name=="Embroidered vest")
    return variant==1 ? Color{0.055f,0.22f,0.25f} : Color{0.28f,0.10f,0.055f};
  if (variant != 0 && mi.name=="Crimson sash")
    return variant==1 ? Color{0.10f,0.43f,0.39f} : Color{0.61f,0.36f,0.065f};
  return {mi.base[0], mi.base[1], mi.base[2]};
}

// GLB materyalinin PBR yüzey parametreleri (metalik ve pürüzlülük).
PbrSurface glbSurface(const ModelData& m, int idx) {
  if (idx < 0 || idx >= static_cast<int>(m.materials.size())) return {0.0f, 0.9f, false};
  const MaterialInfo& mi = m.materials[idx];
  return {mi.metallic, mi.roughness, false};
}

// Lathed meshes for rounded traditional architecture and pottery.
void drawLathe(Renderer& r, Vec3 c, float radius, float height, Color col, bool dome) {
  constexpr int sides=24, rings=12;
  for(int j=0;j<rings;++j) for(int k=0;k<sides;++k) {
    Vec3 p[4], n[4];
    for(int v=0;v<4;++v) {
      float u=float(j+(v>=2))/rings;
      float a=6.2831853f*(k+(v==1||v==2))/sides;
      float rad=dome?std::cos(u*1.5707963f):0.72f+0.28f*std::sin(u*3.1415926f);
      p[v]={c.x+radius*rad*std::cos(a),c.y+height*u,c.z+radius*rad*std::sin(a)};
      n[v]=normalize(Vec3{std::cos(a),dome?std::sin(u*1.5707963f):0.0f,std::sin(a)});
    }
    const Vec3 p0[3]={p[0],p[1],p[2]},n0[3]={n[0],n[1],n[2]};
    const Vec3 p1[3]={p[0],p[2],p[3]},n1[3]={n[0],n[2],n[3]};
    r.tri(p0,n0,col);r.tri(p1,n1,col);
  }
}


void drawOvalWall(Renderer& r, float x, float z, float baseY, float rx, float rz,
                  float height, Color color, bool detailed) {
  const int sides = detailed ? 18 : 9;
  const int rings = detailed ? 8 : 4;
  for (int j = 0; j < rings; ++j) {
    for (int k = 0; k < sides; ++k) {
      Vec3 p[4], n[4];
      for (int v = 0; v < 4; ++v) {
        const float u = static_cast<float>(j + (v >= 2)) / rings;
        const float a = 6.2831853f * (k + (v == 1 || v == 2)) / sides;
        const float taper = 1.0f - 0.035f * u + 0.012f * std::sin(u * 3.14159265f);
        p[v] = {x + rx * taper * std::cos(a), baseY + height * u,
                z + rz * taper * std::sin(a)};
        n[v] = normalize(Vec3{std::cos(a) / rx, 0.045f,
                              std::sin(a) / rz});
      }
      const float shade = 0.985f + 0.025f * std::sin((j + 1) * 1.7f + k * 0.63f);
      const Color face{color.r * shade, color.g * shade, color.b * shade};
      const Vec3 p0[3] = {p[0], p[1], p[2]}, n0[3] = {n[0], n[1], n[2]};
      const Vec3 p1[3] = {p[0], p[2], p[3]}, n1[3] = {n[0], n[2], n[3]};
      r.tri(p0, n0, face);
      r.tri(p1, n1, face);
    }
  }
}

void drawOvalDome(Renderer& r, float x, float z, float baseY, float rx, float rz,
                  float height, Color color, bool detailed) {
  const int sides = detailed ? 20 : 10;
  const int rings = detailed ? 10 : 5;
  for (int j = 0; j < rings; ++j) {
    const float u0 = static_cast<float>(j) / rings;
    const float u1 = static_cast<float>(j + 1) / rings;
    for (int k = 0; k < sides; ++k) {
      const float a0 = 6.2831853f * k / sides;
      const float a1 = 6.2831853f * (k + 1) / sides;
      auto point = [&](float u, float a, Vec3& p, Vec3& n) {
        const float angle = u * 1.57079632679f;
        const float radial = std::cos(angle);
        p = {x + rx * radial * std::cos(a), baseY + height * u,
             z + rz * radial * std::sin(a)};
        n = normalize(Vec3{radial * std::cos(a) / rx,
                           std::sin(angle) / height,
                           radial * std::sin(a) / rz});
      };
      Vec3 p[4], n[4];
      point(u0, a0, p[0], n[0]);
      point(u0, a1, p[1], n[1]);
      point(u1, a1, p[2], n[2]);
      point(u1, a0, p[3], n[3]);
      const float shade = (j % 2 == 0 ? 1.015f : 0.975f) +
                          0.012f * std::sin(k * 0.8f + j);
      const Color face{color.r * shade, color.g * shade, color.b * shade};
      const Vec3 p0[3] = {p[0], p[1], p[2]}, n0[3] = {n[0], n[1], n[2]};
      r.tri(p0, n0, face);
      if (j + 1 < rings) {
        const Vec3 p1[3] = {p[0], p[2], p[3]}, n1[3] = {n[0], n[2], n[3]};
        r.tri(p1, n1, face);
      }
    }
  }
}

// Urfa stone courtyard homes: flat terrace roofs, carved-looking door arches and windows.
void drawCarsiHistoricHouse(Renderer& r, float side, float zc, bool detailed) {
  const float x = side * 8.85f;
  const float halfW = 1.55f;
  const float halfD = 2.05f;
  const float height = 3.45f + 0.22f * std::sin(zc * 0.09f + side);
  const Color wall{0.70f, 0.62f, 0.49f};
  const Color trim{0.79f, 0.70f, 0.55f};

  r.setSurface(pbrOf(Material::Stone));
  r.box({x, height * 0.5f, zc}, {halfW, height * 0.5f, halfD}, wall);
  r.setSurface(pbrOf(Material::StoneDark));
  r.box({x, height + 0.10f, zc}, {halfW + 0.10f, 0.10f, halfD + 0.10f},
        colorOf(Material::StoneDark));
  r.setSurface(pbrOf(Material::Stone));
  r.box({x, height + 0.30f, zc - halfD + 0.13f}, {halfW, 0.17f, 0.13f}, trim);
  r.box({x, height + 0.30f, zc + halfD - 0.13f}, {halfW, 0.17f, 0.13f}, trim);
  r.box({x - side * (halfW - 0.13f), height + 0.30f, zc},
        {0.13f, 0.17f, halfD}, trim);
  r.box({x + side * (halfW - 0.13f), height + 0.30f, zc},
        {0.13f, 0.17f, halfD}, trim);

  if (!detailed) return;

  const float faceX = x - side * (halfW + 0.012f);
  const float panelX = faceX + side * 0.045f;
  r.setSurface(pbrOf(Material::Wood));
  r.box({panelX, 0.86f, zc}, {0.045f, 0.84f, 0.36f},
        Color{0.27f, 0.13f, 0.075f});

  r.setSurface(pbrOf(Material::Stone));
  for (float offset : {-0.45f, 0.45f})
    r.box({panelX, 0.88f, zc + offset}, {0.10f, 0.91f, 0.09f}, trim);
  for (int seg = 0; seg <= 6; ++seg) {
    const float a = 3.14159265f * seg / 6.0f;
    r.box({panelX, 1.72f + 0.34f * std::sin(a),
           zc + 0.45f * std::cos(a)}, {0.10f, 0.105f, 0.11f}, trim);
  }

  const float wz = zc - 1.18f;
  r.setSurface(pbrOf(Material::Wood));
  r.box({panelX, 2.53f, wz}, {0.045f, 0.34f, 0.25f},
        Color{0.17f, 0.12f, 0.085f});
  r.setSurface(pbrOf(Material::Stone));
  r.box({panelX, 2.91f, wz}, {0.10f, 0.07f, 0.34f}, trim);
  r.box({panelX, 2.15f, wz}, {0.10f, 0.07f, 0.34f}, trim);
  for (float offset : {-0.29f, 0.29f})
    r.box({panelX, 2.53f, wz + offset}, {0.10f, 0.43f, 0.055f}, trim);
  r.setSurface(pbrOf(Material::Wood));
  for (int bar = -1; bar <= 1; ++bar)
    r.box({panelX + side * 0.012f, 2.53f, wz + bar * 0.13f},
          {0.022f, 0.30f, 0.025f}, Color{0.40f, 0.25f, 0.13f});
}

// Harran beehive houses: genuinely curved elliptical adobe walls and domes, not stacked cubes.
void drawHarranOvalHouse(Renderer& r, float side, float zc, bool detailed) {
  const float x = side * 8.85f;
  const float rx = 1.48f;
  const float rz = 1.68f;
  const float wallH = 2.45f;
  const Color adobe = colorOf(Material::Adobe);

  r.setSurface(pbrOf(Material::StoneDark));
  drawOvalWall(r, x, zc, 0.0f, rx + 0.07f, rz + 0.07f, 0.16f,
               colorOf(Material::StoneDark), detailed);
  r.setSurface(pbrOf(Material::Adobe));
  drawOvalWall(r, x, zc, 0.12f, rx, rz, wallH - 0.12f, adobe, detailed);
  drawOvalDome(r, x, zc, wallH, rx, rz, 2.25f, adobe, detailed);

  if (!detailed) return;

  const float faceX = x - side * (rx * 0.985f);
  const float panelX = faceX + side * 0.04f;
  r.setSurface(pbrOf(Material::Wood));
  r.box({panelX, 0.78f, zc}, {0.045f, 0.75f, 0.32f},
        Color{0.25f, 0.12f, 0.065f});
  r.setSurface(pbrOf(Material::Stone));
  for (float offset : {-0.40f, 0.40f})
    r.box({panelX, 0.80f, zc + offset}, {0.09f, 0.82f, 0.075f},
          Color{0.67f, 0.56f, 0.42f});
  for (int seg = 0; seg <= 6; ++seg) {
    const float a = 3.14159265f * seg / 6.0f;
    r.box({panelX, 1.55f + 0.28f * std::sin(a),
           zc + 0.40f * std::cos(a)}, {0.09f, 0.10f, 0.10f},
          Color{0.72f, 0.61f, 0.46f});
  }
  // Small ventilation opening near the dome's spring line.
  r.setSurface(pbrOf(Material::Wood));
  r.box({panelX, wallH + 0.10f, zc - 0.78f}, {0.035f, 0.12f, 0.13f},
        Color{0.20f, 0.14f, 0.09f});
}

void drawWorld(Renderer& r, float z, float t, std::vector<Prim>& scratch, const QualityPreset& q) {
  scratch.clear();
  const int c = chunkAt(z);
  for (int i = c - kChunksBehind; i <= c + q.chunksAhead; ++i) {
    const int lod = (i > c + q.lodFrom || i < c) ? 1 : 0;
    buildChunk(i, scratch, lod);
    const Region region = regionOf(i);
    const float z0 = static_cast<float>(i) * kChunkLen;
    const bool architecturalDetail = (lod == 0) && q.pbrDetail;

    // Fill the empty outer margins with a repeatable, low-cost vegetation layout.
    // Trees sit beyond the street walls so they do not block the running lane.
    if (region == Region::Balikligol || region == Region::Halfeti) {
      for (float side : {-1.0f, 1.0f}) {
        r.tree(side * 8.35f, z0 + 3.0f, i * 1.7f + (side > 0.0f ? 0.4f : 0.0f));
        r.tree(side * 8.65f, z0 + 16.0f, i * 2.1f + (side > 0.0f ? 1.2f : 0.0f));
      }
      // Keep the original inner trees as a second vegetation layer.
      const float tz = z0 + 8.0f;
      r.tree(4.85f, tz, static_cast<float>(i));
      if (i % 2 == 0) r.tree(-4.85f, tz + 10.0f, static_cast<float>(i) + 1.0f);
    }

    // Small planted clusters and stones make the roadside margins feel inhabited.
    // They are visual-only and stay outside the gameplay corridor.
    r.setSurface(pbrOf(region == Region::Harran || region == Region::Gobeklitepe ||
                       region == Region::Kizilkoyun ? Material::Clay : Material::Ground));
    for (int cluster = 0; cluster < 2; ++cluster) {
      const float side = cluster == 0 ? -1.0f : 1.0f;
      const float x = side * (8.0f + 0.35f * std::sin(i * 1.37f + cluster));
      const float zz = z0 + (cluster == 0 ? 5.0f : 17.0f);
      const float scale = 0.82f + 0.18f * std::sin(i * 0.91f + cluster * 2.0f);
      if (region == Region::Harran || region == Region::Gobeklitepe ||
          region == Region::Kizilkoyun) {
        r.ellipsoid({x, 0.24f, zz}, {0.48f * scale, 0.25f, 0.66f * scale},
                    0.08f * std::sin(i + cluster), Color{0.48f, 0.39f, 0.25f});
      } else {
        r.ellipsoid({x, 0.30f, zz}, {0.42f * scale, 0.34f, 0.58f * scale},
                    0.10f * std::sin(i + cluster), Color{0.16f, 0.34f, 0.12f});
        r.ellipsoid({x + side * 0.32f, 0.22f, zz + 0.22f},
                    {0.30f * scale, 0.24f, 0.38f * scale},
                    -0.08f, Color{0.22f, 0.40f, 0.15f});
      }
    }
    if (region == Region::Carsi) {
      for (float side : {-1.0f, 1.0f}) {
        drawCarsiHistoricHouse(r, side, z0 + 6.0f, architecturalDetail);
        drawCarsiHistoricHouse(r, side, z0 + 18.0f, architecturalDetail);
      }
    } else if (region == Region::Harran) {
      for (float side : {-1.0f, 1.0f}) {
        drawHarranOvalHouse(r, side, z0 + 6.0f, architecturalDetail);
        drawHarranOvalHouse(r, side, z0 + 18.0f, architecturalDetail);
      }
    }

    if (lod != 0) continue;
    if (regionOf(i)==Region::Balikligol && i%4==0) {
      r.setSurface(pbrOf(Material::Stone));
      const float mz=i*kChunkLen+12.0f;
      r.box({13.0f,2.2f,mz},{2.8f,2.2f,2.8f},colorOf(Material::Stone));
      drawLathe(r,{13.0f,4.4f,mz},2.6f,2.3f,{0.44f,0.52f,0.48f},true);
    }
    if (regionOf(i)==Region::Harran || regionOf(i)==Region::Carsi) {
      r.setSurface(pbrOf(Material::Clay));
      for(float side:{-1.0f,1.0f})
        drawLathe(r,{side*4.65f,0.0f,i*kChunkLen+9.0f},0.32f,0.68f,colorOf(Material::Clay),false);
    }
    if (q.fish) {
      buildPoolFish(i, t, scratch);
      buildPoolFishTails(i, t, scratch);
    }
    if (q.waves) buildPoolWaves(i, t, scratch);  // su yüzeyi dalgası (base su kutusunun üstünde)
  }
  for (const auto& p : scratch) {
    r.setSurface(pbrOf(p.mat));
    if (p.rise != 0.0f) r.ramp(p.center, p.half, p.rise, colorOf(p.mat));
    else r.box(p.center, p.half, colorOf(p.mat));
  }
}

void drawRunnerModel(Renderer& r, Runner& runner, std::vector<SkinnedTri>& skin,
                     Pose pose, Vec3 location, float yaw, float dt, float speed) {
  int clip=clipFor(runner,pose);
  if(clip<0) clip=runner.clipRun>=0?runner.clipRun:runner.clipIdle;
  const float dur=clip>=0?std::max(0.01f,runner.model.clips[clip].duration):1.0f;
  if (clip!=runner.lastClip || pose!=runner.lastPose) {
    runner.previous=runner.displayed;
    runner.lastClip=clip;runner.lastPose=pose;
    runner.clipTime=runner.blendTime=0.0f;
  }
  dt=std::clamp(dt,0.0f,0.1f);
  const float rate=pose==Pose::Run?std::clamp(speed/12.0f,0.65f,1.8f):1.0f;
  runner.clipTime+=dt*rate;
  runner.blendTime+=dt;
  const bool loop=pose==Pose::Run || pose==Pose::Idle || pose==Pose::Swim;
  evaluateGlobals(runner.model,clip,loop?std::fmod(runner.clipTime,dur):std::min(runner.clipTime,dur),runner.globals);
  skinModel(runner.model,runner.globals,skin);
  // Ground the authored fallback only; imported user models retain their authored origin.
  if(runner.fallback && !skin.empty() && pose!=Pose::Swim && pose!=Pose::Fall) {
    float low=100.0f;
    for(const auto& tr:skin) for(auto p:tr.p) low=std::min(low,p.y);
    for(auto& tr:skin) for(auto& p:tr.p) p.y-=low;
  }
  float w=std::clamp(runner.blendTime/0.14f,0.0f,1.0f);
  w=w*w*(3.0f-2.0f*w);
  if(w<1.0f && runner.previous.size()==skin.size())
    for(size_t i=0;i<skin.size();++i) for(int j=0;j<3;++j) {
      skin[i].p[j]=runner.previous[i].p[j]*(1.0f-w)+skin[i].p[j]*w;
      skin[i].n[j]=normalize(runner.previous[i].n[j]*(1.0f-w)+skin[i].n[j]*w);
    }
  runner.displayed=skin;
  const float cs=std::cos(yaw),sn=std::sin(yaw);
  auto rot=[&](Vec3 v){ return Vec3{cs*v.x+sn*v.z,v.y,-sn*v.x+cs*v.z}; };
  for(const auto& st:skin) {
    const Vec3 p[3]={rot(st.p[0])+location,rot(st.p[1])+location,rot(st.p[2])+location};
    const Vec3 n[3]={rot(st.n[0]),rot(st.n[1]),rot(st.n[2])};
    r.setSurface(glbSurface(runner.model,st.material));
    r.tri(p,n,materialColor(runner.model,st.material,runner.variant));
  }
}

void drawPlayer(Renderer& r, const GameLogic& g, float t, Runner& runner,
                std::vector<SkinnedTri>& skin, CharacterAnimator& anim, float dt) {
  const float x = g.runnerX(), y = g.runnerY(), z = g.runnerZ();
  Pose pose = Pose::Run;
  if (z<runner.lastZ-0.1f) runner.resetAnimation();
  runner.lastZ=z;
  if (g.isDead()) {
    runner.deathAge+=dt;
    pose=g.airborne() || runner.deathAge>0.4f?Pose::Fall:Pose::Hit;
  }
  else if (g.airborne()) pose = Pose::Jump;
  else if (g.inWater()) pose = Pose::Swim;
  else if (g.isSliding()) pose = Pose::Slide;
  // Yükseklik: destek (zemin 0, çatı 4.5) + bağıl yükseklik. Poz iskeleti yalnızca
  // zıplamada bağıl yüksekliği kullanır; diğer durumlarda kök doğrudan kaydırılır.
  const float sup = g.supportAt(z);
  const float base = roofSurfaceAt(z);
  const float rel = y - base;

  r.setSurface(pbrOf(Material::Shadow));
  // Elliptical contact shadow follows the runner and expands during jumps.
  if (sup > kNoFloor * 0.5f && g.waterLevel() < 0.5f) {
    const float spread = 1.0f + 0.18f * std::max(0.0f, rel);
    const Vec3 center{x - 0.32f * (1.0f + std::max(0.0f,rel)), base + 0.018f, z - 0.18f * (1.0f + std::max(0.0f,rel))};
    const Vec3 normals[3] = {{0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
    for (int k = 0; k < 24; ++k) {
      const float a = 6.2831853f * k / 24.0f;
      const float b = 6.2831853f * (k + 1) / 24.0f;
      const Vec3 points[3] = {center,
        {center.x + 0.65f * spread * std::cos(a), center.y, center.z + 0.40f * spread * std::sin(a)},
        {center.x + 0.65f * spread * std::cos(b), center.y, center.z + 0.40f * spread * std::sin(b)}};
      r.tri(points, normals, colorOf(Material::Shadow));
    }
  }

  if (runner.ok) {
    drawRunnerModel(r,runner,skin,pose,{x,y,z},0.0f,dt,g.travelSpeed());
    return;
  }

  anim.setPose(pose);  // oyun durumu -> poz; geçişler animatörde yumuşatılır
  anim.update(dt);
  const float wl = g.waterLevel();
  if (wl > 0.02f && wl < 0.98f) {  // su geçişi: etrafa sıçrama damlaları
    for (int k = 0; k < 6; ++k) {
      const float a = static_cast<float>(k) * 1.05f + t * 7.0f;
      const float rad = 0.7f + 0.3f * std::sin(t * 9.0f + static_cast<float>(k));
      const float hgt = 0.05f + 0.35f * std::fabs(std::sin(t * 8.0f + static_cast<float>(k)));
      r.setSurface(pbrOf(Material::Water));
      r.box({x + rad * std::cos(a), -0.1f + hgt, z + rad * std::sin(a)}, {0.06f, 0.06f, 0.06f},
            colorOf(Material::Water));
    }
  }
  // Kulaç: suda faz zamana göre; karada adım mesafeye göre
  const float phase = g.inWater() ? t * 6.0f : z * 0.9f;
  for (const Part& p : anim.build(phase, 0.0f)) {
    r.setSurface(pbrOf(p.mat));
    const Vec3 center{x + p.center.x, p.center.y + y, z + p.center.z};
    if (p.mat == Material::Shoe) r.obox(center, p.half, p.pitch, colorOf(p.mat));
    else r.ellipsoid(center, p.half, p.pitch, colorOf(p.mat));
  }
}

// Bölgeye özgü engel malzemesi: tezgâh, kerpiç, taş, bakır, kaya...
Material obstacleMaterial(ObstacleKind k, Region r) {
  if (k == ObstacleKind::Overhead) return r == Region::Bakircilar ? Material::Copper : Material::Wood;
  if (k == ObstacleKind::Hurdle) {
    switch (r) {
      case Region::Carsi: return Material::Cloth;   // sepet/tezgâh
      case Region::Harran: return Material::Clay;   // küp
      case Region::Bakircilar: return Material::Copper;
      default: return Material::Wood;
    }
  }
  switch (r) {
    case Region::Balikligol: return Material::Wood;   // iskele/tahta
    case Region::Carsi: return Material::Wood;        // tezgâh
    case Region::Kale: return Material::Basalt;       // taş engel
    case Region::Gobeklitepe: return Material::Stone; // dikili taş
    case Region::Harran: return Material::Adobe;      // kerpiç duvar
    case Region::Halfeti: return Material::Wood;      // tekne çevresi
    case Region::GumrukHani: return Material::Stone;  // avlu eşyası
    case Region::Bakircilar: return Material::Copper; // dükkân tezgâhı
    case Region::Kizilkoyun: return Material::StoneDark; // kaya oluşumu
  }
  return Material::Clay;
}

void drawScene(Renderer& r, const GameLogic& g, float t, std::vector<Prim>& scratch,
               Runner& runner, std::vector<SkinnedTri>& skin, const QualityPreset& q,
               CharacterAnimator& anim, float dt) {
  const float z = g.runnerZ();
  const float weatherPhase = std::fmod(t, 80.0f);
  const bool raining = q.pbrDetail && weatherPhase > 50.0f;
  const float rainProgress = raining ? (weatherPhase - 50.0f) / 30.0f : 0.0f;
  const float wetness = raining ? (0.48f + 0.32f * std::sin(rainProgress * 3.14159265f)) : 0.0f;
  r.setWetness(wetness);
  r.setSurface(pbrOf(Material::Ground));
  r.box({0.0f, -0.8f, z + 60.0f}, {30.0f, 0.3f, 80.0f}, colorOf(Material::Ground));
  drawWorld(r, z, t, scratch, q);

  for (const auto& o : g.obstacles()) {
    if (o.z < z - 10.0f || o.z > z + 130.0f) continue;
    const float lx = GameLogic::laneX(o.lane);
    // Temas gölgesi (güneşin ters yönüne hafif kayık); Düşük kalitede kapalı.
    if (q.pbrDetail && g.zoneAt(o.z) != ZoneKind::Swim) {
      const float sup = g.supportAt(o.z);
      const Color pave = colorOf(Material::Pavement);
      r.setSurface(pbrOf(Material::Shadow));
      r.box({lx-0.12f, (sup > 1.0f ? sup : 0.0f)+0.008f, o.z-0.10f}, {1.02f,0.006f,0.58f},
            {pave.r*0.55f, pave.g*0.52f, pave.b*0.52f});
    }
    const Color col = colorOf(obstacleMaterial(o.kind, o.region));
    r.setSurface(pbrOf(obstacleMaterial(o.kind, o.region)));
    switch (o.kind) {
      case ObstacleKind::Block:
        if (g.zoneAt(o.z) == ZoneKind::Swim)  // floating obstacle only in swim zones
          r.box({lx, 0.15f, o.z}, {1.0f, 0.15f, 0.6f}, col);
        else {
          r.setSurface(pbrOf(Material::Wood));
          r.box({lx, 1.2f, o.z}, {0.94f, 1.2f, 0.5f}, {0.48f, 0.29f, 0.14f});
          for (int j = 0; j < 5; ++j)
            r.box({lx - 0.75f + j * 0.375f, 1.2f, o.z - 0.505f},
                  {0.18f, 1.10f, 0.025f}, {0.62f, 0.40f, 0.21f});
          for (float side : {-1.0f, 1.0f}) {
            r.box({lx + side * 0.86f, 1.2f, o.z - 0.55f}, {0.08f, 1.2f, 0.05f}, col);
            r.box({lx, 1.2f + side * 1.10f, o.z - 0.55f}, {0.94f, 0.09f, 0.05f}, col);
          }
        }
        break;
      case ObstacleKind::Hurdle: {
        r.box({lx, 0.4f, o.z}, {1.0f, 0.4f, 0.25f}, col);
        // Raised side supports, worn top edge and region-colored end caps.
        r.setSurface(pbrOf(Material::Wood));
        for (float side : {-1.0f,1.0f}) {
          r.box({lx+side*0.88f,0.48f,o.z},{0.10f,0.48f,0.31f},
                {0.32f,0.20f,0.10f});
          r.box({lx+side*0.88f,0.96f,o.z},{0.14f,0.06f,0.34f},
                {0.62f,0.43f,0.24f});
        }
        if (o.region==Region::Harran) {
          r.setSurface(pbrOf(Material::Clay));
          r.box({lx,0.42f,o.z},{0.72f,0.42f,0.24f},{0.66f,0.43f,0.25f});
          r.box({lx,0.87f,o.z},{0.54f,0.05f,0.21f},{0.79f,0.58f,0.34f});
        }
        break;
      }
      case ObstacleKind::Overhead:
        r.box({lx, 2.0f, o.z}, {1.0f, 0.2f, 0.3f}, col);
        r.setSurface(pbrOf(Material::Wood));
        for (float side : {-1.0f,1.0f}) {
          r.box({lx+side*0.83f,1.05f,o.z},{0.10f,1.05f,0.12f},
                {0.35f,0.22f,0.11f});
          r.box({lx+side*0.83f,2.22f,o.z},{0.16f,0.08f,0.20f},
                {0.68f,0.48f,0.25f});
        }
        break;
    }
  }
  for (const auto& b : g.boosts()) {
    if (b.taken || b.z < z - 10.0f || b.z > z + 130.0f) continue;
    r.setSurface(pbrOf(Material::Kofte));
    r.box({GameLogic::laneX(b.lane), 0.6f, b.z}, {0.25f, 0.2f, 0.25f}, colorOf(Material::Kofte));
  }
  for (const auto& c : g.coins()) {
    if (c.taken || c.z < z - 10.0f || c.z > z + 130.0f) continue;
    const float bob = 1.0f + 0.15f * std::sin(t * 3.0f + c.z);
    r.setSurface(pbrOf(Material::Gold));
    const float angle = t * 3.0f + c.z * 0.12f;
    const float cx = GameLogic::laneX(c.lane);
    const float floor = g.supportAt(c.z);
    const float cy = bob + (floor > kNoFloor * 0.5f ? floor : kRoofHeight);
    const Vec3 normal{std::sin(angle), 0.0f, std::cos(angle)};
    for (int face : {-1, 1}) {
      const Vec3 n{normal.x * face, 0.0f, normal.z * face};
      const Vec3 center{cx + n.x * 0.055f, cy, c.z + n.z * 0.055f};
      const Vec3 normals[3] = {n,n,n};
      for (int k = 0; k < 20; ++k) {
        const float a = k * 6.2831853f / 20.0f;
        const float b = (k + 1) * 6.2831853f / 20.0f;
        const Vec3 points[3] = {center,
          {center.x + 0.32f * std::cos(a) * std::cos(angle), cy + 0.32f * std::sin(a), center.z - 0.32f * std::cos(a) * std::sin(angle)},
          {center.x + 0.32f * std::cos(b) * std::cos(angle), cy + 0.32f * std::sin(b), center.z - 0.32f * std::cos(b) * std::sin(angle)}};
        r.tri(points, normals, colorOf(Material::Gold));
      }
    }
  }
  drawPlayer(r, g, t, runner, skin, anim, dt);
  // Periodic light showers; keep the sky clear for most of a run.
  if (raining)
    r.rain(Vec3{0.0f, 0.0f, z}, t, 54);
}

std::string savePath() {
  char* pref = SDL_GetPrefPath("UrfaStudio", "UrfaKosusu");
  std::string base = pref ? pref : "";
  if (pref) SDL_free(pref);
  return base + "save.txt";
}

RunStats makeRunStats(const GameLogic& g) {
  return {g.score(), g.goldEarned(), static_cast<int>(g.runnerZ()),
          g.boostsCollected(), g.slidesDone()};
}
// ---- Metin ve düğme çizimi (bitmap font, dikdörtgen olarak) ----
std::vector<ui::TextQuad> gQuads;

void drawText(Renderer& r, const char* s, float x, float y, float sc, Color c) {
  gQuads.clear();
  ui::appendText(gQuads, s, x, y, sc);
  for (const auto& q : gQuads)
    r.box({q.x + q.w * 0.5f, q.y + q.h * 0.5f, 0.0f}, {q.w * 0.5f, q.h * 0.5f, 0.5f}, c);
}

void drawTextCentered(Renderer& r, const char* s, float cx, float y, float sc, Color c) {
  drawText(r, s, cx - ui::textWidth(s, sc) * 0.5f, y, sc, c);
}

void drawRect(Renderer& r, float x, float y, float w, float h, Color c) {
  r.box({x + w * 0.5f, y + h * 0.5f, 0.0f}, {w * 0.5f, h * 0.5f, 0.5f}, c);
}

const Color kCream{0.98f, 0.93f, 0.82f};
const Color kGold{1.00f, 0.80f, 0.20f};
const Color kPanel{0.085f, 0.135f, 0.155f};
const Color kAccent{0.12f, 0.29f, 0.32f};
const Color kDisabled{0.30f, 0.28f, 0.26f};

// Görev adları (kimlik -> Türkçe metin)
const char* missionTitle(const std::string& id) {
  if (id == "gold_100") return "100 ALTIN TOPLA";
  if (id == "distance_1000") return "1000 METRE KOŞ";
  if (id == "boost_3") return "3 ÇİĞ KÖFTE TOPLA";
  if (id == "slide_20") return "20 KEZ KAY";
  return "GÖREV";
}

void drawButton(Renderer& r, const ui::Button& b, Color panel, const char* tag) {
  const bool primary = b.id == ui::MenuId::Play;
  const Color rim = !b.enabled ? kDisabled : (primary ? kGold : Color{0.32f, 0.58f, 0.56f});
  const Color fill = !b.enabled ? kDisabled : (primary ? Color{0.40f, 0.13f, 0.08f} : panel);
  drawRect(r, b.x, b.y, b.w, b.h, rim);
  drawRect(r, b.x + 3.0f, b.y + 3.0f, b.w - 6.0f, b.h - 6.0f, fill);
  drawRect(r, b.x + 9.0f, b.y + 10.0f, 5.0f, b.h - 20.0f,
           b.enabled ? (primary ? kGold : Color{0.28f, 0.67f, 0.62f}) : kDisabled);

  const float widthAtOne = std::max(1.0f, ui::textWidth(b.label, 1.0f));
  const float labelScale = std::min(4.0f, std::max(1.0f, (b.w - 34.0f) / widthAtOne));
  const float labelHeight = 7.0f * labelScale;
  drawTextCentered(r, b.label, b.x + b.w * 0.5f, b.y + (b.h - labelHeight) * 0.5f,
                   labelScale, b.enabled ? kCream : Color{0.72f, 0.69f, 0.65f});
  if (tag) drawText(r, tag, b.x + b.w - ui::textWidth(tag, 1.5f) - 8.0f, b.y + b.h - 12.0f, 1.5f, kGold);
}

}  // namespace

int main(int, char**) {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::fprintf(stderr, "SDL_Init hata: %s\n", SDL_GetError());
    return 1;
  }

  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#if defined(__ANDROID__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#endif

  SDL_Window* window = SDL_CreateWindow("URFA KOSUSU", 540, 960,
                                        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
  if (!window) {
    std::fprintf(stderr, "Pencere hata: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  SDL_GLContext ctx = SDL_GL_CreateContext(window);
  if (!ctx) {
    std::fprintf(stderr, "GL baglam hata: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }
  SDL_GL_SetSwapInterval(1);

  Renderer renderer;
  if (!renderer.init()) {
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }

  // Kayıt
  const std::string savefile = savePath();
  SaveData save = defaultSave();
  std::string savedText;
  if (readTextFile(savefile, savedText)) deserialize(savedText, save);

  Runner runner;
  loadRunner(runner);

  GameLogic game(2024u);
  ScreenFlow flow;
  RegionBanner banner;
  CharacterAnimator anim;
  CameraRig camRig;
  std::vector<HudRect> hudRects;      // son karedeki HUD yerleşimi (dokunma için)
  std::vector<ui::Button> menuButtons;
  std::vector<Prim> scratch;
  scratch.reserve(512);
  std::vector<SkinnedTri> skinScratch;

  bool running = true;
  bool appPaused = false;  // uygulama arka planda
  bool pointerDown = false;
  float px0 = 0.0f, py0 = 0.0f;
  float elapsed = 0.0f;
  float splashLeft = 1.6f;
  float W = 540.0f, H = 960.0f;
  int lastRegion = -1;
  Uint64 last = SDL_GetTicksNS();
  int frame = 0;
  char title[128];

  auto savePathNow = [&]() { writeTextFile(savefile, serialize(save)); };
  auto startRun = [&]() {
    game.reset();
    runner.resetAnimation();
    anim=CharacterAnimator{};
    camRig = CameraRig{};
    const RunnerSpec& rs = selectedRunner(save);
    game.setRunnerModifiers(rs.speedMul, rs.coinMul);
    lastRegion = -1;
    flow.go(Screen::Playing);
  };
  auto toMenu = [&]() { flow.go(Screen::MainMenu); };
  auto inside = [](const ui::Button& b, float x, float y) {
    return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h;
  };

  // Dokunma: önce ekrana göre düğmeler; oyunda kaydırma
  auto pointerUp = [&](float x, float y) {
    const float dx = x - px0, dy = y - py0;
    const bool tap = std::fabs(dx) < 40.0f && std::fabs(dy) < 40.0f;
    switch (flow.current()) {
      case Screen::Splash:
        flow.go(Screen::MainMenu);
        return;
      case Screen::MainMenu: {
        const ui::MenuId id = ui::hitMenu(menuButtons, x, y);
        if (id == ui::MenuId::Play) startRun();
        else if (id == ui::MenuId::Missions) flow.go(Screen::Missions);
        else if (id == ui::MenuId::Settings) flow.go(Screen::Settings);
        else if (id == ui::MenuId::Records) flow.go(Screen::Records);
        else if (id == ui::MenuId::Characters) flow.go(Screen::Characters);
        else if (id == ui::MenuId::Shop) flow.go(Screen::Shop);
        else if (id == ui::MenuId::Collection) flow.go(Screen::Collection);
        else
          for (const auto& b : menuButtons)
            if (!b.enabled && inside(b, x, y)) banner.show("YAKINDA");
        return;
      }
      case Screen::Missions: {
        const auto back = ui::layoutBack(W, H);
        if (ui::hitMenu(back, x, y) == ui::MenuId::Back) { toMenu(); return; }
        const auto mb = ui::layoutMissions(save, W, H);
        const ui::MenuId id = ui::hitMenu(mb, x, y);
        const int idx = static_cast<int>(id) - static_cast<int>(ui::MenuId::ClaimBase);
        if (idx >= 0 && idx < static_cast<int>(save.missions.size())) {
          if (claimMission(save, save.missions[idx].id)) savePathNow();
        }
        return;
      }
      case Screen::Settings: {
        const auto back = ui::layoutBack(W, H);
        if (ui::hitMenu(back, x, y) == ui::MenuId::Back) { toMenu(); return; }
        const ui::MenuId id = ui::hitMenu(ui::layoutSettings(W, H), x, y);
        if (id == ui::MenuId::QualityLow) save.quality = Quality::Low;
        else if (id == ui::MenuId::QualityMedium) save.quality = Quality::Medium;
        else if (id == ui::MenuId::QualityHigh) save.quality = Quality::High;
        if (id != ui::MenuId::None) savePathNow();
        return;
      }
      case Screen::Characters: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) { toMenu(); return; }
        const ui::MenuId id = ui::hitMenu(ui::layoutRunners(save, W, H), x, y);
        const int idx = static_cast<int>(id) - static_cast<int>(ui::MenuId::RunnerBase);
        if (idx >= 0 && idx < runnerCount() && selectRunner(save, idx)) savePathNow();
        return;
      }
      case Screen::Shop: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) { toMenu(); return; }
        const ui::MenuId id = ui::hitMenu(ui::layoutShop(save, W, H), x, y);
        const int idx = static_cast<int>(id) - static_cast<int>(ui::MenuId::BuyBase);
        if (idx >= 0 && idx < runnerCount() && buyRunner(save, idx)) savePathNow();
        return;
      }
      case Screen::Collection: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) toMenu();
        return;
      }
      case Screen::Records: {
        if (ui::hitMenu(ui::layoutBack(W, H), x, y) == ui::MenuId::Back) toMenu();
        return;
      }
      case Screen::Playing: {
        if (hitButton(hudRects, x, y) == ButtonId::Pause) {
          game.togglePause();
          flow.go(Screen::Paused);
          return;
        }
        if (tap) return;
        game.onSwipe(dx, dy);
        return;
      }
      case Screen::Paused: {
        const ButtonId b = hitButton(hudRects, x, y);
        if (b == ButtonId::Resume) { game.togglePause(); flow.go(Screen::Playing); }
        else if (b == ButtonId::Restart) startRun();
        else if (b == ButtonId::Menu) { game.reset(); toMenu(); }
        return;
      }
      case Screen::GameOver: {
        const ButtonId b = hitButton(hudRects, x, y);
        if (b == ButtonId::Restart) startRun();
        else if (b == ButtonId::Menu) toMenu();
        return;
      }
      default:
        return;
    }
  };

  while (running) {
    const Uint64 frameStart = SDL_GetTicksNS();
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    W = static_cast<float>(w);
    H = static_cast<float>(h);

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      const Screen cur = flow.current();
      switch (e.type) {
        case SDL_EVENT_QUIT:
          running = false;
          break;
        case SDL_EVENT_WILL_ENTER_BACKGROUND:
          appPaused = true;
          break;
        case SDL_EVENT_DID_ENTER_FOREGROUND:
          // GL bağlamı arka planda kaybolmuş olabilir: nesneleri yeniden kur.
          appPaused = false;
          last = SDL_GetTicksNS();
          if (!renderer.init()) { running = false; appPaused = true; }
          break;
        case SDL_EVENT_KEY_DOWN: {
          const SDL_Keycode k = e.key.key;
          if (cur == Screen::Playing) {
            if (k == SDLK_LEFT) game.onMoveLeft();
            else if (k == SDLK_RIGHT) game.onMoveRight();
            else if (k == SDLK_UP || k == SDLK_SPACE) game.onJump();
            else if (k == SDLK_DOWN) game.onSlide();
            else if (k == SDLK_P || k == SDLK_ESCAPE) { game.togglePause(); flow.go(Screen::Paused); }
          } else if (cur == Screen::Paused) {
            if (k == SDLK_P || k == SDLK_ESCAPE) { game.togglePause(); flow.go(Screen::Playing); }
            else if (k == SDLK_R) startRun();
          } else if (cur == Screen::GameOver) {
            if (k == SDLK_R) startRun();
            else if (k == SDLK_ESCAPE) toMenu();
          } else if (cur != Screen::MainMenu && cur != Screen::Splash) {
            if (k == SDLK_ESCAPE) toMenu();
          }
          break;
        }
        case SDL_EVENT_FINGER_DOWN:
          pointerDown = true;
          px0 = e.tfinger.x * W;
          py0 = e.tfinger.y * H;
          break;
        case SDL_EVENT_FINGER_UP:
          if (pointerDown) pointerUp(e.tfinger.x * W, e.tfinger.y * H);
          pointerDown = false;
          break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
          // Dokunmadan üretilen fare olaylarını yoksay (çift işlemeyi önler)
          if (e.button.which == SDL_TOUCH_MOUSEID) break;
          pointerDown = true;
          px0 = e.button.x;
          py0 = e.button.y;
          break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
          if (e.button.which == SDL_TOUCH_MOUSEID) break;
          if (pointerDown) pointerUp(e.button.x, e.button.y);
          pointerDown = false;
          break;
        default:
          break;
      }
    }

    if (appPaused) {
      SDL_Delay(100);
      continue;
    }
    const Uint64 now = SDL_GetTicksNS();
    const float dt = static_cast<float>(now - last) * 1e-9f;
    last = now;
    elapsed += dt;
    banner.update(dt);

    // Ekran mantığı
    const Screen cur = flow.current();
    if (cur == Screen::Splash) {
      splashLeft -= dt;
      if (splashLeft <= 0.0f) flow.go(Screen::MainMenu);
    }
    if (cur == Screen::Playing) {
      game.update(dt);
      if (game.isDead()) {  // ölüm: koşu sonucu kaydı (bir kez), ölüm ekranı
        applyRun(save, makeRunStats(game));
        savePathNow();
        flow.go(Screen::GameOver);
      }
      const int region = static_cast<int>(regionOf(chunkAt(game.runnerZ())));
      if (region != lastRegion) {
        if (lastRegion >= 0) banner.show(regionName(static_cast<Region>(region)));
        lastRegion = region;
      }
    }
    runner.variant=save.selectedRunner;
    const QualityPreset preset = presetFor(save.quality);
    renderer.setDetail(preset.pbrDetail);
    renderer.setBloom(preset.pbrDetail);
    menuButtons = ui::layoutMainMenu(W, H);

    // Çizim: dünya ekranları 3D sahne + HUD; menüler düz arka plan
    const Screen now2 = flow.current();
    const bool worldScreen = now2 == Screen::Playing || now2 == Screen::Paused || now2 == Screen::GameOver;
    renderer.resize(w, h);
    if (worldScreen) {
      CameraInput cin{game.runnerX(), game.runnerY(), game.runnerZ(), game.waterLevel(),
                      roofSurfaceAt(game.runnerZ()) / kRoofHeight};
      updateCamera(camRig, cin, dt);
      camRig.eye.y=std::max(camRig.eye.y,roofSurfaceAt(camRig.eye.z)+1.1f);
      renderer.beginFrame(camRig.eye, camRig.target, Color{0.48f, 0.72f, 0.94f});
      drawScene(renderer, game, elapsed, scratch, runner, skinScratch, preset, anim, dt);
    } else {
      renderer.beginFrame(Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 0.0f, 1.0f}, Color{0.055f, 0.080f, 0.095f});
    }
    renderer.endFrame();

    // Arayüz katmanı
    renderer.beginOverlay(w, h);
    if (now2 == Screen::Splash) {
      drawRect(renderer, 0, H * 0.25f, W, H * 0.3f, kPanel);
      drawTextCentered(renderer, ui::kTitle, W * 0.5f, H * 0.32f, 6.0f, kGold);
      drawTextCentered(renderer, ui::kSubtitle, W * 0.5f, H * 0.32f + 60.0f, 3.0f, kCream);
      drawTextCentered(renderer, "DOKUNUN", W * 0.5f, H * 0.7f, 2.5f, kCream);
    } else if (now2 == Screen::MainMenu) {
      // Dark petroleum backdrop, framed regional title and a clear primary action.
      drawRect(renderer, 0.0f, 0.0f, W, H, Color{0.055f, 0.080f, 0.095f});
      drawRect(renderer, W * 0.06f, H * 0.055f, W * 0.88f, H * 0.215f, kPanel);
      drawRect(renderer, W * 0.12f, H * 0.255f, W * 0.76f, 3.0f, kGold);

      const float titleScale = std::min(5.0f, (W * 0.80f) /
          std::max(1.0f, ui::textWidth(ui::kTitle, 1.0f)));
      drawTextCentered(renderer, ui::kTitle, W * 0.5f, H * 0.105f, titleScale, kGold);
      drawTextCentered(renderer, ui::kSubtitle, W * 0.5f, H * 0.105f + 52.0f, 3.0f, kCream);
      const char* strapline = "SANLIURFA'NIN SOKAKLARINDA MACERA";
      const float strapScale = std::min(1.55f, (W * 0.86f) /
          std::max(1.0f, ui::textWidth(strapline, 1.0f)));
      drawTextCentered(renderer, strapline, W * 0.5f, H * 0.225f, strapScale, kCream);

      for (const auto& b : menuButtons) drawButton(renderer, b, kAccent, b.enabled ? nullptr : "YAKINDA");

      const char* controls = "SOL / SAG: SERIT  |  YUKARI: ZIPLA  |  ASAGI: KAY";
      const float controlsScale = std::min(1.55f, (W * 0.92f) /
          std::max(1.0f, ui::textWidth(controls, 1.0f)));
      drawTextCentered(renderer, controls, W * 0.5f, H * 0.795f, controlsScale, kCream);

      std::snprintf(title, sizeof(title), "ALTIN %d     REKOR %d", save.gold, save.highScore);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.90f, 2.3f, kGold);
    } else if (now2 == Screen::Missions) {
      drawTextCentered(renderer, "GÖREVLER", W * 0.5f, H * 0.12f, 4.5f, kGold);
      float y = H * 0.34f;
      for (size_t i = 0; i < save.missions.size(); ++i) {
        const Mission& m = save.missions[i];
        drawText(renderer, missionTitle(m.id), W * 0.08f, y, 2.5f, kCream);
        std::snprintf(title, sizeof(title), "%d / %d", m.progress, m.target);
        drawText(renderer, title, W * 0.08f, y + 26.0f, 2.2f, kGold);
        y += 90.0f;
      }
      for (const auto& b : ui::layoutMissions(save, W, H)) drawButton(renderer, b, kAccent, nullptr);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Settings) {
      drawTextCentered(renderer, "AYARLAR", W * 0.5f, H * 0.12f, 4.5f, kGold);
      drawTextCentered(renderer, "GRAFİK KALİTESİ", W * 0.5f, H * 0.32f, 2.5f, kCream);
      const auto qs = ui::layoutSettings(W, H);
      for (const auto& b : qs) drawButton(renderer, b, kAccent, nullptr);
      const char* cur_q = save.quality == Quality::Low ? "DÜŞÜK" : save.quality == Quality::Medium ? "ORTA" : "YÜKSEK";
      std::snprintf(title, sizeof(title), "SEÇİLİ: %s", cur_q);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.56f, 2.5f, kGold);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Characters) {
      drawTextCentered(renderer, "KARAKTERLER", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "SEÇİLİ: %s", selectedRunner(save).name);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.26f, 2.4f, kCream);
      for (const auto& b : ui::layoutRunners(save, W, H)) {
        drawButton(renderer, b, kAccent, nullptr);
      }
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Shop) {
      drawTextCentered(renderer, "MAĞAZA", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "ALTIN %d", save.gold);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.24f, 2.8f, kCream);
      std::snprintf(title, sizeof(title), "YÜZÜCÜ %d  -  MUHAFIZ %d ALTIN", runnerSpec(1).cost, runnerSpec(2).cost);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.84f, 1.8f, kGold);
      for (const auto& b : ui::layoutShop(save, W, H)) drawButton(renderer, b, kAccent, nullptr);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Collection) {
      drawTextCentered(renderer, "KOLEKSİYON", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "KOŞUCU %d / %d", ownedRunnerCount(save), runnerCount());
      drawTextCentered(renderer, title, W * 0.5f, H * 0.26f, 2.8f, kCream);
      for (int i = 0; i < runnerCount(); ++i) {
        const bool owned = isRunnerOwned(save, i);
        drawTextCentered(renderer, runnerSpec(i).name, W * 0.5f, H * 0.36f + i * 72.0f, 2.4f,
                         owned ? kCream : Color{0.55f, 0.52f, 0.5f});
        drawTextCentered(renderer, owned ? "SAHİP" : "KİLİTLİ", W * 0.5f, H * 0.36f + i * 72.0f + 34.0f,
                         2.0f, owned ? kGold : Color{0.55f, 0.52f, 0.5f});
      }
      std::snprintf(title, sizeof(title), "EN YÜKSEK SKOR %d", save.highScore);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.72f, 2.6f, kCream);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else if (now2 == Screen::Records) {
      drawTextCentered(renderer, "REKORLAR", W * 0.5f, H * 0.12f, 4.5f, kGold);
      std::snprintf(title, sizeof(title), "EN YÜKSEK SKOR %d", save.highScore);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.34f, 2.8f, kCream);
      std::snprintf(title, sizeof(title), "KOŞU SAYISI %d", save.runs);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.42f, 2.8f, kCream);
      std::snprintf(title, sizeof(title), "ALTIN %d", save.gold);
      drawTextCentered(renderer, title, W * 0.5f, H * 0.50f, 2.8f, kCream);
      drawButton(renderer, ui::layoutBack(W, H)[0], kAccent, nullptr);
    } else {
      // Oyun ekranları: HUD çubukları ve düğmeler
      HudState hs{};
      hs.score = game.score();
      hs.gold = game.coinsCollected();
      hs.isot = save.isot;
      hs.swimGauge = game.waterLevel();
      hs.swimming = game.inWater();
      hs.paused = game.isPaused();
      hs.dead = game.isDead();
      hs.region = regionName(regionOf(chunkAt(game.runnerZ())));
      hs.highScore = save.highScore;
      hudRects = layoutHud(hs, W, H);
      for (const HudRect& q : hudRects) {
        if (q.kind == HudKind::Panel) drawRect(renderer, q.x, q.y, q.w, q.h, kPanel);
        else if (q.kind == HudKind::BarBg) drawRect(renderer, q.x, q.y, q.w, q.h, Color{0.25f, 0.20f, 0.15f});
        else if (q.kind == HudKind::BarFill) drawRect(renderer, q.x, q.y, q.w, q.h, Color{0.90f, 0.60f, 0.20f});
        else if (q.kind == HudKind::Icon) drawRect(renderer, q.x, q.y, q.w, q.h, kGold);
        else if (q.kind == HudKind::Button) {
          const bool primary = q.button == ButtonId::Resume || (hs.dead && q.button == ButtonId::Restart);
          drawRect(renderer, q.x, q.y, q.w, q.h, primary ? kGold : Color{0.32f, 0.58f, 0.56f});
          drawRect(renderer, q.x + 2.0f, q.y + 2.0f, q.w - 4.0f, q.h - 4.0f,
                   primary ? Color{0.40f, 0.13f, 0.08f} : kPanel);
          const char* label = q.button == ButtonId::Pause ? "II"
                              : q.button == ButtonId::Resume ? "DEVAM ET"
                              : q.button == ButtonId::Restart ? "YENİDEN BAŞLA" : "ANA MENÜ";
          drawTextCentered(renderer, label, q.x + q.w * 0.5f, q.y + q.h * 0.5f - 14.0f,
                           3.0f, kCream);
        }
      }
      for (const HudText& t : layoutHudText(hs, W, H)) {
        const bool titleLine = t.scale >= 4.0f;
        drawText(renderer, t.str(), t.x, t.y, t.scale, titleLine ? kGold : kCream);
      }
      if (banner.visible()) {
        const float a = banner.alpha();
        drawTextCentered(renderer, banner.text(), W * 0.5f, H * 0.2f, 3.5f,
                         Color{kGold.r * a, kGold.g * a, kGold.b * a});
      }
    }
    renderer.endOverlay();
    SDL_GL_SwapWindow(window);

    if (++frame % 30 == 0) {
      std::snprintf(title, sizeof(title), "URFA KOSUSU - Skor %d - Rekor %d", game.score(), save.highScore);
      SDL_SetWindowTitle(window, title);
    }

    // Kare hızı sınırı: pil ve ısınma için hedef kare süresine kadar bekle
    const uint32_t waitMs = frameDelayMs(SDL_GetTicksNS() - frameStart, targetFpsFor(save.quality));
    if (waitMs > 0) SDL_Delay(waitMs);
  }

  renderer.shutdown();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
