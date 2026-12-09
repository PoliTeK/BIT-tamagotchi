# Contribuire a BIT-tamagotchi

Grazie per voler dare una mano a far crescere il Bit! Il progetto ha bisogno di tre tipi di persone:

- **sviluppatori** firmware (C, ESP-IDF, LVGL, DSP audio, BLE);
- **designer** di pixel art, interfaccia e suoni;
- **chitarristi tester** che provano accordatore e allenamento con strumenti veri.

Prima di iniziare leggi la [roadmap](docs/ROADMAP.md) e le [specifiche](docs/SPECIFICHE.md).
I designer trovano tutti i vincoli tecnici nella [guida per il designer](docs/DESIGN_ASSETS.md).

## Flusso di lavoro

1. Cerca o apri una **issue** che descrive cosa vuoi fare, così evitiamo lavoro doppio.
2. Fai un **fork** del repository (oppure, se fai parte del team, crea un branch direttamente).
3. Crea un branch da `main` con un nome che dica cosa fa:
   - `feat/accordatore-yin` per una nuova funzionalità
   - `fix/touch-coordinate` per una correzione
   - `asset/bit-occhi-tondi` per nuovi asset
   - `docs/brief-asset` per la documentazione
4. Fai commit piccoli e leggibili (vedi sotto).
5. Apri una **Pull Request** verso `main` compilando il modello. La CI deve passare.
6. Almeno una persona del team rivede la PR prima del merge.

## Messaggi di commit

Usiamo [Conventional Commits](https://www.conventionalcommits.org/it/), in italiano:

```
feat(tuner): rilevamento f0 con YIN in virgola fissa
fix(bsp): offset verticale del display
asset(bit): animazione idle del corpo
docs: aggiorna la roadmap
```

Tipi ammessi: `feat`, `fix`, `asset`, `docs`, `refactor`, `test`, `build`, `ci`, `chore`.

## Codice

- **Framework**: ESP-IDF 5.5, target `esp32c6`. Vedi la sezione Setup del [README](README.md).
- **Stile**: C99, 4 spazi, niente tab. Il file [.clang-format](.clang-format) definisce la formattazione:
  `clang-format -i main/*.c` prima del commit.
- **Commenti** in italiano, brevi, solo dove il *perché* non è ovvio.
- **Logica pura separata dall'hardware**: regole di salute, rilevamento del pitch, formato delle melodie
  e protocollo di scambio non devono includere driver. Così si possono testare sul PC.
- **Niente virgola mobile nei percorsi critici**: l'ESP32-C6 non ha FPU. Nel DSP audio usa aritmetica intera
  o in virgola fissa.
- **Memoria**: 512 KB di SRAM e nessuna PSRAM. Gli asset stanno in flash (`const`), i buffer grandi
  vanno allocati una volta sola all'avvio.

### Compilare e caricare

```
idf.py set-target esp32c6
idf.py build
idf.py -p COMx flash monitor
```

Tutti i dettagli, anche per chi vuole solo caricare la demo, sono in [docs/FLASH.md](docs/FLASH.md).

### Provare senza la scheda

- **Test delle regole** sul PC: `cmake -S test/host -B build-host && cmake --build build-host && ctest --test-dir build-host`
- **Simulatore web**: l'interfaccia vera compilata in WebAssembly con Emscripten, vedi [docs/SIMULATORE.md](docs/SIMULATORE.md).
  Se tocchi `round_ui.c`, `bit_view.c` o `bit_game.c` provalo anche lì: la CI lo compila e ne fa gli screenshot a ogni PR.
  Le funzioni hardware nuove (in `bsp.h`, `bit_audio.h`, `bit_store.h`) vanno aggiunte anche in `sim/sim_hal.c`.

## Asset (grafica e suoni)

- I sorgenti sono le tavole del designer in `assets/` (SVG, più `personalize/` per occhi e bocche).
  I file generati dagli script in `tools/` (`assets/round/`, `main/round_layout.h`) non si modificano a mano.
- Segui formati, dimensioni e nomi della [guida per il designer](docs/DESIGN_ASSETS.md).
- Inviando un asset accetti che venga distribuito con licenza **CC BY-SA 4.0** (vedi [assets/LICENSE.md](assets/LICENSE.md)).
- Nella PR allega un'anteprima (GIF o PNG ingrandito) così la revisione è più veloce.

## Test con la chitarra

Se provi accordatore o allenamento, apri una issue con: modello di chitarra, se suonavi con microfono,
ampli o altro ingresso, distanza dal dispositivo, rumore dell'ambiente e cosa hai osservato
(note sbagliate, ritardi, lancetta instabile).

## Licenze

- Codice: **GPL-3.0** ([LICENSE](LICENSE)).
- Asset: **CC BY-SA 4.0** ([assets/LICENSE.md](assets/LICENSE.md)).
- Il logo Politek è escluso da entrambe.

## Comportamento

Partecipando accetti il [Codice di condotta](CODE_OF_CONDUCT.md).
