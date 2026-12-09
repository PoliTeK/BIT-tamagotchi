# Guida per il designer

## Come si lavora

L'interfaccia è disegnata per il display **rotondo 466×466** della scheda AMOLED 1.32:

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

## Consegnare le tavole

- Apri una issue con l'etichetta `asset` o una Pull Request con gli SVG aggiornati in `assets/`.
- Allega un'anteprima (PNG) delle schermate cambiate, così la revisione è più veloce.
- Per qualsiasi dubbio apri una issue: si può provare tutto nel [simulatore](SIMULATORE.md) prima di caricarlo sul device.

## Licenza

Gli asset inviati al progetto sono distribuiti con licenza **CC BY-SA 4.0** (vedi [assets/LICENSE.md](../assets/LICENSE.md)).
Il logo PoliTeK è escluso: resta un marchio con tutti i diritti riservati. I font di terze parti mantengono la loro licenza.
