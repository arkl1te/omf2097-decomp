/* The walls of the Stadium are of stainless steel: brushed plates that reflect the robots, the floor and the lamps. Not part of the
 * original. What there is to reflect, and where it is drawn, is in mirrors.c.
 *
 * Brushed steel is a mirror with countless fine scratches. These run across the plates, so what is seen in them is spread up and down, far
 * more than to the sides: a robot becomes a soft shape in its colours, and a lamp a long streak. Each plate is turned a tiny
 * bit differently, so that reflections break off at the seams; and where a plate is dull or burnt it reflects less.
 *
 * The plates are rough. All the scratches, rivets and scars of the arena's picture stay, with more contrast, and the brush has left fine lines
 * between them (brush). The same roughness is in the reflections: each pixel looks at a place a little beside the next one's.
 * Between the plates there are narrow grooves, a little darker: the walls must not draw the eye from the robots. And fights have left dents. They
 * are where the picture has its burnt places. The light comes from above, so their upper wall is dark and the lower one bright,
 * and what is seen in them is bent.
 *
 * The wall at the back is a flat mirror: what is seen in it is as far behind it as the robot is in front, and so smaller. The walls at the
 * sides would show no robot at all from here. They are treated as if they were turned a little to the window, like the
 * outer ones of the Ice Pit. */
#include <math.h>

#include "guest.h"
#include "particles.h"
#include "runtime.h"
#include "stadium.h"
#include "steel.h"

enum { WIDTH = 320, HEIGHT = 200, ALL = WIDTH * HEIGHT };
enum { WALL_TOP = 73, WALL_FOOT = 181 };                /* the rows of the wall at the back */

/* How it looks: 1 = a perfect mirror. */
#define ROBOTS 0.64f
#define SURFACE 0.9f                                    /* how much of the picture the plates' own surface hides */
#define DETAIL 1.1f                                     /* the contrast of what is on them: 1 = as in the picture */
#define BANDS 0.1f                                      /* how much brighter or darker the hall makes them, from place to place, */
#define UNEVEN 0.045f                                   /* and one plate than another */
#define BRUSH 0.14f                                     /* the lines of the brush */
#define ROUGH_UP 5.0f                                   /* how far reflections are scattered, in pixels */
#define ROUGH_ASIDE 2.2f
#define GROOVE 0.76f                                    /* how much light is left in a groove */
#define DENTS 0.34f                                     /* how strongly the walls of a dent are lit or in the shadow */
#define DENTS_BEND 5.0f                                 /* pixels */
#define FLOOR 0.41f                                     /* right at the foot of the wall */
#define FLOOR_FADES 13.0f                               /* pixels */
#define LAMPS 0.32f
#define LAMPS_FADE 62.0f
#define TURNED 3.0f                                     /* how far apart two plates show the same thing at most, in pixels */
#define GRAIN 0.6f                                      /* how much the scratches show in a reflection */
enum { SPREADS_UP = 4, SPREADS_ASIDE = 1 };             /* how far around a pixel, done twice */

/* The room as in `rooms` (particles.c). */
#define HORIZON 144.0f
#define DISTANCE 290.0f
#define BACK 80.0f                                      /* the wall, behind the robots */

/* The seams of the wall at the back: those across are in other rows in every second column of plates. */
enum { COLUMNS = 6 };
static const float seams_top[COLUMNS + 1] = {50, 88, 125.5f, 163, 200, 238, 273}, seams_foot[COLUMNS + 1] = {36, 79, 121, 163, 205, 247, 288};
static const float seams_across[2][8] = {{WALL_TOP, 90.5f, 109, 128, 146.5f, 167, WALL_FOOT, HEIGHT}, {WALL_TOP, 81, 99.5f, 119, 137.5f, 157.5f, 178, WALL_FOOT}};

/* The dents: the middle, how far they go to the sides and up and down, and how deep they are, 0..1. */
static const struct { float x, y, across, down, deep; } dents[] = {
    {145, 132, 14, 12, 1}, {145.5f, 132.5f, 3, 3, 0.9f}, {233, 121, 15, 19, 1}, {241, 115, 7, 5, 0.8f}, {64.5f, 117.5f, 6, 5, 0.9f}, {71, 105, 5, 4, 0.7f},
    {54, 132, 4.5f, 4, 0.8f}, {73, 133.5f, 8, 4, 0.7f}, {72.5f, 90, 5, 3, 0.6f}, {174, 97.5f, 8, 5, 0.6f}, {179, 124, 9, 8, 0.4f}, {191, 86.5f, 2.5f, 2.5f, 0.6f},
    {197.5f, 87, 2.5f, 2.5f, 0.7f}, {297, 133, 5, 7, 0.9f}, {290.5f, 116, 4, 5, 0.7f}, {270, 150, 7, 9, 0.4f}, {100, 126, 7, 6, 0.4f},
};

enum { NO_WALL, AT_BACK, AT_LEFT, AT_RIGHT };
static struct wall_pixel {
    uint8_t wall;
    float x, y;                         /* the place in the frame that is seen there */
    float clean, grain;                 /* how well it reflects, 0..1, and the scratches, around 0 */
    float shift_x, shift_y;             /* what the plate is turned */
    float light[2];                     /* of the two racks of lamps */
    float floor;                        /* how much of the floor is seen */
    float surface;                      /* how bright the plate is */
    float detail;                       /* what is on it, as a part of that */
} pixels[ALL];

static float smooth(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }

/* A number for a plate or a scratch, -1..1, always the same one. */
static float scatter(int32_t a, int32_t b) {
    uint32_t n = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    n = (n ^ n >> 13) * 1274126177u;
    return (float)((n ^ n >> 16) & 0xFFFF) / 32767.5f - 1;
}

/* Where the wall at the back ends in this row, on the left or on the right. */
static float corner(bool right, int32_t y) {
    float part = (float)(y - WALL_TOP) / (WALL_FOOT - WALL_TOP);
    int32_t i = right ? COLUMNS : 0;
    return seams_top[i] + (seams_foot[i] - seams_top[i]) * part;
}

static bool is_steel(uint8_t color) { return (color >= 119 && color <= 158) || (color >= 192 && color <= 198); }

/* Which plate of the wall at the back that is, and where it is on it from left to right, 0..1. */
static int32_t plate_find(int32_t x, int32_t y, float *across) {
    float part = (float)(y - WALL_TOP) / (WALL_FOOT - WALL_TOP), left = 0, right = 0;
    int32_t column = 0, row = 0;
    for (; column < COLUMNS; column++) {
        left = seams_top[column] + (seams_foot[column] - seams_top[column]) * part;
        right = seams_top[column + 1] + (seams_foot[column + 1] - seams_top[column + 1]) * part;
        if ((float)x < right) break;
    }
    while (row < 6 && (float)y >= seams_across[column % 2][row + 1]) row++;
    *across = ((float)x - left) / (right - left);
    return column * 8 + row;
}

/* The lamps in the steel, at `x` along the top of the wall: a streak for each group, and a wide sheen around all of them. */
static float streaks(int32_t side, float x) {
    static const float at[2][3] = {{68, 86, 103}, {255, 237, 220}};
    float sum = 0, around = (x - at[side][1]) / 34;
    for (int32_t i = 0; i < 3; i++) {
        float away = (x - at[side][i]) / 7.5f;
        sum += expf(-away * away);
    }
    return sum + 0.55f * expf(-around * around);
}

/* The bands in a plate, -1..1: `x` is a place along the wall. */
static float bands(float x) { return 0.55f * sinf(x * 0.105f) + 0.45f * sinf(x * 0.243f + 1.3f); }

static void back_wall_pixel(struct wall_pixel *p, int32_t x, int32_t y) {
    float away = (DISTANCE + 2 * BACK) / DISTANCE, across;
    int32_t plate = plate_find(x, y, &across);
    p->wall = AT_BACK;
    p->x = WIDTH / 2 + ((float)x + 0.5f - WIDTH / 2) * away;
    p->y = HORIZON + ((float)y + 0.5f - HORIZON) * away;
    p->shift_x = TURNED * scatter(plate, 1);
    p->shift_y = TURNED * scatter(plate, 2);
    /* The streaks spread a little on the way down, and the plates aren't quite flat. */
    float part = (float)(y - WALL_TOP) / (WALL_FOOT - WALL_TOP), top = WIDTH / 2 + ((float)x - WIDTH / 2) / (1 + 0.12f * part);
    float fades = expf(-(float)(y - WALL_TOP) / LAMPS_FADE) * smooth((float)(y - WALL_TOP + 3) / 10);
    for (int32_t side = 0; side < 2; side++)
        p->light[side] = streaks(side, top + 3 * p->shift_x + 2 * (across - 0.5f)) * fades * (1 + 0.25f * scatter(plate, 3));
    p->floor = expf(-(float)(WALL_FOOT - 1 - y) / FLOOR_FADES);
    p->surface = 1 + BANDS * bands(top + 9 * scatter(plate, 4)) + UNEVEN * scatter(plate, 5);
}

/* `from_edge` is how far it is from the edge of the screen. The way there and back is worked out as mirrors.c does it, for a wall that
   is turned by 50 degrees. */
static void side_wall_pixel(struct wall_pixel *p, int32_t x, int32_t y, bool right, float from_edge) {
    const float OUT = 0.766f, IN = 0.643f, WALL_X = 157;
    float side = right ? 1 : -1, slope = fabsf((float)x + 0.5f - WIDTH / 2) / DISTANCE;
    float z = fmaxf(0, WALL_X / slope - DISTANCE), hits = slope * OUT + IN;
    float way_x = 2 * hits * OUT - slope, way_z = 2 * hits * IN - 1, steps = z / way_z;
    p->wall = right ? AT_RIGHT : AT_LEFT;
    p->x = WIDTH / 2 + side * (WALL_X - steps * way_x);
    p->y = HORIZON + ((float)y + 0.5f - HORIZON) * (DISTANCE + z + steps) / DISTANCE;
    float foot = WALL_FOOT + 13 * (1 - from_edge / 36), top = 49 + from_edge / 2;
    p->shift_y = 1.2f * scatter((int32_t)((float)y - top) / 22, 7);
    float down = ((float)y - top) / (foot - top), aside = (from_edge - 31) / 9;
    p->light[right] = 0.8f * expf(-aside * aside) * expf(-down * 1.9f) * smooth(down * 12);
    p->floor = 0.8f * expf(-fmaxf(0, foot - (float)y) / FLOOR_FADES);
    p->surface = 1 + BANDS * bands(from_edge * 2.2f + 9 * scatter((int32_t)((float)y - top) / 22, 4));
}

static float bright[ALL];               /* the picture; 0 = no steel */

static void groove_pixel(int32_t x, int32_t y) {
    int32_t i = y * WIDTH + x;
    if (pixels[i].wall != AT_BACK) return;
    pixels[i].detail = GROOVE, pixels[i].clean *= 0.5f;
}

/* The grooves between the plates of the wall at the back: each is where the picture is darkest near its place. */
static void grooves_cut(void) {
    enum { NEAR = 2 };
    for (int32_t c = 0; c < COLUMNS; c++)
        for (int32_t k = 1; k < 7 && seams_across[c % 2][k] < WALL_FOOT; k++) {
            int32_t seam = (int32_t)seams_across[c % 2][k], found = seam;
            float part = (float)(seam - WALL_TOP) / (WALL_FOOT - WALL_TOP), least = 1e9f;
            int32_t from = (int32_t)(seams_top[c] + (seams_foot[c] - seams_top[c]) * part) + 1, to = (int32_t)(seams_top[c + 1] + (seams_foot[c + 1] - seams_top[c + 1]) * part);
            for (int32_t y = seam - NEAR; y <= seam + NEAR; y++) {
                float sum = 0;
                for (int32_t x = from + 2; x < to - 2; x++) sum += bright[y * WIDTH + x];
                if (sum < least) least = sum, found = y;
            }
            for (int32_t x = from; x < to; x++) groove_pixel(x, found);
        }
    for (int32_t c = 1; c < COLUMNS; c++) {             /* those that go down are straight lines */
        float least = 1e9f, top = 0, foot = 0;
        for (int32_t k = 0; k < (4 * NEAR + 1) * (4 * NEAR + 1); k++) {
            float t = seams_top[c] + (float)(k % (4 * NEAR + 1)) / 2 - NEAR, f = seams_foot[c] + (float)(k / (4 * NEAR + 1)) / 2 - NEAR, sum = 0;
            for (int32_t y = WALL_TOP + 1; y < WALL_FOOT; y++) sum += bright[y * WIDTH + (int32_t)lroundf(t + (f - t) * (float)(y - WALL_TOP) / (WALL_FOOT - WALL_TOP))];
            if (sum < least) least = sum, top = t, foot = f;
        }
        for (int32_t y = WALL_TOP + 1; y < WALL_FOOT; y++) groove_pixel((int32_t)lroundf(top + (foot - top) * (float)(y - WALL_TOP) / (WALL_FOOT - WALL_TOP)), y);
    }
}

/* How deep a dent is at a distance from its middle, 0..1: its walls are steeper than its ground. */
static float dent_depth(float away) { return smooth((1 - away) / 0.7f); }

static void dents_beat(void) {
    for (size_t k = 0; k < sizeof dents / sizeof *dents; k++)
        for (int32_t i = 0; i < ALL; i++) {
            struct wall_pixel *p = &pixels[i];
            /* Its rim isn't quite round. */
            float x = ((float)(i % WIDTH) + 0.5f - dents[k].x) / dents[k].across, y = ((float)(i / WIDTH) + 0.5f - dents[k].y) / dents[k].down;
            if (!p->wall || fabsf(x) > 1.3f || fabsf(y) > 1.3f) continue;
            float around = atan2f(y, x), rim = 1 + 0.1f * sinf(3 * around + (float)k) + 0.07f * sinf(7 * around + 2 * (float)k), away = hypotf(x, y) / rim;
            const float STEP = 0.12f, BRIGHTEST = 1.4f;
            float slope = away < 1 + STEP && away > 0.01f ? (dent_depth(away + STEP) - dent_depth(fmaxf(0, away - STEP))) / (2 * STEP) : 0;     /* outwards */
            float lit = -slope * y / fmaxf(away, 0.01f) * dents[k].deep;            /* the wall that faces up is the lower one */
            /* The picture has them dark already, all over. So most of what is added is light. */
            p->detail *= (1 + DENTS * (lit > 0 ? lit : 0.5f * lit)) * (1 + 0.2f * dents[k].deep * dent_depth(away));
            p->detail = fminf(p->detail, BRIGHTEST);
            p->light[0] *= fmaxf(0, 1 + 0.8f * lit), p->light[1] *= fmaxf(0, 1 + 0.8f * lit);
            p->shift_x += DENTS_BEND * dents[k].deep * slope * x, p->shift_y += DENTS_BEND * dents[k].deep * slope * y;
        }
}

/* The lines of the brush, finer than the game's pixels: how much light is left in each row of the window. */
enum { FINE = PARTICLE_SCALE };
static float brushed[FINE * HEIGHT][WIDTH];

static void brush(void) {
    for (int32_t v = 0; v < FINE * HEIGHT; v++) {
        int32_t length = 7 + (int32_t)(9 * (1 + scatter(v, 11))), from = (int32_t)(40 * (1 + scatter(v, 12)));
        for (int32_t x = 0; x < WIDTH; x++) {
            float line = 0.5f + 0.5f * scatter((x + from) / length, v * 2 + 1);
            brushed[v][x] = 1 - BRUSH * (0.65f * line * line + 0.35f * (0.5f + 0.5f * scatter(x / 2, v * 2)));
        }
    }
}

static void plates_find(const uint8_t *picture);

/* The arena is loaded; `picture` is all of it without anything in it. */
void steel_begin(const uint8_t *picture) {
    for (int32_t i = 0; i < ALL; i++) {
        gptr rgb = g_robot_palette + 3u * picture[i];
        bright[i] = is_steel(picture[i]) ? (float)(U8(rgb) + U8(rgb + 1) + U8(rgb + 2)) / 189 : 0;
    }
    memset(pixels, 0, sizeof pixels);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            struct wall_pixel *p = &pixels[y * WIDTH + x];
            bool left = (float)x < corner(false, y), right = (float)x > corner(true, y);
            float from_edge = (float)(left ? x : WIDTH - 1 - x), own = bright[y * WIDTH + x], sum = 0;
            if (own <= 0 || (left || right ? (float)y < 49 + from_edge / 2 : y <= WALL_TOP || y >= WALL_FOOT)) continue;
            int32_t count = 0;                          /* how bright it is around it: what is dark is dull */
            for (int32_t v = y - 2; v <= y + 2; v++)
                for (int32_t u = x - 3; u <= x + 3; u++)
                    if (u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT && bright[v * WIDTH + u] > 0) sum += bright[v * WIDTH + u], count++;
            float mean = sum / (float)count;
            p->clean = 0.25f + 0.75f * smooth((mean - 0.2f) / 0.4f);
            if (own < mean - 0.07f) p->clean *= 0.55f;  /* seams and scars */
            p->grain = 0.7f * fmaxf(-1, fminf(1, (own - mean) / 0.08f)) + 0.3f * scatter(x / 9 + y * 57, y);
            if (left || right) side_wall_pixel(p, x, y, right, from_edge);
            else back_wall_pixel(p, x, y);
            /* What is on the plate stands out from the average, */
            p->detail = fmaxf(0.25f, 1 + DETAIL * (own - mean) / mean);
            p->surface *= mean;
            /* and a rough surface scatters what is seen in it. */
            p->shift_x += ROUGH_ASIDE * scatter(x, y * 3 + 1);
            p->shift_y += ROUGH_UP * scatter(x / 2 + 5, y * 3 + 2) * (0.4f + 0.6f * fabsf(scatter(x, y)));
        }
    grooves_cut();
    dents_beat();
    brush();
    plates_find(picture);
}

/* ---- the reflections ------------------------------------------------------------------------------------------------ */

/* The window is drawn 70 times per second, and there are 28000 pixels of steel. So the walls are kept as they are finished: once without any
   robot in them (still), which only changes with the palette and the lamps, and once as they are now (finished). Only where a robot is
   seen in them do they have to be worked out for each frame. */
struct seen { float r, g, b, part; };                   /* colours multiplied by `part` */
static struct seen raw[ALL], spread[ALL];
static struct seen palette[256];
static uint8_t below[ALL];                              /* the arena's picture, of which a little shines through */

/* All pixels of the walls, the place next to each one from where it takes the reflection, and how wide a part of the frame it shows. */
static struct plate { int32_t at, from; float across; } plates[ALL];
static int32_t plate_count;
static int32_t touched[ALL], touched_count;             /* where they aren't as in `still` */
static uint32_t still[HEIGHT * FINE][WIDTH], finished[HEIGHT * FINE][WIDTH];     /* RGBA, 0 = no steel; the lines of the brush are finer than the pixels */
static bool known;                                      /* both are there */

/* A row of the window's picture of the walls, with a colour for each of the frame's columns. */
const uint32_t *steel_row(int32_t v) { return finished[v]; }

static void plates_find(const uint8_t *picture) {
    memcpy(below, picture, sizeof below);
    memset(still, 0, sizeof still);
    memset(finished, 0, sizeof finished);
    memset(raw, 0, sizeof raw);
    memset(spread, 0, sizeof spread);
    plate_count = touched_count = 0;
    known = false;
    for (int32_t i = 0; i < ALL; i++) {
        const struct wall_pixel *p = &pixels[i];
        if (!p->wall) continue;
        const struct wall_pixel *next = i % WIDTH < WIDTH - 1 && p[1].wall == p->wall ? p + 1 : i % WIDTH && p[-1].wall == p->wall ? p - 1 : p;
        int32_t x = i % WIDTH + (int32_t)lroundf(p->shift_x), y = i / WIDTH + (int32_t)lroundf(p->shift_y);
        x = x < 0 ? 0 : x >= WIDTH ? WIDTH - 1 : x, y = y < 0 ? 0 : y >= HEIGHT ? HEIGHT - 1 : y;
        plates[plate_count++] = (struct plate){i, pixels[y * WIDTH + x].wall == p->wall ? y * WIDTH + x : i, fabsf(next->x - p->x)};
    }
}

/* What there is of `colors` around (x, y), `width` pixels wide. */
static struct seen look(const uint8_t *colors, float x, float y, float width) {
    enum { MOST = 5 };
    struct seen sum = {0, 0, 0, 0};
    int32_t across = (int32_t)ceilf(width);
    across = across < 1 ? 1 : across > MOST ? MOST : across;
    for (int32_t k = 0; k < 2 * across; k++) {
        int32_t u = (int32_t)floorf(x + width * (((float)(k / 2) + 0.5f) / (float)across - 0.5f)), v = (int32_t)floorf(y + (k % 2 ? 0.4f : -0.4f));
        uint8_t color = u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT ? colors[v * WIDTH + u] : 0;
        if (color) sum.r += palette[color].r, sum.g += palette[color].g, sum.b += palette[color].b, sum.part++;
    }
    float all = (float)(2 * across);
    return (struct seen){sum.r / all, sum.g / all, sum.b / all, sum.part / all};
}

struct box { int32_t x0, y0, x1, y1; };
static void box_add(struct box *b, int32_t x, int32_t y) {
    if (x < b->x0) b->x0 = x;
    if (y < b->y0) b->y0 = y;
    if (x >= b->x1) b->x1 = x + 1;
    if (y >= b->y1) b->y1 = y + 1;
}

/* The average of `reach` pixels before and after each one in the box, in steps of `step`, but only of the same wall. */
static void average(struct seen *to, const struct seen *from, const struct box *in, int32_t step, int32_t reach) {
    for (int32_t y = in->y0; y < in->y1; y++)
        for (int32_t x = in->x0; x < in->x1; x++) {
            int32_t i = y * WIDTH + x, count = 0, at = step == 1 ? x : y, most = step == 1 ? WIDTH : HEIGHT;
            uint8_t wall = pixels[i].wall;
            if (!wall) continue;
            struct seen sum = {0, 0, 0, 0};
            for (int32_t n = -reach; n <= reach; n++) {
                int32_t j = i + n * step;
                if (at + n < 0 || at + n >= most || pixels[j].wall != wall) continue;
                sum.r += from[j].r, sum.g += from[j].g, sum.b += from[j].b, sum.part += from[j].part, count++;
            }
            float part = 1 / (float)count;
            to[i] = (struct seen){sum.r * part, sum.g * part, sum.b * part, sum.part * part};
        }
}

/* Finish a pixel, in which this is seen, `lit` by the two racks. */
static void finish(uint32_t to[HEIGHT * FINE][WIDTH], int32_t i, const struct seen *s, const float lit[2]) {
    enum { FLOOR_COLOR = 102, LAMP_COLOR = 223 };
    const struct wall_pixel *p = &pixels[i];
    const struct seen floor = palette[FLOOR_COLOR], lamp = palette[LAMP_COLOR], *own = &palette[below[i]];
    float well = p->clean * (1 + GRAIN * p->grain);

    /* the plate, the floor in it, the robots in front of that, and the light of the lamps on top */
    const struct seen tint = {0.92f, 1.03f, 1.12f, 1};  /* cool, and the lines of the brush take some light away */
    float part = fminf(1, FLOOR * p->floor * well), robot = fminf(1, ROBOTS * well), keeps = 1 - robot * s->part;
    float plate = p->surface * p->detail * SURFACE * (1 - part), seen = robot * fminf(1.2f, 0.35f + 0.65f * p->detail);
    float light = fminf(0.8f, LAMPS * (p->light[0] * lit[0] + p->light[1] * lit[1]) * well * (1 - 0.8f * s->part)), rest = 1 - light;
    float through = (1 - SURFACE) * (1 - part) * keeps * rest, opacity = 1 - through;
    float r = fminf(opacity, lamp.r * light + ((lamp.r * tint.r * plate + floor.r * part) * keeps + s->r * seen) * rest);
    float g = fminf(opacity, lamp.g * light + ((lamp.g * tint.g * plate + floor.g * part) * keeps + s->g * seen) * rest);
    float b = fminf(opacity, lamp.b * light + ((lamp.b * tint.b * plate + floor.b * part) * keeps + s->b * seen) * rest);
    for (int32_t k = 0; k < FINE; k++) {
        float full = 255 * brushed[i / WIDTH * FINE + k][i % WIDTH], shines = 255 * through;
        to[i / WIDTH * FINE + k][i % WIDTH] = (uint32_t)(r * full + own->r * shines) | (uint32_t)(g * full + own->g * shines) << 8 | (uint32_t)(b * full + own->b * shines) << 16 | 0xFF000000u;
    }
}

/* Returns whether the palette or the light has changed. */
static bool light_changed(float lit[2]) {
    static uint8_t last[256][3];
    static float last_lit[2];
    uint8_t now[256][3];
    lit[0] = 1 - lamps_missing(true), lit[1] = 1 - lamps_missing(false);
    for (int32_t i = 0; i < 256; i++) vga_palette_get(i, &now[i][0], &now[i][1], &now[i][2]);
    if (known && !memcmp(now, last, sizeof last) && lit[0] == last_lit[0] && lit[1] == last_lit[1]) return false;
    memcpy(last, now, sizeof last);
    last_lit[0] = lit[0], last_lit[1] = lit[1];
    for (int32_t i = 0; i < 256; i++) palette[i] = (struct seen){(float)now[i][0] / 63, (float)now[i][1] / 63, (float)now[i][2] / 63, 1};
    return true;
}

/* Work out what the walls look like with the reflections of `colors`, of which 0 is nothing. */
void steel_reflect(const uint8_t *colors) {
    static uint8_t last[ALL];
    static struct box used;                             /* where `raw` isn't empty */
    const struct box NOTHING = {WIDTH, HEIGHT, 0, 0};
    const struct seen EMPTY = {0, 0, 0, 0};
    float lit[2];
    if (light_changed(lit)) {
        for (int32_t k = 0; k < plate_count; k++) finish(still, plates[k].at, &EMPTY, lit);
        memcpy(finished, still, sizeof finished);
    } else {
        if (!memcmp(last, colors, sizeof last)) return;
        for (int32_t k = 0; k < touched_count; k++)
            for (int32_t n = 0; n < FINE; n++) finished[touched[k] / WIDTH * FINE + n][touched[k] % WIDTH] = still[touched[k] / WIDTH * FINE + n][touched[k] % WIDTH];
    }
    known = true;
    memcpy(last, colors, sizeof last);
    touched_count = 0;

    struct box robots = NOTHING, in = NOTHING;
    for (int32_t y = 0; y < HEIGHT; y++) {
        const uint8_t *row = colors + y * WIDTH;
        int32_t x0 = 0, x1 = WIDTH;
        while (x0 < WIDTH && !row[x0]) x0++;
        if (x0 == WIDTH) continue;
        while (!row[x1 - 1]) x1--;
        box_add(&robots, x0, y), box_add(&robots, x1 - 1, y);
    }
    for (int32_t y = used.y0; y < used.y1; y++) {
        memset(&raw[y * WIDTH + used.x0], 0, (size_t)(used.x1 - used.x0) * sizeof *raw);
        memset(&spread[y * WIDTH + used.x0], 0, (size_t)(used.x1 - used.x0) * sizeof *spread);
    }
    used = (struct box){0, 0, 0, 0};
    if (robots.x0 >= robots.x1) return;
    const float BESIDE = 4;
    for (int32_t k = 0; k < plate_count; k++) {
        int32_t i = plates[k].at;
        const struct wall_pixel *p = &pixels[i];
        if (p->x < (float)robots.x0 - BESIDE || p->x > (float)robots.x1 + BESIDE || p->y < (float)robots.y0 - BESIDE || p->y > (float)robots.y1 + BESIDE) continue;
        raw[i] = look(colors, p->x, p->y, plates[k].across);
        if (raw[i].part > 0) box_add(&in, i % WIDTH, i / WIDTH);
    }
    if (in.x0 >= in.x1) return;
    in.x0 = in.x0 > 2 * SPREADS_ASIDE ? in.x0 - 2 * SPREADS_ASIDE : 0, in.x1 = in.x1 + 2 * SPREADS_ASIDE < WIDTH ? in.x1 + 2 * SPREADS_ASIDE : WIDTH;
    in.y0 = in.y0 > 2 * SPREADS_UP ? in.y0 - 2 * SPREADS_UP : 0, in.y1 = in.y1 + 2 * SPREADS_UP < HEIGHT ? in.y1 + 2 * SPREADS_UP : HEIGHT;
    used = in;
    for (int32_t pass = 0; pass < 2; pass++) {
        average(spread, raw, &in, 1, SPREADS_ASIDE);
        average(raw, spread, &in, WIDTH, SPREADS_UP);
    }
    for (int32_t k = 0; k < plate_count; k++) {
        const struct seen *s = &raw[plates[k].from];
        if (s->part <= 0) continue;
        finish(finished, plates[k].at, s, lit);
        touched[touched_count++] = plates[k].at;
    }
}
