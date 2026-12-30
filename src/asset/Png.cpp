#include "Png.h"
#include <cstdlib>
#include <cstring>

namespace urfa {
namespace {

// Bit okuyucu (LSB önce). Bayt sınırı kontrolü ile.
struct Bits {
  const uint8_t* p;
  size_t n;
  size_t pos = 0;
  uint32_t buf = 0;
  int cnt = 0;

  bool bit(int& b) {
    if (cnt == 0) {
      if (pos >= n) return false;
      buf = p[pos++];
      cnt = 8;
    }
    b = static_cast<int>(buf & 1u);
    buf >>= 1;
    --cnt;
    return true;
  }
  bool bits(int k, uint32_t& v) {
    v = 0;
    for (int i = 0; i < k; ++i) {
      int b = 0;
      if (!bit(b)) return false;
      v |= static_cast<uint32_t>(b) << i;
    }
    return true;
  }
  void align() {
    buf = 0;
    cnt = 0;
  }
};

// Kanonik Huffman tablosu (puff yöntemi).
struct Huff {
  short count[16];
  short sym[320];
};

void buildHuff(Huff& h, const uint8_t* len, int n) {
  for (short& c : h.count) c = 0;
  for (int s = 0; s < n; ++s) h.count[len[s]]++;
  short offs[16];
  offs[1] = 0;
  for (int l = 1; l < 15; ++l) offs[l + 1] = static_cast<short>(offs[l] + h.count[l]);
  for (int s = 0; s < n; ++s)
    if (len[s]) h.sym[offs[len[s]]++] = static_cast<short>(s);
}

bool decodeSym(Bits& br, const Huff& h, int& out) {
  int code = 0, first = 0, index = 0;
  for (int len = 1; len <= 15; ++len) {
    int b = 0;
    if (!br.bit(b)) return false;
    code |= b;
    const int count = h.count[len];
    if (code - count < first) {
      out = h.sym[index + (code - first)];
      return true;
    }
    index += count;
    first += count;
    first <<= 1;
    code <<= 1;
  }
  return false;
}

const uint16_t kLBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                             31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
const uint8_t kLExt[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const uint16_t kDBase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,   97,  129,
                             193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
const uint8_t kDExt[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
const uint8_t kClOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

bool codes(Bits& br, const Huff& lit, const Huff& dist, std::vector<uint8_t>& out, std::string& err) {
  for (;;) {
    int sym = 0;
    if (!decodeSym(br, lit, sym)) {
      err = "zlib: gecersiz Huffman kodu";
      return false;
    }
    if (sym < 256) {
      out.push_back(static_cast<uint8_t>(sym));
      continue;
    }
    if (sym == 256) return true;
    sym -= 257;
    if (sym >= 29) {
      err = "zlib: gecersiz uzunluk kodu";
      return false;
    }
    uint32_t e = 0;
    if (!br.bits(kLExt[sym], e)) goto truncated;
    {
      const size_t len = kLBase[sym] + e;
      int ds = 0;
      if (!decodeSym(br, dist, ds) || ds >= 30) {
        err = "zlib: gecersiz mesafe kodu";
        return false;
      }
      uint32_t de = 0;
      if (!br.bits(kDExt[ds], de)) goto truncated;
      const size_t d = kDBase[ds] + de;
      if (d > out.size()) {
        err = "zlib: mesafe geri pencere disinda";
        return false;
      }
      const size_t from = out.size() - d;
      for (size_t i = 0; i < len; ++i) {
        const uint8_t v = out[from + i];  // push_back öncesi kopya (yeniden tahsis güvenliği)
        out.push_back(v);
      }
    }
  }
truncated:
  err = "zlib: akis kesik";
  return false;
}

bool inflateRaw(Bits& br, std::vector<uint8_t>& out, std::string& err) {
  int last = 0;
  do {
    int b = 0;
    uint32_t type = 0;
    if (!br.bit(last) || !br.bits(2, type)) {
      err = "zlib: akis kesik";
      return false;
    }
    (void)b;
    if (type == 0) {  // stored
      br.align();
      if (br.pos + 4 > br.n) {
        err = "zlib: stored baslik kesik";
        return false;
      }
      const uint32_t len = br.p[br.pos] | (br.p[br.pos + 1] << 8);
      const uint32_t nlen = br.p[br.pos + 2] | (br.p[br.pos + 3] << 8);
      br.pos += 4;
      if ((len ^ 0xFFFFu) != nlen || br.pos + len > br.n) {
        err = "zlib: stored uzunluk hatasi";
        return false;
      }
      out.insert(out.end(), br.p + br.pos, br.p + br.pos + len);
      br.pos += len;
    } else if (type == 1) {  // sabit Huffman
      uint8_t lens[288];
      int i = 0;
      for (; i < 144; ++i) lens[i] = 8;
      for (; i < 256; ++i) lens[i] = 9;
      for (; i < 280; ++i) lens[i] = 7;
      for (; i < 288; ++i) lens[i] = 8;
      Huff lit{}, dist{};
      buildHuff(lit, lens, 288);
      uint8_t dl[30];
      for (uint8_t& d : dl) d = 5;
      buildHuff(dist, dl, 30);
      if (!codes(br, lit, dist, out, err)) return false;
    } else if (type == 2) {  // dinamik Huffman
      uint32_t hlit = 0, hdist = 0, hclen = 0;
      if (!br.bits(5, hlit) || !br.bits(5, hdist) || !br.bits(4, hclen)) {
        err = "zlib: dinamik baslik kesik";
        return false;
      }
      hlit += 257;
      hdist += 1;
      hclen += 4;
      uint8_t cl[19] = {0};
      for (uint32_t k = 0; k < hclen; ++k) {
        uint32_t v = 0;
        if (!br.bits(3, v)) {
          err = "zlib: dinamik kod uzunlugu kesik";
          return false;
        }
        cl[kClOrder[k]] = static_cast<uint8_t>(v);
      }
      Huff clh{};
      buildHuff(clh, cl, 19);
      uint8_t lens[320] = {0};
      const uint32_t total = hlit + hdist;
      uint32_t k = 0;
      while (k < total) {
        int sym = 0;
        if (!decodeSym(br, clh, sym)) {
          err = "zlib: dinamik kod hatasi";
          return false;
        }
        if (sym < 16) {
          lens[k++] = static_cast<uint8_t>(sym);
        } else {
          uint32_t rep = 0;
          uint8_t val = 0;
          if (sym == 16) {
            if (k == 0) {
              err = "zlib: once uzunluk yok";
              return false;
            }
            val = lens[k - 1];
            if (!br.bits(2, rep)) goto truncated_dyn;
            rep += 3;
          } else if (sym == 17) {
            if (!br.bits(3, rep)) goto truncated_dyn;
            rep += 3;
          } else {
            if (!br.bits(7, rep)) goto truncated_dyn;
            rep += 11;
          }
          if (k + rep > total) {
            err = "zlib: uzunluk tekrari tasiyor";
            return false;
          }
          for (uint32_t r = 0; r < rep; ++r) lens[k++] = val;
        }
      }
      Huff lit{}, dist{};
      buildHuff(lit, lens, static_cast<int>(hlit));
      buildHuff(dist, lens + hlit, static_cast<int>(hdist));
      if (!codes(br, lit, dist, out, err)) return false;
    } else {
      err = "zlib: gecersiz blok tipi";
      return false;
    }
  } while (!last);
  return true;
truncated_dyn:
  err = "zlib: dinamik tablo kesik";
  return false;
}

uint32_t be32(const uint8_t* p) {
  return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
         (static_cast<uint32_t>(p[2]) << 8) | static_cast<uint32_t>(p[3]);
}

int paeth(int a, int b, int c) {
  const int p = a + b - c;
  const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
  if (pa <= pb && pa <= pc) return a;
  if (pb <= pc) return b;
  return c;
}

}  // namespace

bool inflateZlib(const std::vector<uint8_t>& in, std::vector<uint8_t>& out, std::string& err) {
  out.clear();
  if (in.size() < 2) {
    err = "zlib: baslik yok";
    return false;
  }
  const uint8_t cmf = in[0], flg = in[1];
  if ((cmf & 0x0F) != 8 || ((cmf << 8) | flg) % 31 != 0) {
    err = "zlib: gecersiz baslik";
    return false;
  }
  if (flg & 0x20) {
    err = "zlib: sozluk (FDICT) desteklenmiyor";
    return false;
  }
  Bits br{in.data() + 2, in.size() - 2};
  return inflateRaw(br, out, err);
}

bool decodePng(const std::vector<uint8_t>& file, Image& img, std::string& err) {
  static const uint8_t kSig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (file.size() < 8 || std::memcmp(file.data(), kSig, 8) != 0) {
    err = "PNG imzasi yok";
    return false;
  }
  int w = 0, h = 0, depth = 0, ctype = -1, interlace = 0;
  bool haveIhdr = false, done = false;
  std::vector<uint8_t> idat;
  size_t pos = 8;
  while (!done && pos + 12 <= file.size()) {
    const uint32_t len = be32(&file[pos]);
    if (pos + 12 + static_cast<size_t>(len) > file.size()) {
      err = "PNG: chunk sinirlar disinda";
      return false;
    }
    const uint8_t* d = &file[pos + 8];
    const char* type = reinterpret_cast<const char*>(&file[pos + 4]);
    if (std::memcmp(type, "IHDR", 4) == 0) {
      if (len < 13) {
        err = "PNG: IHDR kisa";
        return false;
      }
      w = static_cast<int>(be32(d));
      h = static_cast<int>(be32(d + 4));
      depth = d[8];
      ctype = d[9];
      interlace = d[12];
      if (d[10] != 0 || d[11] != 0) {
        err = "PNG: desteklenmeyen sikistirma/filtre";
        return false;
      }
      haveIhdr = true;
    } else if (std::memcmp(type, "IDAT", 4) == 0) {
      idat.insert(idat.end(), d, d + len);
    } else if (std::memcmp(type, "IEND", 4) == 0) {
      done = true;
    }
    pos += 12 + static_cast<size_t>(len);
  }
  if (!haveIhdr || idat.empty()) {
    err = "PNG: IHDR veya IDAT eksik";
    return false;
  }
  if (w <= 0 || h <= 0 || w > 8192 || h > 8192) {
    err = "PNG: boyut desteklenmiyor";
    return false;
  }
  if (depth != 8) {
    err = "PNG: yalnizca 8 bit desteklenir";
    return false;
  }
  if (interlace != 0) {
    err = "PNG: interlace desteklenmiyor";
    return false;
  }
  int ch = 0;
  switch (ctype) {
    case 0: ch = 1; break;
    case 2: ch = 3; break;
    case 4: ch = 2; break;
    case 6: ch = 4; break;
    default:
      err = "PNG: renk tipi desteklenmiyor";
      return false;
  }

  std::vector<uint8_t> raw;
  if (!inflateZlib(idat, raw, err)) return false;
  const size_t stride = static_cast<size_t>(w) * ch;
  if (raw.size() < static_cast<size_t>(h) * (stride + 1)) {
    err = "PNG: veri eksik";
    return false;
  }

  img.w = w;
  img.h = h;
  img.rgba.assign(static_cast<size_t>(w) * h * 4, 255);
  std::vector<uint8_t> prev(stride, 0), cur(stride, 0);
  for (int y = 0; y < h; ++y) {
    const uint8_t filter = raw[static_cast<size_t>(y) * (stride + 1)];
    const uint8_t* src = &raw[static_cast<size_t>(y) * (stride + 1) + 1];
    for (size_t x = 0; x < stride; ++x) {
      const int a = x >= static_cast<size_t>(ch) ? cur[x - ch] : 0;
      const int b = prev[x];
      const int c = x >= static_cast<size_t>(ch) ? prev[x - ch] : 0;
      int pred = 0;
      switch (filter) {
        case 0: pred = 0; break;
        case 1: pred = a; break;
        case 2: pred = b; break;
        case 3: pred = (a + b) >> 1; break;
        case 4: pred = paeth(a, b, c); break;
        default:
          err = "PNG: gecersiz filtre tipi";
          return false;
      }
      cur[x] = static_cast<uint8_t>(src[x] + pred);
    }
    uint8_t* dst = &img.rgba[static_cast<size_t>(y) * w * 4];
    for (int x = 0; x < w; ++x) {
      const uint8_t* s = &cur[static_cast<size_t>(x) * ch];
      uint8_t* o = dst + static_cast<size_t>(x) * 4;
      switch (ctype) {
        case 0: o[0] = o[1] = o[2] = s[0]; o[3] = 255; break;
        case 4: o[0] = o[1] = o[2] = s[0]; o[3] = s[1]; break;
        case 2: o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = 255; break;
        case 6: o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = s[3]; break;
        default: break;
      }
    }
    prev.swap(cur);
  }
  return true;
}

}  // namespace urfa
