/* What electric.c and fire.c, which draw what painted.c has taken out of the pictures, share with it. */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "painted.h"
#include "points.h"

enum { PA_WIDTH = 320, PA_HEIGHT = 200, PA_ALL = PA_WIDTH * PA_HEIGHT };

/* What is painted in a sprite. */
enum painted { NOT_PAINTED, ELECTRICITY, FIRE, PAINTED_KINDS };
struct look {
    uint32_t sprite, data;
    int32_t width, height;
    enum painted kind;
    int16_t *below;                     /* for each pixel, what is seen without it: a colour, KEEP or NOTHING */
    void *own;                          /* what electric.c or fire.c has found out about it */
};

/* The sprite that is being looked at, with an empty edge around it: its colours, -1 = nothing there, and which are painted. */
enum { ACROSS = PA_WIDTH + 2, DOWN = PA_HEIGHT + 2 };
extern int16_t picture[DOWN * ACROSS];
extern uint8_t painted[DOWN * ACROSS];
static inline int32_t place(int32_t x, int32_t y) { return (y + 1) * ACROSS + x + 1; }
static inline struct point point_of(int32_t i) { return (struct point){i % ACROSS - 0.5, i / ACROSS - 0.5}; }   /* the middle of the pixel */
static inline bool is_unpainted(int32_t i) { return picture[i] >= 0 && !painted[i]; }

/* One of them in a frame. */
struct thing {
    uint32_t thing;
    const struct look *look;
    double x, y;                        /* the corner of its picture on the screen */
    bool mirrored, flipped;
    bool outside;                       /* a part of the arena, behind the robots, and behind the fence of the Power Plant */
    float opacity;
    int32_t x0, y0, x1, y1;             /* what is known of the frame around it: */
    uint8_t *after;                     /* how it was after this was drawn, */
    uint8_t *covered;                   /* and what has been drawn over it */
};
static inline struct point on_screen(const struct thing *t, struct point p) {
    return (struct point){t->mirrored ? t->x - p.x : t->x + p.x, t->flipped ? t->y - p.y : t->y + p.y};
}

/* What each of them does: find it in `picture`, mark it in `painted` and say what it is; draw it; move what flies off it by a frame,
   with the things that are there now; and draw that. */
enum layer { OUTSIDE /* parts of the arena, behind the fence of the Power Plant */, BEHIND /* the robots */, IN_FRONT };
struct painter {
    void *(*make)(uint32_t sprite, uint32_t thing, const struct look *look);
    void (*forget)(void *own);
    void (*clear)(void);
    void (*draw)(const struct thing *t, double time);
    void (*step)(const struct thing *things, int count);
    bool (*loose)(void);
    void (*loose_draw)(enum layer layer, float part);
    void (*colors)(void);
    bool (*color_of)(float light, uint32_t *color, uint8_t *glow);
};
extern const struct painter electricity, fire;

/* The light in each pixel of the frame, while something is drawn, and where there is any. */
extern float lights[PA_HEIGHT][PA_WIDTH];
struct lit { int32_t x0, y0, x1, y1; };
extern struct lit lit;
static inline void lit_add(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    if (x0 < lit.x0) lit.x0 = x0;
    if (y0 < lit.y0) lit.y0 = y0;
    if (x1 > lit.x1) lit.x1 = x1;
    if (y1 > lit.y1) lit.y1 = y1;
}

bool painted_choice_shown(void);        /* the things are those on the screen for choosing */

/* Numbers at random. The game's own ones must not be used. */
static inline uint32_t scramble(uint32_t a, uint32_t b) {
    uint32_t n = a * 0x9E3779B9u ^ (b + 0x7F4A7C15u) * 0x85EBCA6Bu;
    n = (n ^ n >> 15) * 0x2C1B3C6Du;
    n = (n ^ n >> 12) * 0x297A2D39u;
    return n ^ n >> 15;
}
static inline double chance(uint32_t *seed) { return (*seed = scramble(*seed, 1)) / 4294967296.0; }     /* 0..1 */
static inline double either(uint32_t *seed) { return 2 * chance(seed) - 1; }                            /* -1..1 */
