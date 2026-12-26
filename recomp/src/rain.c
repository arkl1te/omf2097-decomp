/* Rain in the Power Plant, in some of the fights there. Not part of the original.
 *
 * The drops are drawn over the game's frame whenever the picture goes to the window, as sparks and scrap are (particles.c).
 * They fall at the pace of the fight: slower in slow motion, and not at all in a pause. Each one falls towards its own place on
 * the floor. Those behind the robots pass behind them, those in front pass in front, and those as far away as the robots hit
 * them, so that the floor below a robot stays dry. The fight itself doesn't know: nothing in it may read what is here.
 *
 * The robots are giants, and the rain has to say so. The mechanic in the hangar is an eighth as tall as one: here that would be 10
 * pixels, with a hand of one. So a drop is a hair, a quarter of a pixel wide, and falls slowly for its size on the screen. One alone
 * is hardly seen. What is seen is all of them: thousands, from far behind the fence to in front of the robots, and curtains of rain
 * and haze that drift through the picture (veil_draw). Drops that hit a robot leave a spray around it, and water runs off it. */
#include <math.h>
#include <stdlib.h>

#include "guest.h"
#include "particles.h"
#include "plant.h"
#include "rain.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { ARENA_POWER_PLANT = 2, ONE_IN = 3 /* fights there */ };
enum { ROBOT_COLORS = 96 };             /* the first ones of the palette; nothing else in the arena has them */
enum { RAIN_COLOR = 231, HAZE_COLOR = 122 };    /* light blue and grey: taken from the palette, to fade and flash along with everything */
enum { DROPS = 7000, BITS = 4000 };

/* The floor, in rows of the screen: where it begins, and where drops land that can hit a robot (they stand at 190). */
#define FLOOR_TOP 138.0
#define HIT_FROM 184.0
#define HIT_TO 196.0
#define FLOOR_END 214.0
#define HORIZON 115.0                   /* where the lines between its tiles would meet */
#define BACK_VEIL 0.46                  /* how much the haze hides at most, behind the robots and in front of them */
#define FRONT_VEIL 0.08
#define LEDGE 124.0                     /* behind it drops fall out of sight */

/* Lengths are in the game's pixels, times in its frames, of which a fight has about 48 per second. */
struct drop {
    double x, y;                        /* its lower end */
    double floor;                       /* the row it lands on */
    double size;                        /* 1 = as far away as the robots */
    double length;                      /* of the streak; gets shorter once it has landed */
    double speed;                       /* pixels down in a frame */
    double slope;                       /* pixels to the right for each one down */
    double turns;                       /* how much that changes for each one down */
    bool landed;
    bool outside;                       /* it lands on the other side of the fence */
};
static struct drop drops[DROPS];

/* What drops leave behind: a glint on the floor where one lands, spray that jumps off a robot, and water that runs off it. */
struct bit {
    enum { NOTHING, GLINT, SPRAY, RUNOFF } kind;
    double x, y, speed_x, speed_y, size, age, lasts;
    double floor;
    bool outside;
};
static struct bit bits[BITS];
static int next_bit;

static bool falling;
static double clock_from, clock_to, clock_now;          /* frames; the frame that is shown now leads from the first to the second */
static double moved_at;
static uint8_t robots[WIDTH * HEIGHT];                  /* where the window shows one */
static uint8_t fence[WIDTH * HEIGHT];                   /* where the arena has its posts and chains, from FLOOR_TOP on */
/* The signs, in the frame that is being drawn and in the one that is shown: where they are, and their colours there. */
static struct signs { uint8_t there[WIDTH * HEIGHT], colors[WIDTH * HEIGHT]; } signs_drawn, signs_shown;
static uint8_t before[WIDTH * HEIGHT], status[WIDTH * HEIGHT], in_status[WIDTH * HEIGHT];

/* ---- chance ------------------------------------------------------------------------------------------------- */

static uint64_t random_state;           /* of its own: the game's random numbers decide the fight */

static double random_part(void) {
    random_state ^= random_state << 13, random_state ^= random_state >> 7, random_state ^= random_state << 17;
    return (double)(random_state >> 11) / 9007199254740992.0;
}
static double between(double from, double to) { return from + (to - from) * random_part(); }

/* ---- the fence ---------------------------------------------------------------------------------------------- */

/* Find it in the arena's background: it is blue, but for the chains on the right, which are nearly black. The joints between the
   tiles are as dark, but only further down. */
static void fence_find(void) {
    enum { BLUE_FROM = 128, BLUE_TO = 145, DARK_TO = 106, CHAINS_FROM = 222, CHAINS_END = 176 };
    memset(fence, 0, sizeof fence);
    gptr background = U32(U32(g_buttons) + 0x14);       /* see frame_save */
    if (!background) return;
    for (int32_t y = (int32_t)FLOOR_TOP - 1; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            uint8_t color = plant_unshadowed((uint32_t)(y * WIDTH + x), U8(background + (uint32_t)(y * WIDTH + x)));
            fence[y * WIDTH + x] = (color >= BLUE_FROM && color <= BLUE_TO) || (color <= DARK_TO && x >= CHAINS_FROM && y < CHAINS_END);
        }
}

/* Is a place on the floor on the other side of it? Its posts stand on a line at the back and on one at each side. */
static bool behind_fence(double x, double y) {
    const double BACK = 151, FRONT = 191, LEFT = 21.7, RIGHT = 296.7, RISES = 0.55;     /* the posts nearest to the front */
    double inwards = x - LEFT < RIGHT - x ? x - LEFT : RIGHT - x, foot = FRONT - RISES * inwards;
    return y < (foot > BACK ? foot : BACK);
}

/* ---- the wind ----------------------------------------------------------------------------------------------- */

static double phases[3];                /* of its waves: different in every fight */

/* A wave that takes so many seconds, -1..1. */
static double wave(int i, double seconds) { return sin(phases[i] + clock_now / 48 * 6.283185307 / seconds); }

/* How far the wind of this moment blows a drop of middling weight to the right for each pixel it falls. */
static double wind_now(void) { return 0.26 * wave(0, 19) + 0.14 * wave(1, 7.3) + 0.05 * wave(2, 2.9); }

/* ---- the curtains -------------------------------------------------------------------------------------------- */

enum { NOISE = 128 };                   /* it repeats after so many steps */
static float noise[NOISE][NOISE];       /* 0..1, smooth */
static double drifted, fallen;          /* how far the curtains have moved, in pixels */

static void noise_make(void) {
    static float rough[NOISE][NOISE];
    float least = 1, most = 0;
    for (int y = 0; y < NOISE; y++)
        for (int x = 0; x < NOISE; x++) rough[y][x] = (float)random_part();
    for (int y = 0; y < NOISE; y++)
        for (int x = 0; x < NOISE; x++) {
            float sum = 0;
            for (int v = -2; v <= 2; v++)
                for (int u = -2; u <= 2; u++) sum += rough[(y + v) & (NOISE - 1)][(x + u) & (NOISE - 1)] * (float)((3 - abs(u)) * (3 - abs(v)));
            noise[y][x] = sum;
            if (sum < least || (!x && !y)) least = sum;
            if (sum > most) most = sum;
        }
    for (int y = 0; y < NOISE; y++)
        for (int x = 0; x < NOISE; x++) noise[y][x] = (noise[y][x] - least) / (most - least);
}

static float noise_at(float x, float y) {
    int u = (int)(x + 65536) - 65536, v = (int)(y + 65536) - 65536;         /* rounded down */
    float a = x - (float)u, b = y - (float)v;
    const float *upper = noise[v & (NOISE - 1)], *lower = noise[(v + 1) & (NOISE - 1)];
    int u0 = u & (NOISE - 1), u1 = (u + 1) & (NOISE - 1);
    return (upper[u0] * (1 - a) + upper[u1] * a) * (1 - b) + (lower[u0] * (1 - a) + lower[u1] * a) * b;
}

/* How hard it rains at a place, 0..1: gusts, much larger than a robot, that go with the wind. `depth` tells those apart that are
   nearer or farther away. */
static double hardness(double x, double y, double depth) {
    double n = noise_at((float)((x - drifted * (0.5 + depth)) / 34 + 40 * depth), (float)((y - fallen * 0.4) / 75 + 17 * depth));
    n = (n - 0.25) / 0.5;
    return n < 0 ? 0 : n > 1 ? 1 : n;
}

/* ---- the drops ---------------------------------------------------------------------------------------------- */

/* How large things look that stand on a row of the floor: 1 at the robots. */
static double scale_at(double row) { return (row - HORIZON) / (190 - HORIZON); }

static bool can_hit(const struct drop *d) { return d->floor >= HIT_FROM && d->floor <= HIT_TO; }

/* A new drop above the screen, or with `anywhere` one that is on its way already. Its path is its own, and it keeps to it: a
   light drop falls slower than a heavy one, so that the wind takes it further, and none falls quite like the one beside it. */
static void drop_start(struct drop *d, bool anywhere) {
    double which = random_part();
    if (which < 0.42) d->floor = between(LEDGE - 3, 152);
    else if (which < 0.62) d->floor = between(152, HIT_FROM);
    else if (which < 0.9) d->floor = between(HIT_FROM, HIT_TO);
    else d->floor = between(HIT_TO, FLOOR_END);
    double weight = between(0.78, 1.25);                /* 1 = middling */
    d->size = scale_at(d->floor);
    d->speed = (1.1 + 2.1 * d->size) * weight;
    d->length = d->speed * between(0.9, 1.5);           /* what the eye makes of its way */
    d->slope = wind_now() / weight + between(-0.07, 0.07) + between(-0.05, 0.05);
    d->turns = between(-0.0005, 0.0005);
    d->landed = false;
    d->y = anywhere ? between(0, d->floor) : -between(0, 40);
    /* Where it lands. On the side the wind blows to, that can be outside the screen: its upper corner needs those drops. */
    double drift = d->slope * d->floor;
    double lands = between(drift < 0 ? drift - 15 : -15, drift > 0 ? WIDTH + drift + 15 : WIDTH + 15);
    d->x = lands - d->slope * (d->floor - d->y);
    d->outside = behind_fence(lands, d->floor);
}

static void bit_add(struct bit b) {
    bits[next_bit] = b;
    next_bit = (next_bit + 1) % BITS;
}

/* A drop has landed. What jumps off a robot hangs around it for a while, as it is so small. */
static void splash(double x, double y, double size, double floor, bool on_robot, bool outside) {
    if (!on_robot && floor < FLOOR_TOP) return;
    if (!on_robot) bit_add((struct bit){GLINT, x, y, 0, 0, size, 0, between(3, 7), floor, outside});
    int drops = on_robot ? 3 + (random_part() < 0.5) : random_part() < 0.3 * size;
    for (int i = 0; i < drops; i++)
        bit_add((struct bit){SPRAY, x, y, between(-0.3, 0.3) * size + 0.4 * wind_now(), -between(0.1, on_robot ? 0.6 : 0.35) * size, size, 0,
                             between(6, on_robot ? 26 : 11), floor, outside});
}

static bool is_robot(double x, double y) {
    int32_t column = (int32_t)floor(x), row = (int32_t)floor(y);
    return column >= 0 && row >= 0 && column < WIDTH && row < HEIGHT && robots[row * WIDTH + column];
}

static void drop_move(struct drop *d, double frames) {
    double way = d->speed * frames;
    if (d->landed) {                                    /* the rest of the streak follows */
        d->length -= way;
        if (d->length <= 0) drop_start(d, false);
        return;
    }
    if (can_hit(d) && is_robot(d->x, d->y)) {           /* a robot has moved over it */
        drop_start(d, false);
        return;
    }
    d->slope += d->turns * way;
    if (d->y < FLOOR_TOP) d->outside = behind_fence(d->x + d->slope * (d->floor - d->y), d->floor);
    while (way > 0) {
        double step = way < 0.5 ? way : 0.5;
        way -= step;
        d->x += d->slope * step;
        d->y += step;
        bool robot = can_hit(d) && is_robot(d->x, d->y);
        if (!robot && d->y < d->floor) continue;
        d->landed = true;
        d->length -= way;
        if (robot || d->floor < HEIGHT) splash(d->x, d->y, d->size, d->floor, robot, d->outside && !robot);
        return;
    }
}

/* Water runs off the robots where nothing of them is below: at elbows, fingers and the chin. */
static void robots_drip(double frames) {
    enum { TRIES = 26, LOWEST = 176 };
    for (double tries = TRIES * frames; tries > 0; tries--) {
        if (tries < 1 && random_part() > tries) break;
        int32_t x = (int32_t)between(2, WIDTH - 2);
        for (int32_t y = (int32_t)between(20, LOWEST); y < LOWEST; y++) {
            if (!robots[y * WIDTH + x]) continue;
            const uint8_t *below = &robots[(y + 1) * WIDTH + x];
            if (below[-1] || below[0] || below[1] || below[WIDTH]) continue;
            bit_add((struct bit){RUNOFF, x + random_part(), y + 1, 0.2 * wind_now(), between(0.2, 0.6), 1, 0, 200, 190 + between(-4, 4), false});
            break;
        }
    }
}

static void bit_move(struct bit *b, double frames) {
    const double PULL = 0.03;                           /* pixels per frame, more each frame: little, for giants */
    if (b->kind == NOTHING) return;
    b->age += frames;
    b->x += b->speed_x * frames;
    b->y += b->speed_y * frames;
    if (b->kind == SPRAY) b->speed_y += PULL * b->size * frames;
    if (b->kind == RUNOFF) {
        if (b->speed_y < 3) b->speed_y += 2 * PULL * frames;
        if (b->y > b->floor) splash(b->x, b->floor, 1, b->floor, false, false);
        if (is_robot(b->x, b->y + 1)) b->kind = NOTHING;
    }
    if (b->age >= b->lasts || (b->kind != GLINT && b->y > b->floor)) b->kind = NOTHING;
}

static void move_all(void) {
    enum { MOST = 4 };                                  /* frames at once: more only when something has held up the window */
    double frames = clock_now - moved_at;
    moved_at = clock_now;
    if (frames <= 0) return;
    if (frames > MOST) frames = MOST;
    drifted += 2.2 * wind_now() * frames;
    fallen += 2.4 * frames;
    robots_drip(frames);
    for (int i = 0; i < BITS; i++) bit_move(&bits[i], frames);
    for (int i = 0; i < DROPS; i++) drop_move(&drops[i], frames);
}

/* ---- the fight ---------------------------------------------------------------------------------------------- */

/* A fight is about to begin: does it rain in this one? */
void rain_begin(void) {
    rain_stop();
    if (U8(g_arena) != ARENA_POWER_PLANT || !particles_smooth()) return;
    const char *always = getenv("OMF_RAIN");
    if (!random_state) random_state = now_ns() * 0x9E3779B97F4A7C15u | 1;
    falling = random_part() * ONE_IN < 1;
    if (always) falling = atoi(always);
    if (!falling) return;
    fence_find();
    for (uint32_t i = 0; i < sizeof phases / sizeof *phases; i++) phases[i] = between(0, 6.283185307);
    noise_make();
    for (int i = 0; i < DROPS; i++) drop_start(&drops[i], true);
}

void rain_stop(void) {
    falling = false;
    clock_from = clock_to = clock_now = moved_at = 0;
    memset(bits, 0, sizeof bits);
    memset(robots, 0, sizeof robots);
    memset(in_status, 0, sizeof in_status);
    memset(&signs_drawn, 0, sizeof signs_drawn);
    memset(&signs_shown, 0, sizeof signs_shown);
}

bool rain_falls(void) { return falling; }

/* Around drawing the bars, names and points at the top: the rain is behind them. */
void rain_status_begin(void) {
    if (falling) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void rain_status_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!falling) return;
    memcpy(status, frame, sizeof status);
    for (uint32_t i = 0; i < sizeof before; i++) in_status[i] = frame[i] != before[i];
}

/* The rain is behind the signs, too, though the game draws them before the robots, which can be in front of them. */
bool rain_sign_drawing;
void rain_signs_begin(void) {
    if (falling) memset(signs_drawn.there, 0, sizeof signs_drawn.there);
}
void rain_sign_begin(uint32_t thing) {
    enum { FIRST = GLIDE_ANIMATION + 6 /* ROUND */, LAST = GLIDE_ANIMATION + 11 /* READY: see fight.c */ };
    rain_sign_drawing = falling && thing >= FIRST && thing <= LAST;
}
void rain_sign_run(uint32_t at, uint32_t count) {
    uint32_t from = at - U32(g_frame_buffer);
    if (from >= WIDTH * HEIGHT || count > WIDTH * HEIGHT - from) return;
    memset(signs_drawn.there + from, 1, count);
    memcpy(signs_drawn.colors + from, mem + at, count);
}
void rain_sign_end(void) { rain_sign_drawing = false; }

/* Is a sign seen there, and nothing in front of it? */
static bool is_sign(int32_t i, uint8_t color) { return signs_shown.there[i] && signs_shown.colors[i] == color; }

/* ---- the window --------------------------------------------------------------------------------------------- */

/* The next frame of the fight goes to the screen, and `part` of the time planned for the last one has gone by. */
void rain_frame_shown(double part) {
    clock_from += (clock_to - clock_from) * part;
    clock_to = floor(clock_to) + 1;
    if (falling) signs_shown = signs_drawn;
}

/* Where the robots are: in a frame, or put together from its parts (glide.c), with the corner of each at (x, y) in steps of 1/N. */
void rain_robots_seen(const uint8_t *frame) {
    for (uint32_t i = 0; i < sizeof robots; i++) robots[i] = frame[i] < ROBOT_COLORS && !(in_status[i] && frame[i] == status[i]) && !is_sign((int32_t)i, frame[i]);
}
void rain_robots_clear(void) { memset(robots, 0, sizeof robots); }
void rain_robot_part(const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    int32_t left = (int32_t)lround((double)x / N), top = (int32_t)lround((double)y / N);
    for (int32_t row = 0; row < height; row++)
        for (int32_t column = 0; column < width; column++) {
            int32_t i = row * width + column, u = left + column, v = top + row;
            if (solid[i] && colors[i] < ROBOT_COLORS && u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) robots[v * WIDTH + u] = 1;
        }
}

struct picture {
    uint32_t *pixels;                   /* RGBA with the colours multiplied by the opacity, WIDTH * N by HEIGHT * N */
    int32_t left, top;                  /* where the frame's corner is in it */
    int32_t first, last;                /* the rows drawn into */
    uint32_t r, g, b;                   /* of the drops */
    uint32_t haze_r, haze_g, haze_b;
};
static uint8_t covered[WIDTH * HEIGHT];     /* by something that all of it is behind */

/* What something is behind of, besides what is `covered`. */
enum { BEHIND_ROBOTS = 1, BEHIND_FENCE = 2 };

static uint32_t mix(uint32_t t, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    uint32_t rest = 255 - a;
    return (r * a + (t & 0xFF) * rest) / 255 | (g * a + (t >> 8 & 0xFF) * rest) / 255 << 8 | (b * a + (t >> 16 & 0xFF) * rest) / 255 << 16 |
           (255 * a + (t >> 24) * rest) / 255 << 24;
}

static bool hidden(int32_t i, uint32_t behind) {
    return covered[i] || (behind & BEHIND_ROBOTS && robots[i]) || (behind & BEHIND_FENCE && fence[i]);
}

/* Mix a step of the window, of which N by N are a pixel of the frame, with the drops' colour. (x, y) is in the frame. */
static void put(struct picture *pic, double x, double y, double opacity, uint32_t behind) {
    int32_t u = (int32_t)floor(x * N), v = (int32_t)floor(y * N), sx = u + pic->left, sy = v + pic->top;
    uint32_t a = opacity <= 0 ? 0 : opacity >= 1 ? 255 : (uint32_t)(opacity * 255);
    if (!a || u < 0 || v < 0 || u >= WIDTH * N || v >= HEIGHT * N || hidden(v / N * WIDTH + u / N, behind)) return;
    if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) return;
    uint32_t *to = &pic->pixels[sy * WIDTH * N + sx];
    *to = mix(*to, pic->r, pic->g, pic->b, a);
    if (sy < pic->first) pic->first = sy;
    if (sy >= pic->last) pic->last = sy + 1;
}

/* A hair, brighter towards its lower end. The farther away, the fainter, and those nearest are out of focus. */
static void drop_draw(struct picture *pic, const struct drop *d) {
    int32_t steps = (int32_t)lround(d->length * N);
    double near = d->size > 1.15 ? 0.6 : 1, most = (0.16 + 0.4 * d->size) * near * (0.35 + 0.65 * hardness(d->x, d->y, d->size));
    uint32_t behind = (d->floor <= HIT_TO ? BEHIND_ROBOTS : 0) | (d->outside ? BEHIND_FENCE : 0);
    if (d->y > d->floor + 1) return;
    for (int32_t i = 0; i < steps; i++) put(pic, d->x - d->slope * i / N, d->y - (double)i / N, most * (1 - 0.7 * i / steps), behind);
}

static void bit_draw(struct picture *pic, const struct bit *b) {
    double left = 1 - b->age / b->lasts;
    uint32_t behind = (b->floor < HIT_FROM ? BEHIND_ROBOTS : 0) | (b->outside ? BEHIND_FENCE : 0);
    if (b->kind == SPRAY) put(pic, b->x, b->y, 0.85 * left, behind);
    if (b->kind == GLINT)                               /* flat on the floor */
        for (int32_t i = 0; i < (b->size > 0.6 ? 2 : 1); i++) put(pic, b->x + (double)i / N, b->y, (0.2 + 0.35 * b->size) * left, behind | BEHIND_ROBOTS | BEHIND_FENCE);
    if (b->kind == RUNOFF)
        for (int32_t i = 0; i < (int32_t)(b->speed_y * 1.6 * N) + 1; i++) put(pic, b->x, b->y - (double)i / N, 0.5, 0);
}

/* How thick the veil is in a row, in 1/255: behind the robots, where that in front of them is added, and in front of them. */
struct veil { float all[WIDTH + 1], front[WIDTH + 1]; };

static void veil_row(struct veil *veil, int32_t y) {
    enum { WIDE = 8 };                                  /* the gusts are so large that a value for some pixels is enough */
    double far = y < LEDGE ? 0.45 + 0.55 * y / LEDGE : 1 - 0.85 * (y - LEDGE) / (HEIGHT - LEDGE), slope = wind_now();
    double floor = y < FLOOR_TOP ? 0 : 1 - (y - FLOOR_TOP) / (HEIGHT - FLOOR_TOP), mist = 0.22 * floor * floor;    /* from the drops that burst there */
    double behind = 0, behind_step = 0, front = 0, front_step = 0;
    for (int32_t x = 0; x <= WIDTH; x++) {
        double along = x - slope * y;                   /* the curtains hang the way the drops fall */
        if (x % WIDE == 0) {
            behind = hardness(along, y * 0.25, 0.2), behind_step = (hardness(along + WIDE, y * 0.25, 0.2) - behind) / WIDE;
            front = hardness(along, y * 0.25, 0.9), front_step = (hardness(along + WIDE, y * 0.25, 0.9) - front) / WIDE;
        }
        double folds = 0.45 + 0.66 * noise_at((float)((along - drifted) / 5), (float)((y - fallen) / 60)) +
                       0.44 * noise_at((float)((along - 1.4 * drifted) / 2.3 + 50), (float)((y - 1.3 * fallen) / 34));
        veil->front[x] = (float)(255 * FRONT_VEIL * (0.15 + 0.85 * front) * folds);
        veil->all[x] = (float)(255 * BACK_VEIL * (far * (0.15 + 0.85 * behind) * folds + mist)) + veil->front[x];
        behind += behind_step, front += front_step;
    }
}

/* The rain too far away to be seen as drops: curtains that hang from the clouds, and haze. It is thickest at the horizon and thin
   above the floor nearby, which puts the towers far behind the robots. In front of the robots there is only a breath of it. */
static void veil_draw(struct picture *pic) {
    static struct veil rows[2];                         /* every other row is worked out, and those between are mixed */
    for (int32_t y = 0; y < HEIGHT; y++) {
        struct veil *here = &rows[y / 2 & 1], *next = &rows[(y / 2 + 1) & 1];
        if (!y) veil_row(here, 0);
        if (y % 2 == 0) veil_row(next, y + 2);
        float part = y % 2 ? 0.5f : 0;
        uint32_t add[WIDTH * N], rest[WIDTH * N];       /* what to add to what is left of the colour below */
        float value = 0;
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            const float *a = robots[i] ? here->front : here->all, *b = robots[i] ? next->front : next->all;
            value = a[x] + (b[x] - a[x]) * part;
            float step = (a[x + 1] + (b[x + 1] - a[x + 1]) * part - value) / N;
            for (int32_t k = 0; k < N; k++, value += step) {
                uint32_t thick = covered[i] ? 0 : (uint32_t)value;
                add[x * N + k] = pic->haze_r * thick / 255 | pic->haze_g * thick / 255 << 8 | pic->haze_b * thick / 255 << 16 | thick << 24;
                rest[x * N + k] = 256 - thick;
            }
        }
        int32_t from = pic->left < 0 ? -pic->left : 0, to = WIDTH * N - (pic->left > 0 ? pic->left : 0);
        for (int32_t v = 0; v < N; v++) {
            int32_t sy = y * N + v + pic->top;
            if (sy < 0 || sy >= HEIGHT * N) continue;
            uint32_t *line = pic->pixels + sy * WIDTH * N + pic->left;
            for (int32_t u = from; u < to; u++) {
                uint32_t t = line[u];
                line[u] = add[u] + ((t & 0xFF00FF) * rest[u] >> 8 & 0xFF00FF) + ((t >> 8 & 0xFF00FF) * rest[u] & 0xFF00FF00);
            }
            if (sy < pic->first) pic->first = sy;
            if (sy >= pic->last) pic->last = sy + 1;
        }
    }
}

/* Draw the rain as it is at this moment into the window, where the frame's corner is at (left, top) in steps of 1/N. `front`
   says what is in front of sparks (the robots and texts), and `menu`, if there is one, where another picture is over the fight. */
void rain_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *front, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!falling) return;
    clock_now = clock_from + (clock_to - clock_from) * glide_progress();
    move_all();

    bool paused = U8(g_replay_flags) & 2;
    for (int32_t y = 0; y < HEIGHT; y++) {
        /* In a pause it is a menu, of which some pixels look like the frame below: take all between its edges. */
        int32_t x0 = WIDTH, x1 = 0;
        for (int32_t x = 0; menu && paused && x < WIDTH; x++)
            if (menu[y * WIDTH + x]) x0 = x < x0 ? x : x0, x1 = x + 1;
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            covered[i] = (menu && menu[i]) || (front[i] && !robots[i]) || (in_status[i] && frame[i] == status[i]) || is_sign(i, frame[i]) || (x >= x0 && x < x1);
        }
    }

    uint8_t r, g, b, haze_r, haze_g, haze_b;
    vga_palette_get(RAIN_COLOR, &r, &g, &b);
    vga_palette_get(HAZE_COLOR, &haze_r, &haze_g, &haze_b);
    struct picture pic = {window, left, top, *first, *last, r * 255u / 63, g * 255u / 63, b * 255u / 63,
                          haze_r * 255u / 63, haze_g * 255u / 63, haze_b * 255u / 63};
    veil_draw(&pic);
    for (int i = 0; i < DROPS; i++) drop_draw(&pic, &drops[i]);
    for (int i = 0; i < BITS; i++) bit_draw(&pic, &bits[i]);
    *first = pic.first;
    *last = pic.last;
}
