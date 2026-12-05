# Cómo contribuir

¡Gracias por querer ayudar! Bobina NFC es un proyecto pequeño. Cualquier aporte suma, desde contar que lo armaste hasta mandar código.

## Formas de ayudar

- **Probarlo en tu hardware** y abrir un *issue* con la placa, el lector y cómo te fue (fotos bienvenidas).
- **Reportar errores:** qué hiciste, qué esperabas y qué pasó. Si puedes, pega la salida del monitor serie (115200 baudios).
- **Traducciones:** los textos de la interfaz están en el objeto `T` de `firmware/web/index.html`.
- **Código:** revisa los *issues* y la lista "Ideas para lo que sigue" del README.

## Antes de mandar un PR

```bash
make -C tests                 # pruebas del formato del tag
node tools/mock_server.js     # prueba la interfaz en http://localhost:8080
python3 tools/embed_ui.py     # si cambiaste firmware/web/index.html
```

- No edites `web_ui.h` a mano: se genera con `tools/embed_ui.py`.
- Mantén `ndef.cpp` y `spool.cpp` sin dependencias de Arduino, así se pueden probar en la PC.
- Si cambias el formato del tag, actualiza `docs/formato-tag.md` y sigue siendo compatible con OpenSpool.
- Commits y PRs en español o inglés, como te sea más cómodo.

## Contributing in English

English is welcome everywhere: issues, PRs and code comments. The steps are the same as above.
