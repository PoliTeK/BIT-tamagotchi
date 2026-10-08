<p align="center">
  <img src="assets/BIT_image.png" width="160" alt="Il Bit, una creatura arancione in pixel art" style="image-rendering: pixelated">
</p>

<h1 align="center">BIT tamagotchi</h1>

<p align="center">
  <b>Il tamagotchi per chitarristi: il tuo Bit sta bene solo se ti alleni con costanza.</b><br>
  Progetto open source di PoliTeK su Waveshare ESP32-C6-Touch-LCD-1.69.
</p>

<p align="center">
  <a href="https://politek.github.io/BIT-tamagotchi/"><b>▶ Pagina interattiva e simulatore</b></a>
  ·
  <a href="docs/ROADMAP.md">Roadmap</a>
  ·
  <a href="CONTRIBUTING.md">Contribuire</a>
  ·
  <a href="docs/DESIGN_ASSETS.md">Guida per il designer</a>
</p>

<p align="center">
  <a href="https://github.com/PoliTeK/BIT-tamagotchi/actions/workflows/build.yml"><img src="https://github.com/PoliTeK/BIT-tamagotchi/actions/workflows/build.yml/badge.svg" alt="Build"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/codice-GPL--3.0-blue" alt="Licenza codice GPL-3.0"></a>
  <a href="assets/LICENSE.md"><img src="https://img.shields.io/badge/asset-CC%20BY--SA%204.0-lightgrey" alt="Licenza asset CC BY-SA 4.0"></a>
</p>

---

## Cos'è

BIT è un piccolo dispositivo da tenere vicino alla chitarra. Dentro vive il **Bit**, una creatura che ti accompagna e che sta bene solo se suoni:

- **Training**: il microfono ascolta cosa suoni e confronta ogni nota con quella dell'esercizio. Una sessione vale se dura almeno **30 minuti** al giorno (si sommano, come un contapassi) con almeno il **70%** di note intonate. Il Bit balla quando suoni bene e si tura le orecchie quando stoni.
- **Salute**: fino a 2 giorni senza allenamento il Bit sta bene, poi è stanco, dopo 4 giorni sta male, dopo 6 muore e perde i punti.
- **Punti**: allenandosi si guadagnano punti per comprare accessori al Bit.
- **Accordatore**: riconosce la corda e indica se tirarla o allentarla. Preset Standard, Drop D e Half-Step Down.
- **Musica & Bluetooth**: componi una melodia su una griglia, salvala e scambiala con un altro Bit vicino.
- **Personalizzazione**: al primo avvio scegli colore, bocca, occhi e due accessori del tuo Bit.

La descrizione completa è in [docs/SPECIFICHE.md](docs/SPECIFICHE.md), insieme alle domande ancora aperte.

👉 **Prova il simulatore** nella [pagina interattiva](https://politek.github.io/BIT-tamagotchi/): primo avvio, personalizzazione, ciclo di salute e un accordatore che funziona davvero con il microfono del computer.

## Hardware

Scheda: **[Waveshare ESP32-C6-Touch-LCD-1.69](https://www.waveshare.com/wiki/ESP32-C6-Touch-LCD-1.69)**

| | |
|---|---|
| Microcontrollore | ESP32-C6, RISC-V 160 MHz, 512 KB SRAM, 16 MB flash, Bluetooth LE 5 |
| Display | ST7789V2 1,69" 240×280, touch CST816T |
| Audio | codec ES8311, microfono, amplificatore 3 W |
| Altro | RTC PCF85063, IMU QMI8658, caricatore LiPo, tasto laterale programmabile |

Per un prototipo completo servono anche uno **speaker** e una **batteria LiPo** (connettori MX1.25), e prima o poi un **ingresso per la chitarra** migliore del microfono. Tutti i dettagli sono in [docs/HARDWARE.md](docs/HARDWARE.md).

## Setup (Windows + VS Code)

1. **ESP-IDF v5.5.x**: installarlo con [ESP-IDF Installation Manager](https://dl.espressif.com/dl/esp-idf/) (offline installer per Windows) in un percorso senza spazi, per esempio `C:\esp`.
2. **Estensione VS Code**: installare *ESP-IDF* di Espressif. Se non trova l'installazione da sola: `Ctrl+Shift+P` → *ESP-IDF: Configure ESP-IDF Extension*.
3. **Scheda**: collegarla via USB-C. Compare come porta `COMx`, senza bisogno di driver. Se la scrittura del firmware fallisce: tenere premuto BOOT, premere RST, poi rilasciare BOOT.
4. Aprire questa cartella in VS Code, poi:
   - `ESP-IDF: Set Espressif Device Target` → `esp32c6`
   - `ESP-IDF: Select Port to Use` → la porta COM della scheda
   - `ESP-IDF: Build, Flash and Monitor`

Da *ESP-IDF Terminal* si può fare lo stesso con `idf.py set-target esp32c6`, `idf.py build` e `idf.py -p COMx flash monitor`. Per uscire dal monitor: `Ctrl+]`.

Su Linux e macOS valgono gli stessi comandi `idf.py`, dopo aver installato ESP-IDF seguendo la [guida ufficiale](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32c6/get-started/).

Al primo build ESP-IDF scarica LVGL e gli altri componenti dichiarati in `components/bsp/idf_component.yml` da [components.espressif.com](https://components.espressif.com). Se compare *Cannot establish a connection to the component registry* e internet funziona, il problema è il DNS del router: impostare sul PC un DNS pubblico (per esempio `1.1.1.1` o `8.8.8.8`) e riprovare.

> Dopo aver aggiornato il repo da una versione precedente, cancellare il file `sdkconfig` (viene rigenerato da `sdkconfig.defaults`), altrimenti partizioni e font di LVGL restano quelli vecchi.

### Caricare la demo senza compilare

Ogni build della CI produce i binari come *artifact* di GitHub Actions. Il file `bit-tamagotchi-completo.bin` è un'immagine unica da scrivere all'indirizzo `0x0`:

- dal browser, con [ESP Tool](https://espressif.github.io/esptool-js/) (Chrome o Edge): *Connect*, indirizzo `0x0`, *Program*;
- da terminale: `python -m esptool --chip esp32c6 write_flash 0x0 bit-tamagotchi-completo.bin`.

## Demo F0

La demo attuale serve a verificare la scheda e a dare al designer un riferimento sul display vero. Sette pagine da scorrere:

| Pagina | Cosa mostra |
|---|---|
| BIT | il Bit animato e la versione del firmware |
| 1 Griglia e angoli | quadretti da 20 px, area sicura e archi di raggio 30/40/50 px: quello che segue il bordo dà il raggio degli angoli |
| 2 Colori | la palette di partenza e due sfumature per vedere il banding a 16 bit |
| 3 Dimensioni del Bit | il Bit a 1×, 2× e 3× (tocca per cambiare) |
| 4 Touch | coordinate del tocco, reali e logiche |
| 5 Testi | font provvisori da 12 a 28 px |
| 6 Sistema | batteria, RAM, tempo di accensione, luminosità |

Tasti: **PWR** clic = Sistema, doppio clic = Home, tenuto 2 secondi = spegnimento (solo a batteria); **BOOT** clic = pagina successiva.

## Animazioni

Le animazioni stanno in `assets/` e si convertiscono in un header C con i frame in RGB565 (servono `ffmpeg` e `ffprobe` nel PATH):

```
python tools/mp4_to_frames.py assets/BIT_arancione.mp4            # -> main/bit_frames.h
python tools/mp4_to_frames.py assets/BIT_arancione.mp4 --preview preview.png
```

Questo script serve solo per il primo test. Nella fase F1 verrà sostituito da una pipeline che legge i PNG consegnati dal designer (formato nella [guida per il designer](docs/DESIGN_ASSETS.md)).

I template per il designer (palette, maschera dello schermo, tela del Bit, esempi di consegna) si rigenerano con `python tools/genera_template.py` (serve Pillow).

## Struttura

```
main/
  main.c            avvio: inizializza la scheda e crea l'interfaccia
  demo_ui.c         demo F0: le sette pagine
  bit_frames.h      file generato, non va modificato a mano
components/bsp/     tutto ciò che dipende dalla scheda: display, touch, LVGL, tasti, batteria
  include/board_pins.h  pinout, preso dalla demo ufficiale Waveshare
partitions.csv      app da 6 MB e 8 MB per i dati
tools/              script lato PC
assets/             grafica e animazioni (licenza CC BY-SA 4.0)
  templates/        template per il designer
docs/
  index.html        pagina interattiva (GitHub Pages)
  SPECIFICHE.md     specifiche funzionali e domande aperte
  ROADMAP.md        fasi di sviluppo del firmware
  HARDWARE.md       scheda, componenti mancanti, ingresso chitarra
  DESIGN_ASSETS.md  guida per il designer: come lavorare, file da consegnare, regole
```

## Roadmap

| Fase | Contenuto | Stato |
|---|---|---|
| F0 | Fondamenta: display, touch, tasti, LVGL, CI | demo pronta, da provare sulla scheda |
| F1 | Pipeline degli asset e Bit a livelli | da fare |
| F2 | Avvio, Home e navigazione a swipe | da fare |
| F3 | Onboarding e salvataggio | da fare |
| F4 | Orologio e salute del Bit | da fare |
| F5 | Accordatore | da fare |
| F6 | Training | da fare |
| F7 | Compositore di melodie | da fare |
| F8 | Scambio via Bluetooth | da fare |
| F9 | Rifinitura e v1.0 | da fare |

Dettagli e checklist in [docs/ROADMAP.md](docs/ROADMAP.md).

## Contribuire

Servono tre tipi di persone:

- **Sviluppatori** (C, ESP-IDF, LVGL, DSP audio, BLE): leggi [CONTRIBUTING.md](CONTRIBUTING.md). La logica pura si sviluppa e si testa anche senza la scheda.
- **Designer** di pixel art, interfaccia e suoni: parti dalla [guida per il designer](docs/DESIGN_ASSETS.md).
- **Chitarristi tester**: prova accordatore e allenamento e apri una issue con quello che hai notato.

Partecipando accetti il [Codice di condotta](CODE_OF_CONDUCT.md).

## Licenze

- **Codice** (firmware, script, pagina web): [GPL-3.0](LICENSE).
- **Asset** (grafica, animazioni, suoni): [CC BY-SA 4.0](assets/LICENSE.md).
- Il **logo Politek** è un marchio di PoliTeK ed è escluso da entrambe le licenze.
