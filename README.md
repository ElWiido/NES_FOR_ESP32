# ESP32 NES Emulator — Nofrendo + ST7789

Emulador NES completo para ESP32-WROOM-32 con pantalla ST7789 (320×240).

---

## Hardware requerido

| Componente     | Conexión         |
|----------------|------------------|
| ST7789 MOSI    | GPIO23           |
| ST7789 CLK     | GPIO18           |
| ST7789 CS      | GPIO5            |
| ST7789 DC      | GPIO2            |
| ST7789 RST     | GPIO4            |
| ST7789 BL/VCC  | 3.3V (siempre encendida) |
| Joystick X     | GPIO34 (ADC)     |
| Joystick Y     | GPIO35 (ADC)     |
| Botón A        | GPIO25 → GND     |
| Botón B        | GPIO26 → GND     |

> Los botones usan pull-up interno del ESP32.
> Conéctalos entre el GPIO y GND (sin resistencia externa necesaria).

---

## Controles NES

| Botón NES | Tu hardware     |
|-----------|-----------------|
| Arriba    | Joystick Y arriba |
| Abajo     | Joystick Y abajo  |
| Izquierda | Joystick X izquierda |
| Derecha   | Joystick X derecha   |
| A         | Botón GPIO25    |
| B         | Botón GPIO26    |

> Start y Select no están mapeados. Si necesitas Start/Select,
> puedes agregar 2 botones más en el archivo `psxcontroller.c`
> (bits 3 = Start, bit 0 = Select).

---

## Preparación del ROM

1. Coloca tu copia legal de `mario.nes` (o cualquier .nes) en la carpeta `assets/`
2. El archivo DEBE llamarse exactamente `mario.nes`
3. Si usas otro juego, cambia el nombre del archivo y actualiza en `main/CMakeLists.txt`:
   ```
   EMBED_FILES "../assets/TU_JUEGO.nes"
   ```
   Y en `main/main.c` cambia el símbolo:
   ```c
   extern const uint8_t mario_nes_start[] asm("_binary_TU_JUEGO_nes_start");
   extern const uint8_t mario_nes_end[]   asm("_binary_TU_JUEGO_nes_end");
   ```

---

## Compilar y flashear

```bash

# 3. Configura el target
idf.py set-target esp32

# 4. Compila
idf.py build

# 5. Flashea (ajusta el puerto)
idf.py -p COM(X) flash

# 6. Monitor serie (opcional)
idf.py -p COM(X) monitor
```

---

## Estructura del proyecto

```
esp32_nes/
├── CMakeLists.txt
├── sdkconfig.defaults       ← Pines y config hardware
├── partitions.csv           ← Tabla de particiones flash
├── assets/
│   └── mario.nes            ← TU ROM (no incluida)
├── main/
│   ├── CMakeLists.txt       ← Incluye EMBED_FILES
│   └── main.c               ← Entry point, carga ROM desde flash
└── components/
    ├── nofrendo/            ← Core del emulador (sin modificar)
    └── nofrendo-esp32/
        ├── psxcontroller.c  ← MODIFICADO: joystick + 2 botones
        ├── spi_lcd.c        ← Driver SPI (sin modificar)
        ├── video_audio.c    ← Render + input bridge (sin modificar)
        └── ...
```

---

## Notas importantes

- **ROM no incluida.** Debes proveer tu propia copia de `mario.nes` en la carpeta asssets.
- El sonido está deshabilitado (`CONFIG_SOUND_ENA` no seteado). El chip APU de Nofrendo
  produce audio I2S; si tienes un módulo MAX98357 puedes habilitarlo conectando a GPIO22/21/19.
- La resolución NES es 256×240. En la ST7789 de 320×240 queda centrada con 32px de margen
  a cada lado (manejado automáticamente por `spi_lcd.c`).
- Si el joystick está invertido en algún eje, cambia el signo en `psxcontroller.c`:
  ```c
  if (x < -JOY_DEAD) ...  →  if (x > JOY_DEAD) ...
  ```
