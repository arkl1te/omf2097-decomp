/* Bulbs that a slam shakes out of the lamps in the Stadium. Not part of the original.
 *
 * Every lamp in the picture of a rack is one bulb. One that comes loose falls down in front of the wall, turning, and goes out on the way. It
 * breaks on the floor behind the robots, and its pieces jump and are gone after a while. Its place in the rack stays dark until the
 * fight is over.
 *
 * The robots are giants and the lamps far above them, so it takes a while: more than a second and a half. */
#include <math.h>

#include "glow.h"
#include "guest.h"
#include "stadium.h"

enum { WIDTH = 320, HEIGHT = 200, N = PARTICLE_SCALE, MOST = 48, BITS = 160 };

/* How it looks. Lengths are in the game's pixels, times in seconds. */
#define GRAVITY 105.0f
#define PIECES 22
#define SPARKS 9                                        /* where it breaks off */
#define GOES_OUT 1.7f                                   /* until a third of its light is left */
#define BOUNCES 0.35f                                   /* how much of its speed a piece keeps */
#define WALL_ENDS 181.0                                 /* the floor behind the robots, in rows */
#define ROBOTS_BEGIN 187.0

static struct bulb {
    enum { IN_PLACE, LOOSE, FALLS, GONE } state;
    int32_t side, left, top, right, bottom;
    float waits, x, y, speed_x, speed_y, floor, angle, turns, light;
} bulbs[MOST];
static int32_t count;
static uint8_t which[HEIGHT * WIDTH];                   /* 1 + the bulb a pixel belongs to */

/* A piece of glass, or a spark. */
static struct bit { bool there, spark; float x, y, speed_x, speed_y, floor, age, lasts; int32_t size; } bits[BITS];
static int32_t next_bit;

static bool shines(uint8_t color) { return color >= 212 && color <= 223; }

/* All bright pixels that touch are one. */
static void bulb_find(const uint8_t *picture, int32_t start, int32_t side) {
    enum { LEAST = 4 };
    int32_t waiting[64], n = 0;
    struct bulb *b = &bulbs[count];
    *b = (struct bulb){.side = side, .left = WIDTH, .top = HEIGHT, .light = 1};
    waiting[n++] = start, which[start] = (uint8_t)(count + 1);
    for (int32_t k = 0; k < n; k++) {
        int32_t i = waiting[k], x = i % WIDTH, y = i / WIDTH;
        if (x < b->left) b->left = x;
        if (x > b->right) b->right = x;
        if (y < b->top) b->top = y;
        if (y > b->bottom) b->bottom = y;
        for (int32_t j = 0; j < 4 && n < 64; j++) {
            int32_t to = i + (const int32_t[]){-1, 1, -WIDTH, WIDTH}[j];
            if (to >= 0 && to < HEIGHT * WIDTH && !which[to] && shines(picture[to])) which[to] = (uint8_t)(count + 1), waiting[n++] = to;
        }
    }
    if (n >= LEAST) count++;
    else for (int32_t k = 0; k < n; k++) which[waiting[k]] = 0;
}

/* `racks` has 1 + the side for each pixel of a rack. */
void bulbs_begin(const uint8_t *picture, const uint8_t *racks) {
    count = next_bit = 0;
    memset(which, 0, sizeof which);
    memset(bits, 0, sizeof bits);
    for (int32_t i = 0; i < HEIGHT * WIDTH && count < MOST; i++)
        if (racks[i] && !which[i] && shines(picture[i])) bulb_find(picture, i, racks[i] - 1);
}

bool bulb_gone(int32_t x, int32_t y) {
    int32_t i = which[y * WIDTH + x];
    return i && bulbs[i - 1].state >= FALLS;
}

/* Whether one is on its way down, or about to be. */
bool bulbs_falling(void) {
    for (int32_t i = 0; i < count; i++)
        if (bulbs[i].state == LOOSE || bulbs[i].state == FALLS) return true;
    return false;
}

/* One of them comes loose, a moment after the slam. */
void bulb_loosen(int32_t side) {
    int32_t left = 0;
    for (int32_t i = 0; i < count; i++) left += bulbs[i].side == side && bulbs[i].state == IN_PLACE;
    if (!left) return;
    int32_t chosen = (int32_t)stadium_between(0, left - 0.001);
    for (int32_t i = 0; i < count; i++) {
        if (bulbs[i].side != side || bulbs[i].state != IN_PLACE || chosen--) continue;
        bulbs[i].state = LOOSE;
        bulbs[i].waits = (float)stadium_between(0.05, 0.7);
        return;
    }
}

static void bit_start(float x, float y, float floor, bool spark) {
    struct bit *b = &bits[next_bit++ % BITS];
    float way = (float)stadium_between(0, 6.283), fast = (float)stadium_between(4, spark ? 26 : 34);
    *b = (struct bit){true, spark, x, y, cosf(way) * fast, spark ? sinf(way) * fast * 0.6f : -fabsf(sinf(way)) * fast * 1.3f, floor + (float)stadium_between(-2, 3), 0, 0, 1};
    b->lasts = (float)(spark ? stadium_between(0.2, 0.7) : stadium_between(1.2, 4));
    b->size = spark ? 1 : (int32_t)stadium_between(1, 3.99);
}

static void bulb_move(struct bulb *b, float seconds) {
    if (b->state == LOOSE && (b->waits -= seconds) <= 0) {
        b->state = FALLS;
        b->x = (float)(b->left + b->right + 1) / 2, b->y = (float)(b->top + b->bottom + 1) / 2 + lamps_bent(b->side, (float)b->left);
        b->speed_x = (float)stadium_between(-3, 7) * (b->side ? -1 : 1), b->speed_y = 0;
        b->floor = (float)stadium_between(WALL_ENDS + 1.5, ROBOTS_BEGIN);
        b->angle = (float)stadium_between(-0.4, 0.4), b->turns = (float)stadium_between(-4, 4);
        for (int32_t i = 0; i < SPARKS; i++) bit_start(b->x, b->y, b->floor, true);
    }
    if (b->state != FALLS) return;
    b->speed_y += GRAVITY * seconds;
    b->x += b->speed_x * seconds, b->y += b->speed_y * seconds;
    b->angle += b->turns * seconds;
    b->light *= expf(-seconds / GOES_OUT);
    if (b->y < b->floor) return;
    b->state = GONE;
    for (int32_t i = 0; i < PIECES; i++) bit_start(b->x, b->floor - 0.5f, b->floor, false);
}

void bulbs_move(float seconds) {
    for (int32_t i = 0; i < count; i++) bulb_move(&bulbs[i], seconds);
    for (int32_t i = 0; i < BITS; i++) {
        struct bit *b = &bits[i];
        if (!b->there) continue;
        b->speed_y += GRAVITY * seconds;
        b->x += b->speed_x * seconds, b->y += b->speed_y * seconds;
        if (b->y > b->floor && b->speed_y > 0) b->y = b->floor, b->speed_y *= -BOUNCES, b->speed_x *= 0.5f;
        if ((b->age += seconds) >= b->lasts) b->there = false;
    }
}

/* ---- their picture --------------------------------------------------------------------------------------------------- */

struct target { uint32_t *window; int32_t left, top; const uint8_t *covered; int32_t *first, *last; };

static void put(const struct target *t, int32_t u, int32_t v, struct rgb c, float opacity, float glow) {
    int32_t sx = u + t->left, sy = v + t->top;
    if (u < 0 || v < 0 || u >= WIDTH * N || v >= HEIGHT * N || sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) return;
    if (opacity <= 0 || (t->covered && t->covered[v / N * WIDTH + u / N])) return;
    uint32_t a = (uint32_t)(255 * fminf(1, opacity)), rest = 255 - a, *to = &t->window[sy * WIDTH * N + sx], p = *to;
    uint32_t r = (uint32_t)fminf(c.r, 255) * a / 255, g = (uint32_t)fminf(c.g, 255) * a / 255, b = (uint32_t)fminf(c.b, 255) * a / 255;
    *to = (r + (p & 0xFF) * rest / 255) | (g + (p >> 8 & 0xFF) * rest / 255) << 8 | (b + (p >> 16 & 0xFF) * rest / 255) << 16 | (a + (p >> 24) * rest / 255) << 24;
    glow_layer[sy * WIDTH * N + sx] = (uint8_t)glow;
    if (sy < *t->first) *t->first = sy;
    if (sy >= *t->last) *t->last = sy + 1;
}

/* The glass is an ellipse, with its dark socket at one end. */
static void bulb_draw(const struct target *t, const struct bulb *b, struct rgb lamp, struct rgb dark, float shines_by) {
    const float LONG = 2.3f, WIDE = 1.7f, REACH = 3.6f;
    float c = cosf(b->angle), s = sinf(b->angle);
    for (int32_t v = (int32_t)((b->y - REACH) * N); v <= (int32_t)((b->y + REACH) * N); v++)
        for (int32_t u = (int32_t)((b->x - REACH) * N); u <= (int32_t)((b->x + REACH) * N); u++) {
            float x = ((float)u + 0.5f) / N - b->x, y = ((float)v + 0.5f) / N - b->y, along = x * c + y * s, across = y * c - x * s;
            float away = along * along / (LONG * LONG) + across * across / (WIDE * WIDE);
            if (along < -1.4f && along > -3.1f && fabsf(across) < 0.9f) {
                put(t, u, v, (struct rgb){dark.r * 2.2f, dark.g * 2.2f, dark.b * 2.2f}, 1, 0);
            } else if (away < 1) {                      /* without its light it is grey glass that catches that of the others */
                float glass = away < 0.3f && y < 0 ? 0.95f : 0.55f, light = b->light + (1 - b->light) * glass;
                if (away > 0.7f) light *= 0.4f;         /* the rim, so that it stands out from the steel */
                put(t, u, v, (struct rgb){lamp.r * light, lamp.g * light * 0.98f, lamp.b * light * (0.85f + 0.15f * b->light)}, 1, away > 0.7f ? 0 : shines_by * b->light);
            }
        }
}

/* Draw them into the window, where the frame's corner is at (left, top) in steps of 1/N, but not where something is in front of the arena. */
void bulbs_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *covered, int32_t *first, int32_t *last) {
    enum { LAMP = 223, DARK = 210 };
    const struct target t = {window, left, top, covered, first, last};
    struct rgb lamp = stadium_color(LAMP), dark = stadium_color(DARK);
    float shines_by = glow_of_background()[LAMP];
    for (int32_t i = 0; i < count; i++)
        if (bulbs[i].state == FALLS) bulb_draw(&t, &bulbs[i], lamp, dark, shines_by);
    for (int32_t i = 0; i < BITS; i++) {
        const struct bit *b = &bits[i];
        if (!b->there) continue;
        float part = b->age / b->lasts, opacity = part < 0.6f ? 1 : (1 - part) / 0.4f;
        float glint = 0.6f + 0.4f * sinf(b->age * 23 + (float)i);          /* glass glitters while it turns */
        struct rgb c = b->spark ? (struct rgb){lamp.r, lamp.g * 0.78f, lamp.b * 0.35f} : (struct rgb){lamp.r * glint * 0.92f, lamp.g * glint * 0.97f, lamp.b * glint};
        int32_t u = (int32_t)floorf(b->x * N), v = (int32_t)floorf(b->y * N);
        for (int32_t y = 0; y < (b->size + 1) / 2; y++)
            for (int32_t x = 0; x < b->size; x++) put(&t, u + x, v - y, c, opacity, b->spark ? shines_by : 0);
    }
}
