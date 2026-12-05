#include "ndef.h"

#include <string.h>

namespace ndef {

size_t buildMimeTlv(const char* mimeType, const uint8_t* payload, size_t payloadLen,
                    uint8_t* out, size_t outCap) {
  if (!mimeType || !out) return 0;
  const size_t typeLen = strlen(mimeType);
  if (typeLen == 0 || typeLen > 255) return 0;

  const bool shortRecord = payloadLen < 256;
  const size_t recordLen = 1 /*header*/ + 1 /*type len*/ + (shortRecord ? 1 : 4) +
                           typeLen + payloadLen;
  const bool shortTlv = recordLen < 0xFF;
  const size_t tlvHeader = shortTlv ? 2 : 4;
  if (recordLen > 0xFFFE) return 0;

  size_t total = tlvHeader + recordLen + 1 /*terminator*/;
  const size_t padded = (total + 3) & ~static_cast<size_t>(3);
  if (padded > outCap) return 0;

  size_t i = 0;
  out[i++] = TLV_NDEF;
  if (shortTlv) {
    out[i++] = static_cast<uint8_t>(recordLen);
  } else {
    out[i++] = 0xFF;
    out[i++] = static_cast<uint8_t>(recordLen >> 8);
    out[i++] = static_cast<uint8_t>(recordLen & 0xFF);
  }

  out[i++] = FLAG_MB | FLAG_ME | (shortRecord ? FLAG_SR : 0) | TNF_MIME;
  out[i++] = static_cast<uint8_t>(typeLen);
  if (shortRecord) {
    out[i++] = static_cast<uint8_t>(payloadLen);
  } else {
    out[i++] = static_cast<uint8_t>(payloadLen >> 24);
    out[i++] = static_cast<uint8_t>(payloadLen >> 16);
    out[i++] = static_cast<uint8_t>(payloadLen >> 8);
    out[i++] = static_cast<uint8_t>(payloadLen);
  }
  memcpy(out + i, mimeType, typeLen);
  i += typeLen;
  if (payloadLen) memcpy(out + i, payload, payloadLen);
  i += payloadLen;

  out[i++] = TLV_TERMINATOR;
  while (i < padded) out[i++] = 0x00;
  return i;
}

// Parses one NDEF message. Returns true and fills the outputs with the first
// MIME record found.
static bool parseMessage(const uint8_t* msg, size_t len, std::string& mimeType,
                         std::string& payload) {
  size_t i = 0;
  while (i < len) {
    const uint8_t hdr = msg[i++];
    if (i >= len) return false;
    const uint8_t typeLen = msg[i++];

    uint32_t payloadLen = 0;
    if (hdr & FLAG_SR) {
      if (i + 1 > len) return false;
      payloadLen = msg[i++];
    } else {
      if (i + 4 > len) return false;
      payloadLen = (uint32_t(msg[i]) << 24) | (uint32_t(msg[i + 1]) << 16) |
                   (uint32_t(msg[i + 2]) << 8) | uint32_t(msg[i + 3]);
      i += 4;
    }

    uint8_t idLen = 0;
    if (hdr & FLAG_IL) {
      if (i + 1 > len) return false;
      idLen = msg[i++];
    }

    if (i + typeLen + idLen > len) return false;
    if (payloadLen > len - i - typeLen - idLen) return false;

    const uint8_t* type = msg + i;
    i += typeLen + idLen;
    const uint8_t* body = msg + i;
    i += payloadLen;

    if ((hdr & TNF_MASK) == TNF_MIME && !(hdr & FLAG_CF)) {
      mimeType.assign(reinterpret_cast<const char*>(type), typeLen);
      payload.assign(reinterpret_cast<const char*>(body), payloadLen);
      return true;
    }
    if (hdr & FLAG_ME) break;
  }
  return false;
}

bool parseFirstMime(const uint8_t* data, size_t len, std::string& mimeType,
                    std::string& payload) {
  if (!data) return false;
  size_t i = 0;
  while (i < len) {
    const uint8_t t = data[i++];
    if (t == TLV_NULL) continue;
    if (t == TLV_TERMINATOR) return false;
    if (i >= len) return false;

    size_t l = data[i++];
    if (l == 0xFF) {
      if (i + 2 > len) return false;
      l = (size_t(data[i]) << 8) | data[i + 1];
      i += 2;
    }
    if (l > len - i) return false;  // truncated read

    if (t == TLV_NDEF) return parseMessage(data + i, l, mimeType, payload);
    i += l;  // lock / memory-control / proprietary TLV: skip
  }
  return false;
}

bool isBlank(const uint8_t* data, size_t len) {
  for (size_t i = 0; i < len; ++i) {
    const uint8_t t = data[i];
    if (t == TLV_NULL) continue;
    if (t == TLV_TERMINATOR) return true;
    if (t == TLV_NDEF) {
      // An empty NDEF message (03 00) also counts as blank.
      return i + 1 < len && data[i + 1] == 0x00;
    }
    // Skip other TLVs.
    if (i + 1 >= len) return true;
    size_t l = data[i + 1];
    size_t skip = 2;
    if (l == 0xFF) {
      if (i + 3 >= len) return true;
      l = (size_t(data[i + 2]) << 8) | data[i + 3];
      skip = 4;
    }
    i += skip + l - 1;
  }
  return true;
}

}  // namespace ndef
