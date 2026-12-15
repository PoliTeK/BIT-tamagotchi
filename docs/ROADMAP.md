# Roadmap del firmware

Il software si costruisce per fasi. Ogni fase si chiude con una **demo** che si può caricare sulla scheda
(o provare nel [simulatore](SIMULATORE.md)) e lascia il firmware sempre compilabile su `main`.

**Stato attuale: demo v0.1.0** (dicembre 2026). Interfaccia completa del designer sul display rotondo,
regole del gioco, pratica, accordatore, livelli, negozio e salvataggio. Mancano melodie, Bluetooth ed esercizi guidati.

## Stack tecnico

- **ESP-IDF 5.5**, target `esp32c6`.
- **LVGL 9.3** tramite `espressif/esp_lvgl_port`, con `tiny_ttf` per i font del designer.
- Componenti dall'[ESP Component Registry](https://components.espressif.com/): `esp_lcd_sh8601` (pannello CO5300),
  `esp_lcd_touch_cst816s` (touch CST820), `esp_codec_dev` (codec ES8311), `espressif/button` (PWR e BOOT).
- Previsti: **NimBLE** (incluso in ESP-IDF) per lo scambio di melodie, LittleFS per la libreria di melodie.

### Vincoli della piattaforma

- CPU RISC-V single-core a 160 MHz **senza FPU**: il DSP audio è in aritmetica intera.
- 512 KB di SRAM, **nessuna PSRAM**: due buffer di disegno parziali da 40 righe, grafiche in flash.
- 16 MB di flash: app da 10 MB (le schermate occupano circa 6 MB), 5 MB per i dati.
- Solo **BLE 5** (niente Bluetooth Classic): basta per lo scambio di melodie.

## Struttura del codice

```
main/              avvio, interfaccia (round_ui), Bit disegnato (bit_view), stato in memoria (bit_game), font
components/
  bsp/             display, touch, LVGL, luminosità, tasti, batteria, spegnimento
  bit_core/        regole del Bit (C puro, testato sul PC) e salvataggio in NVS con orologio virtuale
  pitch/           rilevamento f0 (YIN in aritmetica intera), nota e cents (C puro)
  audio/           microfono, analisi del suono e suoni a onda quadra (ES8311)
sim/               simulatore web: la stessa interfaccia compilata in WebAssembly
tools/             conversione delle tavole del designer e delle immagini
test/host/         test unitari che girano sul PC
```

La **logica pura** (regole, pitch) non include driver: si testa sul PC (`test/host`) e gira identica nel simulatore.

---

## F0: Fondamenta ✅
- [x] Componente `components/bsp`: display, touch, LVGL, alimentazione, pulsanti, batteria
- [x] Display rotondo AMOLED 466×466 (CO5300) e supporto legacy per la LCD 1.69
- [x] Tasti PWR e BOOT (clic, doppio clic, pressione lunga)
- [x] Pagine dei test hardware (BOOT tenuto premuto)
- [x] CI: test sul PC, build del firmware, simulatore e sito

## F1: Pipeline degli asset ✅
- [x] `tools/estrai_interfacce.py`: dalle tavole SVG del designer alle schermate, toppe, posizioni e zone di tocco
- [x] `tools/png_to_lvgl.py` durante la build: RGB565, RGB565A8 e maschere A8
- [x] Bit componibile: corpo ricolorabile, occhi, bocca e accessorio agganciati a ogni fotogramma

## F2: Avvio e navigazione ✅
- [x] Logo PoliTeK con dissolvenza
- [x] Menu a carosello animato: il Bit, Pratica, Accorda, Livelli, Negozio; Cosmetici dentro le Impostazioni
- [x] Swipe a destra per tornare indietro, impostazioni con uno swipe dall'alto
- [x] Impostazioni: Luce, Suono, batteria, Arresto, Reset

## F3: Primo avvio e salvataggio ✅
- [x] Tre pop-up INFO, creazione del Bit (colore, occhi, bocca, colore dell'interfaccia) e conferma
- [x] Stato salvato in NVS con versione e CRC
- [x] Reset del Bit dalle impostazioni

## F4: Tempo e salute ✅
- [x] Orologio virtuale (la scheda non ha RTC) che conta anche durante lo spegnimento simulato
- [x] Salute in `bit_core`: stanco dopo 2 giorni senza obiettivo, malato dopo 4, morto dopo 6; test sul PC
- [x] Da morto si riporta in vita perdendo i punti e metà dei livelli
- [x] Modalità demo: un giorno dura 5 minuti, doppio clic su BOOT per passare al giorno dopo
- [x] Schermo spento dopo 3 minuti senza tocchi
- [ ] Grafiche dedicate agli stati di salute (in arrivo dal designer)

## F5: Accordatore ✅
- [x] Codec ES8311 e microfono via I2S a 16 kHz
- [x] YIN in aritmetica intera, corda e nota più vicine, mediana contro i salti d'ottava
- [x] Lancetta rosso/giallo/verde, corda rilevata, espressioni del Bit, La a 440/432/430 Hz
- [ ] Prove estese con chitarre elettriche e scelta dell'ingresso audio (vedi [HARDWARE.md](HARDWARE.md))
- [ ] Altre accordature (Drop D, Half-Step Down)

## F6: Pratica e progressi ✅ (prima versione)
- [x] Sessione libera e a tempo con metronomo (40–208 BPM, 2/4, 3/4, 4/4, 6/8)
- [x] Minuto valido se si suona e si è intonati; punti, obiettivo del giorno, riepilogo a fine sessione
- [x] Livelli con curva logaritmica e percorso animato
- [x] Negozio e Cosmetici: accessori comprati con i punti, alcuni sbloccati dai livelli
- [ ] Esercizi guidati con note target (scale, arpeggi)

## F7: Musica
- [ ] Formato binario compatto delle melodie, con test sul PC
- [ ] Editor a griglia, anteprima, libreria su LittleFS

## F8: Scambio via Bluetooth
- [ ] Servizio GATT NimBLE, ricerca dei Bit vicini, conferma su entrambi e scambio incrociato

## F9: Rifinitura e v1.0
- [ ] Stato di ricarica e misura dei consumi
- [ ] Gestione degli errori (memoria piena, Bluetooth fallito)
- [ ] Guida per l'utente
- [ ] Release v1.0
