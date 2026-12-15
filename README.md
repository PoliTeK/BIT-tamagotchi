<p align="center">
  <img src="assets/BIT_image.png" width="160" alt="Il Bit, una creatura arancione in pixel art" style="image-rendering: pixelated">
</p>

<h1 align="center">BIT tamagotchi</h1>

<p align="center">
  <b>Il tamagotchi per chitarristi: il tuo Bit sta bene solo se suoni con costanza.</b><br>
  Progetto open source di PoliTeK su Waveshare ESP32-C6-Touch-AMOLED-1.32 (display rotondo).
</p>

<p align="center">
  <a href="https://politek.github.io/BIT-tamagotchi/demo/"><b>▶ Provalo nel browser</b></a>
  ·
  <a href="https://politek.github.io/BIT-tamagotchi/flash/"><b>⚡ Carica il firmware</b></a>
  ·
  <a href="docs/FLASH.md">Istruzioni</a>
  ·
  <a href="CONTRIBUTING.md">Contribuire</a>
</p>

<p align="center">
  <a href="https://github.com/PoliTeK/BIT-tamagotchi/actions/workflows/build.yml"><img src="https://github.com/PoliTeK/BIT-tamagotchi/actions/workflows/build.yml/badge.svg" alt="Build"></a>
  <a href="https://github.com/PoliTeK/BIT-tamagotchi/releases"><img src="https://img.shields.io/github/v/release/PoliTeK/BIT-tamagotchi?include_prereleases&label=versione" alt="Ultima versione"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/codice-GPL--3.0-blue" alt="Licenza codice GPL-3.0"></a>
  <a href="assets/LICENSE.md"><img src="https://img.shields.io/badge/asset-CC%20BY--SA%204.0-lightgrey" alt="Licenza asset CC BY-SA 4.0"></a>
</p>

---

## Cos'è

BIT è un piccolo dispositivo da tenere vicino alla chitarra. Dentro vive il **Bit**, una creatura che sta bene
solo se ti alleni: il microfono ascolta cosa suoni e ogni minuto suonato e intonato vale punti.

Questa è la **demo v0.1.0**. Contiene:

- **Primo avvio**: tre pop-up di presentazione e la creazione del Bit (colore, occhi, bocca e colore dell'interfaccia).
- **Pratica**: sessione libera o a tempo con il metronomo (40–208 BPM, 2/4, 3/4, 4/4, 6/8). Un minuto vale se suoni
  per almeno un quarto del tempo e almeno il 60% delle note è intonato: 10 punti, 20 a tempo. A fine sessione c'è un riepilogo.
- **Obiettivo e salute**: l'obiettivo del giorno sono 30 minuti validi di fila. Senza obiettivo il Bit si stanca dopo 2 giorni,
  si ammala dopo 4 e muore dopo 6; raggiungendolo guarisce. Da morto si riporta in vita perdendo i punti e metà dei livelli.
- **Accorda**: accordatore per chitarra in accordatura standard, con La a 440, 432 o 430 Hz. Il Bit è felice se sei intonato.
- **Livelli**: i punti accumulati fanno salire di livello (fino al 99) lungo un percorso animato.
- **Negozio e Cosmetici**: accessori da comprare con i punti (alcuni si sbloccano con i livelli) e da far indossare al Bit dai Cosmetici, che si aprono dalle Impostazioni.
- **Impostazioni** (swipe dall'alto): luce, suono, batteria, spegnimento e reset.
- **Tutto salvato**: lo stato resta dopo lo spegnimento e il tempo continua a contare.

Le regole complete sono in [docs/SPECIFICHE.md](docs/SPECIFICHE.md).

> **Modalità demo** (attiva di default): un giorno dura 5 minuti e un minuto di pratica 6 secondi, così si vede tutto
> in poco tempo. Un doppio clic su BOOT fa passare subito al giorno dopo. Si disattiva in `idf.py menuconfig` → *BIT - gioco*.

## Provalo senza il device

Il **[simulatore](https://politek.github.io/BIT-tamagotchi/demo/)** esegue nel browser lo stesso codice del firmware,
compilato in WebAssembly: stesse schermate, stesse regole, stesso riconoscimento delle note. Per l'accordatore e la pratica
puoi usare il microfono del computer o una corda simulata. Dettagli e build in locale: [docs/SIMULATORE.md](docs/SIMULATORE.md).

## Caricalo sul device

Serve la scheda **[Waveshare ESP32-C6-Touch-AMOLED-1.32](https://www.waveshare.com/product/esp32-c6-touch-amoled-1.32.htm)**
e un cavo USB-C dati.

- **Dal browser** (Chrome o Edge): apri la **[pagina del flasher](https://politek.github.io/BIT-tamagotchi/flash/)**,
  premi *Collega e installa* e scegli la porta della scheda. Nessuna installazione, nessun driver.
- **Da terminale**: scarica `bit-tamagotchi-completo.bin` dalle [Release](https://github.com/PoliTeK/BIT-tamagotchi/releases) e
  `python -m esptool --chip esp32c6 write_flash 0x0 bit-tamagotchi-completo.bin`
- **Dai sorgenti** con ESP-IDF 5.5: `idf.py set-target esp32c6 && idf.py build && idf.py -p COMx flash monitor`

Tutti i passaggi e la soluzione ai problemi più comuni: **[docs/FLASH.md](docs/FLASH.md)**.

### Comandi

| | |
|---|---|
| Tocco | pulsanti disegnati sullo schermo; tocca il Bit per farlo saltare |
| Swipe a destra | indietro |
| Swipe dall'alto in basso | impostazioni |
| PWR clic | schermo acceso/spento (si spegne da solo dopo 3 minuti senza tocchi) |
| PWR tenuto 5 s | spegnimento, salvando tutto |
| BOOT doppio clic | giorno dopo (solo modalità demo) |
| BOOT tenuto premuto | pagine dei test hardware, e ritorno (per sviluppatori) |

## Hardware

| | |
|---|---|
| Microcontrollore | ESP32-C6, RISC-V 160 MHz, 512 KB SRAM, 16 MB flash, Bluetooth LE 5 |
| Display | AMOLED rotondo 1,32" 466×466 (CO5300 su QSPI), touch CST820 |
| Audio | codec ES8311, microfono, amplificatore e speaker |
| Altro | caricatore LiPo, tasti PWR e BOOT. **Niente RTC**: il firmware usa un orologio virtuale |

Il **case da stampare in 3D** (STL, STEP e Rhino) e le istruzioni di stampa e montaggio sono in
[hardware/case](hardware/case/README.md).

Pinout e dettagli in [docs/HARDWARE.md](docs/HARDWARE.md). Il firmware supporta ancora la prima scheda usata,
la ESP32-C6-Touch-LCD-1.69 (240×280), con il primo prototipo dell'interfaccia: vedi `sdkconfig.defaults.lcd169`.

## Sviluppo

- **Firmware**: ESP-IDF 5.5, LVGL 9.3. Setup in [docs/FLASH.md](docs/FLASH.md#c-compilando-i-sorgenti).
- **Test sul PC** delle regole del gioco:
  `cmake -S test/host -B build-host && cmake --build build-host && ctest --test-dir build-host`
- **Simulatore**: `emcmake cmake -S sim -B build-sim && cmake --build build-sim` ([docs/SIMULATORE.md](docs/SIMULATORE.md)).
- **Grafiche**: le schermate nascono dalle tavole del designer (`assets/*.svg`) con `tools/estrai_interfacce.py`
  (servono Pillow ed Edge), che scrive `assets/round/` e `main/round_layout.h`. Durante la build `tools/png_to_lvgl.py`
  converte i PNG in C. Guida per il designer: [docs/DESIGN_ASSETS.md](docs/DESIGN_ASSETS.md).
- **CI** (`.github/workflows/build.yml`): a ogni push compila firmware e simulatore e lancia i test; su `main` pubblica il sito
  (pagina, simulatore e flasher); su un tag `v*` crea la Release con il firmware.

### Struttura

```
main/
  main.c              avvio: scheda, audio, interfaccia
  round_ui.c          interfaccia del display rotondo: schermate, carosello, sessioni, accordatore, negozio
  bit_view.c          il Bit: corpo ricolorato, occhi, bocca, accessorio, espressioni
  bit_game.c          stato del Bit in memoria: giorni, salvataggi, modalità demo
  ui_font.c           font del designer (Pixel Operator, 8-bit Arcade) con tiny_ttf
  round_layout.h      posizioni e zone di tocco, generato da tools/estrai_interfacce.py
  demo_ui.c           pagine dei test hardware
  proto_ui.c          primo prototipo, per la scheda LCD 1.69 (legacy)
components/
  bsp/                display, touch, LVGL, tasti, batteria, spegnimento, colore dell'interfaccia
  bit_core/           regole del gioco (C puro) e salvataggio in NVS con orologio virtuale
  pitch/              rilevamento della nota (YIN in aritmetica intera), C puro
  audio/              microfono, analisi del suono e suoni (ES8311)
sim/                  simulatore web (WebAssembly)
test/host/            test sul PC delle regole del gioco
hardware/case/         case stampabile in 3D: STL, STEP, Rhino e istruzioni
tools/                script lato PC: estrazione delle tavole e conversione delle immagini
assets/               tavole del designer, schermate generate, font (licenza CC BY-SA 4.0, con eccezioni)
docs/                 documentazione e sito (GitHub Pages)
  FLASH.md            caricare il firmware
  SIMULATORE.md       simulatore web
  SPECIFICHE.md       specifiche e regole del gioco
  ROADMAP.md          fasi di sviluppo e stato
  HARDWARE.md         scheda, pinout, cosa manca
  DESIGN_ASSETS.md    guida per il designer
partitions.csv        app da 10 MB, 5 MB per i dati
```

## Roadmap

| Fase | Contenuto | Stato |
|---|---|---|
| F0–F2 | Fondamenta, pipeline delle grafiche, avvio e navigazione | ✅ |
| F3 | Primo avvio e salvataggio | ✅ |
| F4 | Tempo e salute | ✅ (grafiche della salute in arrivo) |
| F5 | Accordatore | ✅ (prove con chitarre elettriche in corso) |
| F6 | Pratica, punti, livelli, negozio | ✅ prima versione |
| F7 | Compositore di melodie | da fare |
| F8 | Scambio via Bluetooth | da fare |
| F9 | Rifinitura e v1.0 | da fare |

Dettagli in [docs/ROADMAP.md](docs/ROADMAP.md) e novità in [CHANGELOG.md](CHANGELOG.md).

## Contribuire

Servono tre tipi di persone:

- **Sviluppatori** (C, ESP-IDF, LVGL, DSP audio, BLE): leggi [CONTRIBUTING.md](CONTRIBUTING.md).
  La logica pura e l'interfaccia si sviluppano e si provano anche senza la scheda, con i test sul PC e il simulatore.
- **Designer** di pixel art, interfaccia e suoni: parti dalla [guida per il designer](docs/DESIGN_ASSETS.md).
- **Chitarristi tester**: prova accordatore e pratica e apri una issue con quello che hai notato.

Partecipando accetti il [Codice di condotta](CODE_OF_CONDUCT.md).

## Licenze

- **Codice** (firmware, simulatore, script, sito): [GPL-3.0](LICENSE).
- **Asset** (grafica, animazioni, suoni) e **case 3D**: [CC BY-SA 4.0](assets/LICENSE.md).
- **Font**: Pixel Operator è CC0; 8-bit Arcade ha la licenza del suo autore (uso libero, non modificabile). Vedi [assets/LICENSE.md](assets/LICENSE.md).
- Il **logo PoliTeK** è un marchio di PoliTeK ed è escluso da tutte le licenze.
