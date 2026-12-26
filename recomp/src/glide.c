/* Smooth slow motion when a robot is beaten or destroyed. Not part of the original.
 *
 * The fight then waits before every frame, up to 90 ms and a little less each time (advance_round in fight.c), so that the
 * picture stutters. It still does, and takes just as long, but the window shows what is in between: everything glides from
 * where it was in the last frame to where it is in this one, by the time the next one comes. So what is seen is one frame
 * behind, but only during the slow motion.
 *
 * For that the frame is taken apart while the game draws it: the background, and what each drawing after it has changed (a
 * part). The fight itself never sees any of this.
 *
 * Before the last blow that is also done for the frames in which the window shows another pose than the game (poses.c), or the
 * shadows that robots leave behind (trail.c). They are shown as they are, at once: nothing in them glides but these shadows. */
#include <math.h>
#include <stdlib.h>

#include "chains.h"
#include "dents.h"
#include "elements.h"
#include "flail.h"
#include "globe.h"
#include "glow.h"
#include "har.h"
#include "mirrors.h"
#include "night.h"
#include "painted.h"
#include "particles.h"
#include "plant.h"
#include "smoke.h"
#include "pearl.h"
#include "poses.h"
#include "rain.h"
#include "runtime.h"
#include "shadows.h"
#include "shine.h"
#include "shot.h"
#include "stadium.h"
#include "trail.h"
#include "wind.h"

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
    bool trail;                         /* no pixels: here come the shadows that robots leave behind */
    uint8_t step, steps;                /* it is only there in this one of so many equal parts of the frame's time, from 0; 0 steps = always */
    bool status;                        /* what is at the top of the screen, or a text */
};
struct scene {
    uint8_t background[WIDTH * HEIGHT];
    struct part parts[MOST_PARTS];
    int count;
    uint32_t used;
    uint8_t colors[MOST_PIXELS], solid[MOST_PIXELS];    /* solid: 1 more than how strongly the pixel shines */
};
static struct scene scenes[2], *drawn = &scenes[0], *shown = &scenes[1];

/* Where the drawings of this frame are, for the next one. */
static struct { uint16_t thing; bool new; double x, y, middle_x, middle_y; } drawings[220];
static int drawing_count;
static uint8_t before[WIDTH * HEIGHT];
/* The frame being drawn: it is needed in parts; it hasn't been shown yet; no time goes by (a pause, or the photo). */
static bool taking_apart, complete, standing;

static bool gliding, at_once;           /* the frame that is shown is put together from parts; and nothing in it glides */
static double began, lasts;             /* seconds */
static double last_shown, last_extra;
/* How long a frame takes besides what is known before, on average: in a fight, and after the last blow, where waits end late. */
static double work[2] = {0.021, 0.031};
/* The shaking of the screen, in pixels: where it is seen when the frame comes, and where the game had it then. It takes as long to
   get there as everything else, so that a robot hits the ground or a wall in the moment in which the screen begins to shake. */
static struct { double from_x, from_y, x, y; } shake;
/* So many columns at the edges of the screen's memory are black, as the game shakes them out of view. */
static int32_t black_left, black_right;
/* The frame being drawn, the one that is shown and the one before that, each complete. */
static uint8_t drawn_frame[WIDTH * HEIGHT], shown_frame[WIDTH * HEIGHT], frame_before[WIDTH * HEIGHT];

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
    gliding = at_once = complete = taking_apart = false;
    drawing_count = 0;
    last_shown = last_extra = lasts = 0;
    flashes = false;
    memset(&shake, 0, sizeof shake);
    trail_clear();
    black_left = black_right = 0;
}

/* ---- taking the frame apart --------------------------------------------------------------------------------- */

static const uint8_t *frame(void) { return mem + U32(g_frame_buffer); }

/* The background is in the frame buffer, and the drawings come now. */
void glide_frame_begin(void) {
    enum { PAUSED = 2 };
    standing = U8(g_replay_flags) & PAUSED;
    taking_apart = poses_wanted() || trail_there() || last_blow_fell();
    if (standing) taking_apart = false;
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

struct area { int32_t x0, y0, x1, y1; };

static uint8_t step_drawn, steps_drawn; /* of the frame's time: what is drawn now is only seen then */
void glide_step(uint32_t step, uint32_t steps) { step_drawn = (uint8_t)step, steps_drawn = (uint8_t)steps; }
static bool status_drawn;               /* it is one of the names, bars or other texts */
void glide_status(bool on) { status_drawn = on; }
static bool is_seen(const struct part *p, double part) {
    int32_t step = (int32_t)(part * p->steps);
    return !p->steps || (step < p->steps ? step : p->steps - 1) == p->step;
}

/* Make a part of what the drawing has changed in `area`. It belongs (dx, dy) farther than it was drawn. */
static void part_add(uint32_t thing, bool only_sideways, bool in_front, struct area area, int32_t dx, int32_t dy) {
    if (!taking_apart) return;
    const uint8_t *now = frame();
    int32_t top = -1, bottom = 0, left = WIDTH, right = 0;
    for (int32_t y = area.y0; y < area.y1; y++) {
        const uint8_t *a = before + y * WIDTH, *b = now + y * WIDTH;
        if (!memcmp(a + area.x0, b + area.x0, (size_t)(area.x1 - area.x0))) continue;
        int32_t x0 = area.x0, x1 = area.x1;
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
    *p = (struct part){(uint16_t)thing, only_sideways, in_front, (int16_t)(left + dx), (int16_t)(top + dy), (int16_t)(right - left), (int16_t)(bottom - top), drawn->used, .step = step_drawn, .steps = steps_drawn, .status = status_drawn};
    drawn->used += size;
    for (int32_t y = 0; y < p->height; y++)
        for (int32_t x = 0; x < p->width; x++) {
            int32_t i = (top + y) * WIDTH + left + x;
            uint32_t to = p->at + (uint32_t)(y * p->width + x);
            drawn->colors[to] = dents_color((uint32_t)i, now[i]);
            drawn->solid[to] = now[i] != before[i] ? (uint8_t)(1 + glow_drawn((uint32_t)i)) : 0;
            uint8_t behind_it;                          /* electricity and fire are drawn by the window */
            if (painted_hides((uint32_t)i, &behind_it)) drawn->colors[to] = behind_it, drawn->solid[to] = behind_it != 0;
        }
}

void glide_part_end(uint32_t thing, bool only_sideways, bool in_front) {
    part_add(thing, only_sideways, in_front, (struct area){0, 0, WIDTH, HEIGHT}, 0, 0);
}

/* A robot that leaves the screen, such as one that jumps into the hole in the Fire Pit, is cut off at its edge. In the window it is
   still on its way there, so the cut would be seen: it also needs what is outside of the frame. For that it is drawn once more, moved
   by (dx, dy), and BEYOND rows or columns at the edge become a part of their own. It has just been drawn, and g_text_box is the box it covers.
   Returns false if it doesn't get beyond this edge, or nothing glides. */
enum { BEYOND = 60, MARGIN = 20 };      /* pixels; another pose in the window can be larger than the game's by the second */
static const struct { int32_t dx, dy; struct area area; } edges[GLIDE_EDGES] = {
    {0, BEYOND, {0, 0, WIDTH, BEYOND}}, {0, -BEYOND, {0, HEIGHT - BEYOND, WIDTH, HEIGHT}},
    {BEYOND, 0, {0, 0, BEYOND, HEIGHT}}, {-BEYOND, 0, {WIDTH - BEYOND, 0, WIDTH, HEIGHT}},
};
static uint8_t whole[WIDTH * HEIGHT], behind[WIDTH * HEIGHT];     /* the frame with the robot, and without it */

bool glide_edge_begin(int edge, int32_t *dx, int32_t *dy) {
    const gptr box = g_text_box;
    const int32_t out[GLIDE_EDGES] = {-I32(box + 8), I32(box + 12) - HEIGHT, -I32(box), I32(box + 4) - WIDTH};
    if (!taking_apart || !last_blow_fell() || out[edge] <= -MARGIN) return false;
    uint8_t *now = mem + U32(g_frame_buffer);
    memcpy(whole, now, sizeof whole);
    memcpy(behind, before, sizeof behind);
    for (int32_t y = 0; y < HEIGHT; y++)                /* what is see-through gets the colours at the edge */
        for (int32_t x = 0; x < WIDTH; x++)
            now[y * WIDTH + x] = behind[edge == 0 ? x : edge == 1 ? (HEIGHT - 1) * WIDTH + x : y * WIDTH + (edge == 2 ? 0 : WIDTH - 1)];
    memcpy(before, now, sizeof before);
    *dx = edges[edge].dx, *dy = edges[edge].dy;
    return true;
}

void glide_edge_end(int edge, uint32_t thing, bool in_front) {
    part_add(thing, false, in_front, edges[edge].area, -edges[edge].dx, -edges[edge].dy);
    memcpy(mem + U32(g_frame_buffer), whole, sizeof whole);
    memcpy(before, behind, sizeof before);
}

/* Whether what is drawn now ends up in parts, and so can be another picture in the window than in the frame. After such a
   picture has become a part, glide_part_undo() takes it out of the frame. */
bool glide_takes_apart(void) { return taking_apart; }
void glide_part_undo(void) { memcpy(mem + U32(g_frame_buffer), before, sizeof before); }

/* What robots leave behind lies over what has been drawn so far, and below what comes now. */
void glide_trail_here(void) {
    if (taking_apart && trail_there() && drawn->count < MOST_PARTS) drawn->parts[drawn->count++] = (struct part){.trail = true, .at = drawn->used};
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

void glide_frame_end(void) {
    complete = !standing;
    if (complete) memcpy(drawn_frame, frame(), sizeof drawn_frame);
}

/* ---- the time between two frames ------------------------------------------------------------------------------ */

/* How much of the time until the next frame has gone by. */
static double progress(double now) {
    double part = lasts > 0 ? (now - began) / lasts : 1;
    return part < 0 ? 0 : part > 1 ? 1 : part;
}
double glide_progress(void) { return progress(seconds()); }
static double glided(double now) { return at_once ? 1 : progress(now); }

/* How far something has moved. With another pose the place a robot is drawn at can jump, while its picture lies as much the
   other way from it, so that nothing is seen of it; or an arm goes out, and the middle moves alone. What moved less is right. */
static double moved(double place, double middle) { return fabs(place) < fabs(middle) ? place : middle; }

/* The game's screen is shaken by so many pixels to the side: the columns that this moves out of view are black. */
static void columns_hidden(int32_t dx) {
    if (dx > black_left) black_left = dx;
    if (-dx > black_right) black_right = -dx;
}

/* Where the window's corner is in the frame, as the game shakes the screen now. */
static void shake_frame_shown(double part, bool was_gliding) {
    int32_t from = (int32_t)(vga_origin() - U32(g_screen + SCREEN_PIXELS2));
    int32_t dy = (from + (from < 0 ? -WIDTH / 2 : WIDTH / 2)) / WIDTH, dx = from - dy * WIDTH;
    shake.from_x = was_gliding ? shake.from_x + (shake.x - shake.from_x) * part : dx;
    shake.from_y = was_gliding ? shake.from_y + (shake.y - shake.from_y) * part : dy;
    shake.x = dx, shake.y = dy;
    black_left = black_right = 0;
    columns_hidden(dx);
}

#include <stdio.h>
#include <stdlib.h>
FILE *trace_file(void) { static FILE *f; static bool tried; if (!tried && getenv("T_TRACE")) f = fopen(getenv("T_TRACE"), "w"); tried = true; return f; }
int trace_frame;                        /* the number of the frame that is drawn */
static int trace_shown;
char trace_what[2][160];                /* each robot in it */
static char trace_seen[2][160];
/* The frame goes to the screen now. What moves starts from where it is seen at this moment, which also evens out frames that
   came earlier or later than expected. */
void glide_frame_shown(void) {
    if (!complete) return;                              /* the same one again, with a menu over it */
    complete = false;
    if (trace_file()) { fprintf(trace_file(), "F %d t %.1f before: progress %.2f lasted %.1f of %.1f | wanted %d | %s | %s\n", trace_frame, seconds() * 1e3, progress(seconds()), (seconds() - began) * 1e3, lasts * 1e3, taking_apart, trace_what[0], trace_what[1]); trace_shown = trace_frame; memcpy(trace_seen, trace_what, sizeof trace_seen); }
    double now = seconds(), part = gliding ? glided(now) : 1;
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

    memcpy(frame_before, shown_frame, sizeof frame_before);
    memcpy(shown_frame, drawn_frame, sizeof shown_frame);
    shake_frame_shown(part, gliding);

    trail_frame_shown();

    double extra = extra_time();
    gliding = taking_apart;
    at_once = !last_blow_fell();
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

/* What is seen of the frame, in the window: nothing is drawn beside it where the screen shakes. */
static struct area seen;

/* Draw a rectangle of the game's pixels with its corner at (x, y) of the window, in steps of 1/N. Without `solid` it is the
   background. */
static void put_pixels(uint32_t *window, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    const uint8_t *shines = glow_of_background();
    int32_t from = x < seen.x0 ? seen.x0 : x, to = x + width * N < seen.x1 ? x + width * N : seen.x1;
    size_t count = to > from ? (size_t)(to - from) : 0;
    for (int32_t v = y < seen.y0 ? seen.y0 : y; v < y + height * N && v < seen.y1; v++) {
        int32_t row = (v - y) / N * width;
        uint32_t *line = window + v * WIDTH * N;
        uint8_t *glow = glow_layer + v * WIDTH * N;
        if (!solid && v > seen.y0 && (v - y) % N) {           /* the same as the line above it, which is quicker to copy */
            memcpy(line + from, line + from - WIDTH * N, count * sizeof *line);
            memcpy(glow + from, glow + from - WIDTH * N, count);
            continue;
        }
        for (int32_t u = from; u < to; u++) {
            int32_t i = row + (u - x) / N;
            if (solid && !solid[i]) continue;
            line[u] = palette[colors[i]];
            glow[u] = solid ? solid[i] - 1 : (v - y) / N < GLOW_FROM ? 0 : shines[colors[i]];
        }
    }
}

/* Whether the screen has something at `i` that isn't part of the fight, such as a menu. The window can be drawn while the game is
   still copying the frame to the screen: what is left there of the one before doesn't count, nor do the black columns. */
static bool is_other(const uint8_t *screen, int32_t i) {
    int32_t x = i % WIDTH;
    return screen[i] != shown_frame[i] && screen[i] != frame_before[i] && x >= black_left && x < WIDTH - black_right;
}

/* The shadow on the ground that the part `i` is has been drawn, with its corner at (x, y): what robots leave behind darkens it, too, but not
   where it falls on a robot, which is in front of that. */
static void shadow_below_trail(uint32_t *window, int i, int32_t left, int32_t top, int32_t x, int32_t y) {
    static uint8_t solid[WIDTH * HEIGHT];
    const struct part *p = &shown->parts[i];
    memcpy(solid, shown->solid + p->at, (size_t)(p->width * p->height));
    for (int k = 0; k < i; k++) {
        const struct part *robot = &shown->parts[k];
        if (robot->only_sideways || robot->thing < GLIDE_ROBOT || robot->thing >= GLIDE_ANIMATION) continue;
        for (int32_t v = 0; v < p->height; v++)
            for (int32_t u = 0; u < p->width; u++) {
                int32_t column = p->x + u - robot->x, row = p->y + v - robot->y;
                if (column >= 0 && row >= 0 && column < robot->width && row < robot->height && shown->solid[robot->at + (uint32_t)(row * robot->width + column)])
                    solid[v * p->width + u] = 0;
            }
    }
    trail_over_shadow(window, left, top, solid, p->width, p->height, x, y);
}

/* The chains of the robot that part `i` shows, which is at (back_x, back_y) from its place in the frame: those behind it before its first part is
   drawn, and those in front after the last one. Without a window they are for the reflections in the Ice Pit. */
static void chains_put(uint32_t *window, int i, bool in_front, double back_x, double back_y, double part, int32_t left, int32_t top) {
    const struct part *p = &shown->parts[i];
    int beside = in_front ? i + 1 : i - 1;
    struct chains_picture c;
    if (p->only_sideways || p->thing < GLIDE_ROBOT || p->thing >= GLIDE_ANIMATION || (!window && !mirrors_there())) return;
    if (beside >= 0 && beside < shown->count && shown->parts[beside].thing == p->thing && !shown->parts[beside].only_sideways) return;
    if (!chains_picture(p->thing, in_front, part, &c)) return;
    int32_t x = c.x * N + (int32_t)lround(back_x * N), y = c.y * N + (int32_t)lround(back_y * N);
    if (window) put_pixels(window, c.colors, c.solid, c.width, c.height, left + x, top + y);
    else mirrors_scene_part(p->thing, c.colors, c.solid, c.width, c.height, x, y);
    if (window && rain_falls()) rain_robot_part(c.colors, c.solid, c.width, c.height, x, y);
}

/* A part with bars or texts, for a picture without some of them: only what the frame `bare` has there, too. */
static void status_put(uint32_t *window, const struct part *p, const uint8_t *bare) {
    static uint8_t solid[WIDTH * HEIGHT];
    for (int32_t i = 0; i < p->width * p->height; i++) {
        bool there = bare[(p->y + i / p->width) * WIDTH + p->x + i % p->width] == shown->colors[p->at + (uint32_t)i];
        solid[i] = there ? shown->solid[p->at + (uint32_t)i] : 0;
    }
    put_pixels(window, shown->colors + p->at, solid, p->width, p->height, p->x * N, p->y * N);
}

/* Put the frame that is shown together in `window`, all of it, as it is at `now`, with its corner at (left, top). With `bare` it is for the
   photo, see glide_picture. */
#include <stdio.h>
#include <stdlib.h>
static int count_robot[2];
static void scene_put(uint32_t *window, double now, int32_t left, int32_t top, const uint8_t *bare) {
    double part = glided(now);
    palette_read();
    seen = (struct area){left < 0 ? 0 : left, top < 0 ? 0 : top, WIDTH * N + (left < 0 ? left : 0), HEIGHT * N + (top < 0 ? top : 0)};
    put_pixels(window, shown->background, 0, WIDTH, HEIGHT, left, top);
    wind_scene_draw(window, left, top);
    stadium_scene_draw(window, left, top);
    night_scene_draw(window, left, top);
    plant_scene_draw(window, left, top);
    smoke_scene_draw(window, left, top);
    mirrors_scene_begin();
    globes_scene_begin();
    for (int i = 0; i < shown->count; i++) {
        const struct part *p = &shown->parts[i];
        const struct place *at = &places[p->thing];
        if (p->only_sideways || p->trail) continue;     /* shadows */
        shadows_moved(p->thing, at->back_y * (1 - part));
        chains_put(0, i, false, at->back_x * (1 - part), at->back_y * (1 - part), progress(now), 0, 0);
        if (is_seen(p, progress(now))) {
            int32_t x = p->x * N + (int32_t)lround(at->back_x * (1 - part) * N), y = p->y * N + (int32_t)lround(at->back_y * (1 - part) * N);
            mirrors_scene_part(p->thing, shown->colors + p->at, shown->solid + p->at, p->width, p->height, x, y);
            globes_scene_part(p->thing, shown->colors + p->at, shown->solid + p->at, p->width, p->height, x, y);
        }
        chains_put(0, i, true, at->back_x * (1 - part), at->back_y * (1 - part), progress(now), 0, 0);
    }
    mirrors_scene_draw(window, left, top);
    stadium_scene_front_draw(window, left, top);
    int last_robot = -1;                                /* sparks and scrap are in front of the robots or behind them */
    for (int i = 0; i < shown->count; i++)
        if (shown->parts[i].in_front && shown->parts[i].thing >= GLIDE_ROBOT && shown->parts[i].thing < GLIDE_ANIMATION) last_robot = i;
    bool behind_done = false, front_done = false;
    count_robot[0] = count_robot[1] = 0;
    trail_picture_begin();
    rain_robots_clear();
    for (int i = 0; i < shown->count; i++) {
        const struct part *p = &shown->parts[i];
        const struct place *at = &places[p->thing];
        if (p->trail) {
            trail_draw(window, left, top, progress(now) - !at_once);
            continue;
        }
        if (p->in_front && !behind_done) particles_into(window, left, top, true), behind_done = true;
        if (p->in_front && i > last_robot && !front_done) elements_scene_end(window, left, top), particles_into(window, left, top, false), front_done = true;
        if (p->status && bare) {
            status_put(window, p, bare);
            continue;
        }
        double back_x = p->thing ? at->back_x * (1 - part) : 0;
        double back_y = p->thing && !p->only_sideways ? at->back_y * (1 - part) : 0;
        int32_t x = p->x * N + (int32_t)lround(back_x * N), y = p->y * N + (int32_t)lround(back_y * N);
        if (shot_scene_draw(window, p->thing, p->only_sideways, left, top)) continue;
        if (p->only_sideways && shadows_instead(p->thing)) continue;            /* they have been drawn, with the walls */
        chains_put(window, i, false, back_x, back_y, progress(now), left, top);
        if (!is_seen(p, progress(now))) {
            chains_put(window, i, true, back_x, back_y, progress(now), left, top);
            continue;
        }
        if (!p->only_sideways && p->thing >= GLIDE_ROBOT && p->thing < GLIDE_ANIMATION) count_robot[p->thing - GLIDE_ROBOT]++;  /* T_COUNT */
        if (trace_file() && !p->only_sideways && p->thing >= GLIDE_ROBOT && p->thing < GLIDE_ANIMATION) fprintf(trace_file(), "S %d robot %d step %d/%d at %d %d size %d %d\n", trace_shown, p->thing - GLIDE_ROBOT, p->step, p->steps, x, y, p->width, p->height);
        if (p->only_sideways || !pearl_scene_draw(window, p->thing, x - p->x * N, y - p->y * N, left, top))
            put_pixels(window, shown->colors + p->at, shown->solid + p->at, p->width, p->height, left + x, top + y);
        wind_over_part(window, left, top, shown->colors + p->at, shown->solid + p->at, p->width, p->height, x, y);
        if (p->only_sideways) mirrors_over_shadow(window, left, top, shown->colors + p->at, shown->solid + p->at, p->width, p->height, x, y);
        if (p->only_sideways && trail_there()) shadow_below_trail(window, i, left, top, x, y);
        if (!p->only_sideways) shine_scene_part(window, p->thing, shown->colors + p->at, shown->solid + p->at, p->width, p->height, x, y, left, top);
        if (!p->only_sideways) element_scene_part(window, p->thing, x - p->x * N, y - p->y * N, left, top);
        if (rain_falls()) rain_robot_part(shown->colors + p->at, shown->solid + p->at, p->width, p->height, x, y);
        if (!p->only_sideways && (i + 1 == shown->count || shown->parts[i + 1].thing != p->thing || shown->parts[i + 1].only_sideways))
            painted_scene_draw(window, p->thing, left + x - p->x * N, top + y - p->y * N);
        chains_put(window, i, true, back_x, back_y, progress(now), left, top);
    }
    globes_scene_end();
    if (!behind_done) particles_into(window, left, top, true);
    if (!front_done) elements_scene_end(window, left, top), particles_into(window, left, top, false);
    if (getenv("T_COUNT") && (count_robot[0] > 1 || count_robot[1] > 1)) fprintf(stderr, "MANY %d %d parts %d at_once %d part %.2f\n", count_robot[0], count_robot[1], shown->count, at_once, progress(now));
    particles_rain_into(window, left, top, bare);
}

/* When everything in the frame that is shown gets to where the game has it. */
uint64_t glide_frame_ends(void) { return (uint64_t)((began + lasts) * 1e9) + 1000; }

/* Draw the frame that is shown into `picture` for the news, as the window has it, but without its shaking. If there is a frame `bare`, the
   texts that aren't in that one are left out. Returns false if it isn't put together from parts. */
bool glide_picture(uint32_t *picture, const uint8_t *bare) {
    if (!gliding) return false;
    scene_put(picture, seconds(), 0, 0, bare);
    return true;
}

/* Draw the frame as it is at this moment into `window`, all of it. `screen` is what the game shows, with (dx, dy) in its
   corner. Returns false if there is nothing to glide; then the game's own picture is right. */
bool glide_draw(uint32_t *window, const uint8_t *screen, int32_t dx, int32_t dy) {
    if (!gliding) { if (trace_file()) fprintf(trace_file(), "W %d t %.1f OWN not gliding | %s | %s\n", trace_shown, seconds() * 1e3, trace_seen[0], trace_seen[1]); return false; }
    double now = seconds(), part = glided(now);
    if (trace_file() && now - began > lasts + 0.1) fprintf(trace_file(), "L %d late by %.0f ms, kept %d\n", trace_shown, (now - began - lasts) * 1e3, poses_there());
    if (now - began > lasts + 0.1 && !poses_there()) {  /* no frame has come: it is over. But a robot stays as it is in a pause, or when a frame is late */
        gliding = false;
        return false;
    }

    /* Something else has been drawn over the fight, or taken its place. */
    uint32_t changed = 0;
    columns_hidden(dx);
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) changed += is_other(screen, i);
    bool in_pause = U8(g_replay_flags) & 2 && poses_there();                /* then it is a menu, which can be large */
    if (changed > WIDTH * HEIGHT / 4 && !in_pause) {
        gliding = false;
        if (trace_file()) fprintf(trace_file(), "W %d t %.1f GIVES UP changed %u\n", trace_shown, now * 1e3, changed);
        return false;
    }

    int32_t left = -(int32_t)lround((shake.from_x + (shake.x - shake.from_x) * part) * N);
    int32_t top = -(int32_t)lround((shake.from_y + (shake.y - shake.from_y) * part) * N);
    if (at_once) left = -dx * N, top = -dy * N;         /* the game can shake it between two frames */
    for (int32_t i = 0; (left || top) && i < WIDTH * N * HEIGHT * N; i++) window[i] = 0xFF000000u;
    if (trace_file()) fprintf(trace_file(), "W %d t %.1f PUT progress %.2f changed %u at_once %d shake %d %d | %s | %s\n", trace_shown, now * 1e3, progress(now), changed, at_once, dx, dy, trace_seen[0], trace_seen[1]);
    scene_put(window, now, left, top, 0);
    if (trace_file() && changed) {
        int32_t on[2] = {0, 0}, x0 = WIDTH, y0 = HEIGHT, x1 = 0, y1 = 0;
        for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
            if (!is_other(screen, i)) continue;
            int32_t x = i % WIDTH, y = i / WIDTH;
            x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
            if (screen[i] && screen[i] < 96) on[screen[i] / 48]++;
        }
        fprintf(trace_file(), "O %d over it: %u pixels in %d..%d x %d..%d, with colours of robots: %d and %d\n", trace_shown, changed, x0, x1, y0, y1, on[0], on[1]);
    }
    if (!changed) return true;
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            static const uint8_t solid[1] = {1};
            int32_t i = y * WIDTH + x;
            if (is_other(screen, i)) put_pixels(window, screen + i, solid, 1, 1, left + x * N, top + y * N);
        }
    return true;
}
