#include "Storage.h"
#include <cstdio>
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace urfa {

bool readTextFile(const std::string& path, std::string& out) {
  out.clear();
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  char buf[4096];
  size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
    out.append(buf, n);
    if (out.size() > 65536) { std::fclose(f); out.clear(); return false; }
  }
  const bool ok = std::ferror(f) == 0;
  std::fclose(f);
  return ok;
}

bool writeTextFile(const std::string& path, const std::string& text) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const size_t written = std::fwrite(text.data(), 1, text.size(), f);
  const bool ok = std::fclose(f) == 0 && written == text.size();
  return ok;
}

bool writeTextFileAtomic(const std::string& path, const std::string& text) {
  const std::string tmp = path + ".tmp";
  FILE* f = std::fopen(tmp.c_str(), "wb");
  if (!f) return false;
  bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size() && std::fflush(f) == 0;
#if !defined(_WIN32)
  if (ok) ok = fsync(fileno(f)) == 0;
#endif
  if (std::fclose(f) != 0) ok = false;
  if (!ok) { std::remove(tmp.c_str()); return false; }
#if defined(_WIN32)
  ok = MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
  ok = std::rename(tmp.c_str(), path.c_str()) == 0;
#endif
  if (!ok) std::remove(tmp.c_str());
  return ok;
}
}  // namespace urfa
