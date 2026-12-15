# Case stampabile in 3D

![Il case visto da sopra, da sotto e dall'alto](anteprima.png)

Il case ha la forma a goccia del Bit e contiene la scheda
[Waveshare ESP32-C6-Touch-AMOLED-1.32](../../docs/HARDWARE.md) con la sua batteria.
Misura circa **50 × 50 × 20 mm**.

Ha queste aperture:
- un'apertura in alto per lo schermo;
- un foro per il laccetto, nella punta della goccia;
- la porta USB-C e un'apertura per il tasto laterale;
- una griglia di fori per microfono e speaker;
- tre fori per le viti sul fondo, che porta inciso il logo PoliTeK.

## File

| File | A cosa serve |
|---|---|
| [`bit-case.stl`](bit-case.stl) | **da stampare**: va aperto direttamente nello slicer (Cura, PrusaSlicer, Bambu Studio…) |
| [`bit-case.stp`](bit-case.stp) | STEP, per modificare il modello in qualsiasi CAD (Fusion, FreeCAD, Onshape, SolidWorks…) |
| [`bit-case.3dm`](bit-case.3dm) | file sorgente di Rhino 8 |

Lo STL contiene **tre pezzi**:
- il corpo del case;
- i due copritasti, da stampare insieme al corpo e da montare nelle aperture dei tasti.

Quasi tutti gli slicer li separano con *Dividi in oggetti* / *Split to objects*, e li appoggiano da soli sul piatto.

## Stampa

Impostazioni di partenza, adatte a una stampante FDM qualsiasi:

| Parametro | Valore |
|---|---|
| Materiale | PLA o PETG |
| Ugello / altezza layer | 0,4 mm / 0,2 mm (0,12–0,16 mm per i pezzi piccoli e la griglia) |
| Pareti | 3 perimetri |
| Riempimento | 20 % |
| Orientamento | corpo con il **fondo sul piatto** e l'apertura dello schermo verso l'alto, come è già orientato nel file |
| Supporti | di solito non servono; se lo slicer segnala sbalzi sulle aperture laterali, solo *supporti dal piatto* |

Consigli:
- fai una prova con la scheda prima di stampare in serie: le tolleranze cambiano da stampante a stampante;
- se la scheda entra troppo stretta, scala il modello del 100,5–101 % solo in X e Y, oppure modifica lo STEP.

## Cosa serve

- la scheda Waveshare ESP32-C6-Touch-AMOLED-1.32;
- una batteria LiPo 3,7 V con il connettore della scheda, abbastanza piatta da stare sotto la scheda;
- 3 viti **M2×10**;
- il case e i due copritasti stampati.

## Montaggio

1. Carica il firmware prima di chiudere il case ([istruzioni](../../docs/FLASH.md)): così controlli subito che scheda e schermo funzionino.
2. Collega la batteria LiPo alla scheda e sistemala sotto la scheda, dentro il case.
3. Inserisci i due copritasti nelle loro aperture.
4. Infila la scheda con lo schermo verso l'apertura in alto e la porta USB-C allineata alla sua apertura.
5. Chiudi con le tre viti M2×10 dal fondo.
6. Premi i tasti attraverso il case: devono rispondere senza restare premuti. Se si incastrano, lima leggermente i copritasti.

## Licenza

Il modello del case è distribuito con licenza
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/deed.it), come gli altri asset del progetto:
- puoi stamparlo, modificarlo e ridistribuirlo citando "PoliTeK - BIT-tamagotchi";
- le versioni modificate vanno condivise con la stessa licenza.

**Eccezione:** il logo PoliTeK inciso sul fondo è un marchio di PoliTeK ed è escluso dalla licenza.
Chi distribuisce una versione modificata deve toglierlo o sostituirlo.
Il logo si toglie facilmente dal file STEP o da quello di Rhino.
