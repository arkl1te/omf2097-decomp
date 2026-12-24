/* The spheres of the Ice Pit: pearls of ice, which let through and reflect what is around them. Not part of the original.
 *
 * In the game's frame they stay the dark spheres of the Fire Pit, as the game knows by their colours that a robot touches one. The
 * window shows a pearl in the place of each: what is behind it, seen through ice with streaks like those of an icicle; the frame
 * around it, reflected as in a ball of glass, the more the closer to the edge; and a shine whose colour depends on the angle. */
#include <math.h>

#include "glow.h"
#include "guest.h"
#include "icepit.h"
#include "particles.h"
#include "pearl.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { MOST = 12, BOX_WIDTH = 25, BOX_HEIGHT = 20 };    /* spheres at a time; the size of their picture */
enum { SPHERE = 15, SPHERE_ENDS = 16 };                 /* animations of the arena */
enum { WHITE = 223 };                                   /* its colour fades along with the screen */
enum { ACROSS = BOX_WIDTH * N, DOWN = BOX_HEIGHT * N };

/* How it looks: parts of 1. */
#define MILK 0.50                       /* how little it lets through, without its streaks */
#define STREAKS 0.44                    /* and what they add */
#define SHINE 0.55                      /* strength of the colours of a pearl */
#define MIRROR_MIDDLE 0.10              /* how much it reflects, in the middle and at the edge */
#define MIRROR_EDGE 0.62
#define TURNS 0.011                     /* a frame, in radians */

struct pearl {
    uint16_t thing;
    int16_t x, y;                       /* the corner of its picture in the frame */
    uint8_t opacity;
    uint8_t behind[WIDTH * HEIGHT];     /* the frame before it was drawn */
    uint8_t after[BOX_WIDTH * BOX_HEIGHT];                              /* and after, where it is */
};
struct scene { int count; uint32_t time; struct pearl pearls[MOST]; };
static struct scene scenes[2], *drawn = &scenes[0], *shown = &scenes[1];
static uint8_t seen[WIDTH * HEIGHT];    /* the frame that is shown, for the reflections */
static uint8_t before[WIDTH * HEIGHT];
static bool drawing;

/* ---- the frame ------------------------------------------------------------------------------------------------ */

static bool is_sphere(gptr sprite) {
    gptr first = BUTTON(U32(g_buttons), SPHERE);
    return U8(g_arena) == ARENA_ICE_PIT && particles_smooth() && sprite >= first && sprite < first + (SPHERE_ENDS + 1 - SPHERE) * 0x1F8;
}

void pearls_frame_begin(void) {
    drawn->count = 0;
    drawn->time = U32(g_screen + SCREEN_FRAMES);
}

/* Around drawing any sprite of the fight. */
void pearl_part_begin(uint32_t sprite) {
    drawing = is_sphere(sprite);
    if (drawing) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void pearl_part_end(uint32_t thing, uint32_t opacity) {
    if (!drawing || drawn->count == MOST) return;
    drawing = false;
    const uint8_t *now = mem + U32(g_frame_buffer);
    struct pearl *p = &drawn->pearls[drawn->count++];
    p->thing = (uint16_t)thing;
    p->x = (int16_t)I32(g_text_box), p->y = (int16_t)I32(g_text_box + 8);
    p->opacity = (uint8_t)opacity;
    memcpy(p->behind, before, sizeof before);
    for (int32_t i = 0; i < BOX_WIDTH * BOX_HEIGHT; i++) {
        int32_t x = p->x + i % BOX_WIDTH, y = p->y + i / BOX_WIDTH;
        p->after[i] = x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT ? now[y * WIDTH + x] : 0;
    }
}

void pearls_frame_shown(void) {
    struct scene *s = drawn;
    drawn = shown;
    shown = s;
    if (shown->count) memcpy(seen, mem + U32(g_frame_buffer), sizeof seen);
}

/* ---- the sphere ----------------------------------------------------------------------------------------------- */

struct color { float r, g, b; };
static struct color palette[256];
static struct color light;              /* what is left of white, 1 = all */

static struct color mix(struct color a, struct color b, float part) {
    return (struct color){a.r + (b.r - a.r) * part, a.g + (b.g - a.g) * part, a.b + (b.b - a.b) * part};
}

/* What doesn't change about each pixel of the picture. */
static struct surface {
    float covers;                       /* 0..1, less than 1 at the edge */
    float bright;                       /* light from above, on the left */
    float spark;                        /* the lamp's reflection */
    float mirror;                       /* how much it reflects */
    float angle, height;                /* for the streaks: around the sphere, and from its top to its bottom */
    float phase;                        /* of the colour */
    float through_x, through_y;         /* where the frame is seen through it, from its middle, in pixels of the frame */
    float around_x, around_y;           /* and the place that is reflected */
} surface[DOWN][ACROSS];

enum { AROUND = 256, ROWS = 32 };
static float streaks[ROWS][AROUND];     /* 0..1 */

static float hash(uint32_t n) {
    n = (n ^ 61) ^ n >> 16, n *= 9, n ^= n >> 4, n *= 0x27D4EB2D, n ^= n >> 15;
    return (float)(n & 0xFFFF) / 65535.0f;
}

/* Ridges that run from the top to the bottom and bend a little, as in an icicle. */
static void streaks_prepare(void) {
    for (int row = 0; row < ROWS; row++)
        for (int a = 0; a < AROUND; a++) {
            float sum = 0, all = 0;
            for (int octave = 0; octave < 3; octave++) {
                int cells = 14 << octave;               /* around the sphere */
                float bend = 0.5f * sinf(row * 0.21f + octave * 2.0f), at = (float)a * cells / AROUND + bend + cells;
                int cell = (int)at;
                float part = at - cell, smooth = part * part * (3 - 2 * part);
                float v = hash((uint32_t)(cell % cells + 100 * octave)) * (1 - smooth) + hash((uint32_t)((cell + 1) % cells + 100 * octave)) * smooth;
                float weight = 1.0f / (1 << octave);
                sum += (1 - fabsf(2 * v - 1)) * weight, all += weight;
            }
            float v = sum / all;
            v = (v - 0.3f) / 0.55f, v = v < 0 ? 0 : v > 1 ? 1 : v;         /* clear ice, and sharp white lines in it */
            streaks[row][a] = v * v * (3 - 2 * v);
        }
}

static void surface_prepare(void) {
    const float LIGHT[3] = {-0.48f, -0.62f, 0.62f}, EDGE = 0.06f;
    for (int32_t v = 0; v < DOWN; v++)
        for (int32_t u = 0; u < ACROSS; u++) {
            struct surface *s = &surface[v][u];
            float x = (u + 0.5f) / (ACROSS / 2.0f) - 1, y = (v + 0.5f) / (DOWN / 2.0f) - 1, away = sqrtf(x * x + y * y);
            s->covers = away >= 1 ? 0 : away > 1 - EDGE ? (1 - away) / EDGE : 1;
            if (!s->covers) continue;
            float z = sqrtf(1 - away * away), lit = x * LIGHT[0] + y * LIGHT[1] + z * LIGHT[2];
            float edge = (1 - z) * (1 - z);
            s->bright = 0.88f + 0.22f * lit;
            float gleam = 2 * z * lit - LIGHT[2];       /* the light's direction after the reflection, towards the eye */
            s->spark = gleam > 0 ? powf(gleam, 34) : 0;
            s->mirror = (float)(MIRROR_MIDDLE + (MIRROR_EDGE - MIRROR_MIDDLE) * edge);
            s->angle = atan2f(x, z) / 6.2831853f * AROUND;
            s->height = (y + 1) / 2 * (ROWS - 1);
            s->phase = 0.95f * (1 - z) + 0.22f * y + 0.12f * x;
            s->through_x = x * BOX_WIDTH / 2 * (0.45f + 0.35f * away * away), s->through_y = y * BOX_HEIGHT / 2 * (0.45f + 0.35f * away * away);
            float far = 1.25f + 8 * away * away;
            s->around_x = away > 0 ? x / away * BOX_WIDTH / 2 * far : 0, s->around_y = away > 0 ? y / away * BOX_HEIGHT / 2 * far : 0;
        }
}

static void prepare(void) {
    static bool done;
    if (!done) streaks_prepare(), surface_prepare();
    done = true;
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        palette[i] = (struct color){r / 63.0f, g / 63.0f, b / 63.0f};
    }
    light = palette[WHITE];
}

/* The colour of the frame at a place, or of what is nearest to it below the bars and names. */
static struct color look(const uint8_t *frame, float x, float y) {
    enum { FIRST = 30, SPHERES_FROM = 152, SPHERES_TO = 159, PALE = 227 };
    int32_t u = (int32_t)x, v = (int32_t)y;
    u = u < 0 ? 0 : u >= WIDTH ? WIDTH - 1 : u;
    v = v < FIRST ? FIRST : v >= HEIGHT ? HEIGHT - 1 : v;
    uint8_t color = frame[v * WIDTH + u];
    if (color >= SPHERES_FROM && color <= SPHERES_TO) color = (uint8_t)(PALE + (color - SPHERES_FROM) / 2);    /* another sphere */
    return palette[color];
}

static struct color shade(const struct pearl *p, const struct surface *s, float turned) {
    float middle_x = p->x + BOX_WIDTH / 2.0f, middle_y = p->y + BOX_HEIGHT / 2.0f, x = middle_x + s->through_x, y = middle_y + s->through_y;
    struct color a = look(p->behind, x - 0.7f, y), b = look(p->behind, x + 0.7f, y), c = look(p->behind, x, y - 0.7f), d = look(p->behind, x, y + 0.7f);
    struct color through = {(a.r + b.r + c.r + d.r) / 4, (a.g + b.g + c.g + d.g) / 4, (a.b + b.b + c.b + d.b) / 4};

    float around = s->angle + turned;
    int32_t from = (int32_t)floorf(around);
    float part = around - from;
    const float *row = streaks[(int32_t)s->height];
    float streak = row[from & (AROUND - 1)] * (1 - part) + row[(from + 1) & (AROUND - 1)] * part;

    /* a pearl: white, with a breath of red, green and blue that changes with the angle */
    float phase = s->phase + 0.18f * streak + turned * 0.004f, shine[3];
    for (int i = 0; i < 3; i++) {
        float at = phase + i / 3.0f;
        at -= floorf(at);
        shine[i] = fabsf(2 * at - 1);                   /* 1 to 0 to 1, a triangle instead of a cosine */
    }
    struct color body = mix((struct color){0.92f, 0.98f, 1}, (struct color){0.62f + 0.48f * shine[0], 0.68f + 0.38f * shine[1], 0.78f + 0.28f * shine[2]}, (float)SHINE);
    float bright = s->bright * (0.84f + 0.34f * streak);
    body = (struct color){body.r * bright * light.r, body.g * bright * light.g, body.b * bright * light.b};
    struct color result = mix(through, body, (float)(MILK + STREAKS * streak));

    result = mix(result, look(seen, middle_x + s->around_x, middle_y + s->around_y), s->mirror * 0.75f);
    result = mix(result, light, s->mirror * 0.32f);     /* the edge catches the light, too */
    return mix(result, light, s->spark);
}

static uint32_t pack(struct color c) {
    uint32_t r = c.r <= 0 ? 0 : c.r >= 1 ? 255 : (uint32_t)(c.r * 255), g = c.g <= 0 ? 0 : c.g >= 1 ? 255 : (uint32_t)(c.g * 255);
    uint32_t b = c.b <= 0 ? 0 : c.b >= 1 ? 255 : (uint32_t)(c.b * 255);
    return r | g << 8 | b << 16 | 0xFF000000u;
}

/* ---- the window -------------------------------------------------------------------------------------------------- */

static bool is_part(const struct pearl *p, int32_t u, int32_t v) {
    if (u < 0 || v < 0 || u >= ACROSS || v >= DOWN) return false;
    int32_t x = p->x + u / N, y = p->y + v / N;
    return x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && p->after[v / N * BOX_WIDTH + u / N] != p->behind[y * WIDTH + x];
}

/* The game's picture below may be stretched a little differently: draw what is around the dark sphere, too, so that nothing of
   its edge is seen. */
static void draw_around(uint32_t *window, const struct pearl *p, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    for (int32_t v = -1; v <= DOWN; v++)
        for (int32_t u = -1; u <= ACROSS; u++) {
            if (is_part(p, u, v) || !(is_part(p, u - 1, v) || is_part(p, u + 1, v) || is_part(p, u, v - 1) || is_part(p, u, v + 1))) continue;
            int32_t x = (p->x * N + u) / N, y = (p->y * N + v) / N, sx = left + u, sy = top + v;
            if (p->x * N + u < 0 || p->y * N + v < 0 || x >= WIDTH || y >= HEIGHT || menu[y * WIDTH + x]) continue;
            if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N || window[sy * WIDTH * N + sx] >> 24) continue;
            window[sy * WIDTH * N + sx] = pack(palette[frame[y * WIDTH + x]]);
            if (sy < *first) *first = sy;
            if (sy >= *last) *last = sy + 1;
        }
}

/* Draw one with the corner of its picture at (left, top) of the window, in steps of 1/N. With a `frame` only where that still
   shows it and no `menu`. */
static void draw(uint32_t *window, const struct pearl *p, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    float turned = (float)((shown->time + glide_progress()) * TURNS / 6.2831853 * AROUND) + p->thing * 37;
    for (int32_t v = 0; v < DOWN; v++) {
        int32_t sy = top + v, y = p->y + v / N;
        if (sy < 0 || sy >= HEIGHT * N || y < 0 || y >= HEIGHT) continue;
        for (int32_t u = 0; u < ACROSS; u++) {
            int32_t sx = left + u, x = p->x + u / N, i = y * WIDTH + x, k = v / N * BOX_WIDTH + u / N;
            if (sx < 0 || sx >= WIDTH * N || x < 0 || x >= WIDTH) continue;
            if (frame && (frame[i] != p->after[k] || menu[i])) continue;                /* something is in front of it */
            const struct surface *s = &surface[v][u];
            float covers = s->covers * p->opacity / 255;
            if (!covers && p->after[k] == p->behind[i]) continue;
            struct color back = palette[p->behind[i]];
            window[sy * WIDTH * N + sx] = pack(covers ? mix(back, shade(p, s, turned), covers) : back);
            glow_layer[sy * WIDTH * N + sx] = 0;
            if (sy < *first) *first = sy;
            if (sy >= *last) *last = sy + 1;
        }
    }
}

/* All of them, over the frame that is shown, whose corner is at (left, top). */
void pearls_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!shown->count) return;
    prepare();
    for (int i = 0; i < shown->count; i++) {
        const struct pearl *p = &shown->pearls[i];
        draw_around(window, p, left + p->x * N, top + p->y * N, frame, menu, first, last);
        draw(window, p, left + p->x * N, top + p->y * N, frame, menu, first, last);
    }
}

/* In slow motion the picture is put together from its parts (glide.c). Draws `thing`, if it is a sphere, in the place of its
   part, moved by (x, y) from where the frame has it. */
bool pearl_scene_draw(uint32_t *window, uint32_t thing, int32_t x, int32_t y) {
    int32_t first = 0, last = 0;
    for (int i = 0; i < shown->count && thing; i++) {
        const struct pearl *p = &shown->pearls[i];
        if (p->thing != thing) continue;
        prepare();
        draw(window, p, x + p->x * N, y + p->y * N, 0, 0, &first, &last);
        return true;
    }
    return false;
}
