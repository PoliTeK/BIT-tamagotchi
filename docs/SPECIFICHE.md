# Specifiche funzionali

Questo documento riprende le specifiche scritte dall'ideatore del progetto, riordinate per sezione.
In fondo ci sono le **domande aperte**: finché non hanno risposta, il firmware usa le proposte indicate.

## 1. Accensione e identità visiva

1. All'accensione parte l'animazione d'ingresso del **logo Politek**.
2. Il logo sfuma ed esce di scena.
3. Compare il **Bit di base**: la creatura neutra che accompagnerà l'utente.

## 2. Onboarding (solo al primo avvio)

Subito dopo la comparsa del Bit parte la configurazione guidata, divisa in tre pop-up.
Le opzioni previste: **12–16 colori**, **5–10 bocche**, **5–10 stili di occhi**, accessori in **due posizioni diverse** (testa e corpo).

### Pop-up 1: creazione del Bit
Spiega la personalizzazione, poi una sequenza di schermate in cui l'utente sceglie, in quest'ordine:

1. il colore principale del Bit;
2. la forma della bocca;
3. lo stile degli occhi;
4. il primo accessorio;
5. il secondo accessorio;
6. un tasto di **conferma** finale che salva le scelte e genera il Bit personalizzato.

### Pop-up 2: guida alla navigazione
Breve tutorial interattivo sui **gesti di swipe** per muoversi tra i menu.

### Pop-up 3: panoramica delle funzionalità
Presenta le sezioni dell'applicazione:

- **Training**: allenarsi e prendersi cura del Bit;
- **Accordatore**: intonare la chitarra elettrica;
- **Musica & Bluetooth**: comporre brani e scambiarli tra dispositivi.

## 3. Training e salute del Bit

### Regole dell'allenamento
- Una sessione deve durare **almeno 30 minuti**.
- Durante la sessione almeno il **70% delle note** deve essere intonato. Lasciare la chitarra accesa o suonare a caso non basta.
- I minuti si **sommano nell'arco della giornata**, come i passi di un contapassi: non serve suonare 30 minuti di fila.
- Quando la giornata raggiunge i 30 minuti validi, il contatore dei giorni di inattività si azzera.

### Ciclo di salute

| Giorni senza una sessione valida | Stato del Bit |
|---|---|
| da 0 a 2 | sta bene, piena vitalità |
| da 2 a 4 | è stanco |
| da 4 a 6 | sta male, mostra sofferenza o debolezza |
| da 6 in poi | muore: perde tutti i punti, ma il Bit resta |

### Punti e negozio
- Più ci si allena, più si guadagnano **punti**.
- I punti servono a **comprare accessori** (props) per il Bit.
- Se il Bit muore si **perdono i punti**, ma non il Bit.

### Rilevamento della stonatura
- Il microfono cattura il suono e l'algoritmo ricava la **frequenza fondamentale f0** (lo stesso DSP dell'accordatore).
- Se l'esercizio prevede una nota target (scale, arpeggi, brani guida):
  - **intonata**: la frequenza è entro la tolleranza (es. ±10 cents);
  - **stonata o errata**: la deviazione supera la soglia oppure la nota è un'altra.

### Reazioni del Bit
- **Nota giusta**: reazione positiva (balla, sorride, emette note luminose o cuori).
- **Nota sbagliata**: disturbo o confusione (si tura le orecchie, faccia perplessa o buffa, cambia colore per un attimo).

## 4. Accordatore

- Accordatura standard della chitarra elettrica: **E2 – A2 – D3 – G3 – B3 – E4**.
- **Rilevamento automatico** della corda suonata, oppure **selezione manuale**.
- **Lancetta** o indicatore in tempo reale: calante (tirare) o crescente (allentare).
- Quando la nota è intonata l'indicatore diventa **verde** e il Bit fa un'animazione di approvazione.
- **Preset**: Standard, Drop D, Half-Step Down (ed eventuali altri).

## 5. Musica e scambio via Bluetooth

### Composizione
- Spartito vuoto (pentagramma o griglia).
- L'utente posiziona ed elimina note per comporre una melodia.
- Anteprima audio e salvataggio nella memoria del Bit.

### Scambio
- Due Bit vicini si associano via Bluetooth.
- Lo scambio è **1:1** e avviene solo se **entrambi** hanno almeno una melodia salvata.
- Entrambi confermano; poi ciascun Bit invia la propria melodia all'altro.
- Una melodia **non si può duplicare**: non si riceve una melodia già presente in libreria.
- La libreria ha un **numero massimo** di melodie, tra 20 e 30: si fissa dopo aver misurato lo spazio occupato.

## 6. Impostazioni

Raggiungibili in qualsiasi momento con il **tasto dedicato** (il tasto laterale della scheda):

- **Cambia Bit**: modificare di nuovo l'aspetto;
- **Volume** e **luminosità**;
- **Always On**: schermo sempre acceso sì/no. Quando è attivo e il dispositivo è a riposo si vede solo il Bit che dorme, con i colori sbiaditi;
- **Riavvio** e **spegnimento**;
- **Reset del Bit**: ritorno alle condizioni di fabbrica.

---

## Decisioni prese con il fondatore (ottobre 2026)

1. **Salute**: 0–2 giorni sta bene, 2–4 stanco, 4–6 sta male, da 6 morto.
2. **Allenamento**: i minuti si sommano nella giornata, come in un contapassi.
3. **Morte**: si perdono i punti (che servono a comprare gli accessori), non il Bit.
4. **Personalizzazione**: 12–16 colori, 5–10 bocche, 5–10 occhi, due accessori in due posizioni diverse.
5. **Scambio**: niente melodie duplicate, libreria limitata a 20–30 melodie.
6. **Always On**: si vede solo il Bit che dorme, con i colori sbiaditi.
7. **Logo Politek**: lo fornisce il fondatore di PoliTeK, che guida il progetto.

## Domande ancora aperte

Tra parentesi la proposta che il firmware userà finché non c'è una risposta.

1. Da dove vengono gli **esercizi** del training? Esiste una modalità libera?
   *(Proposta: esercizi preimpostati di scale e arpeggi, più le melodie composte dall'utente come brani guida. In modalità libera conta la stabilità dell'intonazione rispetto alla nota più vicina.)*
2. **Compositore**: estensione delle note, lunghezza, tempo, monofonico? Il fondatore valuta un sistema modulare.
   *(Proposta: due ottave, griglia da 16 step, tempo regolabile, una voce sola.)*
3. **Punti**: quanti se ne guadagnano (per minuto, per sessione, per precisione)? Quanto costa un accessorio? Quali accessori sono gratuiti dall'inizio?
   *(Proposta: 1 punto per ogni minuto valido, +10 per una sessione completa sopra il 70%; 3 accessori gratuiti per posizione.)*
4. **Cura**: come riparte il Bit dopo la morte, e gli accessori già comprati restano?
   *(Proposta: la prima sessione valida lo fa rinascere; gli accessori comprati restano.)*
5. **Limite della libreria**: 20, 25 o 30 melodie? Si decide dopo aver misurato lo spazio in F7.
