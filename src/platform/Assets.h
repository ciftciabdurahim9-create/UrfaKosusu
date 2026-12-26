#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace urfa {

// Varlık dosyasını okur. Masaüstünde dosya sistemi; Android'de APK içi assets/ (AAssetManager).
// Yol, assets/ köküne göre verilir: "models/runner.glb".
bool readAssetFile(const std::string& path, std::vector<uint8_t>& out);

}  // namespace urfa
