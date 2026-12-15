# Novità

## v0.1.0-demo (dicembre 2026)

Prima demo pubblica, sulla scheda Waveshare ESP32-C6-Touch-AMOLED-1.32.

**Interfaccia**
- Tutte le schermate del designer sul display rotondo 466×466: logo, pop-up INFO, creazione del Bit, menu a carosello,
  Pratica, Accorda, Livelli, Negozio; Impostazioni a tendina con il
  bottone dei Cosmetici.
- Il Bit animato e personalizzabile (colore, occhi, bocca, accessorio) e colore dell'interfaccia a scelta.
- Font del designer (Pixel Operator e 8-bit Arcade) disegnati dal firmware.

**Gioco**
- Sessioni di pratica libere e a tempo con metronomo, minuti validi, punti, obiettivo del giorno e riepilogo.
- Salute del Bit (stanco, malato, morto) e ritorno in vita.
- Livelli con curva logaritmica, negozio di accessori, cosmetici.
- Stato salvato in NVS e orologio virtuale che conta anche durante lo spegnimento.
- Modalità demo: un giorno dura 5 minuti, doppio clic su BOOT per il giorno dopo.

**Audio**
- Accordatore con YIN in aritmetica intera, La a 440/432/430 Hz ed espressioni del Bit.
- Suoni dell'interfaccia e metronomo dallo speaker.

**Device**
- Luminosità, volume, batteria nelle impostazioni, schermo che si spegne da solo, spegnimento con PWR.

**Strumenti**
- [Simulatore web](https://politek.github.io/BIT-tamagotchi/demo/): il firmware compilato in WebAssembly.
- [Flasher web](https://politek.github.io/BIT-tamagotchi/flash/) e istruzioni in [docs/FLASH.md](docs/FLASH.md).
- CI che compila firmware e simulatore, pubblica il sito e crea le Release.

**Hardware**
- Case a goccia da stampare in 3D (STL, STEP, Rhino) con istruzioni di stampa e montaggio in `hardware/case/`.
