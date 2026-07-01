/*
 * The Working Cat: platform-independent core.
 *
 * The core keeps the cat's state (what its paws, mouse and keyboard are doing),
 * animates it over time and renders it into a small RGBA picture. The macOS and
 * Windows apps only feed input events in and put the picture on the screen.
 */
#ifndef CAT_CORE_H
#define CAT_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Size of the rendered picture in "cat pixels". Apps scale it up (nearest). */
#define CAT_WIDTH 80
#define CAT_HEIGHT 60

/* Where the cat's face is on the picture, for cat_look_at(). */
#define CAT_FACE_X 40
#define CAT_FACE_Y 17

/* Size of the square head-only picture used for app icons. */
#define CAT_ICON_SIZE 32

/* Key rows on the cat's keyboard. */
#define CAT_ROW_TOP 0    /* F-keys, digits, Q..P */
#define CAT_ROW_HOME 1   /* A..L, Enter */
#define CAT_ROW_BOTTOM 2 /* Z..M, Shift */
#define CAT_ROW_SPACE 3  /* Space, Ctrl, Alt, Cmd, arrows */

#define CAT_BUTTON_LEFT 0
#define CAT_BUTTON_RIGHT 1
#define CAT_BUTTON_MIDDLE 2

typedef struct CatState CatState;

CatState *cat_create(uint32_t seed);
void cat_destroy(CatState *cat);

/*
 * A key went down or up.
 *   key_id: any id unique per physical key (auto-repeat of a held key is ignored);
 *   x:      horizontal position of the key on a full keyboard, 0 = left edge, 1 = right;
 *   row:    one of CAT_ROW_*.
 */
void cat_key(CatState *cat, int key_id, int down, float x, int row);

/* Cursor position on its screen, 0..1, (0, 0) = top-left corner. */
void cat_mouse_move(CatState *cat, float x, float y);

/* A mouse button (CAT_BUTTON_*) went down or up. */
void cat_mouse_button(CatState *cat, int button, int down);

/* Scroll by `notches` wheel steps (sign does not matter). */
void cat_scroll(CatState *cat, float notches);

/* Where the cursor is relative to the cat's face, in screen points (+y is down). */
void cat_look_at(CatState *cat, float dx, float dy);

/* Advance the animation by `dt` seconds. Returns 1 if the picture changed. */
int cat_tick(CatState *cat, double dt);

/* Render CAT_WIDTH x CAT_HEIGHT pixels, 4 bytes each: R, G, B, A (straight alpha). */
void cat_render(const CatState *cat, uint8_t *rgba);

/* Render the cat's head into CAT_ICON_SIZE x CAT_ICON_SIZE RGBA pixels. */
void cat_render_icon(uint8_t *rgba);

#ifdef __cplusplus
}
#endif

#endif /* CAT_CORE_H */
