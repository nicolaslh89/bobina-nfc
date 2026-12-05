// Bobina NFC — spool data model and its OpenSpool-compatible JSON form.
#pragma once

#include <stdint.h>
#include <string>

namespace spool {

// MIME type of the NDEF record written to the tag (same as OpenSpool).
constexpr const char* MIME_TYPE = "application/json";

struct Spool {
  std::string brand = "Generic";
  std::string type = "PLA";        // material: PLA, PETG, ABS, TPU...
  std::string colorHex = "FFFFFF"; // RRGGBB without '#'
  int minTemp = 190;               // nozzle °C
  int maxTemp = 220;
  int totalG = 1000;               // net filament weight when new
  int remainingG = 1000;           // what is left on the spool
};

// Serialises to compact JSON. Core keys follow the OpenSpool format
// (protocol, version, type, color_hex, brand, min_temp, max_temp) so other
// OpenSpool readers understand the tag; "total_g" and "remaining_g" are
// Bobina NFC extensions that other readers simply ignore.
std::string toJson(const Spool& s);

// Parses JSON from a tag. Accepts OpenSpool tags written by other tools
// (temps as strings or numbers, missing weights). Returns false if the JSON is
// not a spool.
bool fromJson(const std::string& json, Spool& out);

// Normalises a colour like "#ff8800", "ff8800" or "F80" to "FF8800".
// Returns false if it is not a valid colour.
bool normaliseColor(const std::string& in, std::string& out);

// Applies a consumption in grams, clamped to [0, totalG].
void consume(Spool& s, int grams);

}  // namespace spool
