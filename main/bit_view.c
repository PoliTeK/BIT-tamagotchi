// Il Bit sullo schermo (vedi bit_view.h).
// Fotogrammi da "animazione bit.svg": il Bit dondola e ogni tanto sbatte le palpebre. Il corpo è una
// maschera colorata con image_recolor; occhi, bocca, espressioni e accessori sono immagini figlie
// agganciate ai punti del viso (o della testa) di ogni fotogramma, così seguono il movimento.

#include "bit_view.h"

#include "bit_assets.h"
#include "bit_game.h"
#include "round_layout.h"

#define FRAME_MS        200   // velocità dell'animazione, come nel prototipo Figma
#define FRAME_MS_TIRED  400   // stanco: più lento
#define HOP_PX          12
#define DEAD_COLOR      0x6E6E6E

typedef struct {
    const lv_image_dsc_t *frames[BIT_FRAME_COUNT];
    const lv_image_dsc_t *eyes[EYES_COUNT];
    const lv_image_dsc_t *mouths[MOUTH_COUNT];
    const lv_image_dsc_t *blinks[BLINK_COUNT];
    round_rect_t face[BIT_FRAME_COUNT];  // centro degli occhi (x, y) e della bocca (w, h) per fotogramma
    round_point_t head[BIT_FRAME_COUNT]; // cima della testa per fotogramma
} bit_size_t;
static const bit_size_t SIZES[BIT_SIZE_COUNT] = BIT_SIZES_INIT;
static const uint8_t BLINK[BIT_FRAME_COUNT] = BIT_BLINK_INIT;
static const uint32_t COLORS[] = BIT_COLOR_LIST;

typedef struct {
    const lv_image_dsc_t *imgs[BIT_SIZE_COUNT];
    round_point_t pos[BIT_SIZE_COUNT];  // rispetto al Bit del primo fotogramma
} face_t;
static const face_t FACES[] = {
    [BIT_EXPR_HAPPY] = {FACE_FELICE_IMGS, FACE_FELICE_POS},
    [BIT_EXPR_ANGRY] = {FACE_ARRABBIATO_IMGS, FACE_ARRABBIATO_POS},
    [BIT_EXPR_SAD] = {FACE_TRISTE_IMGS, FACE_TRISTE_POS},
};
static const lv_image_dsc_t *const DEAD_EYES[BIT_SIZE_COUNT] = DEAD_EYES_IMGS;
static const lv_image_dsc_t *const DEAD_MOUTH[BIT_SIZE_COUNT] = DEAD_MOUTH_IMGS;

typedef struct {
    const char *name;
    uint16_t price;
    uint8_t level;
    uint8_t anchor;  // 0 occhi, 1 bocca, 2 testa
    const lv_image_dsc_t *shop;
    const lv_image_dsc_t *bit[BIT_SIZE_COUNT];
    round_point_t offset[BIT_SIZE_COUNT];
} item_t;
static const item_t ITEMS[ITEM_COUNT] = ITEMS_INIT;

static lv_obj_t *s_body;
static lv_obj_t *s_eyes;  // figli di s_body: si muovono con lui
static lv_obj_t *s_mouth;
static lv_obj_t *s_face;
static lv_obj_t *s_item;
static lv_timer_t *s_timer;
static int s_frame;
static int s_size;
static int s_y;
static bit_expr_t s_expr;

static void place_center(lv_obj_t *obj, const lv_image_dsc_t *img, int cx, int cy)
{
    lv_image_set_src(obj, img);
    lv_obj_set_pos(obj, cx - img->header.w / 2, cy - img->header.h / 2);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static void draw(void)
{
    const bit_state_t *s = bit_game_state();
    const bit_health_t health = bit_core_health(s);
    const bit_size_t *size = &SIZES[s_size];
    const bool dead = health == BIT_HEALTH_DEAD;
    const int f = dead ? 0 : s_frame;  // da morto resta fermo
    const round_rect_t *face = &size->face[f];

    lv_image_set_src(s_body, size->frames[f]);
    lv_obj_set_style_image_recolor(s_body, lv_color_hex(dead ? DEAD_COLOR : COLORS[s->color]), 0);

    // Viso: espressione della schermata, oppure quella della salute, oppure il viso scelto
    bit_expr_t expr = s_expr;
    if (expr == BIT_EXPR_NONE && health == BIT_HEALTH_TIRED) {
        expr = BIT_EXPR_SAD;    // stanco: tavola 36
    } else if (expr == BIT_EXPR_NONE && health == BIT_HEALTH_SICK) {
        expr = BIT_EXPR_ANGRY;  // malato: tavola 25
    }
    if (dead) {
        lv_obj_add_flag(s_face, LV_OBJ_FLAG_HIDDEN);
        place_center(s_eyes, DEAD_EYES[s_size], face->x, face->y);
        place_center(s_mouth, DEAD_MOUTH[s_size], face->w, face->h);
    } else if (expr != BIT_EXPR_NONE) {
        // Le espressioni sono disegnate sul primo fotogramma: si spostano come gli occhi
        const face_t *fc = &FACES[expr];
        lv_image_set_src(s_face, fc->imgs[s_size]);
        lv_obj_set_pos(s_face, fc->pos[s_size].x + face->x - size->face[0].x,
                       fc->pos[s_size].y + face->y - size->face[0].y);
        lv_obj_remove_flag(s_face, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_eyes, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_mouth, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_face, LV_OBJ_FLAG_HIDDEN);
        const int blink = BLINK[f];
        place_center(s_eyes, blink ? size->blinks[blink - 1] : size->eyes[s->eyes], face->x, face->y);
        place_center(s_mouth, size->mouths[s->mouth], face->w, face->h);
    }

    // Accessorio, agganciato a occhi, bocca o testa del fotogramma
    if (s->item < ITEM_COUNT) {
        const item_t *it = &ITEMS[s->item];
        const round_point_t anchor = it->anchor == 0   ? (round_point_t){face->x, face->y}
                                     : it->anchor == 1 ? (round_point_t){face->w, face->h}
                                                       : size->head[f];
        lv_image_set_src(s_item, it->bit[s_size]);
        lv_obj_set_pos(s_item, anchor.x + it->offset[s_size].x, anchor.y + it->offset[s_size].y);
        lv_obj_remove_flag(s_item, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_item, LV_OBJ_FLAG_HIDDEN);
    }
    lv_timer_set_period(s_timer, health == BIT_HEALTH_TIRED || health == BIT_HEALTH_SICK ? FRAME_MS_TIRED : FRAME_MS);
}

static void timer_cb(lv_timer_t *t)
{
    s_frame = (s_frame + 1) % BIT_FRAME_COUNT;
    draw();
}

static lv_obj_t *child_image(lv_obj_t *parent)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
    return img;
}

void bit_view_create(lv_obj_t *parent)
{
    s_body = lv_image_create(parent);
    lv_obj_remove_flag(s_body, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(s_body, LV_OBJ_FLAG_OVERFLOW_VISIBLE);  // gli accessori possono uscire dal corpo
    lv_obj_set_style_image_recolor_opa(s_body, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_body, LV_OBJ_FLAG_HIDDEN);
    s_eyes = child_image(s_body);
    s_mouth = child_image(s_body);
    s_face = child_image(s_body);
    s_item = child_image(s_body);
    s_timer = lv_timer_create(timer_cb, FRAME_MS, NULL);
    lv_timer_pause(s_timer);
}

void bit_view_show(int x, int y, int size)
{
    s_size = size;
    s_y = y;
    lv_anim_delete(s_body, NULL);
    lv_obj_set_pos(s_body, x, y);
    lv_obj_remove_flag(s_body, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_body);
    draw();
    lv_timer_resume(s_timer);
}

void bit_view_hide(void)
{
    lv_anim_delete(s_body, NULL);
    lv_obj_add_flag(s_body, LV_OBJ_FLAG_HIDDEN);
    lv_timer_pause(s_timer);
    s_expr = BIT_EXPR_NONE;
}

void bit_view_set_expression(bit_expr_t expr)
{
    if (expr != s_expr) {
        s_expr = expr;
        if (!lv_obj_has_flag(s_body, LV_OBJ_FLAG_HIDDEN)) {
            draw();
        }
    }
}

void bit_view_refresh(void)
{
    if (!lv_obj_has_flag(s_body, LV_OBJ_FLAG_HIDDEN)) {
        draw();
    }
}

static void hop_cb(void *obj, int32_t v)
{
    lv_obj_set_y(obj, s_y - v);
}

void bit_view_hop(void)
{
    if (bit_core_health(bit_game_state()) == BIT_HEALTH_DEAD) {
        return;
    }
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_body);
    lv_anim_set_exec_cb(&a, hop_cb);
    lv_anim_set_values(&a, 0, HOP_PX);
    lv_anim_set_duration(&a, 120);
    lv_anim_set_playback_duration(&a, 120);
    lv_anim_start(&a);
}

bool bit_view_hit(lv_point_t p)
{
    if (lv_obj_has_flag(s_body, LV_OBJ_FLAG_HIDDEN)) {
        return false;
    }
    lv_area_t a;
    lv_obj_get_coords(s_body, &a);
    return p.x >= a.x1 && p.x <= a.x2 && p.y >= a.y1 && p.y <= a.y2;
}

int bit_view_item_count(void)
{
    return ITEM_COUNT;
}

bit_item_info_t bit_view_item(int index)
{
    const item_t *it = &ITEMS[index];
    return (bit_item_info_t){it->name, it->price, it->level, it->shop};
}
