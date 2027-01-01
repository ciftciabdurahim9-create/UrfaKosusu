#include "Glb.h"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstring>
#include "Json.h"

namespace urfa {
namespace {

uint32_t rd32(const uint8_t* p) {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
         (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

int compsOf(const std::string& type) {
  if (type == "SCALAR") return 1;
  if (type == "VEC2") return 2;
  if (type == "VEC3") return 3;
  if (type == "VEC4" || type == "MAT2") return 4;
  if (type == "MAT4") return 16;
  return 0;
}

int sizeOf(int ctype) {
  switch (ctype) {
    case 5120: case 5121: return 1;
    case 5122: case 5123: return 2;
    case 5125: case 5126: return 4;
    default: return 0;
  }
}

// Ham bufferView okuyucu: bin'den count elemanı (comps bileşen) okur.
// strideOverride > 0 ise bufferView'un byteStride'i yerine kullanılır (sparse değerleri sıkı paketlidir).
bool readView(const json::Value& root, const std::vector<uint8_t>& bin, int bvIdx, long long extraOffset,
              int count, int ctype, bool norm, int comps, long long strideOverride,
              std::vector<float>& out, std::string& err) {
  const int csize = sizeOf(ctype);
  if (comps == 0 || csize == 0 || count < 0) {
    err = "desteklenmeyen accessor tipi";
    return false;
  }
  out.assign(static_cast<size_t>(count) * comps, 0.0f);
  if (count == 0) return true;
  const json::Value* bvs = root.find("bufferViews");
  if (!bvs || bvIdx < 0 || bvIdx >= static_cast<int>(bvs->arr.size())) {
    err = "bufferView bulunamadi";
    return false;
  }
  const json::Value& bv = bvs->arr[bvIdx];
  const long long base = static_cast<long long>(bv.intOr("byteOffset", 0)) + extraOffset;
  const long long stride = strideOverride > 0 ? strideOverride : bv.intOr("byteStride", csize * comps);
  const long long need = base + (static_cast<long long>(count) - 1) * stride + static_cast<long long>(comps) * csize;
  if (base < 0 || stride < csize * comps || need > static_cast<long long>(bin.size())) {
    err = "accessor veri sinirlarinin disinda";
    return false;
  }
  for (int i = 0; i < count; ++i) {
    for (int c = 0; c < comps; ++c) {
      const uint8_t* src = bin.data() + base + i * stride + c * csize;
      float v = 0.0f;
      switch (ctype) {
        case 5126: std::memcpy(&v, src, 4); break;
        case 5121: v = src[0]; if (norm) v /= 255.0f; break;
        case 5120: v = static_cast<int8_t>(src[0]); if (norm) v = std::max(v / 127.0f, -1.0f); break;
        case 5123: { uint16_t u; std::memcpy(&u, src, 2); v = u; if (norm) v /= 65535.0f; break; }
        case 5122: { int16_t u; std::memcpy(&u, src, 2); v = u; if (norm) v = std::max(v / 32767.0f, -1.0f); break; }
        case 5125: { uint32_t u; std::memcpy(&u, src, 4); v = static_cast<float>(u); break; }
        default: break;
      }
      out[static_cast<size_t>(i) * comps + c] = v;
    }
  }
  return true;
}

// Sparse accessor: dense taban üzerine indeksli değerleri yazar (glTF 2.0, bölüm 3.6.2.3).
bool applySparse(const json::Value& root, const std::vector<uint8_t>& bin, const json::Value& sp, int count,
                 int ctype, bool norm, int comps, std::vector<float>& out, std::string& err) {
  const int n = sp.intOr("count", 0);
  const json::Value* si = sp.find("indices");
  const json::Value* sv = sp.find("values");
  if (!si || !sv || n < 0) {
    err = "sparse tanimi eksik";
    return false;
  }
  const int itype = si->intOr("componentType", 0);
  std::vector<float> idx, val;
  if (!readView(root, bin, si->intOr("bufferView", -1), si->intOr("byteOffset", 0), n, itype, false, 1,
                sizeOf(itype), idx, err))
    return false;
  if (!readView(root, bin, sv->intOr("bufferView", -1), sv->intOr("byteOffset", 0), n, ctype, norm, comps,
                sizeOf(ctype) * comps, val, err))
    return false;
  for (int k = 0; k < n; ++k) {
    const float fi = idx[static_cast<size_t>(k)];
    if (!(fi >= 0.0f) || fi >= static_cast<float>(count)) {
      err = "sparse indeks sinir disi";
      return false;
    }
    const size_t t = static_cast<size_t>(fi);
    for (int c = 0; c < comps; ++c)
      out[t * comps + c] = val[static_cast<size_t>(k) * comps + c];
  }
  return true;
}

// Herhangi bir sayısal accessor'ı float olarak okur (stride, normalized ve sparse dahil).
bool readAccessor(const json::Value& root, const std::vector<uint8_t>& bin, int idx,
                  std::vector<float>& out, int& comps, std::string& err) {
  const json::Value* accs = root.find("accessors");
  if (!accs || idx < 0 || idx >= static_cast<int>(accs->arr.size())) {
    err = "accessor bulunamadi";
    return false;
  }
  const json::Value& a = accs->arr[idx];
  const int count = a.intOr("count", 0);
  const int ctype = a.intOr("componentType", 0);
  const bool norm = a.boolOr("normalized", false);
  comps = compsOf(a.strOr("type", ""));
  if (comps == 0 || sizeOf(ctype) == 0 || count < 0) {
    err = "desteklenmeyen accessor tipi";
    return false;
  }
  out.assign(static_cast<size_t>(count) * comps, 0.0f);
  const int bvIdx = a.intOr("bufferView", -1);
  if (bvIdx >= 0 && count > 0) {
    if (!readView(root, bin, bvIdx, a.intOr("byteOffset", 0), count, ctype, norm, comps, 0, out, err))
      return false;
  }
  const json::Value* sp = a.find("sparse");
  if (!sp) return true;  // glTF: bufferView yoksa taban sıfırdır
  return applySparse(root, bin, *sp, count, ctype, norm, comps, out, err);
}

void readNums(const json::Value* v, float* dst, int n) {
  if (!v || v->type != json::Value::Type::Array) return;
  for (int i = 0; i < n && i < static_cast<int>(v->arr.size()); ++i)
    dst[i] = static_cast<float>(v->arr[i].n);
}

int attr(const json::Value& attrs, const char* name) {
  const json::Value* v = attrs.find(name);
  return (v && v->type == json::Value::Type::Number) ? static_cast<int>(v->n) : -1;
}

Mat4 trsMatrix(const float t[3], const float r[4], const float s[3]) {
  const float x = r[0], y = r[1], z = r[2], w = r[3];
  Mat4 M = identity();
  float* m = M.m;
  m[0] = (1 - 2 * (y * y + z * z)) * s[0];
  m[1] = (2 * (x * y + z * w)) * s[0];
  m[2] = (2 * (x * z - y * w)) * s[0];
  m[4] = (2 * (x * y - z * w)) * s[1];
  m[5] = (1 - 2 * (x * x + z * z)) * s[1];
  m[6] = (2 * (y * z + x * w)) * s[1];
  m[8] = (2 * (x * z + y * w)) * s[2];
  m[9] = (2 * (y * z - x * w)) * s[2];
  m[10] = (1 - 2 * (x * x + y * y)) * s[2];
  m[12] = t[0];
  m[13] = t[1];
  m[14] = t[2];
  return M;
}

Vec3 xfPoint(const Mat4& M, Vec3 p) {
  const float* m = M.m;
  return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
          m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
          m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
}

Vec3 xfDir(const Mat4& M, Vec3 d) {
  const float* m = M.m;
  return {m[0] * d.x + m[4] * d.y + m[8] * d.z,
          m[1] * d.x + m[5] * d.y + m[9] * d.z,
          m[2] * d.x + m[6] * d.y + m[10] * d.z};
}

void sampleChannel(const Channel& ch, float t, float out[4]) {
  const size_t K = ch.times.size();
  const int C = ch.comps;
  auto key = [&](size_t k, int c) { return ch.values[k * C + c]; };
  if (K == 0) return;
  if (K == 1 || t <= ch.times[0]) {
    for (int c = 0; c < C; ++c) out[c] = key(0, c);
  } else if (t >= ch.times[K - 1]) {
    for (int c = 0; c < C; ++c) out[c] = key(K - 1, c);
  } else if (ch.step) {  // STEP: önceki anahtar değer, bir sonrakine kadar sabit
    size_t i = 0;
    while (i + 1 < K && ch.times[i + 1] <= t) ++i;
    for (int c = 0; c < C; ++c) out[c] = key(i, c);
  } else {
    size_t i = 0;
    while (i + 1 < K && ch.times[i + 1] <= t) ++i;
    const float span = ch.times[i + 1] - ch.times[i];
    const float a = span > 0.0f ? (t - ch.times[i]) / span : 0.0f;
    float sign = 1.0f;
    if (C == 4) {
      float dotq = 0.0f;
      for (int c=0;c<4;++c) dotq += key(i,c)*key(i+1,c);
      if (dotq<0.0f) sign=-1.0f;
    }
    for (int c = 0; c < C; ++c) out[c] = key(i, c) * (1.0f - a) + sign*key(i + 1, c) * a;
    if (C == 4) {  // nlerp: quaternion normalize
      const float l = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2] + out[3] * out[3]);
      if (l > 0.0f)
        for (int c = 0; c < 4; ++c) out[c] /= l;
    }
  }
}

void resolveGlobal(size_t i, const ModelData& m, const std::vector<Mat4>& local,
                   std::vector<Mat4>& globals, std::vector<char>& done) {
  if (done[i]) return;
  const int p = m.nodes[i].parent;
  if (p >= 0) {
    resolveGlobal(static_cast<size_t>(p), m, local, globals, done);
    globals[i] = mul(globals[p], local[i]);
  } else {
    globals[i] = local[i];
  }
  done[i] = 1;
}

}  // namespace

bool readFile(const std::string& path, std::vector<uint8_t>& out) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  std::fseek(f, 0, SEEK_END);
  const long size = std::ftell(f);
  std::fseek(f, 0, SEEK_SET);
  if (size < 0) { std::fclose(f); return false; }
  out.resize(static_cast<size_t>(size));
  const size_t got = size ? std::fread(out.data(), 1, out.size(), f) : 0;
  std::fclose(f);
  return got == out.size();
}

int findClip(const ModelData& m, const std::string& name) {
  // Asset libraries commonly export action names as "Run", "Idle", etc.
  // Match case-insensitively so imported clips remain usable.
  auto lower = [](const std::string& value) {
    std::string result = value;
    for (char& ch : result)
      ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return result;
  };
  const std::string wanted = lower(name);
  for (size_t i = 0; i < m.clips.size(); ++i)
    if (lower(m.clips[i].name) == wanted) return static_cast<int>(i);
  return -1;
}

bool loadGlb(const std::vector<uint8_t>& data, ModelData& out, std::string& err) {
  out = ModelData{};
  if (data.size() < 20) { err = "dosya cok kisa"; return false; }
  if (rd32(data.data()) != 0x46546C67u) { err = "glTF sihirli sayisi yok"; return false; }
  if (rd32(data.data() + 4) != 2) { err = "yalnizca glTF 2.0 desteklenir"; return false; }
  const uint32_t total = rd32(data.data() + 8);
  if (total > data.size() || total < 20) { err = "GLB uzunlugu gecersiz"; return false; }

  std::string jsonText;
  std::vector<uint8_t> bin;
  size_t off = 12;
  while (off + 8 <= total) {
    const uint32_t len = rd32(data.data() + off);
    const uint32_t type = rd32(data.data() + off + 4);
    off += 8;
    if (off + len > total) { err = "GLB parcasi sinir disi"; return false; }
    if (type == 0x4E4F534Au) jsonText.assign(reinterpret_cast<const char*>(data.data() + off), len);
    else if (type == 0x004E4942u) bin.assign(data.begin() + off, data.begin() + off + len);
    off += len;
  }
  if (jsonText.empty()) { err = "JSON parcasi yok"; return false; }

  json::Value root;
  if (!json::parse(jsonText, root, err)) return false;

  // Düğümler
  const json::Value* nodes = root.find("nodes");
  if (nodes) {
    for (const auto& jn : nodes->arr) {
      Node n;
      n.name = jn.strOr("name", "");
      if (jn.find("matrix")) {
        readNums(jn.find("matrix"), n.mat, 16);
        n.hasMatrix = true;
      }
      readNums(jn.find("translation"), n.t, 3);
      if (jn.find("rotation")) readNums(jn.find("rotation"), n.r, 4);
      if (jn.find("scale")) readNums(jn.find("scale"), n.s, 3);
      n.mesh = jn.intOr("mesh", -1);
      n.skin = jn.intOr("skin", -1);
      out.nodes.push_back(n);
    }
    for (size_t i = 0; i < nodes->arr.size(); ++i) {
      const json::Value* ch = nodes->arr[i].find("children");
      if (!ch) continue;
      for (const auto& c : ch->arr) {
        const int ci = static_cast<int>(c.n);
        if (ci < 0 || ci >= static_cast<int>(out.nodes.size())) { err = "gecersiz child"; return false; }
        out.nodes[ci].parent = static_cast<int>(i);
      }
    }
  }

  // Materyaller
  const json::Value* mats = root.find("materials");
  if (mats) {
    for (const auto& jm : mats->arr) {
      MaterialInfo mi;
      mi.name = jm.strOr("name", "");
      if (const json::Value* pbr = jm.find("pbrMetallicRoughness")) {
        float base[4] = {1, 1, 1, 1};
        readNums(pbr->find("baseColorFactor"), base, 4);
        std::memcpy(mi.base, base, sizeof(base));
        mi.metallic = pbr->numOr("metallicFactor", 1.0);
        mi.roughness = pbr->numOr("roughnessFactor", 1.0);
        if (const json::Value* bt = pbr->find("baseColorTexture")) mi.baseTexture = bt->intOr("index", -1);
      }
      if (const json::Value* nt = jm.find("normalTexture")) {
        mi.normalTexture = nt->intOr("index", -1);
        mi.normalTexCoord = nt->intOr("texCoord", 0);
        mi.normalScale = static_cast<float>(nt->numOr("scale", 1.0));
      }
      out.materials.push_back(mi);
    }
  }

  // Görüntüler (yalnızca kayıt)
  if (const json::Value* imgs = root.find("images"))
    for (const auto& im : imgs->arr) out.imageUris.push_back(im.strOr("uri", "(gomulu)"));

  // Mesh'ler
  const json::Value* meshes = root.find("meshes");
  if (meshes) {
    for (const auto& jm : meshes->arr) {
      Mesh mesh;
      const json::Value* prims = jm.find("primitives");
      if (!prims) continue;
      for (const auto& jp : prims->arr) {
        if (jp.intOr("mode", 4) != 4) { err = "yalnizca TRIANGLES desteklenir"; return false; }
        const json::Value* attrs = jp.find("attributes");
        if (!attrs) { err = "attributes yok"; return false; }
        Primitive prim;
        prim.material = jp.intOr("material", -1);

        int comps = 0;
        std::vector<float> pos, nrm, uv, uv1, tangent, jnt, wgt, idx;
        const int pIdx = attr(*attrs, "POSITION");
        if (pIdx < 0 || !readAccessor(root, bin, pIdx, pos, comps, err) || comps != 3) {
          if (err.empty()) err = "POSITION gerekli";
          return false;
        }
        const size_t V = pos.size() / 3;
        nrm.assign(V * 3, 0.0f);
        for (size_t v = 0; v < V; ++v) nrm[v * 3 + 1] = 1.0f;
        if (const int ni = attr(*attrs, "NORMAL"); ni >= 0) {
          if (!readAccessor(root, bin, ni, nrm, comps, err) || comps != 3 || nrm.size() != V * 3) {
            if (err.empty()) err = "NORMAL uyumsuz";
            return false;
          }
        }
        uv.assign(V * 2, 0.0f);
        if (const int ti = attr(*attrs, "TEXCOORD_0"); ti >= 0) {
          if (!readAccessor(root, bin, ti, uv, comps, err) || comps != 2 || uv.size() != V * 2) {
            if (err.empty()) err = "TEXCOORD_0 uyumsuz";
            return false;
          }
        }
        uv1.assign(V * 2, 0.0f);
        if (const int ti1 = attr(*attrs, "TEXCOORD_1"); ti1 >= 0) {
          if (!readAccessor(root, bin, ti1, uv1, comps, err) || comps != 2 || uv1.size() != V * 2) {
            if (err.empty()) err = "TEXCOORD_1 uyumsuz";
            return false;
          }
        }
        tangent.assign(V * 4, 0.0f);
        for (size_t v = 0; v < V; ++v) tangent[v * 4 + 3] = 1.0f;
        if (const int tan = attr(*attrs, "TANGENT"); tan >= 0) {
          if (!readAccessor(root, bin, tan, tangent, comps, err) || comps != 4 || tangent.size() != V * 4) {
            if (err.empty()) err = "TANGENT uyumsuz";
            return false;
          }
        }
        jnt.assign(V * 4, 0.0f);
        if (const int ji = attr(*attrs, "JOINTS_0"); ji >= 0) {
          if (!readAccessor(root, bin, ji, jnt, comps, err) || comps != 4 || jnt.size() != V * 4) {
            if (err.empty()) err = "JOINTS_0 uyumsuz";
            return false;
          }
        }
        wgt.assign(V * 4, 0.0f);
        for (size_t v = 0; v < V; ++v) wgt[v * 4] = 1.0f;
        if (const int wi = attr(*attrs, "WEIGHTS_0"); wi >= 0) {
          if (!readAccessor(root, bin, wi, wgt, comps, err) || comps != 4 || wgt.size() != V * 4) {
            if (err.empty()) err = "WEIGHTS_0 uyumsuz";
            return false;
          }
        }
        prim.verts.resize(V);
        for (size_t v = 0; v < V; ++v) {
          SkinVertex& sv = prim.verts[v];
          for (int c = 0; c < 3; ++c) { sv.pos[c] = pos[v * 3 + c]; sv.nrm[c] = nrm[v * 3 + c]; }
          sv.uv[0] = uv[v * 2];
          sv.uv[1] = uv[v * 2 + 1];
          sv.uv1[0] = uv1[v * 2];
          sv.uv1[1] = uv1[v * 2 + 1];
          for (int c = 0; c < 4; ++c) sv.tangent[c] = tangent[v * 4 + c];
          for (int c = 0; c < 4; ++c) {
            sv.joints[c] = static_cast<uint16_t>(jnt[v * 4 + c]);
            sv.weights[c] = wgt[v * 4 + c];
          }
        }

        if (const int ii = jp.intOr("indices", -1); ii >= 0) {
          if (!readAccessor(root, bin, ii, idx, comps, err) || comps != 1) {
            if (err.empty()) err = "indices uyumsuz";
            return false;
          }
          prim.indices.reserve(idx.size());
          for (float f : idx) {
            const auto iu = static_cast<uint32_t>(f);
            if (iu >= V) { err = "indeks sinir disi"; return false; }
            prim.indices.push_back(iu);
          }
        } else {
          for (uint32_t v = 0; v < V; ++v) prim.indices.push_back(v);
        }
        mesh.prims.push_back(std::move(prim));
      }
      out.meshes.push_back(std::move(mesh));
    }
  }

  // İskeletler
  if (const json::Value* skins = root.find("skins")) {
    for (const auto& js : skins->arr) {
      Skin sk;
      if (const json::Value* jj = js.find("joints"))
        for (const auto& j : jj->arr) sk.joints.push_back(static_cast<int>(j.n));
      const int ibm = js.intOr("inverseBindMatrices", -1);
      std::vector<float> mats16;
      int comps = 0;
      if (ibm >= 0) {
        if (!readAccessor(root, bin, ibm, mats16, comps, err) || comps != 16) {
          if (err.empty()) err = "inverseBindMatrices uyumsuz";
          return false;
        }
      }
      for (size_t j = 0; j < sk.joints.size(); ++j) {
        Mat4 M = identity();
        if (mats16.size() >= (j + 1) * 16)
          std::memcpy(M.m, &mats16[j * 16], 16 * sizeof(float));
        sk.invBind.push_back(M);
      }
      out.skins.push_back(sk);
    }
  }

  // Animasyonlar
  if (const json::Value* anims = root.find("animations")) {
    for (const auto& ja : anims->arr) {
      Clip clip;
      clip.name = ja.strOr("name", "");
      const json::Value* samplers = ja.find("samplers");
      const json::Value* channels = ja.find("channels");
      if (!samplers || !channels) continue;
      for (const auto& jc : channels->arr) {
        const int si = jc.intOr("sampler", -1);
        const json::Value* target = jc.find("target");
        if (si < 0 || si >= static_cast<int>(samplers->arr.size()) || !target) continue;
        const json::Value& js = samplers->arr[si];
        Channel ch;
        ch.node = target->intOr("node", -1);
        const std::string path = target->strOr("path", "");
        if (path == "translation") { ch.path = 0; ch.comps = 3; }
        else if (path == "rotation") { ch.path = 1; ch.comps = 4; }
        else if (path == "scale") { ch.path = 2; ch.comps = 3; }
        else continue;  // weights vb. desteklenmiyor
        if (ch.node < 0 || ch.node >= static_cast<int>(out.nodes.size())) continue;
        const std::string interp = js.strOr("interpolation", "LINEAR");
        if (interp == "CUBICSPLINE") {
          err = "CUBICSPLINE animasyon desteklenmiyor";
          return false;
        }
        ch.step = interp == "STEP";
        int c1 = 0, c2 = 0;
        if (!readAccessor(root, bin, js.intOr("input", -1), ch.times, c1, err) || c1 != 1) {
          if (err.empty()) err = "animasyon zamanlari uyumsuz";
          return false;
        }
        if (!readAccessor(root, bin, js.intOr("output", -1), ch.values, c2, err) || c2 != ch.comps ||
            ch.values.size() != ch.times.size() * static_cast<size_t>(ch.comps)) {
          if (err.empty()) err = "animasyon degerleri uyumsuz";
          return false;
        }
        if (!ch.times.empty()) clip.duration = std::max(clip.duration, ch.times.back());
        clip.channels.push_back(std::move(ch));
      }
      out.clips.push_back(std::move(clip));
    }
  }
  return true;
}

void evaluateGlobals(const ModelData& m, int clipIndex, float t, std::vector<Mat4>& globals) {
  const size_t N = m.nodes.size();
  struct Trs { float t[3], r[4], s[3]; };
  std::vector<Trs> trs(N);
  for (size_t i = 0; i < N; ++i) {
    std::memcpy(trs[i].t, m.nodes[i].t, sizeof(trs[i].t));
    std::memcpy(trs[i].r, m.nodes[i].r, sizeof(trs[i].r));
    std::memcpy(trs[i].s, m.nodes[i].s, sizeof(trs[i].s));
  }
  if (clipIndex >= 0 && clipIndex < static_cast<int>(m.clips.size())) {
    for (const Channel& ch : m.clips[clipIndex].channels) {
      if (ch.node < 0 || ch.node >= static_cast<int>(N)) continue;
      float v[4] = {0, 0, 0, 1};
      sampleChannel(ch, t, v);
      Trs& d = trs[ch.node];
      if (ch.path == 0) std::memcpy(d.t, v, 3 * sizeof(float));
      else if (ch.path == 1) std::memcpy(d.r, v, 4 * sizeof(float));
      else std::memcpy(d.s, v, 3 * sizeof(float));
    }
  }
  std::vector<Mat4> local(N);
  for (size_t i = 0; i < N; ++i) {
    if (m.nodes[i].hasMatrix) {  // glTF: matrix düğümleri animasyonlanamaz; TRS yok sayılır
      std::memcpy(local[i].m, m.nodes[i].mat, sizeof(local[i].m));
    } else {
      local[i] = trsMatrix(trs[i].t, trs[i].r, trs[i].s);
    }
  }
  globals.assign(N, identity());
  std::vector<char> done(N, 0);
  for (size_t i = 0; i < N; ++i) resolveGlobal(i, m, local, globals, done);
}

void skinModel(const ModelData& m, const std::vector<Mat4>& globals, std::vector<SkinnedTri>& out) {
  out.clear();
  for (size_t ni = 0; ni < m.nodes.size(); ++ni) {
    const Node& n = m.nodes[ni];
    if (n.mesh < 0 || n.mesh >= static_cast<int>(m.meshes.size())) continue;
    if (ni >= globals.size()) continue;
    const bool skinned = n.skin >= 0 && n.skin < static_cast<int>(m.skins.size());
    std::vector<Mat4> jm;
    if (skinned) {
      const Skin& sk = m.skins[n.skin];
      jm.resize(sk.joints.size(), identity());
      for (size_t j = 0; j < sk.joints.size(); ++j) {
        const int jn = sk.joints[j];
        if (jn < 0 || jn >= static_cast<int>(globals.size())) continue;
        jm[j] = mul(globals[jn], sk.invBind[j]);
      }
    }
    for (const Primitive& prim : m.meshes[n.mesh].prims) {
      const size_t V = prim.verts.size();
      std::vector<Vec3> P(V), Nn(V);
      for (size_t v = 0; v < V; ++v) {
        const SkinVertex& sv = prim.verts[v];
        const Vec3 p{sv.pos[0], sv.pos[1], sv.pos[2]};
        const Vec3 nr{sv.nrm[0], sv.nrm[1], sv.nrm[2]};
        if (skinned && !jm.empty()) {
          Vec3 sp{0, 0, 0}, sn{0, 0, 0};
          for (int k = 0; k < 4; ++k) {
            const float w = sv.weights[k];
            const size_t j = sv.joints[k];
            if (w <= 0.0f || j >= jm.size()) continue;
            sp = sp + xfPoint(jm[j], p) * w;
            sn = sn + xfDir(jm[j], nr) * w;
          }
          P[v] = sp;
          Nn[v] = normalize(sn);
        } else {
          P[v] = xfPoint(globals[ni], p);
          Nn[v] = normalize(xfDir(globals[ni], nr));
        }
      }
      for (size_t t = 0; t + 2 < prim.indices.size(); t += 3) {
        const uint32_t a = prim.indices[t], b = prim.indices[t + 1], c = prim.indices[t + 2];
        if (a >= V || b >= V || c >= V) continue;
        SkinnedTri tri;
        tri.p[0] = P[a]; tri.p[1] = P[b]; tri.p[2] = P[c];
        tri.n[0] = Nn[a]; tri.n[1] = Nn[b]; tri.n[2] = Nn[c];
        tri.material = prim.material;
        out.push_back(tri);
      }
    }
  }
}

}  // namespace urfa
