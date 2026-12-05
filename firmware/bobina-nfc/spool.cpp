#include "spool.h"

#include <ArduinoJson.h>
#include <ctype.h>
#include <stdlib.h>

namespace spool {

static int readInt(JsonVariantConst v, int fallback) {
  if (v.is<int>()) return v.as<int>();
  if (v.is<const char*>()) {
    const char* s = v.as<const char*>();
    char* end = nullptr;
    long n = strtol(s, &end, 10);
    if (end != s) return static_cast<int>(n);
  }
  return fallback;
}

static std::string readStr(JsonVariantConst v, const std::string& fallback,
                           size_t maxLen = 32) {
  if (!v.is<const char*>()) return fallback;
  std::string s = v.as<const char*>();
  if (s.empty()) return fallback;
  if (s.size() > maxLen) s.resize(maxLen);
  return s;
}

bool normaliseColor(const std::string& in, std::string& out) {
  std::string h = in;
  if (!h.empty() && h[0] == '#') h.erase(0, 1);
  if (h.size() == 3) h = std::string{h[0], h[0], h[1], h[1], h[2], h[2]};
  if (h.size() == 8) h.resize(6);  // drop alpha (RRGGBBAA)
  if (h.size() != 6) return false;
  for (char& c : h) {
    if (!isxdigit(static_cast<unsigned char>(c))) return false;
    c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
  }
  out = h;
  return true;
}

std::string toJson(const Spool& s) {
  JsonDocument doc;
  doc["protocol"] = "openspool";
  doc["version"] = "1.0";
  doc["type"] = s.type;
  doc["color_hex"] = s.colorHex;
  doc["brand"] = s.brand;
  doc["min_temp"] = std::to_string(s.minTemp);
  doc["max_temp"] = std::to_string(s.maxTemp);
  doc["total_g"] = s.totalG;
  doc["remaining_g"] = s.remainingG;
  std::string out;
  serializeJson(doc, out);
  return out;
}

bool fromJson(const std::string& json, Spool& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  if (!doc.is<JsonObject>()) return false;

  const char* protocol = doc["protocol"] | "";
  const bool hasType = doc["type"].is<const char*>();
  if (std::string(protocol) != "openspool" && !hasType) return false;

  Spool s;
  s.type = readStr(doc["type"], s.type, 16);
  s.brand = readStr(doc["brand"], s.brand);
  std::string color;
  if (normaliseColor(readStr(doc["color_hex"], s.colorHex, 9), color)) s.colorHex = color;
  s.minTemp = readInt(doc["min_temp"], s.minTemp);
  s.maxTemp = readInt(doc["max_temp"], s.maxTemp);
  s.totalG = readInt(doc["total_g"], s.totalG);
  if (s.totalG <= 0) s.totalG = 1000;
  s.remainingG = readInt(doc["remaining_g"], s.totalG);
  if (s.remainingG < 0) s.remainingG = 0;
  if (s.remainingG > s.totalG) s.remainingG = s.totalG;
  out = s;
  return true;
}

void consume(Spool& s, int grams) {
  long r = static_cast<long>(s.remainingG) - grams;
  if (r < 0) r = 0;
  if (r > s.totalG) r = s.totalG;
  s.remainingG = static_cast<int>(r);
}

}  // namespace spool
