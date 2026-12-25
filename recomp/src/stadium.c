/* What moves in the Stadium around the robots: the lamps (lamps.c) and the clouds above the roof. Not part of the original, where
 * both are painted on the arena's picture.
 *
 * It is drawn over the game's frame whenever the picture goes to the window, as the wind in the Desert is (wind.c), at the pace of the
 * fight, and only where the frame shows the arena's own picture. The fight doesn't know of it: nothing in it may read what is here.
 *
 * The sky. The roof is a net, and the sky above it has the colours 224 to 229, from dark to bright. A pixel is taken apart into the
 * clouds, which are the bright streaks, and the rest, which stays: the net, and what it does to the pixels around it. The streaks drift, and
 * beyond the edges of the picture they are mirrored, so that they never end; fainter ones that change on the way pass between them.
 *
 * When lamps go out, the light they give is missing on the walls, the stands and the robots (stadium_dim), but not in the sky. */
#include <math.h>

#include "elements.h"
#include "glow.h"
#include "guest.h"
#include "icepit.h"
#include "particles.h"
#include "runtime.h"
#include "shadows.h"
#include "shared.h"
#include "stadium.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { ROWS = 66 };                                     /* all that moves is above that */
enum { SKY_ROWS = 30, SKY_FIRST = 224, SKY_LAST = 229, STREAK = 3 /* a shade from which on it is a cloud */ };

/* How it looks. Lengths are in the game's pixels, times in seconds. */
#define CLOUDS_SPEED 3.2
#define SLOPE 0.085f                                    /* of the streaks: down to the right */
#define SWELL 0.5f                                      /* how much a cloud can get stronger or weaker */
#define WISPS 1.9f                                      /* shades */
#define HAZE 0.9f
#define DIM 0.42f                                       /* how much darker it gets where all the light is missing */

static bool there;
static bool known;                                      /* `layer` is there */
static double clock_from, clock_to, clock_now, moved_at;        /* frames, as in rain.c */
static uint8_t picture[ALL];                            /* the arena without anything in it */
static uint8_t before[ALL], status[ALL];                /* the bars, names and points at the top; 0 = nothing of them */
static float streaks[SKY_ROWS * WIDTH], rest[SKY_ROWS * WIDTH];         /* in shades; what a cloud there adds, and the sky without it */

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

/* Random numbers of its own: the game's decide the fight. */
static uint64_t random_state;
double stadium_between(double from, double to) {
    random_state ^= random_state << 13, random_state ^= random_state >> 7, random_state ^= random_state << 17;
    return from + (to - from) * ((double)(random_state >> 11) / 9007199254740992.0);
}

/* ---- the fight ------------------------------------------------------------------------------------------------------- */

static bool is_sky(int32_t x, int32_t y) {
    uint8_t color = y >= 0 && y < SKY_ROWS && x >= 0 && x < WIDTH ? picture[y * WIDTH + x] : 0;
    return color >= SKY_FIRST && color <= SKY_LAST;
}

static void sky_read(void) {
    const float CLEAR = 1.3f;                           /* the shade of the sky between the wires */
    static float found[SKY_ROWS * WIDTH];
    for (int32_t y = 0; y < SKY_ROWS; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            float shade = (float)(picture[y * WIDTH + x] - SKY_FIRST), sum = 0;
            bool streak = is_sky(x, y) && shade >= STREAK;
            rest[y * WIDTH + x] = streak ? CLEAR : shade;
            int32_t count = 0;                          /* behind a wire it is as bright as on both sides of it */
            for (int32_t k = -2; k <= 2 && !streak; k++)
                if (is_sky(x + k, y) && picture[y * WIDTH + x + k] >= SKY_FIRST + STREAK) sum += (float)(picture[y * WIDTH + x + k] - SKY_FIRST), count++;
            found[y * WIDTH + x] = streak ? shade - CLEAR : count >= 2 ? sum / (float)count - CLEAR : 0;
        }
    for (int32_t y = 0; y < SKY_ROWS; y++)              /* softer at their ends */
        for (int32_t x = 0; x < WIDTH; x++) {
            float sum = 0;
            for (int32_t k = -2; k <= 2; k++) sum += found[y * WIDTH + (x + k < 0 ? 0 : x + k >= WIDTH ? WIDTH - 1 : x + k)] * (k ? 1 : 2);
            streaks[y * WIDTH + x] = sum / 6;
        }
}

/* A fight is about to begin. */
void stadium_begin(void) {
    stadium_stop();
    if (U8(g_arena) != ARENA_STADIUM || !particles_smooth() || !U32(U32(g_buttons) + 0x14)) return;
    if (!random_state) random_state = now_ns() * 0x9E3779B97F4A7C15u | 1;
    memcpy(picture, mem + U32(U32(g_buttons) + 0x14), sizeof picture);          /* see frame_save */
    sky_read();
    lamps_begin(picture);
    shadows_begin();
    there = true;
}

void stadium_stop(void) {
    there = known = false;
    clock_from = clock_to = clock_now = moved_at = 0;
    memset(status, 0, sizeof status);
    shadows_stop();
}

bool stadium_there(void) { return there; }

/* A robot has hit the wall at `x`; a `strength` of 1 is as hard as it gets. */
void stadium_slam(int32_t x, float strength) {
    enum { PAUSED = 2, SAME = 10 /* frames */ };
    static double last_at;
    static float last;
    if (!there || U8(g_replay_flags) & PAUSED) return;
    strength = strength > 1 ? 1 : strength;
    if (clock_to >= last_at && clock_to - last_at < SAME && strength <= last) return;       /* it only scrapes along the wall */
    last_at = clock_to, last = strength;
    lamps_slam(x < WIDTH / 2, strength);
}

/* Around drawing what is at the top of the screen, which can have the colours of the arena. */
void stadium_status_begin(void) {
    if (there) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void stadium_status_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!there) return;
    for (uint32_t i = 0; i < ALL; i++) status[i] = frame[i] != before[i] ? frame[i] : 0;
}

/* The next frame of the fight goes to the screen, and `part` of the time planned for the last one has gone by. */
void stadium_time_goes_by(double part) {
    clock_from += (clock_to - clock_from) * part;
    clock_to = floor(clock_to) + 1;
}

/* ---- what is seen ------------------------------------------------------------------------------------------------------ */

static struct rgb colors[256];                          /* as they are now */
static uint32_t layer[ROWS * N * WIDTH * N];            /* RGBA; 0 = the game's picture is right there */
static uint8_t layer_glow[ROWS * N * WIDTH * N];
static bool filled[ROWS * WIDTH];                       /* the pixels of which it has any part */

struct rgb stadium_color(uint8_t color) { return colors[color]; }

void stadium_put(int32_t u, int32_t v, struct rgb c, uint8_t glow) {
    if (u < 0 || v < 0 || u >= WIDTH * N || v >= ROWS * N) return;
    layer[v * WIDTH * N + u] = (uint32_t)(c.r + 0.5f) | (uint32_t)(c.g + 0.5f) << 8 | (uint32_t)(c.b + 0.5f) << 16 | 0xFF000000u;
    layer_glow[v * WIDTH * N + u] = glow;
    filled[v / N * WIDTH + u / N] = true;
}

static void sky_draw(double seconds) {
    enum { PERIOD = 2 * WIDTH };
    const float LONG = 44, THIN = 3.2f, WIDE = 75;
    const uint8_t *shines = glow_of_background();
    double moved = fmod(CLOUDS_SPEED * seconds, PERIOD);
    float drift = (float)fmod(1.35 * CLOUDS_SPEED * seconds / LONG, 64), slow = (float)fmod(0.8 * CLOUDS_SPEED * seconds / WIDE, 64), time = (float)fmod(seconds, 3200);
    for (int32_t y = 0; y < SKY_ROWS; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            if (!is_sky(x, y)) continue;
            /* The painted streaks stay in their rows, or they would leave the picture. */
            double place = (double)x - moved + PERIOD;
            int32_t whole = (int32_t)place, a = whole % PERIOD, b = (whole + 1) % PERIOD;
            float part = (float)(place - whole);
            const float *row = &streaks[y * WIDTH];
            float cloud = row[a < WIDTH ? a : PERIOD - 1 - a] * (1 - part) + row[b < WIDTH ? b : PERIOD - 1 - b] * part;
            cloud *= 1 + SWELL * (2 * vapor_noise((float)x / 50 - slow, (float)y / 8 + time * 0.04f) - 1);
            float level = (float)y - SLOPE * (float)x + 60;
            float wisp = vapor_noise((float)x / LONG - drift, level / THIN + time * 0.03f) * 0.7f + vapor_noise((float)x / 13 - drift * LONG / 13, level / 1.7f + time * 0.05f) * 0.3f;
            float haze = vapor_noise((float)x / WIDE - slow, level / 11 + time * 0.02f);
            cloud += WISPS * smooth((wisp - 0.56f) / 0.28f) + HAZE * smooth((haze - 0.45f) / 0.4f);
            float shade = rest[i] + cloud * (rest[i] < 1 ? 0.45f : 1);          /* less of it is seen where a wire is */
            shade = shade > SKY_LAST - SKY_FIRST ? SKY_LAST - SKY_FIRST : shade;
            int32_t k = (int32_t)shade;
            struct rgb from = colors[SKY_FIRST + k], to = colors[SKY_FIRST + k + 1];
            part = shade - (float)k;
            struct rgb c = {from.r + (to.r - from.r) * part, from.g + (to.g - from.g) * part, from.b + (to.b - from.b) * part};
            uint8_t glow = y < GLOW_FROM ? 0 : shines[SKY_FIRST + k];
            for (int32_t s = 0; s < N * N; s++) stadium_put(x * N + s % N, y * N + s / N, c, glow);
        }
}

/* Move everything to this moment and make the picture of it. The clouds are slow, so without anything faster it stays for some frames. */
static void layer_make(void) {
    const double STAYS = 1.9;                           /* frames */
    static double drawn_at;
    static struct rgb last[256];
    enum { MOST = 4 };                                  /* frames at once: more only when something has held up the window */
    clock_now = clock_from + (clock_to - clock_from) * glide_progress();
    double frames = clock_now - moved_at;
    moved_at = clock_now;
    frames = frames < 0 ? 0 : frames > MOST ? MOST : frames;
    bool moving = lamps_moving();
    if (frames > 0) lamps_move((float)frames), bulbs_move((float)(frames / STADIUM_FRAMES));
    for (int32_t i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        colors[i] = (struct rgb){r * 255.0f / 63, g * 255.0f / 63, b * 255.0f / 63};
    }
    if (known && !moving && fabs(clock_now - drawn_at) < STAYS && !memcmp(last, colors, sizeof last)) return;
    known = true;
    drawn_at = clock_now;
    memcpy(last, colors, sizeof last);
    memset(layer, 0, sizeof layer);
    memset(filled, 0, sizeof filled);
    sky_draw(clock_now / STADIUM_FRAMES);
    lamps_draw(picture);
}

/* Put it into the window, where the frame's corner is at (left, top) in steps of 1/N. `covered` says where something else is, or is 0. */
static void layer_put(uint32_t *window, int32_t left, int32_t top, const uint8_t *covered, int32_t *first, int32_t *last) {
    for (int32_t y = 0; y < ROWS; y++) {
        int32_t columns[WIDTH], count = 0;
        for (int32_t x = 0; x < WIDTH; x++)
            if (filled[y * WIDTH + x] && !(covered && covered[y * WIDTH + x])) columns[count++] = x;
        for (int32_t v = y * N; v < (y + 1) * N && count; v++) {
            int32_t sy = v + top;
            if (sy < 0 || sy >= HEIGHT * N) continue;
            uint32_t *line = window + sy * WIDTH * N;
            for (int32_t k = 0; k < count; k++)
                for (int32_t u = columns[k] * N; u < (columns[k] + 1) * N; u++) {
                    uint32_t color = layer[v * WIDTH * N + u];
                    if (!color || u + left < 0 || u + left >= WIDTH * N) continue;
                    line[u + left] = color;
                    glow_layer[sy * WIDTH * N + u + left] = layer_glow[v * WIDTH * N + u];
                }
            if (sy < *first) *first = sy;
            if (sy >= *last) *last = sy + 1;
        }
    }
}

/* Draw it as it is at this moment into the window. `menu` says where another picture is over the fight. */
void stadium_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    const gptr darker = 0x8C37B;                        /* REMAP_SHADOW in sprite.c */
    static uint8_t covered[ALL];
    if (!there) return;
    layer_make();
    for (int32_t i = 0; i < ALL; i++) covered[i] = menu[i] || status[i] || (frame[i] != picture[i] && frame[i] != U8(darker + picture[i]));
    layer_put(window, left, top, covered, first, last);
    bulbs_draw(window, left, top, covered, first, last);
}

/* The same into a picture that is put together from its parts (glide.c), of which only the background is there yet. */
void stadium_scene_draw(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    if (!there) return;
    layer_make();
    layer_put(window, left, top, 0, &first, &last);
}

/* And what is in front of the walls, once these are there with their reflections. */
void stadium_scene_front_draw(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    if (there) bulbs_draw(window, left, top, status, &first, &last);
}

/* The light that is missing while lamps are out, once the robots are there: less on the side of the other rack. `menu` is as above, or 0. */
void stadium_dim(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!there) return;
    float missing[2] = {lamps_missing(true), lamps_missing(false)};
    if (missing[0] + missing[1] <= 0) return;
    uint32_t rests[WIDTH];
    for (int32_t x = 0; x < WIDTH; x++) {
        float right = 0.2f + 0.6f * smooth((float)x / WIDTH);
        rests[x] = (uint32_t)(256 * (1 - DIM * (missing[0] * (1 - right) + missing[1] * right)));
    }
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t v = y * N + top; v < (y + 1) * N + top; v++) {
            if (v < 0 || v >= HEIGHT * N) continue;
            uint32_t *line = window + v * WIDTH * N;
            for (int32_t x = 0; x < WIDTH; x++) {
                uint32_t rest_of = rests[x];
                if (status[y * WIDTH + x] || is_sky(x, y) || (menu && menu[y * WIDTH + x])) continue;
                for (int32_t u = x * N + left; u < (x + 1) * N + left; u++) {
                    if (u < 0 || u >= WIDTH * N) continue;
                    uint32_t t = line[u], opacity = 256 - ((256 - (t >> 24) - (t >> 31)) * rest_of >> 8);
                    line[u] = ((t & 0xFF00FF) * rest_of >> 8 & 0xFF00FF) | ((t & 0xFF00) * rest_of >> 8 & 0xFF00) | (opacity > 255 ? 255 : opacity) << 24;
                }
            }
            if (v < *first) *first = v;
            if (v >= *last) *last = v + 1;
        }
}
