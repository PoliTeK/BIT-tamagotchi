# Simulatore web

Il simulatore è **il firmware vero** compilato in WebAssembly: le stesse sorgenti dell'interfaccia
(`main/round_ui.c`, `bit_view.c`, `bit_game.c`, `ui_font.c`), le stesse regole (`components/bit_core/bit_core.c`),
lo stesso riconoscimento delle note (`components/pitch/pitch.c`) e le stesse immagini, con LVGL alla stessa versione.
Cambia solo lo strato che parla con l'hardware: `sim/sim_hal.c` implementa le funzioni di `bsp.h`, `bit_audio.h`
e `bit_store.h` usando il browser.

Online: **<https://politek.github.io/BIT-tamagotchi/demo/>**, aggiornato a ogni push su `main`.

## Come si usa

| Sul device | Nel simulatore |
|---|---|
| Tocco e swipe sullo schermo | mouse o dito sullo schermo |
| Tasto PWR | pulsante PWR accanto allo schermo o tasto <kbd>P</kbd>; tenuto 5 s spegne |
| Doppio clic su BOOT (giorno dopo, modalità demo) | pulsante *Giorno dopo* o tasto <kbd>N</kbd> |
| Microfono | microfono del computer, oppure una **corda simulata** (tasti <kbd>1</kbd>…<kbd>6</kbd>, con l'intonazione regolabile) |
| Speaker | audio del browser (parte dopo il primo tocco sulla pagina) |
| Memoria NVS | localStorage del browser; *Reset del Bit* la cancella |
| Batteria | slider della tensione |

La modalità demo è attiva come nel firmware di default: un giorno dura 5 minuti e un minuto di pratica 6 secondi.

## Differenze rispetto al device

- La luminosità è simulata con un filtro sul canvas.
- Lo spegnimento con PWR tenuto 5 s mostra il device spento; un clic su PWR lo riaccende (ricaricando la pagina,
  come il riavvio del device) e il tempo passato da spento conta, finché la scheda del browser resta aperta.
- Chiudere la pagina equivale a staccare la batteria: il Bit riparte dall'ultimo stato salvato, senza contare il tempo passato.
- Le pagine dei test hardware (BOOT tenuto premuto) non ci sono.
- Il microfono del computer è diverso da quello della scheda: soglie e sensibilità possono cambiare un po'.

## Compilarlo in locale

Serve [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) (la versione usata dalla CI è in
`.github/workflows/build.yml`), CMake 3.20+ e Python 3. Dalla cartella del repo, in un terminale con `emsdk_env` attivo:

```
emcmake cmake -S sim -B build-sim -DCMAKE_BUILD_TYPE=Release
cmake --build build-sim
python -m http.server -d build-sim/www 8000
```

e apri <http://localhost:8000>. La pagina va servita da un server HTTP (non si apre con doppio clic sul file).

- La prima configurazione scarica LVGL da GitHub. Se hai già compilato il firmware puoi usare la copia locale:
  `-DLVGL_DIR=managed_components/lvgl__lvgl`.
- Le immagini sono convertite dagli stessi PNG di `assets/round/` con `tools/png_to_lvgl.py`, come nel firmware:
  dopo aver rigenerato le grafiche basta ricompilare.

### Prova automatica

`sim/test/smoke.mjs` fa girare il simulatore in Node.js senza browser: esegue il primo avvio con dei tocchi,
apre accordatore e impostazioni, controlla che lo schermo non resti nero e salva gli screenshot.

```
node sim/test/smoke.mjs build-sim/www build-sim/screenshots
```

La CI lo esegue a ogni push e usa gli screenshot nella pagina principale del sito.

## Come è fatto

```
sim/
  CMakeLists.txt      build con Emscripten: LVGL, interfaccia del firmware, immagini e font
  lv_conf.h           configurazione di LVGL uguale a quella del firmware (sdkconfig.defaults)
  sim_hal.c           display, touch, tasti, audio, salvataggio e orologio al posto dell'hardware
  shim/               header minimi di ESP-IDF (esp_err.h, esp_log.h, sdkconfig.h, i2c)
  embed_file.py       font TTF in array C (al posto di EMBED_FILES)
  web/                pagina: index.html, sim.js, sim.css
  test/smoke.mjs      prova automatica con screenshot
```

La pagina chiama le funzioni `sim_*` esportate da `sim_hal.c` (passo di LVGL, buffer dello schermo, eventi del
puntatore e dei tasti, campioni audio a 16 kHz) e fornisce al firmware salvataggio e suoni in `Module.bitHost`.
Il cambio di colore dell'interfaccia è lo stesso calcolo di `flush_start_cb` in `components/bsp/bsp_display.c`:
se cambia lì, va aggiornato anche in `sim_hal.c`.
