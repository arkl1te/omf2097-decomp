/* Smooth spotlights behind the main menu. Not part of the original.
 *
 * A light goes back and forth over the robot and the building on the left, and another one over the robot's leg. Each has nine
 * pictures, shown for a fifth to a third of a second, so the light went on in jerks. The game still draws them like that, but the
 * window shows where the light is at this moment, with all the colours that a screen has today.
 *
 * Fading from one picture to the next would not look like movement: the whole strip between two edges of the light would get
 * brighter at once. So it is worked out for each pixel when the edge gets there, from how far it is from what is lit already and
 * from what stays dark.
 *
 * All of it is linear. The light moves at one constant speed. Where it turns around it sometimes waits for as long as the game
 * shows a picture on average, at random, so it doesn't follow the script's time. But it goes the same way, and the speed is such
 * that this takes as long as in the original on average. A pixel changes in equal steps for as long as the light takes from one
 * picture to the next, half of it before the edge is there and half after it, so that the edge doesn't stop at each picture.
 *
 * Nothing of the game reads what is here. */
#include <math.h>
#include <stdlib.h>

#include "particles.h"
#include "runtime.h"
#include "spotlight.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { FIRST_LIGHT = 10, LIGHTS = 2 };                  /* animations of the screen */
enum { PICTURES = 9 /* there is a tenth, but no script shows it */, MOST_ENTRIES = 40, MOST_PIXELS = 3000 };
#define TICKS 100.0                     /* in a second */
#define WAITS_OFTEN 0.5                 /* how likely the light is to wait where it turns around, 0..1 */
enum { REACH = 8 /* pixels: an edge doesn't come from farther away */ };

struct pixel {
    uint16_t at;                        /* on the screen */
    uint8_t color[PICTURES];
    float comes[PICTURES - 1];          /* when the edge gets there, 0..1 of the way from each picture to the next */
};
static struct light {
    struct pixel pixels[MOST_PIXELS];
    int32_t count;
    int32_t turns[MOST_ENTRIES], turn_count;        /* the pictures where it turns around, in the order of the script */
    double wait, step;                  /* ticks: how long it waits there, and how long it takes from one picture to the next */
    gptr sprites;
    /* what the game shows */
    bool running;
    int32_t picture, picture_before;
    double noted;                       /* seconds: when */
    /* where the light is, in ticks of its own */
    double tick, leaves;                /* now, and when it leaves the last turn */
    int32_t turn;
    double seen;                        /* seconds: when that was worked out */
} lights[LIGHTS];
static bool there;
static uint8_t near_light[ALL];         /* 1 = lit at some time, 2 = beside such a pixel */

static double seconds(void) { return (double)now_ns() / 1e9; }

/* ---- when the menu is loaded ------------------------------------------------------------------------------- */

/* Draw a sprite over `to`: see draw_runs in sprite.c. */
static void sprite_copy(gptr sprite, uint8_t *to, bool *changed) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t x = 0, y = 0;
    for (uint32_t at = 0; data && at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) x = (int32_t)n;
        if (code == ROW) y = (int32_t)n, x = 0;
        if (code != PIXELS) continue;
        for (uint32_t i = 0; i < n; i++) {
            int32_t u = I16(sprite + SPRITE_X) + x + (int32_t)i, v = I16(sprite + SPRITE_Y) + y;
            if (u < 0 || v < 0 || u >= WIDTH || v >= HEIGHT) continue;
            to[v * WIDTH + u] = U8(data + at + i);
            changed[v * WIDTH + u] = true;
        }
        at += n;
    }
}

/* Where the light goes, from the script: a letter for each picture, with a number of ticks behind it. "d" goes back to the start. */
static bool script_read(struct light *l, const char *script) {
    int32_t pictures[MOST_ENTRIES], count = 0, shown = 0;
    double length = 0;
    for (const char *c = script; *c && *c != 'd'; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        if (*c >= 'A' + PICTURES || atoi(c + 1) <= 0) return false;
        shown++;
        length += atoi(c + 1);
        if (count && pictures[count - 1] == *c - 'A') continue;
        if (count == MOST_ENTRIES) return false;
        pictures[count++] = *c - 'A';
    }
    if (count < 3) return false;
    if (pictures[0] == pictures[count - 1]) count--;    /* it goes on where it began */

    int32_t steps = 0;
    l->turn_count = 0;
    for (int32_t i = 0; i < count; i++) {
        int32_t before = pictures[i] - pictures[(i + count - 1) % count], after = pictures[(i + 1) % count] - pictures[i];
        steps += abs(after);
        if (before * after < 0) l->turns[l->turn_count++] = pictures[i];
    }
    if (l->turn_count < 2) return false;
    l->wait = length / shown;
    l->step = (length - l->turn_count * l->wait * WAITS_OFTEN) / steps;

    /* It begins at the first picture, coming from the last turn unless this is one. */
    bool turns_first = (pictures[0] - pictures[count - 1]) * (pictures[1] - pictures[0]) < 0;
    l->turn = turns_first ? 0 : l->turn_count - 1;
    l->tick = 0;
    l->leaves = -abs(pictures[0] - l->turns[l->turn]) * l->step;
    return l->step > 0;
}

/* Work out when the edge of the light gets to each pixel, from picture `k` to the next. */
static void edge_follow(struct light *l, int32_t k, const float *lit /* per pixel and picture, 0..1, below 0 = always the same */) {
    static int32_t index[ALL];
    memset(index, 0, sizeof index);
    for (int32_t i = 0; i < l->count; i++) index[l->pixels[i].at] = i + 1;
    for (int32_t i = 0; i < l->count; i++) {
        const float *here = lit + i * PICTURES;
        double done = REACH + 1, to_do = REACH + 1;     /* how far it is to what is already so, and to what doesn't get so */
        bool brighter = here[k + 1] > here[k];
        int32_t x = l->pixels[i].at % WIDTH, y = l->pixels[i].at / WIDTH;
        for (int32_t v = y - REACH; v <= y + REACH; v++)
            for (int32_t u = x - REACH; u <= x + REACH; u++) {
                if (u < 0 || v < 0 || u >= WIDTH || v >= HEIGHT || !index[v * WIDTH + u]) continue;
                const float *other = lit + (index[v * WIDTH + u] - 1) * PICTURES;
                if (other[0] < 0) continue;
                bool before = other[k] > 0.5f, after = other[k + 1] > 0.5f;
                if (before != after) continue;
                double far = hypot(u - x, v - y);
                if (before == brighter) done = fmin(done, far);
                else to_do = fmin(to_do, far);
            }
        l->pixels[i].comes[k] = (float)(done / (done + to_do));
    }
}

static bool light_prepare(struct light *l, gptr button, const uint8_t *background) {
    enum { LOADED = 0x40, LEAST = 10 };
    static uint8_t pictures[PICTURES][ALL];
    static bool changed[ALL];
    static float lit[MOST_PIXELS * PICTURES];
    if (!(U8(button + BTN_STYLE) & LOADED) || U8(button + BTN_SPRITE_COUNT) < PICTURES || I16(button + BTN_X) || I16(button + BTN_Y)) return false;
    if (!U32(button + BTN_SCRIPT) || !script_read(l, gstr(U32(button + BTN_SCRIPT)))) return false;
    l->sprites = button + BTN_SPRITES;
    l->running = false;
    l->count = 0;
    memset(changed, 0, sizeof changed);
    for (uint32_t k = 0; k < PICTURES; k++) {
        memcpy(pictures[k], background, ALL);
        sprite_copy(l->sprites + k * 0x10, pictures[k], changed);
    }
    for (int32_t at = 0; at < ALL; at++) {
        if (!changed[at]) continue;
        if (l->count == MOST_PIXELS) return false;
        struct pixel *p = &l->pixels[l->count];
        float *bright = lit + l->count++ * PICTURES, least = 1e9f, most = 0;
        p->at = (uint16_t)at;
        for (int32_t k = 0; k < PICTURES; k++) {
            gptr rgb = g_robot_palette + pictures[k][at] * 3u;
            p->color[k] = pictures[k][at];
            bright[k] = (float)(U8(rgb) + U8(rgb + 1) + U8(rgb + 2));
            least = fminf(least, bright[k]);
            most = fmaxf(most, bright[k]);
        }
        for (int32_t k = 0; k < PICTURES; k++) bright[k] = most - least < LEAST ? -1 : (bright[k] - least) / (most - least);
    }
    for (int32_t k = 0; k + 1 < PICTURES; k++) edge_follow(l, k, lit);
    return true;
}

/* A screen has just been loaded from the file `name`. */
void spotlight_prepare(gptr screen, gptr name) {
    there = false;
    if (!particles_smooth() || strcmp(gstr(name), "main.bk")) return;
    for (int32_t i = 0; i < LIGHTS; i++)
        if (!light_prepare(&lights[i], BUTTON(screen, FIRST_LIGHT + i), mem + U32(screen + 0x14))) return;
    memset(near_light, 0, sizeof near_light);
    for (int32_t i = 0; i < LIGHTS; i++)
        for (int32_t j = 0; j < lights[i].count; j++) {
            int32_t x = lights[i].pixels[j].at % WIDTH, y = lights[i].pixels[j].at / WIDTH;
            for (int32_t v = y - 1; v <= y + 1; v++)
                for (int32_t u = x - 1; u <= x + 1; u++)
                    if (u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT && near_light[v * WIDTH + u] != 1) near_light[v * WIDTH + u] = 2;
            near_light[y * WIDTH + x] = 1;
        }
    there = true;
}

/* Another screen comes. */
void spotlight_leave(void) { there = false; }

/* ---- following the game --------------------------------------------------------------------------------------- */

/* The game draws the screen's animation `number` now, whose script asks for `sprite`. */
void spotlight_note(int32_t number, gptr sprite) {
    if (!there || number < FIRST_LIGHT || number >= FIRST_LIGHT + LIGHTS) return;
    struct light *l = &lights[number - FIRST_LIGHT];
    int32_t picture = (int32_t)(sprite - l->sprites) / 0x10;
    l->picture_before = l->running ? l->picture : picture;
    l->picture = picture;
    l->noted = seconds();
    if (!l->running) l->seen = l->noted;
    l->running = true;
}

/* 0..1, not from the game's own random numbers: recordings and network games depend on those. */
static double chance(void) {
    static uint64_t state;
    if (!state) state = now_ns() * 0x9E3779B97F4A7C15u | 1;
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return (double)(state >> 11) / (double)(1ull << 53);
}

/* Where the light is now: the number of a picture, with fractions. If no frame of the game comes, it stands still. */
static double light_place(struct light *l) {
    const double PATIENCE = 0.12;       /* seconds */
    double now = seconds(), until = fmin(now, l->noted + PATIENCE);
    if (until > l->seen) l->tick += (until - l->seen) * TICKS;
    l->seen = now;
    for (;;) {
        int32_t from = l->turns[l->turn], next = (l->turn + 1) % l->turn_count, way = l->turns[next] - from;
        double gone = (l->tick - l->leaves) / l->step;
        if (gone <= 0) return from;
        if (gone < abs(way)) return way > 0 ? from + gone : from - gone;
        l->leaves += abs(way) * l->step + (chance() < WAITS_OFTEN ? l->wait : 0);
        l->turn = next;
    }
}

/* ---- drawing them ------------------------------------------------------------------------------------------------ */

/* The colour of a pixel when the light is at `place`. */
static uint32_t pixel_color(const struct pixel *p, double place, const uint32_t *palette) {
    double sum[3], done = 1;                            /* how much of the way to picture k is behind it */
    memset(sum, 0, sizeof sum);
    for (int32_t k = 0; k < PICTURES; k++) {
        double next = k + 1 < PICTURES ? place - (k + p->comes[k]) + 0.5 : 0;
        next = next < 0 ? 0 : next > 1 ? 1 : next;
        for (int c = 0; c < 3; c++) sum[c] += (palette[p->color[k]] >> 8 * c & 0xFF) * (done - next);
        done = next;
    }
    uint32_t color = 0xFF000000u;
    for (int c = 0; c < 3; c++) color |= (uint32_t)lround(sum[c]) << 8 * c;
    return color;
}

static void put_pixel(uint32_t *window, int32_t at, int32_t left, int32_t top, uint32_t color) {
    int32_t x = at % WIDTH * N + left, y = at / WIDTH * N + top;
    if (x < 0 || y < 0 || x > (WIDTH - 1) * N || y > (HEIGHT - 1) * N) return;
    for (int32_t v = 0; v < N; v++)
        for (int32_t u = 0; u < N; u++) window[(y + v) * WIDTH * N + x + u] = color;
}

/* Draw what the lights fall on as it is at this moment into `window`, where the corner of the game's picture is at (left, top).
   `screen` is what the game shows: menus stay in front. Returns whether there is anything, and in which rows. */
bool spotlight_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last) {
    enum { MOST_COVERED = 4 /* of the pixels around one */ };
    if (!there || !lights[0].running || !lights[1].running) return false;
    static uint8_t covered[ALL];
    int32_t count = 0, others = 0, low = HEIGHT, high = 0;
    memset(covered, 0, sizeof covered);
    for (int32_t i = 0; i < LIGHTS; i++) {
        const struct light *l = &lights[i];
        for (int32_t j = 0; j < l->count; j++) {
            const struct pixel *p = &l->pixels[j];
            uint8_t c = screen[p->at];
            covered[p->at] = c != p->color[l->picture] && c != p->color[l->picture_before];
            others += covered[p->at];
            count++;
        }
    }
    if (others > count * 3 / 4) return false;           /* another screen, or a text over all of it */

    uint32_t palette[256];
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        palette[i] = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16 | 0xFF000000u;
    }
    for (int32_t at = 0; at < ALL; at++) {              /* those beside them too, or the game's light would shine through at the edges */
        if (!near_light[at]) continue;
        put_pixel(window, at, left, top, palette[screen[at]]);
        if (at / WIDTH < low) low = at / WIDTH;
        high = at / WIDTH + 1;
    }
    for (int32_t i = 0; i < LIGHTS; i++) {
        struct light *l = &lights[i];
        double place = light_place(l);
        for (int32_t j = 0; j < l->count; j++) {
            const struct pixel *p = &l->pixels[j];
            if (covered[p->at]) continue;
            int32_t around = 0, x = p->at % WIDTH, y = p->at / WIDTH;       /* a menu can have the same colour by chance */
            for (int32_t v = y - 1; v <= y + 1; v++)
                for (int32_t u = x - 1; u <= x + 1; u++)
                    if (u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) around += covered[v * WIDTH + u];
            if (around > MOST_COVERED) continue;
            put_pixel(window, p->at, left, top, pixel_color(p, place, palette));
        }
    }
    *first = low * N + top < 0 ? 0 : low * N + top;
    *last = high * N + top > HEIGHT * N ? HEIGHT * N : high * N + top;
    return *first < *last;
}
