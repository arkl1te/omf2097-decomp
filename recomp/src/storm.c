/* The sky at the end of the Katushai tournament. Not part of the original.
 *
 * There the clouds are part of a picture that never changes, and lightning is there for 0.15 seconds and gone at once. The game still
 * draws it like that, but in the window the clouds drift, and the lightning and the light it throws on everything fade out.
 *
 * The clouds. What stands in front of them is in the same picture, so it is told here where that is. Behind it the sky is filled in from
 * what is around it. Then the sky is taken apart into how bright it is in general, which stays, and the clouds, which move. As there is
 * only one picture of them, they move for some seconds and start again, twice, half of that time apart, and are only seen while they are
 * far from starting again. Its colours are 64 shades of blue in a row, so all of this is done with their numbers.
 *
 * The light. The game changes the colours for a flash. How strong it is follows from the colours themselves. As it gets weaker, the window
 * keeps some of it for a while.
 *
 * Nothing of the game reads what is here. */
#include <math.h>
#include <stdlib.h>

#include "glow.h"
#include "guest.h"
#include "particles.h"
#include "runtime.h"
#include "storm.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { BOTTOM = 150, SKY = WIDTH * BOTTOM };            /* the text is below */
enum { FIRST_BLUE = 96, LAST_BLUE = 159, BRIGHTEST = 191 /* flashes are of this colour */ };

/* How it looks. */
#define FAST 7.0                        /* pixels per second: the clouds at the top */
#define SLOW 1.5                        /* and those at the horizon */
#define RISES 0.27                      /* how much they go up on their way to the right */
#define STARTS_AGAIN 14.0               /* seconds */
#define BOLT_FADES 0.9                  /* seconds: lightning */
#define LIGHT_FADES 1.4                 /* and its light */

/* ---- the picture ----------------------------------------------------------------------------------------------- */

/* What stands in front of the sky, with a little of the sky around it: areas, and lines with their width. */
struct place { float x, y; };
static const struct area { int32_t count; struct place corners[31]; } areas[] = {
    {31, {{90, 150}, {100, 141}, {110, 134}, {120, 127}, {130, 119}, {140, 112}, {148, 107}, {160, 99}, {176, 87}, {190, 76}, {210, 62},
          {225, 50}, {235, 43}, {245, 36}, {260, 26}, {275, 14}, {288, 5}, {293, -1}, {322, -1}, {322, 4}, {301, 16}, {272, 38}, {257, 48},
          {236, 62}, {208, 81}, {190, 94}, {177, 103}, {155, 119}, {130, 134}, {120, 142}, {108, 150}}},             /* the handrail */
    {4, {{102, 141}, {110, 141}, {110, 151}, {102, 151}}},                                                          /* its posts */
    {4, {{122, 128}, {131, 128}, {130, 151}, {121, 151}}},
    {4, {{146, 108}, {155, 110}, {155, 151}, {145, 151}}},
    {4, {{174, 90}, {184, 90}, {188.5f, 151}, {176, 151}}},
    {4, {{207, 67}, {217, 67}, {232, 151}, {219, 151}}},
    {4, {{242, 40}, {253, 40}, {291.5f, 151}, {275, 151}}},
    {7, {{287, 8}, {299, 8}, {307, 23}, {319, 44}, {322, 49}, {322, 73}, {308, 49}}},
    {11, {{-1, 122}, {10, 125}, {20, 128}, {30, 131}, {40, 135}, {50, 137.5f}, {60, 140}, {70, 143}, {84, 150}, {84, 151}, {-1, 151}}},
    {5, {{55, 144}, {60, 125}, {70, 125}, {72, 147}, {60, 144}}},                                                   /* the tower */
};
static const struct line { float width; int32_t count; struct place points[6]; } lines[] = {                        /* the ropes */
    {8, 4, {{151, 124}, {160, 123}, {167.5f, 119}, {176, 111}}},
    {9, 4, {{150, 148}, {159, 147}, {168, 142}, {178, 133}}},
    {8, 4, {{126, 141.5f}, {132, 141}, {140, 135}, {147.5f, 126}}},
    {8, 4, {{180, 104}, {189, 103}, {198, 98}, {206, 93}}},
    {9, 4, {{181.5f, 129}, {192, 128}, {202, 122.5f}, {214, 111}}},
    {9, 6, {{213, 82}, {220, 81}, {230, 77}, {235, 74}, {245, 64}, {251, 57}}},
    {9, 5, {{219, 106}, {227, 106}, {235, 103}, {245, 96}, {259, 83.5f}}},
    {9, 5, {{222, 133}, {235, 133.5f}, {250, 128}, {260, 119}, {268, 110}}},
    {9, 2, {{268, 151}, {278, 142}}},
    {8, 2, {{205, 151}, {219, 136}}},
    {9, 4, {{253, 54.5f}, {262, 52.5f}, {272, 48.5f}, {281, 45}}},
    {10, 5, {{261, 79}, {274, 78}, {289, 71}, {301, 62}, {312, 51}}},
    {10, 5, {{271, 106.5f}, {281, 106.5f}, {295, 102}, {310, 93}, {321, 85}}},
    {11, 4, {{282, 140.5f}, {297, 140.5f}, {310, 137}, {321, 133}}},
    {9, 3, {{304, 22}, {313, 20}, {321, 15}}},
    {9, 3, {{280, 42}, {290, 35}, {298, 26}}},
    {11, 2, {{315, 46}, {321, 47}}},
};
static const uint64_t KNOWN = 0x9BAB29D37C3557A9u;        /* the sum of the picture that these belong to */

static uint8_t picture[ALL];            /* as the game has it */
static float general[SKY], clouds[SKY];                 /* the sky: how bright it is without clouds, and the difference that they make */
static float before[SKY], solid[SKY];   /* what is in front of it: the difference it makes, and how little of the sky goes through (0..1) */

static bool in_area(const struct area *a, double x, double y) {
    bool in = false;
    for (int32_t i = 0; i < a->count; i++) {
        struct place p = a->corners[i], q = a->corners[(i + 1) % a->count];
        if ((p.y > y) != (q.y > y) && x < (q.x - p.x) * (y - p.y) / (q.y - p.y) + p.x) in = !in;
    }
    return in;
}

static bool on_line(const struct line *l, double x, double y) {
    for (int32_t i = 0; i + 1 < l->count; i++) {
        double px = l->points[i].x, py = l->points[i].y, dx = l->points[i + 1].x - px, dy = l->points[i + 1].y - py;
        double part = ((x - px) * dx + (y - py) * dy) / fmax(dx * dx + dy * dy, 1e-9);
        part = part < 0 ? 0 : part > 1 ? 1 : part;
        if (hypot(x - px - part * dx, y - py - part * dy) <= l->width / 2) return true;
    }
    return false;
}

static bool in_front(int32_t x, int32_t y) {
    for (size_t i = 0; i < sizeof areas / sizeof *areas; i++)
        if (in_area(&areas[i], x, y)) return true;
    for (size_t i = 0; i < sizeof lines / sizeof *lines; i++)
        if (on_line(&lines[i], x, y)) return true;
    return false;
}

/* Fill in the sky where `hidden`: from the next pixels of it on the four sides, then smoothly. */
static void sky_fill(float *sky, const bool *hidden) {
    enum { ROUNDS = 60 };
    static float next[SKY];
    for (int32_t i = 0; i < SKY; i++) {
        if (!hidden[i]) continue;
        double sum = 0, weights = 0;
        for (int32_t side = 0; side < 4; side++) {
            int32_t dx = side == 0 ? 1 : side == 1 ? -1 : 0, dy = side == 2 ? 1 : side == 3 ? -1 : 0, x = i % WIDTH, y = i / WIDTH, far = 0;
            while (x >= 0 && y >= 0 && x < WIDTH && y < BOTTOM && hidden[y * WIDTH + x]) x += dx, y += dy, far++;
            if (x < 0 || y < 0 || x >= WIDTH || y >= BOTTOM) continue;
            double weight = 1.0 / (far * far);
            sum += picture[y * WIDTH + x] * weight, weights += weight;
        }
        sky[i] = weights > 0 ? (float)(sum / weights) : (FIRST_BLUE + LAST_BLUE) / 2;
    }
    for (int32_t round = 0; round < ROUNDS; round++) {
        memcpy(next, sky, sizeof next);
        for (int32_t i = 0; i < SKY; i++) {
            if (!hidden[i]) continue;
            int32_t x = i % WIDTH, y = i / WIDTH;
            next[i] = (sky[x ? i - 1 : i] + sky[x < WIDTH - 1 ? i + 1 : i] + sky[y ? i - WIDTH : i] + sky[y < BOTTOM - 1 ? i + WIDTH : i]) / 4;
        }
        memcpy(sky, next, sizeof next);
    }
}

/* `i` mirrored at the ends of 0..n-1. */
static int32_t mirrored(int32_t i, int32_t n) {
    i = abs(i) % (2 * n - 2);
    return i < n ? i : 2 * n - 2 - i;
}

static void blur(const float *from, float *to) {
    enum { WIDE = 26, REACH = 3 * WIDE };
    static float half[SKY];
    float weights[REACH + 1], all = 0;
    for (int32_t k = 0; k <= REACH; k++) weights[k] = (float)exp(-k * k / (2.0 * WIDE * WIDE)), all += weights[k] * (k ? 2 : 1);
    for (int32_t way = 0; way < 2; way++) {
        const float *in = way ? half : from;
        float *out = way ? to : half;
        for (int32_t i = 0; i < SKY; i++) {
            int32_t x = i % WIDTH, y = i / WIDTH;
            float sum = 0;
            for (int32_t k = -REACH; k <= REACH; k++)
                sum += weights[abs(k)] * (way ? in[mirrored(y + k, BOTTOM) * WIDTH + x] : in[y * WIDTH + mirrored(x + k, WIDTH)]);
            out[i] = sum / all;
        }
    }
}

static void picture_take_apart(void) {
    const float SLIGHT = 2, MUCH = 14;                  /* shades: a rope out of focus lets the sky through, a post doesn't */
    static float sky[SKY];
    static bool hidden[SKY];
    for (int32_t i = 0; i < SKY; i++) hidden[i] = in_front(i % WIDTH, i / WIDTH), sky[i] = picture[i];
    sky_fill(sky, hidden);
    blur(sky, general);
    for (int32_t i = 0; i < SKY; i++) {
        clouds[i] = sky[i] - general[i];
        before[i] = picture[i] - sky[i];                /* 0 where it isn't hidden */
        float part = (fabsf(before[i]) - SLIGHT) / (MUCH - SLIGHT);
        solid[i] = part < 0 ? 0 : part > 1 ? 1 : part;
    }
}

/* ---- the game's frames ------------------------------------------------------------------------------------------- */

/* Lightning. The robot with the number 4 has its own, in its second picture. */
enum { BOLT = 1 /* animation of the screen; the next one has the same picture */, ROBOT = 14, BOLTS = 2, NONE = 0 };
static uint8_t bolts[BOLTS][ALL];       /* its colours */
static uint8_t below[BOLTS][SKY];       /* what the robot has there without it */
static bool bolt_seen[BOLTS];           /* in the last frame */

struct frame {
    uint8_t whole[ALL];
    uint8_t robot[SKY];                 /* what is in front of the picture, without lightning */
    uint8_t palette[256][3];            /* without fades and flashes */
};
static struct frame frames[2], *drawn = &frames[0], *shown = &frames[1];
static uint8_t last_whole[ALL];         /* the frame before: the screen is copied piece by piece */
static bool there, any_shown, leaving;
static double began;                    /* seconds */

/* Something that is seen at once, and fades out as soon as the game stops showing it. */
struct fading { double most, since; };
static struct fading bolt_fades[BOLTS], sky_light, robot_light;

static double seconds(void) { return (double)now_ns() / 1e9; }

static double fade(struct fading *f, double seen, double now, double takes) {
    double part = 1 - (now - f->since) / takes, left = part > 0 ? f->most * part * part : 0;
    if (seen < left || seen <= 0) return left;
    f->most = seen, f->since = now;
    return seen;
}

static bool loaded(gptr button, uint32_t sprites) {
    enum { LOADED = 0x40 };
    return U8(button + BTN_STYLE) & LOADED && U8(button + BTN_SPRITE_COUNT) == sprites;
}

static void bolts_prepare(void) {
    static uint8_t dark[ALL];
    memset(bolts, NONE, sizeof bolts), memset(below, NONE, sizeof below), memset(dark, NONE, sizeof dark);
    gptr b = BUTTON(U32(g_buttons), BOLT), robot = BUTTON(U32(g_buttons), ROBOT);
    if (loaded(b, 1)) sprite_to_pixels(b + BTN_SPRITES, 0, 0, (uint8_t (*)[WIDTH])bolts[0]);
    if (!loaded(robot, 2)) return;
    sprite_to_pixels(robot + BTN_SPRITES, 0, 0, (uint8_t (*)[WIDTH])dark);
    sprite_to_pixels(robot + BTN_SPRITES + 0x10, 0, 0, (uint8_t (*)[WIDTH])bolts[1]);
    for (int32_t i = 0; i < SKY; i++) {
        uint8_t with = bolts[1][i] ? bolts[1][i] : picture[i], without = dark[i] ? dark[i] : picture[i];
        bolts[1][i] = with != without ? with : NONE;
        below[1][i] = dark[i];
    }
}

/* The screen of a tournament's end has been loaded. */
void storm_begin(void) {
    there = any_shown = leaving = false;
    if (!particles_smooth()) return;
    uint64_t sum = 14695981039346656037u;
    memcpy(picture, mem + U32(U32(g_buttons) + 0x14), sizeof picture);
    for (int32_t i = 0; i < SKY; i++) sum = (sum ^ picture[i]) * 1099511628211u;
    if (sum != KNOWN) return;
    picture_take_apart();
    bolts_prepare();
    memset(bolt_fades, 0, sizeof bolt_fades);
    memset(&sky_light, 0, sizeof sky_light), memset(&robot_light, 0, sizeof robot_light);
    began = seconds();
    there = true;
    masi_effects_fade(true);
}

/* A robot has holes of some pixels where it happens to have the colour of the picture behind it. Nobody should see clouds there. */
static void holes_close(uint8_t *robot, const uint8_t *whole) {
    enum { SMALL = 40 };
    static bool visited[SKY];
    static int32_t found[SKY];
    memset(visited, 0, sizeof visited);
    for (int32_t start = 0; start < SKY; start++) {
        if (visited[start] || robot[start]) continue;
        int32_t count = 0;
        visited[start] = true, found[count++] = start;
        for (int32_t k = 0; k < count; k++) {
            int32_t at = found[k], x = at % WIDTH;
            const int32_t beside[4] = {x ? at - 1 : -1, x < WIDTH - 1 ? at + 1 : -1, at - WIDTH, at + WIDTH < SKY ? at + WIDTH : -1};
            for (int32_t n = 0; n < 4; n++)
                if (beside[n] >= 0 && !visited[beside[n]] && !robot[beside[n]]) visited[beside[n]] = true, found[count++] = beside[n];
        }
        for (int32_t k = 0; k < count && count < SMALL; k++) robot[found[k]] = whole[found[k]];
    }
}

/* The frame is complete, and goes to the screen now. */
void storm_frame_end(void) {
    if (!there) return;
    memcpy(drawn->whole, mem + U32(g_frame_buffer), sizeof drawn->whole);
    memcpy(drawn->palette, mem + g_screen + SCREEN_PALETTE, sizeof drawn->palette);
    memcpy(last_whole, any_shown ? shown->whole : drawn->whole, sizeof last_whole);
    const uint8_t *whole = drawn->whole;
    for (int32_t k = 0; k < BOLTS; k++) {               /* robots can cover some of it */
        int32_t size = 0, same = 0;
        for (int32_t i = 0; i < SKY; i++)
            if (bolts[k][i] && (k == 1 || whole[i] >= FIRST_BLUE)) size++, same += whole[i] == bolts[k][i];
        bolt_seen[k] = same > size / 2;
    }
    for (int32_t i = 0; i < SKY; i++) {
        drawn->robot[i] = whole[i] == picture[i] ? NONE : whole[i];
        for (int32_t k = 0; k < BOLTS; k++)
            if (bolt_seen[k] && bolts[k][i] && whole[i] == bolts[k][i]) drawn->robot[i] = below[k][i];
    }
    holes_close(drawn->robot, picture);
    struct frame *f = drawn;
    drawn = shown;
    shown = f;
    any_shown = true;
}

/* The ending is over, but its picture stays until the next screen has faded it out. */
void storm_leave(void) {
    leaving = true;
    if (!any_shown) there = false;
    masi_effects_fade(false);
}

/* ---- the window ------------------------------------------------------------------------------------------------------ */

static float colors[256][3];            /* 0..255, as they are now */

/* What a flash of the level 64 adds to a colour: see palette_tint in screen.c. */
static double flash_adds(int32_t color, int32_t channel) {
    const uint8_t *c = shown->palette[color];
    int32_t peak = c[0] > c[1] ? c[0] : c[1];
    if (c[2] > peak) peak = c[2];
    return (shown->palette[BRIGHTEST][channel] - c[channel]) * peak / 64.0;
}

/* The level of the flash that the game shows in the colours from `first` to `last`, when all colours are at `light` (0..1). */
static double flash_level(uint8_t now[256][3], int32_t first, int32_t last, double light) {
    const double DARK = 0.3 /* too few shades to tell */, SURE = 4;
    double more = 0, most = 0;
    if (light < DARK) return 0;
    for (int32_t i = first; i <= last; i++)
        for (int32_t c = 0; c < 3; c++) more += now[i][c] / light - shown->palette[i][c], most += flash_adds(i, c);
    double level = most > 0 ? more / most * 64 : 0;
    return level < SURE ? 0 : level > 64 ? 64 : level;
}

static void colors_read(double now) {
    enum { FIRST_RED = 195, LAST_RED = 203, SKY_LAST = 190, ROBOT_FIRST = 1, ROBOT_LAST = 95 };
    uint8_t rgb[256][3];
    int32_t red = 0, whole_red = 0;                     /* the frame around the text: flashes don't change it, only fades */
    for (int32_t i = 0; i < 256; i++) vga_palette_get(i, &rgb[i][0], &rgb[i][1], &rgb[i][2]);
    for (int32_t i = FIRST_RED; i <= LAST_RED; i++) red += rgb[i][0], whole_red += shown->palette[i][0];
    double light = whole_red ? (double)red / whole_red : 0;
    double sky_seen = flash_level(rgb, FIRST_BLUE, SKY_LAST, light), robot_seen = flash_level(rgb, ROBOT_FIRST, ROBOT_LAST, light);
    double sky = fade(&sky_light, sky_seen, now, LIGHT_FADES) - sky_seen, robot = fade(&robot_light, robot_seen, now, LIGHT_FADES) - robot_seen;
    for (int32_t i = 0; i < 256; i++) {
        double more = i >= ROBOT_FIRST && i <= ROBOT_LAST ? robot : i >= FIRST_BLUE && i <= SKY_LAST ? sky : 0;
        for (int32_t c = 0; c < 3; c++) {
            double v = rgb[i][c] + (more > 0 ? flash_adds(i, c) * more / 64 * light : 0);
            colors[i][c] = (float)(v > 63 ? 255 : v * 255 / 63);
        }
    }
}

static uint32_t rgb(const float *c) {
    return (uint32_t)(c[0] + 0.5f) | (uint32_t)(c[1] + 0.5f) << 8 | (uint32_t)(c[2] + 0.5f) << 16 | 0xFF000000u;
}

/* The clouds at a place between pixels; beyond the edges of the picture it is mirrored. */
static float clouds_at(float x, float y) {
    const float RIGHT = WIDTH - 1.01f, LOW = BOTTOM - 1.01f;
    x = fabsf(x), y = fabsf(y);
    if (x > RIGHT) x = 2 * RIGHT - x;
    if (y > LOW) y = 2 * LOW - y;
    int32_t i = (int32_t)x, j = (int32_t)y;
    float u = x - (float)i, v = y - (float)j;
    const float *c = &clouds[j * WIDTH + i];
    return (c[0] * (1 - u) + c[1] * u) * (1 - v) + (c[WIDTH] * (1 - u) + c[WIDTH + 1] * u) * v;
}

/* The picture as it is `time` seconds after the start, when it is as the game has it, in shades of blue. */
static void sky_draw(float *shades, double time) {
    enum { TIMES = 2 };
    float weights[TIMES], moved[TIMES], all = 0;
    for (int32_t k = 0; k < TIMES; k++) {
        double part = fmod(time / STARTS_AGAIN + 0.5 + k * 0.5, 1), w = 1 - fabs(2 * part - 1);
        weights[k] = (float)(w * w * (3 - 2 * w));
        moved[k] = (float)((part - 0.5) * STARTS_AGAIN);
        all += weights[k] * weights[k];
    }
    all = sqrtf(all);                                   /* so that they are as clear while both are seen */
    for (int32_t y = 0; y < BOTTOM; y++) {
        float speed = (float)(SLOW + (FAST - SLOW) * pow((double)(BOTTOM - y) / BOTTOM, 1.2));
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            shades[i] = picture[i];
            if (solid[i] >= 1) continue;
            float sum = 0;
            for (int32_t k = 0; k < TIMES; k++)
                if (weights[k] > 0) sum += weights[k] * clouds_at((float)x - moved[k] * speed, (float)y + moved[k] * speed * (float)RISES);
            float sky = general[i] + sum / all + before[i];
            sky = solid[i] * picture[i] + (1 - solid[i]) * sky;
            shades[i] = sky < FIRST_BLUE ? FIRST_BLUE : sky > LAST_BLUE ? LAST_BLUE : sky;
        }
    }
}

/* Draw the ending as it is at this moment into `window`, all of it. `screen` is what the game shows. Returns false if there is
   nothing to draw; then the game's own picture is right. */
bool storm_draw(uint32_t *window, const uint8_t *screen) {
    if (!there || !any_shown) return false;
    static uint8_t other[ALL];                          /* something is on the screen that isn't part of the scene */
    uint32_t others = 0;
    for (int32_t i = 0; i < ALL; i++) {
        other[i] = screen[i] != shown->whole[i] && screen[i] != last_whole[i];
        others += other[i];
    }
    if (others > ALL / 4) {                             /* another screen */
        if (leaving) there = false;
        return false;
    }

    static float shades[SKY];
    double now = seconds(), bolt[BOLTS];
    colors_read(now);
    for (int32_t k = 0; k < BOLTS; k++) bolt[k] = fade(&bolt_fades[k], bolt_seen[k], now, BOLT_FADES);
    sky_draw(shades, now - began);
    bool glows = glow_level() != GLOW_OFF;
    for (int32_t i = 0; i < ALL; i++) {
        enum { STRONG = 56, WEAK = 28, GLOWS_FROM = 150 };                  /* as in glow.c */
        float c[3];
        uint8_t light = 0;
        if (other[i] || i >= SKY) {
            memcpy(c, colors[other[i] ? screen[i] : shown->whole[i]], sizeof c);
        } else {
            uint8_t robot = shown->robot[i];
            int32_t shade = (int32_t)shades[i];
            float part = shades[i] - (float)shade;
            for (int32_t n = 0; n < 3; n++) c[n] = robot ? colors[robot][n] : colors[shade][n] + (colors[shade + 1][n] - colors[shade][n]) * part;
            for (int32_t k = 0; k < BOLTS; k++) {
                if (!bolts[k][i] || bolt[k] <= 0 || (robot && k == 0)) continue;
                for (int32_t n = 0; n < 3; n++) c[n] += (colors[bolts[k][i]][n] - c[n]) * (float)bolt[k];
                if (glows && bolts[k][i] >= GLOWS_FROM) light = (uint8_t)((bolts[k][i] == BRIGHTEST ? STRONG : WEAK) * bolt[k]);
            }
        }
        uint32_t color = rgb(c), at = (uint32_t)(i / WIDTH * N * WIDTH * N + i % WIDTH * N);
        for (int32_t v = 0; v < N; v++)
            for (int32_t u = 0; u < N; u++) window[at + (uint32_t)(v * WIDTH * N + u)] = color, glow_layer[at + (uint32_t)(v * WIDTH * N + u)] = light;
    }
    return true;
}
