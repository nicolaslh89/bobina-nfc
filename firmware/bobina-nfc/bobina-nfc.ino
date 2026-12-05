// Bobina NFC — open filament inventory for makers.
// ESP32-S3 + PN532: tap a spool, see what is left, log what you used.
// All the logic lives in app.cpp; this file only exists so the Arduino IDE
// can open the project. Settings: config.h.
#include "app.h"

void setup() { appSetup(); }
void loop() { appLoop(); }
