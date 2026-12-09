// Generato da tools/estrai_interfacce.py a partire dalle tavole del designer - non modificare a mano.
#pragma once

typedef struct {
    int x, y, w, h;
} round_rect_t;

typedef struct {
    int x, y;
} round_point_t;

#define POS_ACCORDA_GIALLO 302, 10
#define POS_ACCORDA_ROSSO 308, 14
#define POS_ACCORDA_VERDE 308, 12
#define POS_ACQUISTO 98, 68
#define POS_ACQUISTO_NO 100, 330
#define POS_ACQUISTO_SI 234, 330
#define POS_BATTERIA_PIENA 134, 25
#define POS_BATTERIA_VUOTA 134, 25
#define POS_BIT 146, 138
#define POS_COLORE 164, 382
#define POS_CONFERMA 98, 68
#define POS_CONFERMA_NO 100, 330
#define POS_CONFERMA_SI 234, 330
#define POS_COSMETICI 166, 376
#define POS_COSMETICI_OK 166, 378
#define POS_HOME 0, 0
#define POS_ICONA_ACCORDA 142, 80
#define POS_ICONA_COSMETICI 158, 100
#define POS_ICONA_LIVELLI 178, 80
#define POS_ICONA_NEGOZIO 152, 90
#define POS_ICONA_PRATICA 118, 50
#define POS_INFO_1 100, 72
#define POS_INFO_1_PREMUTO 100, 326
#define POS_INFO_2 102, 72
#define POS_INFO_2_PREMUTO 94, 304
#define POS_INFO_3 98, 72
#define POS_INFO_3_PREMUTO 100, 326
#define POS_LIVELLI_0 112, 2
#define POS_LIVELLI_1 120, 250
#define POS_LIVELLI_2 120, 170
#define POS_LIVELLI_3 120, 2
#define POS_LIVELLI_4 112, 2
#define POS_LIVELLI_5 270, 250
#define POS_LIVELLI_6 130, 170
#define POS_LIVELLI_7 120, 2
#define POS_LOGO 132, 132
#define POS_LUCE_ICONA_0 142, 70
#define POS_LUCE_ICONA_1 132, 58
#define POS_LUCE_ICONA_2 122, 50
#define POS_MENU_ACCORDA 100, 340
#define POS_MENU_ACCORDA_PREMUTO 100, 342
#define POS_MENU_COSMETICI 98, 342
#define POS_MENU_COSMETICI_PREMUTO 100, 342
#define POS_MENU_LIVELLI 98, 342
#define POS_MENU_LIVELLI_PREMUTO 100, 342
#define POS_MENU_NEGOZIO 98, 342
#define POS_MENU_NEGOZIO_PREMUTO 100, 342
#define POS_MENU_OPZIONI 98, 90
#define POS_MENU_PRATICA 100, 340
#define POS_MENU_PRATICA_PREMUTO 102, 342
#define POS_NEGOZIO 86, 38
#define POS_ONDA_DX_LIBERO 420, 262
#define POS_ONDA_DX_TEMPO 419, 260
#define POS_ONDA_SX_LIBERO 34, 262
#define POS_ONDA_SX_TEMPO 33, 260
#define POS_OPZIONI_ARRESTO 100, 242
#define POS_OPZIONI_LUCE 100, 90
#define POS_OPZIONI_RESET 100, 318
#define POS_OPZIONI_SUONO 100, 166
#define POS_PRATICA 100, 130
#define POS_PRATICA_LIBERO 100, 132
#define POS_PRATICA_TEMPO 94, 270
#define POS_SESSIONE_LIBERO 348, 202
#define POS_SESSIONE_TEMPO_0 120, 42
#define POS_SESSIONE_TEMPO_1 118, 110
#define POS_SLIDER_CURSORE 218, 308
#define POS_SLIDER_PIENO 46, 310
#define POS_SLIDER_VUOTO 48, 310
#define POS_SUONO_ICONA_0 148, 94
#define POS_SUONO_ICONA_1 132, 94
#define POS_SUONO_ICONA_2 116, 94

// Zone di tocco dei pulsanti: dove la variante premuta differisce da quella normale
#define RECT_INFO_1_PREMUTO {100, 326, 266, 66}
#define RECT_INFO_2_PREMUTO {94, 304, 274, 96}
#define RECT_INFO_3_PREMUTO {100, 326, 266, 68}
#define RECT_COSMETICI_OK {166, 378, 134, 66}
#define RECT_CONFERMA_NO {100, 330, 132, 66}
#define RECT_CONFERMA_SI {234, 330, 132, 66}
#define RECT_MENU_PRATICA_PREMUTO {102, 342, 266, 66}
#define RECT_MENU_ACCORDA_PREMUTO {100, 342, 266, 66}
#define RECT_MENU_NEGOZIO_PREMUTO {100, 342, 266, 68}
#define RECT_MENU_LIVELLI_PREMUTO {100, 342, 266, 68}
#define RECT_MENU_COSMETICI_PREMUTO {100, 342, 266, 66}
#define RECT_OPZIONI_LUCE {100, 90, 266, 66}
#define RECT_OPZIONI_SUONO {100, 166, 266, 68}
#define RECT_OPZIONI_RESET {100, 318, 266, 68}
#define RECT_OPZIONI_ARRESTO {100, 242, 266, 68}
#define RECT_PRATICA_LIBERO {100, 132, 266, 66}
#define RECT_PRATICA_TEMPO {94, 270, 272, 66}
#define RECT_ACQUISTO_NO {100, 330, 132, 66}
#define RECT_ACQUISTO_SI {234, 330, 132, 66}

// Frecce della creazione (4 file) e dei Cosmetici (5 file), dall'alto in basso e da sinistra a destra
#define ARROW_COUNT 8
#define ARROWS_INIT {{100, 54, 30, 51}, {336, 54, 30, 51}, {40, 157, 30, 50}, {396, 157, 30, 50}, {40, 259, 30, 50}, {396, 259, 30, 50}, {100, 361, 30, 51}, {336, 361, 30, 51}}
#define ARROW_COSMETICI_COUNT 10
// Il pulsante OK della creazione è spostato così rispetto a quello dei Cosmetici
#define COLORE_OK_SHIFT -2, 5
#define ARROWS_COSMETICI_INIT {{99, 54, 31, 51}, {335, 54, 31, 51}, {49, 131, 31, 50}, {385, 131, 31, 50}, {19, 207, 31, 51}, {415, 207, 31, 51}, {49, 284, 31, 51}, {385, 284, 31, 51}, {99, 361, 31, 50}, {335, 361, 31, 50}}

// Bit animato: fotogrammi (maschere A8 colorate dal firmware), occhi e bocche, in più dimensioni
// (0 = personalizzazione, le altre per le schermate in cui il designer ha disegnato il Bit).
// face: centro degli occhi (x, y) e della bocca (w, h) in ogni fotogramma, dal suo angolo in alto a sinistra
// head: punto più alto della testa sopra gli occhi; blink: palpebre del fotogramma (0 = occhi aperti)
#define BIT_FRAME_COUNT 12
#define EYES_COUNT 4
#define MOUTH_COUNT 5
#define BLINK_COUNT 3
#define BIT_SIZE_COUNT 2
#define BIT_COLOR_LIST {0xFF8921, 0x6A00FF, 0xFF00FF, 0xFF0000, 0x0000FF, 0x00FFFF, 0x00FF00}
#define BIT_BLINK_INIT {0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 0, 0}
#define BIT_SIZES_INIT { \
    {{&img_bit_0_a8, &img_bit_1_a8, &img_bit_2_a8, &img_bit_1_a8, &img_bit_0_a8, &img_bit_1_a8, &img_bit_2_a8, &img_bit_1_a8, &img_bit_0_a8, &img_bit_1_a8, &img_bit_3_a8, &img_bit_4_a8}, {&img_occhi_1, &img_occhi_2, &img_occhi_3, &img_occhi_4}, {&img_bocca_2, &img_bocca_4, &img_bocca_5, &img_bocca_7, &img_bocca_9}, {&img_palpebre_1, &img_palpebre_2, &img_palpebre_3}, {{102, 97, 100, 140}, {102, 102, 100, 145}, {102, 107, 100, 150}, {102, 102, 100, 145}, {102, 97, 100, 140}, {102, 102, 100, 145}, {102, 107, 100, 150}, {102, 110, 99, 145}, {102, 110, 99, 140}, {102, 110, 99, 145}, {102, 107, 99, 150}, {101, 102, 99, 145}}, {{102, 30}, {102, 35}, {102, 40}, {102, 35}, {102, 30}, {102, 35}, {102, 40}, {102, 35}, {102, 30}, {102, 35}, {102, 40}, {101, 35}}}, \
    {{&img_bit_0_s1_a8, &img_bit_1_s1_a8, &img_bit_2_s1_a8, &img_bit_1_s1_a8, &img_bit_0_s1_a8, &img_bit_1_s1_a8, &img_bit_2_s1_a8, &img_bit_1_s1_a8, &img_bit_0_s1_a8, &img_bit_1_s1_a8, &img_bit_3_s1_a8, &img_bit_4_s1_a8}, {&img_occhi_1_s1, &img_occhi_2_s1, &img_occhi_3_s1, &img_occhi_4_s1}, {&img_bocca_2_s1, &img_bocca_4_s1, &img_bocca_5_s1, &img_bocca_7_s1, &img_bocca_9_s1}, {&img_palpebre_1_s1, &img_palpebre_2_s1, &img_palpebre_3_s1}, {{152, 145, 149, 209}, {152, 152, 149, 217}, {152, 160, 149, 224}, {152, 152, 149, 217}, {152, 145, 149, 209}, {152, 152, 149, 217}, {152, 160, 149, 224}, {152, 164, 148, 217}, {152, 164, 148, 209}, {152, 164, 148, 217}, {152, 160, 148, 224}, {151, 152, 148, 217}}, {{152, 45}, {152, 52}, {152, 60}, {152, 52}, {152, 45}, {152, 52}, {152, 60}, {152, 52}, {152, 45}, {152, 52}, {152, 60}, {151, 52}}}, \
}

// Visi speciali per dimensione: espressioni delle tavole dell'accordatore (con la posizione rispetto
// al Bit nel primo fotogramma), solo per l'accordatore
#define FACE_FELICE_IMGS {&img_faccia_felice, &img_faccia_felice_s1}
#define FACE_FELICE_POS {{70, 90}, {105, 135}}
#define FACE_ARRABBIATO_IMGS {&img_faccia_arrabbiato, &img_faccia_arrabbiato_s1}
#define FACE_ARRABBIATO_POS {{40, 75}, {60, 112}}
#define FACE_TRISTE_IMGS {&img_faccia_triste, &img_faccia_triste_s1}
#define FACE_TRISTE_POS {{35, 80}, {52, 120}}

// Dove mettere il Bit personalizzato: x, y e dimensione (indice in BIT_SIZES_INIT)
#define BIT_SPOT_COLORE {148, 138, 0}
#define BIT_SPOT_COSMETICI {146, 138, 0}
#define BIT_SPOT_HOME {104, 90, 1}
#define BIT_SPOT_ACCORDA {68, 138, 0}
#define BIT_SPOT_SESSIONE_LIBERO {148, 42, 0}
#define BIT_SPOT_SESSIONE_TEMPO {228, 42, 0}
#define DEFAULT_EYES 0   // il viso disegnato sul Bit nella tavola
#define MENU_ICON_BOB 10   // salto delle icone del menu: un pixel del loro disegno
#define DEFAULT_MOUTH 0

// Accessori del negozio (tools/estrai_interfacce.py, ACCESSORI): immagine nel negozio, immagini sul Bit
// per dimensione, aggancio (0 occhi, 1 bocca, 2 testa) e spostamento dall'aggancio per dimensione
#define ITEM_COUNT 6
#define ITEMS_INIT { \
    {"occhiali da sole", 50, 0, 0, &img_acc_occhiali_negozio, {&img_acc_occhiali, &img_acc_occhiali_s1}, {{-40, -15}, {-60, -22}}}, \
    {"fiocco rosa", 50, 0, 2, &img_acc_fiocco_negozio, {&img_acc_fiocco, &img_acc_fiocco_s1}, {{-23, -50}, {-34, -75}}}, \
    {"squalo", 50, 0, 2, &img_acc_squalo_negozio, {&img_acc_squalo, &img_acc_squalo_s1}, {{-53, -50}, {-79, -75}}}, \
    {"canna", 50, 10, 1, &img_acc_canna_negozio, {&img_acc_canna, &img_acc_canna_s1}, {{5, -15}, {7, -22}}}, \
    {"corona", 50, 20, 2, &img_acc_corona_negozio, {&img_acc_corona, &img_acc_corona_s1}, {{-33, -30}, {-49, -45}}}, \
    {"cresta punk", 50, 30, 2, &img_acc_cresta_negozio, {&img_acc_cresta, &img_acc_cresta_s1}, {{-33, -25}, {-49, -37}}}, \
}

// Negozio: file da toccare e centro dell'accessorio in ogni fila
#define SHOP_ROW_COUNT 3
#define SHOP_ROWS_INIT {{0, 87, 466, 90}, {0, 188, 466, 90}, {0, 289, 466, 91}}
#define SHOP_SLOTS_INIT {{310, 105}, {296, 221}, {313, 342}}

// Contatore dei punti accanto all'icona della moneta: rettangolo del testo "001" nelle tavole
// (il firmware ci scrive i punti con le cifre img_cifra_N_a8, allineate a sinistra)
#define HUD_PUNTI_SESSIONE_LIBERO {378, 220, 54, 14}
#define HUD_PUNTI_SESSIONE_TEMPO_0 {151, 60, 53, 14}
#define HUD_PUNTI_NEGOZIO {148, 55, 53, 14}
#define DIGIT_ADVANCE 21   // passo tra due cifre, in pixel

// Onda sonora delle sessioni: zona in cui scorre (x, y, w = larghezza della piastrella, h),
// riga della linea piatta dentro la zona, passo (un pixel del disegno)
#define WAVE_LIBERO {40, 262, 380, 190}
#define WAVE_LIBERO_FLAT_Y 90
#define WAVE_TEMPO {39, 260, 380, 191}
#define WAVE_TEMPO_FLAT_Y 90
#define WAVE_STEP 10

// Batteria in cima alle impostazioni: zona da riempire dentro il contorno, quadretto, zona della percentuale
#define BATT_INNER {154, 35, 50, 20}
#define BATT_CELL 10
#define BATT_TEXT {224, 35, 108, 20}
#define DIGIT_COLOR 0xF48100      // arancione delle grafiche
#define DIGITS_INIT {&img_cifra_0_a8, &img_cifra_1_a8, &img_cifra_2_a8, &img_cifra_3_a8, &img_cifra_4_a8, &img_cifra_5_a8, &img_cifra_6_a8, &img_cifra_7_a8, &img_cifra_8_a8, &img_cifra_9_a8}

// Livelli: centro del numero delle tre caselle (dal basso) nei due disegni del percorso,
// cifre per le caselle vuote (arancioni) e piene (nere), dove scrivere livello e punti mancanti
#define LEVEL_SLOTS_A {{158, 352}, {233, 233}, {308, 112}}
#define LEVEL_TEXT_A {128, 128}
#define LEVEL_SLOTS_B {{313, 352}, {233, 233}, {158, 112}}
#define LEVEL_TEXT_B {338, 128}
#define LEVEL_DIGIT_ADVANCE 31
#define LEVEL_DIGITS_EMPTY {&img_num_vuoto_0_a8, &img_num_vuoto_1_a8, &img_num_vuoto_2_a8, &img_num_vuoto_3_a8, &img_num_vuoto_4_a8, &img_num_vuoto_5_a8, &img_num_vuoto_6_a8, &img_num_vuoto_7_a8, &img_num_vuoto_8_a8, &img_num_vuoto_9_a8}
#define LEVEL_DIGITS_FULL {&img_num_pieno_0_a8, &img_num_pieno_1_a8, &img_num_pieno_2_a8, &img_num_pieno_3_a8, &img_num_pieno_4_a8, &img_num_pieno_5_a8, &img_num_pieno_6_a8, &img_num_pieno_7_a8, &img_num_pieno_8_a8, &img_num_pieno_9_a8}

// Finestra di dialogo (tavola 39): rettangolo del testo, font Pixel Operator, zona dei pulsanti
#define DIALOG_TEXT {125, 134, 219, 58}
#define DIALOG_FONT_PX 33
#define DIALOG_BUTTONS {96, 326, 274, 74}

// Slider di Luce e Suono: barra (vuota e piena) e cursore, che va da KNOB_MIN a KNOB_MAX
#define SLIDER_LUCE_Y 310
#define SLIDER_SUONO_Y 310
#define SLIDER_KNOB_MIN 68
#define SLIDER_KNOB_MAX 366
