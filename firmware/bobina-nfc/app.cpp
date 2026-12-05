// Bobina NFC — application logic (reader, storage, web API).
// Open filament inventory for makers.
// ESP32-S3 + PN532: tap a spool, see what is left, log what you used.
// The spool data lives on the NFC tag itself (OpenSpool-compatible JSON),
// so any phone can read it and nothing depends on a cloud service.
//
// License: MIT — https://github.com/nicolaslh89/bobina-nfc

#include "app.h"

#include <Arduino.h>
#include <Adafruit_PN532.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <time.h>

#include "config.h"
#include "ndef.h"
#include "spool.h"
#include "web_ui.h"

#define FW_VERSION "0.1.0"

// NTAG215 has 504 user bytes, NTAG216 has 888. We cap at NTAG216.
static const size_t MAX_TAG_BYTES = 888;
static const uint8_t FIRST_DATA_PAGE = 4;

Adafruit_PN532 nfc(PN532_IRQ, PN532_RST, &Wire);
WebServer server(80);
Preferences prefs;

enum class TagKind { None, Spool, Blank, Foreign, Unsupported };

struct TagState {
  bool present = false;
  TagKind kind = TagKind::None;
  String uid;
  size_t capacity = 0;  // user bytes
  spool::Spool data;
  uint32_t lastSeen = 0;
  uint32_t seq = 0;  // bumps on every change, lets the web UI skip redraws
} tag;

bool readerOk = false;
JsonDocument inventory;  // uid -> spool + last_seen

// ---------------------------------------------------------------------------
// Helpers

static String uidToString(const uint8_t* uid, uint8_t len) {
  static const char* hex = "0123456789ABCDEF";
  String s;
  for (uint8_t i = 0; i < len; ++i) {
    if (i) s += ':';
    s += hex[uid[i] >> 4];
    s += hex[uid[i] & 0x0F];
  }
  return s;
}

static String nowIso() {
  time_t now = time(nullptr);
  struct tm t;
  if (now < 1700000000 || !localtime_r(&now, &t)) return "";
  char buf[24];
  strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &t);
  return buf;
}

static void setLed(uint8_t r, uint8_t g, uint8_t b) {
#if STATUS_LED_PIN >= 0
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  rgbLedWrite(STATUS_LED_PIN, r / 4, g / 4, b / 4);
#else
  neopixelWrite(STATUS_LED_PIN, r / 4, g / 4, b / 4);
#endif
#endif
}

static void showSpoolColor(const spool::Spool& s) {
  long c = strtol(s.colorHex.c_str(), nullptr, 16);
  setLed((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
}

static void spoolToJson(const spool::Spool& s, JsonObject o) {
  o["brand"] = s.brand;
  o["type"] = s.type;
  o["color_hex"] = s.colorHex;
  o["min_temp"] = s.minTemp;
  o["max_temp"] = s.maxTemp;
  o["total_g"] = s.totalG;
  o["remaining_g"] = s.remainingG;
}

// Fills a Spool from a web request, starting from `base`.
static bool spoolFromRequest(JsonVariantConst in, spool::Spool& s, String& err) {
  if (in["brand"].is<const char*>()) s.brand = in["brand"].as<const char*>();
  if (in["type"].is<const char*>()) s.type = in["type"].as<const char*>();
  if (in["color_hex"].is<const char*>()) {
    std::string c;
    if (!spool::normaliseColor(in["color_hex"].as<const char*>(), c)) {
      err = "color_hex";
      return false;
    }
    s.colorHex = c;
  }
  if (in["min_temp"].is<int>()) s.minTemp = in["min_temp"];
  if (in["max_temp"].is<int>()) s.maxTemp = in["max_temp"];
  if (in["total_g"].is<int>()) s.totalG = in["total_g"];
  if (in["remaining_g"].is<int>()) s.remainingG = in["remaining_g"];

  if (s.brand.empty() || s.brand.size() > 32) { err = "brand"; return false; }
  if (s.type.empty() || s.type.size() > 16) { err = "type"; return false; }
  if (s.minTemp < 150 || s.maxTemp > 400 || s.minTemp > s.maxTemp) { err = "temp"; return false; }
  if (s.totalG <= 0 || s.totalG > 10000) { err = "total_g"; return false; }
  if (s.remainingG < 0 || s.remainingG > s.totalG) { err = "remaining_g"; return false; }
  return true;
}

// ---------------------------------------------------------------------------
// Storage (LittleFS)

static void loadInventory() {
  File f = LittleFS.open("/spools.json", "r");
  if (!f || deserializeJson(inventory, f)) inventory.to<JsonObject>();
  if (f) f.close();
}

static void saveInventory() {
  File f = LittleFS.open("/spools.json.tmp", "w");
  if (!f) return;
  serializeJson(inventory, f);
  f.close();
  LittleFS.remove("/spools.json");
  LittleFS.rename("/spools.json.tmp", "/spools.json");
}

static void rememberSpool(const String& uid, const spool::Spool& s) {
  JsonObject o = inventory[uid].to<JsonObject>();
  spoolToJson(s, o);
  o["last_seen"] = nowIso();
  saveInventory();
}

static void appendHistory(const String& uid, const spool::Spool& s, int deltaG,
                          const char* action) {
  File f = LittleFS.open("/history.csv", "r");
  size_t size = f ? f.size() : 0;
  if (f) f.close();
  if (size > HISTORY_MAX_BYTES) {
    LittleFS.remove("/history.old.csv");
    LittleFS.rename("/history.csv", "/history.old.csv");
    size = 0;
  }
  f = LittleFS.open("/history.csv", "a");
  if (!f) return;
  if (size == 0) f.println("time,uid,action,brand,type,color,delta_g,remaining_g");
  f.printf("%s,%s,%s,\"%s\",%s,#%s,%d,%d\n", nowIso().c_str(), uid.c_str(), action,
           s.brand.c_str(), s.type.c_str(), s.colorHex.c_str(), deltaG, s.remainingG);
  f.close();
}

// ---------------------------------------------------------------------------
// NFC

// Selects the tag in the field. Returns its UID (empty if none).
static String selectTag(uint8_t timeoutMs, uint8_t* uidLenOut = nullptr) {
  uint8_t uid[7];
  uint8_t len = 0;
  if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &len, timeoutMs)) return "";
  if (uidLenOut) *uidLenOut = len;
  return uidToString(uid, len);
}

// Reads the NDEF area of the selected NTAG and updates `tag`.
static void readSelectedTag() {
  uint8_t cc[4];
  if (!nfc.ntag2xx_ReadPage(3, cc) || cc[0] != 0xE1) {
    tag.kind = TagKind::Unsupported;
    return;
  }
  tag.capacity = min<size_t>(size_t(cc[2]) * 8, MAX_TAG_BYTES);

  static uint8_t buf[MAX_TAG_BYTES];
  memset(buf, 0, sizeof buf);
  std::string mime, payload;
  size_t have = 0;
  for (uint8_t page = FIRST_DATA_PAGE; have + 4 <= tag.capacity; ++page) {
    if (!nfc.ntag2xx_ReadPage(page, buf + have)) break;
    have += 4;
    if (have == 16 && ndef::isBlank(buf, have)) {
      tag.kind = TagKind::Blank;
      return;
    }
    if (have >= 8 && ndef::parseFirstMime(buf, have, mime, payload)) break;
  }

  spool::Spool s;
  if (mime == spool::MIME_TYPE && spool::fromJson(payload, s)) {
    tag.kind = TagKind::Spool;
    tag.data = s;
  } else if (ndef::isBlank(buf, have)) {
    tag.kind = TagKind::Blank;
  } else {
    tag.kind = TagKind::Foreign;
  }
}

// Writes `s` to the tag currently on the reader. `expectedUid` guards against
// writing to a different spool than the one shown in the UI.
static bool writeSpoolToTag(const String& expectedUid, const spool::Spool& s, String& err) {
  if (selectTag(100) != expectedUid) {
    err = "tag_moved";
    return false;
  }
  const std::string json = spool::toJson(s);
  static uint8_t buf[MAX_TAG_BYTES];
  size_t n = ndef::buildMimeTlv(spool::MIME_TYPE, reinterpret_cast<const uint8_t*>(json.data()),
                                json.size(), buf, tag.capacity);
  if (n == 0) {
    err = "tag_too_small";
    return false;
  }
  for (size_t off = 0; off < n; off += 4) {
    if (!nfc.ntag2xx_WritePage(FIRST_DATA_PAGE + off / 4, buf + off)) {
      err = "write_failed";
      return false;
    }
  }
  // Verify by reading it back.
  readSelectedTag();
  if (tag.kind != TagKind::Spool || tag.data.remainingG != s.remainingG) {
    err = "verify_failed";
    return false;
  }
  tag.lastSeen = millis();
  tag.seq++;
  return true;
}

static void pollReader() {
  static uint32_t lastPoll = 0;
  if (!readerOk || millis() - lastPoll < TAG_POLL_MS) return;
  lastPoll = millis();

  uint8_t uidLen = 0;
  String uid = selectTag(50, &uidLen);
  if (uid.length()) {
    tag.lastSeen = millis();
    if (!tag.present || uid != tag.uid) {
      tag.present = true;
      tag.uid = uid;
      tag.kind = TagKind::None;
      if (uidLen == 7) {
        readSelectedTag();
      } else {
        tag.kind = TagKind::Unsupported;  // MIFARE Classic and friends
      }
      if (tag.kind == TagKind::Spool) {
        rememberSpool(tag.uid, tag.data);
        showSpoolColor(tag.data);
      } else {
        setLed(255, 255, 255);
      }
      tag.seq++;
      Serial.printf("Tag %s (%d)\n", tag.uid.c_str(), int(tag.kind));
    }
  } else if (tag.present && millis() - tag.lastSeen > TAG_GONE_MS) {
    const uint32_t seq = tag.seq + 1;
    tag = TagState();
    tag.seq = seq;
    setLed(0, 0, 0);
  }
}

// ---------------------------------------------------------------------------
// Web API

static void sendJson(int code, JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json", out);
}

static void sendError(int code, const String& err) {
  JsonDocument doc;
  doc["error"] = err;
  sendJson(code, doc);
}

static bool readBody(JsonDocument& doc) {
  if (deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "bad_json");
    return false;
  }
  return true;
}

static const char* kindName(TagKind k) {
  switch (k) {
    case TagKind::Spool: return "spool";
    case TagKind::Blank: return "blank";
    case TagKind::Foreign: return "foreign";
    case TagKind::Unsupported: return "unsupported";
    default: return "none";
  }
}

static void handleState() {
  JsonDocument doc;
  doc["version"] = FW_VERSION;
  doc["reader"] = readerOk;
  doc["seq"] = tag.seq;
  JsonObject t = doc["tag"].to<JsonObject>();
  t["present"] = tag.present;
  if (tag.present) {
    t["uid"] = tag.uid;
    t["kind"] = kindName(tag.kind);
    t["capacity"] = tag.capacity;
    if (tag.kind == TagKind::Spool) spoolToJson(tag.data, t["spool"].to<JsonObject>());
  }
  doc["wifi"] = WiFi.getMode() == WIFI_AP ? "ap" : (WiFi.isConnected() ? "sta" : "off");
  doc["ssid"] = WiFi.getMode() == WIFI_AP ? AP_SSID : WiFi.SSID();
  sendJson(200, doc);
}

static bool requireTag(const JsonDocument& body) {
  if (!tag.present) {
    sendError(409, "no_tag");
    return false;
  }
  if (body["uid"].is<const char*>() && tag.uid != body["uid"].as<const char*>()) {
    sendError(409, "tag_moved");
    return false;
  }
  return true;
}

// POST {uid, grams}: subtract filament used.
static void handleConsume() {
  JsonDocument body;
  if (!readBody(body) || !requireTag(body)) return;
  if (tag.kind != TagKind::Spool) return sendError(409, "not_a_spool");
  int grams = body["grams"] | 0;
  if (grams <= 0 || grams > 10000) return sendError(400, "grams");

  spool::Spool s = tag.data;
  spool::consume(s, grams);
  String err;
  if (!writeSpoolToTag(tag.uid, s, err)) return sendError(500, err);
  rememberSpool(tag.uid, tag.data);
  appendHistory(tag.uid, tag.data, -grams, "consume");
  handleState();
}

// POST {uid, spool fields}: program a new spool or edit/overwrite a tag.
static void handleWrite() {
  JsonDocument body;
  if (!readBody(body) || !requireTag(body)) return;
  if (tag.kind == TagKind::Unsupported) return sendError(409, "unsupported_tag");
  if (tag.kind == TagKind::Foreign && !(body["overwrite"] | false)) {
    return sendError(409, "foreign_tag");
  }

  spool::Spool s = tag.kind == TagKind::Spool ? tag.data : spool::Spool{};
  if (tag.kind != TagKind::Spool) s.remainingG = body["total_g"] | s.totalG;
  String err;
  if (!spoolFromRequest(body.as<JsonVariantConst>(), s, err)) return sendError(400, err);
  const bool isNew = tag.kind != TagKind::Spool;
  const int before = tag.kind == TagKind::Spool ? tag.data.remainingG : s.remainingG;
  if (!writeSpoolToTag(tag.uid, s, err)) return sendError(500, err);
  rememberSpool(tag.uid, tag.data);
  appendHistory(tag.uid, tag.data, tag.data.remainingG - before, isNew ? "new" : "edit");
  showSpoolColor(tag.data);
  handleState();
}

static void handleSpools() {
  JsonDocument doc;
  doc["spools"] = inventory.as<JsonObjectConst>();
  sendJson(200, doc);
}

static void handleDeleteSpool() {
  JsonDocument body;
  if (!readBody(body)) return;
  const char* uid = body["uid"] | "";
  if (!inventory[uid].is<JsonObject>()) return sendError(404, "not_found");
  inventory.remove(uid);
  saveInventory();
  handleSpools();
}

static void handleHistory() {
  File f = LittleFS.open("/history.csv", "r");
  if (!f) return server.send(200, "text/csv", "time,uid,action,brand,type,color,delta_g,remaining_g\n");
  server.sendHeader("Content-Disposition", "attachment; filename=bobina-nfc-historial.csv");
  server.streamFile(f, "text/csv");
  f.close();
}

static void handleWifi() {
  JsonDocument body;
  if (!readBody(body)) return;
  const char* ssid = body["ssid"] | "";
  const char* pass = body["password"] | "";
  if (!*ssid || strlen(ssid) > 32 || strlen(pass) > 64) return sendError(400, "ssid");
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  JsonDocument doc;
  doc["ok"] = true;
  sendJson(200, doc);
  delay(500);
  ESP.restart();
}

static void setupWeb() {
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html", WEB_UI);
  });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/consume", HTTP_POST, handleConsume);
  server.on("/api/write", HTTP_POST, handleWrite);
  server.on("/api/spools", HTTP_GET, handleSpools);
  server.on("/api/spools/delete", HTTP_POST, handleDeleteSpool);
  server.on("/api/history.csv", HTTP_GET, handleHistory);
  server.on("/api/wifi", HTTP_POST, handleWifi);
  server.onNotFound([] { sendError(404, "not_found"); });
  server.begin();
}

// ---------------------------------------------------------------------------
// Wi-Fi

static void setupWifi() {
  String ssid = prefs.getString("ssid", "");
  String pass = prefs.getString("pass", "");
  if (ssid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(MDNS_NAME);
    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.printf("Connecting to %s", ssid.c_str());
    for (int i = 0; i < 40 && !WiFi.isConnected(); ++i) {
      delay(250);
      Serial.print('.');
    }
    Serial.println();
  }
  if (WiFi.isConnected()) {
    Serial.printf("Open http://%s.local or http://%s\n", MDNS_NAME,
                  WiFi.localIP().toString().c_str());
    configTzTime(TIME_ZONE, "pool.ntp.org", "time.google.com");
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.printf("Access point \"%s\" — open http://%s\n", AP_SSID,
                  WiFi.softAPIP().toString().c_str());
  }
  MDNS.begin(MDNS_NAME);
  MDNS.addService("http", "tcp", 80);
}

// ---------------------------------------------------------------------------

void appSetup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\nBobina NFC %s\n", FW_VERSION);
  setLed(0, 0, 40);

  if (!LittleFS.begin(true)) Serial.println("LittleFS failed");
  loadInventory();
  prefs.begin("bobina", false);

  Wire.setPins(PN532_SDA, PN532_SCL);
  nfc.begin();
  uint32_t version = nfc.getFirmwareVersion();
  readerOk = version != 0;
  if (readerOk) {
    Serial.printf("PN532 firmware %d.%d\n", (version >> 16) & 0xFF, (version >> 8) & 0xFF);
    nfc.SAMConfig();
  } else {
    Serial.println("PN532 not found — check wiring and the I2C switches");
    setLed(255, 0, 0);
  }

  setupWifi();
  setupWeb();
  if (readerOk) setLed(0, 0, 0);
}

void appLoop() {
  server.handleClient();
  pollReader();
}
