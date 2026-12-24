/* Smooth slow motion when a robot is beaten or destroyed. Not part of the original.
 *
 * The fight then waits before every frame, up to 90 ms and a little less each time (advance_round in fight.c), so that the
 * picture stutters. It still does, and takes just as long, but the window shows what is in between: everything glides from
 * where it was in the last frame to where it is in this one, by the time the next one comes. So what is seen is one frame
 * behind, but only during the slow motion.
 *
 * For that the frame is taken apart while the game draws it: the background, and what each drawing after it has changed (a
 * part). The fight itself never sees any of this. */
#include <math.h>
#include <stdlib.h>

#include "har.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
#define LATE 0.004                      /* seconds: what comes too early only goes on from where it is, but too late it stands still */
enum { MOST_PARTS = 160, MOST_PIXELS = 1 << 20, FARTHEST = 40 /* pixels in a frame: more is no movement */ };

/* A thing that can move, by its number (GLIDE_ROBOT and so on): where the game draws it, the middle of what is seen of it,
   and how far from there the window showed it when the frame came. */
struct place { bool known; double x, y, middle_x, middle_y, back_x, back_y; };
static struct place places[GLIDE_THINGS];

/* What one drawing has changed: a rectangle of colours, and which of them count. */
struct part {
    uint16_t thing;                     /* 0 = stays where it is */
    bool only_sideways;                 /* a shadow */
    bool in_front;                      /* of the sparks and scrap */
    int16_t x, y, width, height;
    uint32_t at;                        /* in `colors` and `solid` */
};
struct scene {
    uint8_t background[WIDTH * HEIGHT];
    struct part parts[MOST_PARTS];
    int count;
    uint32_t used;
    uint8_t colors[MOST_PIXELS], solid[MOST_PIXELS];
};
static struct scene scenes[2], *drawn = &scenes[0], *shown = &scenes[1];

/* Where the drawings of this frame are, for the next one. */
static struct { uint16_t thing; bool new; double x, y, middle_x, middle_y; } drawings[220];
static int drawing_count;
static uint8_t before[WIDTH * HEIGHT];
/* The frame being drawn: it is needed in parts; it hasn't been shown yet; no time goes by (a pause, or the photo). */
static bool taking_apart, complete, standing;

static bool gliding;
static double began, lasts;             /* seconds */
static double last_shown, last_extra;
/* How long a frame takes besides what is known before, on average: in a fight, and after the last blow, where waits end late. */
static double work[2] = {0.021, 0.031};
static struct { bool known; double from_x, from_y, x, y, began; } shake;       /* in pixels */

static double seconds(void) { return (double)now_ns() / 1e9; }

static bool last_blow_fell(void) { return I32(g_fight_over) > 0; }

/* ---- the flash of an explosion ------------------------------------------------------------------------------- */

/* A robot that is destroyed, and Kreissack's when it is beaten, colours the whole screen for some frames. In the original
   these took longer than others, as so much debris was made in them. Here debris costs no time, so they wait for as long as
   it takes to make the flash last, whatever flies around. */
#define FLASH_WAIT 0.014                /* seconds, for each of its frames */
static bool flashes;                    /* the frame that is shown now is one of them */

/* The frame being drawn is coloured by `level`/64, in so many of its colours. */
void flash_note(uint32_t level, uint32_t colors) {
    enum { ALL = 200 };
    if (level && colors >= ALL && last_blow_fell() && particles_smooth() && !(U8(g_replay_flags) & 2)) flashes = true;
}

/* Before the next frame begins. */
void flash_wait(void) {
    enum { CYCLES_PER_SECOND = 14500000, STEP = 2000 };
    if (!flashes) return;
    flashes = false;
    for (int i = 0; i < (int)(FLASH_WAIT * CYCLES_PER_SECOND) / STEP; i++) ICOUNT(STEP);
}

/* How much longer than usual the next frame will take, as things are: the game waits as a hit lands (wait_frame), after the
   last blow with every frame (advance_round), and in a flash. */
static double extra_time(void) {
    enum { WAITS = 3, STOP = 100, PAUSES = 24, FULL_SPEED = 10 };
    int32_t hundredths = I32(g_freeze) == STOP ? U16(g_hit_pause) * PAUSES / 10 : 0;
    if (last_blow_fell()) hundredths += I16(g_shake) * WAITS / 10;
    int32_t slower = FULL_SPEED - I16(g_game_speed);
    return hundredths * 0.01 + (flashes ? FLASH_WAIT : 0) + (slower > 0 ? slower * 0.005 : 0);
}

void glide_clear(void) {
    memset(places, 0, sizeof places);
    gliding = complete = taking_apart = false;
    drawing_count = 0;
    last_shown = last_extra = lasts = 0;
    flashes = false;
    shake.known = false;
}

/* ---- taking the frame apart --------------------------------------------------------------------------------- */

static const uint8_t *frame(void) { return mem + U32(g_frame_buffer); }

/* The background is in the frame buffer, and the drawings come now. */
void glide_frame_begin(void) {
    enum { PAUSED = 2 };
    standing = U8(g_replay_flags) & PAUSED;
    taking_apart = !standing && last_blow_fell();
    if (standing) return;
    drawing_count = 0;
    complete = false;
    if (!taking_apart) return;
    memcpy(drawn->background, frame(), sizeof drawn->background);
    drawn->count = 0;
    drawn->used = 0;
}

/* Around each drawing, to find out what it changes. */
void glide_part_begin(void) {
    if (taking_apart) memcpy(before, frame(), sizeof before);
}

void glide_part_end(uint32_t thing, bool only_sideways, bool in_front) {
    if (!taking_apart) return;
    const uint8_t *now = frame();
    int32_t top = -1, bottom = 0, left = WIDTH, right = 0;
    for (int32_t y = 0; y < HEIGHT; y++) {
        const uint8_t *a = before + y * WIDTH, *b = now + y * WIDTH;
        if (!memcmp(a, b, WIDTH)) continue;
        int32_t x0 = 0, x1 = WIDTH;
        while (a[x0] == b[x0]) x0++;
        while (a[x1 - 1] == b[x1 - 1]) x1--;
        if (top < 0) top = y;
        bottom = y + 1;
        if (x0 < left) left = x0;
        if (x1 > right) right = x1;
    }
    if (top < 0) return;
    uint32_t size = (uint32_t)((right - left) * (bottom - top));
    if (drawn->count == MOST_PARTS || drawn->used + size > MOST_PIXELS) {
        taking_apart = false;                           /* too much: this frame is shown as it is */
        return;
    }
    struct part *p = &drawn->parts[drawn->count++];
    *p = (struct part){(uint16_t)thing, only_sideways, in_front, (int16_t)left, (int16_t)top, (int16_t)(right - left), (int16_t)(bottom - top), drawn->used};
    drawn->used += size;
    for (int32_t y = 0; y < p->height; y++)
        for (int32_t x = 0; x < p->width; x++) {
            int32_t i = (top + y) * WIDTH + left + x;
            uint32_t to = p->at + (uint32_t)(y * p->width + x);
            drawn->colors[to] = now[i];
            drawn->solid[to] = now[i] != before[i];
        }
}

/* Note where a thing has just been drawn: g_text_box is the box it covers. One that is `new` doesn't come from anywhere. */
void glide_note(uint32_t thing, int32_t x, int32_t y, bool new) {
    if (!thing || standing || drawing_count == sizeof drawings / sizeof *drawings) return;
    const gptr box = g_text_box;
    drawings[drawing_count].thing = (uint16_t)thing;
    drawings[drawing_count].new = new;
    drawings[drawing_count].x = x;
    drawings[drawing_count].y = y;
    drawings[drawing_count].middle_x = (I32(box) + I32(box + 4)) / 2.0;
    drawings[drawing_count++].middle_y = (I32(box + 8) + I32(box + 12)) / 2.0;
}

void glide_frame_end(void) { complete = !standing; }

/* ---- the time between two frames ------------------------------------------------------------------------------ */

/* How much of the time until the next frame has gone by. */
static double progress(double now) {
    double part = lasts > 0 ? (now - began) / lasts : 1;
    return part < 0 ? 0 : part > 1 ? 1 : part;
}
double glide_progress(void) { return progress(seconds()); }

/* How far something has moved. With another pose the place a robot is drawn at can jump, while its picture lies as much the
   other way from it, so that nothing is seen of it; or an arm goes out, and the middle moves alone. What moved less is right. */
static double moved(double place, double middle) { return fabs(place) < fabs(middle) ? place : middle; }

/* The frame goes to the screen now. What moves starts from where it is seen at this moment, which also evens out frames that
   came earlier or later than expected. */
void glide_frame_shown(void) {
    if (!complete) return;                              /* the same one again, with a menu over it */
    complete = false;
    double now = seconds(), part = gliding ? progress(now) : 1;
    double took = now - last_shown - last_extra, *usual = &work[last_blow_fell()];
    if (last_shown && took > 0.005 && took < 0.045) *usual += (took - *usual) * 0.2;    /* not when something else has held it up */

    static struct place next[GLIDE_THINGS];
    memset(next, 0, sizeof next);
    for (int i = 0; i < drawing_count; i++) {
        struct place *p = &places[drawings[i].thing], *to = &next[drawings[i].thing];
        *to = (struct place){true, drawings[i].x, drawings[i].y, drawings[i].middle_x, drawings[i].middle_y, 0, 0};
        double x = moved(to->x - p->x, to->middle_x - p->middle_x), y = moved(to->y - p->y, to->middle_y - p->middle_y);
        if (!p->known || drawings[i].new || fabs(x) > FARTHEST || fabs(y) > FARTHEST) continue;
        to->back_x = p->back_x * (1 - part) - x;
        to->back_y = p->back_y * (1 - part) - y;
    }
    memcpy(places, next, sizeof places);

    double extra = extra_time();
    gliding = taking_apart;
    if (gliding) {
        struct scene *s = drawn;
        drawn = shown;
        shown = s;
    }
    began = now;
    lasts = extra + *usual + LATE;
    last_shown = now;
    last_extra = extra;
}

/* ---- putting it together again ----------------------------------------------------------------------------------- */

static uint32_t palette[256];

static void palette_read(void) {
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        palette[i] = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16 | 0xFF000000u;
    }
}

/* Draw a rectangle of the game's pixels with its corner at (x, y) of the window, in steps of 1/N. */
static void put_pixels(uint32_t *window, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    for (int32_t v = y < 0 ? 0 : y; v < y + height * N && v < HEIGHT * N; v++) {
        int32_t row = (v - y) / N * width;
        for (int32_t u = x < 0 ? 0 : x; u < x + width * N && u < WIDTH * N; u++) {
            int32_t i = row + (u - x) / N;
            if (!solid || solid[i]) window[v * WIDTH * N + u] = palette[colors[i]];
        }
    }
}

/* Draw the frame as it is at this moment into `window`, all of it. `screen` is what the game shows, with (dx, dy) in its
   corner. Returns false if there is nothing to glide; then the game's own picture is right. */
bool glide_draw(uint32_t *window, const uint8_t *screen, int32_t dx, int32_t dy) {
    double now = seconds(), part = gliding ? progress(now) : 1;
    if (!shake.known || shake.x != dx || shake.y != dy) {       /* the shaking of the screen glides, too */
        double done = gliding ? (now - shake.began) / lasts : 1;
        if (done > 1) done = 1;
        bool from_here = shake.known && gliding;
        double x = from_here ? shake.from_x + (shake.x - shake.from_x) * done : dx;
        double y = from_here ? shake.from_y + (shake.y - shake.from_y) * done : dy;
        shake.known = true;
        shake.from_x = x, shake.from_y = y, shake.x = dx, shake.y = dy, shake.began = now;
    }
    if (!gliding) return false;
    double shaken = (now - shake.began) / lasts;
    if (shaken > 1) shaken = 1;
    if (part >= 1 && shaken >= 1 && now - began > lasts + 0.1) {        /* no frame has come: it is over */
        gliding = false;
        return false;
    }

    /* Something else has been drawn over the fight, or taken its place. */
    static uint8_t whole[WIDTH * HEIGHT];
    uint32_t changed = 0;
    memcpy(whole, shown->background, sizeof whole);
    for (int i = 0; i < shown->count; i++) {
        const struct part *p = &shown->parts[i];
        for (int32_t y = 0; y < p->height; y++)
            for (int32_t x = 0; x < p->width; x++) {
                uint32_t at = p->at + (uint32_t)(y * p->width + x);
                if (shown->solid[at]) whole[(p->y + y) * WIDTH + p->x + x] = shown->colors[at];
            }
    }
    for (uint32_t i = 0; i < sizeof whole; i++) changed += screen[i] != whole[i];
    if (changed > sizeof whole / 4) {
        gliding = false;
        return false;
    }

    palette_read();
    int32_t left = -(int32_t)lround((shake.from_x + (shake.x - shake.from_x) * shaken) * N);
    int32_t top = -(int32_t)lround((shake.from_y + (shake.y - shake.from_y) * shaken) * N);
    for (int32_t i = 0; i < WIDTH * N * HEIGHT * N; i++) window[i] = 0xFF000000u;
    put_pixels(window, shown->background, 0, WIDTH, HEIGHT, left, top);
    bool particles_done = false;
    for (int i = 0; i < shown->count; i++) {
        const struct part *p = &shown->parts[i];
        const struct place *at = &places[p->thing];
        if (p->in_front && !particles_done) particles_into(window, left, top), particles_done = true;
        double back_x = p->thing ? at->back_x * (1 - part) : 0;
        double back_y = p->thing && !p->only_sideways ? at->back_y * (1 - part) : 0;
        put_pixels(window, shown->colors + p->at, shown->solid + p->at, p->width, p->height,
                   left + p->x * N + (int32_t)lround(back_x * N), top + p->y * N + (int32_t)lround(back_y * N));
    }
    if (!particles_done) particles_into(window, left, top);
    if (!changed) return true;
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            static const uint8_t solid[1] = {1};
            int32_t i = y * WIDTH + x;
            if (screen[i] != whole[i]) put_pixels(window, screen + i, solid, 1, 1, left + x * N, top + y * N);
        }
    return true;
}
