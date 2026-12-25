/* Electra's electricity and that of the Power Plant. Not part of the original.
 *
 * In the original it is painted into the pictures: straight lines, one or two pixels wide, that stay the same for as long as a pose
 * does. Here the window draws it. What the lines in a picture connect is found out once (look_make): where they branch and end, how
 * thick and how bright they are. Along each of them a discharge strikes some twenty times per second, every time on another way, with
 * branches of its own, and fades while the next one is there already. Now and then sparks fly off. All of it has the pixels and the
 * colours of the game, so that it looks like a part of the robot's picture.
 *
 * How the painted lines get out of the picture is in painted.c. */
#include <stdlib.h>

#include "glow.h"
#include "har.h"
#include "icepit.h"
#include "painter.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = PA_WIDTH, HEIGHT = PA_HEIGHT };
enum { ELECTRA = 4, MOVE_SIZE = 0x230, POWER_PLANT = 2 };
enum { WHITE = 223, COLDEST = 224, HOTTEST = 231 };     /* its colours: the middle of thick bolts, and from dark blue to nearly white */
#define TALL 1.2f                       /* a pixel is so many times as high as it is wide */

/* How it looks. Lengths are in pixels, times in frames. */
#define STRIKE 2.4                      /* a discharge lasts so long */
#define AFTERGLOW 0.55f                 /* how bright it still is when the next one comes */
#define THIN 0.30f                      /* a ray is one pixel wide, and so far beyond that it has lost half of its light */
#define THICKER 0.15f                   /* and how much wider that is for each pixel of the painted one */
#define ROUGH 0.20                      /* how far it strays from the straight line, of its length */
#define STRAYS 6.0                      /* but not farther than this */
#define BRANCH_EACH 24.0                /* one branch for so much of its length, on average */
#define SPARKS 0.007                    /* that fly off a pixel of it in a frame */

/* ---- numbers at random -------------------------------------------------------------------------------------- */

/* -1..1, going smoothly from one number to the next. */
static double wander(uint32_t seed, double time) {
    double whole = floor(time), part = time - whole;
    double a = scramble(seed, (uint32_t)(int64_t)whole) / 2147483648.0 - 1, b = scramble(seed, (uint32_t)(int64_t)whole + 1) / 2147483648.0 - 1;
    return a + (b - a) * part * part * (3 - 2 * part);
}

/* ---- what is painted in a picture ------------------------------------------------------------------------------ */

enum { MOST_NODES = 260, MOST_RAYS = 260, MOST_BALLS = 4 };

struct ray { int16_t from, to; bool loose, alone; float thick, heat; }; /* loose: nothing is at its end, alone: nor at its start; thick: half of it */
struct lines {
    int nodes, rays;
    struct point node[MOST_NODES];
    struct ray ray[MOST_RAYS];
    double length;                      /* of all rays, thick ones count more */
    int balls;                          /* round ones: Electra's ball lightning, and what grows on a raised hand */
    struct ball { struct point middle; double radius; } ball[MOST_BALLS];
};
static uint8_t bone[DOWN * ACROSS];
static float inside[DOWN * ACROSS];                     /* how far it is to the edge of the electricity */
static int16_t node_at[DOWN * ACROSS];                  /* 1 more than its number */
static const int32_t ring[8] = {-ACROSS, -ACROSS + 1, 1, ACROSS + 1, ACROSS, ACROSS - 1, -1, -ACROSS - 1};       /* clockwise from the top */

/* How far inside each pixel is, from 0.5 at the edge. */
static void inside_find(void) {
    static const struct { int32_t at; float far; } back[4] = {{-1, 1}, {-ACROSS, 1}, {-ACROSS - 1, 1.41f}, {-ACROSS + 1, 1.41f}};
    for (int32_t i = 0; i < DOWN * ACROSS; i++) inside[i] = painted[i] ? 1000 : 0;
    for (int32_t i = ACROSS; i < (DOWN - 1) * ACROSS; i++)
        for (int k = 0; k < 4 && painted[i]; k++) inside[i] = fminf(inside[i], inside[i + back[k].at] + back[k].far);
    for (int32_t i = (DOWN - 1) * ACROSS - 1; i >= ACROSS; i--)
        for (int k = 0; k < 4 && painted[i]; k++) inside[i] = fminf(inside[i], inside[i - back[k].at] + back[k].far);
    for (int32_t i = 0; i < DOWN * ACROSS; i++)
        if (painted[i]) inside[i] -= 0.5f;
}

/* Around a pixel of the bones: how many there are, and in how many places they begin. */
static int around(int32_t i, int *begins) {
    int count = 0;
    *begins = 0;
    for (int k = 0; k < 8; k++) {
        bool a = bone[i + ring[k]], b = bone[i + ring[(k + 1) % 8]];
        count += a;
        *begins += !a && b;
    }
    return count;
}

/* Make all lines one pixel wide (Zhang and Suen's way). */
static void bones_find(void) {
    static int32_t gone[DOWN * ACROSS];
    memcpy(bone, painted, sizeof bone);
    for (bool changed = true; changed;) {
        changed = false;
        for (int pass = 0; pass < 2; pass++) {
            int32_t n = 0;
            for (int32_t i = ACROSS; i < (DOWN - 1) * ACROSS; i++) {
                int begins;
                if (!bone[i]) continue;
                int count = around(i, &begins);
                if (count < 2 || count > 6 || begins != 1) continue;
                bool up = bone[i + ring[0]], right = bone[i + ring[2]], down = bone[i + ring[4]], left = bone[i + ring[6]];
                if (pass ? (up && right && left) || (up && down && left) : (up && right && down) || (right && down && left)) continue;
                gone[n++] = i;
            }
            for (int32_t k = 0; k < n; k++) bone[gone[k]] = 0;
            changed |= n > 0;
        }
    }
}

static int node_add(struct lines *l, struct point p) {
    if (l->nodes == MOST_NODES) return -1;
    l->node[l->nodes] = p;
    return l->nodes++;
}

/* Add a line of pixels between two nodes, as rays that are straight enough. */
static void rays_add(struct lines *l, const int32_t *way, int32_t first, int32_t last, int from, int to) {
    const double STRAIGHT = 1.6;
    double most = 0, thick = 0, heat = 0;
    int32_t bend = -1;
    for (int32_t k = first; k <= last; k++) {
        double away = from_line(point_of(way[k]), l->node[from], l->node[to]);
        if (away > most) most = away, bend = k;
        thick += inside[way[k]];
        heat += picture[way[k]] == WHITE ? 1 : (picture[way[k]] - COLDEST) / (double)(HOTTEST - COLDEST);
    }
    int middle = most > STRAIGHT && bend > first && bend < last ? node_add(l, point_of(way[bend])) : -1;
    if (middle >= 0) {
        rays_add(l, way, first, bend, from, middle);
        rays_add(l, way, bend, last, middle, to);
    } else if (l->rays < MOST_RAYS && last >= first) {
        l->ray[l->rays++] = (struct ray){(int16_t)from, (int16_t)to, false, false, (float)(thick / (last - first + 1)), (float)(heat / (last - first + 1))};
    }
}

/* Follow the bones from `from`, of which `i` is the next pixel. */
static void line_follow(struct lines *l, int from, int32_t start, int32_t i) {
    static int32_t way[DOWN * ACROSS];
    int32_t n = 0, last = start;
    int to = -1;
    way[n++] = start;
    for (;;) {
        bone[i] = 0;
        way[n++] = i;
        int32_t next = -1;
        for (int k = 0; k < 8 && to < 0; k++) {         /* a node ends it, but not the one it has just left */
            int at = node_at[i + ring[k]] - 1;
            if (at >= 0 && (at != from || n > 4)) to = at;
        }
        if (to >= 0) break;
        for (int k = 0; k < 8 && next < 0; k += 2)
            if (bone[i + ring[k]] && !node_at[i + ring[k]]) next = i + ring[k];
        for (int k = 1; k < 8 && next < 0; k += 2)
            if (bone[i + ring[k]] && !node_at[i + ring[k]]) next = i + ring[k];
        if (next < 0) break;
        last = i, i = next;
    }
    if (to < 0) to = node_add(l, point_of(i));
    if (to >= 0) rays_add(l, way, 0, n - 1, from, to);
}

/* Give the pixels of a crossing next to each other one node, in their middle. */
static void crossing_mark(struct lines *l, int32_t i, int number, struct point *sum, int *count) {
    int begins;
    if (!bone[i] || node_at[i] || (around(i, &begins), begins < 3)) return;
    node_at[i] = (int16_t)(number + 1);
    *sum = plus(*sum, point_of(i)), ++*count;
    for (int k = 0; k < 8; k++) crossing_mark(l, i + ring[k], number, sum, count);
}

static void lines_find(struct lines *l) {
    memset(node_at, 0, sizeof node_at);
    for (int32_t i = ACROSS; i < (DOWN - 1) * ACROSS && l->nodes < MOST_NODES; i++) {
        struct point sum = {0, 0};
        int count = 0, number = l->nodes;
        crossing_mark(l, i, number, &sum, &count);
        if (count) node_add(l, times(sum, 1.0 / count));
    }
    for (int32_t i = ACROSS; i < (DOWN - 1) * ACROSS; i++)              /* from each crossing */
        for (int k = 0; k < 8 && node_at[i]; k++)
            if (bone[i + ring[k]] && !node_at[i + ring[k]]) line_follow(l, node_at[i] - 1, i, i + ring[k]);
    for (int pass = 0; pass < 2; pass++)                /* then what has none: from its ends, and circles from anywhere */
        for (int32_t i = ACROSS; i < (DOWN - 1) * ACROSS; i++) {
            int begins;
            if (!bone[i] || node_at[i] || (!pass && around(i, &begins) != 1)) continue;
            bone[i] = 0;
            for (int k = 0; k < 8; k++)
                if (bone[i + ring[k]] && !node_at[i + ring[k]]) {
                    int from = node_add(l, point_of(i));
                    if (from >= 0) line_follow(l, from, i, i + ring[k]);
                    break;
                }
        }
}

/* Which rays end in nothing; and leave out the short ones that only come from the shape of a thick one's edge. */
static void ends_find(struct lines *l) {
    int uses[MOST_NODES] = {0}, kept = 0;
    float thickest[MOST_NODES] = {0};
    for (int k = 0; k < l->rays; k++) {
        const struct ray *r = &l->ray[k];
        uses[r->from]++, uses[r->to]++;
        thickest[r->from] = fmaxf(thickest[r->from], r->thick), thickest[r->to] = fmaxf(thickest[r->to], r->thick);
    }
    for (int k = 0; k < l->rays; k++) {
        struct ray r = l->ray[k];
        double size = length(minus(l->node[r.to], l->node[r.from]));
        if (uses[r.from] == 1 && uses[r.to] > 1) {
            int16_t from = r.from;
            r.from = r.to, r.to = from;
        }
        r.loose = uses[r.to] == 1 && uses[r.from] > 1;
        r.alone = uses[r.to] == 1 && uses[r.from] == 1;
        if (size < 1.2 || (r.loose && size < 1.3 * thickest[r.from])) continue;
        l->ray[kept++] = r;
        l->length += size * (1 + r.thick * 0.3);
    }
    l->rays = kept;
}

/* Electra's ball lightning is what is left of its picture without the rays. */
static void ball_find(struct lines *l) {
    struct point sum = {0, 0};
    int count = 0;
    for (int32_t i = 0; i < DOWN * ACROSS; i++)
        if (is_unpainted(i)) sum = plus(sum, point_of(i)), count++;
    if (count > 12) l->ball[l->balls++] = (struct ball){times(sum, 1.0 / count), sqrt((count + 20) / 3.14159)};      /* rays hide a part of it */
}

/* Other round ones: where the electricity is much thicker than the rays that come close. */
static void balls_find(struct lines *l) {
    const float SMALLEST = 3, THICKER_THAN_RAYS = 1.45f;
    while (l->balls < MOST_BALLS) {
        int32_t best = -1;
        for (int32_t i = 0; i < DOWN * ACROSS; i++) {
            if (inside[i] < SMALLEST || (best >= 0 && inside[i] <= inside[best])) continue;
            struct point p = point_of(i);
            bool known = false;
            for (int k = 0; k < l->rays && !known; k++)
                known = from_line(p, l->node[l->ray[k].from], l->node[l->ray[k].to]) < 3 && inside[i] < THICKER_THAN_RAYS * l->ray[k].thick;
            for (int k = 0; k < l->balls && !known; k++) known = length(minus(p, l->ball[k].middle)) < l->ball[k].radius + inside[i];
            if (!known) best = i;
        }
        if (best < 0) return;
        l->ball[l->balls++] = (struct ball){point_of(best), inside[best]};
    }
}

static bool is_electras(gptr sprite) {
    for (uint32_t side = 0; side < 2; side++) {
        gptr har = U32(g_player1 + 4 * side);
        if (har && I16(har + HAR_MODEL) == ELECTRA && sprite - MOVE(har, 0) < MOVES * MOVE_SIZE) return true;
    }
    return false;
}

static bool of_power_plant(gptr sprite) { return arena_base() == POWER_PLANT && sprite - (BUTTON(U32(g_buttons), 0) + BTN_SPRITES) < BUTTONS * 0x1F8; }

/* Whether a sprite can have some: Electra, what belongs to it, and the Power Plant. Others have only the same colours. */
static bool can_have(gptr sprite, uint32_t thing) {
    enum { CHOICE_ELECTRA = 22 /* its animation on the screen for choosing */, PICTURES = 25 /* that one can have */ };
    if (painted_choice()) return sprite - (BUTTON(U32(g_buttons), CHOICE_ELECTRA) + BTN_SPRITES) < PICTURES * 0x10;
    if (thing >= GLIDE_ROBOT && thing < GLIDE_ANIMATION) return I16(U32(g_player1 + 4 * (thing - GLIDE_ROBOT)) + HAR_MODEL) == ELECTRA;
    return is_electras(sprite) || of_power_plant(sprite);
}

static void *lines_make(gptr sprite, uint32_t thing, const struct look *look) {
    int32_t rays = 0;
    if (!can_have(sprite, thing)) return 0;
    for (int32_t i = 0; i < DOWN * ACROSS; i++) {
        painted[i] = picture[i] >= WHITE && picture[i] <= HOTTEST;
        rays += picture[i] >= COLDEST && picture[i] <= HOTTEST;
    }
    struct lines *l = rays ? calloc(1, sizeof *l) : 0;
    if (!l) return 0;
    inside_find();
    bones_find();
    lines_find(l);
    ends_find(l);
    if (!l->rays) {
        free(l);
        return 0;
    }
    if (look->width < 40 && look->height < 40 && is_electras(sprite)) ball_find(l);
    balls_find(l);
    return l;
}

/* ---- sparks ---------------------------------------------------------------------------------------------------------- */

struct spark { bool there, behind /* the fence, and so the robots */; float x, y, from_x, from_y, speed_x, speed_y, left, lasts, ground; };
enum { MOST_SPARKS = 500, CHOICE_GROUND = 97 /* on the screen for choosing */ };
static struct spark sparks[MOST_SPARKS];
static bool sparks_fly;
static uint32_t spark_seed = 1;

static void sparks_clear(void) {
    memset(sparks, 0, sizeof sparks);
    sparks_fly = false;
}

static void sparks_move(void) {
    const float FALLS = 0.13f, SLOWER = 0.955f, BOUNCES = 0.45f;
    sparks_fly = false;
    for (int i = 0; i < MOST_SPARKS; i++) {
        struct spark *s = &sparks[i];
        if (!s->there) continue;
        s->from_x = s->x, s->from_y = s->y;
        s->x += s->speed_x, s->y += s->speed_y;
        s->speed_x *= SLOWER, s->speed_y = s->speed_y * SLOWER + FALLS;
        if (s->y > s->ground && s->speed_y > 0) s->y = s->ground, s->speed_y *= -BOUNCES, s->speed_x *= 0.7f;
        s->there = --s->left > 0;
        sparks_fly |= s->there;
    }
}

/* Let `count` of them fly off a ray, all from the same place if they burst off it. */
static void sparks_add(const struct thing *t, const struct ray *r, int count, bool burst) {
    const struct lines *l = t->look->own;
    double part = 0;
    for (int i = 0; i < MOST_SPARKS && count; i++) {
        struct spark *s = &sparks[i];
        if (s->there) continue;
        if (!burst || !part) part = 0.02 + 0.98 * chance(&spark_seed);
        struct point p = on_screen(t, plus(times(l->node[r->from], 1 - part), times(l->node[r->to], part)));
        double angle = chance(&spark_seed) * 6.2832, speed = 0.5 + 2.3 * pow(chance(&spark_seed), 1.6) + (burst ? 1.0 : 0);
        *s = (struct spark){.there = true, .behind = t->outside, .x = (float)p.x, .y = (float)p.y, .from_x = (float)p.x, .from_y = (float)p.y};
        s->speed_x = (float)(cos(angle) * speed), s->speed_y = (float)(sin(angle) * speed - 0.7);
        s->left = s->lasts = (float)(7 + 17 * chance(&spark_seed));
        s->ground = (float)(painted_choice_shown() ? CHOICE_GROUND : s->behind ? HEIGHT /* it falls behind the platform */ : 186 + 10 * chance(&spark_seed));
        if (s->y > s->ground) s->ground = s->y + 1;
        count--;
        sparks_fly = true;
    }
}

static void sparks_step(const struct thing *things, int count) {
    const double BURSTS = 0.05;                         /* in a frame, for each thing */
    sparks_move();
    for (int k = 0; k < count; k++) {
        const struct thing *t = &things[k];
        if (t->look->kind != ELECTRICITY) continue;
        const struct lines *l = t->look->own;
        double due = fmin(l->length, 450) * SPARKS * t->opacity;
        for (int i = (int)(due + chance(&spark_seed)); i > 0; i--) sparks_add(t, &l->ray[(int)(chance(&spark_seed) * l->rays)], 1, false);
        if (chance(&spark_seed) < BURSTS * t->opacity) sparks_add(t, &l->ray[(int)(chance(&spark_seed) * l->rays)], 6 + (int)(6 * chance(&spark_seed)), true);
    }
}
static bool sparks_loose(void) { return sparks_fly; }

/* ---- drawing it --------------------------------------------------------------------------------------------------------- */

#define DARKEST 0.27f                   /* less light than this isn't seen */

/* Add a straight piece, one pixel wide. `wide` is how far beyond that it has lost half of its light, `bright` how much there is in
   its middle. */
static void piece_add(struct point a, struct point b, float wide_a, float wide_b, float bright_a, float bright_b) {
    const float HALF = 0.5f;                            /* a pixel */
    float most = fmaxf(wide_a, wide_b), bright = fmaxf(bright_a, bright_b);
    if (bright <= DARKEST) return;
    float reach = HALF + most * sqrtf(bright / DARKEST - 1);
    float ax = (float)a.x - HALF, ay = (float)a.y - HALF, bx = (float)b.x - HALF, by = (float)b.y - HALF;
    int32_t x0 = (int32_t)floorf(fminf(ax, bx) - reach), x1 = (int32_t)ceilf(fmaxf(ax, bx) + reach) + 1;
    int32_t y0 = (int32_t)floorf(fminf(ay, by) - reach), y1 = (int32_t)ceilf(fmaxf(ay, by) + reach) + 1;
    x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 > WIDTH ? WIDTH : x1, y1 = y1 > HEIGHT ? HEIGHT : y1;
    if (x0 >= x1 || y0 >= y1) return;
    lit_add(x0, y0, x1, y1);
    float along_x = bx - ax, along_y = (by - ay) * TALL, size = along_x * along_x + along_y * along_y, part_of = size > 0 ? 1 / size : 0;
    for (int32_t v = y0; v < y1; v++) {
        float y = ((float)v - ay) * TALL, *row = lights[v];
        for (int32_t u = x0; u < x1; u++) {
            float x = (float)u - ax, part = (x * along_x + y * along_y) * part_of;
            part = part < 0 ? 0 : part > 1 ? 1 : part;
            float dx = x - part * along_x, dy = y - part * along_y, wide = wide_a + (wide_b - wide_a) * part;
            float beyond = fmaxf(0, sqrtf(dx * dx + dy * dy) - HALF);
            float light = (bright_a + (bright_b - bright_a) * part) * wide * wide / (wide * wide + beyond * beyond);
            row[u] = light > row[u] ? light : row[u];
        }
    }
}

struct bolt { struct point from, to; float wide, bright; bool loose, alone; };

/* A discharge between two points, with branches: a line whose middle is moved aside, and so on for both halves. */
static void bolt_draw(struct bolt b, uint32_t seed, int depth) {
    enum { PIECES = 64 };
    const double SHORT = 9;                             /* such a one has no branches */
    const double PIECE = 1.5, FINER = 0.56;             /* the pieces' length; how far the next middle strays, compared to the one before */
    struct point p[PIECES + 1], way = minus(b.to, b.from);
    double size = length(way);
    if (size < 0.3) return;
    int pieces = 2;
    while (pieces < PIECES && size / pieces > PIECE) pieces *= 2;
    struct point side = {-way.y / size, way.x / size};
    double strays = fmin(size * ROUGH, STRAYS);
    p[0] = b.from, p[pieces] = b.to;
    for (int step = pieces / 2; step; step /= 2, strays *= FINER)
        for (int i = step; i < pieces; i += 2 * step) {
            p[i] = plus(middle(p[i - step], p[i + step]), times(side, either(&seed) * strays));
            p[i] = plus(p[i], times(way, either(&seed) * 0.25 * step / pieces));
        }
    const float LEFT = 0.3f;                            /* of it at a loose end */
    for (int i = 0; i < pieces; i++) {
        float shape[2];                                 /* 1 where it is whole */
        for (int k = 0; k < 2; k++) {
            float at = (float)(i + k) / (float)pieces;
            if (b.alone) at = fabsf(2 * at - 1);
            shape[k] = b.loose || b.alone ? 1 - (1 - LEFT) * at * at : 1;
        }
        piece_add(p[i], p[i + 1], b.wide * shape[0], b.wide * shape[1], b.bright * shape[0], b.bright * shape[1]);
    }
    if (!depth) return;
    for (int i = size < SHORT ? 0 : (int)(size / BRANCH_EACH + chance(&seed)); i > 0; i--) {
        int at = (int)(chance(&seed) * pieces);
        double turn = (0.35 + 0.8 * chance(&seed)) * (chance(&seed) < 0.5 ? -1 : 1), goes = (3 + 0.28 * size) * (0.4 + 0.8 * chance(&seed));
        goes = fmin(goes, 26);
        struct point on = times(way, goes / size), to = {on.x * cos(turn) - on.y * sin(turn), on.x * sin(turn) + on.y * cos(turn)};
        bolt_draw((struct bolt){p[at], plus(p[at], to), b.wide * 0.62f, b.bright * 0.66f, true, false}, scramble(seed, (uint32_t)i), depth - 1);
    }
}

/* Where a node is at the moment: they creep about a little. */
static struct point node_now(const struct thing *t, int node, uint32_t seed, double time, double most) {
    struct point p = ((const struct lines *)t->look->own)->node[node];
    seed = scramble(seed, (uint32_t)node);
    p.x += wander(seed, time / 5) * most, p.y += wander(seed + 1, time / 5) * most;
    return on_screen(t, p);
}

static void ray_draw(const struct thing *t, int k, double time) {
    const struct ray *r = &((const struct lines *)t->look->own)->ray[k];
    uint32_t seed = scramble(t->thing * 977, (uint32_t)k);
    double creeps = 0.6 + r->thick * 0.25;
    struct point from = node_now(t, r->from, t->thing, time, creeps), to = node_now(t, r->to, t->thing, time, creeps), way = minus(to, from);
    double strike = time / STRIKE + scramble(seed, 7) / 4294967296.0;      /* they don't all strike at once */
    float gone = (float)(strike - floor(strike)), bright = (0.72f + 0.38f * r->heat) * t->opacity, wide = THIN + THICKER * fmaxf(0, r->thick - 0.8f);
    int strands = r->thick > 5 ? 4 : r->thick > 2.8f ? 3 : r->thick > 2 ? 2 : 1;        /* thick ones are several together */
    for (int age = 0; age < 2; age++) {
        float left = age ? AFTERGLOW * (1 - gone) * (1 - gone) : 1 - 0.3f * gone;
        for (int strand = 0; strand < strands; strand++) {
            uint32_t s = scramble(seed + (uint32_t)strand, (uint32_t)(int64_t)floor(strike) - (uint32_t)age);
            struct bolt b = {from, to, wide * (strand ? 0.5f : 1), bright * left * (strand ? 0.75f : 1) * (float)(0.8 + 0.3 * chance(&s)), r->loose, r->alone};
            if (r->alone && !strand) {                  /* it reaches a little farther on both sides */
                double more = 0.15 + 0.35 * chance(&s);
                b.from = minus(from, times(way, more * chance(&s))), b.to = plus(to, times(way, more * chance(&s)));
            }
            if (r->loose) {                             /* it feels its way: each time in another direction, and as far as it gets */
                double turn = either(&s) * (r->thick > 2 ? 0.2 : 0.6), size = r->thick > 2 ? 0.85 + 0.3 * chance(&s) : 0.55 + 0.95 * chance(&s);
                b.to = plus(from, (struct point){(way.x * cos(turn) - way.y * sin(turn)) * size, (way.x * sin(turn) + way.y * cos(turn)) * size});
                if (r->thick < 1.4f && chance(&s) < 0.18) continue;
            }
            bolt_draw(b, s, strand || age ? 0 : 1);
        }
    }
}

/* A ball: hot in the middle, with a skin that never stays the same. */
static void ball_draw(const struct thing *t, int number, double time) {
    const struct ball *ball = &((const struct lines *)t->look->own)->ball[number];
    uint32_t own = t->thing * 31 + (uint32_t)number;
    struct point p = on_screen(t, ball->middle);
    double size = ball->radius * (0.95 + 0.12 * wander(own, time / 1.5));
    piece_add(p, p, (float)(size * 0.42), (float)(size * 0.42), 1.05f * t->opacity, 1.05f * t->opacity);
    for (int k = 0; k < 5; k++) {
        uint32_t seed = scramble(own + (uint32_t)k, (uint32_t)(time / STRIKE + k * 0.2));
        double a = chance(&seed) * 6.2832, b = a + 1.2 + 1.6 * chance(&seed), out = size * (0.8 + 0.35 * chance(&seed));
        struct bolt arc = {plus(p, (struct point){cos(a) * out, sin(a) * out}), plus(p, (struct point){cos(b) * out, sin(b) * out}), THIN, 0.8f * t->opacity, false, false};
        bolt_draw(arc, seed, 1);
    }
}

static void lines_draw(const struct thing *t, double time) {
    const struct lines *l = t->look->own;
    for (int k = 0; k < l->balls; k++) ball_draw(t, k, time);
    for (int k = 0; k < l->rays; k++) ray_draw(t, k, time);
}

static void sparks_draw(enum layer layer, float part) {
    const float WIDE = 0.25f, TAIL = 2.2f;              /* the way of so many frames is seen of it at once */
    for (int i = 0; i < MOST_SPARKS; i++) {
        const struct spark *s = &sparks[i];
        if (!s->there || layer != (s->behind ? OUTSIDE : IN_FRONT)) continue;
        struct point at = {s->from_x + (s->x - s->from_x) * part, s->from_y + (s->y - s->from_y) * part};
        struct point tail = {at.x - (s->x - s->from_x) * TAIL, at.y - (s->y - s->from_y) * TAIL};
        float left_of_it = (s->left + 1 - part) / s->lasts, bright = fminf(1.2f, 0.4f + 1.8f * left_of_it);
        piece_add(at, tail, WIDE, WIDE * 0.6f, bright, bright * 0.12f);
    }
}

/* The colours of light: the game's own ones of electricity, and white where it is hottest. */
enum { SHADES = HOTTEST - COLDEST + 2 };
static uint32_t shades[SHADES];
static void shades_prepare(void) {
    uint8_t r, g, b;
    for (int i = 0; i < SHADES; i++) {
        vga_palette_get(COLDEST + i > HOTTEST ? HOTTEST : COLDEST + i, &r, &g, &b);
        if (COLDEST + i > HOTTEST) r = g = b = r > g ? r > b ? r : b : g > b ? g : b;
        shades[i] = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16 | 0xFF000000u;
    }
}
static bool shade_of(float light, uint32_t *color, uint8_t *glow) {
    const float WHITE_FROM = 0.88f;
    int shade = (int)((light - DARKEST) / (WHITE_FROM - DARKEST) * (SHADES - 1));
    if (light < DARKEST) return false;
    *color = shades[shade < SHADES - 1 ? shade : SHADES - 1];
    *glow = (uint8_t)(glow_of_shot(true) * fminf(1, light));
    return true;
}

const struct painter electricity = {lines_make, free, sparks_clear, lines_draw, sparks_step, sparks_loose, sparks_draw, shades_prepare, shade_of};
