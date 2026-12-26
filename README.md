# Imán

Ecualizador que sigue la nota: las bandas se imantan a la fundamental, a sus armónicos o a las eses.

- `prototipo/index.html`: la interfaz con sonido, en una sola página. Analiza el audio entero antes de sonar.
- `motor/Iman.h`: el motor en vivo, en C++17 y sin dependencias. No agrega latencia al audio.
- `motor/pruebas.cpp`: pruebas y mediciones del motor.

## Correr las pruebas

```bash
g++ -std=c++17 -O2 motor/pruebas.cpp -o pruebas && ./pruebas
```

## Pendiente

- Plugin VST3 con el motor y la interfaz.
- Igualar volumen en vivo.
- Probar con canto y 808 reales.
