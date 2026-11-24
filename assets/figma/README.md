# Grafiche dal prototipo Figma

Immagini prese dal file Figma *Bit* del designer (ottobre 2026) e preparate per il display:

| File | Contenuto |
|---|---|
| `info_1.png` … `info_3.png` | i tre pop-up INFO (240×280) |
| `info_N_premuto.png` | gli stessi con il pulsante AVANTI premuto: il pop-up scende di 2 px |
| `colore_sfondo.png` | schermata di scelta del colore, solo le frecce (il Bit viene disegnato sopra) |
| `bit_arancione_0..3.png`, `bit_azzurro_0..3.png` | animazione del Bit, 124×139, su sfondo nero |
| `bit_grande_arancione_0..3.png` | Bit grande 170×190 (non ancora usato) |
| `fiocco_0..2.png` | accessorio fiocco, con trasparenza (non ancora usato) |

Il logo PoliTeK è in [`../brand/`](../brand/) ed è escluso dalla licenza libera.

In Figma le animazioni stanno su una tela grigia: i pixel di bordo sono stati ricalcolati come se fossero sul nero del display.

Il firmware converte questi PNG in C durante la build con [`tools/png_to_lvgl.py`](../../tools/png_to_lvgl.py); l'elenco dei file usati è in [`main/CMakeLists.txt`](../../main/CMakeLists.txt).
