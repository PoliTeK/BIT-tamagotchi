# Guida per il designer

## Come si lavora oggi (display rotondo, demo v0.1.0)

Dalla demo v0.1.0 l'interfaccia è quella disegnata per il display **rotondo 466×466** della scheda AMOLED 1.32.
Il flusso è più semplice di quello descritto nelle parti 1–3 qui sotto, che restano come riferimento
del primo prototipo sulla scheda LCD 240×280:

1. Le schermate si disegnano come **tavole vettoriali** (Affinity, esportate in SVG) a 300 dpi, una per schermata,
   con il cerchio del display di raggio 233 px. Sono in `assets/`: `interfacce.svg` (quasi tutto),
   `prima costruzione.svg` (creazione del Bit), `batteria.svg`, `animazione bit.svg` (fotogrammi del Bit),
   `tavola disegno 11 corretta.svg` e `personalize/` (occhi e bocche).
2. Varianti di una schermata (pulsante premuto, fotogrammi di un'animazione) sono **tavole intere a parte**:
   lo script ricava da solo la zona che cambia.
3. Il Bit si disegna **arancione** in ogni fotogramma: lo script lo trasforma in una maschera ricolorabile
   e trova dove agganciare occhi e bocca. Nelle altre schermate il Bit arancione viene tolto e sostituito
   da quello creato dall'utente.
4. L'arancione delle grafiche (`#F48100`) diventa il colore dell'interfaccia scelto dall'utente:
   usalo per icone e scritte che devono cambiare colore, e non usarlo per il resto.
5. Testi che cambiano (numeri, livelli, nomi degli accessori, finestre di dialogo) li scrive il firmware con
   i font del designer (`assets/fonts`): Pixel Operator 8 pt e 8-bit Arcade In 15 pt.
6. Dopo aver aggiornato una tavola, uno sviluppatore lancia `python tools/estrai_interfacce.py`, che rigenera
   `assets/round/` e `main/round_layout.h`; il risultato si vede subito nel [simulatore](SIMULATORE.md).
   Le tavole nuove vanno aggiunte all'elenco `NAMES` dello script, con il nome che userà il firmware.

---

## Primo prototipo (scheda LCD 240×280)

Tre parti:

1. **[Come lavorare](#1-come-lavorare-in-10-passi)**, in 10 passi.
2. **[Lista dei file da consegnare](#2-lista-dei-file-da-consegnare)**, con nomi e misure esatte.
3. **[Regole tecniche](#3-regole-tecniche)**, da consultare quando serve.

Tutti i template citati sono in [`assets/templates/`](../assets/templates/).
Per qualsiasi dubbio apri una issue con l'etichetta `asset`.

---

## 1. Come lavorare, in 10 passi

1. **Programma**: usa [Aseprite](https://www.aseprite.org/) oppure [Pixelorama](https://pixelorama.org/), che è gratuito. Vanno bene anche altri editor di pixel art, purché esportino PNG senza sfumare i pixel.
2. **Template**: scarica la cartella [`assets/templates/`](../assets/templates/).
3. **Palette**: carica `bit_palette.gpl` e usa solo quei colori. Puoi proporne altri, fino a 32 in totale. I quattro magenta in fondo (`#FF80FF`, `#FF00FF`, `#A000A0`, `#500050`) sono **riservati al corpo del Bit**: non usarli altrove.
4. **Il Bit**: crea una tela **64×64** e mettici sotto `bit_64x64_riferimento.png` come guida. Disegna il corpo **solo con i quattro magenta** (chiaro, base, ombra, contorno): il firmware li sostituisce con il colore scelto dall'utente.
   Occhi, bocca e accessori vanno in **file separati**, mai disegnati sul corpo.
5. **Animazioni**: 4–12 frame, 8–12 fotogrammi al secondo. In Aseprite crea un *tag* per ogni animazione.
   Aggiungi un livello `ancore` con **un pixel colorato per frame** in ciascuno dei quattro punti di aggancio:
   - verde `#00FF00` per gli occhi;
   - azzurro `#00FFFF` per la bocca;
   - rosso `#FF0000` per l'accessorio della testa;
   - blu `#0000FF` per l'accessorio del corpo.

   Gli occhi, la bocca e gli accessori seguiranno questi punti.
6. **Schermate**: crea una tela **120×140** (sul display diventa 240×280) e mettici sopra `schermo_120x140.png` come livello guida. Gli angoli rossi sono fuori dallo schermo. Testi e pulsanti stanno **dentro il tratteggio arancione**.
7. **Regole d'oro**:
   - pixel pieni;
   - niente antialiasing, sfumature morbide o trasparenze parziali (un pixel o c'è o non c'è);
   - non ridimensionare mai il disegno.
8. **Esportazione** (Aseprite): *File → Export Sprite Sheet*.
   - Layout *Horizontal Strip*, scala 100%, nessun bordo, solo PNG (togli la spunta a *JSON Data*).
   - Per il file delle ancore esporta di nuovo lasciando visibile solo il livello `ancore`.

   In Pixelorama: *Export → Spritesheet → Horizontal*.
9. **Nomi dei file**: esattamente come nella lista qui sotto. Per le animazioni i fotogrammi al secondo e il tipo di ripetizione stanno nel nome. Esempio: `bit_corpo_fermo__8fps_loop.png`, con due trattini bassi prima di `8fps`.
   Gli esempi `esempio_*.png` nei template mostrano il formato giusto.
10. **Consegna**: i PNG esportati e i file sorgente (`.aseprite` o equivalenti) vanno in `assets/src/`, con una Pull Request oppure allegati a una issue `asset`. Per vedere come rende un colore o una misura sul display vero, la demo F0 sul dispositivo ha le pagine *Griglia*, *Colori* e *Dimensioni del Bit*.

---

## 2. Lista dei file da consegnare

Priorità: **P1** serve subito (prime schermate e personalizzazione), **P2** per accordatore, training e salute, **P3** per musica, Bluetooth e negozio.
Dove la lista dice *N stili* il numero è indicativo: si può partire dal minimo e aggiungerne dopo.

### 2.1 Il Bit

| File | Misura | Contenuto | Priorità |
|---|---|---|---|
| `bit_colori.png` | 4 × N px | Una riga per colore selezionabile, 4 pixel: chiaro, base, ombra, contorno. **12–16 righe**. Esempio: `esempio_bit_colori.png` | P1 |
| `bit_occhi_<stile>.png` | 8 celle da 32×16 | Un file per stile, **5–10 stili**. Le 8 celle sono le espressioni, sempre in quest'ordine: neutra, felice, disturbata, confusa, stanca, malata, chiusa, morta. Il centro della cella va sul punto verde | P1 |
| `bit_bocca_<stile>.png` | 8 celle da 24×12 | Come gli occhi, **5–10 stili**, stesse 8 espressioni. Il centro della cella va sul punto azzurro | P1 |
| `acc_testa_<nome>.png` | 32×32 | Accessorio per la testa (cappello, corona, cuffie…). Il pixel (16,16) va sul punto rosso. Si parte da **4**, poi crescono con il negozio | P1 |
| `acc_corpo_<nome>.png` | 32×32 | Accessorio per il corpo (chitarra, sciarpa, papillon…). Il pixel (16,16) va sul punto blu. Si parte da **4** | P1 |

Se un accessorio si muove, aggiungi `__<fps>fps_loop` al nome e metti i frame in fila da 32×32.

### 2.2 Animazioni del corpo

Ognuna è un PNG con i frame da 64×64 affiancati, più il file delle ancore con lo stesso nome e `__ancore.png`.
Esempio: `bit_corpo_fermo__8fps_loop.png` e `bit_corpo_fermo__ancore.png`.

| Animazione | Quando si vede | Ripetizione | Priorità |
|---|---|---|---|
| `compare` | all'accensione, il Bit compare dopo il logo | once | P1 |
| `fermo` | Home, il Bit sta bene (respiro, piccolo saltello) | loop | P1 |
| `dorme` | Always On e standby. Il firmware lo mostra con i colori sbiaditi | loop | P2 |
| `stanco` | 2–4 giorni senza allenamento | loop | P2 |
| `malato` | 4–6 giorni senza allenamento | loop | P2 |
| `morto` | da 6 giorni (il Bit resta, perde i punti) | once | P2 |
| `rinasce` | dopo la cura | once | P2 |
| `balla` | nota giusta durante il training | loop | P2 |
| `orecchie` | nota stonata: si tura le orecchie | loop | P2 |
| `confuso` | nota del tutto sbagliata | loop | P2 |
| `approva` | accordatore: corda intonata | once | P2 |
| `invia`, `riceve` | scambio di melodie via Bluetooth | once | P3 |
| `compra` | ha appena comprato un accessorio nel negozio | once | P3 |

### 2.3 Avvio

| File | Misura | Contenuto | Priorità |
|---|---|---|---|
| `avvio_logo__<fps>fps_once.png` | frame da 120×140 | Entrata e uscita del logo Politek, **massimo 12 frame** (pesano molto). Il logo vettoriale lo fornisce il fondatore. In alternativa consegna le parti separate (simbolo, scritta) e descrivi il movimento: lo fa il codice | P1 |

### 2.4 Mockup delle schermate (riferimento per lo sviluppo)

PNG da 120×140, uno per schermata. Non vanno nel firmware così come sono: servono a capire disposizione, colori e dimensioni di ogni elemento.

| File | Schermata | Priorità |
|---|---|---|
| `mockup_home.png` | Bit, barra di stato, salute, punti | P1 |
| `mockup_wizard_colore.png`, `_bocca`, `_occhi`, `_acc_testa`, `_acc_corpo`, `_conferma` | procedura di creazione del Bit | P1 |
| `mockup_popup_1.png`, `_2`, `_3` | i tre pop-up del primo avvio (crea il Bit, swipe, sezioni) | P1 |
| `mockup_impostazioni.png` | elenco delle voci | P1 |
| `mockup_training.png` | timer dei 30 minuti, precisione, nota target, Bit | P2 |
| `mockup_training_fine.png` | sessione valida o non valida, punti guadagnati | P2 |
| `mockup_accordatore.png` | nota, scala calante/crescente, corde, preset | P2 |
| `mockup_musica.png` | griglia delle note e comandi | P3 |
| `mockup_scambio.png` | ricerca, conferma e scambio via Bluetooth | P3 |
| `mockup_negozio.png` | accessori in vendita, prezzo in punti, lucchetto | P3 |

### 2.5 Elementi di interfaccia

Tutti a scala 1 (pixel logici), con trasparenza a 1 bit.

| File | Misura | Contenuto | Priorità |
|---|---|---|---|
| `icona_training.png`, `icona_accordatore.png`, `icona_musica.png`, `icona_impostazioni.png`, `icona_negozio.png` | 16×16 | icone delle sezioni | P1 |
| `icona_cuore_pieno.png`, `icona_cuore_vuoto.png` | 8×8 | salute nella barra di stato | P1 |
| `icona_batteria_0.png` … `icona_batteria_4.png`, `icona_batteria_carica.png` | 12×8 | livelli della batteria | P1 |
| `icona_bluetooth.png`, `icona_punti.png` | 8×8 | barra di stato | P1 |
| `ui_popup.png` | 24×24 | cornice dei pop-up. Gli angoli 8×8 restano fissi, bordi e centro si allungano | P1 |
| `ui_bottone.png`, `ui_bottone_premuto.png` | 16×16 | pulsante. Angoli 4×4 fissi, il resto si allunga | P1 |
| `ui_swipe__8fps_loop.png` | frame da 24×24 | mano o freccia che mostra lo swipe nel tutorial | P1 |
| `ui_freccia_sx.png`, `ui_freccia_dx.png`, `ui_spunta.png`, `ui_chiudi.png` | 8×8 | comandi della procedura guidata | P1 |
| `tuner_scala.png`, `tuner_cursore.png` | 100×12 e 5×12 | scala orizzontale dell'accordatore con zona verde al centro, più il cursore che scorre | P2 |
| `icona_play.png`, `icona_stop.png`, `icona_salva.png`, `icona_elimina.png`, `icona_scambia.png` | 12×12 | comandi della sezione Musica | P3 |
| `icona_lucchetto.png` | 8×8 | accessorio non ancora sbloccato | P3 |

Anelli di progresso, barre e cursori li disegna il codice con i colori della palette: nei mockup basta mostrarli.

### 2.6 Font

| File | Contenuto | Priorità |
|---|---|---|
| `font_<nome>.ttf` + licenza | Un font pixel con **le lettere accentate italiane** (à è é ì ò ù) e licenza libera (SIL OFL), in due altezze: circa 8 px e 16 px logici. Va bene anche un font esistente, ad esempio *Pixelify Sans*, usato nella pagina del progetto | P1 |

### 2.7 Suoni (dopo)

Click, felice, triste, morte, intonato, sessione valida, scambio riuscito, acquisto.
Formato preferito: **sequenze di note** scritte come testo (nota, durata), che il firmware suona da solo. In alternativa WAV mono 16 kHz, al massimo 1–2 secondi. Priorità P3.

---

## 3. Regole tecniche

### Il display
- **240×280 px** a 16 bit (RGB565), 1,69" (circa 2,8 × 3,3 cm): i dettagli di un solo pixel si vedono appena.
- Tutto si disegna su una **griglia logica di 120×140** che il firmware ingrandisce **2×**. Il Bit (64×64) diventa 128×128. Solo nelle scene speciali il Bit può essere mostrato 3×.
- **Angoli arrotondati**: il raggio esatto si misura con la pagina *Griglia* della demo F0. Finché non lo misuriamo, vale il template (raggio 20 logici, area sicura a 10 logici dal bordo).
- **16 bit**: le sfumature morbide diventano gradini (pagina *Colori* della demo). Due colori molto simili possono diventare uguali.

### Il Bit è fatto a livelli
Il firmware compone il Bit in tempo reale, dal basso verso l'alto:

```
accessorio corpo     ← punto blu
accessorio testa     ← punto rosso
bocca                ← punto azzurro
occhi                ← punto verde
corpo                ← animazioni, quattro magenta riservati
```

- Il **colore** lo sceglie l'utente (12–16 opzioni). Il corpo usa i quattro magenta e il firmware li sostituisce con la riga scelta di `bit_colori.png`.
- **Occhi e bocca** esistono in 5–10 stili. Ogni stile ha le 8 espressioni, così ogni combinazione funziona in ogni stato.
- **Accessori**: due posizioni diverse, testa e corpo. Alcuni si sbloccano con i **punti** guadagnati allenandosi (negozio). Se il Bit muore perde i punti, ma il Bit resta.
- **Always On**: si vede solo il Bit che dorme, con colori più sbiaditi (lo sbiadisce il firmware).

### Formati
- PNG **indicizzati** (Aseprite: *Sprite → Color Mode → Indexed*), con trasparenza a 1 bit.
- Animazioni: frame tutti della stessa misura, affiancati in orizzontale, senza spazi.
- Nomi in minuscolo, parole separate da `_`, metadati dopo `__` (`__8fps_loop`, `__12fps_once`, `__ancore`).
- Niente MP4 o GIF come consegna: la compressione sporca i pixel. Le GIF vanno bene solo come anteprima nelle PR.

### Memoria
Un frame a schermo intero (240×280) pesa 134 KB, un frame del Bit 8 KB. Per questo le animazioni a schermo intero devono avere pochi frame, e ogni volta che si può conviene muovere parti separate dal codice.

### Licenza
Gli asset inviati al progetto sono distribuiti con licenza **CC BY-SA 4.0** (vedi [assets/LICENSE.md](../assets/LICENSE.md)). Il logo Politek è escluso: resta un marchio con tutti i diritti riservati.
