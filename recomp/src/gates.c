/* The gates that close in front of the robot at the end of the North American tournament. Not part of the original.
 *
 * They take 20 seconds for 140 pixels, and meanwhile what is behind them gets dark in 64 steps, so both went on in jerks:
 * the gates seven times per second, the shadow three times. The game still draws them like that, but the window shows them
 * where they are at this moment, at fractions of a pixel, and the shadow in between its steps, with all the colours that a
 * screen has today. Nothing of the game reads what is here. */
#include <math.h>

#include "gates.h"
#include "guest.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { GATES = 2, FRAME = GATES /* the wall around them, which hides where they come from */, SPRITES };
enum { BOTTOM = 150 };                  /* the text is below */
/* What the script of the first gate does to the colours behind them, while they close. */
enum { SHADED_FIRST = 1, SHADED_LAST = 127, SHADE_LEVELS = 64 };
#define TICKS 100.0                     /* in a second */

/* What the gates look like, copied from the screen. */
struct sprite {
    int32_t x, y;                       /* its corner */
    uint8_t color[WIDTH * HEIGHT], solid[WIDTH * HEIGHT];
};
static struct sprite sprites[SPRITES];

/* A frame of the game. */
struct frame {
    uint8_t behind[WIDTH * HEIGHT];     /* without the gates */
    uint8_t scene[WIDTH * HEIGHT];      /* with them */
    uint8_t whole[WIDTH * HEIGHT];      /* and with the text */
    uint8_t palette[256][3];            /* without the shadow */
    bool shaded;
    int32_t tick;                       /* of the gates' animations */
    struct { int32_t begins, ends, from, to, x; } gates[GATES];     /* a slide, in ticks and pixels; without one the place */
};
static struct frame frames[2], *drawn = &frames[0], *shown = &frames[1];
static uint8_t last_whole[WIDTH * HEIGHT];      /* the frame before: the screen is copied piece by piece */

bool gates_there;                       /* this ending has them */
static bool any_shown, leaving;
static double tick_zero;                /* seconds: when their animations began */

static double seconds(void) { return (double)now_ns() / 1e9; }

/* ---- following the game ---------------------------------------------------------------------------------- */

/* Decode a sprite: see draw_runs in sprite.c. */
static void copy_sprite(struct sprite *to, gptr sprite) {
    gptr data = U32(sprite + SPRITE_DATA);
    memset(to, 0, sizeof *to);
    to->x = I16(sprite + SPRITE_X), to->y = I16(sprite + SPRITE_Y);
    uint32_t row = 0, column = 0;
    for (uint32_t at = 0; data && at < U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at), n = code >> 2;
        at += 2;
        if ((code & 3) == 3) break;
        if ((code & 3) == 0) column = n;
        if ((code & 3) == 2) row = n, column = 0;
        if ((code & 3) != 1) continue;
        for (uint32_t i = 0; i < n && row < HEIGHT && column + i < WIDTH; i++) {
            to->color[row * WIDTH + column + i] = U8(data + at + i);
            to->solid[row * WIDTH + column + i] = 1;
        }
        at += n;
    }
}

/* The screen of an ending has been loaded. Only the North American one has animations with these numbers. */
void gates_begin(void) {
    enum { LOADED = 0x40 };
    gates_there = particles_smooth();
    any_shown = leaving = false;
    for (int i = 0; i < SPRITES && gates_there; i++) {
        gptr b = BUTTON(U32(g_buttons), GATES_FROM + i);
        gates_there = U8(b + BTN_STYLE) & LOADED && U8(b + BTN_SPRITE_COUNT) == 1;
        if (gates_there) copy_sprite(&sprites[i], b + BTN_SPRITES);
    }
}

/* Everything behind the gates is in the frame buffer. */
void gates_behind(void) { memcpy(drawn->behind, mem + U32(g_frame_buffer), sizeof drawn->behind); }

/* The gates, too, but not the text yet. */
void gates_drawn(void) {
    if (!gates_there) return;
    memcpy(drawn->scene, mem + U32(g_frame_buffer), sizeof drawn->scene);
    memcpy(drawn->palette, mem + g_screen + SCREEN_PALETTE, sizeof drawn->palette);
    drawn->shaded = U8(g_video_options) & 1;
    drawn->tick = I16(BUTTON(U32(g_buttons), GATES_FROM) + BTN_FRAME);
    for (int i = 0; i < GATES; i++) {
        gptr b = BUTTON(U32(g_buttons), GATES_FROM + i), slide = b + BTN_SLIDE_X;
        drawn->gates[i].begins = I16(slide), drawn->gates[i].ends = I16(slide + 2);
        drawn->gates[i].from = I16(slide + 4), drawn->gates[i].to = I16(slide + 6);
        drawn->gates[i].x = I16(b + BTN_X);
    }
}

/* The frame is complete, and goes to the screen now. */
void gates_frame_end(void) {
    if (!gates_there) return;
    memcpy(drawn->whole, mem + U32(g_frame_buffer), sizeof drawn->whole);
    memcpy(last_whole, any_shown ? shown->whole : drawn->whole, sizeof last_whole);

    /* The game counts whole ticks, and one or two for a frame. Follow it without its jerks. */
    enum { FARTHEST = 5 };
    double now = seconds(), ahead = drawn->tick + 0.5 - (now - tick_zero) * TICKS;
    if (!any_shown || fabs(ahead) > FARTHEST) tick_zero = now - (drawn->tick + 0.5) / TICKS;
    else tick_zero -= ahead * 0.05 / TICKS;

    struct frame *f = drawn;
    drawn = shown;
    shown = f;
    any_shown = true;
}

/* The ending is over, but its picture stays until the next screen has faded it out. */
void gates_leave(void) {
    leaving = true;
    if (!any_shown) gates_there = false;
}

/* ---- drawing them ------------------------------------------------------------------------------------------ */

/* The tick it is now, with fractions. If no frame comes, everything stands still. */
static double tick_now(void) {
    enum { WAITS = 3 };
    double tick = (seconds() - tick_zero) * TICKS;
    return tick < 0 ? 0 : tick > shown->tick + WAITS ? shown->tick + WAITS : tick;
}

/* How much of its slide a gate has behind it; 1 without one. */
static double slid(int i, double tick) {
    double begins = shown->gates[i].begins, ends = shown->gates[i].ends;
    if (!shown->gates[i].from || ends <= begins || tick >= ends) return 1;
    return tick < begins ? 0 : (tick - begins) / (ends - begins);
}

static double gate_x(int i, double tick) {
    if (!shown->gates[i].from) return shown->gates[i].x;
    return shown->gates[i].from + (shown->gates[i].to - shown->gates[i].from) * slid(i, tick);
}

static uint32_t rgb(double r, double g, double b) {
    return (uint32_t)(r * 255 / 63) | (uint32_t)(g * 255 / 63) << 8 | (uint32_t)(b * 255 / 63) << 16 | 0xFF000000u;
}

/* The colours as they are now. The game's own are on the screen in 64 steps: where they are what the exact ones come to
   in those, take these. If not, something else is going on, such as fading in or out. */
static void palette_read(uint32_t *palette, double tick) {
    const double NEAR = 1.5;
    bool closing = shown->shaded && shown->gates[0].from != shown->gates[0].to;
    double light = closing ? 1 - slid(0, tick) * SHADE_LEVELS / 64 : 1;
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        palette[i] = rgb(r, g, b);
        if (!closing || i < SHADED_FIRST || i > SHADED_LAST) continue;
        const uint8_t *c = shown->palette[i];
        if (fabs(c[0] * light - r) < NEAR && fabs(c[1] * light - g) < NEAR && fabs(c[2] * light - b) < NEAR)
            palette[i] = rgb(c[0] * light, c[1] * light, c[2] * light);
    }
}

/* `part` / 256 of `b` over `a`. */
static uint32_t mix(uint32_t a, uint32_t b, uint32_t part) {
    uint32_t out = 0xFF000000u;
    for (int shift = 0; shift < 24; shift += 8) out |= ((a >> shift & 0xFF) * (256 - part) + (b >> shift & 0xFF) * part + 128) >> 8 << shift;
    return out;
}

/* Draw row `y` of a sprite, `x` pixels away from its place, into a row of the window. A point of the window that lies on the
   border between two of its pixels gets something of both, so that it moves by less than a point, too. */
static void put_row(uint32_t *row, const uint32_t *palette, const struct sprite *s, int32_t y, double x) {
    if (y < s->y || y >= BOTTOM) return;
    const uint8_t *color = s->color + (y - s->y) * WIDTH, *solid = s->solid + (y - s->y) * WIDTH;
    double left = (x + s->x) * N;
    int32_t whole = (int32_t)floor(left);
    uint32_t part = (uint32_t)((left - whole) * 256);           /* of a point, from the sprite's point before */
    for (int32_t u = whole < 0 ? 0 : whole; u < WIDTH * N; u++) {
        int32_t here = u - whole, before = here - 1;
        if (before >= WIDTH * N) break;
        bool a = here < WIDTH * N && solid[here / N], b = before >= 0 && solid[before / N];
        uint32_t ca = a ? palette[color[here / N]] : row[u], cb = b ? palette[color[before / N]] : row[u];
        if (a || b) row[u] = ca == cb ? ca : mix(ca, cb, part);
    }
}

/* Draw the ending as it is at this moment into `window`, all of it. `screen` is what the game shows. Returns false if there
   are no gates; then the game's own picture is right. */
bool gates_draw(uint32_t *window, const uint8_t *screen) {
    if (!gates_there || !any_shown) return false;
    static uint8_t other[WIDTH * HEIGHT];                       /* something is on the screen that isn't part of the scene */
    uint32_t others = 0;
    for (uint32_t i = 0; i < sizeof other; i++) {
        other[i] = screen[i] != shown->whole[i] && screen[i] != last_whole[i];
        others += other[i];
    }
    if (others > sizeof other / 4) {                            /* another screen */
        if (leaving) gates_there = false;
        return false;
    }

    double tick = tick_now(), x[GATES];
    uint32_t palette[256];
    palette_read(palette, tick);
    for (int i = 0; i < GATES; i++) x[i] = gate_x(i, tick);
    for (int32_t y = 0; y < HEIGHT; y++) {
        uint32_t *row = window + y * N * WIDTH * N;
        const uint8_t *behind = shown->behind + y * WIDTH;
        for (int32_t u = 0; u < WIDTH * N; u++) row[u] = palette[behind[u / N]];
        for (int i = 0; i < GATES; i++) put_row(row, palette, &sprites[i], y, x[i]);
        put_row(row, palette, &sprites[FRAME], y, 0);
        for (int32_t i = y * WIDTH, u = 0; u < WIDTH * N; i++, u += N) {
            bool text = shown->whole[i] != shown->scene[i];
            if (other[i] || text)
                for (int32_t k = 0; k < N; k++) row[u + k] = palette[other[i] ? screen[i] : shown->whole[i]];
        }
        for (int32_t k = 1; k < N; k++) memcpy(row + k * WIDTH * N, row, WIDTH * N * sizeof *row);
    }
    return true;
}
