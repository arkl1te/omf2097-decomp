/* What comes off the hidden opponents Fire and Ice: see elements.c. Not part of the original.
 *
 * Flames rise from Fire, and lag behind it as it moves; above them the air shimmers and turns into thin smoke. From Ice cold mist sinks to
 * the floor and creeps along it. Both are the same: a density on a grid, which comes from the pixels of the figure, is carried along by a
 * stream and dissolves. For what is seen, noise that moves with it eats into its thin parts, which gives flames their tongues.
 *
 * Embers fly up from Fire, and frost sparkles as it falls from Ice. When one of them is hit, many burst out of it at once.
 *
 * It goes on with the time of the fight, so it is slower in slow motion and stands still in a pause. It has random numbers of its own, as
 * those of the game decide the fight, in recordings and network games, too. */
#include <math.h>

#include "elements.h"
#include "glow.h"
#include "guest.h"
#include "newsphoto.h"
#include "particles.h"
#include "pearl.h"
#include "runtime.h"

enum { WIDTH = EL_WIDTH, HEIGHT = EL_HEIGHT, N = PARTICLE_SCALE, FLOOR = 190 };
enum { FINE = 2 /* cells for a pixel */, ACROSS = WIDTH * FINE, DOWN = HEIGHT * FINE, STEP = N / FINE };
enum { SOURCES = 8, MOTES = 320 };

/* Fire. Speeds are in pixels per second. */
#define RISES 48.0f                     /* the coolest flames; the hottest rise faster by HOTTER */
#define HOTTER 52.0f
#define SWAYS 30.0f
#define COOLS 2.1f                      /* in a second, of 1 */
#define EATEN 0.80f                     /* by noise */
#define IN_FRONT 0.10f                  /* how much of them is seen in front of the robot itself */
#define SMOKE 0.30f
#define SHIMMER 1.3f                    /* pixels */
#define EMBERS 75.0f                    /* in a second */
/* Ice */
#define SINKS 17.0f
#define CREEPS 20.0f                    /* along the floor */
#define DISSOLVES 0.42f
#define MIST 0.62f                      /* how thick it is */
#define FROST 30.0f                     /* flakes in a second */

struct grid { float dense[ACROSS * DOWN], thin[ACROSS * DOWN]; };       /* thin: the hot air and smoke of a fire */
static struct grid grids[2], *now = &grids[0], *next = &grids[1];
static float shape[ACROSS * DOWN];      /* what is left of it by the noise */
static uint8_t inside[ACROSS * DOWN];   /* the robot itself */
static struct box { int32_t left, top, right, bottom; } filled;         /* the cells that aren't empty */
static struct { const struct figure *f; float x, y; } sources[SOURCES];
static int source_count;

struct mote { float x, y, speed_x, speed_y, age, life, size, phase; bool heavy; };
static struct mote motes[MOTES];
static float last_time, waiting /* parts of a mote */, middle_x, middle_y, went_x;
static bool was_hurt, stands;
static uint32_t seed = 0x2097;

/* ---- chance ------------------------------------------------------------------------------------------------------ */

static float chance(void) {
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    return (float)(seed & 0xFFFFFF) / 0x1000000;
}
static float between(float from, float to) { return from + (to - from) * chance(); }

/* Smooth noise, 0..1, with a hill or a hole about every 1 in both directions. */
float vapor_noise(float x, float y) {
    enum { SIZE = 64 };
    static float table[SIZE][SIZE];
    static bool made;
    if (!made) {
        uint32_t n = 0x1994;
        for (int i = 0; i < SIZE * SIZE; i++) n ^= n << 13, n ^= n >> 17, n ^= n << 5, table[i / SIZE][i % SIZE] = (float)(n & 0xFFFF) / 0xFFFF;
        made = true;
    }
    int32_t c = (int32_t)(x + 4096) - 4096, r = (int32_t)(y + 4096) - 4096;             /* rounded down, much faster than floorf */
    float u = x - (float)c, v = y - (float)r;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    const float *a = table[r & (SIZE - 1)], *b = table[(r + 1) & (SIZE - 1)];
    float above = a[c & (SIZE - 1)] * (1 - u) + a[(c + 1) & (SIZE - 1)] * u, below = b[c & (SIZE - 1)] * (1 - u) + b[(c + 1) & (SIZE - 1)] * u;
    return above * (1 - v) + below * v;
}

/* ---- the stream --------------------------------------------------------------------------------------------------- */

void vapor_clear(void) {
    memset(grids, 0, sizeof grids);
    memset(motes, 0, sizeof motes);
    filled = (struct box){0, 0, 0, 0};
    source_count = 0;
    last_time = waiting = went_x = 0;
    was_hurt = stands = false;
}

void vapor_from(const struct figure *f, float x, float y) {
    if (source_count == SOURCES) return;
    sources[source_count].f = f;
    sources[source_count].x = x;
    sources[source_count++].y = y;
}

static float smooth(float v) { return v <= 0 ? 0 : v >= 1 ? 1 : v * v * (3 - 2 * v); }

/* Where the stream goes at a place of the frame. */
static void stream(enum element of, float x, float y, float dense, float time, float *speed_x, float *speed_y) {
    if (of == OF_FIRE) {
        *speed_x = SWAYS * (2 * vapor_noise(x * 0.075f, y * 0.06f + time * 2.2f) - 1);
        *speed_y = -RISES - HOTTER * dense;
    } else {
        float low = smooth((y - (FLOOR - 26)) / 26);    /* there it can't sink any further */
        float side = (x - middle_x) / 40;
        side = side < -1 ? -1 : side > 1 ? 1 : side;
        *speed_x = 9 * (2 * vapor_noise(x * 0.05f, y * 0.05f + time * 0.5f) - 1) + CREEPS * side * low;
        *speed_y = SINKS * (1 - low) + 5 * (2 * vapor_noise(x * 0.06f + 20, y * 0.05f + time * 0.4f) - 1);
    }
}

static float cell(const float *values, float x, float y) {
    int32_t u = (int32_t)x, v = (int32_t)y;
    if (x < 0 || y < 0 || u >= ACROSS - 1 || v >= DOWN - 1) return 0;
    const float *a = values + v * ACROSS + u;
    float part_x = x - (float)u, part_y = y - (float)v;
    return (a[0] * (1 - part_x) + a[1] * part_x) * (1 - part_y) + (a[ACROSS] * (1 - part_x) + a[ACROSS + 1] * part_x) * part_y;
}

static void flow(enum element of, float time, float passed) {
    enum { REACH = 12 };                                /* cells that it can get farther at once */
    struct box to = {filled.left - REACH, filled.top - REACH, filled.right + REACH, filled.bottom + REACH}, left = {ACROSS, DOWN, 0, 0};
    if (filled.left >= filled.right) return;
    to.left = to.left < 0 ? 0 : to.left, to.top = to.top < 0 ? 0 : to.top;
    to.right = to.right > ACROSS ? ACROSS : to.right, to.bottom = to.bottom > DOWN ? DOWN : to.bottom;
    memset(next, 0, sizeof *next);                      /* what is outside of the box has to be empty */
    float thins = expf(-passed * 2.0f), speed_x = 0, speed_y = 0;
    for (int32_t v = to.top; v < to.bottom; v++)
        for (int32_t u = to.left; u < to.right; u++) {
            int32_t i = v * ACROSS + u;
            float x = (float)u / FINE, y = (float)v / FINE;
            if (u % 4 == 0 || u == to.left) stream(of, x, y, now->dense[i], time, &speed_x, &speed_y);       /* it changes little from cell to cell */
            float from_x = (float)u - speed_x * passed * FINE, from_y = (float)v - speed_y * passed * FINE;
            float dense = cell(now->dense, from_x, from_y), thin = 0;
            if (of == OF_FIRE) {
                if (dense > 0) dense -= passed * COOLS * (0.5f + vapor_noise(x * 0.11f + 9, y * 0.09f + time * 1.5f));
                thin = cell(now->thin, from_x, from_y) * thins + dense * passed * 1.7f;
                if (thin > 1) thin = 1;
            } else {
                dense -= dense * passed * DISSOLVES + passed * 0.03f;
                if (dense < 0.01f) dense = 0;           /* it can't be seen any more */
            }
            if (dense < 0) dense = 0;
            if (thin < 0.05f) thin = 0;
            next->dense[i] = dense;
            next->thin[i] = thin;
            if (dense <= 0 && thin <= 0) continue;
            if (u < left.left) left.left = u;
            if (u >= left.right) left.right = u + 1;
            if (v < left.top) left.top = v;
            if (v >= left.bottom) left.bottom = v + 1;
        }
    struct grid *g = now;
    now = next;
    next = g;
    filled = left.left < left.right ? left : (struct box){0, 0, 0, 0};
}

/* What the figures give off. */
static void feed(enum element of, float time, float passed) {
    memset(inside, 0, sizeof inside);
    for (int k = 0; k < source_count; k++) {
        const struct figure *f = sources[k].f;
        int32_t dx = (int32_t)lroundf(sources[k].x * FINE), dy = (int32_t)lroundf(sources[k].y * FINE);
        for (int32_t v = f->top * FINE; v < f->bottom * FINE; v++)
            for (int32_t u = f->left * FINE; u < f->right * FINE; u++) {
                int32_t x = u + dx, y = v + dy;
                if (!f->own[v / FINE * WIDTH + u / FINE] || x < 0 || y < 0 || x >= ACROSS || y >= DOWN) continue;
                int32_t i = y * ACROSS + x;
                inside[i] = 1;
                float noise = vapor_noise((float)x * 0.07f + 3, (float)y * 0.07f + time * (of == OF_FIRE ? 3.0f : 0.6f));
                if (of == OF_FIRE) now->dense[i] = fmaxf(now->dense[i], 0.35f + 0.75f * noise);
                else now->dense[i] = fminf(1, now->dense[i] + passed * 2.4f * fmaxf(0, noise - 0.35f));
            }
        struct box b = {f->left * FINE + dx, f->top * FINE + dy, f->right * FINE + dx, f->bottom * FINE + dy};
        b.left = b.left < 0 ? 0 : b.left, b.top = b.top < 0 ? 0 : b.top, b.right = b.right > ACROSS ? ACROSS : b.right, b.bottom = b.bottom > DOWN ? DOWN : b.bottom;
        if (b.left >= b.right || b.top >= b.bottom) continue;
        if (filled.left >= filled.right) filled = b;
        filled.left = b.left < filled.left ? b.left : filled.left, filled.top = b.top < filled.top ? b.top : filled.top;
        filled.right = b.right > filled.right ? b.right : filled.right, filled.bottom = b.bottom > filled.bottom ? b.bottom : filled.bottom;
    }
}

/* ---- embers and frost ---------------------------------------------------------------------------------------------- */

/* One from any place of a figure; when that is hit they burst out of it. */
static void mote_start(enum element of, bool bursts) {
    if (!source_count) return;
    int k = (int)(chance() * (float)source_count), at = -1;
    const struct figure *f = sources[k].f;
    struct mote *m = motes;
    while (m < motes + MOTES && m->life > 0) m++;
    if (m == motes + MOTES) return;
    for (int tries = 0; tries < 24 && at < 0; tries++) {
        int32_t x = (int32_t)between((float)f->left, (float)f->right), y = (int32_t)between((float)f->top, (float)f->bottom);
        if (f->own[y * WIDTH + x]) at = y * WIDTH + x;
    }
    if (at < 0) return;
    *m = (struct mote){.x = (float)(at % WIDTH) + sources[k].x + chance(), .y = (float)(at / WIDTH) + sources[k].y + chance(), .size = between(1.8f, 4.6f), .phase = chance() * 6.28f};
    if (of == OF_FIRE) m->speed_x = 0.35f * went_x + between(-14, 14), m->speed_y = between(-55, -15), m->life = between(0.5f, 1.7f);
    else m->speed_x = 0.25f * went_x + between(-7, 7), m->speed_y = between(-4, 10), m->life = between(0.9f, 2.6f);
    if (!bursts) return;
    float way = chance() * 6.2831853f, fast = between(30, 150);
    m->speed_x += cosf(way) * fast, m->speed_y += sinf(way) * fast - 25;
    m->life = between(0.35f, 1.1f);
    m->size += 0.8f;
    m->heavy = of == OF_ICE;
}

static void motes_move(enum element of, float time, float passed) {
    for (struct mote *m = motes; m < motes + MOTES; m++) {
        if (m->life <= 0) continue;
        m->age += passed;
        if (m->age >= m->life) {
            m->life = 0;
            continue;
        }
        float slows = 1 - expf(-passed * (of == OF_FIRE ? 2.2f : m->heavy ? 0.8f : 1.6f)), sway = 2 * vapor_noise(m->x * 0.06f + m->phase, m->y * 0.06f + time * 1.7f) - 1;
        float to_x = sway * (of == OF_FIRE ? 45 : 14), to_y = of == OF_FIRE ? -62 : m->heavy ? 170 : 15;
        m->speed_x += (to_x - m->speed_x) * slows, m->speed_y += (to_y - m->speed_y) * slows;
        m->x += m->speed_x * passed, m->y += m->speed_y * passed;
        if (of == OF_ICE && m->y > FLOOR + 4) m->y = FLOOR + 4, m->speed_x = m->speed_y = 0;
    }
}

/* Go on to this moment. */
void vapor_move(enum element of, float time, bool hurt) {
    enum { BURST = 55 };
    float passed = time - last_time;
    if (passed < 0 || passed > 1) passed = 0;           /* another round, or the first frame */
    if (passed > 0.05f) passed = 0.05f;
    last_time = time;
    if (source_count) {                                 /* the robot is the last one, as it is in front of what it sends out */
        const struct figure *f = sources[source_count - 1].f;
        for (int k = 0; k < source_count; k++)
            if (sources[k].f->thing == GLIDE_ROBOT + 1) f = sources[k].f;
        float x = (float)(f->left + f->right) / 2;
        if (passed > 0 && stands) went_x += ((x - middle_x) / passed - went_x) * 0.2f;
        went_x = went_x < -150 ? -150 : went_x > 150 ? 150 : went_x;
        middle_x = x, middle_y = (float)f->bottom;
    }
    stands = source_count > 0;
    if (passed > 0) flow(of, time, passed);
    feed(of, time, passed);
    motes_move(of, time, passed);
    for (waiting += passed * (of == OF_FIRE ? EMBERS : FROST); waiting >= 1; waiting--) mote_start(of, false);
    for (int i = 0; i < BURST && hurt && !was_hurt; i++) mote_start(of, true);
    was_hurt = hurt;
    source_count = 0;

    float noise_from = 0, noise_to = 0;
    int32_t noise_at = -100, noise_row = -1;
    for (int32_t v = filled.top > 0 ? filled.top - 1 : 0; v <= filled.bottom && v < DOWN; v++)          /* and one cell around it */
        for (int32_t u = filled.left > 0 ? filled.left - 1 : 0; u <= filled.right && u < ACROSS; u++) {
            int32_t i = v * ACROSS + u;
            float x = (float)u / FINE, y = (float)v / FINE, dense = now->dense[i];
            if (dense <= 0) shape[i] = 0;
            else if (of == OF_FIRE) shape[i] = fmaxf(0, dense * 1.3f - EATEN * (0.65f * vapor_noise(x * 0.15f, y * 0.075f + time * 4.5f) + 0.35f * vapor_noise(x * 0.34f + 40, y * 0.17f + time * 9)));
            else {                                      /* its noise is so wide that it hardly bends within a few cells */
                enum { APART = 4 };
                int32_t from = u & ~(APART - 1);
                if (from != noise_at || v != noise_row) {
                    noise_from = from == noise_at + APART && v == noise_row ? noise_to : vapor_noise((float)from / FINE * 0.06f, y * 0.09f - time * 0.5f);
                    noise_to = vapor_noise((float)(from + APART) / FINE * 0.06f, y * 0.09f - time * 0.5f);
                    noise_at = from, noise_row = v;
                }
                shape[i] = dense * (0.25f + 0.75f * smooth(1.6f * (noise_from + (noise_to - noise_from) * (float)(u - from) / APART) - 0.3f));
            }
        }
}

/* ---- the window ------------------------------------------------------------------------------------------------------ */

static struct target { uint32_t *window; int32_t left, top; const uint8_t *over; int32_t *first, *last; } target;
static struct ice_color lamp;           /* what is left of white as the screen fades */

/* The place in the window of a step of the frame, or -1 if it isn't seen. */
static int32_t place_of(int32_t u, int32_t v) {
    int32_t x = u + target.left, y = v + target.top;
    if (u < 0 || v < 0 || u >= WIDTH * N || v >= HEIGHT * N || x < 0 || y < 0 || x >= WIDTH * N || y >= HEIGHT * N) return -1;
    if (target.over && target.over[v / N * WIDTH + u / N]) return -1;
    if (y < *target.first) *target.first = y;
    if (y >= *target.last) *target.last = y + 1;
    return y * WIDTH * N + x;
}

/* Add a light there, which hides as much of what is below as `hides` says, 0..1. */
static void add(int32_t at, struct ice_color c, float strength, float hides, float glow) {
    uint32_t t = target.window[at], keeps = (uint32_t)(255 * (1 - hides)), out = 0;
    const float own[3] = {c.r * lamp.r, c.g * lamp.g, c.b * lamp.b};
    for (int k = 0; k < 3; k++) {
        uint32_t sum = (t >> 8 * k & 0xFF) * keeps / 255 + (uint32_t)(own[k] * strength * 255);
        out |= (sum > 255 ? 255 : sum) << 8 * k;
    }
    target.window[at] = out | (255 - keeps + (t >> 24) * keeps / 255) << 24;
    if (glow > glow_layer[at]) glow_layer[at] = (uint8_t)glow;
}

/* The air above the flames bends what is seen through it. */
static void shimmer_draw(const uint8_t *frame) {
    enum { NAMES = 40 /* rows at the top, which stay as they are */ };
    static uint32_t still[WIDTH * N * HEIGHT * N], colors[256];
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        colors[i] = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16;
    }
    int32_t from = target.top + filled.top * STEP - 8 * N, until = target.top + filled.bottom * STEP + 8 * N;
    from = from < 0 ? 0 : from, until = until > HEIGHT * N ? HEIGHT * N : until;
    if (from >= until) return;
    memcpy(still + from * WIDTH * N, target.window + from * WIDTH * N, (size_t)(until - from) * WIDTH * N * sizeof *still);
    for (int32_t v = filled.top > NAMES * FINE ? filled.top : NAMES * FINE; v < filled.bottom; v++)
        for (int32_t u = filled.left; u < filled.right; u++) {
            float thin = now->thin[v * ACROSS + u];
            if (thin <= 0 || inside[v * ACROSS + u]) continue;
            float strong = SHIMMER * N * 2 * fminf(1, 2.5f * thin);
            int32_t dx = (int32_t)(strong * (vapor_noise((float)u * 0.10f, (float)v * 0.13f + last_time * 6) - 0.5f) + 64.5f) - 64;
            int32_t dy = (int32_t)(strong * 0.6f * (vapor_noise((float)u * 0.10f + 17, (float)v * 0.13f + last_time * 6) - 0.5f) + 64.5f) - 64;
            if (!dx && !dy) continue;
            for (int32_t k = 0; k < STEP * STEP; k++) {
                int32_t x = u * STEP + k % STEP, y = v * STEP + k / STEP, to = place_of(x, y), sx = x + dx, sy = y + dy;
                if (to < 0 || sx < 0 || sy < NAMES * N || sx >= WIDTH * N || sy >= HEIGHT * N || place_of(sx, sy) < 0) continue;
                uint32_t t = still[place_of(sx, sy)], rest = 255 - (t >> 24), c = frame ? colors[frame[sy / N * WIDTH + sx / N]] : 0, out = 0xFF000000u;
                for (int j = 0; j < 24; j += 8) out |= ((t >> j & 0xFF) + (c >> j & 0xFF) * rest / 255) << j;
                target.window[to] = out;
            }
        }
}

/* The light of the flames on the floor below. */
static void floor_light_draw(void) {
    enum { WIDE = 52, HIGH = 11 };
    float above = (FLOOR - middle_y) / 90, strength = 0.42f * (1 - smooth(above)) * (0.7f + 0.6f * vapor_noise(last_time * 7, 3));
    if (!stands || strength <= 0) return;
    for (int32_t v = -HIGH * N; v < HIGH * N; v++)
        for (int32_t u = -WIDE * N; u < WIDE * N; u++) {
            float x = (float)u / (WIDE * N), y = (float)v / (HIGH * N), part = 1 - x * x - y * y;
            int32_t cx = (int32_t)(middle_x * N) + u, cy = FLOOR * N + v, at;
            if (part <= 0 || cx < 0 || cy < 0 || cx >= WIDTH * N || cy >= HEIGHT * N || inside[cy / STEP * ACROSS + cx / STEP] || (at = place_of(cx, cy)) < 0) continue;
            add(at, (struct ice_color){0.95f, 0.34f, 0.04f}, strength * part * part, 0, 0);
        }
}

/* What a place looks like by how much is there: a colour multiplied by its opacity, and how much it keeps of what is below. */
struct look { uint32_t r, g, b, keeps; uint8_t glow; bool nothing; };
enum { LOOKS = 256 };
#define FULL 1.4f                       /* the most that there is */

/* The colour of what comes off a robot, which belongs to that in the photo for the news. */
static struct ice_color own_color(struct ice_color c) {
    enum { OF_ROBOT = 49 };
    if (!news_photo_finds_robots) return c;
    uint8_t r, g, b;
    vga_palette_get(OF_ROBOT, &r, &g, &b);
    return (struct ice_color){r / 63.0f, g / 63.0f, b / 63.0f};
}

static struct look look_of(struct ice_color c, float strength, float hides, float glow) {
    return (struct look){(uint32_t)(c.r * lamp.r * strength * 255), (uint32_t)(c.g * lamp.g * strength * 255), (uint32_t)(c.b * lamp.b * strength * 255), (uint32_t)(256 * (1 - hides)), (uint8_t)glow, hides < 0.004f};
}

static inline uint32_t blend(uint32_t t, const struct look *l) {
    uint32_t r = ((t & 0xFF) * l->keeps >> 8) + l->r, g = ((t >> 8 & 0xFF) * l->keeps >> 8) + l->g, b = ((t >> 16 & 0xFF) * l->keeps >> 8) + l->b;
    uint32_t a = 255 - ((255 - (t >> 24)) * l->keeps >> 8);
    return (r > 255 ? 255 : r) | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b) << 16 | a << 24;
}

static void clouds_draw(enum element of) {
    const struct ice_color MIST_COLOR = {0.80f, 0.93f, 1}, SMOKE_COLOR = {0.10f, 0.07f, 0.07f};
    struct look looks[2][LOOKS], smoke[LOOKS];          /* [1]: in front of the robot itself */
    static float row[ACROSS + 1];
    for (int i = 0; i < LOOKS; i++) {
        float s = FULL * (float)i / (LOOKS - 1), flame = smooth(s * 3.6f), dark = SMOKE * fminf(1, 1.6f * (float)i / (LOOKS - 1));
        for (int front = 0; front < 2; front++) {
            float strength = of == OF_FIRE ? flame * (front ? IN_FRONT : 1) : MIST * fminf(1, s) * (front ? 0.45f : 1);
            if (of == OF_FIRE) looks[front][i] = look_of(own_color(fire_color(fminf(1, 0.30f + 0.66f * s))), strength, 0.92f * strength, 26 * strength * fminf(1, s * 1.5f));
            else looks[front][i] = look_of(own_color(MIST_COLOR), strength, strength, 0);
        }
        smoke[i] = look_of(SMOKE_COLOR, dark, dark, 0);
    }
    for (int32_t v = filled.top * STEP; v < filled.bottom * STEP; v++) {
        /* between the middles of the cells, first down and then across */
        float y = ((float)v + 0.5f) / STEP - 0.5f;
        int32_t cells = v / STEP * ACROSS, above = y < 0 ? 0 : (int32_t)y, below = above < DOWN - 1 ? above + 1 : above;
        float part = y < 0 ? 0 : y - (float)above;
        for (int32_t u = filled.left > 0 ? filled.left - 1 : 0; u <= filled.right && u < ACROSS; u++) row[u] = shape[above * ACROSS + u] * (1 - part) + shape[below * ACROSS + u] * part;
        for (int32_t u = filled.left; u < filled.right; u++) {
            float here = row[u], left = u > 0 ? row[u - 1] : here, right = u < ACROSS - 1 ? row[u + 1] : here, thin = now->thin[cells + u];
            if (here + left + right <= 0 && thin <= 0) continue;
            for (int32_t k = 0; k < STEP; k++) {
                float off = ((float)k + 0.5f) / STEP - 0.5f, s = off < 0 ? here * (1 + off) - left * off : here * (1 - off) + right * off;
                const struct look *l = &looks[inside[cells + u]][s >= FULL ? LOOKS - 1 : (int)(s * ((LOOKS - 1) / FULL))];
                if (l->nothing && thin <= 0) continue;
                int32_t at = place_of(u * STEP + k, v);
                if (at < 0) continue;
                uint32_t t = target.window[at];
                if (thin > 0 && !inside[cells + u]) t = blend(t, &smoke[(int)(thin * (LOOKS - 1))]);
                target.window[at] = blend(t, l);
                if (l->glow > glow_layer[at]) glow_layer[at] = l->glow;
            }
        }
    }
}

/* A square of about `size` steps. */
static void dot(float x, float y, float size, struct ice_color c, float strength, float glow) {
    int32_t across = (int32_t)lroundf(size), left = (int32_t)lroundf(x * N - size / 2), top = (int32_t)lroundf(y * N - size / 2);
    if (across < 1) across = 1;
    for (int32_t k = 0; k < across * across; k++) {
        int32_t at = place_of(left + k % across, top + k / across);
        if (at >= 0) add(at, own_color(c), strength, 0.6f * strength, glow);
    }
}

static void motes_draw(enum element of) {
    enum { TAIL = 5 };
    for (const struct mote *m = motes; m < motes + MOTES; m++) {
        if (m->life <= 0) continue;
        float part = m->age / m->life, fades = fminf(1, 3 * (1 - part));
        if (of == OF_FIRE) {
            float flickers = 0.75f + 0.25f * sinf(m->phase + m->age * 31);
            for (int k = TAIL - 1; k >= 0; k--) {       /* it is drawn out by its speed */
                float back = 0.012f * (float)k, left = 1 - (float)k / TAIL;
                dot(m->x - m->speed_x * back, m->y - m->speed_y * back, m->size * (1 - 0.5f * part) * (0.5f + 0.5f * left), fire_color((1 - 0.6f * part) * (0.55f + 0.45f * left)),
                    fades * flickers * left, 60 * fades * left);
            }
            continue;
        }
        float turns = sinf(m->phase + m->age * (m->heavy ? 14 : 5)), sparkles = turns * turns * turns * turns;
        const struct ice_color PALE = {0.66f, 0.88f, 1}, WHITE = {1, 1, 1};
        dot(m->x, m->y, m->size, ice_mix(PALE, WHITE, sparkles), fades * (0.45f + 0.55f * sparkles), 30 * sparkles * fades);
        for (int k = 1; k <= 5 && sparkles > 0.5f; k++) {                               /* a star while it reflects the light */
            float far = (float)k / N + m->size / N / 2, left = fades * (sparkles - 0.5f) * 2 * (1 - (float)k / 6);
            dot(m->x + far, m->y, 1, WHITE, left, 0), dot(m->x - far, m->y, 1, WHITE, left, 0);
            dot(m->x, m->y + far, 1, WHITE, left, 0), dot(m->x, m->y - far, 1, WHITE, left, 0);
        }
    }
}

/* Draw all of it into the window, where the frame's corner is at (left, top) in steps of 1/N. `frame` is what is seen where the window is
   still empty, and `over` what stays in front; both can be missing. */
void vapor_draw(enum element of, uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *over, int32_t *first, int32_t *last) {
    enum { WHITE = 223 };                               /* its colour fades along with the screen */
    uint8_t r, g, b;
    vga_palette_get(WHITE, &r, &g, &b);
    lamp = (struct ice_color){r / 63.0f, g / 63.0f, b / 63.0f};
    target = (struct target){window, left, top, over, first, last};
    if (of == OF_FIRE) shimmer_draw(frame), floor_light_draw();
    clouds_draw(of);
    motes_draw(of);
}
