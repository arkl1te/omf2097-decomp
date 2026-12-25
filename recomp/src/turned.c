/* A robot that hangs from the hands of another one, turned with them. Not part of the original.
 *
 * The game has only a few pictures of a robot that is thrown, and shows each for some ticks. For the ticks between them, one of them is turned
 * and moved (poses.c, jaguar.c). What comes out is a sprite that the game draws at the place of the original one. */
#include "guest.h"
#include "turned.h"
#include "votes.h"

/* Where something in a picture is from the thrower's place, and back. */
struct point view_place(const struct view *v, struct point p) {
    return (struct point){v->mirrored ? v->x - p.x : v->x + p.x, v->flipped ? v->y + 1 - p.y : v->y + p.y};
}
static struct point in_sprite(const struct view *v, struct point p) {
    return (struct point){v->mirrored ? v->x - p.x : p.x - v->x, v->flipped ? v->y + 1 - p.y : p.y - v->y};
}
static struct point rotated(struct point p, double degrees) {
    double c = cos(degrees * M_PI / 180), s = sin(degrees * M_PI / 180);
    return (struct point){p.x * c - p.y * s, p.x * s + p.y * c};
}

/* Where something of the robot's own picture is in the turned one. */
struct point turned_place(const struct turning *t, struct point p) {
    return in_sprite(&t->shown, plus(t->to, rotated(minus(view_place(&t->own, p), t->around), t->turn)));
}

enum { REACH = 160, SIZE = 2 * REACH, IN_X = 160, IN_Y = 130 /* the sprite's place in `colors` */, ROWS = 200 };

void turned_make(const struct turning *t, gptr sprite, gptr result) {
    static uint8_t colors[ROWS][SCREEN_PITCH], made[SIZE][SIZE];
    sprite_to_pixels(sprite, IN_X, IN_Y, colors);

    /* the box that it covers then */
    double left = I16(sprite + SPRITE_X), top = I16(sprite + SPRITE_Y), right = left + I16(sprite + SPRITE_WIDTH), bottom = top + I16(sprite + SPRITE_HEIGHT);
    int32_t x0 = REACH, y0 = REACH, x1 = -REACH, y1 = -REACH;
    for (int32_t i = 0; i < 4; i++) {
        struct point p = turned_place(t, (struct point){i & 1 ? right : left, i & 2 ? bottom : top});
        x0 = (int32_t)fmax(-REACH, fmin(x0, floor(p.x))), x1 = (int32_t)fmin(REACH, fmax(x1, ceil(p.x)));
        y0 = (int32_t)fmax(-REACH, fmin(y0, floor(p.y))), y1 = (int32_t)fmin(REACH, fmax(y1, ceil(p.y)));
    }
    if (x1 <= x0 || y1 <= y0) return;
    memset(made, 0, sizeof made);
    for (int32_t y = y0; y < y1; y++)
        for (int32_t x = x0; x < x1; x++) {
            struct votes votes = {0};
            for (int32_t i = 0; i < FINE * FINE; i++) {
                struct point p = view_place(&t->shown, (struct point){x + (i % FINE + 0.5) / FINE, y + (i / FINE + 0.5) / FINE});
                p = in_sprite(&t->own, plus(t->around, rotated(minus(p, t->to), -t->turn)));
                int32_t u = (int32_t)floor(p.x) + IN_X, v = (int32_t)floor(p.y) + IN_Y;
                if (u >= 0 && v >= 0 && u < SCREEN_PITCH && v < ROWS && colors[v][u]) vote(&votes, colors[v][u]);
            }
            made[y - y0][x - x0] = votes_color(&votes);
        }
    sprite_from_pixels(result, made[0], SIZE, x0, y0, x1 - x0, y1 - y0);
}

/* The middle of all that a sprite shows. */
struct point sprite_middle(gptr sprite) {
    static uint8_t colors[ROWS][SCREEN_PITCH];
    struct point sum = {0, 0};
    int32_t count = 0;
    sprite_to_pixels(sprite, IN_X, IN_Y, colors);
    for (int32_t y = 0; y < ROWS; y++)
        for (int32_t x = 0; x < SCREEN_PITCH; x++)
            if (colors[y][x]) sum = plus(sum, (struct point){x - IN_X + 0.5, y - IN_Y + 0.5}), count++;
    return times(sum, 1.0 / (count ? count : 1));
}

/* How far down the turned picture goes, from the thrower's place. */
double turned_bottom(const struct turning *t, gptr sprite) {
    static uint8_t colors[ROWS][SCREEN_PITCH];
    double bottom = -1e9;
    sprite_to_pixels(sprite, IN_X, IN_Y, colors);
    for (int32_t y = 0; y < ROWS; y++)
        for (int32_t x = 0; x < SCREEN_PITCH; x++)
            if (colors[y][x]) bottom = fmax(bottom, view_place(&t->shown, turned_place(t, (struct point){x - IN_X + 0.5, y - IN_Y + 0.5})).y);
    return bottom;
}
