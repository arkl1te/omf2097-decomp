/* The night sky of the Danger Room, between the two pipes. Not part of the original, where its clouds are painted on the arena's picture and
 * never move.
 *
 * It is drawn over the game's frame whenever the picture goes to the window, as the sky of the Stadium is (stadium.c), at the pace of the
 * fight, and only where the frame shows the arena's own picture. The fight doesn't know of it: nothing in it may read what is here.
 *
 * The sky has two blues, 96 and 122, in a pattern of single pixels. The clouds have the colours next to 122, which get brighter with
 * their number: how far a pixel is from 122 is how much of a cloud it is, less than 0 for the dark ones. The clouds are taken out of the
 * picture and put back where they have drifted to. The long one goes up to the right, and drifts along its own line, so that it stays as
 * slanted as it is; the others lie flat, and are slower, as they are farther away. Beyond the pipes they are mirrored, so that they never end.
 * On the way they swell and thin out, and faint new ones pass between them.
 *
 * The pipes have the same colours, so it is told here where the sky is. Below it are the edge of the land and the spikes on it, which stay. */
#include <math.h>

#include "elements.h"
#include "glow.h"
#include "guest.h"
#include "icepit.h"
#include "night.h"
#include "particles.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { ROWS = 35, SKY = ROWS * WIDTH, LEFT = 92, RIGHT = 222 };         /* the sky is within these columns */
enum { CLEAR = 122, OTHER_BLUE = 96, DARKEST = 118, BRIGHTEST = 134 };
#define FRAMES 48.0                                     /* of a fight, in a second */

/* How it looks. Lengths are in the game's pixels, times in seconds, and the strength of clouds in shades. */
#define LONG_SPEED 3.4
#define HIGH_SPEED 3.0
#define LOW_SPEED 1.7
#define SWELL 0.55f                                     /* how much a cloud can get stronger or weaker */
#define WISPS 5.0f
#define HAZE 1.8f

/* The first and the last column of each row, and what else isn't sky. */
static const uint8_t edges[ROWS][2] = {
    {92, 222}, {92, 222}, {92, 222}, {92, 222}, {92, 222}, {93, 222}, {93, 222}, {92, 222}, {93, 222}, {96, 222}, {97, 222}, {97, 217},
    {97, 217}, {97, 217}, {97, 217}, {101, 214}, {101, 214}, {101, 213}, {101, 213}, {101, 213}, {101, 213}, {104, 210}, {104, 210},
    {104, 210}, {104, 210}, {105, 208}, {105, 207}, {107, 207}, {107, 207}, {107, 207}, {107, 207}, {110, 205}, {110, 205}, {110, 204}, {110, 204},
};
static const struct { uint8_t x0, x1, y0, y1; } hidden[] = {
    {219, 219, 8, 10},                                                  /* the end of a rib of the right pipe */
    {113, 116, 32, 34}, {135, 138, 34, 34}, {155, 158, 34, 34}, {176, 179, 34, 34}, {197, 200, 34, 34},         /* the tips of the spikes */
};
static const uint64_t KNOWN = 0x39AC739A60D20254u;                       /* the sum of the picture's rows with the sky, to which these belong */

/* The long cloud: its middle is at row `LINE_Y` in column `LINE_X`. */
enum { LINE_X = 101, LINE_ABOVE = 5, LINE_BELOW = 3, LINE_ROWS = LINE_ABOVE + LINE_BELOW + 1 };
#define LINE_Y 17.5f
#define LINE_SLOPE (-0.07f)

static bool there;
static double clock_from, clock_to, clock_now;          /* frames, as in rain.c */
static uint8_t picture[ALL];                            /* the arena without anything in it */
static uint8_t before[SKY], status[SKY];                /* the bars, names and points at the top; 0 = nothing of them */
static bool is_sky[SKY];
static float blues[SKY];                                /* how much of the sky's blue is 96 and not 122, 0..1 */
static float long_cloud[LINE_ROWS][WIDTH], clouds[SKY];

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
static float line_at(float x) { return LINE_Y + LINE_SLOPE * (x - LINE_X); }

/* ---- the picture ------------------------------------------------------------------------------------------------------- */

/* How much of a cloud is painted there. */
static float cloud_painted(int32_t x, int32_t y) {
    if (x < 0 || y < 0 || x >= WIDTH || y >= ROWS || !is_sky[y * WIDTH + x]) return 0;
    uint8_t color = picture[y * WIDTH + x];
    return color >= DARKEST && color <= BRIGHTEST ? (float)(color - CLEAR) : 0;
}

static bool on_line(int32_t x, int32_t y) {
    float away = (float)y - line_at((float)x);
    return away > -LINE_ABOVE + 0.5f && away < LINE_BELOW;
}

/* Some clouds are painted as every second pixel, which would crawl along as dots. */
static void row_soften(float *row) {
    float last = row[0];
    for (int32_t x = 1; x < WIDTH - 1; x++) {
        float here = row[x];
        row[x] = (last + 2 * here + row[x + 1]) / 4;
        last = here;
    }
}

static void picture_take_apart(void) {
    memset(is_sky, 0, sizeof is_sky);
    for (int32_t y = 0; y < ROWS; y++)
        for (int32_t x = edges[y][0]; x <= edges[y][1]; x++) is_sky[y * WIDTH + x] = true;
    for (size_t i = 0; i < sizeof hidden / sizeof *hidden; i++)
        for (int32_t y = hidden[i].y0; y <= hidden[i].y1; y++)
            for (int32_t x = hidden[i].x0; x <= hidden[i].x1; x++) is_sky[y * WIDTH + x] = false;

    for (int32_t y = 0; y < ROWS; y++)
        for (int32_t x = 0; x < WIDTH; x++) clouds[y * WIDTH + x] = on_line(x, y) ? 0 : cloud_painted(x, y);
    for (int32_t k = 0; k < LINE_ROWS; k++)             /* straightened: each column is moved so that the line is level */
        for (int32_t x = 0; x < WIDTH; x++) {
            float at = line_at((float)x) + (float)(k - LINE_ABOVE), part = at - floorf(at);
            int32_t y = (int32_t)floorf(at);
            float upper = on_line(x, y) ? cloud_painted(x, y) : 0, lower = on_line(x, y + 1) ? cloud_painted(x, y + 1) : 0;
            long_cloud[k][x] = upper + (lower - upper) * part;
        }
    for (int32_t y = 0; y < ROWS; y++) row_soften(&clouds[y * WIDTH]);
    for (int32_t k = 0; k < LINE_ROWS; k++) row_soften(long_cloud[k]);

    enum { REACH = 5 };
    for (int32_t y = 0; y < ROWS; y++)
        for (int32_t x = LEFT; x <= RIGHT; x++) {
            int32_t other = 0, count = 0;
            for (int32_t v = y < REACH ? 0 : y - REACH; v <= y + REACH && v < ROWS; v++)
                for (int32_t u = x - REACH; u <= x + REACH; u++) {
                    uint8_t color = picture[v * WIDTH + u];
                    if (is_sky[v * WIDTH + u] && (color == OTHER_BLUE || color == CLEAR)) count++, other += color == OTHER_BLUE;
                }
            blues[y * WIDTH + x] = count ? (float)other / (float)count : 0.5f;
        }
}

/* ---- the fight ------------------------------------------------------------------------------------------------------- */

/* A fight is about to begin. */
void night_begin(void) {
    night_stop();
    if (U8(g_arena) != ARENA_DANGER_ROOM || !particles_smooth() || !U32(U32(g_buttons) + 0x14)) return;
    memcpy(picture, mem + U32(U32(g_buttons) + 0x14), sizeof picture);          /* see frame_save */
    uint64_t sum = 14695981039346656037u;
    for (int32_t i = 0; i < SKY; i++) sum = (sum ^ picture[i]) * 1099511628211u;
    if (sum != KNOWN) return;
    picture_take_apart();
    there = true;
}

void night_stop(void) {
    there = false;
    clock_from = clock_to = clock_now = 0;
    memset(status, 0, sizeof status);
}

bool night_there(void) { return there; }

/* Around drawing what is at the top of the screen, which can have the colours of the sky. */
void night_status_begin(void) {
    if (there) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void night_status_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!there) return;
    for (uint32_t i = 0; i < SKY; i++) status[i] = frame[i] != before[i] ? frame[i] : 0;
}

/* The next frame of the fight goes to the screen, and `part` of the time planned for the last one has gone by. */
void night_time_goes_by(double part) {
    clock_from += (clock_to - clock_from) * part;
    clock_to = floor(clock_to) + 1;
}

/* ---- what is seen ------------------------------------------------------------------------------------------------------ */

/* A row of clouds that has moved so far, at a column. It is mirrored beyond the columns `first` and `last`. */
static float row_at(const float *row, int32_t x, double moved, int32_t first, int32_t last) {
    int32_t period = 2 * (last - first + 1);
    double place = fmod(x - first - moved, period);
    if (place < 0) place += period;
    int32_t a = (int32_t)place % period, b = (a + 1) % period;
    float part = (float)(place - floor(place));
    a = a < period / 2 ? a : period - 1 - a, b = b < period / 2 ? b : period - 1 - b;
    return row[first + a] + (row[first + b] - row[first + a]) * part;
}

/* The painted clouds that are seen at a pixel so many seconds after the start. */
static float drifted(int32_t x, int32_t y, double seconds) {
    enum { HIGH_ROWS = 8, MIDDLE_ROWS = 21 };           /* rows between which there are no clouds but the long one */
    float cloud = 0, k = (float)y - line_at((float)x) + LINE_ABOVE;
    if (y < HIGH_ROWS) cloud = row_at(&clouds[y * WIDTH], x, HIGH_SPEED * seconds, LEFT, RIGHT);
    else if (y < MIDDLE_ROWS) cloud = row_at(&clouds[y * WIDTH], x, LOW_SPEED * 1.3 * seconds, 101, 217);
    else cloud = row_at(&clouds[y * WIDTH], x, LOW_SPEED * seconds, 107, 207);
    if (k <= -1 || k >= LINE_ROWS) return cloud;
    int32_t row = (int32_t)floorf(k);
    float upper = row >= 0 ? row_at(long_cloud[row], x, LONG_SPEED * seconds, 101, 217) : 0;
    float lower = row + 1 < LINE_ROWS ? row_at(long_cloud[row + 1], x, LONG_SPEED * seconds, 101, 217) : 0;
    return cloud + upper + (lower - upper) * (k - (float)row);
}

static float colors[256][3];                            /* 0..255, as they are now */
static uint32_t sky[SKY];                               /* RGBA; 0 = the game's picture is right there */

/* Make the sky as it is at this moment. */
static void sky_make(void) {
    const float LONG = 40, THIN = 2.6f, WIDE = 60;
    clock_now = clock_from + (clock_to - clock_from) * glide_progress();
    double seconds = clock_now / FRAMES;
    for (int32_t i = 0; i < 256; i++) {
        uint8_t rgb[3];
        vga_palette_get(i, &rgb[0], &rgb[1], &rgb[2]);
        for (int32_t c = 0; c < 3; c++) colors[i][c] = rgb[c] * 255.0f / 63;
    }
    float drift = (float)fmod(1.3 * LONG_SPEED * seconds / LONG, 64), slow = (float)fmod(0.8 * LONG_SPEED * seconds / WIDE, 64), time = (float)fmod(seconds, 3200);
    for (int32_t i = 0; i < SKY; i++) {
        int32_t x = i % WIDTH, y = i / WIDTH;
        if (!is_sky[i]) continue;
        float cloud = drifted(x, y, seconds) * (1 + SWELL * (2 * vapor_noise((float)x / 40 - slow, (float)y / 7 + time * 0.05f) - 1));
        /* New ones, thinner towards the edge of the land. */
        float low = smooth((float)(ROWS - y) / 10), level = (float)y - LINE_SLOPE * (float)x + (float)y * 0.4f;
        float wisp = vapor_noise((float)x / LONG - drift, level / THIN + time * 0.04f) * 0.7f + vapor_noise((float)x / 11 - drift * LONG / 11, level / 1.5f + time * 0.06f) * 0.3f;
        float haze = vapor_noise((float)x / WIDE - slow, level / 9 + time * 0.03f + 20);
        cloud += low * (WISPS * smooth((wisp - 0.58f) / 0.3f) + HAZE * smooth((haze - 0.42f) / 0.4f));
        float shade = fminf(fmaxf(cloud, DARKEST - CLEAR), BRIGHTEST - CLEAR - 0.01f) + CLEAR;
        int32_t k = (int32_t)shade;
        float part = shade - (float)k, solid = fminf(fabsf(cloud) / 2, 1);
        uint32_t color = 0xFF000000u;
        for (int32_t c = 0; c < 3; c++) {
            float clear = colors[CLEAR][c] + (colors[OTHER_BLUE][c] - colors[CLEAR][c]) * blues[i];
            float in_cloud = colors[k][c] + (colors[k + 1][c] - colors[k][c]) * part;
            color |= (uint32_t)(clear + (in_cloud - clear) * solid + 0.5f) << 8 * c;
        }
        sky[i] = color;
    }
}

/* Put it into the window, where the frame's corner is at (left, top) in steps of 1/N. `covered` says where something else is, or is 0. */
static void sky_put(uint32_t *window, int32_t left, int32_t top, const uint8_t *covered, int32_t *first, int32_t *last) {
    for (int32_t v = 0; v < ROWS * N; v++) {
        int32_t sy = v + top;
        if (sy < 0 || sy >= HEIGHT * N) continue;
        bool any = false;
        for (int32_t u = LEFT * N; u < (RIGHT + 1) * N; u++) {
            int32_t i = v / N * WIDTH + u / N, sx = u + left;
            if (!is_sky[i] || sx < 0 || sx >= WIDTH * N || (covered && covered[i])) continue;
            window[sy * WIDTH * N + sx] = sky[i];
            glow_layer[sy * WIDTH * N + sx] = 0;
            any = true;
        }
        if (any && sy < *first) *first = sy;
        if (any && sy >= *last) *last = sy + 1;
    }
}

/* Draw it as it is at this moment into the window. `menu` says where another picture is over the fight. */
void night_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    static uint8_t covered[SKY];
    if (!there) return;
    sky_make();
    for (int32_t i = 0; i < SKY; i++) covered[i] = menu[i] || status[i] || frame[i] != picture[i];
    sky_put(window, left, top, covered, first, last);
}

/* The same into a picture that is put together from its parts (glide.c), of which only the background is there yet. */
void night_scene_draw(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    if (!there) return;
    sky_make();
    sky_put(window, left, top, 0, &first, &last);
}
