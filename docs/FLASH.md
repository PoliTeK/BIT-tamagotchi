# Caricare il firmware sul device

Il firmware di BIT gira sulla scheda **Waveshare ESP32-C6-Touch-AMOLED-1.32**. Ci sono tre modi per caricarlo,
dal più semplice al più completo.

| Modo | Cosa serve | Per chi |
|---|---|---|
| [A. Dal browser](#a-dal-browser-consigliato) | Chrome o Edge | chiunque voglia provare la demo |
| [B. Con esptool](#b-con-esptool) | Python | chi preferisce il terminale o non ha Chrome |
| [C. Compilando i sorgenti](#c-compilando-i-sorgenti) | ESP-IDF 5.5 | chi sviluppa il firmware |

In tutti i casi serve un cavo **USB-C dati**: alcuni cavi caricano soltanto e la scheda non viene vista dal computer.
Non servono driver: l'ESP32-C6 ha una porta USB integrata (*USB JTAG/serial debug unit*) che Windows, macOS e Linux
riconoscono da soli.

## A. Dal browser (consigliato)

1. Apri **<https://politek.github.io/BIT-tamagotchi/flash/>** con **Chrome** o **Edge** su un computer.
   Firefox, Safari e i telefoni non supportano la porta USB dal browser (Web Serial).
2. Collega la scheda con il cavo USB-C.
3. Premi **Collega e installa** e scegli la porta della scheda.
4. Scegli **Installa BIT**. Alla domanda se cancellare il dispositivo:
   - **sì** al primo caricamento, o se dopo un aggiornamento il Bit si comporta in modo strano;
   - **no** per aggiornare tenendo il tuo Bit, i punti e le impostazioni.
5. Aspetta circa un minuto. Alla fine la scheda si riavvia e compare il logo.

La pagina carica sempre il firmware dell'ultima versione su `main`, compilato dalla CI.

## B. Con esptool

1. Scarica `bit-tamagotchi-completo.bin` dall'ultima [Release](https://github.com/PoliTeK/BIT-tamagotchi/releases)
   (oppure dalla [pagina del flasher](https://politek.github.io/BIT-tamagotchi/flash/firmware/bit-tamagotchi-completo.bin)).
   È un'immagine unica con bootloader, tabella delle partizioni e app.
2. Installa esptool: `python -m pip install esptool`
3. Collega la scheda e trova la porta: su Windows `COMx` in *Gestione dispositivi*, su Linux `/dev/ttyACM0`,
   su macOS `/dev/cu.usbmodem…`.
4. Scrivi l'immagine all'indirizzo `0x0`:

   ```
   python -m esptool --chip esp32c6 -p COMx write_flash 0x0 bit-tamagotchi-completo.bin
   ```

   Per ripartire da zero (cancella anche il Bit salvato), prima: `python -m esptool --chip esp32c6 -p COMx erase_flash`

In alternativa a esptool da terminale c'è [ESP Tool](https://espressif.github.io/esptool-js/) nel browser:
*Connect*, indirizzo `0x0`, il file `.bin`, *Program*.

## C. Compilando i sorgenti

1. Installa **ESP-IDF v5.5.x**:
   - Windows: [ESP-IDF Installation Manager](https://dl.espressif.com/dl/esp-idf/), in un percorso senza spazi (per esempio `C:\esp`);
   - Linux e macOS: la [guida ufficiale](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32c6/get-started/).
2. (Facoltativo) In VS Code installa l'estensione **ESP-IDF** di Espressif e indicale l'installazione
   (`Ctrl+Shift+P` → *ESP-IDF: Configure ESP-IDF Extension*).
3. Dalla cartella del repo, in un terminale con ESP-IDF attivo:

   ```
   idf.py set-target esp32c6
   idf.py build
   idf.py -p COMx flash monitor
   ```

   Per uscire dal monitor: `Ctrl+]`. Da VS Code: *Set Espressif Device Target* → `esp32c6`, *Select Port to Use*,
   poi *Build, Flash and Monitor*.
4. Per creare l'immagine unica come quella della CI: `idf.py merge-bin -o bit-tamagotchi-completo.bin`
   (il file finisce in `build/`).

Note:
- al primo build ESP-IDF scarica LVGL e gli altri componenti da [components.espressif.com](https://components.espressif.com).
  Se compare *Cannot establish a connection to the component registry* e internet funziona, di solito è il DNS
  del router: imposta sul PC un DNS pubblico (per esempio `1.1.1.1`) e riprova;
- dopo aver aggiornato il repo da una versione vecchia, cancella il file `sdkconfig` (si rigenera da `sdkconfig.defaults`);
- le opzioni del gioco sono in `idf.py menuconfig` → *BIT - gioco*: obiettivo del giorno in minuti e **modalità demo**
  (attiva di default: un giorno dura 5 minuti e un minuto di pratica 6 secondi). Per l'uso vero disattivala.

## Se qualcosa non va

| Problema | Soluzione |
|---|---|
| La scheda non compare tra le porte | Cambia cavo (deve essere dati) o porta USB. Chiudi i programmi che usano la porta: monitor seriale di VS Code, Arduino IDE, altre schede del browser. |
| Connessione non riuscita, *Failed to connect* o blocco a *Preparing* | Metti la scheda in **modalità download**: scollega il cavo, tieni premuto **BOOT**, ricollega il cavo, rilascia BOOT e riprova. A fine caricamento scollega e ricollega il cavo. |
| Schermo nero dopo il caricamento | Premi una volta **PWR**: un clic accende e spegne lo schermo. Se resta nero, ricarica cancellando il dispositivo. |
| La scheda si spegne staccando l'USB | Normale senza batteria. Con la batteria, PWR tenuto 5 secondi spegne salvando tutto e un clic la riaccende. |
| Il Bit è "morto" dopo poco tempo | In modalità demo un giorno dura 5 minuti: dopo 30 minuti senza pratica il Bit muore. Toccalo per riportarlo in vita, oppure compila con la modalità demo disattivata. |

## Comandi sul device

- **Tocco** sui pulsanti disegnati; **swipe a destra** per tornare indietro; **swipe dall'alto in basso** per le impostazioni.
- **PWR**: clic = schermo acceso/spento; tenuto 5 secondi = spegnimento (lo stato è salvato e il tempo continua a contare).
- **BOOT**: doppio clic = giorno dopo (solo in modalità demo); tenuto premuto = pagine dei test hardware (e ritorno).
