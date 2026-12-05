# Formato del tag

Cada tag guarda **un registro NDEF** de tipo MIME `application/json` en un NTAG215/216. Es el mismo formato de [OpenSpool](https://openspool.io), con dos campos extra.

```json
{
  "protocol": "openspool",
  "version": "1.0",
  "type": "PETG",
  "color_hex": "FF6A00",
  "brand": "Bambu Lab",
  "min_temp": "230",
  "max_temp": "260",
  "total_g": 1000,
  "remaining_g": 734
}
```

| Campo | Origen | Descripción |
|---|---|---|
| `protocol`, `version` | OpenSpool | siempre `"openspool"` / `"1.0"` |
| `type` | OpenSpool | material: PLA, PETG, ABS, TPU… |
| `color_hex` | OpenSpool | color `RRGGBB` |
| `brand` | OpenSpool | marca |
| `min_temp`, `max_temp` | OpenSpool | temperatura de boquilla en °C, como texto |
| `total_g` | **Bobina NFC** | peso neto de filamento cuando la bobina es nueva |
| `remaining_g` | **Bobina NFC** | gramos que quedan |

Compatibilidad:

- Bobina NFC **lee tags OpenSpool** escritos por otras herramientas. Si no traen `total_g` ni `remaining_g`, asume una bobina llena de 1000 g.
- Los lectores OpenSpool **ignoran** los campos extra, así que un tag de Bobina NFC sigue funcionando en ellos.
- Al escribir, Bobina NFC reemplaza el contenido NDEF completo del tag.

## Estructura en memoria (Type 2 Tag)

```
página 3 : Capability Container  E1 10 3E 00   (NTAG215: 0x3E × 8 = 496 bytes)
página 4…: 03 LL  D2 10 PL  "application/json"  {json…}  FE  00 00…
           │  │   │  │  │
           │  │   │  │  └ largo del payload
           │  │   │  └ largo del tipo (16)
           │  │   └ cabecera del registro: MB|ME|SR, TNF=MIME
           │  └ largo del mensaje NDEF
           └ TLV NDEF                                  FE = fin
```

El código que arma y lee esto está en `firmware/bobina-nfc/ndef.cpp`. No depende de Arduino y tiene pruebas en `tests/`.
