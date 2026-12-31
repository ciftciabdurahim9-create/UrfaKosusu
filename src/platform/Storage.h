#pragma once
#include <string>

namespace urfa {

// Yerel kayıt dosyası okuma/yazma (masaüstü ve Android dahili depolama yolu).
bool readTextFile(const std::string& path, std::string& out);
bool writeTextFileAtomic(const std::string& path, const std::string& text);
bool writeTextFile(const std::string& path, const std::string& text);

}  // namespace urfa
