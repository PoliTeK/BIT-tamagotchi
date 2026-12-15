# Hardware

## Scheda: Waveshare ESP32-C6-Touch-AMOLED-1.32

Documentazione ufficiale: <https://www.waveshare.com/wiki/ESP32-C6-Touch-AMOLED-1.32>

| Componente | Dettagli | Uso nel progetto |
|---|---|---|
| **ESP32-C6** | RISC-V single-core 160 MHz, 512 KB SRAM, nessuna PSRAM, nessuna FPU, Wi-Fi 6, BLE 5, USB-Serial-JTAG integrata | tutto il firmware |
| **Flash** | 16 MB | firmware con le grafiche (app da 10 MB) e dati (5 MB) |
| **Display** CO5300 | AMOLED rotondo 1,32", 466×466, RGB565, QSPI a 40 MHz | interfaccia e Bit |
| **Touch** CST820 | capacitivo, I2C (driver compatibile CST816S) | tocchi e swipe |
| **Codec audio** ES8311 | mono, I2S a 16 kHz | microfono e speaker |
| **Microfono** | onboard | accordatore e pratica |
| **Amplificatore e speaker** | inclusi, acceso dal GPIO 23 | suoni dell'interfaccia e metronomo |
| **Caricatore** | LiPo 3,7 V | alimentazione portatile |
| **Pulsanti** | PWR (laterale) e BOOT | PWR: schermo acceso/spento, tenuto 5 s spegne; BOOT: solo sviluppo e demo |

**Niente RTC**: la scheda non ha un orologio con batteria. Il firmware usa un **orologio virtuale**
(`components/bit_core/bit_store.c`) che riparte dall'ora salvata in NVS e che, durante lo "spegnimento"
(deep sleep con la batteria collegata), continua a contare con il timer RTC interno dell'ESP32-C6.
Se la batteria si stacca del tutto, il tempo passato da spento si perde.

Il pinout usato dal firmware è in [`components/bsp/include/board_pins.h`](../components/bsp/include/board_pins.h),
ricavato dalle demo ufficiali Waveshare:

| Funzione | GPIO |
|---|---|
| Display QSPI: SCLK, D0, D1, D2, D3, CS, RST | 18, 19, 20, 10, 11, 22, 21 |
| I2C condiviso (touch, codec): SDA, SCL | 8, 7 |
| Tasto PWR / tasto BOOT | 1 / 9 |
| Mantenimento dell'alimentazione (`BAT_EN`) | 2 |
| Tensione della batteria (ADC1 canale 0, partitore 1:3) | 0 |
| I2S del codec: MCLK, BCLK, WS, DIN (microfono), DOUT (speaker) | 15, 3, 5, 4, 6 |
| Accensione dell'amplificatore | 23 |

> Il GPIO 2 (`BAT_EN`) deve restare **alto**, altrimenti la scheda si spegne quando va a batteria.

Note sul display:
- il pannello parte dalla colonna 6 del controller (`LCD_GAP_X`) ed è ruotato di 180°;
- la luminosità si regola con un comando al pannello (0x51): non c'è retroilluminazione;
- non c'è PSRAM, quindi LVGL disegna in due buffer parziali da 40 righe;
- il colore dell'interfaccia scelto dall'utente viene applicato mentre si invia ogni zona al pannello
  (`flush_start_cb` in `components/bsp/bsp_display.c`).

## Cosa manca

### 1. Batteria
**LiPo 3,7 V**. La capacità dipende dal case e dall'autonomia voluta: indicativamente 500–1000 mAh.
Lo schermo è il consumo principale: si spegne da solo dopo 3 minuti senza tocchi (tranne durante pratica e accordatore).

### 2. Ingresso della chitarra
Una chitarra elettrica senza amplificatore produce pochissimo suono. Il microfono onboard la sente bene
vicino all'ampli o con una chitarra acustica; il rumore dell'ambiente peggiora la precisione. Le opzioni:

| Opzione | Pro | Contro |
|---|---|---|
| **A. Solo microfono onboard** (scelta attuale) | nessun hardware in più | poco segnale dalla chitarra elettrica, sensibile al rumore |
| **B. Pickup piezo a clip** sulla paletta (come gli accordatori commerciali) | sente le vibrazioni, ignora il rumore, economico | serve un piccolo circuito di adattamento e un connettore |
| **C. Ingresso jack 6,35 mm** con buffer ad alta impedenza (op-amp, ~1 MΩ) | segnale pulito, la soluzione più precisa | serve una scheda aggiuntiva; il codec ha un solo ingresso |

Per ora il firmware usa l'opzione A. Una scheda aggiuntiva B o C è un buon punto di ingresso per chi fa elettronica.

### 3. Case
Il case a goccia da stampare in 3D è in [`hardware/case`](../hardware/case/README.md):
- file STL per lo slicer, STEP e il sorgente Rhino per modificarlo;
- impostazioni di stampa e istruzioni di montaggio.

Lascia accessibili il tasto laterale e la porta USB-C, ha la griglia per microfono e speaker e il foro per il laccetto.

## Lista della spesa per un prototipo

- Waveshare ESP32-C6-Touch-AMOLED-1.32
- Batteria LiPo 3,7 V con il connettore della scheda
- Cavo USB-C **dati** (non solo ricarica)
- Il [case stampato in 3D](../hardware/case/README.md) e tre viti M2×10 per chiuderlo
- (per le prove dell'ingresso chitarra) pickup piezo, jack 6,35 mm, op-amp rail-to-rail a ingresso JFET o CMOS, breadboard

## Legacy: Waveshare ESP32-C6-Touch-LCD-1.69

La prima scheda usata nel progetto (LCD ST7789V2 240×280, touch CST816T, IMU QMI8658, RTC PCF85063 senza batteria tampone).
Il firmware la supporta ancora con il primo prototipo dell'interfaccia (`main/proto_ui.c`, grafiche in `assets/figma/`):
si sceglie in `menuconfig` → *BIT - scheda*, oppure si compila con `sdkconfig.defaults.lcd169` (istruzioni nel file).
Non riceve le nuove funzioni della demo.

| Funzione | GPIO |
|---|---|
| Display SPI: SCLK, MOSI, DC, RST, CS, retroilluminazione | 1, 2, 3, 4, 5, 6 |
| I2C condiviso (touch, RTC, IMU, codec): SDA, SCL | 8, 7 |
| Interrupt del touch | 11 |
| Tasto PWR / tasto BOOT | 18 / 9 |
| Mantenimento dell'alimentazione (`BAT_EN`) | 15 |
| Tensione della batteria (ADC1 canale 0, partitore 1:3) | 0 |
| I2S del codec: MCLK, BCLK, DIN, WS, DOUT | 19, 20, 21, 22, 23 |
