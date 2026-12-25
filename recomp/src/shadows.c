/* The shadows of the robots in the Stadium. Not part of the original, where a robot has one, right below it: its picture, flat on the ground.
 *
 * The Stadium has a rack of lamps in each of its four corners. Two are in the picture, at the back; the other two are behind us. So a robot
 * has four shadows. Those of the lamps at the back fall towards us, those of the others to the back, where they go up the wall when it
 * jumps or stands near a side.
 *
 * Each shadow has to begin at the feet. The robots are drawn in perspective: the foot that is nearer to us is some rows lower on the
 * screen. So it is found out for each frame where a robot touches the ground (ground_find): each foot has its own row, and the
 * rest of the robot stands on the line between them. Each of its pixels is then a point in the room, at that depth and so high above the
 * ground, and the light of each rack is followed through it to the floor or a wall (light_ends). In a jump the line stays on the ground.
 *
 * A rack is a wide row of many lamps, and each of them has a shadow in a slightly different place. Together they are sharp only right at the
 * feet, and the higher up what casts it, the more a shadow is blurred. So a robot is cast in layers by height (`layers`), each with its own
 * blur, which are then added up. They are drawn finer than the game's pixels, as there are only a few rows of floor. While lamps
 * flicker, their shadow is fainter.
 *
 * The game's frame keeps its own shadow, and the fight doesn't know of these. What the window shows is made without it: see
 * shadows_frame_end, and scene_put in glide.c. What else has a shadow there and is drawn in a robot's colours, such as the doubles of Shadow, has these, too.
 * The shots that shot.c draws keep the original's, and what glows has none. */
#pragma GCC optimize("O3")                             /* most of it are loops over rows of pixels, which it turns into vectors */
#include <math.h>
#include <stdlib.h>

#include "guest.h"
#include "particles.h"
#include "runtime.h"
#include "shadows.h"
#include "shared.h"
#include "stadium.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE, RACKS = 4 };
enum { ROBOT_COLORS = 48 };                             /* of each of the two; nothing else has these */

/* How it looks: how much of the light on the ground comes from each rack. */
#define AT_THE_BACK 0.6f
#define BEHIND_US 0.57f
#define ON_WALLS 0.48f                                  /* on the walls they are fainter by so much */
#define FADES 150.0f                                    /* how high up something has to be for its shadow to be half as dark, in pixels */
#define RACK_WIDE 130.0f                                /* from the first lamp to the last; more = softer */
#define SHARPEST 2.7f                                   /* the blur at the feet, in pixels to each side */
#define FLATTER 0.25f                                   /* how much of the blur there is from the front to the back of the floor, as seen from here */
#define WALL_BLUR 0.6f                                  /* and up and down on the walls */

/* The room as in `rooms` (particles.c) and steel.c. x is from the middle, z behind the robots. */
#define HORIZON 144.0f
#define DISTANCE 290.0f
#define GROUND 190.0f                                   /* the row of the ground where the robots fight */
#define BACK 80.0f
#define SIDE 157.0f
#define NEAREST -75.0f                                  /* the floor below the screen */
/* The racks are higher and farther away than they look: as they are in the picture, the shadows would be long, thin streaks. */
#define LAMP_X 125.0f
#define LAMP_Z 135.0f
#define LAMP_HIGH 265.0f                                /* above the ground */

struct point { float x, high, z; };
static const struct { struct point at; float light; } racks[RACKS] = {
    {{-LAMP_X, LAMP_HIGH, LAMP_Z}, AT_THE_BACK}, {{LAMP_X, LAMP_HIGH, LAMP_Z}, AT_THE_BACK},
    {{-LAMP_X, LAMP_HIGH, -LAMP_Z}, BEHIND_US}, {{LAMP_X, LAMP_HIGH, -LAMP_Z}, BEHIND_US},
};

static bool there;
enum { FINE = 2, ACROSS = WIDTH * FINE, DOWN = HEIGHT * FINE, STEP = N / FINE };         /* a pixel has FINE by FINE parts, and a part STEP by STEP steps of the window */
static uint8_t rests[DOWN * ACROSS];                    /* how much light is left in each part, of 255 */
static int32_t rests_from, rests_to, rests_left, rests_right;           /* the rows and columns with less than all of it */
static bool known;                                      /* it has been worked out */

/* What the game's own shadows have changed in a frame, and which robots have one. */
static struct { bool there; uint8_t shadow, below; } own[ALL];
static uint8_t before[ALL];
static bool casts_drawn[2], casts[2];
static float lift_drawn[2], lift[2], lift_now[2];       /* how high each robot is above the ground, in pixels */

/* ---- the fight --------------------------------------------------------------------------------------------------------- */

void shadows_begin(void) {
    there = true;
    known = false;
    rests_from = rests_to = 0;
    memset(rests, 255, sizeof rests);
    memset(casts, 0, sizeof casts);
    memset(own, 0, sizeof own);
}
void shadows_stop(void) { there = false; }
bool shadows_there(void) { return there; }

static bool is_robot(uint32_t thing) { return thing >= GLIDE_ROBOT && thing < GLIDE_ANIMATION; }
/* Whether the window doesn't show the game's shadow of a thing. */
bool shadows_instead(uint32_t thing) { return there && thing >= GLIDE_OBJECT && thing < GLIDE_ANIMATION; }

void shadows_frame_begin(void) {
    if (!there) return;
    memset(own, 0, sizeof own);
    memset(casts_drawn, 0, sizeof casts_drawn);
}

/* Around drawing the game's shadow of a thing, which is `high` above the ground. */
void shadows_part_begin(uint32_t thing) {
    if (shadows_instead(thing)) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void shadows_part_end(uint32_t thing, int32_t high) {
    if (!shadows_instead(thing)) return;
    const uint8_t *now = mem + U32(g_frame_buffer);
    if (is_robot(thing)) casts_drawn[thing - GLIDE_ROBOT] = true, lift_drawn[thing - GLIDE_ROBOT] = (float)(high > 0 ? high : 0);
    for (uint32_t i = 0; i < ALL; i++) {
        if (now[i] == before[i]) continue;
        if (!own[i].there || own[i].shadow != before[i]) own[i].below = before[i];         /* or it falls on the other one's */
        own[i].there = true;
        own[i].shadow = now[i];
    }
}

/* The frame is complete: take them out of a copy of it, where nothing else has been drawn over them. */
void shadows_frame_end(uint8_t *frame) {
    for (uint32_t i = 0; there && i < ALL; i++)
        if (own[i].there && frame[i] == own[i].shadow) frame[i] = own[i].below;
}
void shadows_frame_shown(void) {
    memcpy(casts, casts_drawn, sizeof casts);
    memcpy(lift, lift_drawn, sizeof lift);
    memcpy(lift_now, lift, sizeof lift_now);
}

/* In slow motion a robot is seen so many pixels below its place in the frame. */
void shadows_moved(uint32_t thing, double down) {
    if (there && is_robot(thing)) lift_now[thing - GLIDE_ROBOT] = fmaxf(0, lift[thing - GLIDE_ROBOT] - (float)down);
}

/* ---- the window -------------------------------------------------------------------------------------------------------- */

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
static bool is_of(uint8_t color, uint32_t side) { return color && color / ROBOT_COLORS == side; }

/* In which row each column of a robot stands on the ground. Returns false if nothing of it is there. */
static bool ground_find(const uint8_t *robots, uint32_t side, float high, float ground[WIDTH]) {
    enum { DEEP = 9 /* rows between two feet at most */, FEW = 2 };
    const float FLAT = 192, LEAVES = 14;
    int32_t bottom[WIDTH], lowest = -1;
    for (int32_t x = 0; x < WIDTH; x++) {
        int32_t y = HEIGHT - 1;
        while (y >= 0 && !is_of(robots[y * WIDTH + x], side)) y--;
        bottom[x] = y;
        if (y > lowest) lowest = y;
    }
    if (lowest < 0) return false;
    /* What reaches down about as far as the lowest foot is a foot, too, and as deep in the room as its lowest pixel. */
    int32_t last = -1;                                  /* the end of the one before */
    for (int32_t x = 0; x < WIDTH; x++) {
        if (bottom[x] < lowest - DEEP) continue;
        int32_t end = x, sole = bottom[x];
        while (end + 1 < WIDTH && bottom[end + 1] >= lowest - DEEP && abs(bottom[end + 1] - bottom[end]) <= 3) end++, sole = bottom[end] > sole ? bottom[end] : sole;
        if (end - x + 1 <= FEW && sole < lowest) {      /* not one: a finger, or the end of a chain */
            x = end;
            continue;
        }
        for (int32_t k = x; k <= end; k++) ground[k] = (float)(sole + 1);
        for (int32_t k = last + 1; k < x; k++) ground[k] = last < 0 ? ground[x] : ground[last] + (ground[x] - ground[last]) * (float)(k - last) / (float)(x - last);
        last = x = end;
    }
    for (int32_t k = last + 1; k < WIDTH; k++) ground[k] = last < 0 ? (float)(lowest + 1) : ground[last];
    float leaves = smooth(high / LEAVES);               /* in the air the feet tell nothing about where it is above the ground */
    for (int32_t x = 0; x < WIDTH; x++) ground[x] = (ground[x] + high) * (1 - leaves) + FLAT * leaves;
    return true;
}

/* Where the light of a lamp through `p` ends: at (x, y) of the frame, in parts of a pixel. A pixel there is `size` times as large. */
enum surface { NOWHERE, FLOOR, WALL };
static enum surface light_ends(struct point p, struct point lamp, float *x, float *y, float *size) {
    enum surface on = FLOOR;
    if (p.high > 0.85f * LAMP_HIGH) return NOWHERE;
    float far = lamp.high / (lamp.high - p.high), way_x = p.x - lamp.x, way_z = p.z - lamp.z;
    if (lamp.z + far * way_z > BACK) far = (BACK - lamp.z) / way_z, on = WALL;
    if (fabsf(lamp.x + far * way_x) > SIDE) far = ((way_x > 0 ? SIDE : -SIDE) - lamp.x) / way_x, on = WALL;
    float z = lamp.z + far * way_z, near = DISTANCE / (DISTANCE + z);
    if (z < NEAREST || far < 1) return NOWHERE;
    float high = on == WALL ? lamp.high + far * (p.high - lamp.high) : 0;
    *x = (WIDTH / 2 + (lamp.x + far * way_x) * near) * FINE;
    *y = (HORIZON + (GROUND - HORIZON - high) * near) * FINE;
    *size = far * near;
    return on;
}

/* The layers end at these heights above the ground. */
enum { LAYERS = 9 };
static const float layers[LAYERS] = {5, 12, 22, 35, 52, 75, 110, 160, 1000};

/* The shadow of one layer for one rack, room to blur it, and those of all its layers. */
static uint8_t shadow[DOWN * ACROSS], softer[DOWN * ACROSS], sum_of[DOWN * ACROSS];
static struct box { int32_t x0, y0, x1, y1; } box, whole;

/* The pixels of the robots as points in the room, with how large things are there: 1 = where the robots fight. High up, where all is blurred,
   four of them are one, and `full` says how much of it there is. */
static struct solid { struct point at; float near, full; int32_t size; } solids[ALL];
static int32_t solid_count;

static void solids_find(const uint8_t *robots, uint32_t side, const float ground[WIDTH]) {
    const float COARSE_FROM = 22;                       /* one of `layers` */
    for (int32_t y = 0; y < HEIGHT; y += 2)
        for (int32_t x = 0; x < WIDTH; x += 2) {
            const uint8_t *p = &robots[y * WIDTH + x];
            const bool there_are[4] = {is_of(p[0], side), is_of(p[1], side), is_of(p[WIDTH], side), is_of(p[WIDTH + 1], side)};
            int32_t count = there_are[0] + there_are[1] + there_are[2] + there_are[3];
            if (!count) continue;
            float near = (ground[x] - HORIZON) / (GROUND - HORIZON), high = (ground[x] - ((float)y + 2)) / near, z = DISTANCE / near - DISTANCE;
            if (high >= COARSE_FROM) {
                solids[solid_count++] = (struct solid){{((float)x + 1 - WIDTH / 2) / near, high, z}, near, (float)count / 4, 2};
                continue;
            }
            for (int32_t k = 0; k < 4; k++) {
                int32_t u = x + k % 2, v = y + k / 2;
                if (!there_are[k]) continue;
                near = (ground[u] - HORIZON) / (GROUND - HORIZON);
                solids[solid_count++] = (struct solid){{((float)u + 0.5f - WIDTH / 2) / near, fmaxf(0, ground[u] - ((float)v + 1)) / near, DISTANCE / near - DISTANCE}, near, 1, 1};
            }
        }
}

/* Sort them by the layer they are in: those of layer n are from starts[n] on. */
static int32_t starts[LAYERS + 1];
static void solids_sort(void) {
    static struct solid all[ALL];
    static uint8_t in[ALL];
    int32_t next[LAYERS];
    memset(starts, 0, sizeof starts);
    for (int32_t i = 0; i < solid_count; i++) {
        in[i] = 0;
        while (in[i] < LAYERS - 1 && solids[i].at.high >= layers[in[i]]) in[i]++;
        starts[in[i] + 1]++;
    }
    for (int32_t n = 0; n < LAYERS; n++) starts[n + 1] += starts[n], next[n] = starts[n];
    memcpy(all, solids, (size_t)solid_count * sizeof *solids);
    for (int32_t i = 0; i < solid_count; i++) solids[next[in[i]]++] = all[i];
}

/* That of a layer. */
static void shadow_cast(struct point lamp, int32_t layer) {
    for (int32_t i = starts[layer]; i < starts[layer + 1]; i++) {
        float near = solids[i].near, u, v, size, above_u, above_v, other;
        struct point p = solids[i].at, above = p;
        above.high += (float)solids[i].size / near;
        enum surface on = light_ends(p, lamp, &u, &v, &size);
        if (on == NOWHERE) continue;
        if (light_ends(above, lamp, &above_u, &above_v, &other) != on) above_u = u, above_v = v;
        float wide = size / near * FINE / 2 * (float)solids[i].size, dark = 255 * solids[i].full / (1 + p.high / FADES) * (on == WALL ? ON_WALLS : 1);
        int32_t x0 = (int32_t)(fminf(u, above_u) - wide + 0.5f), x1 = (int32_t)(fmaxf(u, above_u) + wide + 0.5f);
        int32_t y0 = (int32_t)fminf(v, above_v), y1 = (int32_t)fmaxf(v, above_v) + 1;
        x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 > ACROSS ? ACROSS : x1, y1 = y1 > DOWN ? DOWN : y1;
        if (x0 >= x1 || y0 >= y1) continue;
        for (int32_t t = y0; t < y1; t++)
            for (int32_t s = x0; s < x1; s++)
                if (shadow[t * ACROSS + s] < (uint8_t)dark) shadow[t * ACROSS + s] = (uint8_t)dark;
        box.x0 = x0 < box.x0 ? x0 : box.x0, box.y0 = y0 < box.y0 ? y0 : box.y0, box.x1 = x1 > box.x1 ? x1 : box.x1, box.y1 = y1 > box.y1 ? y1 : box.y1;
    }
}

/* The average of `reach` steps to both sides, along a row of `length`. */
static void average_aside(uint8_t *to, const uint8_t *from, int32_t length, int32_t reach) {
    uint32_t sum = 0, part = 65536u / (uint32_t)(2 * reach + 1);
    for (int32_t k = -reach; k < length; k++) {
        if (k + reach < length) sum += from[k + reach];
        if (k - reach - 1 >= 0) sum -= from[k - reach - 1];
        if (k >= 0) to[k] = (uint8_t)(sum * part >> 16);
    }
}

/* The same up and down, for `rows` rows. It goes through them side by side, which is much faster than down each column. */
static void average_down(uint8_t *to, const uint8_t *from, int32_t length, int32_t rows, int32_t reach) {
    static uint16_t sums[ACROSS];
    uint32_t part = 65536u / (uint32_t)(2 * reach + 1);
    memset(sums, 0, sizeof sums);
    for (int32_t k = -reach; k < rows; k++) {
        const uint8_t *in = k + reach < rows ? from + (k + reach) * ACROSS : 0, *out = k - reach - 1 >= 0 ? from + (k - reach - 1) * ACROSS : 0;
        for (int32_t i = 0; in && i < length; i++) sums[i] += in[i];
        for (int32_t i = 0; out && i < length; i++) sums[i] -= out[i];
        for (int32_t i = 0; k >= 0 && i < length; i++) to[k * ACROSS + i] = (uint8_t)(sums[i] * part >> 16);
    }
}

/* Blur what is in the box by so many parts to each side and up and down, twice, so that it has no edges, and add it to the sum. */
static void layer_add(int32_t aside, int32_t down, int32_t down_on_walls) {
    const int32_t FLOOR_FROM = (int32_t)((HORIZON + (GROUND - HORIZON) * DISTANCE / (DISTANCE + BACK)) * FINE);
    int32_t more = 2 * (box.y0 < FLOOR_FROM ? down_on_walls : down);
    int32_t x0 = box.x0 - 2 * aside < 0 ? 0 : box.x0 - 2 * aside, x1 = box.x1 + 2 * aside > ACROSS ? ACROSS : box.x1 + 2 * aside;
    int32_t y0 = box.y0 - more < 0 ? 0 : box.y0 - more, y1 = box.y1 + more > DOWN ? DOWN : box.y1 + more, length = x1 - x0;
    /* What is on the floor doesn't get onto the wall behind it, nor the other way round. */
    int32_t between = FLOOR_FROM < y0 ? y0 : FLOOR_FROM > y1 ? y1 : FLOOR_FROM;
    int32_t walls = between - y0, below = walls * ACROSS;
    uint8_t *own = shadow + y0 * ACROSS + x0, *other = softer + y0 * ACROSS + x0, *all = sum_of + y0 * ACROSS + x0;
    for (int32_t y = 0; y < y1 - y0; y++) {
        average_aside(other + y * ACROSS, own + y * ACROSS, length, aside);
        average_aside(own + y * ACROSS, other + y * ACROSS, length, aside);
    }
    average_down(other, own, length, walls, down_on_walls);
    average_down(own, other, length, walls, down_on_walls);
    average_down(other + below, own + below, length, y1 - between, down);
    average_down(own + below, other + below, length, y1 - between, down);
    for (int32_t y = 0; y < y1 - y0; y++) {
        for (int32_t i = y * ACROSS; i < y * ACROSS + length; i++) {
            uint32_t sum = (uint32_t)all[i] + own[i];
            all[i] = (uint8_t)(sum > 255 ? 255 : sum);
        }
        memset(own + y * ACROSS, 0, (size_t)length);
    }
    whole.x0 = x0 < whole.x0 ? x0 : whole.x0, whole.y0 = y0 < whole.y0 ? y0 : whole.y0;
    whole.x1 = x1 > whole.x1 ? x1 : whole.x1, whole.y1 = y1 > whole.y1 ? y1 : whole.y1;
}

/* Whether anything that decides how the shadows look is another one than the last time. */
static bool has_changed(const uint8_t *robots) {
    static uint8_t last[ALL];
    static struct { bool casts[2]; float lift[2], missing[2]; } now, then;
    memcpy(now.casts, casts, sizeof casts);
    memcpy(now.lift, lift_now, sizeof lift_now);
    now.missing[0] = lamps_missing(true), now.missing[1] = lamps_missing(false);
    if (known && !memcmp(&now, &then, sizeof now) && !memcmp(robots, last, sizeof last)) return false;
    then = now;
    memcpy(last, robots, sizeof last);
    return known = true;
}

/* Work out how much light is left everywhere. */
static void rests_find(const uint8_t *robots) {
    const struct box NOTHING = {ACROSS, DOWN, 0, 0};
    const float MOST = 100;                             /* parts: average_down can't count more */
    float ground[WIDTH];
    solid_count = 0;
    if (rests_to > rests_from) memset(rests + rests_from * ACROSS, 255, (size_t)(rests_to - rests_from) * ACROSS);
    rests_from = DOWN, rests_to = 0, rests_left = ACROSS, rests_right = 0;
    for (uint32_t side = 0; side < 2; side++)
        if (casts[side] && ground_find(robots, side, lift_now[side], ground)) solids_find(robots, side, ground);
    solids_sort();
    for (int32_t k = 0; k < RACKS; k++) {
        whole = NOTHING;
        for (int32_t n = 0; n < LAYERS; n++) {
            float from = n ? layers[n - 1] : 0, middle = n < LAYERS - 1 ? (from + layers[n]) / 2 : from + 20;
            box = NOTHING;
            shadow_cast(racks[k].at, n);
            if (box.x1 <= box.x0) continue;
            /* As wide as the rack looks from there: half of that to each side, in two times. */
            float blur = fminf(MOST, (SHARPEST + RACK_WIDE / 2 * middle / (LAMP_HIGH - middle)) * FINE / 2);
            layer_add((int32_t)lroundf(blur), (int32_t)lroundf(blur * FLATTER), (int32_t)lroundf(blur * WALL_BLUR));
        }
        if (whole.x1 <= whole.x0) continue;
        uint16_t light = (uint16_t)(256 * racks[k].light * (k < 2 ? 1 - lamps_missing(k == 0) : 1));
        for (int32_t y = whole.y0; y < whole.y1; y++) {
            uint8_t *left = rests + y * ACROSS;
            const uint8_t *dark = sum_of + y * ACROSS;
            for (int32_t x = whole.x0; x < whole.x1; x++) left[x] = (uint8_t)((uint16_t)(left[x] * (uint16_t)(256 - ((uint16_t)(dark[x] * light) >> 8)) + 255) >> 8);
            memset(sum_of + y * ACROSS + whole.x0, 0, (size_t)(whole.x1 - whole.x0));
        }
        rests_from = whole.y0 < rests_from ? whole.y0 : rests_from, rests_to = whole.y1 > rests_to ? whole.y1 : rests_to;
        rests_left = whole.x0 < rests_left ? whole.x0 : rests_left, rests_right = whole.x1 > rests_right ? whole.x1 : rests_right;
    }
    if (rests_to < rests_from) rests_from = rests_to = 0;
}

/* Draw them into the window, where the frame's corner is at (left, top) in steps of 1/N. `robots` has their colours where they are, and 0
   elsewhere. With a `frame` only where that shows the bare `background`, and no `menu`. */
void shadows_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *robots, const uint8_t *frame, const uint8_t *background, const uint8_t *menu, int32_t *first, int32_t *last) {
    const gptr darker = 0x8C37B;                        /* REMAP_SHADOW in sprite.c: things have the game's shadows */
    if (!there || !(casts[0] || casts[1])) return;
    if (has_changed(robots)) rests_find(robots);
    for (int32_t y = rests_from; y < rests_to; y++) {
        enum { PARTS = 4, NONE = 256 };
        static uint16_t factors[WIDTH * N * PARTS];     /* of the four bytes of each step in these rows, of 256 */
        int32_t from = WIDTH * N, to = 0;
        for (int32_t x = rests_left; x < rests_right; x++) {
            uint32_t rest = rests[y * ACROSS + x];
            int32_t u = x * STEP + left, i = y / FINE * WIDTH + x / FINE;
            if (rest < 255 && ((menu && menu[i]) || (frame && frame[i] != background[i] && frame[i] != U8(darker + background[i])))) rest = 255;
            if (u < 0 || u + STEP > WIDTH * N) continue;
            for (int32_t k = 0; k < STEP * PARTS; k++) factors[u * PARTS + k] = (uint16_t)(rest == 255 ? NONE : rest + 1);
            if (rest == 255) continue;
            if (u < from) from = u;
            to = u + STEP;
        }
        for (int32_t v = y * STEP + top; v < (y + 1) * STEP + top && from < to; v++) {
            if (v < 0 || v >= HEIGHT * N) continue;
            uint32_t *line = window + v * WIDTH * N;
            uint8_t *bytes = (uint8_t *)line;
            /* What is seen through it gets darker as well: so of the opacity it is the rest that is multiplied. */
            for (int32_t u = from; u < to; u++) line[u] ^= 0xFF000000u;
            for (int32_t k = from * PARTS; k < to * PARTS; k++) bytes[k] = (uint8_t)((uint16_t)(bytes[k] * factors[k]) >> 8);
            for (int32_t u = from; u < to; u++) line[u] ^= 0xFF000000u;
            if (v < *first) *first = v;
            if (v >= *last) *last = v + 1;
        }
    }
}
