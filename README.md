# Bobina NFC

**Inventario abierto de filamento para makers.** Pegas un tag NFC en cada bobina, la acercas a un lector hecho con un ESP32-S3 y un PN532, y desde el celular ves cuánto filamento le queda y descuentas lo que usaste en cada impresión.

[English version](README.en.md)

<p align="center">
  <img src="docs/img/lector.png" width="260" alt="Pantalla del lector con una bobina de PETG naranja: quedan 734 g de 1000 g">
  <img src="docs/img/programar.png" width="260" alt="Formulario para programar un tag vacío con marca, material, color y temperaturas">
  <img src="docs/img/inventario.png" width="260" alt="Inventario con el stock por material y las bobinas ordenadas de menos a más filamento">
</p>

## Por qué existe

Empecé en la impresión 3D por necesidad: armaba drones y no tenía plata para comprar frames ni repuestos, así que aprendí a diseñarlos e imprimirlos. En Perú las piezas y las herramientas escasean o son caras, y cuando trabajas con muchas bobinas es difícil saber cuánto filamento queda en cada una antes de lanzar una impresión larga.

Las soluciones que existen suelen ser cerradas, caras o atadas a una marca de impresora. Bobina NFC usa hardware barato que se consigue en cualquier tienda de electrónica, es de código abierto, no depende de la nube y está pensado primero para makers de habla hispana.

## Cómo funciona

- **Los datos viven en el tag.** Cada bobina guarda en su propio tag NFC la marca, el material, el color, las temperaturas y los gramos que quedan. Si cambias de lector, de casa o de impresora, la información va con la bobina.
- **Formato compatible con [OpenSpool](https://openspool.io).** El tag usa el mismo JSON que OpenSpool, así que otros lectores y apps que entienden ese formato pueden leer tus bobinas. OpenSpool no guarda cuánto filamento queda, así que Bobina NFC agrega dos campos (`total_g` y `remaining_g`) que los demás lectores simplemente ignoran. Ver [docs/formato-tag.md](docs/formato-tag.md).
- **Cualquier celular puede leerlo.** Es un registro NDEF normal: una app de NFC en Android o iPhone muestra el contenido sin instalar nada especial.
- **Sin app ni nube.** El ESP32 sirve una página web. Abres `http://bobina.local` (o la IP) en el celular y listo.
- **Historial.** Cada consumo queda en un CSV que puedes descargar para ver cuánto gastas por material o por mes.

## Lo que necesitas

| Pieza | Notas | Precio aprox. |
|---|---|---|
| ESP32-S3 DevKitC-1 (o similar) | cualquier placa ESP32-S3 sirve | US$ 6–10 |
| Módulo PN532 (rojo, "V3") | en modo I2C | US$ 4–7 |
| Tags NTAG215 (stickers de 25 mm) | uno por bobina; **NTAG213 es muy chico** | US$ 0.20 c/u |
| 4 cables dupont hembra-hembra | | — |
| Carcasa impresa (opcional) | [`hardware/carcasa.scad`](hardware/carcasa.scad) | ~15 g de PLA |

Detalles del cableado, configuración del PN532 y dónde pegar el tag: [docs/hardware.md](docs/hardware.md).

## Puesta en marcha

1. **Conecta el PN532** al ESP32-S3: `VCC→3V3`, `GND→GND`, `SDA→GPIO8`, `SCL→GPIO9`. Pon los switches del PN532 en modo I2C.
2. **Instala las librerías** en el Arduino IDE (Gestor de librerías): *Adafruit PN532* y *ArduinoJson* (v7).
3. **Abre** `firmware/bobina-nfc/bobina-nfc.ino`, elige la placa *ESP32S3 Dev Module* y súbelo. Si usas otros pines, cámbialos en `config.h`.
4. **Conéctate** desde el celular a la red Wi-Fi `Bobina-NFC` (clave `bobina-nfc`) y abre `http://192.168.4.1`.
5. En **Ajustes** guarda tu red de casa. El lector se reinicia y queda en `http://bobina.local`.
6. **Acerca un tag vacío**, toca *Programar bobina*, completa los datos y guárdalos.

¿Prefieres PlatformIO? Hay un `platformio.ini` en `firmware/`: `cd firmware && pio run -t upload`.

## Uso diario

- Terminas una impresión: acercas la bobina y tocas **10 / 25 / 50 / 100 g** o escribes los gramos que indica el slicer.
- ¿No confías en el cálculo? Pesa la bobina, réstale el peso del carrete vacío y corrige el valor en **Editar / pesar**.
- En **Inventario** ves el stock total por material y las bobinas que se están acabando (en amarillo).

## Estado del proyecto

Versión **0.1**, recién publicada:

- ✅ El firmware compila para ESP32-S3 (arduino-esp32 2.0.x).
- ✅ La lectura y escritura del formato NDEF/OpenSpool tiene pruebas automáticas (`make -C tests`).
- ✅ La interfaz web está probada contra un simulador del dispositivo (`node tools/mock_server.js`).
- 🧪 Las pruebas en hardware real recién empiezan. Si lo armas, cuéntame cómo te fue en un *issue*.

### Ideas para lo que sigue

- [ ] Pantalla táctil en el mismo ESP32-S3 para usarlo sin celular
- [ ] Celda de carga (HX711) para pesar la bobina automáticamente
- [ ] Importar el consumo directo desde el G-code o desde OctoPrint / Moonraker
- [ ] Atajo de iPhone para descontar gramos solo con acercar el teléfono
- [ ] Alertas cuando una bobina baja de cierto peso

## Desarrollo sin hardware

```bash
node tools/mock_server.js        # simula el lector en http://localhost:8080
# teclas 0–4 cambian el tag: sin tag, bobina, vacío, otro formato, no compatible
python3 tools/embed_ui.py        # después de editar firmware/web/index.html
make -C tests                    # pruebas del formato del tag
```

## Estructura

```
firmware/bobina-nfc/   código del ESP32 (Arduino)
  app.cpp              lector, almacenamiento y API web
  ndef.cpp             codificar/leer NDEF en tags NTAG (sin dependencias)
  spool.cpp            datos de la bobina ↔ JSON OpenSpool
  config.h             pines, Wi-Fi, zona horaria
firmware/web/          interfaz web (se incrusta en el firmware)
hardware/              carcasa paramétrica en OpenSCAD + STL
docs/                  hardware, formato del tag
tests/                 pruebas en PC
tools/                 simulador y script para incrustar la web
```

## Contribuir

Las contribuciones son bienvenidas, sobre todo pruebas en otras placas y lectores, traducciones e ideas de makers que lo usen de verdad. Lee [CONTRIBUTING.md](CONTRIBUTING.md).

## Gracias

A [OpenSpool](https://github.com/spuder/OpenSpool) por definir un formato de tag simple y abierto, y a Adafruit por la librería del PN532.

## Licencia

[MIT](LICENSE). Úsalo, modifícalo y véndelo armado si quieres. Solo mantén el aviso de licencia.

Hecho en Perú por [Nicolás Lete](https://github.com/nicolaslh89).
