/* The shadows that robots leave behind in some moves, such as Jaguar's leap, or when they are thrown. Not part of the original.
 *
 * The game leaves the robot's shape behind in every third frame (make_afterimage in animate.c), and darkens what is below it with one
 * of four tables, the next one after every three frames (afterimage_frame in objects.c). So single shapes with hard edges are seen,
 * which get brighter in steps.
 *
 * Here the robot leaves its shape in every frame, and many more on the way from each to the next: they move with the middle of the
 * robot, turn with it, and one pose becomes the other. It leaves as many on each pixel of its way, whether it is fast or slow. How many of them cover
 * a place is added up, and only then becomes a shade, so that they melt into each other. They fade with the time, not with the frames.
 *
 * Only the window shows them, in a frame that is put together from its parts (glide.c). The game's own shadows stay in its frame, but
 * don't become a part. The fight itself never sees any of this. */
#include <math.h>

#include "glow.h"
#include "har.h"
#include "particles.h"
#include "runtime.h"
#include "trail.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE, SIDES = 2 };
enum { SHAPE_WIDTH = 200, SHAPE_HEIGHT = 200 };         /* larger pictures are cut off */
enum { MIRROR = 1, FLIP = 4 };                          /* the flags they are drawn with */
enum { BEST_SHADOWS = 3 };                              /* the game, too, shows its own only with these */
enum { FRAMES = 16 };                                   /* so many of the last frames are kept: more than LASTS */

#define LASTS 14.0                      /* frames until one has faded; the game's take 12 */
#define COMES 1.0                       /* frames until it is there, or in slow motion it would run ahead of the robot */
#define DARKEST 0.8                     /* how much darker it gets at most, 0..1 */
#define DENSITY 0.36                    /* how fast it gets there, the more shapes lie over each other */
#define SPACING 8.0                     /* pixels in which a robot leaves as much as one whole shape, */
#define CLOSE 2.5                       /* in many thin ones that are so far apart at most */
#define TALL 1.2                        /* a pixel is so many times as high as it is wide */
#define FARTHEST 70.0                   /* pixels in a frame: more is no movement */
#define HALF_TURN 3.14159265358979
#define TURNS_MOST (HALF_TURN / 3)      /* the same for turning */

/* The shape of a robot: which pixels of a rectangle of the frame it covers. */
struct shape {
    int32_t x, y, width, height;
    double middle_x, middle_y;
    double angle, longish;              /* which way it lies, and how clearly: 0 = as wide as it is high .. 1 = a line */
    uint8_t solid[SHAPE_HEIGHT][SHAPE_WIDTH];
};
/* A frame in which a robot has left some: how many of them cover each place. */
struct moment {
    bool there;
    uint32_t frame;
    struct shape shape;
    int32_t x0, y0, x1, y1;             /* the part of `covered` that isn't 0 */
    float covered[HEIGHT][WIDTH];
};
static struct moment moments[SIDES][FRAMES];            /* by the number of the frame % FRAMES */
static struct { bool there; gptr sprite; int32_t x, y; uint32_t flags; } noted[SIDES];      /* in the frame that is drawn now */
static uint32_t frame_shown = FRAMES;                   /* its number */

void trail_clear(void) {
    memset(noted, 0, sizeof noted);
    for (uint32_t side = 0; side < SIDES; side++)
        for (uint32_t i = 0; i < FRAMES; i++) moments[side][i].there = false;
}

/* ---- the robots -------------------------------------------------------------------------------------------- */

/* The script of a robot says that it leaves shadows behind in this frame. */
void trail_leave(uint32_t side, gptr sprite, int32_t x, int32_t y, uint32_t flags) {
    if (!particles_smooth() || (U16(g_options) >> 2 & 3) != BEST_SHADOWS) return;
    noted[side].there = true;
    trail_shown_as(side, sprite, x, y, flags);
}

/* The robot is drawn like this now. If it leaves shadows they are of this picture, which can be another one than the game's: poses.c. */
void trail_shown_as(uint32_t side, gptr sprite, int32_t x, int32_t y, uint32_t flags) {
    if (!noted[side].there) return;
    noted[side].sprite = sprite;
    noted[side].x = x;
    noted[side].y = y;
    noted[side].flags = flags;
}

/* Whether there are any to be seen. */
bool trail_there(void) {
    for (uint32_t side = 0; side < SIDES; side++) {
        if (noted[side].there) return true;
        for (uint32_t i = 0; i < FRAMES; i++)
            if (moments[side][i].there && frame_shown - moments[side][i].frame <= (uint32_t)LASTS) return true;
    }
    return false;
}

/* ---- shapes ------------------------------------------------------------------------------------------------- */

/* Which pixels a sprite covers: see draw_runs in sprite.c. */
static bool shape_read(struct shape *s, gptr sprite, int32_t x, int32_t y, uint32_t flags) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t row = 0, column = 0;
    s->width = I16(sprite + SPRITE_WIDTH), s->height = I16(sprite + SPRITE_HEIGHT);
    if (!data || s->width <= 0 || s->height <= 0) return false;
    s->x = flags & MIRROR ? x + 1 - I16(sprite + SPRITE_X) - s->width : x + I16(sprite + SPRITE_X);
    s->y = flags & FLIP ? y - I16(sprite + SPRITE_Y) - s->height + 1 : y + I16(sprite + SPRITE_Y);
    if (s->width > SHAPE_WIDTH) s->width = SHAPE_WIDTH;
    if (s->height > SHAPE_HEIGHT) s->height = SHAPE_HEIGHT;
    memset(s->solid, 0, sizeof s->solid);
    for (uint32_t at = 0; at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) column = (int32_t)n;
        if (code == ROW) row = (int32_t)n, column = 0;
        if (code != PIXELS) continue;
        int32_t v = flags & FLIP ? s->height - 1 - row : row;
        for (int32_t i = column; i < column + (int32_t)n && i < s->width; i++)
            if (v >= 0 && v < s->height) s->solid[v][flags & MIRROR ? s->width - 1 - i : i] = 1;
        at += n;
    }

    double count = 0, x1 = 0, y1 = 0, xx = 0, yy = 0, xy = 0;
    for (int32_t v = 0; v < s->height; v++)
        for (int32_t u = 0; u < s->width; u++) {
            double across = u + 0.5, down = (v + 0.5) * TALL;
            if (!s->solid[v][u]) continue;
            count++;
            x1 += across, y1 += down, xx += across * across, yy += down * down, xy += across * down;
        }
    if (!count) return false;
    x1 /= count, y1 /= count;
    xx = xx / count - x1 * x1, yy = yy / count - y1 * y1, xy = xy / count - x1 * y1;
    s->middle_x = s->x + x1;
    s->middle_y = s->y + y1 / TALL;
    s->angle = atan2(2 * xy, xx - yy) / 2;
    s->longish = xx + yy > 0 ? hypot(xx - yy, 2 * xy) / (xx + yy) : 0;
    return true;
}

/* How far a robot has turned from a to b. Which end is which can't be seen, so it is less than a quarter; what has no clear direction
   doesn't turn. */
static double turned(const struct shape *a, const struct shape *b) {
    const double UNCLEAR = 0.3, CLEAR = 0.55;
    double by = remainder(b->angle - a->angle, HALF_TURN), clear = (fmin(a->longish, b->longish) - UNCLEAR) / (CLEAR - UNCLEAR);
    if (clear <= 0 || fabs(by) > TURNS_MOST) return 0;
    return clear < 1 ? by * clear : by;
}

/* A shape with its middle at (x, y), and turned. */
struct placed { const struct shape *shape; float x, y, along, across; };
static struct placed place(const struct shape *s, double x, double y, double by) {
    return (struct placed){s, (float)x, (float)y, (float)cos(by), (float)sin(by)};
}

/* Whether it has anything at the middle of a pixel, 0 or 1. */
static inline float covers(const struct placed *p, int32_t x, int32_t y) {
    const struct shape *s = p->shape;
    float u = (float)x + 0.5f - p->x, v = ((float)y + 0.5f - p->y) * (float)TALL;
    float column = (float)s->middle_x + u * p->along + v * p->across - (float)s->x;
    float row = (float)s->middle_y + (v * p->along - u * p->across) / (float)TALL - (float)s->y;
    return column >= 0 && row >= 0 && column < (float)s->width && row < (float)s->height ? s->solid[(int32_t)row][(int32_t)column] : 0;
}

/* How far from its middle a shape reaches. */
static double reach(const struct shape *s) {
    double x = fmax(s->middle_x - s->x, s->x + s->width - s->middle_x), y = fmax(s->middle_y - s->y, s->y + s->height - s->middle_y);
    return hypot(x, y * TALL);
}

/* ---- from one frame to the next ----------------------------------------------------------------------------- */

static void grow(struct moment *m, int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    if (x0 < m->x0) m->x0 = x0;
    if (y0 < m->y0) m->y0 = y0;
    if (x1 > m->x1) m->x1 = x1;
    if (y1 > m->y1) m->y1 = y1;
}

/* All shapes on the way from the frame a to the next one, b. Each belongs to both, the more the closer it is, so that they fade
   evenly from one end to the other. */
static void way_add(struct moment *a, struct moment *b) {
    enum { MOST = 40 };
    const double LEAST = 0.2;                           /* a robot that doesn't move leaves this much of one in each frame */
    const double TURNING = 0.6;                         /* so far from the middle, as a part of all of it, SPACING counts when it turns */
    const struct shape *from = &a->shape, *to = &b->shape;
    double x = to->middle_x - from->middle_x, y = to->middle_y - from->middle_y, by = turned(from, to), far = fmax(reach(from), reach(to));
    double moves = hypot(x, y * TALL), turns = fabs(by) * far;
    int32_t count = (int32_t)fmin(fmax(ceil((moves + turns) / CLOSE), 1), MOST);
    float each = (float)(fmax((moves + turns * TURNING) / SPACING, LEAST) / count);
    for (int32_t k = 0; k < count; k++) {
        double part = (k + 0.5) / count, middle_x = from->middle_x + x * part, middle_y = from->middle_y + y * part;
        struct placed first = place(from, middle_x, middle_y, by * part), second = place(to, middle_x, middle_y, by * (part - 1));
        int32_t x0 = (int32_t)fmax(0, floor(middle_x - far)), x1 = (int32_t)fmin(WIDTH, ceil(middle_x + far));
        int32_t y0 = (int32_t)fmax(0, floor(middle_y - far / TALL)), y1 = (int32_t)fmin(HEIGHT, ceil(middle_y + far / TALL));
        if (x0 >= x1 || y0 >= y1) continue;
        grow(a, x0, y0, x1, y1);
        grow(b, x0, y0, x1, y1);
        float late = (float)part, early = 1 - late;
        for (int32_t v = y0; v < y1; v++)
            for (int32_t u = x0; u < x1; u++) {
                float c = (covers(&first, u, v) * early + covers(&second, u, v) * late) * each;
                a->covered[v][u] += c * early;
                b->covered[v][u] += c * late;
            }
    }
}

/* The frame goes to the screen now, with the shapes that have been left behind in it. */
void trail_frame_shown(void) {
    frame_shown++;
    for (uint32_t side = 0; side < SIDES; side++) {
        struct moment *m = &moments[side][frame_shown % FRAMES], *before = &moments[side][(frame_shown - 1) % FRAMES];
        m->there = noted[side].there && shape_read(&m->shape, noted[side].sprite, noted[side].x, noted[side].y, noted[side].flags);
        noted[side].there = false;
        if (!m->there) continue;
        m->frame = frame_shown;
        m->x0 = WIDTH, m->y0 = HEIGHT, m->x1 = m->y1 = 0;
        memset(m->covered, 0, sizeof m->covered);
        if (!before->there || before->frame != frame_shown - 1) continue;
        if (hypot(m->shape.middle_x - before->shape.middle_x, m->shape.middle_y - before->shape.middle_y) <= FARTHEST) way_add(before, m);
    }
}

/* ---- the window ---------------------------------------------------------------------------------------------- */

/* How much is left after so many frames, 0..1. */
static double left_after(double age) {
    if (age <= 0 || age >= LASTS) return 0;
    double part = 1 - age / LASTS;
    return part * part * (3 - 2 * part) * fmin(age / COMES, 1);
}

/* How dark each pixel of the frame is, at its middle. */
struct shades { int32_t x0, y0, x1, y1; float dark[HEIGHT][WIDTH]; };

/* `frames` have gone by since the frame that is shown came. */
static bool shades_now(struct shades *s, double frames) {
    struct { const struct moment *m; float part; } seen[SIDES * FRAMES];
    int32_t count = 0;
    s->x0 = WIDTH, s->y0 = HEIGHT, s->x1 = s->y1 = 0;
    for (uint32_t side = 0; side < SIDES; side++)
        for (uint32_t i = 0; i < FRAMES; i++) {
            const struct moment *m = &moments[side][i];
            double part = m->there ? left_after(frame_shown - m->frame + frames) : 0;
            if (part <= 0 || m->x0 >= m->x1) continue;
            seen[count].m = m;
            seen[count++].part = (float)(part * DENSITY);
            if (m->x0 < s->x0) s->x0 = m->x0;
            if (m->y0 < s->y0) s->y0 = m->y0;
            if (m->x1 > s->x1) s->x1 = m->x1;
            if (m->y1 > s->y1) s->y1 = m->y1;
        }
    for (int32_t y = s->y0; y < s->y1; y++) memset(&s->dark[y][s->x0], 0, (size_t)(s->x1 - s->x0) * sizeof s->dark[0][0]);
    for (int32_t i = 0; i < count; i++)
        for (int32_t y = seen[i].m->y0; y < seen[i].m->y1; y++)
            for (int32_t x = seen[i].m->x0; x < seen[i].m->x1; x++) s->dark[y][x] += seen[i].m->covered[y][x] * seen[i].part;
    for (int32_t y = s->y0; y < s->y1; y++)
        for (int32_t x = s->x0; x < s->x1; x++)
            if (s->dark[y][x] > 0) s->dark[y][x] = (float)DARKEST * (1 - expf(-s->dark[y][x]));
    return count;
}

/* Around a place in steps of 1/N: the two pixels whose middles it is between, and how far it is from the first one, in steps of 1/(2 N). */
struct between { int32_t a, b, part; };
static struct between between(int32_t at, int32_t from, int32_t to) {
    int32_t steps = 2 * at + 1 + N, first = steps / (2 * N) - 1;           /* from the middle of the pixel before the first one on */
    return (struct between){first < from ? from : first, first + 1 < to ? first + 1 : to - 1, steps % (2 * N)};
}

/* Darken a pixel of the window by `part`/256, towards `darkest`: red and blue at once, and green. */
static inline uint32_t darker(uint32_t color, uint32_t darkest, uint32_t part) {
    uint32_t red_blue = ((color & 0xFF00FF) * (256 - part) + (darkest & 0xFF00FF) * part) >> 8 & 0xFF00FF;
    uint32_t green = ((color & 0xFF00) * (256 - part) + (darkest & 0xFF00) * part) >> 8 & 0xFF00;
    return red_blue | green | (color & 0xFF000000u);
}

/* The darkest of the arena's colours as they are now: a flash lights it up, too, and so the shadows. */
static uint32_t darkest_color(void) {
    enum { FIRST = 96, LAST = 199 };                    /* the ones before are the robots', and those after the effects' */
    uint32_t least = UINT32_MAX, color = 0;
    for (int i = FIRST; i <= LAST; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        if (r + g + b >= least) continue;
        least = r + g + b;
        color = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16;
    }
    return color;
}

static struct shades now;               /* what trail_draw has drawn, */
static bool any;                        /* if there was anything */
static uint32_t darkest;

/* Darken the window's pixels from (x0, y0) to (x1, y1), with the frame's corner at (left, top); all in steps of 1/N. With `solid`, which
   has a row of `width` for each pixel of the frame from (x0, y0) on, only where that isn't 0. */
static void darken(uint32_t *window, int32_t left, int32_t top, int32_t x0, int32_t y0, int32_t x1, int32_t y1, const uint8_t *solid, int32_t width) {
    enum { ONE = 1 << 16, FULL = 2 * N };
    static struct between columns[WIDTH * N];
    int32_t from = x0, to = x1;
    if (from < now.x0 * N) from = now.x0 * N;
    if (from < -left) from = -left;
    if (to > now.x1 * N) to = now.x1 * N;
    if (to > WIDTH * N - left) to = WIDTH * N - left;
    for (int32_t u = from; u < to; u++) columns[u] = between(u, now.x0, now.x1);
    for (int32_t v = y0; v < y1 && from < to; v++) {
        uint32_t row[WIDTH];                            /* how dark this line is at the middle of each pixel, of ONE */
        if (v < now.y0 * N || v >= now.y1 * N || v + top < 0 || v + top >= HEIGHT * N) continue;
        struct between y = between(v, now.y0, now.y1);
        float lower = (float)y.part * ONE / FULL, upper = ONE - lower;
        int32_t first = columns[from].a, last = columns[to - 1].b;
        for (int32_t x = first; x <= last; x++) row[x] = (uint32_t)(now.dark[y.a][x] * upper + now.dark[y.b][x] * lower);
        uint32_t *line = window + (v + top) * WIDTH * N + left;
        uint8_t *glow = glow_layer + (v + top) * WIDTH * N + left;
        const uint8_t *shown = solid ? solid + (v - y0) / N * width : 0;
        for (int32_t u = from; u < to; u++) {
            const struct between *x = &columns[u];
            uint32_t part = (row[x->a] * (uint32_t)(FULL - x->part) + row[x->b] * (uint32_t)x->part) / (FULL * ONE / 256);
            if (!part || (shown && !shown[(u - x0) / N])) continue;
            line[u] = darker(line[u], darkest, part);
            if (glow[u]) glow[u] = (uint8_t)(glow[u] * (256 - part) >> 8);
        }
    }
}

/* Darken what is in the window so far. `frames` have gone by since the one that is shown came; it is less than 0 if the window is
   behind it. */
void trail_draw(uint32_t *window, int32_t left, int32_t top, double frames) {
    any = shades_now(&now, frames);
    if (!any) return;
    darkest = darkest_color();
    darken(window, left, top, now.x0 * N, now.y0 * N, now.x1 * N, now.y1 * N, 0, 0);
}

/* A shadow on the ground has just been drawn over that, with the colours of the ground, at (x, y) of the frame in steps of 1/N: darken
   it, too, where it is `solid`. */
void trail_over_shadow(uint32_t *window, int32_t left, int32_t top, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    if (any) darken(window, left, top, x, y, x + width * N, y + height * N, solid, width);
}

/* The window's picture is put together anew. */
void trail_picture_begin(void) { any = false; }
