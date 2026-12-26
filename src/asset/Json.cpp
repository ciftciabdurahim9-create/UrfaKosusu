#include "Json.h"
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace urfa::json {

const Value* Value::find(const std::string& key) const {
  if (type != Type::Object) return nullptr;
  for (size_t i = 0; i < keys.size(); ++i)
    if (keys[i] == key) return &vals[i];
  return nullptr;
}

int Value::intOr(const std::string& key, int def) const {
  const Value* v = find(key);
  return (v && v->type == Type::Number) ? static_cast<int>(v->n) : def;
}

double Value::numOr(const std::string& key, double def) const {
  const Value* v = find(key);
  return (v && v->type == Type::Number) ? v->n : def;
}

std::string Value::strOr(const std::string& key, const std::string& def) const {
  const Value* v = find(key);
  return (v && v->type == Type::String) ? v->s : def;
}

bool Value::boolOr(const std::string& key, bool def) const {
  const Value* v = find(key);
  return (v && v->type == Type::Bool) ? v->b : def;
}

namespace {
struct Parser {
  const char* p;
  const char* end;
  std::string err;

  void ws() {
    while (p < end && std::isspace(static_cast<unsigned char>(*p))) ++p;
  }
  bool fail(const char* msg) {
    if (err.empty()) err = msg;
    return false;
  }
};

bool parseString(Parser& P, std::string& out) {
  if (P.p >= P.end || *P.p != '"') return P.fail("string bekleniyor");
  ++P.p;
  out.clear();
  while (P.p < P.end) {
    const char c = *P.p++;
    if (c == '"') return true;
    if (c != '\\') {
      out += c;
      continue;
    }
    if (P.p >= P.end) break;
    const char e = *P.p++;
    switch (e) {
      case '"': out += '"'; break;
      case '\\': out += '\\'; break;
      case '/': out += '/'; break;
      case 'b': out += '\b'; break;
      case 'f': out += '\f'; break;
      case 'n': out += '\n'; break;
      case 'r': out += '\r'; break;
      case 't': out += '\t'; break;
      case 'u': {
        if (P.end - P.p < 4) return P.fail("eksik \\u kacisi");
        const unsigned long cp = std::strtoul(std::string(P.p, 4).c_str(), nullptr, 16);
        P.p += 4;
        out += cp < 0x80 ? static_cast<char>(cp) : '?';
        break;
      }
      default:
        return P.fail("gecersiz kacis");
    }
  }
  return P.fail("kapanmamis string");
}

bool parseValue(Parser& P, Value& v, int depth) {
  if (depth > 64) return P.fail("cok derin yapi");
  P.ws();
  if (P.p >= P.end) return P.fail("beklenmeyen son");
  const char c = *P.p;
  if (c == '{') {
    ++P.p;
    v.type = Value::Type::Object;
    P.ws();
    if (P.p < P.end && *P.p == '}') { ++P.p; return true; }
    for (;;) {
      P.ws();
      std::string key;
      if (!parseString(P, key)) return false;
      P.ws();
      if (P.p >= P.end || *P.p != ':') return P.fail("':' bekleniyor");
      ++P.p;
      Value child;
      if (!parseValue(P, child, depth + 1)) return false;
      v.keys.push_back(key);
      v.vals.push_back(std::move(child));
      P.ws();
      if (P.p >= P.end) return P.fail("'}' bekleniyor");
      if (*P.p == ',') { ++P.p; continue; }
      if (*P.p == '}') { ++P.p; return true; }
      return P.fail("'}' bekleniyor");
    }
  }
  if (c == '[') {
    ++P.p;
    v.type = Value::Type::Array;
    P.ws();
    if (P.p < P.end && *P.p == ']') { ++P.p; return true; }
    for (;;) {
      Value child;
      if (!parseValue(P, child, depth + 1)) return false;
      v.arr.push_back(std::move(child));
      P.ws();
      if (P.p >= P.end) return P.fail("']' bekleniyor");
      if (*P.p == ',') { ++P.p; continue; }
      if (*P.p == ']') { ++P.p; return true; }
      return P.fail("']' bekleniyor");
    }
  }
  if (c == '"') {
    v.type = Value::Type::String;
    return parseString(P, v.s);
  }
  if (P.end - P.p >= 4 && std::strncmp(P.p, "true", 4) == 0) {
    v.type = Value::Type::Bool; v.b = true; P.p += 4; return true;
  }
  if (P.end - P.p >= 5 && std::strncmp(P.p, "false", 5) == 0) {
    v.type = Value::Type::Bool; v.b = false; P.p += 5; return true;
  }
  if (P.end - P.p >= 4 && std::strncmp(P.p, "null", 4) == 0) {
    v.type = Value::Type::Null; P.p += 4; return true;
  }
  char* e = nullptr;
  const double d = std::strtod(P.p, &e);
  if (e == P.p || e > P.end) return P.fail("gecersiz deger");
  v.type = Value::Type::Number;
  v.n = d;
  P.p = e;
  return true;
}
}  // namespace

bool parse(const std::string& text, Value& out, std::string& err) {
  Parser P{text.c_str(), text.c_str() + text.size(), ""};
  out = Value{};
  if (!parseValue(P, out, 0)) {
    err = P.err;
    return false;
  }
  P.ws();
  if (P.p != P.end) {
    err = "JSON sonrasinda fazla veri";
    return false;
  }
  return true;
}

}  // namespace urfa::json
