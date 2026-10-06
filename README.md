# BIT-tamagotchi

Tamagotchi musicale su **Waveshare ESP32-C6-Touch-LCD-1.69**: ESP32-C6, LCD ST7789V2 240×280, touch CST816T, codec audio ES8311, IMU QMI8658, RTC PCF85063.

## Setup (Windows + VS Code)

1. **ESP-IDF v5.5.x**: installarlo con [ESP-IDF Installation Manager](https://dl.espressif.com/dl/esp-idf/) (offline installer per Windows) in un percorso senza spazi, per esempio `C:\esp`.
2. **Estensione VS Code**: installare *ESP-IDF* di Espressif. Se non trova l'installazione da sola: `Ctrl+Shift+P` → *ESP-IDF: Configure ESP-IDF Extension*.
3. **Scheda**: collegarla via USB-C. Compare come porta `COMx`, senza bisogno di driver. Se la scrittura del firmware fallisce: tenere premuto BOOT, premere RST, poi rilasciare BOOT.
4. Aprire questa cartella in VS Code, poi:
   - `ESP-IDF: Set Espressif Device Target` → `esp32c6`
   - `ESP-IDF: Select Port to Use` → la porta COM della scheda
   - `ESP-IDF: Build, Flash and Monitor`

Da *ESP-IDF Terminal* si può fare lo stesso con `idf.py set-target esp32c6`, `idf.py build` e `idf.py -p COMx flash monitor`. Per uscire dal monitor: `Ctrl+]`.

## Animazioni

Le animazioni stanno in `assets/` e si convertiscono in un header C con i frame in RGB565 (servono `ffmpeg` e `ffprobe` nel PATH):

```
python tools/mp4_to_frames.py assets/BIT_arancione.mp4            # -> main/bit_frames.h
python tools/mp4_to_frames.py assets/BIT_arancione.mp4 --preview preview.png
```

## Struttura

- `main/board_pins.h`: pinout della scheda, preso dalla demo ufficiale Waveshare
- `main/main.c`: inizializza il display e riproduce l'animazione in loop, ingrandita 3×
- `main/bit_frames.h`: file generato, non va modificato a mano
- `tools/`: script lato PC
