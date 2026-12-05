// Bobina NFC — hardware and network settings. Edit to match your wiring.
#pragma once

// ---- PN532 over I2C -------------------------------------------------------
// Set the PN532 DIP switches to I2C (SEL0 = ON / 1, SEL1 = OFF / 0 on most
// red "V3" boards). Any two free GPIOs work on the ESP32-S3.
#define PN532_SDA 8
#define PN532_SCL 9
#define PN532_IRQ -1  // not used (polling)
#define PN532_RST -1  // not used

// ---- Wi-Fi ------------------------------------------------------------------
// With no saved network the device starts its own access point. Join it from
// your phone, open http://192.168.4.1 and save your Wi-Fi in "Ajustes".
#define AP_SSID "Bobina-NFC"
#define AP_PASSWORD "bobina-nfc"  // at least 8 characters
#define MDNS_NAME "bobina"         // http://bobina.local

// ---- Time zone (used for the history log) -------------------------------------
// POSIX TZ string. Peru / Colombia / Ecuador: "<-05>5". Mexico City: "CST6".
#define TIME_ZONE "<-05>5"

// ---- Status LED (optional) -----------------------------------------------------
// Many ESP32-S3 DevKits have an RGB LED on GPIO 48 (some on 38). -1 disables it.
#define STATUS_LED_PIN 48

// ---- Reader behaviour --------------------------------------------------------
#define TAG_POLL_MS 250       // how often to look for a tag
#define TAG_GONE_MS 1500      // tag counts as removed after this long unseen
#define HISTORY_MAX_BYTES 64000
