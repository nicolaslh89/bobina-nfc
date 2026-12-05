# Hardware

## Conexiones (I2C)

```
PN532            ESP32-S3
-----            --------
VCC  ─────────── 3V3
GND  ─────────── GND
SDA  ─────────── GPIO 8
SCL  ─────────── GPIO 9
```

Puedes usar otros pines. Solo cámbialos en `firmware/bobina-nfc/config.h` (`PN532_SDA` / `PN532_SCL`).

### Modo I2C del PN532

En el módulo rojo "PN532 NFC RFID V3" hay dos switches:

| Modo | SEL0 / CH1 | SEL1 / CH2 |
|---|---|---|
| **I2C** | **ON (1)** | **OFF (0)** |
| SPI | OFF | ON |
| HSU (UART) | OFF | OFF |

Algunos clones rotulan los switches al revés. Si el monitor serie dice `PN532 not found`, prueba la otra combinación y revisa que SDA y SCL no estén cruzados.

## Tags

- Usa **NTAG215** (496 bytes útiles) o **NTAG216** (872 bytes). Los datos de una bobina ocupan unos 180 bytes, así que **NTAG213 (144 bytes) no alcanza**.
- Los **MIFARE Classic** (las tarjetas de 4 bytes de UID, como las de Bambu Lab) no sirven: el lector los muestra como "no compatible".
- Pega el sticker en la **cara lateral** del carrete, cerca del centro. Si lo pegas sobre el filamento se pierde al terminar la bobina.
- El alcance del PN532 es de 2 a 4 cm. El techo de la carcasa mide 1.2 mm para no perder alcance.

## LED de estado

Muchas ESP32-S3 DevKitC tienen un LED RGB en GPIO 48 (otras en el 38). El lector lo usa así:

- azul tenue: arrancando
- rojo: no encuentra el PN532
- **color del filamento**: hay una bobina en el lector
- blanco: tag vacío o con otro formato

Si tu placa no tiene LED, pon `STATUS_LED_PIN` en `-1`.

## Carcasa

`hardware/carcasa.scad` es paramétrico. Mide tus placas y ajusta `esp_l`, `esp_w`, `pn_l` y `pn_w`. Los STL incluidos (`base.stl`, `tapa.stl`) son para un ESP32-S3-DevKitC-1 y un PN532 rojo estándar.

- El ESP32 va en el piso, entre dos rieles, con el USB-C hacia el agujero del extremo.
- El PN532 va pegado con cinta doble contacto **debajo de la tapa**, centrado bajo el anillo grabado.
- Se imprime en PLA o PETG a 0.2 mm, sin soportes. La tapa se imprime boca abajo.

<p align="center"><img src="img/carcasa.png" width="480" alt="Vista 3D de la base de la carcasa y la tapa"></p>
