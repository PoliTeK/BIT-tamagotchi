// Il Bit sullo schermo: corpo animato del colore scelto, occhi e bocca scelti nel guardaroba,
// accessorio indossato. Le espressioni le usa solo l'accordatore. La salute cambia solo il ritmo
// (stanco o malato più lento, morto grigio e fermo). Si usa con il lock di LVGL preso.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

typedef enum {
    BIT_EXPR_NONE,   // viso scelto dall'utente
    BIT_EXPR_HAPPY,  // tavola 26
    BIT_EXPR_ANGRY,  // tavola 25
    BIT_EXPR_SAD,    // tavola 36
} bit_expr_t;

// Crea gli oggetti del Bit (nascosti) dentro parent.
void bit_view_create(lv_obj_t *parent);

// Mostra il Bit in (x, y) alla dimensione size (indice in BIT_SIZES di round_layout.h).
void bit_view_show(int x, int y, int size);
void bit_view_hide(void);

// Espressione (solo nell'accordatore). Con BIT_EXPR_NONE il viso scelto.
void bit_view_set_expression(bit_expr_t expr);

// L'aspetto salvato è cambiato (colore, occhi, bocca, accessorio): si ridisegna subito.
void bit_view_refresh(void);

// Saltello.
void bit_view_hop(void);

// Il punto p tocca il Bit?
bool bit_view_hit(lv_point_t p);

// Accessori del negozio (catalogo in tools/estrai_interfacce.py, ACCESSORI)
typedef struct {
    const char *name;
    uint16_t price;
    uint8_t level;                // livello che lo sblocca
    const lv_image_dsc_t *shop;   // immagine nel negozio
} bit_item_info_t;

int bit_view_item_count(void);
bit_item_info_t bit_view_item(int index);
