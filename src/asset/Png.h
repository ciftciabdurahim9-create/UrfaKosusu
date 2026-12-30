#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace urfa {

// 8 bit RGBA görüntü; satırlar üstten alta, piksel başına 4 bayt.
struct Image {
  int w = 0, h = 0;
  std::vector<uint8_t> rgba;
};

// zlib akışını (RFC 1950/1951) çözer: stored, sabit ve dinamik Huffman blokları.
bool inflateZlib(const std::vector<uint8_t>& in, std::vector<uint8_t>& out, std::string& err);

// PNG dosyasını çözer. Desteklenen: 8 bit, renk tipleri 0 (gri), 2 (RGB), 4 (gri+alfa), 6 (RGBA), interlace yok.
// Palet (tip 3) ve 16 bit henüz desteklenmiyor.
bool decodePng(const std::vector<uint8_t>& file, Image& img, std::string& err);

}  // namespace urfa
