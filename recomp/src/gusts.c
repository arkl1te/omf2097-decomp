/* The wind that Gargoyle makes when it flies. Not part of the original.
 *
 * The air of the arena is a stream on a grid, which nobody sees as long as it is still. Gargoyle stirs it (stir): its body drags the air
 * along, a wing that goes from one pose to the next pushes it away, and whenever Gargoyle suddenly gets faster, slower or turns, it has to
 * throw as much air the other way (thrust). So each move makes its own wind, the more sudden the stronger: a jump blows air down, a charge
 * leaves a wake that rolls up behind it, and where air meets the floor it spreads to both sides.
 *
 * What is seen of that is mist, which comes off some places of the body and the air it throws away (mist), and lines: ribbons come off the
 * ends of its wings, claws and feet and stay where these have been (ribbon), and streaks are bits of air that show where the stream goes
 * (streak). All of it is carried along by the stream, and fades. It has the pixels of the game, as the robot has, but goes on with every
 * picture of the window.
 *
 * Only what Gargoyle does itself makes wind: not when it is hit, thrown or falls (flies). It goes on with the frames of the fight, so it
 * is slower in slow motion and stands still in a pause. It has random numbers of its own, as those of the game decide the fight, and
 * nothing in the fight may read what is here. */
#include <math.h>

#include "gusts.h"
#include "har.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE, SIDES = 2, GARGOYLE = 8 };
enum { CELL = 2 /* pixels */, ACROSS = WIDTH / CELL, DOWN = HEIGHT / CELL, STEPS = 2 /* in a frame */ };
enum { MIRROR = 1, FLIP = 4 };          /* the flags a sprite is drawn with */
#define FLOOR 195.0f                    /* no air gets below it */

/* Lengths are in pixels, times in frames of the fight, of which a second has about 48. */
#define GRIP 0.75f                      /* how much of the body's speed the air in its place takes on in a step */
#define WINGS 0.55f                     /* the same for what a new pose moves, */
#define WINGS_MOST 11.0f                /* and how fast that is at most */
#define SUDDEN 2.2f                     /* a change of speed that throws air away */
#define THRUST 1.6f                     /* how fast that is, for each pixel of the change */
#define THRUST_MOST 16.0f
#define CALMS 0.955f                    /* what is left of the stream after a step */
#define RIBBON_LASTS 17.0f
#define RIBBON 0.21f                    /* how clear they are at most, 0..1 */
#define STREAK 0.21f
#define MIST 0.30f
#define MIST_FADES 0.095f               /* in a frame, of 1 */
#define SLOW 0.7f                       /* air that isn't faster can't be seen, */
#define FAST 4.5f                       /* and from here on it doesn't get clearer */

/* ---- the robots -------------------------------------------------------------------------------------------------- */

/* Gargoyle in a frame. Its shape is relative to its place, as the pose decides how far from there it is drawn. */
struct body {
    bool there, flies;
    float x, y;                         /* its place */
    float speed_x, speed_y;
    int32_t left, top;                  /* the corner of the shape, from there */
    uint8_t solid[HEIGHT][WIDTH];
    struct tip { float x, y; } tips[4]; /* its outermost pixels: behind, in front, above and below; also from its place */
};
static struct note { bool there, flies; gptr sprite; int32_t x, y; uint32_t flags; float place_x, place_y; } noted[SIDES];      /* in the frame that is drawn now */
static struct body bodies[SIDES][2];    /* in this frame and the one before, by the number of the frame % 2 */
static uint32_t frame;

static uint32_t seed = 0x2097;
static float chance(void) {
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    return (float)(seed & 0xFFFFFF) / 0x1000000;
}
static float between(float from, float to) { return from + (to - from) * chance(); }
static inline int32_t whole(float v) { return (int32_t)(v + 4096) - 4096; }      /* rounded down, much faster than floorf */
static float smooth(float v) { return v <= 0 ? 0 : v >= 1 ? 1 : v * v * (3 - 2 * v); }

/* Whether the robot is in the air because it wants to. */
static bool flies(gptr har) {
    enum { GROUND = 190 };
    uint32_t state = U8(har + HAR_STATE);
    if (I32(har + HAR_Y) >= GROUND << 8 || U32(har + HAR_FROZEN)) return false;
    return state == STATE_JUMP || (state >= FIRST_ATTACK && state < STATE_GIVES_UP);
}

/* A robot is drawn like this now. */
void gusts_robot(gptr har, gptr sprite, int32_t x, int32_t y, uint32_t flags) {
    uint32_t side = har_side(har);
    if (I16(har + HAR_MODEL) != GARGOYLE || !particles_smooth()) return;
    noted[side].there = true;
    noted[side].flies = flies(har);
    noted[side].sprite = sprite;
    noted[side].x = x, noted[side].y = y;
    noted[side].flags = flags;
    noted[side].place_x = (float)I32(har + HAR_X) / 256, noted[side].place_y = (float)I32(har + HAR_Y) / 256;
}

static void tips_find(struct body *b, bool faces_left) {
    int32_t u0 = WIDTH, u1 = -1, v0 = HEIGHT, v1 = -1;
    for (int k = 0; k < 4; k++) b->tips[k] = (struct tip){0, 0};
    for (int32_t v = 0; v < HEIGHT; v++)
        for (int32_t u = 0; u < WIDTH; u++) {
            if (!b->solid[v][u]) continue;
            struct tip at = {(float)(b->left + u) + 0.5f, (float)(b->top + v) + 0.5f};
            if (u < u0) u0 = u, b->tips[faces_left] = at;
            if (u > u1) u1 = u, b->tips[!faces_left] = at;
            if (v < v0) v0 = v, b->tips[2] = at;
            if (v > v1) v1 = v, b->tips[3] = at;
        }
}

/* Take over what was noted, and find out how fast it is. */
static struct body *body_next(uint32_t side, const struct note *n) {
    const float FARTHEST = 45;          /* pixels in a frame: more is no movement */
    enum { AT_X = WIDTH / 2, AT_Y = 130 };
    static uint8_t pixels[HEIGHT][WIDTH];
    struct body *b = &bodies[side][frame % 2];
    const struct body *before = &bodies[side][(frame + 1) % 2];
    b->there = n->there;
    b->flies = b->there && n->flies;
    b->speed_x = b->speed_y = 0;
    if (!b->there) return b;
    b->x = n->place_x, b->y = n->place_y;
    if (before->there && fabsf(b->x - before->x) + fabsf(b->y - before->y) < FARTHEST) b->speed_x = b->x - before->x, b->speed_y = b->y - before->y;
    if (!b->flies && !before->flies) return b;
    bool mirrored = n->flags & MIRROR, flipped = n->flags & FLIP;
    sprite_to_pixels(n->sprite, AT_X, AT_Y, pixels);
    for (int32_t v = 0; v < HEIGHT; v++)
        for (int32_t u = 0; u < WIDTH; u++) b->solid[v][u] = pixels[flipped ? HEIGHT - 1 - v : v][mirrored ? WIDTH - 1 - u : u] != 0;
    b->left = n->x - whole(b->x) - (mirrored ? WIDTH - 1 - AT_X : AT_X);
    b->top = n->y - whole(b->y) - (flipped ? HEIGHT - 1 - AT_Y : AT_Y);
    tips_find(b, mirrored);
    return b;
}

static bool solid_at(const struct body *b, float x, float y) {
    int32_t u = whole(x) - b->left, v = whole(y) - b->top;
    return u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT && b->solid[v][u];
}

/* ---- the air ------------------------------------------------------------------------------------------------------ */

struct area { int32_t left, top, right, bottom; };      /* empty if left is right */
static void area_add(struct area *a, int32_t u, int32_t v) {
    if (a->left >= a->right) *a = (struct area){u, v, u + 1, v + 1};
    if (u < a->left) a->left = u;
    if (u >= a->right) a->right = u + 1;
    if (v < a->top) a->top = v;
    if (v >= a->bottom) a->bottom = v + 1;
}

typedef float grid[DOWN][ACROSS];
static grid flow_x, flow_y, old_x, old_y, pressure;     /* at the middle of each cell; speeds in pixels per frame */
static struct work { grid covers, push_x, push_y; struct area at; } works[SIDES];       /* what a body does to it: the cells it covers, and what moves there */
static struct area windy;               /* the cells where it isn't still */
static bool moves;                      /* there is any wind */

static float cell_at(const grid g, float x, float y) {
    float u = x / CELL - 0.5f, v = y / CELL - 0.5f;
    u = u < 0 ? 0 : u > ACROSS - 1.001f ? ACROSS - 1.001f : u, v = v < 0 ? 0 : v > DOWN - 1.001f ? DOWN - 1.001f : v;
    int32_t c = (int32_t)u, r = (int32_t)v;
    float a = u - (float)c, b = v - (float)r;
    return (g[r][c] * (1 - a) + g[r][c + 1] * a) * (1 - b) + (g[r + 1][c] * (1 - a) + g[r + 1][c + 1] * a) * b;
}

/* The cells that a step can change: where air moves, and a body that will stir it. */
static struct area cells_near(const struct area *a) {
    enum { REACH = 10 };
    if (a->left >= a->right) return (struct area){0, 0, 0, 0};
    return (struct area){a->left > REACH ? a->left - REACH : 0, a->top > REACH ? a->top - REACH : 0,
                         a->right + REACH < ACROSS ? a->right + REACH : ACROSS, a->bottom + REACH < DOWN ? a->bottom + REACH : DOWN};
}

/* The stream carries itself along. */
static void flow_on(const struct area *in) {
    const float TIME = 1.0f / STEPS;
    memcpy(old_x, flow_x, sizeof old_x);
    memcpy(old_y, flow_y, sizeof old_y);
    memset(flow_x, 0, sizeof flow_x);
    memset(flow_y, 0, sizeof flow_y);
    for (int32_t r = in->top; r < in->bottom; r++)
        for (int32_t c = in->left; c < in->right; c++) {
            float x = ((float)c + 0.5f) * CELL - old_x[r][c] * TIME, y = ((float)r + 0.5f) * CELL - old_y[r][c] * TIME;
            flow_x[r][c] = cell_at(old_x, x, y) * CALMS;
            flow_y[r][c] = cell_at(old_y, x, y) * CALMS;
        }
}

/* Air can't pile up: where more comes than goes the pressure rises, and drives it away to the sides. */
static void flow_even(const struct area *in) {
    enum { TURNS = 14, LAST = (int)(FLOOR / CELL) };
    const float OVER = 1.6f, STILL = 0.05f;
    static grid excess;
    int32_t left = in->left < 1 ? 1 : in->left, right = in->right > ACROSS - 1 ? ACROSS - 1 : in->right;
    int32_t top = in->top < 1 ? 1 : in->top, bottom = in->bottom > LAST ? LAST : in->bottom;
    for (int32_t r = LAST; r < DOWN; r++) memset(flow_x[r], 0, sizeof flow_x[r]), memset(flow_y[r], 0, sizeof flow_y[r]);
    for (int32_t r = 0; r < DOWN; r++)
        for (int32_t c = 0; c < ACROSS; c++)
            if (r < top || r >= bottom || c < left || c >= right) pressure[r][c] = 0;
    for (int32_t r = top; r < bottom; r++)
        for (int32_t c = left; c < right; c++) excess[r][c] = (flow_x[r][c + 1] - flow_x[r][c - 1] + flow_y[r + 1][c] - flow_y[r - 1][c]) / 2;
    for (int turn = 0; turn < TURNS; turn++) {
        for (int32_t c = left; c < right; c++) pressure[LAST][c] = pressure[LAST - 1][c];              /* the floor; it is open at the other edges */
        for (int32_t k = 0; k < 2 * (bottom - top); k++)                       /* like a chessboard: first all black cells, then all white ones */
            for (int32_t r = top + k % (bottom - top), c = left + ((r + left + k / (bottom - top)) & 1); c < right; c += 2)
                pressure[r][c] += OVER * ((pressure[r][c - 1] + pressure[r][c + 1] + pressure[r - 1][c] + pressure[r + 1][c] - excess[r][c]) / 4 - pressure[r][c]);
    }
    windy = (struct area){0, 0, 0, 0};
    for (int32_t r = top; r < bottom; r++)
        for (int32_t c = left; c < right; c++) {
            flow_x[r][c] -= (pressure[r][c + 1] - pressure[r][c - 1]) / 2;
            flow_y[r][c] -= (pressure[r + 1][c] - pressure[r - 1][c]) / 2;
            if (fabsf(flow_x[r][c]) + fabsf(flow_y[r][c]) > STILL) area_add(&windy, c, r);
        }
}

/* How a part of the body has come to where it is in the new pose: from the nearest place that the old one covered. */
static bool pose_moved(const struct body *before, float x, float y, float *dx, float *dy) {
    enum { REACH = 14, WAYS = 16 };
    static float ways[WAYS][2];
    if (!ways[0][0])
        for (int k = 0; k < WAYS; k++) ways[k][0] = cosf((float)k * 6.2831853f / WAYS), ways[k][1] = sinf((float)k * 6.2831853f / WAYS);
    if (!before->there || !before->flies || solid_at(before, x, y)) return false;
    for (int32_t far = 2; far <= REACH; far += 2)
        for (int k = 0; k < WAYS; k++) {
            float across = ways[k][0] * (float)far, down = ways[k][1] * (float)far;
            if (!solid_at(before, x + across, y + down)) continue;
            *dx = -across, *dy = -down;
            return true;
        }
    return false;
}

/* What the body does to the air in this frame, with its place at the end of it. */
static void body_prepare(struct work *w, const struct body *b, const struct body *before) {
    memset(w, 0, sizeof *w);
    for (int32_t r = 0; r < DOWN; r++)
        for (int32_t c = 0; c < ACROSS; c++) {
            float x = ((float)c + 0.5f) * CELL - b->x, y = ((float)r + 0.5f) * CELL - b->y, dx, dy;
            if (!solid_at(b, x, y) && !solid_at(b, x - 1, y - 1)) continue;
            w->covers[r][c] = 1;
            area_add(&w->at, c, r);
            if (!pose_moved(before, x, y, &dx, &dy)) continue;
            float far = hypotf(dx, dy), part = far > WINGS_MOST ? WINGS_MOST / far : 1;
            w->push_x[r][c] = dx * part * WINGS, w->push_y[r][c] = dy * part * WINGS;
        }
}

/* In a step of this frame, in which the body is still (back_x, back_y) away from where it will be. */
static void stir(const struct work *w, const struct body *b, float back_x, float back_y) {
    int32_t left = w->at.left - (int32_t)ceilf(back_x / CELL) - 1, right = w->at.right - whole(back_x / CELL) + 1;
    int32_t top = w->at.top - (int32_t)ceilf(back_y / CELL) - 1, bottom = w->at.bottom - whole(back_y / CELL) + 1;
    if (w->at.left >= w->at.right) return;
    for (int32_t r = top < 0 ? 0 : top; r < bottom && r < DOWN; r++)
        for (int32_t c = left < 0 ? 0 : left; c < right && c < ACROSS; c++) {
            float x = ((float)c + 0.5f) * CELL + back_x, y = ((float)r + 0.5f) * CELL + back_y, part = cell_at(w->covers, x, y) * GRIP;
            if (part <= 0) continue;
            flow_x[r][c] += (b->speed_x - flow_x[r][c]) * part + cell_at(w->push_x, x, y);
            flow_y[r][c] += (b->speed_y - flow_y[r][c]) * part + cell_at(w->push_y, x, y);
        }
}

/* ---- the mist ---------------------------------------------------------------------------------------------------- */

static float mists[3][HEIGHT][WIDTH], (*mist)[WIDTH] = mists[0], (*mist_before)[WIDTH] = mists[1], (*mist_next)[WIDTH] = mists[2];
static struct area misty, misty_before; /* where there is any */

/* Smooth noise, 0..1, with a hill or a hole about every 1. */
static float noise(float x, float y) {
    enum { SIZE = 64 };
    static float table[SIZE][SIZE];
    if (!table[0][0])
        for (int i = 0; i < SIZE * SIZE; i++) table[i / SIZE][i % SIZE] = between(0.001f, 1);
    int32_t c = whole(x), r = whole(y);
    float a = smooth(x - (float)c), b = smooth(y - (float)r);
    const float *upper = table[r & (SIZE - 1)], *lower = table[(r + 1) & (SIZE - 1)];
    return (upper[c & (SIZE - 1)] * (1 - a) + upper[(c + 1) & (SIZE - 1)] * a) * (1 - b) + (lower[c & (SIZE - 1)] * (1 - a) + lower[(c + 1) & (SIZE - 1)] * a) * b;
}

static void mist_add(int32_t u, int32_t v, float much) {
    if (u < 0 || v < 0 || u >= WIDTH || v >= (int32_t)FLOOR || much <= mist[v][u]) return;
    mist[v][u] = much;
    area_add(&misty, u, v);
}

/* The same places of the body give it off all the way, so it is drawn out into wisps along that. */
static void mist_leave(const struct body *b) {
    float fast = hypotf(b->speed_x, b->speed_y), much = smooth((fast - 2.5f) / 8);
    if (!b->flies || much <= 0) return;
    int32_t steps = (int32_t)ceilf(fast);
    for (int32_t v = 0; v < HEIGHT; v++)
        for (int32_t u = 0; u < WIDTH; u++) {
            if (!b->solid[v][u]) continue;
            float x = (float)(b->left + u), y = (float)(b->top + v), along = (x * b->speed_x + y * b->speed_y) / fast, across = (x * b->speed_y - y * b->speed_x) / fast;
            float here = smooth(noise(across * 0.42f + 90, along * 0.055f + 40 + (float)frame * 0.09f) * 2.7f - 1.25f) * much;
            if (here < 0.02f) continue;
            for (int32_t k = 0; k < steps; k++) {
                float back = (float)k / (float)steps;
                mist_add(whole(b->x + x - b->speed_x * back), whole(b->y + y - b->speed_y * back), here * (1 - back * MIST_FADES));
            }
        }
}

static float mist_at(float from[HEIGHT][WIDTH], float x, float y) {
    if (x < 0 || y < 0 || x >= WIDTH - 1 || y >= HEIGHT - 1) return 0;
    int32_t c = (int32_t)x, r = (int32_t)y;
    float a = x - (float)c, b = y - (float)r;
    return (from[r][c] * (1 - a) + from[r][c + 1] * a) * (1 - b) + (from[r + 1][c] * (1 - a) + from[r + 1][c + 1] * a) * b;
}

static struct area wider(struct area a) {
    enum { REACH = 16 };
    a.left = a.left > REACH ? a.left - REACH : 0, a.top = a.top > REACH ? a.top - REACH : 0;
    a.right = a.right + REACH < WIDTH ? a.right + REACH : WIDTH, a.bottom = a.bottom + REACH < (int32_t)FLOOR ? a.bottom + REACH : (int32_t)FLOOR;
    return a;
}

/* Where the stream takes it in a frame. */
static void mist_on(void) {
    float (*unused)[WIDTH] = mist_before;
    struct area to = wider(misty), left = {0, 0, 0, 0};
    memset(mist_next, 0, sizeof mists[0]);
    for (int32_t v = to.top; v < to.bottom && misty.left < misty.right; v++)
        for (int32_t u = to.left; u < to.right; u++) {
            float x = (float)u + 0.5f, y = (float)v + 0.5f, way_x = cell_at(flow_x, x, y), way_y = cell_at(flow_y, x, y);
            float much = mist_at(mist, (float)u - way_x, (float)v - way_y) - MIST_FADES * (0.45f + 1.1f * noise(x * 0.12f, y * 0.12f));
            if (much <= 0) continue;
            mist_next[v][u] = much;
            area_add(&left, u, v);
        }
    mist_before = mist, misty_before = misty;
    mist = mist_next, misty = left;
    mist_next = unused;
}

/* ---- what is seen of it ------------------------------------------------------------------------------------------- */

/* A bit of air: where it was in the frame before, is now, and will be in the next one. */
struct bit { float before_x, before_y, x, y, next_x, next_y; };

enum { POINTS = 28, RIBBONS = 24, PAST = 9, STREAKS = 420 };
/* What comes off a tip: a bit of air from each frame. */
struct ribbon {
    int count;
    bool grows, in_front;
    struct ribbon_point { struct bit at; uint32_t born; float clear; } points[POINTS];      /* the oldest first */
};
static struct ribbon ribbons[RIBBONS];
static struct ribbon *growing[SIDES][4];

/* One that shows where it has been. */
struct streak {
    bool there, in_front;
    uint32_t born;
    float lasts, clear;
    struct bit at;
    struct tip past[PAST];              /* before that, by the number of the frame % PAST */
};
static struct streak streaks[STREAKS];

static struct bit bit_at(float x, float y) { return (struct bit){x, y, x, y, x, y}; }

static void bit_begin(struct bit *b) { b->before_x = b->x, b->before_y = b->y, b->x = b->next_x, b->y = b->next_y; }
static void bit_step(struct bit *b) {
    b->next_x += cell_at(flow_x, b->next_x, b->next_y) / STEPS;
    b->next_y += cell_at(flow_y, b->next_x, b->next_y) / STEPS;
    if (b->next_y > FLOOR) b->next_y = FLOOR;
}

static void streak_add(float x, float y, float clear, float lasts) {
    static int next;
    struct streak *s = &streaks[next];
    next = (next + 1) % STREAKS;
    if (y >= FLOOR) return;
    *s = (struct streak){.there = true, .in_front = chance() < 0.4f, .born = frame, .lasts = lasts, .clear = clear, .at = bit_at(x, y)};
}

/* Gargoyle has changed its speed by this much: throw air the other way, from its wings. */
static void thrust(const struct body *b, float change_x, float change_y) {
    enum { WIDE = 17 };
    float much = hypotf(change_x, change_y), fast = fminf(much * THRUST, THRUST_MOST);
    if (much < SUDDEN) return;
    float way_x = -change_x / much, way_y = -change_y / much, sum_x = 0, sum_y = 0, count = 0;
    for (int32_t v = 0; v < HEIGHT; v++)
        for (int32_t u = 0; u < WIDTH; u++)
            if (b->solid[v][u]) sum_x += (float)(b->left + u), sum_y += (float)(b->top + v), count++;
    if (!count) return;
    float x = b->x + sum_x / count + way_x * WIDE * 0.7f, y = b->y + sum_y / count + way_y * WIDE * 0.7f;
    if (y > FLOOR - WIDE * 0.6f) y = FLOOR - WIDE * 0.6f;
    for (int32_t r = 0; r < DOWN; r++)
        for (int32_t c = 0; c < ACROSS; c++) {
            float dx = (((float)c + 0.5f) * CELL - x) / WIDE, dy = (((float)r + 0.5f) * CELL - y) / WIDE, far = dx * dx + dy * dy;
            if (far >= 4) continue;
            float part = expf(-far * 1.5f);
            area_add(&windy, c, r);
            flow_x[r][c] += (way_x * fast - flow_x[r][c]) * part;
            flow_y[r][c] += (way_y * fast - flow_y[r][c]) * part;
        }
    for (int32_t v = -2 * WIDE; v <= 2 * WIDE; v++)     /* wisps along the way it goes */
        for (int32_t u = -2 * WIDE; u <= 2 * WIDE; u++) {
            float far = (float)(u * u + v * v) / (WIDE * WIDE), along = ((float)u * way_x + (float)v * way_y) * 0.07f, across = ((float)u * way_y - (float)v * way_x) * 0.3f;
            if (far < 4) mist_add((int32_t)x + u, (int32_t)y + v, expf(-far * 1.3f) * smooth(2.6f * noise(across + 90, along + (float)frame) - 0.95f) * fminf(1, fast / 7));
        }
    for (int i = (int)(fast * 1.5f); i > 0; i--) {
        float way = chance() * 6.2831853f, far = sqrtf(chance()) * WIDE * 1.3f;
        streak_add(x + cosf(way) * far, y + sinf(way) * far, between(0.4f, 1), between(9, 18));
    }
}

/* The ribbons that come off it in this frame. */
static void ribbons_grow(uint32_t side, const struct body *b, const struct body *before) {
    const float FARTHEST = 9;                           /* pixels: with another pose the end jumps, or it is another one */
    static int next;
    for (int k = 0; k < 4; k++) {
        struct ribbon *r = growing[side][k];
        float x = b->x + b->tips[k].x, y = b->y + b->tips[k].y, clear = 0;
        bool known = b->flies && before->there && before->flies;
        if (known) {
            float dx = b->tips[k].x - before->tips[k].x, dy = b->tips[k].y - before->tips[k].y;
            known = hypotf(dx, dy) < FARTHEST;
            clear = smooth((hypotf(b->speed_x + dx, b->speed_y + dy) - 2) / 8);
        }
        if (r && (!known || r->count == POINTS)) {
            struct ribbon_point last = r->points[r->count - 1];
            r->grows = false;
            r = 0;
            if (known) {                                /* it goes on in another one */
                r = &ribbons[next], next = (next + 1) % RIBBONS;
                *r = (struct ribbon){.count = 1, .grows = true, .in_front = k == 1, .points = {last}};
            }
        }
        if (!r && b->flies) {
            r = &ribbons[next], next = (next + 1) % RIBBONS;
            *r = (struct ribbon){.grows = true, .in_front = k == 1};
        }
        growing[side][k] = r;
        if (r) r->points[r->count++] = (struct ribbon_point){bit_at(x, y), frame, clear};
    }
}

/* And bits of the air that it has touched, on its way. */
static void streaks_make(const struct body *b) {
    const float EACH = 0.3f;                            /* for each pixel of the way */
    enum { AROUND = 9 };
    float fast = hypotf(b->speed_x, b->speed_y);
    if (!b->flies || fast < 1.5f) return;
    for (int i = (int)(fast * EACH + chance()); i > 0; i--)
        for (int tries = 0; tries < 40; tries++) {
            int32_t u = (int32_t)(chance() * WIDTH), v = (int32_t)(chance() * HEIGHT);
            if (!b->solid[v][u]) continue;
            float part = chance(), x = b->x + (float)(b->left + u) - b->speed_x * part, y = b->y + (float)(b->top + v) - b->speed_y * part;
            streak_add(x + between(-AROUND, AROUND), y + between(-AROUND, AROUND), between(0.35f, 1), between(8, 18));
            break;
        }
}

/* ---- from one frame to the next ------------------------------------------------------------------------------------- */

static void air_clear(void) {
    for (uint32_t side = 0; side < SIDES; side++) bodies[side][0].there = bodies[side][1].there = bodies[side][0].flies = bodies[side][1].flies = false;
    memset(flow_x, 0, sizeof flow_x);
    memset(flow_y, 0, sizeof flow_y);
    memset(pressure, 0, sizeof pressure);
    windy = (struct area){0, 0, 0, 0};
    memset(ribbons, 0, sizeof ribbons);
    memset(growing, 0, sizeof growing);
    memset(streaks, 0, sizeof streaks);
    memset(mists, 0, sizeof mists);
    misty = misty_before = (struct area){0, 0, 0, 0};
    moves = false;
}

static int waiting_count;               /* see gusts_frame_shown */
void gusts_clear(void) {
    memset(noted, 0, sizeof noted);
    waiting_count = 0;
    air_clear();
}

/* The bits of air that are still seen go on. Returns whether there are any. */
static bool bits_begin(void) {
    bool any = false;
    for (struct ribbon *r = ribbons; r < ribbons + RIBBONS; r++) {
        if (!r->count) continue;
        if (!r->grows && frame - r->points[r->count - 1].born > (uint32_t)RIBBON_LASTS + 1) r->count = 0;
        for (int i = 0; i < r->count; i++) bit_begin(&r->points[i].at), any = true;
    }
    for (struct streak *s = streaks; s < streaks + STREAKS; s++) {
        if (!s->there) continue;
        if ((float)(frame - s->born) > s->lasts + 1) s->there = false;
        s->past[(frame + PAST - 2) % PAST] = (struct tip){s->at.before_x, s->at.before_y};     /* two frames ago by now */
        bit_begin(&s->at);
        any = true;
    }
    return any;
}

static void bits_step(void) {
    for (struct ribbon *r = ribbons; r < ribbons + RIBBONS; r++)
        for (int i = 0; i < r->count; i++) bit_step(&r->points[i].at);
    for (struct streak *s = streaks; s < streaks + STREAKS; s++)
        if (s->there) bit_step(&s->at);
}

static void frame_go_on(const struct note notes[SIDES]) {
    bool active = false;
    const struct body *now[SIDES], *before[SIDES];
    frame++;
    for (uint32_t side = 0; side < SIDES; side++) {
        now[side] = body_next(side, &notes[side]), before[side] = &bodies[side][(frame + 1) % 2];
        active |= now[side]->flies;
    }
    if (!active && !moves) return;
    mist_on();
    moves = bits_begin() || active || misty.left < misty.right;
    if (!moves) {                                       /* it has calmed down */
        air_clear();
        return;
    }
    for (uint32_t side = 0; side < SIDES; side++) {
        const struct body *b = now[side];
        ribbons_grow(side, b, before[side]);
        streaks_make(b);
        mist_leave(b);
        if (!b->flies) continue;
        thrust(b, b->speed_x - before[side]->speed_x, b->speed_y - before[side]->speed_y);
        body_prepare(&works[side], b, before[side]);
    }
    for (int step = 1; step <= STEPS; step++) {
        float left = 1 - (float)step / STEPS;
        for (uint32_t side = 0; side < SIDES; side++) {
            const struct area *at = &works[side].at;
            if (!now[side]->flies || at->left >= at->right) continue;
            int32_t x = (int32_t)(now[side]->speed_x * left / CELL), y = (int32_t)(now[side]->speed_y * left / CELL);
            area_add(&windy, at->left - x, at->top - y);
            area_add(&windy, at->right - 1 - x, at->bottom - 1 - y);
        }
        struct area in = cells_near(&windy);
        flow_on(&in);
        for (uint32_t side = 0; side < SIDES; side++)
            if (now[side]->flies) stir(&works[side], now[side], now[side]->speed_x * left, now[side]->speed_y * left);
        flow_even(&in);
        bits_step();
    }
}

/* The frames that have been shown since the window was drawn last. The air only goes on when it is drawn again: the game makes up for the
   time that takes (cpu_throttle in runtime/io.c), so fights don't get slower. */
enum { MOST_WAITING = 6 };
static struct note waiting[MOST_WAITING][SIDES];

static void catch_up(void) {
    for (int i = 0; i < waiting_count; i++) frame_go_on(waiting[i]);
    waiting_count = 0;
}

/* The frame goes to the screen now. In a pause no time goes by. */
void gusts_frame_shown(bool goes_on) {
    if (goes_on) {
        if (waiting_count == MOST_WAITING) gusts_clear();                               /* nobody looks */
        else memcpy(waiting[waiting_count++], noted, sizeof noted);
    }
    memset(noted, 0, sizeof noted);
}

bool gusts_there(void) {
    catch_up();
    return moves;
}

/* ---- the window ------------------------------------------------------------------------------------------------------- */

static float layer[HEIGHT][WIDTH];      /* how clear each pixel is */
static int32_t layer_top, layer_bottom;

static void dot(float x, float y, float clear) {
    int32_t u = whole(x), v = whole(y);
    if (u < 0 || v < 0 || u >= WIDTH || v >= HEIGHT || clear <= layer[v][u]) return;
    layer[v][u] = clear;
    if (v < layer_top) layer_top = v;
    if (v >= layer_bottom) layer_bottom = v + 1;
}

static void line(struct tip a, struct tip b, float clear_a, float clear_b) {
    int32_t count = (int32_t)ceilf(fmaxf(fabsf(b.x - a.x), fabsf(b.y - a.y)));
    if (count < 1) count = 1;
    if (count > 60 || (clear_a <= 0 && clear_b <= 0)) return;
    for (int32_t i = 0; i <= count; i++) {
        float part = (float)i / (float)count;
        dot(a.x + (b.x - a.x) * part, a.y + (b.y - a.y) * part, clear_a + (clear_b - clear_a) * part);
    }
}

/* Where a bit of air is seen. In the slow motion after the last blow everything is a frame behind: see glide.c. */
static bool behind_frame;
static float progress;
static struct tip bit_seen(const struct bit *b) {
    if (behind_frame) return (struct tip){b->before_x + (b->x - b->before_x) * progress, b->before_y + (b->y - b->before_y) * progress};
    return (struct tip){b->x + (b->next_x - b->x) * progress, b->y + (b->next_y - b->y) * progress};
}
static float age_of(uint32_t born) { return (float)(frame - born) + progress - (float)behind_frame; }

static struct tip curve(struct tip a, struct tip b, struct tip c, struct tip d, float t) {
    float t2 = t * t, t3 = t2 * t, wa = -t3 + 2 * t2 - t, wb = 3 * t3 - 5 * t2 + 2, wc = -3 * t3 + 4 * t2 + t, wd = t3 - t2;
    return (struct tip){(a.x * wa + b.x * wb + c.x * wc + d.x * wd) / 2, (a.y * wa + b.y * wb + c.y * wc + d.y * wd) / 2};
}

static void ribbon_draw(const struct ribbon *r) {
    enum { PARTS = 4 };
    struct tip at[POINTS];
    float clear[POINTS];
    int count = 0;
    for (int i = 0; i < r->count; i++) {
        float age = age_of(r->points[i].born);
        if (age < 0) break;
        at[count] = bit_seen(&r->points[i].at);
        clear[count++] = RIBBON * r->points[i].clear * smooth(1 - age / RIBBON_LASTS);
    }
    for (int i = 0; i + 1 < count; i++) {
        struct tip a = at[i ? i - 1 : 0], d = at[i + 2 < count ? i + 2 : count - 1], from = at[i];
        for (int k = 1; k <= PARTS; k++) {
            float t = (float)k / PARTS, last = (float)(k - 1) / PARTS;
            struct tip to = curve(a, at[i], at[i + 1], d, t);
            line(from, to, clear[i] + (clear[i + 1] - clear[i]) * last, clear[i] + (clear[i + 1] - clear[i]) * t);
            from = to;
        }
    }
}

/* Where it was so many frames before this one. */
static struct tip streak_was(const struct streak *s, int ago) {
    if (ago < 2) return ago ? (struct tip){s->at.before_x, s->at.before_y} : (struct tip){s->at.x, s->at.y};
    return s->past[(frame + PAST - (uint32_t)ago) % PAST];
}

static void streak_draw(const struct streak *s) {
    enum { TAIL = 6 };                                  /* frames */
    float age = age_of(s->born);
    if (age < 0 || age >= s->lasts) return;
    float clear = STREAK * s->clear * fminf(1, age / 2) * smooth(2 * (1 - age / s->lasts));
    struct tip from = bit_seen(&s->at);
    int known = (int)(frame - s->born);
    for (int k = 0; k < TAIL && k + behind_frame <= known; k++) {
        struct tip to = streak_was(s, k + behind_frame);
        float fast = hypotf(from.x - to.x, from.y - to.y) / (k ? 1 : fmaxf(progress, 0.2f));
        float seen = clear * smooth((fast - SLOW) / (FAST - SLOW));
        line(from, to, seen * (1 - (float)k / TAIL), seen * (1 - (float)(k + 1) / TAIL));
        from = to;
    }
}

/* As if the stream went on with it from the last frame. */
static void mist_draw(void) {
    float (*from)[WIDTH] = behind_frame ? mist_before : mist;
    struct area a = behind_frame ? misty_before : misty;
    if (a.left >= a.right) return;
    a = wider(a);
    for (int32_t v = a.top; v < a.bottom; v++)
        for (int32_t u = a.left; u < a.right; u++) {
            float x = (float)u + 0.5f, y = (float)v + 0.5f;
            float much = mist_at(from, (float)u - cell_at(flow_x, x, y) * progress, (float)v - cell_at(flow_y, x, y) * progress) - MIST_FADES * progress;
            if (much > 0.03f) dot(x, y, MIST * smooth(much * 1.15f));
        }
}

/* Draw what is `behind` the robots, or in front of them, into the window, where the frame's corner is at (left, top) in steps of 1/N,
   but not where `over` isn't 0. */
void gusts_draw(uint32_t *window, int32_t left, int32_t top, bool behind, const uint8_t *over, int32_t *first, int32_t *last) {
    enum { WHITE = 223 /* its colour fades and flashes along with the screen */, BARS = 14 /* rows at the top, which stay clear */ };
    if (!gusts_there()) return;
    behind_frame = I32(g_fight_over) > 0;
    progress = (float)glide_progress();
    memset(layer, 0, sizeof layer);
    layer_top = HEIGHT, layer_bottom = 0;
    if (behind) mist_draw();
    for (const struct ribbon *r = ribbons; r < ribbons + RIBBONS; r++)
        if (r->count && r->in_front != behind) ribbon_draw(r);
    for (const struct streak *s = streaks; s < streaks + STREAKS; s++)
        if (s->there && s->in_front != behind) streak_draw(s);

    uint8_t r, g, b;
    vga_palette_get(WHITE, &r, &g, &b);
    uint32_t red = r * 255u / 63, green = g * 255u / 63, blue = b * 255u / 63;
    for (int32_t v = layer_top; v < layer_bottom; v++)
        for (int32_t u = 0; u < WIDTH; u++) {
            uint32_t part = (uint32_t)(layer[v][u] * smooth((float)(v - BARS) / BARS) * 256), rest = 256 - part;
            if (!part || (over && over[v * WIDTH + u])) continue;
            for (int32_t k = 0; k < N * N; k++) {
                int32_t x = u * N + k % N + left, y = v * N + k / N + top;
                if (x < 0 || y < 0 || x >= WIDTH * N || y >= HEIGHT * N) continue;
                uint32_t *to = &window[y * WIDTH * N + x], t = *to;
                *to = ((t & 0xFF) * rest + red * part) >> 8 | (((t >> 8 & 0xFF) * rest + green * part) >> 8) << 8 | (((t >> 16 & 0xFF) * rest + blue * part) >> 8) << 16 |
                      (255 - ((255 - (t >> 24)) * rest >> 8)) << 24;
                if (y < *first) *first = y;
                if (y >= *last) *last = y + 1;
            }
        }
}
