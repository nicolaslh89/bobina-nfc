// Host-side tests for the NDEF and spool code (no hardware needed).
// Run: make -C tests
#include <stdio.h>
#include <string.h>

#include <string>

#include "../firmware/bobina-nfc/ndef.h"
#include "../firmware/bobina-nfc/spool.h"

static int failures = 0;
#define CHECK(cond)                                                    \
  do {                                                                 \
    if (!(cond)) {                                                     \
      printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
      ++failures;                                                      \
    }                                                                  \
  } while (0)

static void testRoundTrip() {
  puts("ndef: round trip");
  const char* payload = "{\"protocol\":\"openspool\",\"type\":\"PLA\"}";
  uint8_t buf[504];
  size_t n = ndef::buildMimeTlv("application/json",
                                reinterpret_cast<const uint8_t*>(payload),
                                strlen(payload), buf, sizeof buf);
  CHECK(n > 0);
  CHECK(n % 4 == 0);
  CHECK(buf[0] == 0x03);
  CHECK(buf[2] == 0xD2);  // MB|ME|SR|TNF=MIME
  std::string type, body;
  CHECK(ndef::parseFirstMime(buf, n, type, body));
  CHECK(type == "application/json");
  CHECK(body == payload);
  CHECK(!ndef::isBlank(buf, n));
}

static void testDoesNotFit() {
  puts("ndef: too big for NTAG213");
  std::string big(200, 'x');
  uint8_t buf[144];
  CHECK(ndef::buildMimeTlv("application/json",
                           reinterpret_cast<const uint8_t*>(big.data()), big.size(),
                           buf, sizeof buf) == 0);
}

static void testLongTlvAndLongRecord() {
  puts("ndef: 3-byte TLV length and long record");
  std::string big(300, 'a');
  uint8_t buf[504];
  size_t n = ndef::buildMimeTlv("text/plain", reinterpret_cast<const uint8_t*>(big.data()),
                                big.size(), buf, sizeof buf);
  CHECK(n > 0);
  CHECK(buf[1] == 0xFF);
  std::string type, body;
  CHECK(ndef::parseFirstMime(buf, n, type, body));
  CHECK(body == big);
}

static void testLockTlvBefore() {
  puts("ndef: skips lock-control TLV and NULLs");
  // Lock control TLV (01 03 a0 10 44), NULL, then NDEF.
  const char* payload = "{}";
  uint8_t inner[64];
  size_t n = ndef::buildMimeTlv("application/json",
                                reinterpret_cast<const uint8_t*>(payload), 2, inner,
                                sizeof inner);
  uint8_t buf[80] = {0x01, 0x03, 0xA0, 0x10, 0x44, 0x00};
  memcpy(buf + 6, inner, n);
  std::string type, body;
  CHECK(ndef::parseFirstMime(buf, 6 + n, type, body));
  CHECK(body == "{}");
}

static void testTruncatedAndBlank() {
  puts("ndef: truncated / blank / garbage");
  uint8_t truncated[] = {0x03, 0x20, 0xD2, 0x10, 0x05, 'a'};
  std::string t, b;
  CHECK(!ndef::parseFirstMime(truncated, sizeof truncated, t, b));
  uint8_t blank[16] = {0x03, 0x00, 0xFE};
  CHECK(ndef::isBlank(blank, sizeof blank));
  uint8_t zeros[16] = {0};
  CHECK(ndef::isBlank(zeros, sizeof zeros));
  CHECK(!ndef::parseFirstMime(zeros, sizeof zeros, t, b));
  uint8_t garbage[] = {0x03, 0x05, 0xD2, 0xFF, 0xFF, 0x00, 0x00};
  CHECK(!ndef::parseFirstMime(garbage, sizeof garbage, t, b));
}

static void testSpoolJson() {
  puts("spool: json round trip fits NTAG215");
  spool::Spool s;
  s.brand = "Bambu Lab";
  s.type = "PETG";
  s.colorHex = "FF6A00";
  s.minTemp = 230;
  s.maxTemp = 260;
  s.totalG = 1000;
  s.remainingG = 734;
  std::string json = spool::toJson(s);
  printf("  json (%zu bytes): %s\n", json.size(), json.c_str());

  uint8_t ntag215[504];
  CHECK(ndef::buildMimeTlv(spool::MIME_TYPE, reinterpret_cast<const uint8_t*>(json.data()),
                           json.size(), ntag215, sizeof ntag215) > 0);

  spool::Spool back;
  CHECK(spool::fromJson(json, back));
  CHECK(back.brand == "Bambu Lab");
  CHECK(back.type == "PETG");
  CHECK(back.colorHex == "FF6A00");
  CHECK(back.minTemp == 230 && back.maxTemp == 260);
  CHECK(back.remainingG == 734);
}

static void testForeignOpenSpool() {
  puts("spool: reads a plain OpenSpool tag");
  const char* json =
      "{\"protocol\":\"openspool\",\"version\":\"1.0\",\"type\":\"PLA\","
      "\"color_hex\":\"#00ff00\",\"brand\":\"Generic\",\"min_temp\":\"200\","
      "\"max_temp\":\"220\"}";
  spool::Spool s;
  CHECK(spool::fromJson(json, s));
  CHECK(s.colorHex == "00FF00");
  CHECK(s.minTemp == 200);
  CHECK(s.totalG == 1000 && s.remainingG == 1000);
  CHECK(!spool::fromJson("{\"hello\":1}", s));
  CHECK(!spool::fromJson("not json", s));
}

static void testConsume() {
  puts("spool: consume clamps");
  spool::Spool s;
  s.totalG = 1000;
  s.remainingG = 50;
  spool::consume(s, 80);
  CHECK(s.remainingG == 0);
  spool::consume(s, -2000);
  CHECK(s.remainingG == 1000);
  std::string c;
  CHECK(spool::normaliseColor("f80", c) && c == "FF8800");
  CHECK(!spool::normaliseColor("zzzzzz", c));
}

int main() {
  testRoundTrip();
  testDoesNotFit();
  testLongTlvAndLongRecord();
  testLockTlvBefore();
  testTruncatedAndBlank();
  testSpoolJson();
  testForeignOpenSpool();
  testConsume();
  if (failures) {
    printf("\n%d check(s) failed\n", failures);
    return 1;
  }
  puts("\nAll tests passed");
  return 0;
}
