#pragma once
#include <vector>

namespace urfa {

// Kesme taş (ashlar) normal haritası: RGBA8, size x size, kenarları sarar (döşenebilir).
// Her texel (x,y) için kırmızı/yeşil/mavi = tanjant uzayı normali * 0.5 + 0.5, alfa = 255.
std::vector<unsigned char> makeMasonryNormalMap(int size);

}  // namespace urfa
