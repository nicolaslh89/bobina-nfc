// Bobina NFC — minimal NDEF (Type 2 Tag / NTAG21x) encoder and decoder.
// Pure C++ with no Arduino dependencies, so it can be unit-tested on a PC.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string>

namespace ndef {

// TLV tags used in the data area of a Type 2 Tag.
constexpr uint8_t TLV_NULL = 0x00;
constexpr uint8_t TLV_NDEF = 0x03;
constexpr uint8_t TLV_TERMINATOR = 0xFE;

// Record header flags.
constexpr uint8_t FLAG_MB = 0x80;  // message begin
constexpr uint8_t FLAG_ME = 0x40;  // message end
constexpr uint8_t FLAG_CF = 0x20;  // chunked
constexpr uint8_t FLAG_SR = 0x10;  // short record (payload < 256)
constexpr uint8_t FLAG_IL = 0x08;  // ID length present
constexpr uint8_t TNF_MASK = 0x07;
constexpr uint8_t TNF_MIME = 0x02;

// Builds the bytes to write from page 4 onwards: an NDEF TLV holding one MIME
// record, followed by a terminator TLV and zero padding to a 4-byte boundary.
// Returns the number of bytes written to `out`, or 0 if it does not fit.
size_t buildMimeTlv(const char* mimeType, const uint8_t* payload, size_t payloadLen,
                    uint8_t* out, size_t outCap);

// Scans the data area (starting at page 4) for the first NDEF message and
// returns the first MIME record in it. Returns false if there is none or if
// the data is malformed / truncated.
bool parseFirstMime(const uint8_t* data, size_t len, std::string& mimeType,
                    std::string& payload);

// True if the data area looks empty (no NDEF TLV before a terminator / blank).
bool isBlank(const uint8_t* data, size_t len);

}  // namespace ndef
