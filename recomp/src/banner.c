/* The flag at the end of the WAR Invitational, and the sky behind it. Not part of the original.
 *
 * There the flag and its pole have 20 pictures, shown for 7 ticks each, so they move in jerks, 14 times per second, and every 1.4 seconds is just like
 * the one before. For the first 7 seconds they also slide in from the right, by whole pixels, and then stop at once. The clouds are part of a picture
 * that never changes. The game still draws it like that, but the window shows a flag that waves without end, and clouds that drift in the same wind.
 *
 * The flag. banner_points.h tells how its shape changes over the 20 pictures, for any moment, also between them. With that it is known which
 * place on the cloth each pixel of each picture shows. So the cloth is put together once, flat (`cloth`): each place on it has the colour of the
 * pixel, of all pictures, whose middle is nearest to it. Then the shape of the moment is drawn with that, in pixels as large as the game's and in its own
 * colours. The same goes for the pole, which bends a little. The ropes between them are drawn as lines.
 *
 * The wind isn't always the same: how far and how fast the flag waves changes slowly, and small ripples run along it. So no wave is like the last one.
 *
 * The clouds. The sky is taken apart into how bright it is in general, which stays, and the clouds. Those are in layers, the upper ones being nearer
 * and faster. They keep their pixels, which move by fractions of one. Each layer is a long strip that ends where it begins: the picture, and then the same turned by 180 degrees, which looks like other
 * clouds, each fading into the other. It takes more than a minute until the first ones are back.
 *
 * Nothing of the game reads what is here. */
#include <math.h>
#include <stdlib.h>

#include "banner.h"
#include "banner_points.h"
#include "guest.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { BOTTOM = 150, SKY = WIDTH * BOTTOM };            /* the text is below */
enum { FIRST_BLUE = 96, BLUES = 64 };                   /* the sky and the pole: shades from dark to bright */
#define TURN 6.283185307179586
#define TICKS 100.0                     /* in a second */

/* How it looks. */
#define WAVE_TAKES 1.4                  /* seconds: 20 pictures of 7 ticks */
#define FASTER 0.14                     /* how much its speed changes, */
#define FARTHER 0.16                    /* and how far the flag and the pole go */
#define RIPPLE 0.9                      /* pixels, at the loose end */
#define RIPPLE_TAKES 0.83               /* seconds */
#define SWELL 0.35f                     /* how much a cloud can get stronger or weaker */
static const struct layer { double speed; float top, full_from, full_to, end; } layers[] = {    /* pixels per second, and rows */
    {7.0, -2, -1, 58, 78}, {4.5, 58, 78, 112, 126}, {3.0, 112, 126, 151, 152},
};
enum { LAYERS = sizeof layers / sizeof *layers };

static double seconds(void) { return (double)now_ns() / 1e9; }
static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float smooth(float v) { v = clamp01(v); return v * v * (3 - 2 * v); }

/* ---- the clouds --------------------------------------------------------------------------------------------------- */

enum { OVERLAP = 64, STRIP = 2 * (WIDTH - OVERLAP) /* pixels until it is at its beginning again */ };
enum { ONE = 64 };                      /* a shade, in these numbers: */
static int16_t general[BOTTOM][WIDTH], strips[LAYERS][BOTTOM][STRIP * N + N];     /* in points of the window from left to right; the first ones again at the end */

/* `i` mirrored at the ends of 0..n-1. */
static int32_t mirrored(int32_t i, int32_t n) {
    i = abs(i) % (2 * n - 2);
    return i < n ? i : 2 * n - 2 - i;
}

static void blur(const float *from, float *to, int32_t width, float wide) {
    enum { MOST = 80 };
    static float half[BOTTOM * STRIP];
    float weights[MOST + 1], all = 0;
    int32_t reach = (int32_t)(3 * wide + 1) < MOST ? (int32_t)(3 * wide + 1) : MOST;
    for (int32_t k = 0; k <= reach; k++) weights[k] = expf(-(float)(k * k) / (2 * wide * wide)), all += weights[k] * (k ? 2 : 1);
    for (int32_t way = 0; way < 2; way++) {
        const float *in = way ? half : from;
        float *out = way ? to : half;
        for (int32_t y = 0; y < BOTTOM; y++)
            for (int32_t x = 0; x < width; x++) {
                float sum = 0;
                for (int32_t k = -reach; k <= reach; k++)
                    sum += weights[abs(k)] * (way ? in[mirrored(y + k, BOTTOM) * width + x] : in[y * width + mirrored(x + k, width)]);
                out[y * width + x] = sum / all;
            }
    }
}

static void sky_prepare(const uint8_t *picture) {
    static float sky[SKY], wide[SKY], clouds[SKY];
    const float WIDE = 26;
    for (int32_t i = 0; i < SKY; i++) sky[i] = (float)(picture[i] - FIRST_BLUE);
    blur(sky, wide, WIDTH, WIDE);
    for (int32_t i = 0; i < SKY; i++) general[i / WIDTH][i % WIDTH] = (int16_t)lrintf(wide[i] * ONE), clouds[i] = sky[i] - wide[i];
    for (int32_t k = 0; k < LAYERS; k++) {
        const struct layer *l = &layers[k];
        for (int32_t y = 0; y < BOTTOM; y++) {
            float there = smooth(((float)y - l->top) / (l->full_from - l->top)) * smooth((l->end - (float)y) / (l->end - l->full_to));
            for (int32_t x = 0; x < STRIP; x++) {
                float sum = 0, all = 0;
                for (int32_t turned = 0; turned < 2; turned++) {
                    int32_t at = (x - turned * STRIP / 2 + STRIP) % STRIP;
                    if (at >= WIDTH) continue;
                    float w = smooth(((float)at + 0.5f) / OVERLAP) * smooth(((float)(WIDTH - at) - 0.5f) / OVERLAP);
                    int32_t row = turned ? mirrored((int32_t)(l->top + l->end) - y, BOTTOM) : y;
                    sum += w * clouds[row * WIDTH + (turned ? WIDTH - 1 - at : at)], all += w * w;
                }
                for (int32_t n = 0; n < N; n++) strips[k][y][x * N + n] = (int16_t)lrintf(there * sum / sqrtf(all) * ONE);      /* as clear where two overlap */
            }
            memcpy(&strips[k][y][STRIP * N], strips[k][y], N * sizeof strips[k][y][0]);
        }
    }
}

/* A number at random for each point of a grid, -1..1, and what is between them, smoothly. */
static float random_at(int32_t a, int32_t b, int32_t c) {
    uint32_t n = (uint32_t)a * 0x9E3779B9u ^ (uint32_t)b * 0x85EBCA6Bu ^ (uint32_t)c * 0xC2B2AE35u;
    n = (n ^ n >> 15) * 0x2C1B3C6Du;
    n = (n ^ n >> 12) * 0x297A2D39u;
    return (float)(n ^ n >> 15) / 2147483648.0f - 1;
}
static float between(float a, float b, float part) { return a + (b - a) * smooth(part); }
static float wander(double at, int32_t which) {
    double from = floor(at);
    return between(random_at((int32_t)from, which, 7), random_at((int32_t)from + 1, which, 7), (float)(at - from));
}

/* Draw the sky as it is `time` seconds after the start, when it is as the game has it. */
static void sky_draw(uint32_t *window, double time, const float (*colors)[3]) {
    enum { STEPS = 16, TABLE = BLUES * STEPS, ACROSS = 64, DOWN = 24 /* pixels from one point of the swell to the next */, GRID = STRIP / ACROSS };
    const double SWELL_TAKES = 7;
    static uint32_t table[TABLE];
    for (int32_t i = 0; i < TABLE; i++) {
        const float *a = colors[FIRST_BLUE + i / STEPS], *b = colors[FIRST_BLUE + (i / STEPS < BLUES - 1 ? i / STEPS + 1 : i / STEPS)];
        float part = (float)(i % STEPS) / STEPS;
        table[i] = 0xFF000000u;
        for (int32_t c = 0; c < 3; c++) table[i] |= (uint32_t)(a[c] + (b[c] - a[c]) * part + 0.5f) << 8 * c;
    }

    float swell[LAYERS][BOTTOM / DOWN + 2][GRID + 1];
    double turn = floor(time / SWELL_TAKES);
    float starts = smooth((float)time / 4), part = (float)(time / SWELL_TAKES - turn);
    for (int32_t k = 0; k < LAYERS; k++)
        for (int32_t j = 0; j < BOTTOM / DOWN + 2; j++)
            for (int32_t i = 0; i <= GRID; i++) {
                int32_t which = k * 1000 + j * 100 + i % GRID;
                swell[k][j][i] = 1 + starts * SWELL * between(random_at(which, (int32_t)turn, 1), random_at(which, (int32_t)turn + 1, 1), part);
            }

    for (int32_t v = 0; v < BOTTOM; v++) {
        static int32_t shades[WIDTH * N];                /* 256 times as fine */
        float y = (float)v;
        for (int32_t u = 0; u < WIDTH * N; u++) shades[u] = general[v][u / N] * 256;
        for (int32_t k = 0; k < LAYERS; k++) {
            if (y <= layers[k].top || y >= layers[k].end) continue;
            double moved = fmod(time * layers[k].speed, STRIP), at = moved > 0 ? (STRIP - moved) * N : 0;
            int32_t from = (int32_t)at, fine = (int32_t)((at - from) * 256), j = (int32_t)(y / DOWN);
            float down = smooth(y / DOWN - (float)j);
            const int16_t *row = strips[k][v];
            for (int32_t x = 0; x < WIDTH; x++) {
                int32_t first = from + x * N;
                if (first >= STRIP * N) first -= STRIP * N;
                float across = (float)first / (N * ACROSS);
                int32_t i = (int32_t)across;
                if (i >= GRID) i = GRID - 1;
                float side = smooth(across - (float)i), (*s)[GRID + 1] = &swell[k][j];
                float grown = (s[0][i] * (1 - side) + s[0][i + 1] * side) * (1 - down) + (s[1][i] * (1 - side) + s[1][i + 1] * side) * down;
                int32_t much = (int32_t)(grown * 256);
                for (int32_t n = 0; n < N; n++) shades[x * N + n] += ((row[first + n] * (256 - fine) + row[first + n + 1] * fine) >> 8) * much;
            }
        }
        uint32_t *to = window + v * N * WIDTH * N;
        for (int32_t u = 0; u < WIDTH * N; u++) {
            int32_t shade = shades[u] / (256 * ONE / STEPS);
            to[u] = table[shade < 0 ? 0 : shade >= TABLE ? TABLE - 1 : shade];
        }
        for (int32_t n = 1; n < N; n++) memcpy(to + n * WIDTH * N, to, WIDTH * N * sizeof *to);
    }
}

/* ---- the shapes ------------------------------------------------------------------------------------------------------- */

/* Where the wind has got to: the turn in the wave (one after 20 pictures), how far everything goes, and the ripples. */
struct wind { double turn, far, ripple, ripple_far; };

enum { PICTURES = 20 };
struct spot { float x, y; };
struct shape { struct spot points[FLAG_LONG][FLAG_HIGH]; float pole[3]; };

/* The middle of the pole is at x = p[0] + p[1] * s + p[2] * s * s, s being how far above row 150 it is, in 100 pixels: first where it is in the
   middle, and then the cosine and the sine of the turn and so on, as in banner_points.h. */
static const float pole_bends[7][3] = {
    {100.095f, 12.999f, 4.265f}, {0.036f, 0.204f, -3.467f}, {-0.003f, 0.017f, -0.018f}, {0.002f, -0.026f, 0.054f},
    {-0.001f, 0.007f, -0.009f}, {-0.001f, 0.062f, -0.451f}, {0.002f, -0.018f, 0.018f},
};

/* The pole goes to and fro at one speed in the pictures, and turns at once. In the window (`eased`) it swings, and so does the edge of the flag that is
   tied to it: that has the same terms, which are taken off the whole flag. What the cloth does beyond that stays. */
static void shape_at(struct shape *s, double turn, double far, bool eased) {
    float terms[FLAG_TERMS] = {1};
    for (int32_t h = 1; h < FLAG_TERMS; h++) terms[h] = (float)(far * (h % 2 ? cos((h + 1) / 2 * TURN * turn) : sin(h / 2 * TURN * turn)));
    memset(s, 0, sizeof *s);
    for (int32_t h = 0; h < FLAG_TERMS; h++)
        for (int32_t i = 0; i < FLAG_LONG; i++)
            for (int32_t j = 0; j < FLAG_HIGH; j++) {
                const float *p = flag_points[h][i][j], *tied = flag_points[h][0][j];
                bool less = eased && h > 2;
                s->points[i][j].x += terms[h] * (p[0] - (less ? tied[0] : 0)), s->points[i][j].y += terms[h] * (p[1] - (less ? tied[1] : 0));
            }
    for (int32_t h = 0; h < (eased ? 3 : 7); h++)
        for (int32_t i = 0; i < 3; i++) s->pole[i] += terms[h] * pole_bends[h][i];
}

/* How much each of `n` points of a Bezier curve counts at `t`. */
static void bezier(float t, int32_t n, float *w) {
    w[0] = 1;
    for (int32_t k = 1; k < n; k++) {
        w[k] = w[k - 1] * t;
        for (int32_t i = k - 1; i > 0; i--) w[i] = w[i] * (1 - t) + w[i - 1] * t;
        w[0] *= 1 - t;
    }
}
static struct spot flag_spot(const struct shape *s, const float *along, const float *across) {
    struct spot p = {0, 0};
    for (int32_t i = 0; i < FLAG_LONG; i++)
        for (int32_t j = 0; j < FLAG_HIGH; j++) p.x += along[i] * across[j] * s->points[i][j].x, p.y += along[i] * across[j] * s->points[i][j].y;
    return p;
}

/* How far to the right of its place everything is at `tick`. In the script it goes at one speed until the end; here it slows down before that, and is
   there at the same moment. */
static const char SCRIPT[] = "x=170A7-x=170B7-", SCRIPT_THERE[] = "S7-x=0T7-";
static float slide_at(double tick) {
    const double FROM = 170, BEGINS = 7, TAKES = 686, SLOWS = 160;
    double left = BEGINS + TAKES - tick, speed = FROM / (TAKES - SLOWS / 2);
    if (left <= 0) return 0;
    if (left >= TAKES) return (float)FROM;
    return (float)(left < SLOWS ? speed * left * left / (2 * SLOWS) : speed * (left - SLOWS / 2));
}

/* The pole as pieces of a line, from below the screen's edge to above its top. A point on it is told by how far up that is and how far to the right of the middle. */
enum { POLE_LOW = 4, POLE_LONG = 132, POLE_LEFT = 12, POLE_WIDE = 24 };         /* pixels; row 150 is POLE_LOW above the start */
struct bone { struct spot middle, up; };
static void bones_make(const float *pole, struct bone *bones) {
    double y = BOTTOM;
    for (int32_t i = POLE_LOW; i >= 0; i--) {
        float slope = pole[1] / 100;
        bones[i].up = (struct spot){slope / hypotf(1, slope), -1 / hypotf(1, slope)};
        bones[i].middle = (struct spot){pole[0] - (float)(POLE_LOW - i) * bones[i].up.x, BOTTOM - (float)(POLE_LOW - i) * bones[i].up.y};
    }
    for (int32_t i = POLE_LOW + 1; i <= POLE_LONG; i++) {
        double s = (BOTTOM - y) / 100, slope = (pole[1] + 2 * pole[2] * s) / 100;
        y -= 1 / hypot(1, slope);
        s = (BOTTOM - y) / 100, slope = (pole[1] + 2 * pole[2] * s) / 100;
        bones[i].middle = (struct spot){(float)(pole[0] + pole[1] * s + pole[2] * s * s), (float)y};
        bones[i].up = (struct spot){(float)(slope / hypot(1, slope)), (float)(-1 / hypot(1, slope))};
    }
}
static struct spot pole_spot(const struct bone *bones, float up, float right) {
    up = up < 0 ? 0 : up > POLE_LONG - 0.01f ? POLE_LONG - 0.01f : up;
    const struct bone *a = &bones[(int32_t)up], *b = a + 1;
    float part = up - floorf(up), ux = a->up.x + (b->up.x - a->up.x) * part, uy = a->up.y + (b->up.y - a->up.y) * part;
    return (struct spot){a->middle.x + (b->middle.x - a->middle.x) * part - uy * right, a->middle.y + (b->middle.y - a->middle.y) * part + ux * right};
}

/* ---- the cloth and the pole, laid flat ---------------------------------------------------------------------------------- */

enum { CLOTH_WIDE = 336, CLOTH_HIGH = 160, POLE_FINE = 4 };
#define BESIDE 0.03f                    /* how far they go on beyond the edges of the flag, in lengths and heights of it */
#define BELOW 0.06f
static uint8_t flags[PICTURES][ALL], poles[PICTURES][ALL];                       /* the game's pictures */
static uint8_t cloth[CLOTH_HIGH][CLOTH_WIDE], pole_flat[POLE_LONG * POLE_FINE][POLE_WIDE * POLE_FINE];      /* 0 = nothing */
static float cloth_long[CLOTH_WIDE][FLAG_LONG], cloth_across[CLOTH_HIGH][FLAG_HIGH];

/* Take the pixel of a picture at a place, if it tells more about it than what is known: the nearer its middle, and the larger the cloth is there, the more. */
static void look(const uint8_t *picture, struct spot p, float size, float *best, uint8_t *color) {
    int32_t x = (int32_t)floorf(p.x), y = (int32_t)floorf(p.y);
    if (x < 0 || y < 0 || x >= WIDTH || y >= BOTTOM) return;
    float dx = p.x - (float)x - 0.5f, dy = p.y - (float)y - 0.5f, tells = size / (0.02f + dx * dx + dy * dy);
    if (tells > *best) *best = tells, *color = picture[y * WIDTH + x];
}

static void flat_make(void) {
    static struct shape shapes[PICTURES];
    static struct bone bones[PICTURES][POLE_LONG + 1];
    for (int32_t k = 0; k < PICTURES; k++) shape_at(&shapes[k], (double)k / PICTURES, 1, false), bones_make(shapes[k].pole, bones[k]);
    for (int32_t y = 0; y < CLOTH_HIGH; y++) {
        struct spot last[PICTURES];
        for (int32_t k = 0; k < PICTURES; k++) last[k] = flag_spot(&shapes[k], cloth_long[1], cloth_across[y]);
        for (int32_t x = 0; x < CLOTH_WIDE; x++) {
            float best = 0;
            cloth[y][x] = 0;
            for (int32_t k = 0; k < PICTURES; k++) {    /* where the flag turns away from us, a picture tells less */
                struct spot p = flag_spot(&shapes[k], cloth_long[x], cloth_across[y]);
                float dx = (p.x - last[k].x) * N, dy = (p.y - last[k].y) * N;
                look(flags[k], p, 0.01f + dx * dx + dy * dy, &best, &cloth[y][x]);
                last[k] = p;
            }
        }
    }
    for (int32_t y = 0; y < POLE_LONG * POLE_FINE; y++)
        for (int32_t x = 0; x < POLE_WIDE * POLE_FINE; x++) {
            float best = 0;
            pole_flat[y][x] = 0;
            for (int32_t k = 0; k < PICTURES; k++)
                look(poles[k], pole_spot(bones[k], ((float)y + 0.5f) / POLE_FINE, ((float)x + 0.5f) / POLE_FINE - POLE_LEFT), 1, &best, &pole_flat[y][x]);
        }
}

/* ---- the game's frames ------------------------------------------------------------------------------------------------ */

enum { POLE = 9, ROBOT = 10 };          /* animations of the screen: the pole, and the flags of the robots */
static const uint64_t KNOWN_SKY = 0xD4E71D102889114Eu, KNOWN_POLE = 0x285DD689669AA033u; /* the sums of the pictures that this belongs to */

struct frame { uint8_t whole[ALL]; int32_t tick; };
static struct frame frames[2], *drawn = &frames[0], *shown = &frames[1];
static uint8_t last_whole[ALL];         /* the frame before: the screen is copied piece by piece */
static bool there, any_shown, leaving;
static double began, last_drawn, tick_zero;             /* seconds; tick_zero: when tick 0 was */
static struct wind wind;

static uint64_t sum_of(uint64_t sum, const uint8_t *pixels, int32_t count) {
    for (int32_t i = 0; i < count; i++) sum = (sum ^ pixels[i]) * 1099511628211u;
    return sum;
}

static bool pictures_read(int32_t button, uint8_t (*pictures)[ALL]) {
    enum { LOADED = 0x40, SPRITE_STEP = 0x10 };
    gptr b = BUTTON(U32(g_buttons), button);
    if (!(U8(b + BTN_STYLE) & LOADED) || U8(b + BTN_SPRITE_COUNT) != PICTURES) return false;
    memset(pictures, 0, PICTURES * sizeof *pictures);
    for (uint32_t k = 0; k < PICTURES; k++) {
        gptr sprite = b + BTN_SPRITES + k * SPRITE_STEP;
        if (!U32(sprite + SPRITE_DATA)) return false;
        sprite_to_pixels(sprite, 0, 0, (uint8_t (*)[WIDTH])pictures[k]);
    }
    return U32(b + BTN_SCRIPT) && !strncmp(gstr(U32(b + BTN_SCRIPT)), SCRIPT, sizeof SCRIPT - 1) && strstr(gstr(U32(b + BTN_SCRIPT)), SCRIPT_THERE);
}

/* The screen of a tournament's end has been loaded. */
void banner_begin(int32_t model) {
    const uint64_t EMPTY = 14695981039346656037u;
    static uint8_t picture[SKY];
    there = any_shown = leaving = false;
    if (!particles_smooth()) return;
    memcpy(picture, mem + U32(U32(g_buttons) + 0x14), sizeof picture);
    uint64_t sky = sum_of(EMPTY, picture, SKY);
    if (sky != KNOWN_SKY || !pictures_read(POLE, poles) || sum_of(EMPTY, poles[0], sizeof poles) != KNOWN_POLE) return;
    if (!pictures_read(ROBOT + model, flags)) return;
    for (int32_t x = 0; x < CLOTH_WIDE; x++) bezier(((float)x + 0.5f) / CLOTH_WIDE * (1 + 2 * BESIDE) - BESIDE, FLAG_LONG, cloth_long[x]);
    for (int32_t y = 0; y < CLOTH_HIGH; y++) bezier(((float)y + 0.5f) / CLOTH_HIGH * (1 + 2 * BELOW) - BELOW, FLAG_HIGH, cloth_across[y]);
    sky_prepare(picture);
    flat_make();
    wind = (struct wind){0, 1, 0, 0};
    there = true;
}

/* The frame is complete, and goes to the screen now. */
void banner_frame_end(void) {
    if (!there) return;
    memcpy(drawn->whole, mem + U32(g_frame_buffer), sizeof drawn->whole);
    memcpy(last_whole, any_shown ? shown->whole : drawn->whole, sizeof last_whole);
    struct frame *f = drawn;
    drawn = shown;
    shown = f;

    /* The game counts whole ticks, and one or two for a frame. Follow it without its jerks. */
    enum { FARTHEST = 5 };
    double now = seconds();
    shown->tick = I16(BUTTON(U32(g_buttons), POLE) + BTN_FRAME);
    double ahead = shown->tick + 0.5 - (now - tick_zero) * TICKS;
    if (!any_shown || fabs(ahead) > FARTHEST) tick_zero = now - (shown->tick + 0.5) / TICKS;
    else tick_zero -= ahead * 0.05 / TICKS;
    if (!any_shown) began = last_drawn = now;
    any_shown = true;
}

/* The ending is over, but its picture stays until the next screen has faded it out. */
void banner_leave(void) {
    leaving = true;
    if (!any_shown) there = false;
}

/* ---- the window --------------------------------------------------------------------------------------------------------- */

/* The tick it is now, with fractions. If no frame comes, everything stands still. */
static double tick_now(void) {
    enum { WAITS = 3 };
    double tick = (seconds() - tick_zero) * TICKS;
    return tick < 0 ? 0 : tick > shown->tick + WAITS ? shown->tick + WAITS : tick;
}

static uint8_t scene[BOTTOM][WIDTH];    /* the flag and what holds it, where they are when they have slid in; 0 = nothing */

static void pole_draw(const struct bone *bones) {
    enum { STAR_FROM = 108 /* above the start; the ropes are below that, and not part of it */ };
    const float RIGHT = 5.4f, RIGHT_TOP = 4.3f;         /* the edge of the pole at both ends */
    for (int32_t v = 0; v < BOTTOM; v++) {
        float y = (float)v + 0.5f;
        int32_t i = 0;
        while (i < POLE_LONG && bones[i].middle.y > y) i++;
        const struct bone *bone = &bones[i];
        for (int32_t u = (int32_t)bone->middle.x - POLE_LEFT + 1; u < (int32_t)bone->middle.x + POLE_LEFT; u++) {
            float dx = (float)u + 0.5f - bone->middle.x, dy = y - bone->middle.y;
            float up = (float)i + dx * bone->up.x + dy * bone->up.y, right = -dx * bone->up.y + dy * bone->up.x;
            if (up < STAR_FROM && right > RIGHT + (RIGHT_TOP - RIGHT) * up / STAR_FROM) continue;
            if (up >= POLE_LONG || right < -POLE_LEFT || right >= POLE_WIDE - POLE_LEFT) continue;
            uint8_t color = pole_flat[(int32_t)((up < POLE_LOW + 1 ? POLE_LOW + 1 : up) * POLE_FINE)][(int32_t)((right + POLE_LEFT) * POLE_FINE)];
            if (color) scene[v][u] = color;
        }
    }
}

/* A rope: a line of pixels, dark at its edges. */
static void rope_draw(struct spot a, struct spot b, uint8_t color) {
    const float EDGE = 1.45f, CORE = 0.5f;
    float dx = b.x - a.x, dy = b.y - a.y, length = fmaxf(dx * dx + dy * dy, 0.01f);
    for (int32_t v = (int32_t)fminf(a.y, b.y) - 2; v < (int32_t)fmaxf(a.y, b.y) + 3; v++)
        for (int32_t u = (int32_t)fminf(a.x, b.x) - 2; u < (int32_t)fmaxf(a.x, b.x) + 3; u++) {
            float x = (float)u + 0.5f - a.x, y = (float)v + 0.5f - a.y, part = clamp01((x * dx + y * dy) / length);
            float away = hypotf(x - part * dx, y - part * dy);
            if (away < EDGE) scene[v][u] = away < CORE ? color : FIRST_BLUE;
        }
}

/* Which place on the cloth each pixel shows. */
enum { ACROSS = 64, DOWN = 14 };        /* the pieces that it is made of */
enum { ON_LEFT = 104, ON_TOP = 40, ON_WIDE = 116, ON_HIGH = 84 };               /* it never leaves that part of the scene */
static struct spot on_cloth[ON_HIGH][ON_WIDE];

static void piece_place(const struct spot *at, const struct spot *on) {
    float area = (at[1].x - at[0].x) * (at[2].y - at[0].y) - (at[2].x - at[0].x) * (at[1].y - at[0].y);
    if (fabsf(area) < 1e-6f) return;
    int32_t x0 = (int32_t)ceilf(fminf(at[0].x, fminf(at[1].x, at[2].x)) - 0.5f), x1 = (int32_t)floorf(fmaxf(at[0].x, fmaxf(at[1].x, at[2].x)) - 0.5f);
    int32_t y0 = (int32_t)ceilf(fminf(at[0].y, fminf(at[1].y, at[2].y)) - 0.5f), y1 = (int32_t)floorf(fmaxf(at[0].y, fmaxf(at[1].y, at[2].y)) - 0.5f);
    x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 >= ON_WIDE ? ON_WIDE - 1 : x1, y1 = y1 >= ON_HIGH ? ON_HIGH - 1 : y1;
    for (int32_t v = y0; v <= y1; v++)
        for (int32_t u = x0; u <= x1; u++) {
            const float LEAST = -1e-4f;
            float x = (float)u + 0.5f - at[0].x, y = (float)v + 0.5f - at[0].y;
            float b = (x * (at[2].y - at[0].y) - (at[2].x - at[0].x) * y) / area, c = ((at[1].x - at[0].x) * y - x * (at[1].y - at[0].y)) / area;
            if (b < LEAST || c < LEAST || b + c > 1 - LEAST) continue;
            on_cloth[v][u] = (struct spot){on[0].x + b * (on[1].x - on[0].x) + c * (on[2].x - on[0].x), on[0].y + b * (on[1].y - on[0].y) + c * (on[2].y - on[0].y)};
        }
}

/* The loose end ripples. */
static struct spot rippled(struct spot p, float along) {
    float far = along > 0 ? (float)wind.ripple_far * along * sqrtf(along) : 0;
    double turn = TURN * (1.3 * along - wind.ripple);
    p.y += far * (float)sin(turn), p.x += 0.4f * far * (float)cos(turn);
    return p;
}

static void flag_draw(const struct shape *s) {
    static struct spot at[ACROSS + 1][DOWN + 1];
    for (int32_t i = 0; i <= ACROSS; i++)
        for (int32_t j = 0; j <= DOWN; j++) {
            float along[FLAG_LONG], across[FLAG_HIGH], u = (float)i / ACROSS * (1 + 2 * BESIDE) - BESIDE, v = (float)j / DOWN * (1 + 2 * BELOW) - BELOW;
            bezier(u, FLAG_LONG, along), bezier(v, FLAG_HIGH, across);
            struct spot p = rippled(flag_spot(s, along, across), u);
            at[i][j] = (struct spot){p.x - ON_LEFT, p.y - ON_TOP};
        }
    for (int32_t v = 0; v < ON_HIGH; v++)
        for (int32_t u = 0; u < ON_WIDE; u++) on_cloth[v][u].x = -1;
    for (int32_t i = 0; i < ACROSS; i++)
        for (int32_t j = 0; j < DOWN; j++) {
            struct spot on[4], place[4];
            for (int32_t k = 0; k < 4; k++) {
                int32_t a = i + (k & 1), b = j + (k >> 1);
                on[k] = (struct spot){(float)a / ACROSS * CLOTH_WIDE, (float)b / DOWN * CLOTH_HIGH}, place[k] = at[a][b];
            }
            piece_place(place, on), piece_place(place + 1, on + 1);
        }
    for (int32_t v = 0; v < ON_HIGH; v++)
        for (int32_t u = 0; u < ON_WIDE; u++) {
            struct spot on = on_cloth[v][u];
            if (on.x < 0 || on.x >= CLOTH_WIDE || on.y < 0 || on.y >= CLOTH_HIGH) continue;
            uint8_t color = cloth[(int32_t)on.y][(int32_t)on.x];
            if (color) scene[v + ON_TOP][u + ON_LEFT] = color;
        }
}

static void wind_blow(double now) {
    const double LONGEST = 0.1, CHANGES = 2.3, STARTS = 2;       /* seconds; when nothing was drawn for longer, everything has stood still */
    double takes = now - last_drawn, time = now - began, starts = smooth((float)(time / STARTS));
    last_drawn = now;
    if (takes > LONGEST) takes = LONGEST;
    wind.turn += takes / WAVE_TAKES * (1 + FASTER * wander(time / CHANGES, 1));
    wind.far = 1 + starts * FARTHER * wander(time / CHANGES, 2);
    wind.ripple += takes / RIPPLE_TAKES;
    wind.ripple_far = starts * RIPPLE * (1 + 0.6 * wander(time / CHANGES, 3));
}

/* Draw the ending as it is at this moment into `window`, all of it. `screen` is what the game shows. Returns false if there is
   nothing to draw; then the game's own picture is right. */
bool banner_draw(uint32_t *window, const uint8_t *screen) {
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

    static float colors[256][3];                        /* 0..255, as they are now */
    uint32_t palette[256];
    for (int32_t i = 0; i < 256; i++) {
        uint8_t c[3];
        vga_palette_get(i, &c[0], &c[1], &c[2]);
        palette[i] = 0xFF000000u;
        for (int32_t k = 0; k < 3; k++) colors[i][k] = (float)c[k] * 255 / 63, palette[i] |= (uint32_t)(colors[i][k] + 0.5f) << 8 * k;
    }

    enum { ROPE_TOP = 20, ROPE_LOW = 34 };              /* shades */
    struct shape shape;
    static struct bone bones[POLE_LONG + 1];
    double now = seconds();
    wind_blow(now);
    sky_draw(window, now - began, colors);
    shape_at(&shape, wind.turn, wind.far, true);
    bones_make(shape.pole, bones);
    const float pole_top = 109.5f, pole_low = 60.5f, pole_edge = 2.5f;          /* where the ropes are tied to it */
    memset(scene, 0, sizeof scene);
    rope_draw(pole_spot(bones, pole_top, pole_edge), shape.points[0][0], FIRST_BLUE + ROPE_TOP);
    rope_draw(pole_spot(bones, pole_low, pole_edge), shape.points[0][FLAG_HIGH - 1], FIRST_BLUE + ROPE_LOW);
    pole_draw(bones);
    flag_draw(&shape);
    int32_t slide = (int32_t)lroundf(slide_at(tick_now()) * N);         /* all pixels move together, by points of the window */
    for (int32_t v = 0; v < BOTTOM * N; v++)
        for (int32_t u = slide; u < WIDTH * N; u++) {
            uint8_t color = scene[v / N][(u - slide) / N];
            if (color) window[v * WIDTH * N + u] = palette[color];
        }
    for (int32_t i = 0; i < ALL; i++) {                 /* the text, and menus */
        if (i < SKY && !other[i]) continue;
        uint32_t color = palette[other[i] ? screen[i] : shown->whole[i]];
        for (int32_t k = 0; k < N * N; k++) window[(i / WIDTH * N + k / N) * WIDTH * N + i % WIDTH * N + k % N] = color;
    }
    return true;
}
