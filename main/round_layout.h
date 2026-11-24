// Generato da tools/estrai_interfacce.py a partire dalle tavole del designer - non modificare a mano.
#pragma once

typedef struct {
    int x, y, w, h;
} round_rect_t;

#define POS_ACCORDA_GIALLO 302, 10
#define POS_ACCORDA_ROSSO 308, 14
#define POS_ACCORDA_VERDE 308, 12
#define POS_ACQUISTO 98, 68
#define POS_ACQUISTO_NO 100, 330
#define POS_ACQUISTO_SI 234, 330
#define POS_BIT 148, 138
#define POS_COLORE 40, 54
#define POS_CONFERMA 98, 68
#define POS_CONFERMA_NO 100, 330
#define POS_CONFERMA_SI 234, 330
#define POS_COSMETICI 18, 54
#define POS_COSMETICI_OK 166, 378
#define POS_HOME 0, 0
#define POS_INFO_1 100, 72
#define POS_INFO_1_PREMUTO 100, 326
#define POS_INFO_2 100, 72
#define POS_INFO_2_PREMUTO 100, 326
#define POS_INFO_3 98, 72
#define POS_INFO_3_PREMUTO 100, 326
#define POS_LIVELLI_0 112, 2
#define POS_LIVELLI_1 120, 250
#define POS_LIVELLI_2 120, 102
#define POS_LIVELLI_3 120, 2
#define POS_LIVELLI_4 112, 2
#define POS_LIVELLI_5 270, 250
#define POS_LIVELLI_6 130, 170
#define POS_LIVELLI_7 120, 2
#define POS_LOGO 132, 132
#define POS_LUCE_0 48, 70
#define POS_LUCE_1 46, 56
#define POS_LUCE_2 66, 48
#define POS_MENU_ACCORDA 100, 80
#define POS_MENU_ACCORDA_PREMUTO 100, 342
#define POS_MENU_COSMETICI 98, 100
#define POS_MENU_COSMETICI_PREMUTO 100, 342
#define POS_MENU_LIVELLI 98, 80
#define POS_MENU_LIVELLI_PREMUTO 100, 342
#define POS_MENU_NEGOZIO 98, 90
#define POS_MENU_NEGOZIO_PREMUTO 100, 342
#define POS_MENU_OPZIONI 98, 90
#define POS_MENU_PRATICA 100, 50
#define POS_MENU_PRATICA_PREMUTO 102, 342
#define POS_NEGOZIO 86, 38
#define POS_OPZIONI_ARRESTO 100, 242
#define POS_OPZIONI_LUCE 100, 90
#define POS_OPZIONI_RESET 100, 318
#define POS_OPZIONI_SUONO 100, 166
#define POS_PRATICA 100, 130
#define POS_PRATICA_LIBERO 100, 132
#define POS_PRATICA_TEMPO 94, 270
#define POS_SESSIONE_LIBERO 34, 202
#define POS_SESSIONE_SILENZIO 80, 260
#define POS_SESSIONE_TEMPO_0 32, 42
#define POS_SESSIONE_TEMPO_1 118, 110
#define POS_SUONO_0 48, 94
#define POS_SUONO_1 66, 92
#define POS_SUONO_2 66, 92

// Zone di tocco dei pulsanti: dove la variante premuta differisce da quella normale
#define RECT_INFO_1_PREMUTO {100, 326, 266, 66}
#define RECT_INFO_2_PREMUTO {100, 326, 266, 66}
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
static const round_rect_t ARROWS[ARROW_COUNT] = {{100, 55, 30, 50}, {336, 55, 30, 50}, {40, 157, 30, 50}, {396, 157, 30, 50}, {40, 259, 30, 51}, {396, 259, 30, 51}, {100, 361, 30, 51}, {336, 361, 30, 51}};
#define ARROW_COSMETICI_COUNT 10
static const round_rect_t ARROWS_COSMETICI[ARROW_COSMETICI_COUNT] = {{99, 54, 31, 51}, {335, 54, 31, 51}, {49, 131, 31, 50}, {385, 131, 31, 50}, {19, 207, 31, 51}, {415, 207, 31, 51}, {49, 284, 31, 51}, {385, 284, 31, 51}, {99, 361, 31, 50}, {335, 361, 31, 50}};

// Bit animato: fotogrammi (maschere A8 colorate dal firmware), occhi e bocche, in più dimensioni
// (0 = personalizzazione, le altre per le schermate in cui il designer ha disegnato il Bit).
// face: centro degli occhi (x, y) e della bocca (w, h) in ogni fotogramma, dal suo angolo in alto a sinistra
#define BIT_FRAME_COUNT 4
#define EYES_COUNT 4
#define MOUTH_COUNT 5
#define BIT_SIZE_COUNT 2
#define BIT_COLOR_LIST {0xFF8921, 0x6A00FF, 0xFF00FF, 0xFF0000, 0x0000FF, 0x00FFFF, 0x00FF00}
#define BIT_SIZES_INIT { \
    {{&img_bit_0_a8, &img_bit_1_a8, &img_bit_2_a8, &img_bit_3_a8}, {&img_occhi_1, &img_occhi_2, &img_occhi_3, &img_occhi_4}, {&img_bocca_2, &img_bocca_4, &img_bocca_5, &img_bocca_7, &img_bocca_9}, {{102, 97, 100, 140}, {102, 102, 100, 145}, {102, 107, 100, 150}, {102, 102, 100, 145}}}, \
    {{&img_bit_0_s1_a8, &img_bit_1_s1_a8, &img_bit_2_s1_a8, &img_bit_3_s1_a8}, {&img_occhi_1_s1, &img_occhi_2_s1, &img_occhi_3_s1, &img_occhi_4_s1}, {&img_bocca_2_s1, &img_bocca_4_s1, &img_bocca_5_s1, &img_bocca_7_s1, &img_bocca_9_s1}, {{152, 145, 149, 209}, {152, 152, 149, 217}, {152, 160, 149, 224}, {152, 152, 149, 217}}}, \
}

// Dove mettere il Bit personalizzato: x, y e dimensione (indice in BIT_SIZES_INIT)
#define BIT_SPOT_COLORE {148, 138, 0}
#define BIT_SPOT_COSMETICI {146, 138, 0}
#define BIT_SPOT_HOME {104, 90, 1}
#define BIT_SPOT_ACCORDA {68, 138, 0}
#define BIT_SPOT_SESSIONE_LIBERO {148, 42, 0}
#define BIT_SPOT_SESSIONE_TEMPO {228, 42, 0}
#define DEFAULT_EYES 0   // il viso disegnato sul Bit nella tavola
#define DEFAULT_MOUTH 0

// File del negozio: toccandole si apre la conferma di acquisto
#define SHOP_ROW_COUNT 3
static const round_rect_t SHOP_ROWS[SHOP_ROW_COUNT] = {{0, 87, 466, 90}, {0, 188, 466, 90}, {0, 289, 466, 91}};

// Contatore dei punti accanto all'icona della moneta: rettangolo del testo "001" nelle tavole
// (il firmware ci scrive i punti con le cifre img_cifra_N_a8, allineate a sinistra)
#define HUD_PUNTI_SESSIONE_LIBERO {378, 220, 54, 14}
#define HUD_PUNTI_SESSIONE_TEMPO_0 {151, 60, 53, 14}
#define HUD_PUNTI_NEGOZIO {148, 55, 53, 14}
#define DIGIT_ADVANCE 21   // passo tra due cifre, in pixel
#define DIGIT_COLOR 0xF48100      // arancione delle grafiche
#define DIGITS_INIT {&img_cifra_0_a8, &img_cifra_1_a8, &img_cifra_2_a8, &img_cifra_3_a8, &img_cifra_4_a8, &img_cifra_5_a8, &img_cifra_6_a8, &img_cifra_7_a8, &img_cifra_8_a8, &img_cifra_9_a8}
