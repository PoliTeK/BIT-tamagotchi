# Roadmap del firmware

Il software si costruisce per fasi. Ogni fase:

- corrisponde a una **Milestone** su GitHub;
- si chiude con una **demo** che si può caricare sulla scheda e provare;
- lascia il firmware sempre compilabile su `main`.

La fase F5 (accordatore) è il rischio tecnico più grosso: può partire in parallelo a F2–F4.

## Stack tecnico

- **ESP-IDF 5.5**, target `esp32c6`.
- **LVGL 9** tramite `espressif/esp_lvgl_port` per l'interfaccia.
- Componenti dall'[ESP Component Registry](https://components.espressif.com/):
  - `esp_lcd_touch_cst816s` per il touch;
  - `esp_codec_dev` per il codec audio ES8311;
  - `esp-dsp` per le routine DSP ottimizzate;
  - `espressif/button` per il tasto laterale e PWR;
  - `joltwallet/littlefs` per il file system delle melodie.
- **NimBLE** (incluso in ESP-IDF) per il Bluetooth Low Energy.

### Vincoli della piattaforma

- CPU RISC-V single-core a 160 MHz **senza FPU**: il DSP audio va scritto in virgola fissa.
- 512 KB di SRAM, **nessuna PSRAM**: niente framebuffer doppio a schermo intero, asset in flash.
- 16 MB di flash: c'è spazio per asset e melodie.
- Solo **BLE 5** (niente Bluetooth Classic): basta per lo scambio di melodie.

## Struttura del codice (obiettivo)

```
main/              app_main, avvio dei task
components/
  bsp/             display, touch, retroilluminazione PWM, I2C, RTC, batteria, pulsanti, codec
  bit_core/        stato del Bit, regole di salute, impostazioni (C puro, testabile sul PC)
  bit_sprite/      motore sprite: livelli, cambio palette, ancore, animazioni
  pitch/           rilevamento f0 in virgola fissa (YIN), conversione in nota e cents (C puro)
  audio/           cattura microfono I2S e sintetizzatore per la riproduzione
  ui/              schermate LVGL: boot, onboarding, home, training, accordatore, musica, impostazioni
  storage/         NVS (impostazioni, stato del Bit) e LittleFS (melodie)
  ble_swap/        servizio GATT per lo scambio di melodie
tools/             conversione asset (PNG/Aseprite -> C/bin) e utility
test/host/         test unitari che girano sul PC
```

La **logica pura** (salute, pitch, formato delle melodie, protocollo di scambio) non include driver.
Si testa sul PC con Unity e con il target `linux` di ESP-IDF, anche in CI.
È la parte più adatta per chi vuole contribuire senza avere la scheda.

---

## F0: Fondamenta — demo pronta
**Demo**: sette pagine da scorrere (griglia e angoli, colori, dimensioni del Bit, touch, testi, sistema). Serve per verificare la scheda e come riferimento per il designer.

- [x] Componente `components/bsp`: display, retroilluminazione, touch, LVGL, alimentazione, pulsanti, batteria
- [x] LVGL 9.3 con `esp_lvgl_port` (due buffer parziali da 40 righe in SRAM interna)
- [x] Driver touch CST816T e navigazione a swipe (tileview LVGL)
- [x] Retroilluminazione in PWM (LEDC) con slider della luminosità
- [x] Tasti PWR e BOOT (clic, doppio clic, pressione lunga) gestiti in un task dedicato
- [x] Lettura della tensione della batteria (ADC1 canale 0, partitore 1:3)
- [x] Pagina *Griglia* con area sicura e archi di raggio 30/40/50 px per misurare gli angoli
- [x] Tabella delle partizioni: app da 6 MB e 8 MB per i dati
- [ ] Prova sulla scheda: misurare il raggio degli angoli e aggiornare template e guida del designer
- [ ] CI che compila il firmware a ogni PR (workflow pronto in `.github/workflows/build.yml`, da verificare alla prima PR)

## F1: Pipeline degli asset
**Demo**: Bit composto da livelli segnaposto, con colore cambiabile.

- [ ] `tools/sprites.py`: dai PNG consegnati dal designer (formato in [DESIGN_ASSETS.md](DESIGN_ASSETS.md)) ad asset a 4–8 bpp con palette e ancore (sostituisce `mp4_to_frames.py`)
- [ ] Partizione dati in flash per gli asset (oppure array `const` generati)
- [ ] Motore sprite: composizione corpo + occhi + bocca + accessori sulle ancore di ogni frame
- [ ] Cambio colore del corpo sostituendo la rampa di palette segnaposto

## F2: Avvio e navigazione
**Demo**: avvio completo e menu navigabile.

- [ ] Animazione del logo Politek e dissolvenza
- [ ] Animazione di comparsa del Bit
- [ ] Home con il Bit e la barra di stato
- [ ] Navigazione a swipe tra Home, Training, Accordatore, Musica (schermate vuote)
- [ ] Tasto laterale che apre le Impostazioni
- [ ] Impostazioni: luminosità e Always On (a riposo si vede solo il Bit che dorme, con colori sbiaditi)

## F3: Onboarding e salvataggio
**Demo**: primo avvio guidato che resta salvato dopo il riavvio.

- [ ] Wizard: colore → bocca → occhi → accessorio 1 → accessorio 2 → conferma
- [ ] Pop-up 2 (tutorial swipe) e pop-up 3 (panoramica delle sezioni)
- [ ] Salvataggio in NVS di aspetto, impostazioni e flag "primo avvio fatto"
- [ ] Impostazioni: "Cambia Bit" e "Reset Bit"

## F4: Tempo e salute
**Demo**: Bit sano, malato o morto simulando le date.

- [ ] Driver RTC PCF85063 (lettura e scrittura dell'ora)
- [ ] Macchina a stati della salute in `bit_core` (0–2 giorni bene, 2–4 stanco, 4–6 male, da 6 morto), con test sul PC
- [ ] Morte: azzera i punti, il Bit resta
- [ ] Gestione dell'ora persa quando la batteria si scarica del tutto
- [ ] Risparmio energetico: spegnimento dello schermo, light sleep, risveglio con tasto o tocco
- [ ] Animazioni del Bit per ogni stato di salute

## F5: Accordatore
**Demo**: accordatore funzionante con la reazione del Bit.

- [ ] Codec ES8311 e microfono via I2S a 16 kHz
- [ ] Algoritmo YIN in virgola fissa (`components/pitch`), con test sul PC su file WAV registrati
- [ ] Conversione f0 → nota e cents, filtro per stabilizzare la lancetta
- [ ] Interfaccia: lancetta, corda rilevata, selezione manuale, stato verde "intonato"
- [ ] Preset: Standard, Drop D, Half-Step Down
- [ ] Prove con chitarre vere e scelta dell'ingresso audio (vedi [HARDWARE.md](HARDWARE.md))

## F6: Training
**Demo**: allenamento completo che aggiorna la salute.

- [ ] Formato degli esercizi (sequenze di note target) e primi esercizi di scale e arpeggi
- [ ] Confronto con la nota target (tolleranza ±10 cents) e calcolo della precisione
- [ ] Minuti validi sommati nella giornata (come un contapassi), obiettivo 30 minuti e soglia del 70%
- [ ] Reazioni del Bit: felice, si tura le orecchie, confuso
- [ ] Sessione valida → aggiornamento della salute
- [ ] Punti guadagnati con l'allenamento
- [ ] Negozio: accessori comprati con i punti, accessori bloccati con il lucchetto

## F7: Musica
**Demo**: comporre, ascoltare e salvare una melodia.

- [ ] Sintetizzatore semplice (onda quadra o triangolare) verso ES8311 e speaker
- [ ] Formato binario compatto delle melodie (tempo + note), con test sul PC
- [ ] Editor a griglia o pentagramma: aggiungere ed eliminare note
- [ ] Anteprima, salvataggio e libreria su LittleFS (niente duplicati, massimo 20–30 melodie)
- [ ] Impostazioni: volume

## F8: Scambio via Bluetooth
**Demo**: due dispositivi che si scambiano una melodia.

- [ ] Servizio GATT NimBLE per lo scambio
- [ ] Ricerca dei Bit vicini e scelta del partner
- [ ] Conferma su entrambi i dispositivi; scambio solo se entrambi hanno almeno una melodia
- [ ] Invio incrociato con controllo di integrità e animazioni di invio e ricezione

## F9: Rifinitura e v1.0
**Demo**: release v1.0.

- [ ] Indicatore della batteria e stato di ricarica
- [ ] Spegnimento e riavvio dalle Impostazioni
- [ ] Misura dei consumi e ottimizzazione
- [ ] Gestione degli errori (memoria piena, Bluetooth fallito, ora persa)
- [ ] Guida per l'utente
- [ ] Release su GitHub con i binari pronti da caricare
