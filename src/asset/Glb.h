#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../game/Math.h"

namespace urfa {

// glTF 2.0 / GLB yükleyici. Yalnızca TRIANGLES (mode 4), LINEAR kanal interpolasyonu.
// Dokular (PNG/JPG) çözülmez; yalnızca indeksleri ve URI'leri saklanır.

struct SkinVertex {
  float pos[3];
  float nrm[3];
  float uv[2];
  float uv1[2];
  float tangent[4];  // glTF TANGENT: xyz + handedness
  uint16_t joints[4];
  float weights[4];
};

struct Primitive {
  std::vector<SkinVertex> verts;
  std::vector<uint32_t> indices;
  int material = -1;
};

struct Mesh {
  std::vector<Primitive> prims;
};

// PBR metalik/pürüzlük parametreleri. Doku indeksleri -1 ise doku yok.
struct MaterialInfo {
  std::string name;
  float base[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  float metallic = 1.0f;
  float roughness = 1.0f;
  int baseTexture = -1;
  int normalTexture = -1;
  int normalTexCoord = 0;  // glTF normalTexture.texCoord
  float normalScale = 1.0f;  // glTF normalTexture.scale
};

struct Node {
  std::string name;
  int parent = -1;
  float t[3] = {0.0f, 0.0f, 0.0f};
  float r[4] = {0.0f, 0.0f, 0.0f, 1.0f};
  float s[3] = {1.0f, 1.0f, 1.0f};
  int mesh = -1;
  int skin = -1;
  bool hasMatrix = false;  // glTF "matrix" (column-major 4x4); varsa TRS yerine kullanılır
  float mat[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
};

struct Skin {
  std::vector<int> joints;  // düğüm indeksleri
  std::vector<Mat4> invBind;
};

struct Channel {
  int node = -1;
  int path = 0;   // 0 translation, 1 rotation, 2 scale
  int comps = 3;  // rotation için 4
  bool step = false;  // interpolation "STEP" ise true; aksi halde LINEAR
  std::vector<float> times;
  std::vector<float> values;  // times.size() * comps
};

struct Clip {
  std::string name;
  float duration = 0.0f;
  std::vector<Channel> channels;
};

struct ModelData {
  std::vector<Node> nodes;
  std::vector<Mesh> meshes;
  std::vector<Skin> skins;
  std::vector<MaterialInfo> materials;
  std::vector<Clip> clips;
  std::vector<std::string> imageUris;  // çözülmeyen doku kaynakları
};

// Skinning sonucu üçgen (model uzayı).
struct SkinnedTri {
  Vec3 p[3];
  Vec3 n[3];
  int material;
};

bool loadGlb(const std::vector<uint8_t>& data, ModelData& out, std::string& err);
bool readFile(const std::string& path, std::vector<uint8_t>& out);
int findClip(const ModelData& m, const std::string& name);

// Verilen klip ve zamanda her düğümün dünya matrisini hesaplar. clip < 0 ise bağlama pozu.
void evaluateGlobals(const ModelData& m, int clip, float t, std::vector<Mat4>& globals);
// Tüm mesh'leri globals ile skin'leyip üçgen listesi üretir.
void skinModel(const ModelData& m, const std::vector<Mat4>& globals, std::vector<SkinnedTri>& out);

}  // namespace urfa
