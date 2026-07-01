/*
 * The Working Cat: platform-independent core (pixel-art skin).
 *
 * Everything is drawn procedurally from simple shapes on a tiny canvas.
 * Shapes of one part (head, arm, ...) are drawn into a layer first, then the
 * layer is put onto the canvas with a one-pixel outline around it.
 */
#include "cat_core.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define W CAT_WIDTH
#define H CAT_HEIGHT

/* ---------------------------------------------------------------- palette */

#define C_OUT    0x3B2A35u /* outlines */
#define C_FUR    0xF5A65Bu
#define C_FUR_D  0xD98340u /* stripes, tail tip */
#define C_WHITE  0xFFF6ECu /* muzzle, chest, paws */
#define C_PINK   0xF59DB1u
#define C_EYE    0x2B2233u
#define C_SHINE  0xFFFFFFu
#define C_DESK   0xC98A5Bu
#define C_DESK_L 0xE0A97Au
#define C_DESK_D 0x9C6240u
#define C_GRAIN  0x8A5537u
#define C_CASE   0x4C5468u
#define C_KEY    0xDDE2EEu
#define C_KEY_S  0xA7AFC2u
#define C_HOT    0xFFD25Cu
#define C_HOT_S  0xE0A92Eu
#define C_PAD    0x5D80B5u
#define C_PAD_L  0x7193C6u
#define C_MOUSE  0x5A627Au
#define C_MOUSE_S 0x464D62u
#define C_WHEEL  0xDDE2EEu

/* ---------------------------------------------------------------- scene layout */

#define KEY_COLS 7
#define KEY_ROWS 4
static const int KEY_ROW_Y[KEY_ROWS] = {37, 40, 43, 46};
static const int KEY_ROW_SHIFT[KEY_ROWS] = {0, 1, 2, 0}; /* staggered like a real keyboard */
#define KEY_X0(row, col) (6 + 4 * (col) + KEY_ROW_SHIFT[row])
#define SPACE_X0 14
#define SPACE_X1 28

/* Shoulders (continuous coordinates). */
#define SHOULDER_L_X 29.5f
#define SHOULDER_L_Y 30.5f
#define SHOULDER_R_X 50.5f
#define SHOULDER_R_Y 30.5f

/* Keyboard paw resting spot, mouse resting spot and how far the mouse travels. */
#define REST_ROW 1
#define REST_COL 3
#define MOUSE_X 59.0f
#define MOUSE_Y 41.5f
#define MOUSE_RANGE_X 14.0f
#define MOUSE_RANGE_Y 3.0f

#define MAX_HELD 32
#define KEY_GLOW 0.15f      /* seconds a key stays lit after release */
#define BUTTON_GLOW 0.12f
#define HOVER_TIME 0.3      /* seconds the paw hovers over the last key */
#define SLEEP_AFTER 30.0    /* seconds without input before the cat dozes off */

enum { EYES_OPEN, EYES_BLINK, EYES_SLEEP };

typedef struct {
    int id, row, col;
} HeldKey;

/* Everything that affects the picture, in whole pixels / discrete states. */
typedef struct {
    int kpaw_x, kpaw_y;
    int mouse_x, mouse_y, mpaw_dy;
    int keys;    /* bit row * KEY_COLS + col */
    int buttons; /* bit CAT_BUTTON_* */
    int wheel;   /* 0 idle, 1 or 2 rolling */
    int eyes, look_x, look_y;
    int tail;
    int zzz;     /* 0 awake, else number of Z's */
} Pose;

struct CatState {
    double time;
    uint32_t rng;

    HeldKey held[MAX_HELD];
    int held_count;
    float key_glow[KEY_ROWS][KEY_COLS];
    float kpaw_x, kpaw_y;
    int last_row, last_col;
    double last_key_up;

    float mouse_tx, mouse_ty, mouse_x, mouse_y;
    float cursor_x, cursor_y;
    int buttons[3];
    float button_glow[3];
    float wheel_timer, wheel_travel;

    int look_x, look_y;
    double next_blink, blink_until;
    double last_activity;

    Pose last_pose;
};


/* ---------------------------------------------------------------- canvas */

typedef struct {
    uint8_t px[W * H * 4];
} Image;

static void clear(Image *im) { memset(im->px, 0, sizeof im->px); }

static void put(Image *im, int x, int y, uint32_t c) {
    uint8_t *p;
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    p = im->px + (y * W + x) * 4;
    p[0] = (uint8_t)(c >> 16);
    p[1] = (uint8_t)(c >> 8);
    p[2] = (uint8_t)c;
    p[3] = 255;
}

static void erase(Image *im, int x, int y) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    memset(im->px + (y * W + x) * 4, 0, 4);
}

static int opaque(const Image *im, int x, int y) {
    if (x < 0 || y < 0 || x >= W || y >= H) return 0;
    return im->px[(y * W + x) * 4 + 3] != 0;
}

static void fill_rect(Image *im, int x0, int y0, int x1, int y1, uint32_t c) {
    int x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) put(im, x, y, c);
}

/* Shapes use continuous coordinates: pixel (x, y) is filled when its centre
   (x + 0.5, y + 0.5) is inside the shape. */
static void fill_ellipse(Image *im, float cx, float cy, float rx, float ry, uint32_t c) {
    int x, y;
    for (y = (int)floorf(cy - ry) - 1; y <= (int)ceilf(cy + ry) + 1; y++) {
        for (x = (int)floorf(cx - rx) - 1; x <= (int)ceilf(cx + rx) + 1; x++) {
            float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
            if (dx * dx + dy * dy <= 1.0f) put(im, x, y, c);
        }
    }
}

static void fill_capsule(Image *im, float ax, float ay, float bx, float by, float r, uint32_t c) {
    float vx = bx - ax, vy = by - ay, len2 = vx * vx + vy * vy;
    int x0 = (int)floorf(fminf(ax, bx) - r) - 1, x1 = (int)ceilf(fmaxf(ax, bx) + r) + 1;
    int y0 = (int)floorf(fminf(ay, by) - r) - 1, y1 = (int)ceilf(fmaxf(ay, by) + r) + 1;
    int x, y;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            float px = x + 0.5f - ax, py = y + 0.5f - ay;
            float t = len2 > 0.0f ? (px * vx + py * vy) / len2 : 0.0f;
            float dx, dy;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            dx = px - t * vx;
            dy = py - t * vy;
            if (dx * dx + dy * dy <= r * r) put(im, x, y, c);
        }
    }
}

static float edge(float ax, float ay, float bx, float by, float px, float py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

static void fill_triangle(Image *im, float ax, float ay, float bx, float by, float cx, float cy,
                          uint32_t c) {
    int x0 = (int)floorf(fminf(ax, fminf(bx, cx))), x1 = (int)ceilf(fmaxf(ax, fmaxf(bx, cx)));
    int y0 = (int)floorf(fminf(ay, fminf(by, cy))), y1 = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
    int x, y;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float e0 = edge(ax, ay, bx, by, px, py);
            float e1 = edge(bx, by, cx, cy, px, py);
            float e2 = edge(cx, cy, ax, ay, px, py);
            if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0))
                put(im, x, y, c);
        }
    }
}

static void draw_line(Image *im, int x0, int y0, int x1, int y1, uint32_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        put(im, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        if (2 * err >= dy) { err += dy; x0 += sx; }
        if (2 * err <= dx) { err += dx; y0 += sy; }
    }
}

/* Put `layer` onto `dst`, adding a 1px outline around its opaque pixels. */
static void composite(Image *dst, const Image *layer, uint32_t outline) {
    int x, y;
    for (y = 0; y < H; y++) {
        for (x = 0; x < W; x++) {
            if (opaque(layer, x, y)) {
                memcpy(dst->px + (y * W + x) * 4, layer->px + (y * W + x) * 4, 4);
            } else if (opaque(layer, x - 1, y) || opaque(layer, x + 1, y) ||
                       opaque(layer, x, y - 1) || opaque(layer, x, y + 1)) {
                put(dst, x, y, outline);
            }
        }
    }
}

/* ---------------------------------------------------------------- scene parts */

static void draw_tail(Image *dst, Image *layer, int sway) {
    float pts[4][2];
    int i;
    pts[0][0] = 50.0f;               pts[0][1] = 35.0f;
    pts[1][0] = 57.0f;               pts[1][1] = 31.0f;
    pts[2][0] = 61.5f + sway * 0.5f; pts[2][1] = 24.5f;
    pts[3][0] = 61.0f + sway;        pts[3][1] = 18.0f;
    clear(layer);
    for (i = 0; i < 3; i++)
        fill_capsule(layer, pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], 2.3f, C_FUR);
    fill_ellipse(layer, pts[3][0], pts[3][1], 2.6f, 2.6f, C_FUR_D);
    composite(dst, layer, C_OUT);
}

static void draw_body(Image *dst, Image *layer) {
    clear(layer);
    fill_ellipse(layer, 40.0f, 38.0f, 14.0f, 12.0f, C_FUR);
    composite(dst, layer, C_OUT);
    fill_ellipse(dst, 40.0f, 33.5f, 6.5f, 5.5f, C_WHITE);
}

static void draw_eye(Image *im, int x, int y, int state) {
    if (state == EYES_OPEN) {
        fill_rect(im, x, y, x + 3, y + 4, C_EYE);
        put(im, x, y, C_FUR);
        put(im, x + 3, y, C_FUR);
        put(im, x, y + 4, C_FUR);
        put(im, x + 3, y + 4, C_FUR);
        put(im, x + 1, y + 1, C_SHINE);
        put(im, x + 1, y + 2, C_SHINE);
    } else if (state == EYES_BLINK) {
        fill_rect(im, x, y + 3, x + 3, y + 3, C_EYE);
    } else {
        put(im, x, y + 2, C_EYE);
        fill_rect(im, x + 1, y + 3, x + 2, y + 3, C_EYE);
        put(im, x + 3, y + 2, C_EYE);
    }
}

static void draw_head(Image *dst, Image *layer, int eyes, int look_x, int look_y, int whiskers) {
    clear(layer);
    fill_ellipse(layer, 40.0f, 17.0f, 15.0f, 11.6f, C_FUR);
    fill_triangle(layer, 25.0f, 13.0f, 28.0f, 1.5f, 37.0f, 8.0f, C_FUR);
    fill_triangle(layer, 55.0f, 13.0f, 52.0f, 1.5f, 43.0f, 8.0f, C_FUR);
    composite(dst, layer, C_OUT);

    /* inner ears */
    fill_triangle(dst, 27.8f, 10.5f, 28.8f, 4.5f, 33.5f, 8.2f, C_PINK);
    fill_triangle(dst, 52.2f, 10.5f, 51.2f, 4.5f, 46.5f, 8.2f, C_PINK);

    /* stripes */
    fill_rect(dst, 39, 7, 40, 9, C_FUR_D);
    fill_rect(dst, 35, 8, 35, 9, C_FUR_D);
    fill_rect(dst, 44, 8, 44, 9, C_FUR_D);
    fill_rect(dst, 26, 16, 27, 16, C_FUR_D);
    fill_rect(dst, 52, 16, 53, 16, C_FUR_D);
    put(dst, 26, 18, C_FUR_D);
    put(dst, 53, 18, C_FUR_D);

    /* muzzle, blush, nose, mouth */
    fill_ellipse(dst, 40.0f, 22.6f, 5.6f, 3.6f, C_WHITE);
    fill_rect(dst, 29, 21, 30, 21, C_PINK);
    fill_rect(dst, 49, 21, 50, 21, C_PINK);
    fill_rect(dst, 38, 20, 41, 20, C_PINK);
    fill_rect(dst, 39, 21, 40, 21, C_PINK);
    put(dst, 36, 22, C_OUT);
    put(dst, 39, 22, C_OUT);
    put(dst, 40, 22, C_OUT);
    put(dst, 43, 22, C_OUT);
    fill_rect(dst, 37, 23, 38, 23, C_OUT);
    fill_rect(dst, 41, 23, 42, 23, C_OUT);

    draw_eye(dst, 31 + look_x, 14 + look_y, eyes);
    draw_eye(dst, 45 + look_x, 14 + look_y, eyes);

    if (whiskers) {
        draw_line(dst, 33, 23, 22, 22, C_OUT);
        draw_line(dst, 33, 24, 22, 26, C_OUT);
        draw_line(dst, 46, 23, 57, 22, C_OUT);
        draw_line(dst, 46, 24, 57, 26, C_OUT);
    }
}

static void draw_desk(Image *dst, Image *layer) {
    clear(layer);
    fill_rect(layer, 1, 34, 78, 50, C_DESK);
    fill_rect(layer, 1, 51, 78, 51, C_DESK_L);
    fill_rect(layer, 1, 52, 78, 58, C_DESK_D);
    erase(layer, 1, 34);
    erase(layer, 78, 34);
    erase(layer, 1, 58);
    erase(layer, 78, 58);
    composite(dst, layer, C_OUT);
    fill_rect(dst, 8, 55, 14, 55, C_GRAIN);
    fill_rect(dst, 27, 54, 31, 54, C_GRAIN);
    fill_rect(dst, 49, 56, 57, 56, C_GRAIN);
    fill_rect(dst, 66, 54, 70, 54, C_GRAIN);
}

static void draw_keyboard(Image *dst, Image *layer, int hot) {
    int row, col;
    clear(layer);
    fill_rect(layer, 5, 36, 35, 48, C_CASE);
    composite(dst, layer, C_OUT);
    for (row = 0; row < KEY_ROWS; row++) {
        int y = KEY_ROW_Y[row];
        for (col = 0; col < KEY_COLS; col++) {
            int lit = (hot >> (row * KEY_COLS + col)) & 1;
            int x0 = KEY_X0(row, col), x1 = x0 + 2;
            if (row == CAT_ROW_SPACE && col >= 2 && col <= 5) {
                if (col != 2) continue;
                lit = (hot >> (row * KEY_COLS + 2) & 0xF) != 0;
                x0 = SPACE_X0;
                x1 = SPACE_X1;
            }
            fill_rect(dst, x0, y, x1, y, lit ? C_HOT : C_KEY);
            fill_rect(dst, x0, y + 1, x1, y + 1, lit ? C_HOT_S : C_KEY_S);
        }
    }
}

static void draw_mouse(Image *dst, Image *layer, const Pose *p) {
    int mx = p->mouse_x, my = p->mouse_y;
    uint32_t wheel_hi, wheel_lo;

    clear(layer);
    fill_rect(layer, 45, 36, 73, 48, C_PAD);
    composite(dst, layer, C_OUT);
    fill_rect(dst, 45, 36, 73, 36, C_PAD_L);

    /* rows my-4 .. my+5; the paw covers the back, the buttons face the viewer */
    clear(layer);
    fill_rect(layer, mx - 3, my - 4, mx + 3, my + 5, C_MOUSE);
    fill_rect(layer, mx - 2, my + 5, mx + 2, my + 5, C_MOUSE_S);
    erase(layer, mx - 3, my - 4);
    erase(layer, mx + 3, my - 4);
    erase(layer, mx - 3, my + 5);
    erase(layer, mx + 3, my + 5);
    composite(dst, layer, C_OUT);

    fill_rect(dst, mx - 3, my + 2, mx + 3, my + 2, C_OUT);
    if (p->buttons & (1 << CAT_BUTTON_LEFT)) fill_rect(dst, mx - 3, my + 3, mx - 1, my + 4, C_HOT);
    if (p->buttons & (1 << CAT_BUTTON_RIGHT)) fill_rect(dst, mx + 1, my + 3, mx + 3, my + 4, C_HOT);
    wheel_hi = (p->wheel || (p->buttons & (1 << CAT_BUTTON_MIDDLE))) ? C_HOT : C_WHEEL;
    wheel_lo = C_MOUSE_S;
    put(dst, mx, my + 3, p->wheel == 2 ? wheel_lo : wheel_hi);
    put(dst, mx, my + 4, p->wheel == 2 ? wheel_hi : wheel_lo);
    put(dst, mx, my + 5, C_OUT);
}

static void draw_arm(Image *dst, Image *layer, float sx, float sy, int px, int py) {
    clear(layer);
    fill_capsule(layer, sx, sy, px + 0.5f, py + 0.5f, 2.6f, C_FUR);
    fill_ellipse(layer, px + 0.5f, py + 0.5f, 3.2f, 3.0f, C_WHITE);
    composite(dst, layer, C_OUT);
    put(dst, px - 1, py + 2, C_OUT);
    put(dst, px + 1, py + 2, C_OUT);
}

/* A "Z" of size n x n (n >= 4). */
static void draw_z(Image *layer, int x, int y, int n) {
    int i;
    fill_rect(layer, x, y, x + n - 1, y, C_SHINE);
    for (i = 1; i < n - 1; i++) put(layer, x + n - 1 - i, y + i, C_SHINE);
    fill_rect(layer, x, y + n - 1, x + n - 1, y + n - 1, C_SHINE);
}

/* ---------------------------------------------------------------- state */

static float frand(CatState *c) {
    c->rng ^= c->rng << 13;
    c->rng ^= c->rng >> 17;
    c->rng ^= c->rng << 5;
    return (c->rng & 0xFFFFFF) / (float)0x1000000;
}

static int key_col(float x) {
    int col = (int)(x * KEY_COLS);
    return col < 0 ? 0 : col >= KEY_COLS ? KEY_COLS - 1 : col;
}

/* Where the keyboard paw goes for a key: touching it, or hovering above it. */
static void key_paw(int row, int col, int hover, float *x, float *y) {
    if (row == CAT_ROW_SPACE && col >= 2 && col <= 5) col = 3;
    *x = (float)(KEY_X0(row, col) + 1);
    *y = (float)(KEY_ROW_Y[row] - 4 - (hover ? 3 : 0));
}

static void approach(float *value, float target, double dt, float speed) {
    *value += (target - *value) * (1.0f - expf(-(float)dt * speed));
}

static int sleeping(const CatState *c) { return c->time - c->last_activity > SLEEP_AFTER; }

static void make_pose(const CatState *c, Pose *p) {
    int i, row, col;
    int asleep = sleeping(c);
    memset(p, 0, sizeof *p);
    p->kpaw_x = (int)floorf(c->kpaw_x + 0.5f);
    p->kpaw_y = (int)floorf(c->kpaw_y + 0.5f);
    p->mouse_x = (int)floorf(c->mouse_x + 0.5f);
    p->mouse_y = (int)floorf(c->mouse_y + 0.5f);
    for (i = 0; i < c->held_count; i++) p->keys |= 1 << (c->held[i].row * KEY_COLS + c->held[i].col);
    for (row = 0; row < KEY_ROWS; row++)
        for (col = 0; col < KEY_COLS; col++)
            if (c->key_glow[row][col] > 0.0f) p->keys |= 1 << (row * KEY_COLS + col);
    for (i = 0; i < 3; i++)
        if (c->buttons[i] || c->button_glow[i] > 0.0f) p->buttons |= 1 << i;
    if (c->wheel_timer > 0.0f) p->wheel = 1 + ((int)c->wheel_travel & 1);
    p->mpaw_dy = (p->buttons || p->wheel == 2) ? 1 : 0;
    p->eyes = asleep ? EYES_SLEEP : (c->time < c->blink_until ? EYES_BLINK : EYES_OPEN);
    if (!asleep) {
        p->look_x = c->look_x;
        p->look_y = c->look_y;
        p->tail = (int)floorf(sinf((float)c->time * 1.7f) * 1.4f + 0.5f);
    } else {
        p->zzz = 1 + (int)((c->time - c->last_activity) * 1.2) % 3;
    }
}

static void render_pose(const Pose *p, Image *canvas) {
    Image layer;
    clear(canvas);
    draw_tail(canvas, &layer, p->tail);
    draw_body(canvas, &layer);
    draw_head(canvas, &layer, p->eyes, p->look_x, p->look_y, 1);
    draw_desk(canvas, &layer);
    draw_keyboard(canvas, &layer, p->keys);
    draw_mouse(canvas, &layer, p);
    draw_arm(canvas, &layer, SHOULDER_L_X, SHOULDER_L_Y, p->kpaw_x, p->kpaw_y);
    draw_arm(canvas, &layer, SHOULDER_R_X, SHOULDER_R_Y, p->mouse_x, p->mouse_y - 4 + p->mpaw_dy);
    if (p->zzz) {
        clear(&layer);
        draw_z(&layer, 65, 12, 4);
        if (p->zzz >= 2) draw_z(&layer, 69, 6, 4);
        if (p->zzz >= 3) draw_z(&layer, 73, 0, 5);
        composite(canvas, &layer, C_OUT);
    }
}

/* ---------------------------------------------------------------- public API */

CatState *cat_create(uint32_t seed) {
    CatState *c = (CatState *)calloc(1, sizeof *c);
    if (!c) return NULL;
    c->rng = seed ? seed : 0x9E3779B9u;
    key_paw(REST_ROW, REST_COL, 0, &c->kpaw_x, &c->kpaw_y);
    c->kpaw_y += 2.0f;
    c->last_row = REST_ROW;
    c->last_col = REST_COL;
    c->last_key_up = -100.0;
    c->mouse_tx = c->mouse_x = MOUSE_X;
    c->mouse_ty = c->mouse_y = MOUSE_Y;
    c->cursor_x = c->cursor_y = 0.5f;
    c->next_blink = 2.0 + frand(c) * 3.0;
    return c;
}

void cat_destroy(CatState *cat) { free(cat); }

void cat_key(CatState *c, int key_id, int down, float x, int row) {
    int i, col;
    if (row < 0) row = 0;
    if (row >= KEY_ROWS) row = KEY_ROWS - 1;
    col = key_col(x);
    c->last_activity = c->time;

    if (down) {
        for (i = 0; i < c->held_count; i++)
            if (c->held[i].id == key_id) return; /* auto-repeat */
        if (c->held_count == MAX_HELD) {
            memmove(c->held, c->held + 1, sizeof(HeldKey) * (MAX_HELD - 1));
            c->held_count--;
        }
        c->held[c->held_count].id = key_id;
        c->held[c->held_count].row = row;
        c->held[c->held_count].col = col;
        c->held_count++;
        key_paw(row, col, 0, &c->kpaw_x, &c->kpaw_y); /* snap: typing should feel instant */
        return;
    }

    for (i = 0; i < c->held_count; i++) {
        if (c->held[i].id == key_id) {
            HeldKey k = c->held[i];
            memmove(c->held + i, c->held + i + 1, sizeof(HeldKey) * (c->held_count - i - 1));
            c->held_count--;
            c->key_glow[k.row][k.col] = KEY_GLOW;
            c->last_row = k.row;
            c->last_col = k.col;
            c->last_key_up = c->time;
            return;
        }
    }
}

void cat_mouse_move(CatState *c, float x, float y) {
    if (x < 0.0f) x = 0.0f;
    if (x > 1.0f) x = 1.0f;
    if (y < 0.0f) y = 0.0f;
    if (y > 1.0f) y = 1.0f;
    if (fabsf(x - c->cursor_x) > 0.001f || fabsf(y - c->cursor_y) > 0.001f)
        c->last_activity = c->time;
    c->cursor_x = x;
    c->cursor_y = y;
    c->mouse_tx = MOUSE_X + (x - 0.5f) * MOUSE_RANGE_X;
    c->mouse_ty = MOUSE_Y + (y - 0.5f) * MOUSE_RANGE_Y;
}

void cat_mouse_button(CatState *c, int button, int down) {
    if (button < 0 || button > 2) return;
    c->last_activity = c->time;
    if (!down && c->buttons[button]) c->button_glow[button] = BUTTON_GLOW;
    c->buttons[button] = down ? 1 : 0;
}

void cat_scroll(CatState *c, float notches) {
    c->last_activity = c->time;
    c->wheel_travel += fabsf(notches);
    c->wheel_timer = 0.25f;
}

void cat_look_at(CatState *c, float dx, float dy) {
    const float near_ = 80.0f;
    c->look_x = dx > near_ ? 1 : dx < -near_ ? -1 : 0;
    c->look_y = dy > near_ ? 1 : dy < -near_ ? -1 : 0;
}

int cat_tick(CatState *c, double dt) {
    int i, row, col, changed;
    float tx, ty;
    Pose pose;

    if (dt < 0.0) dt = 0.0;
    if (dt > 0.25) dt = 0.25;
    c->time += dt;

    for (row = 0; row < KEY_ROWS; row++)
        for (col = 0; col < KEY_COLS; col++)
            if (c->key_glow[row][col] > 0.0f) c->key_glow[row][col] -= (float)dt;
    for (i = 0; i < 3; i++)
        if (c->button_glow[i] > 0.0f) c->button_glow[i] -= (float)dt;
    if (c->wheel_timer > 0.0f) c->wheel_timer -= (float)dt;

    if (c->held_count > 0) {
        HeldKey *k = &c->held[c->held_count - 1];
        key_paw(k->row, k->col, 0, &tx, &ty);
    } else if (c->time - c->last_key_up < HOVER_TIME) {
        key_paw(c->last_row, c->last_col, 1, &tx, &ty);
    } else {
        key_paw(REST_ROW, REST_COL, 0, &tx, &ty);
        ty += 2.0f; /* resting on the keys */
    }
    approach(&c->kpaw_x, tx, dt, 30.0f);
    approach(&c->kpaw_y, ty, dt, 30.0f);
    approach(&c->mouse_x, c->mouse_tx, dt, 25.0f);
    approach(&c->mouse_y, c->mouse_ty, dt, 25.0f);

    if (c->time >= c->next_blink) {
        c->blink_until = c->time + 0.13;
        c->next_blink = c->time + 2.5 + frand(c) * 4.0;
    }

    make_pose(c, &pose);
    changed = memcmp(&pose, &c->last_pose, sizeof pose) != 0;
    c->last_pose = pose;
    return changed;
}

void cat_render(const CatState *c, uint8_t *rgba) {
    Pose pose;
    Image canvas;
    make_pose(c, &pose);
    render_pose(&pose, &canvas);
    memcpy(rgba, canvas.px, sizeof canvas.px);
}

void cat_render_icon(uint8_t *rgba) {
    Image canvas, layer;
    int y;
    clear(&canvas);
    draw_head(&canvas, &layer, EYES_OPEN, 0, 0, 0);
    /* the head with its outline spans x 24..55, y 0..29 */
    memset(rgba, 0, CAT_ICON_SIZE * CAT_ICON_SIZE * 4);
    for (y = 0; y < 30; y++)
        memcpy(rgba + ((y + 1) * CAT_ICON_SIZE) * 4, canvas.px + (y * W + 24) * 4, CAT_ICON_SIZE * 4);
}
