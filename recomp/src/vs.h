/* Shared by the screens before and after a fight: vs.c, shop.c and newsroom.c. */
#pragma once
#include "har.h"

/* In VS.BK, for both players' robots and for the mechanic: what its buttons are, and its animations. */
enum { VS_MECHANIC = 2, VS_ARENAS = 3, VS_PILOTS = 4, VS_ROBOTS = 5, VS_DAMAGE = 9 };
enum { VS_WELDER = 7, VS_SCIENTIST = 8, VS_GANTRY = 11 };
enum { MIRRORED = 1 };                                  /* in g_draw_flags */

#define VS_CALLBACK 0x1E5D8u                            /* vs_screen_draw, to draw what is behind a box */
#define NEWS_CALLBACK 0x1E5E8u                          /* news_frame_draw, the same */

/* What there is on this screen besides Escape: whether it is over, and whether to copy it whole to the display. */
struct vs_wait {
    uint32_t start;                                     /* get_ticks() at the start */
    bool done, present;
};
void vs_start(struct vs_wait *w);                       /* show the screen, with its workers */
void vs_next_frame(struct vs_wait *w);
int32_t vs_demo_key(struct vs_wait *w, int32_t key);    /* a demo goes on by itself */
void vs_change_arena(struct vs_wait *w, int step);
bool vs_handle_key(struct vs_wait *w, int32_t key);     /* true: a button was pressed */

int32_t walkway_y(int32_t number);
void vs_add_gantry(uint32_t layer, bool right);
int32_t vs_add_worker(uint32_t kind, int32_t x, int32_t y, uint32_t layer, bool right);
void vs_load(int32_t line, gptr file, gptr name);
void robot_picture_draw(gptr pilot, uint32_t draw_flags);

bool goes_on(int32_t key);                              /* a button, Space or Enter */
