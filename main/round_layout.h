// Generato da tools/estrai_interfacce.py a partire dalle tavole del designer - non modificare a mano.
#pragma once

typedef struct {
    int x, y, w, h;
} round_rect_t;

#define POS_ACCORDA_GIALLO 278, 208
#define POS_ACCORDA_RIPOSO 264, 208
#define POS_ACCORDA_ROSSO 266, 120
#define POS_ACCORDA_VERDE 264, 208
#define POS_ACQUISTO 98, 68
#define POS_ACQUISTO_NO 98, 328
#define POS_ACQUISTO_SI 232, 328
#define POS_BIT 148, 138
#define POS_COLORE 40, 54
#define POS_COLORE_OK 156, 380
#define POS_CONFERMA 98, 102
#define POS_CONFERMA_NO 100, 296
#define POS_CONFERMA_SI 234, 296
#define POS_INFO_1 100, 72
#define POS_INFO_1_PREMUTO 98, 326
#define POS_INFO_2 100, 72
#define POS_INFO_2_PREMUTO 98, 326
#define POS_INFO_3 98, 72
#define POS_INFO_3_PREMUTO 98, 326
#define POS_LIVELLI_0 94, 6
#define POS_LIVELLI_1 92, 120
#define POS_LIVELLI_2 92, 30
#define POS_LIVELLI_3 92, 4
#define POS_LIVELLI_4 92, 4
#define POS_LIVELLI_5 92, 4
#define POS_LIVELLI_6 92, 120
#define POS_LIVELLI_7 92, 4
#define POS_LOGO 132, 132
#define POS_MENU_ACCORDA 100, 80
#define POS_MENU_ACCORDA_PREMUTO 98, 340
#define POS_MENU_CREA 98, 122
#define POS_MENU_CREA_PREMUTO 98, 342
#define POS_MENU_LIVELLI 98, 66
#define POS_MENU_LIVELLI_PREMUTO 98, 342
#define POS_MENU_NEGOZIO 98, 86
#define POS_MENU_NEGOZIO_PREMUTO 98, 342
#define POS_MENU_OPZIONI 98, 90
#define POS_MENU_PRATICA 100, 50
#define POS_MENU_PRATICA_PREMUTO 100, 340
#define POS_NEGOZIO 86, 68
#define POS_OPZIONI_ARRESTO 98, 318
#define POS_OPZIONI_LUCE 98, 90
#define POS_OPZIONI_RESET 98, 242
#define POS_OPZIONI_SUONO 98, 166
#define POS_PRATICA 100, 130
#define POS_PRATICA_LIBERO 98, 130
#define POS_PRATICA_TEMPO 94, 262
#define POS_SESSIONE_0 34, 268
#define POS_SESSIONE_1 32, 110
#define POS_SESSIONE_2 32, 110

// Zone di tocco dei pulsanti: dove la variante premuta differisce da quella normale
#define RECT_INFO_1_PREMUTO {98, 326, 270, 68}
#define RECT_INFO_2_PREMUTO {98, 326, 270, 68}
#define RECT_INFO_3_PREMUTO {98, 326, 270, 68}
#define RECT_COLORE_OK {156, 380, 142, 70}
#define RECT_CONFERMA_NO {100, 296, 132, 66}
#define RECT_CONFERMA_SI {234, 296, 132, 66}
#define RECT_MENU_PRATICA_PREMUTO {100, 340, 270, 70}
#define RECT_MENU_ACCORDA_PREMUTO {98, 340, 270, 70}
#define RECT_MENU_CREA_PREMUTO {98, 342, 270, 68}
#define RECT_MENU_NEGOZIO_PREMUTO {98, 342, 270, 68}
#define RECT_MENU_LIVELLI_PREMUTO {98, 342, 270, 68}
#define RECT_OPZIONI_LUCE {98, 90, 270, 68}
#define RECT_OPZIONI_SUONO {98, 166, 270, 68}
#define RECT_OPZIONI_RESET {98, 242, 270, 68}
#define RECT_OPZIONI_ARRESTO {98, 318, 270, 68}
#define RECT_PRATICA_LIBERO {98, 130, 270, 70}
#define RECT_PRATICA_TEMPO {94, 262, 278, 76}
#define RECT_ACQUISTO_NO {98, 328, 136, 70}
#define RECT_ACQUISTO_SI {232, 328, 136, 70}

// Frecce della personalizzazione, dall'alto in basso e da sinistra a destra
#define ARROW_COUNT 8
static const round_rect_t ARROWS[ARROW_COUNT] = {{100, 54, 30, 51}, {336, 54, 30, 51}, {40, 157, 30, 50}, {396, 157, 30, 50}, {40, 259, 30, 50}, {396, 259, 30, 50}, {100, 361, 30, 51}, {336, 361, 30, 51}};

// Bit animato: fotogrammi (maschere A8 colorate dal firmware), occhi e bocche, in più dimensioni
// (0 = personalizzazione, le altre per le schermate in cui il designer ha disegnato il Bit).
// face: centro degli occhi (x, y) e della bocca (w, h) in ogni fotogramma, dal suo angolo in alto a sinistra
#define BIT_FRAME_COUNT 4
#define EYES_COUNT 4
#define MOUTH_COUNT 5
#define BIT_SIZE_COUNT 4
#define BIT_COLOR_LIST {0xFF8921, 0x6A00FF, 0xFF00FF, 0xFF0000, 0x0000FF, 0x00FFFF, 0x00FF00}
#define BIT_SIZES_INIT { \
    {{&img_bit_0_a8, &img_bit_1_a8, &img_bit_2_a8, &img_bit_3_a8}, {&img_occhi_1, &img_occhi_2, &img_occhi_3, &img_occhi_4}, {&img_bocca_2, &img_bocca_4, &img_bocca_5, &img_bocca_7, &img_bocca_9}, {{102, 97, 100, 140}, {102, 102, 100, 145}, {102, 107, 100, 150}, {102, 102, 100, 145}}}, \
    {{&img_bit_0_s1_a8, &img_bit_1_s1_a8, &img_bit_2_s1_a8, &img_bit_3_s1_a8}, {&img_occhi_1_s1, &img_occhi_2_s1, &img_occhi_3_s1, &img_occhi_4_s1}, {&img_bocca_2_s1, &img_bocca_4_s1, &img_bocca_5_s1, &img_bocca_7_s1, &img_bocca_9_s1}, {{80, 76, 78, 110}, {80, 80, 78, 114}, {80, 84, 78, 118}, {80, 80, 78, 114}}}, \
    {{&img_bit_0_s2_a8, &img_bit_1_s2_a8, &img_bit_2_s2_a8, &img_bit_3_s2_a8}, {&img_occhi_1_s2, &img_occhi_2_s2, &img_occhi_3_s2, &img_occhi_4_s2}, {&img_bocca_2_s2, &img_bocca_4_s2, &img_bocca_5_s2, &img_bocca_7_s2, &img_bocca_9_s2}, {{85, 81, 84, 117}, {85, 85, 84, 121}, {85, 90, 84, 126}, {85, 85, 84, 121}}}, \
    {{&img_bit_0_s3_a8, &img_bit_1_s3_a8, &img_bit_2_s3_a8, &img_bit_3_s3_a8}, {&img_occhi_1_s3, &img_occhi_2_s3, &img_occhi_3_s3, &img_occhi_4_s3}, {&img_bocca_2_s3, &img_bocca_4_s3, &img_bocca_5_s3, &img_bocca_7_s3, &img_bocca_9_s3}, {{64, 61, 63, 88}, {64, 64, 63, 91}, {64, 67, 63, 94}, {64, 64, 63, 91}}}, \
}

// Dove mettere il Bit personalizzato: x, y e dimensione (indice in BIT_SIZES_INIT)
#define BIT_SPOT_COLORE {148, 138, 0}
#define BIT_SPOT_ACCORDA {104, 158, 1}
#define BIT_SPOT_SESSIONE_0 {162, 74, 2}
#define BIT_SPOT_SESSIONE_1 {132, 114, 3}
#define BIT_SPOT_SESSIONE_2 {132, 114, 3}
#define DEFAULT_EYES 0   // il viso disegnato sul Bit nella tavola
#define DEFAULT_MOUTH 0

// File del negozio: toccandole si apre la conferma di acquisto
#define SHOP_ROW_COUNT 3
static const round_rect_t SHOP_ROWS[SHOP_ROW_COUNT] = {{0, 87, 466, 90}, {0, 188, 466, 90}, {0, 289, 466, 91}};
