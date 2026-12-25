/* The two racks of lamps in the Stadium, which bend and may flicker when a robot is slammed against a wall. Not part of the original,
 * where they are painted on the arena's picture.
 *
 * A rack is held at its end at the wall, so it bends like a beam: that end stays, and the other one swings the most, slowly, with a
 * faster and weaker tremble in it. The rack at the wall that is hit swings more than the other one.
 *
 * Every slam loosens the lamps a little more: the chance that they flicker is small at first and grows with each one, until the
 * fight is over. The lamps of a rack are in three groups, each with its own cable. In the same way, but far more rarely, a bulb or two fall
 * out (bulbs.c). */
#include <math.h>

#include "glow.h"
#include "guest.h"
#include "stadium.h"

enum { WIDTH = 320, N = PARTICLE_SCALE, GROUPS = 3, DIPS = 6 };

/* How it looks. Lengths are in the game's pixels, times in seconds. */
#define SWING 2.2f                      /* how far the free end goes at most, after the hardest slam */
#define MOST_SWING 3.2f                 /* and after several */
#define OTHER_SIDE 0.4f                 /* how much of a slam gets to the other rack */
#define SWINGS_PER_SECOND 2.6f
#define SWINGS_FOR 0.55f                /* until a third of it is left */
#define TREMBLES_PER_SECOND 9.0f
#define TREMBLES_FOR 0.2f
#define TREMBLE 0.35f
#define CHANCE 0.12f                    /* that a rack flickers at the first slam */
#define CHANCE_GROWS 0.13f              /* with each one */
#define MOST_CHANCE 0.9f
#define FALL_CHANCE 0.03f               /* the same for a bulb that falls, out of the rack at the wall that is hit */
#define FALL_CHANCE_GROWS 0.03f
#define MOST_FALL_CHANCE 0.25f
#define TWO_FALL 0.35                   /* so often it is two of them */
#define DARKEST 0.1f                    /* what is left of a lamp that is out */

/* Where they are in the picture: the line in the middle of each, and its two ends. The lower lamps are `shift` farther out. */
static const struct { float x, y, slope; int32_t outer, inner; float shift, groups[GROUPS - 1]; } places[2] = {
    {60, 43.0f, 0.3375f, 33, 97, 5, {62, 80}},
    {260, 44.5f, -0.296f, 292, 226, -4.5f, {264.5f, 245}},
};
enum { INSIDE = 5, REACH = 8, MARGIN = 4 /* pixels */ };

/* Times are in frames from now. */
struct group { float light; int32_t count; struct { float starts, lasts, light; } dips[DIPS]; };
static struct rack {
    float bend, speed, tremble, tremble_speed;
    float loose;                        /* how much the slams so far have done */
    struct group groups[GROUPS];
} racks[2];
static uint8_t is_rack[200 * WIDTH];    /* 1 + which one */

static float middle(int32_t side, float x) { return places[side].y + (x - places[side].x) * places[side].slope; }
static bool is_dark(uint8_t color) { return color == 208 || color == 209; }     /* their housing; the stands have these, too */
static bool is_bright(uint8_t color) { return color >= 212 && color <= 223; }

/* Find the pixels of a rack: all near its middle, and from there on those with its colours. */
static void rack_find(const uint8_t *picture, int32_t side) {
    int32_t from = side ? places[side].inner : places[side].outer, to = side ? places[side].outer : places[side].inner;
    for (int32_t x = from; x <= to; x++) {
        int32_t y = (int32_t)lroundf(middle(side, (float)x));
        for (int32_t way = -1; way <= 1; way += 2)
            for (int32_t k = 0; k <= REACH; k++) {
                uint8_t color = picture[(y + way * k) * WIDTH + x];
                if (k > INSIDE && !is_dark(color) && !is_bright(color)) break;
                is_rack[(y + way * k) * WIDTH + x] = (uint8_t)(1 + side);
            }
    }
}

void lamps_begin(const uint8_t *picture) {
    memset(is_rack, 0, sizeof is_rack);
    memset(racks, 0, sizeof racks);
    for (int32_t side = 0; side < 2; side++) {
        rack_find(picture, side);
        for (int32_t i = 0; i < GROUPS; i++) racks[side].groups[i].light = 1;
    }
    bulbs_begin(picture, is_rack);
}

/* ---- slams ---------------------------------------------------------------------------------------------------------- */

static void group_flickers(struct group *g) {
    float at = (float)stadium_between(0, 5);
    g->count = (int32_t)stadium_between(2, DIPS + 0.99);
    for (int32_t i = 0; i < g->count; i++) {
        bool last = i == g->count - 1;
        g->dips[i].starts = at;
        g->dips[i].lasts = (float)(last ? stadium_between(3, 16) : stadium_between(2, 6));
        g->dips[i].light = (float)stadium_between(DARKEST, 0.45);
        at += g->dips[i].lasts + (float)stadium_between(2, 8);
    }
}

/* A robot has hit a wall. A `strength` of 1 is as hard as it gets. */
void lamps_slam(bool left, float strength) {
    const float TURN = 2 * 3.14159265f;
    for (int32_t side = 0; side < 2; side++) {
        struct rack *r = &racks[side];
        float part = strength * (left == !side ? 1 : OTHER_SIDE);
        /* So fast that it gets as far as it should, up first. */
        r->speed -= part * SWING * TURN * SWINGS_PER_SECOND * 1.25f;
        r->tremble_speed -= part * SWING * TREMBLE * TURN * TREMBLES_PER_SECOND;
        float chance = CHANCE + CHANCE_GROWS * r->loose;
        float falls = FALL_CHANCE + FALL_CHANCE_GROWS * r->loose;
        r->loose += part;
        if (left == !side && stadium_between(0, 1) < fminf(falls, MOST_FALL_CHANCE) * (0.4f + 0.6f * part)) {
            bulb_loosen(side);
            if (stadium_between(0, 1) < TWO_FALL) bulb_loosen(side);
        }
        if (stadium_between(0, 1) >= (chance > MOST_CHANCE ? MOST_CHANCE : chance) * (0.4f + 0.6f * part)) continue;
        int32_t always = (int32_t)stadium_between(0, GROUPS - 0.01);
        for (int32_t i = 0; i < GROUPS; i++)
            if (i == always || stadium_between(0, 1) < 0.3 + 0.08 * r->loose) group_flickers(&r->groups[i]);
    }
}

static void spring(float *at, float *speed, float per_second, float lasts, float seconds) {
    float stiff = 2 * 3.14159265f * per_second;
    *speed -= (stiff * stiff * *at + 2 / lasts * *speed) * seconds;
    *at += *speed * seconds;
}

/* Whether they look any different from the frame before: one swings or flickers, or a bulb has just gone. */
bool lamps_moving(void) {
    bool any = bulbs_falling();
    for (int32_t side = 0; side < 2; side++) {
        const struct rack *r = &racks[side];
        any |= r->bend != 0 || r->speed != 0 || r->tremble != 0 || r->tremble_speed != 0;
        for (int32_t i = 0; i < GROUPS; i++) any |= r->groups[i].count || r->groups[i].light != 1;
    }
    return any;
}

void lamps_move(float frames) {
    const float STEP = 1 / 480.0f, OFF = 0.7f, ON = 1.3f;       /* frames, for a lamp to follow */
    int32_t steps = 1 + (int32_t)(frames / (float)STADIUM_FRAMES / STEP);
    float seconds = frames / (float)STADIUM_FRAMES / (float)steps;
    for (int32_t side = 0; side < 2; side++) {
        struct rack *r = &racks[side];
        for (int32_t i = 0; i < steps; i++) {
            spring(&r->bend, &r->speed, SWINGS_PER_SECOND, SWINGS_FOR, seconds);
            spring(&r->tremble, &r->tremble_speed, TREMBLES_PER_SECOND, TREMBLES_FOR, seconds);
        }
        if (fabsf(r->bend) + fabsf(r->tremble) < 0.02f && fabsf(r->speed) + fabsf(r->tremble_speed) < 0.5f) r->bend = r->speed = r->tremble = r->tremble_speed = 0;
        for (int32_t i = 0; i < GROUPS; i++) {
            struct group *g = &r->groups[i];
            float light = 1;
            int32_t left = 0;
            for (int32_t k = 0; k < g->count; k++) {
                g->dips[k].starts -= frames;
                if (g->dips[k].starts <= 0 && g->dips[k].starts + g->dips[k].lasts > 0) light = g->dips[k].light;
                if (g->dips[k].starts + g->dips[k].lasts > 0) left++;
            }
            if (!left) g->count = 0;
            g->light += (light - g->light) * (1 - expf(-frames / (light < g->light ? OFF : ON)));
            if (!left && g->light > 0.995f) g->light = 1;
        }
    }
}

float lamps_missing(bool left) {
    float sum = 0;
    for (int32_t i = 0; i < GROUPS; i++) sum += 1 - racks[!left].groups[i].light;
    return sum / GROUPS;
}

/* ---- their picture --------------------------------------------------------------------------------------------------- */

static float light_of(int32_t side, int32_t x, int32_t y) {
    float along = (float)x + ((float)y > middle(side, (float)x) ? places[side].shift : 0);
    int32_t i = 0;
    while (i < GROUPS - 1 && (side ? along < places[side].groups[i] : along > places[side].groups[i])) i++;
    return racks[side].groups[i].light;
}

static void lamp_put(int32_t u, int32_t v, int32_t side, int32_t x, int32_t y, uint8_t color) {
    enum { SOCKET = 210 };
    if (is_bright(color) && bulb_gone(x, y)) {
        stadium_put(u, v, stadium_color(SOCKET), 0);
        return;
    }
    struct rgb c = stadium_color(color);
    float light = is_bright(color) ? light_of(side, x, y) : 1;
    if (light < 1) {                                    /* they get dim and a little yellow, down to their dark glass */
        struct rgb dark = stadium_color(210);
        float red = powf(light, 0.85f), blue = powf(light, 1.35f);
        c.r = dark.r + (c.r - dark.r) * red, c.g = dark.g + (c.g - dark.g) * light, c.b = dark.b + (c.b - dark.b) * blue;
    }
    stadium_put(u, v, c, (uint8_t)((float)glow_of_background()[color] * light));
}

/* What is behind a rack, where it has moved away: more of the stands. */
static uint8_t behind(const uint8_t *picture, int32_t side, int32_t x, int32_t y) {
    enum { STANDS_BESIDE = 70 /* ten meshes of the net */ };
    for (int32_t k = x + (side ? -STANDS_BESIDE : STANDS_BESIDE);; k += side ? -7 : 7)
        if (!is_rack[y * WIDTH + k]) return picture[y * WIDTH + k];
}

/* How far down a rack is bent at the column `x`, which can be a part of one. */
float lamps_bent(int32_t side, float x) {
    const struct rack *r = &racks[side];
    /* The shapes of a beam that is held at one end, for its slow swing and for its tremble. */
    float part = (x - (float)places[side].outer) / (float)(places[side].inner - places[side].outer);
    float bent = r->bend * part * part * (3 - part) / 2 + r->tremble * part * part * (1 - 2.2f * (1 - part));
    return bent > MOST_SWING ? MOST_SWING : bent < -MOST_SWING ? -MOST_SWING : bent;
}

void lamps_draw(const uint8_t *picture) {
    for (int32_t side = 0; side < 2; side++) {
        int32_t outer = places[side].outer, inner = places[side].inner, from = side ? inner : outer, to = side ? outer : inner;
        for (int32_t u = from * N; u < (to + 1) * N; u++) {
            int32_t x = u / N;
            float bent = lamps_bent(side, (float)u / N);
            int32_t down = (int32_t)lroundf(bent * N), row = (int32_t)middle(side, (float)x);
            for (int32_t v = (row - REACH - MARGIN) * N; v < (row + REACH + MARGIN) * N; v++) {
                int32_t y = v / N, own = (v - down) / N;
                if (is_rack[own * WIDTH + x] == 1 + side) lamp_put(u, v, side, x, own, picture[own * WIDTH + x]);
                else if (is_rack[y * WIDTH + x] == 1 + side) stadium_put(u, v, stadium_color(behind(picture, side, x, y)), 0);
            }
        }
    }
}
