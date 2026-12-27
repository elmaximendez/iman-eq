# Imán

Ecualizador que sigue la nota: las bandas se imantan a la fundamental, a sus armónicos o a las eses.

![Imán](docs/curva.png)

- `plugin/`: el VST3, con el motor y la interfaz nativa (JUCE 8 y OpenGL).
- `prototipo/index.html`: la interfaz con sonido, en una sola página. Analiza el audio entero antes de sonar.
- `motor/Iman.h`: el motor en vivo, en C++17 y sin dependencias. No agrega latencia al audio.
- `motor/pruebas.cpp`: pruebas y mediciones del motor.

## Correr las pruebas

```bash
g++ -std=c++17 -O2 motor/pruebas.cpp -o pruebas && ./pruebas
```

## Instalar en Windows

Cada cambio en `main` compila el plugin. En **Actions**, abrí la última corrida, bajá `Iman-Windows-VST3`, descomprimilo y copiá `Iman.vst3` a `C:\Program Files\Common Files\VST3`.

## Activación

La primera vez, Imán pide la clave que Gumroad genera con la compra. La verifica por internet, cuenta un equipo (3 por clave) y guarda la activación en `%APPDATA%\Phone Studio\Iman\licencia.txt`; después no se vuelve a conectar. Sin activar, el audio pasa sin cambios. Para liberar una clave que llegó al límite, en Gumroad entrá a la venta y tocá **Reset** en **Uses**.

El código está en `plugin/Licencia.cpp`. En Linux hace falta `libcurl4-openssl-dev` para compilar.

## Compilar

```bash
cmake -S plugin -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release --target Iman_VST3
```

Con `-DIMAN_PRUEBAS=ON` se compila también `ImanPruebas`, que prueba el plugin entero. Con `--ver` abre la pantalla con una voz sintética.

## Pendiente

- Probar en FL Studio, con canto y 808 reales.
- Presets propios del usuario.

JUCE y la tipografía Archivo (licencia en `plugin/fuentes/OFL.txt`) tienen sus propias licencias.
