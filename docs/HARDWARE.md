# Hardware

## Scheda: Waveshare ESP32-C6-Touch-LCD-1.69

Documentazione ufficiale: <https://www.waveshare.com/wiki/ESP32-C6-Touch-LCD-1.69>

| Componente | Dettagli | Uso nel progetto |
|---|---|---|
| **ESP32-C6** | RISC-V single-core 160 MHz, 512 KB SRAM, nessuna PSRAM, nessuna FPU, Wi-Fi 6, BLE 5 | tutto il firmware |
| **Flash** W25Q128 | 16 MB | firmware, asset, melodie |
| **Display** ST7789V2 | 1,69", 240×280, IPS, RGB565, angoli arrotondati, SPI | interfaccia e Bit |
| **Touch** CST816T | capacitivo, I2C, gesti | navigazione a swipe |
| **Codec audio** ES8311 | mono, I2S | microfono e speaker |
| **Microfono** | onboard | accordatore e training |
| **Amplificatore** NS4150B | classe D, 3 W mono, connettore MX1.25 | melodie e suoni |
| **IMU** QMI8658 | accelerometro e giroscopio | non previsto (idee: scuotere per svegliare il Bit) |
| **RTC** PCF85063 | I2C, **senza batteria tampone** | conteggio dei giorni di inattività |
| **Caricatore** ETA6098 | LiPo 3,7 V, connettore MX1.25 | alimentazione portatile |
| **Pulsanti** | PWR, BOOT, RST e un **tasto laterale programmabile** | il tasto laterale apre le Impostazioni |

Il pinout usato dal firmware è in [`components/bsp/include/board_pins.h`](../components/bsp/include/board_pins.h), ricavato dalla demo ufficiale Waveshare:

| Funzione | GPIO |
|---|---|
| Display SPI: SCLK, MOSI, DC, RST, CS, retroilluminazione | 1, 2, 3, 4, 5, 6 |
| I2C condiviso (touch, RTC, IMU, codec): SDA, SCL | 8, 7 |
| Interrupt del touch | 11 |
| Tasto PWR (laterale) / tasto BOOT | 18 / 9 |
| Mantenimento dell'alimentazione (`BAT_EN`) | 15 |
| Tensione della batteria (ADC1 canale 0, partitore 1:3) | 0 |
| I2S del codec: MCLK, BCLK, DIN, WS, DOUT | 19, 20, 21, 22, 23 |

Da verificare sulla scheda: quale dei due tasti è quello laterale. La demo F0 accetta comandi da entrambi.

> Il GPIO 15 (`BAT_EN`) deve restare **alto**, altrimenti la scheda si spegne quando va a batteria.

## Cosa manca

### 1. Speaker
Un piccolo altoparlante da **4–8 Ω, fino a 3 W**, con connettore **MX1.25** (verificare se è incluso nella confezione).
Serve per riprodurre le melodie e i suoni del Bit.

### 2. Batteria
**LiPo 3,7 V** con connettore **MX1.25**. La capacità dipende dal case e dall'autonomia voluta:
indicativamente 500–1000 mAh. Con Always On attivo lo schermo è il consumo principale.

### 3. Ingresso della chitarra: il punto critico
Una chitarra elettrica senza amplificatore produce pochissimo suono. Il microfono onboard la sente bene
solo vicino all'ampli o con una chitarra acustica, e il rumore dell'ambiente peggiora la precisione
richiesta dal training (±10 cents). Le opzioni, da provare nella fase F5:

| Opzione | Pro | Contro |
|---|---|---|
| **A. Solo microfono onboard** | nessun hardware in più, si parte subito | poco segnale dalla chitarra elettrica, sensibile al rumore |
| **B. Pickup piezo a clip** sulla paletta (come gli accordatori commerciali) | sente le vibrazioni, ignora il rumore, economico | serve un piccolo circuito di adattamento e un connettore |
| **C. Ingresso jack 6,35 mm** con buffer ad alta impedenza (op-amp, ~1 MΩ) | segnale pulito, è la soluzione più precisa | serve una scheda aggiuntiva; il codec ha un solo ingresso, quindi il segnale va a un ADC dell'ESP32-C6 sui pad GPIO o sostituisce il microfono |

Proposta: sviluppare l'algoritmo con l'opzione A, misurare con chitarre vere e intanto progettare in parallelo
una scheda aggiuntiva B o C. Questo lavoro hardware è un buon punto di ingresso per chi fa elettronica.

### 4. Case
Da stampare in 3D. Deve lasciare accessibili il tasto laterale, PWR e la porta USB-C,
avere fori per microfono e speaker, e possibilmente un attacco per laccetto o per la tracolla della chitarra.
Il modello 3D della scheda è nella pagina Waveshare.

### 5. Ora persa
L'RTC non ha una batteria tampone: se la LiPo si scarica del tutto l'ora si perde.
Il firmware dovrà accorgersene e chiedere l'ora all'utente, oppure sincronizzarla via BLE da un altro Bit.
In alternativa si può valutare una piccola cella di backup sull'eventuale scheda aggiuntiva.

### 6. Tasto Impostazioni
Si usa il tasto laterale programmabile: non serve altro hardware.

## Lista della spesa per un prototipo

- Waveshare ESP32-C6-Touch-LCD-1.69
- Speaker 4–8 Ω con connettore MX1.25
- Batteria LiPo 3,7 V con connettore MX1.25
- Cavo USB-C dati
- (per le prove dell'ingresso chitarra) pickup piezo, jack 6,35 mm, op-amp rail-to-rail a ingresso JFET o CMOS, breadboard
