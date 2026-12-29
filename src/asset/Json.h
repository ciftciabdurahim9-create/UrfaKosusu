#pragma once
#include <string>
#include <vector>

namespace urfa::json {

// Minimal JSON değer ağacı (glTF için yeterli). Dış bağımlılık yok.
struct Value {
  enum class Type : unsigned char { Null, Bool, Number, String, Array, Object };
  Type type = Type::Null;
  bool b = false;
  double n = 0.0;
  std::string s;
  std::vector<Value> arr;
  std::vector<std::string> keys;  // Object: keys[i] -> vals[i]
  std::vector<Value> vals;

  const Value* find(const std::string& key) const;
  int intOr(const std::string& key, int def) const;
  double numOr(const std::string& key, double def) const;
  std::string strOr(const std::string& key, const std::string& def) const;
  bool boolOr(const std::string& key, bool def) const;
};

bool parse(const std::string& text, Value& out, std::string& err);

}  // namespace urfa::json
