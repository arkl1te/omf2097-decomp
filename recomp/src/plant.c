/* The sky of the Power Plant, behind the fence and the towers. Not part of the original, where its clouds are painted on the arena's picture
 * and never move.
 *
 * It is drawn over the game's frame whenever the picture goes to the window, as the sky of the Stadium is (stadium.c), at the pace of the
 * fight, and only where the frame shows the arena's own picture. The fight doesn't know of it: nothing in it may read what is here.
 *
 * What stands in front of the sky is in the same picture. The towers and the rail are grey, but the fence has the blues of the sky, so it is told
 * here where that is: it is a box with its posts at equal distances and seven chains between each two of them, seen by a camera
 * (`posts_camera`, `chains_camera`). The hills are below a line (`ridge`). Behind all of that the sky is filled in from what is around it
 * (sky_fill).
 *
 * The clouds then drift with parallax. The farther up a cloud is in the picture, the nearer it is, and the faster it passes: at the horizon
 * they stand still. The painted ones are the highest, and move in three bands (`bands`), each with the speed of its middle, so that they keep
 * their shape. Beyond the edges of the picture they are mirrored, so that they never end. Below them are two layers of clouds that the
 * picture doesn't have (`layers`): the lower a layer, the faster its clouds are and the larger they look, and they pass in front of those farther
 * away and hide them. Each is flat and seen from below, so its clouds get smaller and slower towards the horizon.
 *
 * The fence also gets a shadow on the floor (shadow_draw), which the original forgot. It never moves, so it is painted on the arena's picture
 * before the fight, and everything else is drawn over it.
 *
 * The blues are 128 to 159, from dark to bright, and black (96) comes before them, so all of this is done with their numbers. */
#include <math.h>

#include "elements.h"
#include "glow.h"
#include "guest.h"
#include "icepit.h"
#include "particles.h"
#include "plant.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { ROWS = 108, SKY = ROWS * WIDTH };                /* the hills begin above that everywhere */
enum { ARENA_POWER_PLANT = 2 };
enum { BLACK = 96, LAST_GREY = 122, DARKEST = 127 /* stands for black */, FIRST_BLUE = 128, BRIGHTEST = 159 };
#define FRAMES 48.0                                     /* of a fight, in a second */

/* How it looks. Lengths are in the game's pixels, times in seconds, and the strength of clouds in shades. */
#define SPEED 4.6                                       /* of the painted clouds, at the top of the picture */
#define SWELL 0.4f                                      /* how much one of them can get stronger or weaker */
#define HORIZON 112.0f                                  /* the row where all clouds would stand still */

/* The clouds below the painted ones, from far to near. Speeds and sizes are those at the top of the picture. */
static const struct layer {
    double speed;
    float length, height;                               /* of a cloud */
    float from, soft;                                   /* how dense the air has to be for a cloud, 0..1, and how soft its edges are */
    float hides;                                        /* how much of what is behind it, 0..1 */
    float body, light;                                  /* its shade, and how much brighter its upper edge is */
} layers[] = {
    {9.5, 58, 7, 0.52f, 0.14f, 0.85f, 131, 10},
    {20, 92, 12, 0.55f, 0.09f, 0.95f, 133.5f, 14},
};
/* The bands of the painted ones: the first row of each, over how many rows it takes over from the one above, and its middle. The rail is in front of
   the first change. */
static const struct band { int32_t from, change; float middle; } bands[] = {{0, 1, 16}, {35, 11, 55}, {63, 14, 84}};
enum { LAYERS = sizeof layers / sizeof *layers, BANDS = sizeof bands / sizeof *bands };

/* From a place in the box to one in the picture. Across it goes from 0 to 5 at the back, up from 0 to 1 at the rail, and near from 0 at the back
   on; there is a post at each whole number. The chains don't hang exactly where the posts would have them. */
static const float posts_camera[3][4] = {
    {25.80916f, 5.78988f, -13.95041f, 94.38263f}, {0.02864f, -107.49912f, -10.05028f, 149.87917f}, {0.000146f, 0.034667f, -0.087955f, 1}};
static const float chains_camera[3][4] = {
    {25.86727f, 5.79714f, -14.02467f, 94.30516f}, {0.07634f, -106.73182f, -10.18159f, 149.72678f}, {0.000554f, 0.040688f, -0.088521f, 1}};
#define POST_LEAN (-0.5f)                               /* pixels: where the middle of a post is */
enum { ACROSS = 5, NEAREST = 8, CHAINS = 7 };
#define LOWEST_CHAIN 0.1508f                            /* where they are fixed to the posts */
#define NEXT_CHAIN 0.1322f
#define SAG_BACK 0.0241f                                /* how far they hang down in the middle */
#define SAG_SIDES 0.0266f

/* The rail on the right is black, like the sky behind it. */
static const struct place { float x, y; } rail[] = {{219, 43}, {219, 38}, {240, 10}, {247, -1}, {258, -1}, {252, 9}, {236, 24}, {224, 43}};
/* The top of the hills. */
static const struct place ridge[] = {
    {0, 95}, {22, 96}, {32, 91}, {45, 86}, {60, 84}, {75, 78}, {88, 72}, {98, 69}, {104, 69}, {110, 76}, {116, 82}, {126, 90}, {140, 94}, {150, 100},
    {160, 104}, {172, 101}, {184, 92}, {200, 90}, {212, 84}, {224, 77}, {232, 66}, {245, 59}, {258, 55}, {272, 56}, {280, 63}, {288, 73}, {296, 79},
    {304, 84}, {310, 90}, {316, 101}, {320, 104},
};
enum { FLOOR_TOP = 122 };                               /* rows from here on can get the shadow of the fence */
static const uint64_t KNOWN_FLOOR = 0xCC466156E9AB1495u;       /* the same for those */
static const uint64_t KNOWN = 0x7D984E677B410069u;                       /* the sum of the picture's rows with the sky, to which these belong */

static bool there;
static double clock_from, clock_to, clock_now;          /* frames, as in rain.c */
static double way;                                      /* 1 = to the right, -1 = to the left */
static uint8_t picture[ALL];                            /* the arena without anything in it */
static uint8_t before[SKY], status[SKY];                /* the bars, names and points at the top; 0 = nothing of them */
static float painted[SKY];                              /* its shades */
static float solid[SKY];                                /* how much of what is in front of the sky is there, 0..1 */
static bool hidden[SKY];                                /* whether it changes the sky at all */
static float dark[SKY];                                 /* how much of a chain on the right is there, 0..1: those are nearly black */
static uint8_t front[SKY];                              /* the colour of what is in front of the sky */
static float sky[SKY];                                  /* without it */

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
static float limited(float x, float least, float most) { return x < least ? least : x > most ? most : x; }

/* ---- what is in front of the sky ------------------------------------------------------------------------------------------ */

/* A place in the box as it is seen, and how large things look there: 1 at the back. */
static struct place seen_at(const float camera[3][4], float across, float up, float near, float *size) {
    float v[3];
    for (int32_t i = 0; i < 3; i++) v[i] = camera[i][0] * across + camera[i][1] * up + camera[i][2] * near + camera[i][3];
    *size = 1 / v[2];
    return (struct place){v[0] / v[2], v[1] / v[2]};
}

static void post_mark(float across, float near) {
    const float EDGE = 1.5f;                            /* pixels: it is soft */
    float size_top, size_foot;
    struct place top = seen_at(posts_camera, across, 1, near, &size_top), foot = seen_at(posts_camera, across, 0, near, &size_foot);
    float half = 2 * size_foot - 1;
    for (int32_t y = 0; y < ROWS; y++) {
        if ((float)y < top.y - 1) continue;
        float middle = top.x + POST_LEAN + (foot.x - top.x) * ((float)y - top.y) / (foot.y - top.y);
        for (int32_t x = (int32_t)(middle - half - EDGE - 1); x <= (int32_t)(middle + half + EDGE + 1); x++) {
            if (x < 0 || x >= WIDTH) continue;
            float away = fabsf((float)x - middle);
            if (away > half + EDGE) continue;
            hidden[y * WIDTH + x] = true;
            solid[y * WIDTH + x] = fmaxf(solid[y * WIDTH + x], limited(half + 0.5f - away, 0, 1));
        }
    }
}

/* The chain between two posts: from (across, near) on, along the back or along a side. */
static void chain_mark(float across, float near, float up, bool side) {
    enum { STEPS = 64 };
    const float THICK = 0.85f;                          /* half of it, at the back */
    for (int32_t i = 0; i <= STEPS; i++) {
        float part = (float)i / STEPS, size;
        float height = up - (side ? SAG_SIDES : SAG_BACK) * 4 * part * (1 - part);
        struct place p = seen_at(chains_camera, across + (side ? 0 : part), height, near + (side ? part : 0), &size);
        float reach = 1.2f + 0.8f * size;
        for (int32_t y = (int32_t)floorf(p.y - reach); y <= (int32_t)(p.y + reach); y++)
            for (int32_t x = (int32_t)floorf(p.x - reach); x <= (int32_t)(p.x + reach); x++)
                if (x >= 0 && y >= 0 && x < WIDTH && y < ROWS && hypotf((float)x - p.x, (float)y - p.y) <= reach) {
                    float *there_is = &dark[y * WIDTH + x];
                    hidden[y * WIDTH + x] = true;
                    if (side && across > 0) *there_is = fmaxf(*there_is, limited(THICK * size + 0.5f - hypotf((float)x - p.x, (float)y - p.y), 0, 1));
                }
    }
}

static void fence_mark(void) {
    for (int32_t x = 0; x <= ACROSS; x++) post_mark((float)x, 0);
    for (int32_t z = 1; z <= NEAREST; z++) post_mark(0, (float)z), post_mark(ACROSS, (float)z);
    for (int32_t i = 0; i < CHAINS; i++) {
        float up = LOWEST_CHAIN + NEXT_CHAIN * (float)i;
        for (int32_t x = 0; x < ACROSS; x++) chain_mark((float)x, 0, up, false);
        for (int32_t z = 0; z < NEAREST; z++) chain_mark(0, (float)z, up, true), chain_mark(ACROSS, (float)z, up, true);
    }
}

static bool on_rail(float x, float y) {
    enum { CORNERS = sizeof rail / sizeof *rail };
    bool in = false;
    for (int32_t i = 0; i < CORNERS; i++) {
        struct place p = rail[i], q = rail[(i + 1) % CORNERS];
        if ((p.y > y) != (q.y > y) && x < (q.x - p.x) * (y - p.y) / (q.y - p.y) + p.x) in = !in;
    }
    return in;
}

/* The towers and the rail, with the pixels next to them, which have a little of both. */
static void grey_mark(void) {
    for (int32_t y = 0; y < ROWS; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            uint8_t color = picture[y * WIDTH + x];
            if (!(color > BLACK && color <= LAST_GREY) && !on_rail((float)x, (float)y)) continue;
            solid[y * WIDTH + x] = 1;
            for (int32_t v = y ? y - 1 : 0; v <= y + 1 && v < ROWS; v++)
                for (int32_t u = x ? x - 1 : 0; u <= x + 1 && u < WIDTH; u++) hidden[v * WIDTH + u] = true;
        }
}

static void hills_mark(void) {
    const float HAZY = 3;                               /* rows above them where the clouds get lost */
    for (int32_t x = 0, i = 0; x < WIDTH; x++) {
        while ((float)x >= ridge[i + 1].x) i++;
        float top = ridge[i].y + (ridge[i + 1].y - ridge[i].y) * ((float)x - ridge[i].x) / (ridge[i + 1].x - ridge[i].x);
        for (int32_t y = 0; y < ROWS; y++) {
            float part = limited(((float)y - top) / HAZY + 1, 0, 1);
            if (part <= 0) continue;
            hidden[y * WIDTH + x] = true;
            solid[y * WIDTH + x] = fmaxf(solid[y * WIDTH + x], part);
        }
    }
}

/* Fill in the sky where it is hidden: along each row, as the clouds are long and flat, then smoothly, with a little of the rows above and below. */
static void sky_fill(void) {
    enum { ROUNDS = 80, UNKNOWN = 133 };
    const float ROW = 0.12f /* how much another row counts */, FASTER = 1.8f;
    memcpy(sky, painted, sizeof sky);
    for (int32_t y = 0; y < ROWS; y++) {
        float *row = &sky[y * WIDTH];
        for (int32_t x = 0; x < WIDTH; x++) {
            if (!hidden[y * WIDTH + x]) continue;
            int32_t from = x - 1, to = x;
            while (to < WIDTH && hidden[y * WIDTH + to]) to++;
            float left = from >= 0 ? row[from] : to < WIDTH ? row[to] : UNKNOWN, right = to < WIDTH ? row[to] : left;
            for (; x < to; x++) row[x] = left + (right - left) * (float)(x - from) / (float)(to - from);
        }
    }
    for (int32_t round = 0; round < ROUNDS; round++)
        for (int32_t i = 0; i < SKY; i++) {
            if (!hidden[i]) continue;
            int32_t x = i % WIDTH;
            float sum = sky[x ? i - 1 : i] + sky[x < WIDTH - 1 ? i + 1 : i] + ROW * (sky[i >= WIDTH ? i - WIDTH : i] + sky[i + WIDTH < SKY ? i + WIDTH : i]);
            sky[i] += FASTER * (sum / (2 + 2 * ROW) - sky[i]);
        }
    for (int32_t i = 0; i < SKY; i++) sky[i] = limited(sky[i], DARKEST, BRIGHTEST);
}

static void picture_take_apart(void) {
    const float SLIGHT = 1, MUCH = 4;                   /* shades: what differs so much from the sky behind it is in front of it */
    memset(hidden, 0, sizeof hidden);
    enum { CHAIN = 130 };                               /* the brightest shade of a chain on the right */
    memset(dark, 0, sizeof dark);
    memset(solid, 0, sizeof solid);
    for (int32_t i = 0; i < SKY; i++) painted[i] = picture[i] >= FIRST_BLUE && picture[i] <= BRIGHTEST ? picture[i] : DARKEST;
    grey_mark();
    fence_mark();
    hills_mark();
    sky_fill();
    for (int32_t i = 0; i < SKY; i++) {
        front[i] = picture[i];
        if (dark[i] > solid[i]) {                       /* black before a black sky can't be told by how it differs, and clouds will pass there */
            solid[i] = dark[i];
            if (painted[i] > CHAIN) front[i] = CHAIN;
        } else if (hidden[i]) {
            solid[i] = fmaxf(solid[i], smooth((fabsf(painted[i] - sky[i]) - SLIGHT) / (MUCH - SLIGHT)));
        }
    }
    for (int32_t y = 0; y < ROWS; y++) {                /* some of it is painted as every second pixel, which would crawl along as dots */
        float *row = &sky[y * WIDTH], last = row[0];
        for (int32_t x = 1; x < WIDTH - 1; x++) {
            float here = row[x];
            row[x] = (last + 2 * here + row[x + 1]) / 4;
            last = here;
        }
    }
}

/* ---- the shadow of the fence ------------------------------------------------------------------------------------------------ */

/* The game draws the shadow of a robot as its picture lying on the ground, a quarter as high (sprite_draw_shadow): the light comes from above and
   behind us, and shadows fall straight back. On this floor straight back is along the tiles, towards the point where their lines meet. So it is
   worked out on the floor itself, in the box of posts_camera: the higher something is, the farther back its shadow falls. FALLS_BACK is how far
   that is for the rail, in distances between two posts. It follows from the shadows of the robots: a quarter of their height, where they stand. */
enum { FLOOR_ROWS = HEIGHT - FLOOR_TOP, FINER = 4 /* steps to a pixel */ };
#define FALLS_BACK 4.09f
#define SHADOW_LEFT 0.5f                                /* how much light is left in it: as in those of the robots */
#define SOFT_LOW 0.02f                                  /* how soft its edges are, of what is on the floor, */
#define SOFT_HIGH 0.06f                                 /* and how much softer those of the rail, in distances between two posts */
#define POST_THICK 0.055f                               /* half of it, as all of these */
#define CHAIN_THICK 0.03f
#define RAIL_THICK 0.09f
static uint8_t plain[FLOOR_ROWS * WIDTH];               /* the floor without it */
static bool on_floor;                                   /* it has been painted */

/* How much of the light is missing so far from the middle of the shadow of something that is `up` high. */
static float missing(float away, float half, float up) {
    float soft = 2 * (SOFT_LOW + SOFT_HIGH * up);
    return smooth((away + half) / soft + 0.5f) - smooth((away - half) / soft + 0.5f);
}

/* How much light is left at a place of the floor. */
static float light_left(float across, float near) {
    float post = 0, left = 1, next = roundf(limited(across, 0, ACROSS));
    bool at_side = next <= 0 || next >= ACROSS;
    for (int32_t z = 0; z <= (at_side ? NEAREST : 0); z++) {                    /* each post has its shadow from its foot on */
        float up = ((float)z - near) / FALLS_BACK;
        if (up >= 0 && up <= 1) post = fmaxf(post, missing(across - next, POST_THICK, up));
    }
    left -= post;
    bool in_back = across >= 0 && across <= ACROSS;     /* here fall those of the chains and the rail at the back */
    float part = across - floorf(across), sag = SAG_BACK * 4 * part * (1 - part);
    for (int32_t i = 0; i <= CHAINS; i++) {
        bool rail_too = i == CHAINS;
        float up = rail_too ? 1 : LOWEST_CHAIN + NEXT_CHAIN * (float)i, half = rail_too ? RAIL_THICK : CHAIN_THICK;
        if (in_back) left *= 1 - missing(near + FALLS_BACK * (up - (rail_too ? 0 : sag)), half, up);
        if (at_side && near > -FALLS_BACK * up) left *= 1 - missing(across - next, half, up);    /* those at a side fall along it */
    }
    return left;
}

/* The arena has the two corners at the front once more, as an animation that shows them in turns, for the front posts to be in front of the robots.
   They are pieces of its picture, floor included, so they get the shadow, too. Otherwise it would flicker there. */
static void corners_paint(const uint8_t *floor_now) {
    enum { CORNERS = 0 /* the animation */ };
    gptr button = BUTTON(U32(g_buttons), CORNERS);
    for (uint32_t k = 0; k < U8(button + BTN_SPRITE_COUNT); k++) {
        gptr sprite = button + BTN_SPRITES + 16 * k, data = U32(sprite + SPRITE_DATA);
        int32_t left = I16(button + BTN_X) + I16(sprite + SPRITE_X), top = I16(button + BTN_Y) + I16(sprite + SPRITE_Y), row = top, column = 0;
        for (uint32_t at = 0; data && at + 2 <= U16(sprite + SPRITE_SIZE);) {                  /* as in sprite_draw */
            uint32_t code = U16(data + at), n = code >> 2;
            at += 2;
            if ((code & 3) == 0) column = (int32_t)n;
            if ((code & 3) == 2) row = top + (int32_t)n, column = 0;
            if ((code & 3) != 1) continue;
            for (uint32_t i = 0; i < n; i++) {
                int32_t x = left + column + (int32_t)i, there_is = (row - FLOOR_TOP) * WIDTH + x;
                if (x < 0 || x >= WIDTH || row < FLOOR_TOP || row >= HEIGHT) continue;
                if (U8(data + at + i) == plain[there_is]) U8(data + at + i) = floor_now[there_is];
            }
            column += (int32_t)n, at += n;
        }
    }
}

/* The arena's picture is complete in the game's frame, and will be saved from there: paint the shadow on it. */
void plant_shadow_draw(void) {
    enum { SHADOWS = 0x0C /* g_options */, FIRST_ROW = 137 /* of the floor: above it is its edge */, LAST_LIGHT_GREY = 124 };
    enum { CHAIN = 106, CHAINS_FROM = 222, CHAINS_END = 176 };                  /* the black chains on the right, as in rain.c */
    uint8_t *floor_now = mem + U32(g_frame_buffer) + FLOOR_TOP * WIDTH;
    uint64_t sum = 14695981039346656037u;
    if (U8(g_arena) != ARENA_POWER_PLANT || !particles_smooth() || !(U8(g_options) & SHADOWS)) return;
    for (int32_t i = 0; i < FLOOR_ROWS * WIDTH; i++) sum = (sum ^ floor_now[i]) * 1099511628211u;
    if (sum != KNOWN_FLOOR) return;                     /* another picture, or it is there from the last fight */
    memcpy(plain, floor_now, sizeof plain);

    /* From the picture back to the floor: `up` is 0 there, so three columns of the camera are left, which are turned around. */
    float c[3][3], back[3][3];
    for (int32_t i = 0; i < 3; i++) c[i][0] = posts_camera[i][0], c[i][1] = posts_camera[i][2], c[i][2] = posts_camera[i][3];
    for (int32_t i = 0; i < 3; i++)                     /* but for a factor, which cancels out */
        for (int32_t k = 0; k < 3; k++)
            back[k][i] = c[(i + 1) % 3][(k + 1) % 3] * c[(i + 2) % 3][(k + 2) % 3] - c[(i + 1) % 3][(k + 2) % 3] * c[(i + 2) % 3][(k + 1) % 3];
    for (int32_t i = (FIRST_ROW - FLOOR_TOP) * WIDTH; i < FLOOR_ROWS * WIDTH; i++) {
        uint8_t color = plain[i];
        int32_t x = i % WIDTH, y = i / WIDTH + FLOOR_TOP;
        if (color <= BLACK || color > LAST_LIGHT_GREY || (color <= CHAIN && x >= CHAINS_FROM && y < CHAINS_END)) continue;        /* not the floor */
        float left = 0;
        for (int32_t k = 0; k < FINER * FINER; k++) {
            float u = (float)x + ((float)(k % FINER) + 0.5f) / FINER, v = (float)y + ((float)(k / FINER) + 0.5f) / FINER, p[3];
            for (int32_t n = 0; n < 3; n++) p[n] = back[n][0] * u + back[n][1] * v + back[n][2];
            left += light_left(p[0] / p[2], p[1] / p[2]);
        }
        left = 1 - (1 - SHADOW_LEFT) * (1 - left / (FINER * FINER));
        floor_now[i] = (uint8_t)(BLACK + lroundf((float)(color - BLACK) * left));
    }
    corners_paint(floor_now);
    on_floor = true;
}

/* The colour of the arena's picture at `i` without the shadow, when it is `color` with it. */
uint8_t plant_unshadowed(uint32_t i, uint8_t color) {
    if (!on_floor || U8(g_arena) != ARENA_POWER_PLANT || i < FLOOR_TOP * WIDTH || i >= ALL) return color;
    return plain[i - FLOOR_TOP * WIDTH];
}

/* ---- the fight ------------------------------------------------------------------------------------------------------------ */

/* A fight is about to begin. */
void plant_begin(void) {
    static bool known;                                  /* the picture is taken apart already */
    plant_stop();
    if (U8(g_arena) != ARENA_POWER_PLANT || !particles_smooth() || !U32(U32(g_buttons) + 0x14)) return;
    const uint8_t *now = mem + U32(U32(g_buttons) + 0x14);                      /* see frame_save */
    if (!known || memcmp(picture, now, sizeof picture)) {
        uint64_t sum = 14695981039346656037u;
        for (int32_t i = 0; i < SKY; i++) sum = (sum ^ now[i]) * 1099511628211u;
        memcpy(picture, now, sizeof picture);
        known = sum == KNOWN;
        if (!known) return;
        picture_take_apart();
    }
    way = now_ns() >> 10 & 1 ? 1 : -1;                  /* not the game's random numbers: they decide the fight */
    there = true;
}

void plant_stop(void) {
    there = false;
    clock_from = clock_to = clock_now = 0;
    memset(status, 0, sizeof status);
}

bool plant_there(void) { return there; }

/* Around drawing what is at the top of the screen, which can have the colours of the arena. */
void plant_status_begin(void) {
    if (there) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void plant_status_end(void) {
    const uint8_t *frame = mem + U32(g_frame_buffer);
    if (!there) return;
    for (int32_t i = 0; i < SKY; i++) status[i] = frame[i] != before[i];
}

/* The next frame of the fight goes to the screen, and `part` of the time planned for the last one has gone by. */
void plant_time_goes_by(double part) {
    clock_from += (clock_to - clock_from) * part;
    clock_to = floor(clock_to) + 1;
}

/* ---- the window ------------------------------------------------------------------------------------------------------------ */

/* Where each column of a layer comes from that has moved so far to the right. */
struct source { int32_t at, next; float part; };
static void layer_move(struct source *from, double moved) {
    enum { PERIOD = 2 * WIDTH };
    for (int32_t x = 0; x < WIDTH; x++) {
        double place = fmod(x - moved, PERIOD);
        if (place < 0) place += PERIOD;
        int32_t i = (int32_t)place % PERIOD, j = (i + 1) % PERIOD;
        from[x] = (struct source){i < WIDTH ? i : PERIOD - 1 - i, j < WIDTH ? j : PERIOD - 1 - j, (float)(place - floor(place))};
    }
}
static float shade_of(const float *row, const struct source *s) { return row[s->at] * (1 - s->part) + row[s->next] * s->part; }

/* How near the clouds in a row are, and how fast they pass: 1 at the top of the picture, 0 at the horizon. */
static float nearness(float y) { return 1 - y / HORIZON; }

/* So much of `moved` in steps of the noise, which repeats after 64 of them. */
static float steps(double moved, double step) { return (float)fmod(moved / step, 64); }

/* What is in a row of a layer after it has moved so far, over the shades of what is behind it. */
static void layer_row(const struct layer *l, float *row, const float *in_front, int32_t y, double moved, float time) {
    const float GONE = 0.12f, CLEAR = 0.42f /* nearness: too small to be seen, and all there */, FINER = 0.29f, EDGE = 0.3f;
    float near = nearness((float)y), there_is = smooth((near - GONE) / (CLEAR - GONE));
    if (there_is <= 0) return;
    float down = -HORIZON / l->height * logf(near) + l->speed;                  /* clouds get flatter as they get shorter; no two layers alike */
    float fine = 0.4f * near * near;                    /* how much the small shapes count: far away they would only be dots */
    float main_step = steps(moved, l->length), fine_step = steps(moved, l->length * FINER);
    for (int32_t x = 0; x < WIDTH; x++) {
        if (in_front[x] >= 1) continue;
        float across = ((float)x - WIDTH / 2) / (near * l->length);
        float u = across - main_step, large = vapor_noise(u, down + time * 0.03f);
        float dense = (1 - fine) * large + fine * vapor_noise(across / FINER - fine_step, down * 2.3f + time * 0.06f);
        float cloud = smooth((dense - l->from) / l->soft);
        if (cloud <= 0) continue;
        float light = smooth((large - vapor_noise(u, down - EDGE + time * 0.03f)) * 3);                 /* it is thinner above: the moon is up there */
        float shade = l->body + l->light * light;
        row[x] += (shade - row[x]) * cloud * there_is * l->hides;
    }
}

/* The sky so many seconds after the start, in shades. */
static void sky_move(float *shades, double seconds) {
    static struct source from[BANDS][WIDTH];
    float time = (float)fmod(seconds, 3200);
    double moved[BANDS];
    for (int32_t k = 0; k < BANDS; k++) moved[k] = way * SPEED * nearness(bands[k].middle) * seconds, layer_move(from[k], moved[k]);
    for (int32_t y = 0; y < ROWS; y++) {
        float *row = &shades[y * WIDTH];
        const float *painted_row = &sky[y * WIDTH], *in_front = &solid[y * WIDTH];
        int32_t k = 0;
        while (k + 1 < BANDS && y >= bands[k + 1].from) k++;
        float part = k ? smooth((float)(y - bands[k].from + 1) / (float)bands[k].change) : 1;
        float swells = steps(moved[k], 55);
        for (int32_t x = 0; x < WIDTH; x++) {
            row[x] = DARKEST;
            if (in_front[x] >= 1) continue;
            float shade = shade_of(painted_row, &from[k][x]);
            if (part < 1) shade = shade * part + shade_of(painted_row, &from[k - 1][x]) * (1 - part);
            row[x] = DARKEST + (shade - DARKEST) * (1 + SWELL * (2 * vapor_noise((float)x / 55 - swells, (float)y / 12 + time * 0.04f) - 1));
        }
        for (int32_t i = 0; i < LAYERS; i++) layer_row(&layers[i], row, in_front, y, way * layers[i].speed * seconds, time);
        for (int32_t x = 0; x < WIDTH; x++) row[x] = limited(row[x], DARKEST, BRIGHTEST);
    }
}

/* Put it into the window, where the frame's corner is at (left, top) in steps of 1/N. `covered` says where something else is, or is 0. */
static void sky_put(uint32_t *window, int32_t left, int32_t top, const uint8_t *covered, int32_t *first, int32_t *last) {
    static float shades[SKY], colors[BRIGHTEST + 2][3];
    const uint8_t *shines = glow_of_background();
    clock_now = clock_from + (clock_to - clock_from) * glide_progress();
    sky_move(shades, clock_now / FRAMES);
    for (int32_t i = DARKEST; i <= BRIGHTEST + 1; i++) {
        uint8_t rgb[3];
        vga_palette_get(i == DARKEST ? BLACK : i > BRIGHTEST ? BRIGHTEST : i, &rgb[0], &rgb[1], &rgb[2]);
        for (int32_t c = 0; c < 3; c++) colors[i][c] = rgb[c] * 255.0f / 63;
    }
    for (int32_t y = 0; y < ROWS; y++) {
        int32_t v0 = y * N + top < 0 ? 0 : y * N + top, v1 = (y + 1) * N + top > HEIGHT * N ? HEIGHT * N : (y + 1) * N + top;
        if (v0 >= v1) continue;
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            if ((solid[i] >= 1 && front[i] == picture[i]) || (covered && covered[i])) continue;
            float shade = shades[i], own[3];
            int32_t k = (int32_t)shade;
            uint8_t rgb[3];
            uint32_t color = 0xFF000000u;
            vga_palette_get(front[i], &rgb[0], &rgb[1], &rgb[2]);
            for (int32_t c = 0; c < 3; c++) {
                own[c] = colors[k][c] + (colors[k + 1][c] - colors[k][c]) * (shade - (float)k);
                own[c] += (rgb[c] * 255.0f / 63 - own[c]) * solid[i];
                color |= (uint32_t)(own[c] + 0.5f) << 8 * c;
            }
            int32_t u0 = x * N + left < 0 ? 0 : x * N + left, u1 = (x + 1) * N + left > WIDTH * N ? WIDTH * N : (x + 1) * N + left;
            uint8_t glow = y < GLOW_FROM || k < FIRST_BLUE ? 0 : shines[k];
            for (int32_t v = v0; v < v1; v++)
                for (int32_t u = u0; u < u1; u++) window[v * WIDTH * N + u] = color, glow_layer[v * WIDTH * N + u] = glow;
        }
        if (v0 < *first) *first = v0;
        if (v1 > *last) *last = v1;
    }
}

/* Draw it as it is at this moment into the window. `menu` says where another picture is over the fight. */
void plant_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    static uint8_t covered[SKY];
    if (!there) return;
    for (int32_t i = 0; i < SKY; i++) covered[i] = menu[i] || status[i] || frame[i] != picture[i];
    sky_put(window, left, top, covered, first, last);
}

/* The same into a picture that is put together from its parts (glide.c), of which only the background is there yet. */
void plant_scene_draw(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    if (there) sky_put(window, left, top, 0, &first, &last);
}
