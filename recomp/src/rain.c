/* Rain in the Power Plant, in some of the fights there. Not part of the original.
 *
 * The drops are drawn over the game's frame whenever the picture goes to the window, as sparks and scrap are (particles.c).
 * They fall at the pace of the fight: slower in slow motion, and not at all in a pause. Each one falls towards its own place on
 * the floor. Those behind the robots pass behind them, those in front pass in front, and those as far away as the robots hit
 * them, so that the floor below a robot stays dry. The fight itself doesn't know: nothing in it may read what is here.
 *
 * All of it is drawn in whole pixels of the game, so that it belongs to the picture and looks far away. Each drop has a path of
 * its own, nearly straight: see drop_start. The wind changes all the time, but only for the drops that start to fall. */
#include <math.h>
#include <stdlib.h>

#include "guest.h"
#include "particles.h"
#include "rain.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE };
enum { ARENA_POWER_PLANT = 2, ONE_IN = 3 /* fights there */ };
enum { ROBOT_COLORS = 96 };             /* the first ones of the palette; nothing else in the arena has them */
enum { RAIN_COLOR = 231 };              /* light blue: taken from the palette, to fade and flash along with everything */
enum { DROPS = 560, BITS = 600 };

/* The floor, in rows of the screen: where it begins, and where drops land that can hit a robot (they stand at 190). */
#define FLOOR_TOP 138.0
#define HIT_FROM 185.0
#define HIT_TO 194.0
#define FLOOR_END 216.0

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

/* What a drop leaves where it lands: a ring on the floor, or a droplet that jumps off. */
struct bit {
    enum { NOTHING, RING, DROPLET } kind;
    double x, y, speed_x, speed_y, size, age, lasts;
    double floor;
    bool on_robot, outside;
};
static struct bit bits[BITS];
static int next_bit;

static bool falling;
static double clock_from, clock_to, clock_now;          /* frames; the frame that is shown now leads from the first to the second */
static double moved_at;
static uint8_t robots[WIDTH * HEIGHT];                  /* where the window shows one */
static uint8_t fence[WIDTH * HEIGHT];                   /* where the arena has its posts and chains, from FLOOR_TOP on */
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
            uint8_t color = U8(background + (uint32_t)(y * WIDTH + x));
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

/* ---- the drops ---------------------------------------------------------------------------------------------- */

static bool can_hit(const struct drop *d) { return d->floor >= HIT_FROM && d->floor <= HIT_TO; }

/* A new drop above the screen, or with `anywhere` one that is on its way already. Its path is its own, and it keeps to it: a
   light drop falls slower than a heavy one, so that the wind takes it further, and none falls quite like the one beside it. */
static void drop_start(struct drop *d, bool anywhere) {
    double which = random_part();
    if (which < 0.5) d->floor = between(FLOOR_TOP, HIT_FROM);
    else if (which < 0.85) d->floor = between(HIT_FROM, HIT_TO);
    else d->floor = between(HIT_TO, FLOOR_END);
    d->size = 0.3 + 0.45 * (d->floor - FLOOR_TOP) / (190 - FLOOR_TOP);
    d->length = 1 + d->size * between(2.5, 7);
    double weight = between(0.78, 1.25);                /* 1 = middling */
    d->speed = (2.4 + 5 * d->size) * weight;
    d->slope = wind_now() / weight + between(-0.1, 0.1) + between(-0.08, 0.08);
    d->turns = between(-0.0007, 0.0007);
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

static void splash(double x, double y, double size, double floor, bool on_robot, bool outside) {
    int droplets = on_robot ? 2 : random_part() < size * 0.7;
    if (!on_robot) bit_add((struct bit){RING, x, y, 0, 0, size, 0, 9, floor, false, outside});
    for (int i = 0; i < droplets; i++) {
        double up = on_robot ? between(0.6, 1.8) : between(0.7, 1.5);
        bit_add((struct bit){DROPLET, x, y, between(-1, 1) * size, -up * size, size, 0, between(6, 11), floor, on_robot, outside});
    }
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

static void bit_move(struct bit *b, double frames) {
    enum { GRAVITY = 16 /* hundredths */ };
    if (b->kind == NOTHING) return;
    b->age += frames;
    b->x += b->speed_x * frames;
    b->y += b->speed_y * frames;
    if (b->kind == DROPLET) b->speed_y += GRAVITY / 100.0 * b->size * frames;
    if (b->age >= b->lasts || (b->kind == DROPLET && b->y > b->floor)) b->kind = NOTHING;
}

static void move_all(void) {
    enum { MOST = 4 };                                  /* frames at once: more only when something has held up the window */
    double frames = clock_now - moved_at;
    moved_at = clock_now;
    if (frames <= 0) return;
    if (frames > MOST) frames = MOST;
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
    for (int i = 0; i < DROPS; i++) drop_start(&drops[i], true);
}

void rain_stop(void) {
    falling = false;
    clock_from = clock_to = clock_now = moved_at = 0;
    memset(bits, 0, sizeof bits);
    memset(robots, 0, sizeof robots);
    memset(in_status, 0, sizeof in_status);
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

/* ---- the window --------------------------------------------------------------------------------------------- */

/* The next frame of the fight goes to the screen, and `part` of the time planned for the last one has gone by. */
void rain_frame_shown(double part) {
    clock_from += (clock_to - clock_from) * part;
    clock_to = floor(clock_to) + 1;
}

/* Where the robots are: in a frame, or put together from its parts (glide.c), with the corner of each at (x, y) in steps of 1/N. */
void rain_robots_seen(const uint8_t *frame) {
    for (uint32_t i = 0; i < sizeof robots; i++) robots[i] = frame[i] < ROBOT_COLORS && !(in_status[i] && frame[i] == status[i]);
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
    uint32_t r, g, b;
};
static uint8_t covered[WIDTH * HEIGHT];     /* by something that all of it is behind */

/* What something is behind of, besides what is `covered`. */
enum { BEHIND_ROBOTS = 1, BEHIND_FENCE = 2 };

/* Mix a pixel of the frame with the rain's colour. */
static void put(struct picture *pic, double x, double y, double opacity, uint32_t behind) {
    int32_t column = (int32_t)floor(x), row = (int32_t)floor(y), i = row * WIDTH + column;
    uint32_t a = opacity <= 0 ? 0 : opacity >= 1 ? 255 : (uint32_t)(opacity * 255);
    if (!a || column < 0 || row < 0 || column >= WIDTH || row >= HEIGHT) return;
    if (covered[i] || (behind & BEHIND_ROBOTS && robots[i]) || (behind & BEHIND_FENCE && fence[i])) return;
    for (int32_t v = 0; v < N; v++)
        for (int32_t u = 0; u < N; u++) {
            int32_t sx = column * N + u + pic->left, sy = row * N + v + pic->top;
            if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) continue;
            uint32_t *to = &pic->pixels[sy * WIDTH * N + sx], t = *to, rest = 255 - a;
            *to = (pic->r * a + (t & 0xFF) * rest) / 255 | (pic->g * a + (t >> 8 & 0xFF) * rest) / 255 << 8 |
                  (pic->b * a + (t >> 16 & 0xFF) * rest) / 255 << 16 | (255 * a + (t >> 24) * rest) / 255 << 24;
            if (sy < pic->first) pic->first = sy;
            if (sy >= pic->last) pic->last = sy + 1;
        }
}

/* A streak, one pixel wide and brighter towards its lower end. */
static void drop_draw(struct picture *pic, const struct drop *d) {
    int32_t rows = (int32_t)lround(d->length);
    double most = 0.10 + 0.32 * d->size;
    uint32_t behind = (d->floor <= HIT_TO ? BEHIND_ROBOTS : 0) | (d->outside ? BEHIND_FENCE : 0);
    for (int32_t i = 0; i < rows; i++) put(pic, d->x - d->slope * i, d->y - i, most * (1 - 0.65 * i / rows), behind);
}

/* A droplet is a pixel, and a ring two that move apart: more can't be seen of it from here. */
static void bit_draw(struct picture *pic, const struct bit *b) {
    double left = 1 - b->age / b->lasts;
    if (b->kind == DROPLET) put(pic, b->x, b->y, (b->on_robot ? 0.6 : 0.4) * left, (b->floor < HIT_FROM ? BEHIND_ROBOTS : 0) | (b->outside ? BEHIND_FENCE : 0));
    if (b->kind != RING) return;
    double radius = floor(0.5 + 3 * (1 - left) * b->size);
    for (int32_t side = radius ? -1 : 1; side <= 1; side += 2)
        put(pic, b->x + side * radius, b->y, 0.34 * left, (b->floor <= HIT_TO ? BEHIND_ROBOTS : 0) | BEHIND_FENCE);
}

/* Draw the rain as it is at this moment into the window, where the frame's corner is at (left, top) in steps of 1/N. `front`
   says what is in front of sparks (the robots and texts), and `menu`, if there is one, where another picture is over the fight. */
void rain_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *front, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!falling) return;
    clock_now = clock_from + (clock_to - clock_from) * glide_progress();
    move_all();

    /* In a pause it is a menu, of which some pixels look like the frame below: take all of its box. */
    bool paused = U8(g_replay_flags) & 2;
    int32_t x0 = WIDTH, x1 = 0, y0 = HEIGHT, y1 = 0;
    for (int32_t i = 0; menu && paused && i < WIDTH * HEIGHT; i++) {
        if (!menu[i]) continue;
        int32_t x = i % WIDTH, y = i / WIDTH;
        if (x < x0) x0 = x;
        if (x >= x1) x1 = x + 1;
        if (y < y0) y0 = y;
        if (y >= y1) y1 = y + 1;
    }
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
        int32_t x = i % WIDTH, y = i / WIDTH;
        covered[i] = (menu && menu[i]) || (front[i] && !robots[i]) || (in_status[i] && frame[i] == status[i]) || (x >= x0 && x < x1 && y >= y0 && y < y1);
    }

    uint8_t r, g, b;
    vga_palette_get(RAIN_COLOR, &r, &g, &b);
    struct picture pic = {window, left, top, *first, *last, r * 255u / 63, g * 255u / 63, b * 255u / 63};
    for (int i = 0; i < DROPS; i++) drop_draw(&pic, &drops[i]);
    for (int i = 0; i < BITS; i++) bit_draw(&pic, &bits[i]);
    *first = pic.first;
    *last = pic.last;
}
