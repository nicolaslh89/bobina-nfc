# Bobina NFC

**Open filament inventory for makers.** Stick an NFC tag on each spool, tap it on a reader built from an ESP32-S3 and a PN532, and see on your phone how much filament is left. After each print, subtract what you used.

[Versión en español](README.md)

<p align="center">
  <img src="docs/img/lector.png" width="260" alt="Reader screen with an orange PETG spool: 734 g left of 1000 g">
  <img src="docs/img/programar.png" width="260" alt="Form to program a blank tag with brand, material, colour and temperatures">
  <img src="docs/img/inventario.png" width="260" alt="Inventory with stock per material and spools sorted from least to most filament">
</p>

*(The UI is in Spanish by default. English is one tap away in Settings.)*

## Why

I got into 3D printing out of necessity. I was building drones and couldn't afford frames or spare parts, so I learned to design and print them myself. In Peru, parts and tools are scarce or expensive. Once you have lots of spools, it is hard to know how much is left on each one before you start a long print.

Existing solutions tend to be closed, expensive, or tied to one printer brand. Bobina NFC uses cheap parts you can find in any electronics shop. It is open source, needs no cloud, and puts Spanish-speaking makers first.

## How it works

- **The data lives on the tag.** Brand, material, colour, temperatures and grams left are stored on the spool's own NFC tag. If you change reader, house or printer, the information travels with the spool.
- **[OpenSpool](https://openspool.io)-compatible.** Tags use the OpenSpool JSON, so other readers and apps that know the format can read your spools. OpenSpool does not track remaining filament, so Bobina NFC adds `total_g` and `remaining_g`, which other readers simply ignore. See [docs/formato-tag.md](docs/formato-tag.md).
- **Any phone can read it.** It's a plain NDEF record.
- **No app, no cloud.** The ESP32 serves a web page. Open `http://bobina.local` on your phone.
- **History.** Every change goes to a CSV you can download.

## Parts

| Part | Notes | Approx. price |
|---|---|---|
| ESP32-S3 DevKitC-1 (or similar) | any ESP32-S3 board | US$ 6–10 |
| PN532 module (red "V3") | I2C mode | US$ 4–7 |
| NTAG215 stickers (25 mm) | one per spool; **NTAG213 is too small** | US$ 0.20 each |
| 4 female-female jumper wires | | — |
| Printed case (optional) | [`hardware/carcasa.scad`](hardware/carcasa.scad) | ~15 g PLA |

Wiring and setup details: [docs/hardware.md](docs/hardware.md).

## Getting started

1. Wire the PN532 to the ESP32-S3: `VCC→3V3`, `GND→GND`, `SDA→GPIO8`, `SCL→GPIO9`. Set the PN532 switches to I2C.
2. In the Arduino IDE Library Manager, install *Adafruit PN532* and *ArduinoJson* (v7).
3. Open `firmware/bobina-nfc/bobina-nfc.ino`, select *ESP32S3 Dev Module* and upload. Pins are in `config.h`.
4. On your phone, join the `Bobina-NFC` Wi-Fi (password `bobina-nfc`) and open `http://192.168.4.1`.
5. Save your home Wi-Fi under **Settings**. The reader restarts at `http://bobina.local`.
6. Tap a blank tag, choose **Program spool**, fill in the details and save.

PlatformIO: `cd firmware && pio run -t upload`.

## Status

Version **0.1**, just released. The firmware compiles for ESP32-S3 (arduino-esp32 2.0.x). The tag format has automated tests (`make -C tests`). The web UI is tested against a device simulator (`node tools/mock_server.js`). Testing on real hardware is just starting. If you build one, please open an issue and tell me how it went.

Roadmap: on-device touchscreen, HX711 load cell for automatic weighing, consumption from G-code / OctoPrint / Moonraker, iPhone Shortcut, low-stock alerts.

## Contributing

PRs, hardware reports and translations are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[MIT](LICENSE). Made in Peru by [Nicolás Lete](https://github.com/nicolaslh89).
