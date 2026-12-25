/* Fire: Pyros's flamethrower and jets, the engines of missiles, explosions, and the torches and fireballs of the Fire Pit. Not part of
 * the original.
 *
 * In the original it is painted into the pictures: flat shapes that stay the same for as long as a pose does. Here the window draws it,
 * in the pixels and colours of the game. What a picture has of it is looked at once (flames_make): how hot each place is, and which way
 * the fire goes there: out of a nozzle and away from the robot, up from a torch, or to all sides from an explosion. Around that it can
 * reach a little farther, most of all the way it goes, and up.
 *
 * Then noise streams along that way and makes it hotter and colder (flames_draw), so that tongues form, tear off and go out. A jet leaves
 * its nozzle evenly, and gets the more turbulent the farther it goes: it waves from side to side, and its noise gets stronger. On top of
 * that, flames come off (struct flame), which stay behind when the robot moves, and embers. When Pyros spins, its jets leave a ring of
 * fire (struct ring). How the painted fire gets out of the picture is in painted.c.
 *
 * The planes in the Desert are the only other thing with such colours: their guns get muzzle flashes instead (flash_draw). */
#include <stdlib.h>

#include "glow.h"
#include "har.h"
#include "icepit.h"
#include "painter.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = PA_WIDTH, HEIGHT = PA_HEIGHT };
enum { RED = 176, RED_END = 183, YELLOW = 200, YELLOW_END = 207, ORANGE = 240, ORANGE_END = 243 };      /* its colours, dark to bright */
enum { MOVE_SIZE = 0x230, PYROS = 3, NOVA = 10 };
#define TALL 1.2f                       /* a pixel is so many times as high as it is wide */

/* How it looks. Lengths are in pixels, times in frames, heat is 0..1. */
#define SEEN 0.28f                      /* the least heat that is seen */
#define JET 4.2f                        /* how fast the noise goes along a jet, */
#define BLAST 0.8f                      /* out of an explosion, */
#define RISE 1.0f                       /* and up a torch */
#define CALM 0.16f                      /* how much hotter or colder it makes a jet at the nozzle, */
#define WILD 0.50f                      /* where that ends, */
#define FLICKER 0.40f                   /* and anything else */
#define WAVES 4.5f                      /* so far a jet waves to each side at its end */
#define TONGUE 7.0f                     /* the length of one, */
#define NARROW 3.6f                     /* and its width */
#define FLAMES 0.10                     /* that come off in a frame, for the root of its pixels */
#define EMBERS 0.022

/* The ring of Pyros's spin: each jet leaves a slash behind it. Angles are in degrees. */
#define SLASH 205.0f                    /* how far one reaches around, */
#define SLASH_LASTS 11.0f               /* and how long it is seen */
#define SLASH_IN 21.0f                  /* how wide it is: towards the middle, */
#define SLASH_UP 8.0f                   /* and up */

/* ---- noise -------------------------------------------------------------------------------------------------------------- */

enum { TILE = 32 };                     /* it repeats after so many steps */
static float noise[TILE][TILE];         /* 0..1 */
static bool noise_ready;

static void noise_make(void) {
    uint32_t seed = 2097;
    for (int y = 0; y < TILE; y++)
        for (int x = 0; x < TILE; x++) noise[y][x] = (float)chance(&seed);
    noise_ready = true;
}

/* Smooth between the steps. */
static float noise_at(float x, float y) {
    float fx = floorf(x), fy = floorf(y), a = x - fx, b = y - fy;
    int u = (int)fx & (TILE - 1), v = (int)fy & (TILE - 1), u2 = (u + 1) & (TILE - 1), v2 = (v + 1) & (TILE - 1);
    a = a * a * (3 - 2 * a), b = b * b * (3 - 2 * b);
    float top = noise[v][u] + (noise[v][u2] - noise[v][u]) * a, bottom = noise[v2][u] + (noise[v2][u2] - noise[v2][u]) * a;
    return top + (bottom - top) * b;
}

/* ---- what is painted in a picture ---------------------------------------------------------------------------------------- */

enum { AROUND = 14 /* pixels that it can reach beyond the picture */, MOST_ROOTS = 160, MOST_GUNS = 2 };
enum way { UP, OUT, ALONG };            /* a torch, an explosion, a jet */
struct spot {                           /* a place of it */
    float heat;                         /* without the noise; below SEEN it only burns there now and then */
    float along, across;                /* its place in the noise */
    float wild;                         /* 0..1, how turbulent it is */
    float core;                         /* 0..1, how deep inside: there it stays hot */
    int8_t way_x, way_y;                /* where it goes, of length 100 */
    uint8_t way;
};
struct flames {
    int32_t width, height;              /* with AROUND on all sides */
    struct spot *spots;
    int count;                          /* pixels that are painted */
    bool blast;                         /* no more than an explosion */
    int guns;                           /* of a plane in the Desert, that fire in this picture: */
    struct point gun[MOST_GUNS];        /* their muzzles */
    bool plane;
    int turn;                           /* which picture of Pyros's spin it is, 1..5, or 0 */
    int roots;                          /* places where flames come off */
    struct { int16_t x, y; } root[MOST_ROOTS];
};

static bool is_red(int c) { return c >= RED && c <= RED_END; }
static bool is_orange(int c) { return c >= ORANGE && c <= ORANGE_END; }
static bool is_yellow(int c) { return c >= YELLOW && c <= YELLOW_END; }

static float heat_of(int c) {
    if (is_red(c)) return 0.05f + (float)(c - RED) * 0.055f;
    if (is_orange(c)) return 0.52f + (float)(c - ORANGE) * 0.09f;
    return is_yellow(c) ? 0.70f + (float)(c - YELLOW) * 0.035f : 0;
}

static int32_t part_of[DOWN * ACROSS];  /* which piece of fire a pixel is in, from 1 on */
static int32_t reached[DOWN * ACROSS];

/* Mark the piece of fire that `start` is in. Returns how many of its pixels are orange, which no other thing is. */
static int piece_mark(int32_t start, int32_t number, int *size) {
    static const int32_t next[8] = {-ACROSS, -ACROSS + 1, 1, ACROSS + 1, ACROSS, ACROSS - 1, -1, -ACROSS - 1};
    int32_t n = 0, orange = 0;
    reached[n++] = start, part_of[start] = number;
    for (int32_t k = 0; k < n; k++) {
        orange += is_orange(picture[reached[k]]);
        for (int i = 0; i < 8; i++) {
            int32_t at = reached[k] + next[i], c = picture[at];
            if (part_of[at] || !(is_red(c) || is_orange(c) || is_yellow(c))) continue;
            part_of[at] = number;
            reached[n++] = at;
        }
    }
    *size = n;
    return orange;
}

/* How a piece of fire goes: where it starts, and in which direction. */
struct stream { enum way way; struct point start, along; double length; };

/* `n` pixels in `reached` are one piece. `body` is the middle of the rest of the picture, if that has something. */
static struct stream stream_of(int n, bool torch, bool has_body, struct point body) {
    struct stream s = {.way = torch ? UP : OUT, .along = {0, -1}, .length = 1};
    struct point sum = {0, 0};
    for (int k = 0; k < n; k++) sum = plus(sum, point_of(reached[k]));
    struct point middle = times(sum, 1.0 / n);
    double xx = 0, yy = 0, xy = 0;
    for (int k = 0; k < n; k++) {
        struct point p = minus(point_of(reached[k]), middle);
        xx += p.x * p.x, yy += p.y * p.y, xy += p.x * p.y;
    }
    s.start = middle;
    if (torch) return s;
    double turn = 0.5 * atan2(2 * xy, xx - yy), spread = hypot(xx - yy, 2 * xy), all = xx + yy;
    if (!has_body && spread < 0.55 * all) return s;     /* it is round */
    s.way = ALONG;
    s.along = (struct point){cos(turn), sin(turn)};
    double sign = 0;
    if (has_body) sign = dot(minus(middle, body), s.along);
    else                                                /* from its hot end to the cold one */
        for (int k = 0; k < n; k++) sign -= (heat_of(picture[reached[k]]) - 0.5) * dot(minus(point_of(reached[k]), middle), s.along);
    if (sign < 0) s.along = times(s.along, -1);
    double first = 1e9, last = -1e9;
    for (int k = 0; k < n; k++) {
        double at = dot(minus(point_of(reached[k]), middle), s.along);
        first = fmin(first, at), last = fmax(last, at);
    }
    s.start = plus(middle, times(s.along, first));
    s.length = fmax(last - first, 4);
    return s;
}

/* The way it goes at `p`, and the place of that in the noise. */
static struct point spot_place(struct spot *to, const struct stream *s, struct point p) {
    const double BEFORE = 22, FAN = 34;                 /* a jet spreads as if it came from so far behind its nozzle */
    struct point way = {0, -1};
    if (s->way == UP) {
        to->along = (float)(-p.y * TALL / TONGUE), to->across = (float)(p.x / NARROW);
        to->wild = 1;
    } else if (s->way == OUT) {
        struct point from = {p.x - s->start.x, (p.y - s->start.y) * TALL};
        double away = length(from);
        way = away > 0.5 ? times(from, 1 / away) : way;
        to->along = (float)(away / TONGUE), to->across = (float)(atan2(from.y, from.x) / 6.2832 * TILE);
        to->wild = (float)fmin(1, away / 12);
    } else {
        struct point from = minus(p, minus(s->start, times(s->along, BEFORE)));
        double away = length(from), beside = atan2(cross(s->along, from), dot(s->along, from));
        way = times(from, 1 / fmax(away, 0.5));
        to->along = (float)((away - BEFORE) / TONGUE), to->across = (float)(beside * FAN / NARROW);
        double done = (away - BEFORE) / s->length;
        to->wild = (float)(done < 0 ? 0 : done > 1 ? 1 : done);
    }
    to->way = (uint8_t)s->way;
    to->way_x = (int8_t)lround(way.x * 100), to->way_y = (int8_t)lround(way.y * 100);
    return way;
}

/* How hot it is inside: the painted heat, but round pieces, which are painted flat, are hotter in the middle. */
static float depth_at(int32_t i) {
    enum { FAR = 8 };
    for (int32_t n = 1; n < FAR; n++)
        if (!painted[i - n] || !painted[i + n] || !painted[i - (int32_t)(n * ACROSS)] || !painted[i + (int32_t)(n * ACROSS)]) return (float)n;
    return FAR;
}
static int32_t inside_screen(int32_t i) { return i >= 8 * ACROSS && i < (DOWN - 8) * ACROSS; }

/* Add a piece, whose pixels are in `reached`. */
static void piece_add_spots(struct flames *f, int n, const struct stream *s) {
    const float EDGE = 0.44f;                           /* the heat at its edge, from which it falls outside */
    const float FALLS = 0.17f, LESS_ALONG = 0.11f, LESS_UP = 0.05f, MORE_BACK = 0.25f, LEAST = 0.035f, ON_BODY = 0.16f;
    for (int k = 0; k < n; k++) {
        int32_t i = reached[k], x = i % ACROSS - 1 + AROUND, y = i / ACROSS - 1 + AROUND;
        struct spot *to = &f->spots[y * f->width + x];
        struct point way = spot_place(to, s, point_of(i));
        float deep = inside_screen(i) ? depth_at(i) : 4, heat = heat_of(picture[i]);
        if (s->way == OUT) heat = fminf(heat, 0.34f + 0.085f * deep);
        to->heat = s->way == UP ? fmaxf(0.50f, 0.30f + 0.72f * heat) : fmaxf(0.34f, 0.18f + 0.82f * heat);      /* torches are painted with thin lines */
        to->core = fminf(1, (deep - 1) / 4);
        if (deep > 1) continue;
        for (int32_t v = -AROUND; v <= AROUND; v++)     /* around its edge */
            for (int32_t u = -AROUND; u <= AROUND; u++) {
                int32_t px = x + u, py = y + v, w = px - AROUND, h = py - AROUND;
                if (px < 0 || py < 0 || px >= f->width || py >= f->height || (!u && !v)) continue;
                bool in_picture = w >= 0 && h >= 0 && w < f->width - 2 * AROUND && h < f->height - 2 * AROUND;
                if (in_picture && painted[place(w, h)]) continue;
                float away = hypotf((float)u, (float)v * TALL), goes = (float)(u * way.x + v * way.y) / away, up = -(float)v / away;
                float falls = FALLS - LESS_ALONG * fmaxf(0, goes) - LESS_UP * fmaxf(0, up) + MORE_BACK * fmaxf(0, -goes);
                float reaches = EDGE - fmaxf(LEAST, falls) * away - (in_picture && picture[place(w, h)] >= 0 ? ON_BODY : 0);
                struct spot *at = &f->spots[py * f->width + px];
                if (reaches <= at->heat) continue;
                spot_place(at, s, (struct point){w + 0.5, h + 0.5});
                at->heat = reaches;
            }
    }
}

/* Explosions, whose last pictures have only red. */
static bool is_blast(gptr sprite) {
    enum { FIRST = 55, LAST = 57, OF_NOVA = 37 };
    for (uint32_t side = 0; side < 2; side++) {
        gptr har = U32(g_player1 + 4 * side);
        uint32_t move = (sprite - MOVE(har, 0)) / MOVE_SIZE;
        if (har && ((move >= FIRST && move <= LAST) || (move == OF_NOVA && I16(har + HAR_MODEL) == NOVA))) return true;
    }
    return false;
}

/* Which picture of its spin Pyros has here, 1..5, or 0: all moves with it have the same six, of which the first one doesn't turn yet. */
static int turn_of(gptr sprite) {
    static const uint8_t spins[] = {17, 22, 37, 38, 39}, widths[] = {62, 117, 143, 69, 134, 129};
    enum { SPRITES = 0x0C, SPRITE = 0x10 };
    for (uint32_t side = 0; side < 2; side++) {
        gptr har = U32(g_player1 + 4 * side);
        if (!har || I16(har + HAR_MODEL) != PYROS) continue;
        for (uint32_t k = 0; k < sizeof spins; k++) {
            uint32_t n = (sprite - (MOVE(har, spins[k]) + SPRITES)) / SPRITE;
            if (n < sizeof widths && I16(sprite + SPRITE_WIDTH) == widths[n]) return (int)n;        /* not in a file with other pictures */
        }
    }
    return 0;
}

static bool is_of_arena(gptr sprite, uint32_t from, uint32_t to) {
    return sprite - (BUTTON(U32(g_buttons), from) + BTN_SPRITES) < (to - from) * 0x1F8 + 25 * 0x10;
}

/* The piece of `n` pixels in `reached` is the flash of a plane's gun, which fires downwards: its muzzle is where that begins. */
static void gun_find(struct flames *f, int n) {
    enum { SHOT = 18 /* pixels: a smaller one is only what is left of the last shot */, ROWS = 3, BELOW_WING = 2 };
    int32_t top = DOWN;
    int count = 0;
    double sum = 0;
    if (n < SHOT || f->guns == MOST_GUNS) return;
    for (int k = 0; k < n; k++)
        if (reached[k] / ACROSS < top) top = reached[k] / ACROSS;
    for (int k = 0; k < n; k++)
        if (reached[k] / ACROSS < top + ROWS) sum += point_of(reached[k]).x, count++;
    f->gun[f->guns++] = (struct point){sum / count, point_of(top * ACROSS).y + BELOW_WING};
}

static void *flames_make(gptr sprite, uint32_t thing, const struct look *look) {
    enum { LEAST = 20, FEW = 4 /* orange pixels, in all and in a piece */, BODY = 60, TORCHES = 4, TEXTS = 6, TEXTS_END = 11, POINTS = 27 };
    int orange = 0, all = 0, red = 0, others = 0;
    struct point body = {0, 0};
    if (painted_choice() || is_of_arena(sprite, TEXTS, TEXTS_END) || is_of_arena(sprite, POINTS, POINTS)) return 0;
    bool plane = is_of_arena(sprite, 0, BUTTONS - 1) && arena_base() == ARENA_DESERT;
    if (is_of_arena(sprite, 0, BUTTONS - 1) && !plane && arena_base() != ARENA_FIRE_PIT) return 0;
    for (int32_t i = 0; i < DOWN * ACROSS; i++) {
        int c = picture[i];
        if (c < 0) continue;
        all++, orange += is_orange(c), red += is_red(c);
        if (!is_red(c) && !is_orange(c) && !is_yellow(c)) body = plus(body, point_of(i)), others++;
    }
    bool blast = is_blast(sprite) && !others;
    if (orange < LEAST && !(blast && (red > 0 || orange > 0))) return 0;
    bool torch = thing > GLIDE_ANIMATION && thing <= GLIDE_ANIMATION + TORCHES;
    if (others) body = times(body, 1.0 / others);

    struct flames *f = calloc(1, sizeof *f);
    if (!f) return 0;
    f->width = look->width + 2 * AROUND, f->height = look->height + 2 * AROUND;
    f->blast = blast;
    f->turn = turn_of(sprite);
    f->plane = plane;
    f->spots = calloc((size_t)(f->width * f->height), sizeof *f->spots);
    if (!f->spots) {
        free(f);
        return 0;
    }
    if (!noise_ready) noise_make();
    memset(part_of, 0, sizeof part_of);
    int pieces = 0;
    static int32_t starts[DOWN * ACROSS];
    for (int32_t i = ACROSS; i < (DOWN - 1) * ACROSS; i++) {
        int size, c = picture[i];
        if (part_of[i] || !(is_red(c) || is_orange(c) || is_yellow(c))) continue;
        int is_fire = piece_mark(i, pieces + 1, &size);
        if (is_fire < FEW && !blast && size > 12) continue;                     /* something else that is red; single sparks belong to it */
        for (int k = 0; k < size; k++) painted[reached[k]] = 1;
        starts[pieces++] = i;
        f->count += size;
    }
    memset(part_of, 0, sizeof part_of);
    for (int p = 0; p < pieces; p++) {
        int size;
        piece_mark(starts[p], p + 1, &size);
        if (plane) {
            gun_find(f, size);
            continue;
        }
        struct stream s = stream_of(size, torch, others > BODY, body);
        if (size < 8 && !torch) s.way = UP;
        piece_add_spots(f, size, &s);
    }
    int found = 0;                                      /* where flames come off: anywhere, but not close to a nozzle */
    uint32_t seed = sprite;
    for (int32_t y = AROUND; y < f->height - AROUND; y++)
        for (int32_t x = AROUND; x < f->width - AROUND; x++) {
            if (!painted[place(x - AROUND, y - AROUND)] || f->spots[y * f->width + x].wild < 0.3f) continue;
            int at = found < MOST_ROOTS ? found : (int)(chance(&seed) * (found + 1));
            found++;
            if (at < MOST_ROOTS) f->root[at].x = (int16_t)x, f->root[at].y = (int16_t)y;
        }
    f->roots = found < MOST_ROOTS ? found : MOST_ROOTS;
    return f;
}

static void flames_forget(void *own) {
    free(((struct flames *)own)->spots);
    free(own);
}

/* ---- what comes off it ------------------------------------------------------------------------------------------------------- */

struct flame { bool there, behind, ember; float x, y, from_x, from_y, speed_x, speed_y, left, lasts, size, heat; };
enum { MOST_FLAMES = 700 };
static struct flame loose[MOST_FLAMES];
static bool any_loose;
static uint32_t flame_seed = 1, steps;

static void rings_clear(void);
static void rings_step(const struct thing *things, int count);
static bool rings_there(void);

static void loose_clear(void) {
    rings_clear();
    memset(loose, 0, sizeof loose);
    any_loose = false;
}

static void loose_move(void) {
    const float SWIRL = 13, FLAME_SLOWS = 0.88f, EMBER_SLOWS = 0.95f, FLAME_RISES = 0.11f, EMBER_RISES = 0.035f, GROUND = 189;
    any_loose = false;
    for (int i = 0; i < MOST_FLAMES; i++) {
        struct flame *p = &loose[i];
        if (!p->there) continue;
        p->from_x = p->x, p->from_y = p->y;
        p->x += p->speed_x, p->y += p->speed_y;
        float slows = p->ember ? EMBER_SLOWS : FLAME_SLOWS, blows = p->ember ? 0.42f : 0.55f, now = (float)steps;     /* eddies carry it along */
        p->speed_x = p->speed_x * slows + (noise_at(p->x / SWIRL + 7, p->y / SWIRL + now * 0.045f) - 0.5f) * blows;
        p->speed_y = p->speed_y * slows + (noise_at(p->x / SWIRL + now * 0.045f, p->y / SWIRL + 19) - 0.5f) * blows - (p->ember ? EMBER_RISES : FLAME_RISES);
        if (p->y > GROUND && !p->behind) p->y = GROUND, p->speed_y = -fabsf(p->speed_y) * 0.4f;
        p->there = --p->left > 0;
        any_loose |= p->there;
    }
}

static void loose_add(const struct thing *t, const struct flames *f, bool ember) {
    static int next;
    struct flame *p = 0;
    for (int i = 0; i < MOST_FLAMES && !p; i++, next = (next + 1) % MOST_FLAMES)
        if (!loose[next].there) p = &loose[next];
    if (!p || !f->roots) return;
    int k = (int)(chance(&flame_seed) * f->roots);
    const struct spot *from = &f->spots[f->root[k].y * f->width + f->root[k].x];
    struct point at = on_screen(t, (struct point){f->root[k].x - AROUND + 0.5, f->root[k].y - AROUND + 0.5});
    float speed = from->way == ALONG ? JET * 0.75f : from->way == OUT ? 1.7f : 0.7f, way_x = from->way_x / 100.0f, way_y = from->way_y / 100.0f;
    speed *= (float)(0.5 + 0.8 * chance(&flame_seed));
    if (ember) speed *= from->way == OUT ? 1.5f : 0.9f;
    *p = (struct flame){.there = true, .behind = t->outside, .ember = ember, .x = (float)at.x, .y = (float)at.y, .from_x = (float)at.x, .from_y = (float)at.y};
    p->speed_x = (t->mirrored ? -way_x : way_x) * speed + (float)either(&flame_seed) * 0.5f;
    p->speed_y = (t->flipped ? -way_y : way_y) * speed + (float)either(&flame_seed) * 0.5f;
    p->left = p->lasts = (float)(ember ? 14 + 26 * chance(&flame_seed) : 5 + 8 * chance(&flame_seed));
    p->size = (float)(1.1 + 1.5 * chance(&flame_seed));
    p->heat = fminf(1, fmaxf(0.55f, from->heat + 0.12f)) * t->opacity;
    any_loose = true;
}

static void loose_step(const struct thing *things, int count) {
    int blasts = 0;
    steps++;
    loose_move();
    rings_step(things, count);
    for (int k = 0; k < count; k++) blasts += things[k].look->kind == FIRE && ((const struct flames *)things[k].look->own)->blast;
    for (int k = 0; k < count; k++) {
        const struct thing *t = &things[k];
        if (t->look->kind != FIRE) continue;
        const struct flames *f = t->look->own;
        double much = sqrt(f->count) * (f->blast && blasts > 6 ? 6.0 / blasts : 1) * (t->outside ? 0.4 : 1);         /* many explosions at once */
        for (int i = (int)(much * FLAMES + chance(&flame_seed)); i > 0; i--) loose_add(t, f, false);
        for (int i = (int)(much * EMBERS + chance(&flame_seed)); i > 0; i--) loose_add(t, f, true);
    }
}
static bool loose_there(void) { return any_loose || rings_there(); }

/* ---- drawing it ---------------------------------------------------------------------------------------------------------------- */

static void light_put(int32_t x, int32_t y, float heat) {
    if (x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && heat > lights[y][x]) lights[y][x] = heat;
}

/* The flash of a shot from a muzzle at `at`: a star with a hot middle, whose longest ray goes the way the gun fires, down. It looks
   different with every shot, and shrinks until the end of its frame, 0..1. */
static void flash_draw(struct point at, uint32_t seed, float part, float opacity) {
    enum { REACH = 15 };
    static const struct { float turn, length, wide; } rays[] = {        /* in degrees from down, and in pixels */
        {0, 11, 1.7f}, {48, 7, 1.0f}, {-48, 7, 1.0f}, {100, 5, 0.8f}, {-100, 5, 0.8f}, {24, 6, 0.8f}, {-24, 6, 0.8f},
    };
    enum { RAYS = sizeof rays / sizeof *rays };
    const float MIDDLE = 2.3f, left = 1 - 0.45f * part;
    float way_x[RAYS], way_y[RAYS], length[RAYS];
    for (int k = 0; k < RAYS; k++) {
        double turn = (rays[k].turn + either(&seed) * (k ? 16 : 5)) * M_PI / 180;
        way_x[k] = (float)sin(turn), way_y[k] = (float)cos(turn);
        length[k] = rays[k].length * (float)(k ? 0.45 + 0.8 * chance(&seed) : 0.8 + 0.4 * chance(&seed)) * left;
    }
    int32_t x0 = (int32_t)floor(at.x) - REACH, y0 = (int32_t)floor(at.y) - REACH;
    for (int32_t y = y0 < 0 ? 0 : y0; y <= y0 + 2 * REACH && y < HEIGHT; y++)
        for (int32_t x = x0 < 0 ? 0 : x0; x <= x0 + 2 * REACH && x < WIDTH; x++) {
            float dx = (float)x + 0.5f - (float)at.x, dy = ((float)y + 0.5f - (float)at.y) * TALL, away = hypotf(dx, dy);
            float heat = away < MIDDLE * left + 0.5f ? 1.22f - 0.12f * away : 0;
            for (int k = 0; k < RAYS; k++) {
                float along = dx * way_x[k] + dy * way_y[k], done = along / length[k], wide = rays[k].wide * (1 - done) + 0.3f;
                if (along < 0 || done >= 1 || fabsf(dx * way_y[k] - dy * way_x[k]) > wide) continue;
                heat = fmaxf(heat, 1.15f - 0.62f * done);
            }
            if (heat < SEEN) continue;
            lit_add(x, y, x + 1, y + 1);
            light_put(x, y, heat * opacity);
        }
}

static void flames_draw(const struct thing *t, double time) {
    const struct flames *f = t->look->own;
    for (int k = 0; k < f->guns; k++)
        flash_draw(on_screen(t, f->gun[k]), scramble(t->thing * 8 + (uint32_t)k, (uint32_t)(int64_t)floor(time)), (float)(time - floor(time)), 0.4f + 0.6f * t->opacity);
    if (f->plane) return;
    float own = (float)(t->thing % 16) * 1.7f, now = (float)fmod(time, TILE * 1000.0);
    static const float speeds[] = {[UP] = RISE, [OUT] = BLAST, [ALONG] = JET};
    int32_t step_x = t->mirrored ? -1 : 1, step_y = t->flipped ? -1 : 1;
    int32_t left = (int32_t)t->x - (t->mirrored ? 1 : 0) - step_x * AROUND, top = (int32_t)t->y - (t->flipped ? 1 : 0) - step_y * AROUND;
    lit_add(left < 0 ? 0 : t->mirrored ? left - f->width : left, t->flipped ? top - f->height : top, t->mirrored ? left + 1 : left + f->width, t->flipped ? top + 1 : top + f->height);
    if (lit.x0 < 0) lit.x0 = 0;
    if (lit.y0 < 0) lit.y0 = 0;
    if (lit.x1 > WIDTH) lit.x1 = WIDTH;
    if (lit.y1 > HEIGHT) lit.y1 = HEIGHT;
    for (int32_t y = 0; y < f->height; y++)
        for (int32_t x = 0; x < f->width; x++) {
            const struct spot *s = &f->spots[y * f->width + x];
            if (s->heat <= 0 && s->way != ALONG) continue;
            float streams = now * speeds[s->way] / TONGUE, heat = s->heat, core = s->core, strong = FLICKER;
            if (s->way == ALONG) {                      /* it waves: what is seen here is from a little to the side */
                if (s->heat <= 0) continue;
                float wave = (noise_at(s->along * 0.55f - streams * 0.55f, own + 3) - 0.5f) * 2 * WAVES * s->wild * s->wild;
                int32_t u = x + (int32_t)lroundf(-s->way_y * wave / 100), v = y + (int32_t)lroundf(s->way_x * wave / 100);
                if (u < 0 || v < 0 || u >= f->width || v >= f->height) continue;
                heat = f->spots[v * f->width + u].heat, core = f->spots[v * f->width + u].core;
                if (heat <= 0) continue;
                strong = CALM + (WILD - CALM) * s->wild;
            }
            float n = 0.64f * noise_at(s->along - streams, s->across + own) + 0.36f * noise_at(2 * s->along - 2.6f * streams, 2 * s->across - own + now * 0.05f);
            heat += (n - 0.5f) * 2 * strong * (1 - 0.5f * core);
            if (heat < SEEN) continue;
            light_put(left + step_x * x, top + step_y * y, heat * (0.4f + 0.6f * t->opacity));
        }
}

static void rings_draw(enum layer layer, float part);

static void loose_draw(enum layer layer, float part) {
    if (layer != OUTSIDE) rings_draw(layer, part);
    for (int i = 0; i < MOST_FLAMES; i++) {
        const struct flame *p = &loose[i];
        if (!p->there || layer != (p->behind ? OUTSIDE : IN_FRONT)) continue;
        float x = p->from_x + (p->x - p->from_x) * part, y = p->from_y + (p->y - p->from_y) * part, left = (p->left + 1 - part) / p->lasts;
        if (p->ember) {
            float glimmers = 0.75f + 0.5f * noise_at((float)i, (float)steps * 0.35f);
            int32_t u = (int32_t)floorf(x), v = (int32_t)floorf(y);
            if (u < 0 || v < 0 || u >= WIDTH || v >= HEIGHT) continue;
            lit_add(u, v, u + 1, v + 1);
            light_put(u, v, fminf(0.95f, 0.36f + 0.75f * left * glimmers));
            continue;
        }
        /* a tongue: round in front, pointed at the back, and frayed */
        const float LONG = 2.1f, FRAYS = 0.55f;
        float size = p->size * (0.5f + 0.6f * left), heat = p->heat * (0.42f + 0.60f * left), speed = hypotf(p->speed_x, p->speed_y) + 0.01f;
        float way_x = p->speed_x / speed, way_y = p->speed_y / speed, tail = size * (1 + fminf(LONG, speed * 1.4f));
        int32_t x0 = (int32_t)floorf(x - tail), x1 = (int32_t)ceilf(x + tail) + 1, y0 = (int32_t)floorf(y - tail), y1 = (int32_t)ceilf(y + tail) + 1;
        x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 > WIDTH ? WIDTH : x1, y1 = y1 > HEIGHT ? HEIGHT : y1;
        if (x0 >= x1 || y0 >= y1) continue;
        lit_add(x0, y0, x1, y1);
        for (int32_t v = y0; v < y1; v++)
            for (int32_t u = x0; u < x1; u++) {
                float dx = (float)u + 0.5f - x, dy = ((float)v + 0.5f - y) * TALL, along = dx * way_x + dy * way_y, beside = fabsf(dx * way_y - dy * way_x);
                float back = along < 0 ? -along / tail : along / size;
                if (back >= 1) continue;
                float wide = size * (along < 0 ? 1 - back : 1), away = back * back + (beside * beside) / (wide * wide + 0.15f);
                if (away >= 1) continue;
                light_put(u, v, heat * (1.05f - 0.5f * away) + (noise_at((float)u * 0.55f + (float)i, (float)v * 0.45f + (float)steps * 0.3f) - 0.5f) * FRAYS);
            }
    }
}

/* ---- the ring of Pyros's spin ---------------------------------------------------------------------------------------------------- */

/* The two jets lie opposite each other and turn by 72 degrees from picture to picture: from the right, 0, to the front, 90, and to the
   left. The game shows each picture for one to three frames; here the turn is even. Where the jets have been is kept for some frames, and
   a slash lies along that: pointed at the jet, wide and hot behind it, and thinner and thinner to its end. */
#define PER_PICTURE 72.0f
#define FIRST -36.0f                    /* the angle of the first picture */
#define RADIUS 68.0f                    /* of the ends of the jets, */
#define HIGH 29.0f                      /* so far above the robot's place, */
#define TILT 0.19f                      /* and how much of the circle is seen, as from a little above */
enum { TURNS = 5, PAST = 16 };
struct ring {
    bool turns, mirrored;               /* it does at the moment */
    int picture, shown, lasts;          /* the last one, for how many frames, and how long the one before was shown */
    float aim, opacity;
    int count;
    struct { float time, angle, x, y; } past[PAST];                     /* the newest first */
};
static struct ring rings[2];

static void rings_clear(void) { memset(rings, 0, sizeof rings); }

static bool ring_there(const struct ring *r) { return r->count > 1 && (float)steps - r->past[0].time < SLASH_LASTS; }
static bool rings_there(void) { return ring_there(&rings[0]) || ring_there(&rings[1]); }

static void ring_turn(struct ring *r, const struct thing *t, int picture) {
    const float BEYOND = PER_PICTURE * 0.65f;           /* so far beyond a picture's own angle it gets while that is shown */
    const int FIRST_LASTS = 3;
    gptr sprite = t->look->sprite;
    float x = (float)(t->mirrored ? t->x + I16(sprite + SPRITE_X) - 1 : t->x - I16(sprite + SPRITE_X)), y = (float)(t->y - I16(sprite + SPRITE_Y)) - HIGH;
    if (!r->turns || r->mirrored != t->mirrored) {      /* it begins */
        *r = (struct ring){.turns = true, .mirrored = t->mirrored, .picture = picture, .lasts = FIRST_LASTS, .count = 1};
        r->aim = FIRST + PER_PICTURE * (float)(picture - 1) + BEYOND;
        r->past[0].time = (float)steps - 1, r->past[0].angle = r->aim - PER_PICTURE;
        r->past[0].x = x, r->past[0].y = y;
    } else if (picture != r->picture) {
        r->aim += PER_PICTURE * (float)((picture - r->picture + TURNS) % TURNS);
        r->picture = picture, r->lasts = r->shown, r->shown = 0;
    }
    float angle = r->past[0].angle;
    int left = r->lasts - r->shown;                     /* it gets halfway to the next picture by the time that this one is likely to be over */
    angle += (r->aim - angle) / (float)(left > 1 ? left : 1);
    r->shown++;
    r->opacity = t->opacity;
    if (r->count < PAST) r->count++;
    memmove(r->past + 1, r->past, (size_t)(r->count - 1) * sizeof *r->past);
    r->past[0].time = (float)steps, r->past[0].angle = angle;
    r->past[0].x = x, r->past[0].y = y;
}

/* Flames and embers that fly off the end of a jet, the way it goes. */
static void ring_sheds(const struct ring *r) {
    enum { EACH = 3 };
    for (int i = 0; i < EACH; i++) {
        struct flame *p = 0;
        for (int k = 0; k < MOST_FLAMES && !p; k++)
            if (!loose[k].there) p = &loose[k];
        if (!p) return;
        double angle = (r->past[0].angle - 70 * chance(&flame_seed) + (chance(&flame_seed) < 0.5 ? 180 : 0)) * M_PI / 180, speed = 1.5 + 2.5 * chance(&flame_seed);
        float side = r->mirrored ? -1 : 1;
        *p = (struct flame){.there = true, .ember = chance(&flame_seed) < 0.6};
        p->x = p->from_x = r->past[0].x + side * RADIUS * (float)cos(angle), p->y = p->from_y = r->past[0].y + RADIUS * TILT * (float)sin(angle);
        p->speed_x = side * (float)((cos(angle) * 0.6 - sin(angle)) * speed), p->speed_y = (float)(cos(angle) * TILT * speed - 0.5 * chance(&flame_seed));
        p->left = p->lasts = (float)(p->ember ? 10 + 18 * chance(&flame_seed) : 4 + 6 * chance(&flame_seed));
        p->size = (float)(1.0 + chance(&flame_seed)), p->heat = 0.9f * r->opacity;
        any_loose = true;
    }
}

static void rings_step(const struct thing *things, int count) {
    for (uint32_t side = 0; side < 2; side++) {
        const struct thing *t = 0;
        for (int k = 0; k < count; k++)
            if (things[k].thing == GLIDE_ROBOT + side && things[k].look->kind == FIRE && ((const struct flames *)things[k].look->own)->turn) t = &things[k];
        if (t) ring_turn(&rings[side], t, ((const struct flames *)t->look->own)->turn), ring_sheds(&rings[side]);
        else rings[side].turns = false;
    }
}

/* The slash of one of the jets, `opposite` = 0 or 180 degrees from the first. */
static void slash_draw(const struct ring *r, float opposite, enum layer layer, float now, float x_now, float y_now) {
    const float ALONG = 0.7f, ACROSS_IT = 0.75f /* pixels from place to place */, POINT = 0.09f /* of its length */, FOLLOWS = 0.45f, SPREADS = 0.55f, RISES = 0.45f;
    float newest = r->past[0].time, part = r->turns ? now - (newest - 1) : 1;
    float head = r->past[1].angle + (r->past[0].angle - r->past[1].angle) * fminf(1, fmaxf(0, part));
    float oldest = r->past[r->count - 1].angle, reaches = fminf(SLASH, head - oldest), side = r->mirrored ? -1 : 1;
    int k = 0;
    if (reaches < 4) return;
    for (float back = 0; back < reaches; back += ALONG / RADIUS * 57.3f) {
        float angle = head - back;
        while (k + 2 < r->count && r->past[k + 1].angle > angle) k++;
        float whole = r->past[k].angle - r->past[k + 1].angle, of = whole > 0.01f ? (angle - r->past[k + 1].angle) / whole : 1;
        float age = now - (r->past[k + 1].time + (r->past[k].time - r->past[k + 1].time) * of);
        if (age < 0) age = 0;
        if (age >= SLASH_LASTS) break;
        float turned = (angle + opposite) * (float)M_PI / 180, c = cosf(turned), s = sinf(turned);
        if ((s < 0) != (layer == BEHIND)) continue;
        float done = back / reaches, fresh = 1 - age / SLASH_LASTS;
        float wide = (done < POINT ? sqrtf(done / POINT) : 1 - (done - POINT) / (1 - POINT)) * sqrtf(fresh);
        float x_then = r->past[k + 1].x + (r->past[k].x - r->past[k + 1].x) * of, y_then = r->past[k + 1].y + (r->past[k].y - r->past[k + 1].y) * of;
        float x0 = x_then + (x_now - x_then) * FOLLOWS, y0 = y_then + (y_now - y_then) * FOLLOWS - RISES * age;
        float width = fmaxf(1.5f, wide * (SLASH_IN + SLASH_UP)), wild = fminf(1, 0.25f + age / 5);
        for (float across = 0; across < width; across += ACROSS_IT) {
            float in = across / width, radius = RADIUS + SPREADS * age - in * wide * SLASH_IN;
            int32_t x = (int32_t)floorf(x0 + side * radius * c), y = (int32_t)floorf(y0 + radius * TILT * s - in * wide * SLASH_UP);
            if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) continue;
            /* its outer edge is sharp and hot; inwards it frays into tongues, which stay behind the jet */
            float n = 0.65f * noise_at((angle + opposite) * 0.075f + age * 0.35f, across * 0.30f - age * 0.5f) + 0.35f * noise_at((angle + opposite) * 0.17f, across * 0.6f + age);
            float heat = 1.12f - 0.62f * in - 0.38f * done - 0.42f * (1 - fresh) + (n - 0.5f) * 2 * (0.10f + 0.62f * in * wild + 0.25f * (1 - fresh));
            if (heat < SEEN) continue;
            lit_add(x, y, x + 1, y + 1);
            light_put(x, y, heat * (0.4f + 0.6f * r->opacity));
        }
    }
}

static void rings_draw(enum layer layer, float part) {
    bool glides = I32(g_fight_over) > 0;                /* then the robots do, too (glide.c); else they are at once where they are */
    for (int i = 0; i < 2; i++) {
        const struct ring *r = &rings[i];
        if (!ring_there(r)) continue;
        float of = glides && r->turns ? part : 1, x = r->past[1].x + (r->past[0].x - r->past[1].x) * of, y = r->past[1].y + (r->past[0].y - r->past[1].y) * of;
        for (int k = 0; k < 2; k++) slash_draw(r, 180.0f * (float)k, layer, (float)steps - 1 + part, x, y);
    }
}

/* Its colours, from the coldest to the hottest. */
static const uint8_t ramp[] = {178, 180, 181, 182, 183, 240, 240, 241, 242, 243, 243, 207, 207};
enum { SHADES = sizeof ramp };
static uint32_t shades[SHADES + 1];
static void shades_prepare(void) {
    uint8_t r, g, b;
    for (int i = 0; i <= SHADES; i++) {
        vga_palette_get(ramp[i < SHADES ? i : SHADES - 1], &r, &g, &b);
        if (i == SHADES) b = (uint8_t)((r + g + b) / 3 > b ? (r + g + b) / 3 : b);      /* nearly white */
        shades[i] = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16 | 0xFF000000u;
    }
}
static bool shade_of(float heat, uint32_t *color, uint8_t *glow) {
    const float HOTTEST = 1.06f;
    if (heat < SEEN) return false;
    int shade = (int)((heat - SEEN) / (HOTTEST - SEEN) * SHADES);
    *color = shades[shade < SHADES ? shade : SHADES];
    *glow = (uint8_t)(glow_of_shot(true) * (0.22f + 0.38f * fminf(1, heat)));
    return true;
}

const struct painter fire = {flames_make, flames_forget, loose_clear, flames_draw, loose_step, loose_there, loose_draw, shades_prepare, shade_of};
