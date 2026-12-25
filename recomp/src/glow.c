/* Which pixels on the screen give off light. Not part of the original.
 *
 * The window draws halos around them (runtime/bloom.c). The colour alone doesn't tell: the roof of the Stadium has the colours of
 * lightning, and "FIGHT" the red of flames. So it is noted for each sprite while the game draws it, from the colours it is made
 * of. In the arena's palette those of effects have places of their own, the same in every arena; robots use others. The fight
 * itself never sees any of this. */
#include <math.h>
#include <stdlib.h>

#include "glow.h"
#include "guest.h"
#include "heat.h"
#include "icepit.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200 };
#define SETTING U8(0x8E5E6)                              /* in SETUP.CFG, where the original has nothing; 0 = medium */

/* The palettes with colours that shine. */
enum palette { OTHER, ARENA /* also in the mech lab and where robots are chosen */, INTRO, KATUSHAI };

/* A frame: how strongly each pixel shines, and its colour, to know later whether it is still there. */
struct frame {
    enum palette palette;
    bool fight;
    uint8_t strength[WIDTH * HEIGHT], colors[WIDTH * HEIGHT];
};
static struct frame drawn, shown;

static bool drawing, in_sprite;
static uint8_t strengths[256];                          /* of the colours in the sprite that is being drawn */
static uint8_t before[WIDTH];
static uint8_t background[256];                         /* of the arena's own colours, see background_strengths */
static uint32_t flash_drawn;                            /* of 64: the strongest flash in the frame being drawn */

uint8_t glow_layer[WIDTH * PARTICLE_SCALE * HEIGHT * PARTICLE_SCALE];

uint32_t glow_level(void) { return (SETTING & 3) ^ GLOW_MEDIUM; }
void glow_level_set(uint32_t level) { SETTING = (uint8_t)((level & 3) ^ GLOW_MEDIUM); }

static bool has_color(uint32_t color, uint8_t r, uint8_t g, uint8_t b) {
    gptr rgb = g_robot_palette + 3 * color;
    return U8(rgb) == r && U8(rgb + 1) == g && U8(rgb + 2) == b;
}

static enum palette palette_now(void) {
    if (has_color(231, 46, 63, 63) && has_color(242, 63, 39, 0)) return ARENA;
    if (has_color(235, 9, 42, 63) && has_color(238, 49, 57, 63)) return INTRO;
    if (has_color(160, 0, 31, 63) && has_color(191, 41, 54, 63)) return KATUSHAI;
    return OTHER;
}

/* ---- sprites --------------------------------------------------------------------------------------------- */

static bool within(uint32_t color, uint32_t from, uint32_t to) { return color >= from && color <= to; }

/* The colours of effects in the arena's palette. */
static bool is_ray(uint32_t c) { return within(c, 224, 231); }
static bool is_flame(uint32_t c) { return within(c, 240, 243); }
static bool is_blue_or_red(uint32_t c) { return within(c, 168, 191); }
static bool is_yellow(uint32_t c) { return within(c, 200, 207); }
static bool is_impact(uint32_t c) { return within(c, 232, 239); }       /* the rings where a hit lands */

static void colors_count(gptr sprite, uint32_t *counts) {
    gptr data = U32(sprite + SPRITE_DATA);
    for (uint32_t at = 0; data && at < U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at), n = code >> 2;
        at += 2;
        if ((code & 3) == 3) break;
        if ((code & 3) != 1) continue;
        for (uint32_t i = 0; i < n; i++) counts[U8(data + at + i)]++;
        at += n;
    }
}

enum { RAY = 80 /* of lightning and shots */, EDGE = 30 /* of what is red, blue or yellow */ };

static void arena_strengths(gptr sprite) {
    enum { ICE = 22, FLAME = 44, IMPACT = 24, HOT = 26 /* a robot about to explode */, LARGE = 1000 };
    uint32_t counts[256] = {0}, all = 0, effects = 0, flames = 0, rays = 0;
    colors_count(sprite, counts);
    for (uint32_t c = 0; c < 256; c++) {
        all += counts[c];
        if (is_ray(c) || is_flame(c) || is_blue_or_red(c) || is_yellow(c) || is_impact(c)) effects += counts[c];
        if (is_flame(c)) flames += counts[c];
        if (is_ray(c)) rays += counts[c];
    }
    bool only_effects = effects == all;                 /* no robot, no letters */
    uint32_t box = U16(sprite + SPRITE_WIDTH) * U16(sprite + SPRITE_HEIGHT);
    bool ice = rays > LARGE && rays * 5 > box * 2;      /* lightning is thin, and shots are small */
    for (uint32_t c = 0; c < 256; c++) {
        uint32_t s = 0;
        if (is_ray(c)) s = ice ? ICE : RAY;
        else if (is_flame(c)) s = FLAME;
        else if ((flames || only_effects) && (is_blue_or_red(c) || is_yellow(c))) s = rays ? RAY : EDGE;
        else if (only_effects && is_impact(c)) s = IMPACT;
        else if (drawn.fight && flash_drawn < 64) s = (uint32_t)(HOT * heat_of_color(c)) * (64 - flash_drawn) / 64;     /* not through a flash */
        strengths[c] = (uint8_t)s;
    }
}

/* What a sprite's colours give off. */
void glow_sprite_begin(gptr sprite, uint32_t thing, bool shines) {
    enum { WHOLE_SCREEN = 300, STRONG = 56, WEAK = 28 };
    if (!drawing) return;
    in_sprite = true;
    memset(strengths, 0, sizeof strengths);
    if (!shines || U16(sprite + SPRITE_WIDTH) >= WHOLE_SCREEN) return;
    if (drawn.fight && thing == GLIDE_ANIMATION) return;            /* a part of the arena that moves, such as the Stadium's roof */
    if (drawn.palette == ARENA && !ice_pit_is_ice(sprite)) arena_strengths(sprite);
    if (drawn.palette == INTRO)
        for (uint32_t c = 231; c < 240; c++) strengths[c] = STRONG;
    if (drawn.palette == KATUSHAI)                      /* the robots in front of the sky have an edge of it, too */
        for (uint32_t c = 150; c < 192; c++) strengths[c] = c == 191 ? STRONG : WEAK;
}
void glow_sprite_end(void) { in_sprite = false; }

/* Around drawing `count` pixels of a row. What covers a pixel also decides whether it shines. */
void glow_before(gptr at, uint32_t count) {
    if (in_sprite && count <= WIDTH) memcpy(before, mem + at, count);
}
void glow_after(gptr at, uint32_t count) {
    uint32_t from = at - U32(g_frame_buffer);
    if (!in_sprite || count > WIDTH || from >= WIDTH * HEIGHT || from + count > WIDTH * HEIGHT) return;
    for (uint32_t i = 0; i < count; i++) {
        uint8_t now = U8(at + i);
        if (now != before[i]) drawn.strength[from + i] = strengths[now];
    }
}

/* Around drawing a pose that isn't left in the frame (pose_draw in sprite.c). */
static uint8_t strength_kept[WIDTH * HEIGHT];
void glow_pose_begin(void) {
    if (drawing) memcpy(strength_kept, drawn.strength, sizeof strength_kept);
}
void glow_pose_end(void) {
    if (drawing) memcpy(drawn.strength, strength_kept, sizeof strength_kept);
}

/* Around drawing something else, such as texts: it doesn't shine. */
static uint8_t uncovered[WIDTH * HEIGHT];
void glow_cover_begin(void) {
    if (drawing) memcpy(uncovered, mem + U32(g_frame_buffer), sizeof uncovered);
}
void glow_cover_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!drawing) return;
    for (uint32_t i = 0; i < sizeof uncovered; i++)
        if (frame[i] != uncovered[i]) drawn.strength[i] = 0;
}

/* ---- the arena behind them --------------------------------------------------------------------------------- */

static double linear(double c) { return c * c * (0.3 + 0.7 * c); }      /* about what a screen makes of 0..1 */

/* Lamps, embers and the evening sun shine a little, too: the brightest of the arena's colours. */
static void background_strengths(void) {
    enum { FIRST = 96, WHITE = 208 /* the Stadium's lamps, nearly alone in the brightest of these */, MOST = 6, LAMP = 48 };
    const double DARK = 0.45, BRIGHT = 0.9;
    if (drawn.palette != ARENA || !drawn.fight) return;
    for (uint32_t c = FIRST; c < 256; c++) {
        gptr rgb = g_robot_palette + 3 * c;
        double light = 0.2126 * linear(U8(rgb) / 63.0) + 0.7152 * linear(U8(rgb + 1) / 63.0) + 0.0722 * linear(U8(rgb + 2) / 63.0);
        double part = (light - DARK) / (BRIGHT - DARK);
        uint32_t most = c >= WHITE ? LAMP : MOST;
        background[c] = (uint8_t)(part <= 0 ? 0 : part >= 1 ? most : part * most);
    }
}
const uint8_t *glow_of_background(void) { return background; }

/* ---- flashes ------------------------------------------------------------------------------------------------ */

/* When a flash colours the whole screen, as with a destruction, the window blurs the picture while it comes and goes. The game
   changes it with its frames; in between it goes on smoothly. */
static double flash_shown;                              /* 0..1, in the frame on the screen */
static uint64_t flash_shown_at;

/* The frame being drawn is coloured by `level`/64, in so many of its colours. */
void glow_flash_note(uint32_t level, uint32_t colors) {
    enum { MOST = 140 /* the lightning of the intro leaves its own out */, PAUSED = 2 /* also for the photo */ };
    if (colors >= MOST && level > flash_drawn && !(U8(g_replay_flags) & PAUSED) && FIXED) flash_drawn = level;
}

static void flash_frame_shown(void) {
    flash_shown = sqrt((flash_drawn > 64 ? 64 : flash_drawn) / 64.0);       /* a destruction has only 20 at most */
    flash_shown_at = now_ns();
    flash_drawn = 0;
}

/* Whether one colours the frame on the screen. */
bool glow_flashes(void) { return flash_shown > 0; }

/* How much the picture is blurred at this moment, 0..1. Call it once for each picture of the window. */
double glow_flash(void) {
    const double COMES = 0.015, GOES = 0.07, OVER = 0.25;   /* seconds; without a new frame for so long it is over */
    static double blur;
    static uint64_t last;
    uint64_t now = now_ns();
    double passed = (double)(now - last) / 1e9, to = flash_shown;
    if (glow_level() == GLOW_OFF || (double)(now - flash_shown_at) / 1e9 > OVER) to = 0;
    last = now;
    blur += (to - blur) * (1 - exp(-passed / (to > blur ? COMES : GOES)));
    if (to == 0 && blur < 0.02) blur = 0;
    return blur;
}

/* ---- a frame ----------------------------------------------------------------------------------------------- */

void glow_frame_begin(bool fight) {
    drawing = glow_level() != GLOW_OFF && FIXED;
    memset(background, 0, sizeof background);
    if (!drawing) return;
    drawn.palette = palette_now();
    drawn.fight = fight;
    if (drawn.palette == OTHER) drawing = false;
    memset(drawn.strength, 0, sizeof drawn.strength);
    background_strengths();
}

/* The drawings are complete. A menu may be drawn over them. */
void glow_frame_end(void) {
    if (drawing) {
        memcpy(drawn.colors, mem + U32(g_frame_buffer), sizeof drawn.colors);
        const gptr picture = U32(U32(g_buttons) + 0x14);        /* the arena without anything in it, see screen_collect_drawings */
        for (uint32_t i = GLOW_FROM * WIDTH; drawn.fight && picture && i < WIDTH * HEIGHT; i++)
            if (!drawn.strength[i] && drawn.colors[i] == U8(picture + i)) drawn.strength[i] = background[drawn.colors[i]];
    } else {
        drawn.palette = OTHER;
    }
    drawing = false;
}

void glow_frame_shown(void) {
    flash_frame_shown();
    if (shown.palette == OTHER && drawn.palette == OTHER) return;
    shown = drawn;
}

uint8_t glow_drawn(uint32_t pixel) { return drawing ? drawn.strength[pixel] : 0; }

uint8_t glow_of_spark(uint8_t color) {
    enum { SPARK = 64 };
    return shown.palette != OTHER && (is_flame(color) || within(color, 176, 183)) ? SPARK : 0;
}

uint8_t glow_of_shot(bool ray) { return shown.palette == OTHER ? 0 : ray ? RAY : EDGE; }
uint8_t glow_shown(uint32_t pixel) { return shown.palette != OTHER ? shown.strength[pixel] : 0; }

/* Put the strengths of what the window shows into the fourth byte of each pixel, which has nothing else. The window shows the
   screen's memory from `origin` on. Returns whether anything shines. */
bool glow_mark(uint8_t *rgba, uint32_t origin) {
    const gptr screen = U32(g_screen + SCREEN_PIXELS2);
    bool on = glow_level() != GLOW_OFF && shown.palette != OTHER && shown.palette == palette_now(), any = false;
    if (on) {                                           /* not when another screen has taken its place */
        uint32_t others = 0;
        for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) others += U8(screen + i) != shown.colors[i];
        on = others <= WIDTH * HEIGHT / 2;
    }
    for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) {
        uint32_t from = origin + i - screen, strength = 0;
        if (on && from < WIDTH * HEIGHT && U8(screen + from) == shown.colors[from]) strength = shown.strength[from];
        rgba[4 * i + 3] = (uint8_t)strength;
        any |= strength != 0;
    }
    return any;
}
