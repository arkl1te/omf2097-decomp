/* Finding the same places of a robot in all of its pictures. Not part of the original.
 *
 * The game only has pictures of the robots, and nothing that says which pixel is a part of the arm. So spots are spread over the
 * first picture, and looked for in the others: what is around a spot in one picture is around it in a similar one, too, and spots
 * next to each other move together. A spot that can't be found goes with its nearest neighbour.
 *
 * The first picture is the one from the mechanic's screen, where the robot stands with its legs together, seen from the front. From
 * there it goes to the one of those in which the robot stands that it is found best in, and then from each picture to those like
 * it, so that the steps are small. That takes some tenths of a second for a robot, so dents.c lets another thread do it, one robot
 * at a time. Nothing here may look at the game. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "follow.h"

enum { NOTHING = 0xFF };                /* else the colour, 0 to 2, in the high four bits and its shade in the low ones */
enum { APART = 5, CLOSEST = 2 };        /* pixels between spots: in the first picture, and in any */

/* ---- pictures --------------------------------------------------------------------------------------------------- */

/* One in half its size, with a margin around it, so that nobody has to look where it ends. */
enum { MARGIN = 20 };
struct small { int32_t width, height, pitch; uint8_t *cells; };

static uint8_t kind(uint8_t color) { return color && color < 48 ? color : NOTHING; }
static uint8_t kind_at(const struct body *b, int32_t x, int32_t y) {
    return x >= 0 && y >= 0 && x < b->width && y < b->height ? kind(b->colors[y * b->width + x]) : NOTHING;
}

/* How different two pixels are. */
static uint8_t differences[256][256];
static void differences_prepare(void) {
    enum { OTHER_COLOR = 10, EMPTY = 16 };
    for (int32_t a = 0; a < 256; a++)
        for (int32_t b = 0; b < 256; b++) {
            int32_t shades = abs((a & 15) - (b & 15));
            differences[a][b] = (uint8_t)(a == b ? 0 : a == NOTHING || b == NOTHING ? EMPTY : a >> 4 == b >> 4 ? shades : OTHER_COLOR + shades / 4);
        }
}

static struct small small_make(const struct body *b) {
    struct small s = {(b->width + 1) / 2, (b->height + 1) / 2, 0, 0};
    s.pitch = s.width + 2 * MARGIN;
    s.cells = malloc((size_t)(s.pitch * (s.height + 2 * MARGIN)));
    if (!s.cells) return s;
    memset(s.cells, NOTHING, (size_t)(s.pitch * (s.height + 2 * MARGIN)));
    for (int32_t y = 0; y < s.height; y++)
        for (int32_t x = 0; x < s.width; x++) {
            int32_t counts[3] = {0}, sums[3] = {0}, best = 0, all = 0;
            for (int32_t i = 0; i < 4; i++) {
                uint8_t c = kind_at(b, 2 * x + i % 2, 2 * y + i / 2);
                if (c == NOTHING) continue;
                counts[c >> 4]++, sums[c >> 4] += c & 15, all++;
            }
            for (int32_t i = 1; i < 3; i++) if (counts[i] > counts[best]) best = i;
            if (all >= 2) s.cells[(y + MARGIN) * s.pitch + x + MARGIN] = (uint8_t)(best << 4 | sums[best] / counts[best]);
        }
    return s;
}

/* ---- which picture is like which ---------------------------------------------------------------------------------- */

enum { SKETCH_WIDTH = 48, SKETCH_HEIGHT = 40, CELL = 4 };
struct sketch { uint8_t cells[SKETCH_HEIGHT * SKETCH_WIDTH]; double x, y; /* the middle of it, from the corner */ };

/* A coarse one, around its middle: 0 = nothing, up to 255. */
static void sketch_make(const struct body *b, struct sketch *s) {
    int32_t count = 0;
    double x = 0, y = 0;
    static uint16_t sums[SKETCH_HEIGHT * SKETCH_WIDTH];
    memset(sums, 0, sizeof sums);
    for (int32_t i = 0; i < b->width * b->height; i++)
        if (kind(b->colors[i]) != NOTHING) x += i % b->width, y += i / b->width, count++;
    s->x = count ? x / count : 0, s->y = count ? y / count : 0;
    for (int32_t i = 0; i < b->width * b->height; i++) {
        if (kind(b->colors[i]) == NOTHING) continue;
        int32_t u = (int32_t)floor((i % b->width - s->x) / CELL) + SKETCH_WIDTH / 2, v = (int32_t)floor((i / b->width - s->y) / CELL) + SKETCH_HEIGHT / 2;
        if (u >= 0 && v >= 0 && u < SKETCH_WIDTH && v < SKETCH_HEIGHT) sums[v * SKETCH_WIDTH + u] += (uint16_t)(7 + b->colors[i] % 16 / 2);
    }
    for (int32_t i = 0; i < SKETCH_HEIGHT * SKETCH_WIDTH; i++) s->cells[i] = (uint8_t)(sums[i] > 255 ? 255 : sums[i]);
}

static int32_t sketches_differ(const struct sketch *a, const struct sketch *b) {
    int32_t sum = 0;
    for (int32_t i = 0; i < SKETCH_HEIGHT * SKETCH_WIDTH; i++) sum += abs(a->cells[i] - b->cells[i]);
    return sum;
}

/* ---- finding the spots of one picture in another ------------------------------------------------------------------ */

enum { REACH = 12, AROUND = 3 };        /* in the small pictures: how far to look, and the size of what is compared */
enum { WAYS = 2 * REACH + 1, SIDE = 2 * AROUND + 1, CANDIDATES = 12, NEIGHBORS = 6 };
struct candidate { int16_t x, y; int32_t cost; };       /* a way in small pixels, and how different it looks there */

static int32_t patches_differ(const struct small *a, int32_t ax, int32_t ay, const struct small *b, int32_t bx, int32_t by) {
    int32_t sum = 0;
    for (int32_t y = -AROUND; y <= AROUND; y++) {
        const uint8_t *p = a->cells + (ay + MARGIN + y) * a->pitch + ax + MARGIN - AROUND, *q = b->cells + (by + MARGIN + y) * b->pitch + bx + MARGIN - AROUND;
        for (int32_t x = 0; x < SIDE; x++) sum += differences[p[x]][q[x]];
    }
    return sum;
}

static int32_t candidates_find(const struct small *a, int32_t ax, int32_t ay, const struct small *b, int32_t base_x, int32_t base_y, int32_t farther, struct candidate *out) {
    int32_t costs[WAYS][WAYS], count = 0;
    for (int32_t v = 0; v < WAYS; v++)
        for (int32_t u = 0; u < WAYS; u++) {
            int32_t x = ax + base_x + u - REACH, y = ay + base_y + v - REACH;
            bool there = x >= 0 && y >= 0 && x < b->width && y < b->height && b->cells[(y + MARGIN) * b->pitch + x + MARGIN] != NOTHING;
            costs[v][u] = there ? patches_differ(a, ax, ay, b, x, y) + farther * (abs(u - REACH) + abs(v - REACH)) : 1 << 20;
        }
    for (int32_t v = 0; v < WAYS; v++)
        for (int32_t u = 0; u < WAYS; u++) {
            int32_t c = costs[v][u];
            if (c >= 1 << 20) continue;
            bool lowest = true;
            for (int32_t i = 0; i < 9 && lowest; i++) {
                int32_t p = u + i % 3 - 1, q = v + i / 3 - 1;
                if (p >= 0 && q >= 0 && p < WAYS && q < WAYS && (costs[q][p] < c || (costs[q][p] == c && i < 4))) lowest = false;
            }
            if (!lowest || (count == CANDIDATES && c >= out[count - 1].cost)) continue;
            int32_t at = count < CANDIDATES ? count++ : count - 1;
            for (; at && out[at - 1].cost > c; at--) out[at] = out[at - 1];
            out[at] = (struct candidate){(int16_t)(base_x + u - REACH), (int16_t)(base_y + v - REACH), c};
        }
    return count;
}

/* The exact place, near where the small pictures have it. Returns how different it looks there. */
static int32_t place_exactly(const struct body *a, int32_t ax, int32_t ay, const struct body *b, int32_t *bx, int32_t *by) {
    enum { NEAR = 2, FINE = 4 };
    int32_t best = 1 << 20, best_x = *bx, best_y = *by;
    for (int32_t v = *by - NEAR; v <= *by + NEAR; v++)
        for (int32_t u = *bx - NEAR; u <= *bx + NEAR; u++) {
            if (kind_at(b, u, v) == NOTHING) continue;
            int32_t sum = abs(u - *bx) + abs(v - *by);
            for (int32_t y = -FINE; y <= FINE; y++)
                for (int32_t x = -FINE; x <= FINE; x++) sum += differences[kind_at(a, ax + x, ay + y)][kind_at(b, u + x, v + y)];
            if (sum < best) best = sum, best_x = u, best_y = v;
        }
    *bx = best_x, *by = best_y;
    return best / ((2 * FINE + 1) * (2 * FINE + 1) / 16);       /* 0..256 */
}

/* Move a place beside the robot onto it. */
static bool onto_robot(const struct body *b, int32_t *x, int32_t *y) {
    enum { FAR = 4 };
    int32_t best = FAR * FAR + 1, best_x = 0, best_y = 0;
    for (int32_t v = -FAR; v <= FAR; v++)
        for (int32_t u = -FAR; u <= FAR; u++)
            if (u * u + v * v < best && kind_at(b, *x + u, *y + v) != NOTHING) best = u * u + v * v, best_x = *x + u, best_y = *y + v;
    if (best > FAR * FAR) return false;
    *x = best_x, *y = best_y;
    return true;
}

/* The first rows from above and below with something in them. */
static void rows_find(const struct small *s, int32_t *top, int32_t *bottom) {
    *top = s->height, *bottom = 0;
    for (int32_t y = 0; y < s->height; y++)
        for (int32_t x = 0; x < s->width; x++)
            if (s->cells[(y + MARGIN) * s->pitch + x + MARGIN] != NOTHING) *top = y < *top ? y : *top, *bottom = y;
}

/* Of two robots that stand: the place in the other that has as much of the robot above it, and beside it in its row. So what is on
   the left leg is on the left one there, too, however far apart the legs are. */
static void way_across(const struct small *a, int32_t x, int32_t y, const struct small *b, int32_t *way_x, int32_t *way_y) {
    int32_t top_a, bottom_a, top_b, bottom_b, left = 0, all_a = 0, all_b = 0, there = 0;
    rows_find(a, &top_a, &bottom_a), rows_find(b, &top_b, &bottom_b);
    int32_t row = top_b + (y - top_a) * (bottom_b - top_b) / (bottom_a > top_a ? bottom_a - top_a : 1);
    if (row < 0 || row >= b->height) return;
    for (int32_t u = 0; u < a->width; u++) {
        bool is = a->cells[(y + MARGIN) * a->pitch + u + MARGIN] != NOTHING;
        all_a += is, left += is && u < x;
    }
    for (int32_t u = 0; u < b->width; u++) all_b += b->cells[(row + MARGIN) * b->pitch + u + MARGIN] != NOTHING;
    if (!all_a || !all_b) return;
    for (int32_t u = 0; u < b->width; u++) {
        if (b->cells[(row + MARGIN) * b->pitch + u + MARGIN] == NOTHING) continue;
        if (there++ * all_a < left * all_b) continue;
        *way_x = u - x, *way_y = row - y;
        return;
    }
}

/* Returns how different the places look, on average; those not found count as entirely different. */
static double spots_find(const struct body *a, const struct small *sa, const struct sketch *ka, const struct spots *from,
                       const struct body *b, const struct small *sb, const struct sketch *kb, bool stands, struct spots *to) {
    enum { TOGETHER = 16, APART_MOST = 14, ROUNDS = 6, UNLIKE = 100, FARTHER = 4, LEGS = 55 /* percent of the height: they begin there */ };
    static struct candidate candidates[MOST_SPOTS][CANDIDATES];
    int32_t counts[MOST_SPOTS], chosen[MOST_SPOTS], neighbors[MOST_SPOTS][NEIGHBORS], n = from->count;
    for (int32_t i = 0; i < n; i++) {
        int32_t x = from->spots[i].x / 2, y = from->spots[i].y / 2;
        int32_t base_x = (int32_t)lround((kb->x - ka->x) / 2), base_y = (int32_t)lround((kb->y - ka->y) / 2);
        bool leg = stands && y > sa->height * LEGS / 100;
        if (leg) way_across(sa, x, y, sb, &base_x, &base_y);
        counts[i] = candidates_find(sa, x, y, sb, base_x, base_y, leg ? FARTHER : 1, candidates[i]);
        chosen[i] = 0;
        int32_t away[NEIGHBORS], found = 0;
        for (int32_t k = 0; k < n; k++) {
            int32_t x = from->spots[k].x - from->spots[i].x, y = from->spots[k].y - from->spots[i].y, d = x * x + y * y;
            if (k == i || (found == NEIGHBORS && d >= away[found - 1])) continue;
            int32_t at = found < NEIGHBORS ? found++ : found - 1;
            for (; at && away[at - 1] > d; at--) away[at] = away[at - 1], neighbors[i][at] = neighbors[i][at - 1];
            away[at] = d, neighbors[i][at] = k;
        }
        for (; found < NEIGHBORS; found++) neighbors[i][found] = i;
    }
    for (int32_t round = 0; round < ROUNDS; round++)    /* each takes the way that fits those of its neighbours */
        for (int32_t i = 0; i < n; i++) {
            int32_t best = 1 << 28;
            for (int32_t c = 0; c < counts[i]; c++) {
                int32_t sum = candidates[i][c].cost;
                for (int32_t k = 0; k < NEIGHBORS; k++) {
                    int32_t j = neighbors[i][k];
                    if (j == i || !counts[j]) continue;
                    const struct candidate *other = &candidates[j][chosen[j]];
                    int32_t apart = abs(other->x - candidates[i][c].x) + abs(other->y - candidates[i][c].y);
                    sum += TOGETHER * (apart > APART_MOST ? APART_MOST : apart);
                }
                if (sum < best) best = sum, chosen[i] = c;
            }
        }
    static struct { struct spot spot; int32_t unlike; } found[MOST_SPOTS];
    int32_t count = 0, way_x[MOST_SPOTS], way_y[MOST_SPOTS];
    double all = 256.0 * n;
    bool sure[MOST_SPOTS];
    for (int32_t i = 0; i < n; i++) {
        sure[i] = false;
        if (!counts[i]) continue;
        const struct candidate *c = &candidates[i][chosen[i]];
        int32_t x = from->spots[i].x + 2 * c->x, y = from->spots[i].y + 2 * c->y;
        int32_t unlike = place_exactly(a, from->spots[i].x, from->spots[i].y, b, &x, &y);
        if (unlike > UNLIKE || kind_at(b, x, y) == NOTHING) continue;
        all -= 256 - unlike;
        sure[i] = true, way_x[i] = x - from->spots[i].x, way_y[i] = y - from->spots[i].y;
        int32_t at = count++;
        for (; at && found[at - 1].unlike > unlike; at--) found[at] = found[at - 1];
        found[at].spot = (struct spot){(int16_t)x, (int16_t)y, from->spots[i].number};
        found[at].unlike = unlike;
    }
    for (int32_t i = 0; i < n; i++) {                   /* the others go with the nearest one that was found */
        int32_t nearest = -1, best = 1 << 28;
        for (int32_t k = 0; k < n && !sure[i]; k++) {
            int32_t x = from->spots[k].x - from->spots[i].x, y = from->spots[k].y - from->spots[i].y;
            if (sure[k] && x * x + y * y < best) best = x * x + y * y, nearest = k;
        }
        if (nearest < 0) continue;
        int32_t x = from->spots[i].x + way_x[nearest], y = from->spots[i].y + way_y[nearest];
        if (!onto_robot(b, &x, &y)) continue;
        found[count].spot = (struct spot){(int16_t)x, (int16_t)y, from->spots[i].number};
        found[count++].unlike = 1 << 20;
    }
    for (int32_t i = 0; i < count && to->count < MOST_SPOTS; i++) {     /* the surest ones first; two in the same place are one too many */
        bool taken = false;
        for (int32_t k = 0; k < to->count && !taken; k++) {
            int32_t x = to->spots[k].x - found[i].spot.x, y = to->spots[k].y - found[i].spot.y;
            taken = x * x + y * y < CLOSEST * CLOSEST || to->spots[k].number == found[i].spot.number;
        }
        if (!taken) to->spots[to->count++] = found[i].spot;
    }
    return n ? all / n : 256;
}

/* Spread spots evenly over the first picture. */
static void spots_put(const struct body *b, struct spots *s) {
    int32_t size = b->width * b->height;
    uint32_t step = 7919;                               /* goes through all pixels in a scattered order */
    while (size % (int32_t)step == 0) step += 2;
    for (int32_t i = 0; i < size && s->count < MOST_SPOTS; i++) {
        int32_t at = (int32_t)((uint64_t)i * step % (uint32_t)size), x = at % b->width, y = at / b->width;
        if (kind(b->colors[at]) == NOTHING) continue;
        bool near = false;
        for (int32_t k = 0; k < s->count && !near; k++) {
            int32_t u = s->spots[k].x - x, v = s->spots[k].y - y;
            near = u * u + v * v < APART * APART;
        }
        if (!near) s->spots[s->count++] = (struct spot){(int16_t)x, (int16_t)y, (uint32_t)s->count};
    }
}

/* ---- all of them ----------------------------------------------------------------------------------------------- */

/* A picture on the way to the others. */
struct way { int32_t from; double unlike /* on the whole way to it */; bool done; };

/* The picture that the robot is found best in from the first one, which is of another kind. */
static int32_t second_find(const struct body *bodies, const struct small *smalls, const struct sketch *sketches, int32_t count, int32_t first, const struct spots *spots) {
    enum { TRIED = 24 };
    static struct spots found;
    int32_t best = -1, tried[TRIED], unlikes[TRIED], n = 0;
    double least = 1e30;
    for (int32_t i = 0; i < count; i++) {               /* only the most similar ones are looked at */
        int32_t unlike = sketches_differ(&sketches[first], &sketches[i]);
        if (i == first || !bodies[i].upright || (n == TRIED && unlike >= unlikes[n - 1])) continue;
        int32_t at = n < TRIED ? n++ : n - 1;
        for (; at && unlikes[at - 1] > unlike; at--) unlikes[at] = unlikes[at - 1], tried[at] = tried[at - 1];
        unlikes[at] = unlike, tried[at] = i;
    }
    for (int32_t k = 0; k < n; k++) {
        found.count = 0;
        double unlike = spots_find(&bodies[first], &smalls[first], &sketches[first], spots, &bodies[tried[k]], &smalls[tried[k]], &sketches[tried[k]], true, &found);
        if (unlike < least) least = unlike, best = tried[k];
    }
    return best;
}

void spots_follow(const struct body *bodies, int32_t count, int32_t first, struct spots *found) {
    enum { SHOWN_NEXT = 2 };            /* those that come one after the other in a move count as so many times more alike */
    struct sketch *sketches = malloc((size_t)count * sizeof *sketches);
    struct small *smalls = calloc((size_t)count, sizeof *smalls);
    struct way *ways = calloc((size_t)count, sizeof *ways);
    bool ready = sketches && smalls && ways;
    if (!differences[0][1]) differences_prepare();
    for (int32_t i = 0; i < count; i++) {
        found[i].count = 0;
        if (!ready) continue;
        sketch_make(&bodies[i], &sketches[i]);
        smalls[i] = small_make(&bodies[i]);
        if (!smalls[i].cells) ready = false;
        ways[i].from = -1, ways[i].unlike = 1e30;
    }
    if (ready) {
        spots_put(&bodies[first], &found[first]);
        int32_t second = second_find(bodies, smalls, sketches, count, first, &found[first]);
        ways[first].done = true;
        if (second >= 0) ways[second].from = first, ways[second].unlike = 0;
    }
    for (int32_t k = 1; ready && k < count; k++) {
        int32_t next = -1;
        for (int32_t i = 0; i < count; i++)
            if (!ways[i].done && (next < 0 || ways[i].unlike < ways[next].unlike)) next = i;
        ways[next].done = true;
        int32_t from = ways[next].from;
        for (int32_t i = -1; i < count; i++) {          /* that one first, and then those before and after it in its move */
            int32_t other = i < 0 ? from : i;
            if (other < 0 || (i >= 0 && (i == from || !ways[i].done || (bodies[i].follows != next && bodies[next].follows != i)))) continue;
            spots_find(&bodies[other], &smalls[other], &sketches[other], &found[other], &bodies[next], &smalls[next], &sketches[next], other == first, &found[next]);
        }
        for (int32_t i = 0; i < count; i++) {
            if (ways[i].done) continue;
            double unlike = sketches_differ(&sketches[next], &sketches[i]) / 10000.0;
            if (bodies[i].follows == next || bodies[next].follows == i) unlike /= SHOWN_NEXT;
            unlike = ways[next].unlike + pow(unlike, 1.5);       /* many small steps are better than a large one */
            if (unlike < ways[i].unlike) ways[i].unlike = unlike, ways[i].from = next;
        }
    }
    for (int32_t i = 0; i < count && smalls; i++) free(smalls[i].cells);
    free(sketches), free(smalls), free(ways);
}
