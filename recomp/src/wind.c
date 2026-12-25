/* Wind in the Desert: sand that creeps over the ground and blows off the dunes, and sometimes a sandstorm far behind the robots.
 * Not part of the original.
 *
 * It is drawn over the game's frame whenever the picture goes to the window, like the rain (rain.c), and at the pace of the fight. All of
 * it but some grains is behind the robots, and behind everything else that isn't the arena's own picture. The fight doesn't know of it:
 * nothing in it may read what is here.
 *
 * The wind. There is always a breeze. Gusts come at random; each one runs through the picture from the side that the wind comes from.
 * Between two of them the wind can turn around.
 *
 * What is seen of it is worked out for each pixel of the arena's picture (field_make): sheets of sand that creep over the ground, as flat
 * as it is, what blows off the dunes at the horizon, and the storm. Single grains are drawn on top of that, much finer.
 *
 * The storm is a wall of dust behind the dunes that comes in from the side, as high as half the sky, and lies there for a while. Dust is
 * also in the air before it: it hides the dunes far away, and nothing where the robots are.
 *
 * The clouds drift, too (clouds.c). They are drawn over those of the picture, below all of this.
 *
 * The colours are those of the sand, from the palette, so that they get dark in the evening and flash along with everything. */
#include <math.h>
#include <stdlib.h>

#include "clouds.h"
#include "elements.h"
#include "glow.h"
#include "guest.h"
#include "icepit.h"
#include "particles.h"
#include "runtime.h"
#include "shared.h"
#include "wind.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { SAND_FIRST = 97, SAND_LAST = 127, SKY_FIRST = 128, SKY_LAST = 159 };     /* the colours of the arena's picture, from dark to bright */
enum { ROBOT_COLORS = 96 };                             /* nothing else has these */
enum { SUN_X = 165, SUN_Y = 92 };

/* How it looks. Lengths are in the game's pixels, times in seconds. */
#define FRAMES 48.0                                     /* of a fight, in a second */
#define BREEZE 0.16f                                    /* how strong the wind is without a gust; the strongest gusts are 1 */
#define GUST_WAITS_LEAST 3.0
#define GUST_WAITS_MOST 13.0
#define TURNS_AROUND 0.2                                /* how often it does that between two gusts */
#define SHEETS 0.5f                                     /* how much the sand on the ground hides at most */
#define STORM_IN 0.45                                   /* so many of the fights have one */
#define STORM_WAITS_LEAST 8.0
#define STORM_WAITS_MOST 35.0
#define STORM_STAYS_LEAST 14.0
#define STORM_STAYS_MOST 28.0
#define STORM_GOES 11.0
#define STORM_SPEED 0.5                                 /* pixels in a frame: it is far away, and huge */
#define STORM_HAZE 0.6f                                 /* how much of the farthest dunes it hides */

static bool there;
static double clock_from, clock_to, clock_now, moved_at;        /* frames, as in rain.c */

static uint8_t picture[ALL];                            /* the arena without anything in it */
static uint8_t drawn_behind[ALL], behind[ALL];          /* the same with the marks in the sand: in the frame being drawn, and on the screen */
static uint8_t before[ALL], status[ALL];                /* the bars, names and points at the top; 0 = nothing of them */
static float grainy[ALL];                               /* in shades: as uneven as the pixels of the arena's picture */
static uint8_t skyline[WIDTH];                          /* the first row of the sand */

/* The rows of the ground, in the room that particles.c describes: how large things look there, and how far away it is, in lengths that
   are never less than some rows, or what is drawn there would flicker. */
static struct { float near, away; } rows[HEIGHT];

static uint64_t random_state;                           /* of its own: the game's random numbers decide the fight */
static double random_part(void) {
    random_state ^= random_state << 13, random_state ^= random_state >> 7, random_state ^= random_state << 17;
    return (double)(random_state >> 11) / 9007199254740992.0;
}
static double between(double from, double to) { return from + (to - from) * random_part(); }

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

/* ---- the wind ------------------------------------------------------------------------------------------------------- */

static struct { double starts, rises, stays, falls; float strength; } gust;     /* frames */
static struct { bool comes; double starts, stays; int32_t way; } storm;
static int32_t clouds_way;                              /* theirs stays the same: they are high up */
static int32_t way;                                     /* 1 = to the right, -1 = to the left */
static float turned;                                    /* the same, but it takes a while to turn around */
static double drift;                                    /* how far the sand has been blown to the right, where the robots are */
static float strength[WIDTH];                           /* at this moment */

#define GUST_SPEED 4.0                                  /* pixels in a frame */

static double gust_ends(void) { return gust.starts + gust.rises + gust.stays + gust.falls; }

static void gust_plan(double from) {
    gust.starts = from + between(GUST_WAITS_LEAST, GUST_WAITS_MOST) * FRAMES;
    gust.rises = between(0.5, 1.5) * FRAMES;
    gust.stays = between(0.6, 4) * FRAMES;
    gust.falls = between(1.2, 3) * FRAMES;
    gust.strength = (float)between(0.35, 0.9);
}

static void storm_plan(double from) {
    storm.starts = from + between(STORM_WAITS_LEAST, STORM_WAITS_MOST) * FRAMES;
    storm.stays = between(STORM_STAYS_LEAST, STORM_STAYS_MOST) * FRAMES;
}

/* How far its front has come, from the side of the wind, and how much of it is left, 0..1. */
enum { STORM_DEEP = 150 /* pixels, until all of it is there */ };
static double storm_front(void) { return (clock_now - storm.starts) * STORM_SPEED; }
static double storm_leaves(void) { return storm.starts + (WIDTH + STORM_DEEP) / STORM_SPEED + storm.stays; }
static float storm_left(void) {
    if (!storm.comes || clock_now < storm.starts) return 0;
    return 1 - smooth((float)((clock_now - storm_leaves()) / (STORM_GOES * FRAMES)));
}
/* How much dust there is in the air before it, 0..1. */
static float storm_dust(void) { return smooth((float)(storm_front() / WIDTH)) * storm_left(); }

static void wind_move(double frames) {
    if (storm.comes && clock_now > storm_leaves() + STORM_GOES * FRAMES) storm_plan(clock_now);
    if (clock_now < storm.starts) storm.way = way;
    if (clock_now > gust_ends() + WIDTH / GUST_SPEED) {
        gust_plan(clock_now);
        if (storm_left() <= 0 && random_part() < TURNS_AROUND) way = -way;
    }
    turned += (float)((way - turned) * (1 - exp(-frames / (1.5 * FRAMES))));

    float dust = storm_dust(), sum = 0, time = (float)(clock_now / FRAMES);
    for (int32_t x = 0; x < WIDTH; x++) {
        double t = clock_now - gust.starts - (way > 0 ? x : WIDTH - x) / GUST_SPEED;
        float blows = smooth((float)(t / gust.rises)) * (1 - smooth((float)((t - gust.rises - gust.stays) / gust.falls)));
        float uneven = 0.7f + 0.6f * vapor_noise((float)x / 70 - (float)fmod(drift / 90, 64), time * 0.35f);
        strength[x] = (BREEZE + gust.strength * blows + 0.35f * dust) * uneven;
        sum += strength[x];
    }
    drift += turned * (0.35 + 3.4 * sum / WIDTH) * frames;
}

/* ---- grains --------------------------------------------------------------------------------------------------------- */

enum { GRAINS = 1500, SPRAY = 2600, CRESTS = 6000 };

/* They hop along on the ground, in front of the robots or behind them. The stronger the wind, the more of them do. */
static struct grain { float x, row, size, high, part, fast, needs; } grains[GRAINS];
/* What blows off the crests of the dunes. */
static struct spray { float x, y, speed_x, speed_y, age, lasts, opacity, size; } spray[SPRAY];
static struct { int16_t x, y; } crests[CRESTS];
static int32_t crest_count;

enum { ROBOTS_AT = 190, HORIZON = 97 };

static void grain_start(struct grain *g, bool anywhere) {
    g->row = (float)(random_part() < 0.18 ? between(195, 214) : between(140, 189));
    g->size = (g->row - HORIZON) / (ROBOTS_AT - HORIZON);
    g->x = (float)(anywhere ? between(0, WIDTH) : turned > 0 ? between(-20, 0) : between(WIDTH, WIDTH + 20));
    g->high = (float)(between(0.5, 3) * between(1, 4)) * g->size;
    g->part = (float)random_part();
    g->fast = (float)between(0.7, 1.5);
    g->needs = (float)between(0.12, 0.95);
}

static void grain_move(struct grain *g, float wind, float frames) {
    g->x += wind * g->fast * g->size * frames;
    g->part += frames / (9 + 5 * sqrtf(g->high));
    if (g->part >= 1) g->part = 0, g->high = (float)(between(0.5, 3) * between(1, 4)) * g->size;
    if (g->x < -25 || g->x > WIDTH + 25) grain_start(g, false);
}

static float strength_at(float x) { return strength[x < 0 ? 0 : x >= WIDTH ? WIDTH - 1 : (int32_t)x]; }

static void spray_start(struct spray *s) {
    int32_t i = (int32_t)(random_part() * crest_count);
    float near = rows[crests[i].y].near, wind = strength_at(crests[i].x);
    s->x = crests[i].x + (float)random_part(), s->y = crests[i].y + (float)random_part();
    s->speed_x = turned * (0.4f + 2.6f * wind) * (0.18f + near) * (float)between(0.6, 1.3);
    s->speed_y = -(float)between(0, 0.09) * (0.4f + wind);
    s->age = 0;
    s->lasts = (float)between(18, 70);
    s->opacity = smooth((wind - (float)between(0, 0.5)) / 0.5f) * (float)between(0.3, 0.8);
    s->size = near;
}

static void spray_move(struct spray *s, float frames) {
    s->age += frames;
    s->x += s->speed_x * frames, s->y += s->speed_y * frames;
    s->speed_y += 0.0022f * frames;
    if (s->age >= s->lasts) spray_start(s);
}

static void move_all(void) {
    enum { MOST = 4 };                                  /* frames at once: more only when something has held up the window */
    double frames = clock_now - moved_at;
    moved_at = clock_now;
    if (frames <= 0) return;
    if (frames > MOST) frames = MOST;
    double from = drift;
    wind_move(frames);
    float wind = (float)((drift - from) / frames);
    for (int32_t i = 0; i < GRAINS; i++) grain_move(&grains[i], wind, (float)frames);
    for (int32_t i = 0; i < SPRAY && crest_count; i++) spray_move(&spray[i], (float)frames);
}

/* ---- the fight ------------------------------------------------------------------------------------------------------ */

static bool is_sand(uint8_t color) { return color >= SAND_FIRST && color <= SAND_LAST; }
static bool is_sky(uint8_t color) { return color >= SKY_FIRST && color <= SKY_LAST; }

static void picture_read(void) {
    enum { FLAT_FROM = 144, STEEP = 5 /* shades */ };
    memcpy(picture, mem + U32(U32(g_buttons) + 0x14), sizeof picture);      /* see frame_save */
    for (int32_t x = 0; x < WIDTH; x++) {
        int32_t y = 0;
        while (y < HEIGHT - 1 && !is_sand(picture[y * WIDTH + x])) y++;
        skyline[x] = (uint8_t)y;
    }
    /* A crest is bright, as the sun is behind it, and what is below it is dark. */
    crest_count = 0;
    for (int32_t y = 0; y < FLAT_FROM; y++)
        for (int32_t x = 0; x < WIDTH && crest_count < CRESTS; x++) {
            const uint8_t *p = &picture[y * WIDTH + x];
            bool top = y == skyline[x], crest = is_sand(p[0]) && is_sand(p[2 * WIDTH]) && p[0] - p[2 * WIDTH] >= STEEP && p[0] >= p[-WIDTH];
            for (int32_t k = 0; k < (top ? 3 : crest) && crest_count < CRESTS; k++) crests[crest_count].x = (int16_t)x, crests[crest_count++].y = (int16_t)y;
        }
    const float DISTANCE = 290, LEAST = 13 /* the length of the noise in depth */, ROWS = 2.4f;
    float away = 0;
    for (int32_t y = HEIGHT - 1; y >= 0; y--) {
        float row = (float)(y - HORIZON), near = row / (ROBOTS_AT - HORIZON);
        rows[y].near = near < 0.07f ? 0.07f : near;
        float step = DISTANCE / rows[y].near / rows[y].near / (ROBOTS_AT - HORIZON);
        away += step / fmaxf(LEAST, ROWS * step);
        rows[y].away = away;
    }
}

/* A fight is about to begin. */
void wind_begin(void) {
    wind_stop();
    if (U8(g_arena) != ARENA_DESERT || !particles_smooth() || !U32(U32(g_buttons) + 0x14)) return;
    const char *always = getenv("OMF_SANDSTORM");
    if (!random_state) random_state = now_ns() * 0x9E3779B97F4A7C15u | 1;
    picture_read();
    memcpy(behind, picture, sizeof behind);
    memcpy(drawn_behind, picture, sizeof drawn_behind);
    way = random_part() < 0.5 ? 1 : -1;
    turned = (float)way;
    clouds_way = way;
    clouds_begin(picture, skyline);
    drift = 0;
    gust_plan(0);
    gust.starts *= random_part();                       /* the first one can come at once */
    storm.comes = random_part() < STORM_IN;
    storm_plan(0);
    if (always) storm.comes = atoi(always), storm.starts = 2 * FRAMES;
    wind_move(1);
    for (int32_t i = 0; i < GRAINS; i++) grain_start(&grains[i], true);
    for (int32_t i = 0; i < SPRAY && crest_count; i++) spray_start(&spray[i]), spray[i].age = (float)random_part() * spray[i].lasts;
    for (int32_t i = 0; i < ALL; i++) grainy[i] = (float)between(-1.3, 1.3);
    there = true;
}

void wind_stop(void) {
    there = false;
    clock_from = clock_to = clock_now = moved_at = 0;
    memset(status, 0, sizeof status);
}

bool wind_blows(void) { return there; }

/* How strong it is on the ground in a column of the screen, usually 0..1, and where it blows to: -1 = to the left .. 1 = to the right. */
float wind_on_ground(int32_t x) { return there ? strength[x < 0 ? 0 : x >= WIDTH ? WIDTH - 1 : x] : 0; }
float wind_direction(void) { return turned; }

/* Around drawing what is at the top of the screen: a pilot's face can have colours of the sky. */
void wind_status_begin(void) {
    if (there) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void wind_status_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!there) return;
    for (uint32_t i = 0; i < ALL; i++) status[i] = frame[i] != before[i] ? frame[i] : 0;
}

/* The background is in the frame buffer, and the drawings come now. */
void wind_frame_begin(void) {
    if (there) memcpy(drawn_behind, mem + U32(g_frame_buffer), sizeof drawn_behind);
}
void wind_frame_shown(void) {
    if (there) memcpy(behind, drawn_behind, sizeof behind);
}

/* The next frame of the fight goes to the screen, and `part` of the time planned for the last one has gone by. */
void wind_time_goes_by(double part) {
    clock_from += (clock_to - clock_from) * part;
    clock_to = floor(clock_to) + 1;
}

/* ---- what is seen for each pixel -------------------------------------------------------------------------------------- */

struct light { float r, g, b; };
static struct light sand[SAND_LAST - SAND_FIRST + 2], sky[SKY_LAST - SKY_FIRST + 2];     /* 0..255, as they are now */
static uint32_t field[ALL];                             /* RGBA, multiplied by the opacity */
static struct dust { float r, g, b, opacity; } sky_dust[ALL];    /* what of that is dust in front of the sky */
static float sky_shades[ALL];                           /* and the sky behind it */
static uint8_t sky_glow[ALL];                           /* how strongly the sky shines there */

/* Put dust of a shade of the sand in front of what is there. */
static void dust_add(struct dust *d, float shade, float opacity) {
    if (opacity <= 0) return;
    if (opacity > 1) opacity = 1;
    shade -= SAND_FIRST;
    shade = shade < 0 ? 0 : shade > SAND_LAST - SAND_FIRST ? SAND_LAST - SAND_FIRST : shade;
    int32_t i = (int32_t)shade;
    float part = shade - (float)i, rest = 1 - opacity;
    const struct light *a = &sand[i], *b = &sand[i + 1];
    d->r = d->r * rest + (a->r + (b->r - a->r) * part) * opacity;
    d->g = d->g * rest + (a->g + (b->g - a->g) * part) * opacity;
    d->b = d->b * rest + (a->b + (b->b - a->b) * part) * opacity;
    d->opacity = d->opacity * rest + opacity;
}

/* How far the drift has moved noise of this length. It repeats after 64 of them, so the number can stay small. */
static float moved_by(double length) { return (float)fmod(drift / length, 64); }

static float billows(float x, float y) {
    return 0.64f * vapor_noise(x, y) + 0.27f * vapor_noise(x * 2.1f + 7, y * 2.1f + 3) + 0.09f * vapor_noise(x * 4.3f + 1, y * 4.3f + 9);
}

/* One of the two walls of the storm: the one behind is higher, and fainter. `high` is the height above the dunes. */
static void storm_wall(struct dust *d, int32_t i, int32_t k, float along, float high, float top, float there_part, float sun) {
    static const struct { float size, moves, rolls, hides; } walls[2] = {{25, 0.8f, 0.007f, 0.78f}, {17, 1.25f, 0.011f, 0.9f}};
    const float ROUGH = 34, EDGE = 11, DEPTH = 25;       /* shades */
    float now = (float)(clock_now - storm.starts), size = walls[k].size;
    float x = (along - (float)STORM_SPEED * walls[k].moves * now) / size + 500, y = 40 + (float)k * 31 + high / size - now * walls[k].rolls;
    if (high > top + 0.5f * ROUGH) return;
    float here = billows(x, y), dense = smooth((top - high + (here - 0.5f) * ROUGH * there_part) / EDGE);
    if (dense <= 0) return;
    /* The light comes from the sun, which is behind it, and from the sky above. */
    float above = billows(x, y + 0.42f), shade = (k ? 99.0f : 102.0f) + DEPTH * (here - above) + 5 * smooth(high / (top + 1)) + 10 * sun + grainy[i];
    dust_add(d, shade, walls[k].hides * dense * smooth(there_part * 3));
}

/* The colours from `first` to `last`, and the last one again. */
static void colors_read(struct light *colors, int32_t first, int32_t last) {
    for (int32_t i = first; i <= last + 1; i++) {
        uint8_t r, g, b;
        vga_palette_get(i > last ? last : i, &r, &g, &b);
        colors[i - first] = (struct light){r * 255.0f / 63, g * 255.0f / 63, b * 255.0f / 63};
    }
}

/* Put the sky, of this shade, behind the dust. */
static void sky_add(struct dust *d, float shade) {
    shade = shade < SKY_FIRST ? SKY_FIRST : shade > SKY_LAST ? SKY_LAST : shade;
    int32_t i = (int32_t)shade - SKY_FIRST;
    float part = shade - floorf(shade), rest = 1 - d->opacity;
    const struct light *a = &sky[i], *b = &sky[i + 1];
    d->r += (a->r + (b->r - a->r) * part) * rest;
    d->g += (a->g + (b->g - a->g) * part) * rest;
    d->b += (a->b + (b->b - a->b) * part) * rest;
    d->opacity = 1;
}

static uint32_t packed(const struct dust *d) {
    return (uint32_t)(d->r + 0.5f) | (uint32_t)(d->g + 0.5f) << 8 | (uint32_t)(d->b + 0.5f) << 16 | (uint32_t)(d->opacity * 255 + 0.5f) << 24;
}

/* Something see-through, such as a force field or a shadow, makes the arena's pixel `i` have this colour. What has to be drawn over
   it then? The sky behind it moves, so that is as much brighter or darker as the arena's own would be. */
static uint32_t field_lit(int32_t i, uint8_t color) {
    if (!is_sky(color) || color == behind[i]) return field[i];
    struct dust d = sky_dust[i];
    sky_add(&d, sky_shades[i] + (float)(color - behind[i]));
    return packed(&d);
}

/* Whether what has this colour there is the arena, or something see-through in front of it. */
static bool is_arena(int32_t i, uint8_t color) {
    return color == behind[i] || (is_sand(color) && is_sand(behind[i])) || (is_sky(color) && is_sky(behind[i]) && i < WIDTH * CLOUD_ROWS);
}

static void field_make(void) {
    static float tops[2][WIDTH], parts[2][WIDTH], lee[WIDTH];
    enum { SPRAY_HIGH = 15 };
    float dust = storm_dust(), left = storm_left(), front = (float)storm_front(), now = (float)(clock_now - storm.starts), time = (float)(clock_now / FRAMES);
    bool walls = left > 0;
    colors_read(sand, SAND_FIRST, SAND_LAST);
    colors_read(sky, SKY_FIRST, SKY_LAST);
    const float *clouds = clouds_at(clock_now / FRAMES, clouds_way);
    const uint8_t *shines = glow_of_background();
    for (int32_t x = 0; x < WIDTH; x++) {
        float along = (float)(storm.way > 0 ? x : WIDTH - x);
        for (int32_t k = 0; k < 2 && walls; k++) {
            float part = smooth((front - along - (float)k * 45) / (STORM_DEEP - 45)) * left;
            parts[k][x] = part;
            tops[k][x] = (k ? 34.0f : 58.0f) * part * (0.76f + 0.45f * vapor_noise((along - (float)STORM_SPEED * now) / 62 + 90, now * 0.004f + (float)k * 9));
        }
        lee[x] = smooth(strength[x] * 1.1f);
    }
    const float gusts = moved_by(130), large = moved_by(58), small = moved_by(21), wisps = moved_by(11 / 0.3), thin = moved_by(4.5 / 0.36);
    for (int32_t y = 0; y < HEIGHT; y++) {
        float near = rows[y].near, fine = 0.38f * smooth((near - 0.08f) / 0.15f);       /* what is too small to be seen far away */
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            struct dust d = {0};
            float dx = (float)(x - SUN_X), dy = (float)(y - SUN_Y), sun = 1 / (1 + (dx * dx * 0.5f + dy * dy) / 700);
            if (is_sky(picture[i])) {
                float high = (float)(skyline[x] - y);
                if (walls) {
                    float along = (float)(storm.way > 0 ? x : WIDTH - x);
                    dust_add(&d, 105 + 9 * sun, 0.36f * dust * (0.35f + 0.65f * (float)y / SUN_Y));
                    for (int32_t k = 0; k < 2; k++)
                        if (parts[k][x] > 0) storm_wall(&d, i, k, along, high, tops[k][x], parts[k][x], sun);
                    /* What it whirls up hides its foot. */
                    float foot = vapor_noise((along - 1.6f * (float)STORM_SPEED * now) / 40 + 300, high / 9);
                    dust_add(&d, 104 + 9 * sun + grainy[i], 0.85f * parts[1][x] * expf(-high / (7 + 14 * foot)));
                }
                if (high < SPRAY_HIGH) {                /* blown off the last dunes */
                    float wisp = vapor_noise((float)x / 11 - wisps, high / 3.6f + time * 0.5f) * 0.65f + vapor_noise((float)x / 4.5f - thin, high / 2 + time * 0.8f) * 0.35f;
                    dust_add(&d, 113, 0.85f * lee[x] * expf(-high / (1.5f + 4.5f * lee[x])) * smooth((wisp - 0.3f) / 0.4f));
                }
                if (y < CLOUD_ROWS) {
                    sky_glow[i] = y < GLOW_FROM ? 0 : (uint8_t)((float)shines[(int32_t)(clouds[i] + 0.5f)] * (1 - d.opacity));
                    sky_dust[i] = d, sky_shades[i] = clouds[i];
                    sky_add(&d, clouds[i]);
                }
            } else if (is_sand(picture[i])) {
                float across = (float)(x - WIDTH / 2) / near, away = rows[y].away;
                float winds = vapor_noise(across / 130 - gusts, away * 0.35f + time * 0.10f);
                float sheet = (1 - fine) * vapor_noise(across / 58 - large, away + 2.2f * winds) + fine * vapor_noise(across / 21 - small, away * 2.1f + 3 * winds + time * 0.2f);
                float thick = smooth((sheet - 0.47f) / 0.3f) * smooth(strength[x] * 1.15f + 0.08f);
                dust_add(&d, 0.45f * picture[i] + 0.55f * 118 + 4, SHEETS * thick);
                if (dust > 0) dust_add(&d, 105 + 8 * sun, dust * STORM_HAZE * (expf(-(float)(y - 88) / 24) * (0.8f + 0.4f * sheet) + 0.05f * sheet));
            }
            field[i] = packed(&d);
        }
    }
}

/* ---- the window ----------------------------------------------------------------------------------------------------- */

struct picture {
    uint32_t *pixels;                   /* RGBA with the colours multiplied by the opacity, WIDTH * N by HEIGHT * N */
    int32_t left, top;                  /* where the frame's corner is in it */
    int32_t first, last;                /* the rows drawn into */
};
static uint8_t covered[ALL];            /* by something in front of the arena, or in front of the robots, too */

/* Put a colour that is multiplied by its opacity over `t`. */
static uint32_t over(uint32_t t, uint32_t color) {
    uint32_t rest = 256 - (color >> 24) - (color >> 31);
    return color + ((t & 0xFF00FF) * rest >> 8 & 0xFF00FF) + ((t >> 8 & 0xFF00FF) * rest & 0xFF00FF00);
}

/* `frame` has the arena's colours as something may have changed them, or is 0. */
static void field_draw(struct picture *pic, const uint8_t *frame) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t v = 0; v < N; v++) {
            int32_t sy = y * N + v + pic->top;
            if (sy < 0 || sy >= HEIGHT * N) continue;
            uint32_t *line = pic->pixels + sy * WIDTH * N;
            uint8_t *glow = glow_layer + sy * WIDTH * N;
            bool any = false;
            for (int32_t x = 0; x < WIDTH; x++) {
                uint32_t color = frame ? field_lit(y * WIDTH + x, frame[y * WIDTH + x]) : field[y * WIDTH + x], rest = 255 - (color >> 24);
                int32_t from = x * N + pic->left, to = from + N;
                if (rest == 255 || covered[y * WIDTH + x]) continue;
                if (from < 0) from = 0;
                if (to > WIDTH * N) to = WIDTH * N;
                for (int32_t u = from; u < to; u++) {
                    line[u] = over(line[u], color);
                    glow[u] = rest ? (uint8_t)(glow[u] * rest / 255) : sky_glow[y * WIDTH + x];
                }
                any = true;
            }
            if (any && sy < pic->first) pic->first = sy;
            if (any && sy >= pic->last) pic->last = sy + 1;
        }
}

/* A step of the window, of which N by N are a pixel of the frame. */
static void put(struct picture *pic, float x, float y, float shade, float opacity) {
    int32_t u = (int32_t)floorf(x * N), v = (int32_t)floorf(y * N), sx = u + pic->left, sy = v + pic->top;
    if (opacity <= 0.01f || u < 0 || v < 0 || u >= WIDTH * N || v >= HEIGHT * N || covered[v / N * WIDTH + u / N]) return;
    if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) return;
    struct dust d = {0};
    dust_add(&d, shade, opacity);
    uint32_t *to = &pic->pixels[sy * WIDTH * N + sx];
    *to = over(*to, (uint32_t)d.r | (uint32_t)d.g << 8 | (uint32_t)d.b << 16 | (uint32_t)(d.opacity * 255) << 24);
    if (sy < pic->first) pic->first = sy;
    if (sy >= pic->last) pic->last = sy + 1;
}

static void grains_draw(struct picture *pic, bool front) {
    float wind = turned * (0.35f + 3.4f * strength[WIDTH / 2]);
    for (int32_t i = 0; i < GRAINS; i++) {
        const struct grain *g = &grains[i];
        if ((g->size > 1) != front) continue;
        float opacity = smooth((strength_at(g->x) - g->needs) / 0.25f) * (front ? 0.5f : 0.75f);
        if (opacity <= 0) continue;
        float y = g->row - g->high * 4 * g->part * (1 - g->part), length = fabsf(wind) * g->fast * g->size * 0.8f;
        int32_t steps = 1 + (int32_t)(length * N);
        for (int32_t k = 0; k < steps; k++) put(pic, g->x - copysignf((float)k / N, wind), y, 121, opacity * (1 - 0.8f * (float)k / (float)steps));
    }
}

static void spray_draw(struct picture *pic) {
    for (int32_t i = 0; i < SPRAY && crest_count; i++) {
        const struct spray *s = &spray[i];
        float part = s->age / s->lasts, opacity = s->opacity * smooth(part * 6) * (1 - part);
        int32_t steps = 1 + (int32_t)(fabsf(s->speed_x) * N);
        for (int32_t k = 0; k < steps; k++) put(pic, s->x - copysignf((float)k / N, s->speed_x), s->y, 119, opacity * (1 - 0.7f * (float)k / (float)steps));
    }
}

static void behind_draw(struct picture *pic, const uint8_t *frame) {
    clock_now = clock_from + (clock_to - clock_from) * glide_progress();
    move_all();
    field_make();
    field_draw(pic, frame);
    spray_draw(pic);
    grains_draw(pic, false);
}

/* Draw what is behind the robots as it is at this moment into the window, where the frame's corner is at (left, top) in steps of 1/N.
   `menu` says where another picture is over the fight. */
void wind_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!there) return;
    for (int32_t i = 0; i < ALL; i++) covered[i] = menu[i] || status[i] || !is_arena(i, frame[i]);
    struct picture pic = {window, left, top, *first, *last};
    behind_draw(&pic, frame);
    *first = pic.first;
    *last = pic.last;
}

/* The same into a picture that is put together from its parts (glide.c), of which only the background is there yet. */
void wind_scene_draw(uint32_t *window, int32_t left, int32_t top) {
    if (!there) return;
    memset(covered, 0, sizeof covered);
    struct picture pic = {window, left, top, 0, HEIGHT * N};
    behind_draw(&pic, 0);
}

/* There a part has just been drawn, with its corner at (x, y). Where it is see-through, such as a shadow or a force field, put on it, too,
   what is seen of the wind. */
void wind_over_part(uint32_t *window, int32_t left, int32_t top, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    if (!there) return;
    for (int32_t v = 0; v < height * N; v++)
        for (int32_t u = 0; u < width * N; u++) {
            int32_t from = v / N * width + u / N, fx = x + u, fy = y + v, sx = fx + left, sy = fy + top;
            if (!solid[from] || colors[from] < ROBOT_COLORS || fx < 0 || fy < 0 || fx >= WIDTH * N || fy >= HEIGHT * N) continue;
            if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) continue;
            uint32_t *to = &window[sy * WIDTH * N + sx];
            int32_t i = fy / N * WIDTH + fx / N;
            if (status[i] != colors[from] && is_arena(i, colors[from])) *to = over(*to, field_lit(i, colors[from]));
        }
}

/* The grains in front of the robots, once everything else is there. `others` says where a menu is, or 0. */
void wind_front_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *others, int32_t *first, int32_t *last) {
    if (!there) return;
    if (others) memcpy(covered, others, sizeof covered);
    else memset(covered, 0, sizeof covered);
    struct picture pic = {window, left, top, *first, *last};
    grains_draw(&pic, true);
    *first = pic.first;
    *last = pic.last;
}
