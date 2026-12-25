/* What the hidden opponent Ice is made of: see elements.c. Not part of the original.
 *
 * It is the material of the spheres in the Ice Pit (pearl.c): what is behind it, seen through ice with streaks, the frame around it,
 * reflected at its edges, and a shine whose colour depends on the angle. Its relief bends what is seen through it as the walls of the Ice
 * Pit bend their reflections (mirrors.c): by its slopes, and each part shows it a little beside the next one.
 *
 * Ice can have several shadows, and the light of the room changes with nearly every picture of the window, so it has to be quick. What a
 * step of the window shows is a sum: so much of what is behind, so much of what is reflected and so much of the light. How much, and
 * where these are, depends only on the robot's picture. So that is found once, on several cores (shape_find), and kept for a while (shape_of), as the same
 * picture is shown for several frames and comes back again; and only the sums are made each time (ice_draw). */
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>

#include "elements.h"
#include "glow.h"
#include "guest.h"
#include "newsphoto.h"
#include "particles.h"
#include "pearl.h"
#include "runtime.h"

enum { WIDTH = EL_WIDTH, HEIGHT = EL_HEIGHT, N = PARTICLE_SCALE };

#define THICK 6.0f                      /* pixels: how far its slopes bend what is seen through it, */
#define SHIFTS 11.0f                    /* and how far the height of its relief moves that */
#define MOST_BENT 9.0f
#define MILK_DARK 0.02f                 /* how little it lets through where the robot is darkest and brightest, */
#define MILK_BRIGHT 0.40f
#define STREAKS 0.45f                   /* and what its streaks add */
#define DEEP 0.36f                      /* how bright what is seen through it is where the robot is darkest */
#define BENDS_STREAKS 0.10f             /* how much its slopes bend them: 1 = as on a ball */

/* ---- the shape --------------------------------------------------------------------------------------------------- */

/* A step that it covers. Places are in pixels from that of the step. */
struct step {
    int16_t u, v;                       /* from the corner of the figure's box */
    struct { int8_t left, right, middle_x, middle_y, above, below; } behind;            /* the four places that are seen through it */
    struct { int8_t x, y; } reflected;
    float covers;
    float through, through_blue, mirror, light[3];      /* how much of each is in its colour */
};
struct shape {
    struct step *steps;
    int32_t room;
    struct { int32_t from, count; } rows[HEIGHT];       /* of pixels, from the top of its box on */
    int32_t row_count;
    bool near[HEIGHT][WIDTH];
    uint32_t used;                      /* when, 0 = never */
    /* what it was made of */
    int32_t width, height, from_x, from_y, edges;
    bool mirrored;
    uint8_t own[EL_ALL];
};
enum { SHAPES = 24 };
static struct shape shapes[SHAPES];

static float at_most(float v, float most) { return v < -most ? -most : v > most ? most : v; }
static int8_t from(float place, int32_t pixel) { return (int8_t)(ice_floor(place) - pixel); }

/* atanf to about 0.00001, but several times as fast. */
static float angle_of(float slope) {
    float far = fabsf(slope), v = far > 1 ? 1 / far : far, two = v * v;
    float angle = v * (0.9998660f + two * (-0.3302995f + two * (0.1801410f + two * (-0.0851330f + two * 0.0208351f))));
    if (far > 1) angle = 1.5707963f - angle;
    return slope < 0 ? -angle : angle;
}

/* The ice at a step. */
static void step_find(struct step *to, const struct figure *f, int32_t u, int32_t v, const struct surface *p) {
    enum { SIZE = 40 /* pixels, about half a robot */, APART = 60 /* of the way around a sphere, for its streaks */ };
    float x = ((float)u + 0.5f) / N, y = ((float)v + 0.5f) / N;
    float length = sqrtf(p->slope_x * p->slope_x + p->slope_y * p->slope_y + 1), nx = -p->slope_x / length, ny = -p->slope_y / length, nz = 1 / length;
    float across = (x - (float)f->x) / SIZE, down = (y - (float)f->y) / SIZE;           /* from where it stands, so that nothing swims */
    if (f->mirrored) across = -across;
    struct ice_point ice = ice_turned(nx, ny, nz);
    ice.phase = 0.45f + 0.25f * (1 - nz) + 0.05f * down;                               /* it has too many slopes for all of a pearl's colours: only the blue ones */
    ice.spark = fminf(1, 1.6f * ice.spark);
    ice.bright *= 1.05f;
    float bright = p->light * p->light * (3 - 2 * p->light);
    float row = (down + 3) * (ICE_ROWS - 1) / 4;
    row = row < 0 ? 0 : row > ICE_ROWS - 1 ? ICE_ROWS - 1 : row;
    float streak = ice_streak(BENDS_STREAKS * angle_of(f->mirrored ? p->slope_x : -p->slope_x) / 6.2831853f * ICE_AROUND + across * APART, row);
    float milk = MILK_DARK + (MILK_BRIGHT - MILK_DARK) * bright + STREAKS * streak * (0.35f + 0.65f * bright);
    struct ice_mixture m = ice_mixture(&ice, streak, milk);
    float deep = DEEP + (1 - DEEP) * bright;
    to->through = m.through * deep / 4;                 /* there are four of them */
    to->through_blue = m.through * (0.35f + 0.75f * deep) / 4;                         /* the deeper, the bluer */
    to->mirror = m.reflected;
    to->light[0] = m.light.r, to->light[1] = m.light.g, to->light[2] = m.light.b;

    int32_t pixel_x = u / N, pixel_y = v / N;
    float bent_x = x + at_most(-THICK * nx + SHIFTS * p->height, MOST_BENT), bent_y = y + at_most(-THICK * ny + SHIFTS * 0.6f * p->height, MOST_BENT), far = 8 + 60 * (1 - nz);
    to->behind.left = from(bent_x - ICE_BLURS, pixel_x), to->behind.right = from(bent_x + ICE_BLURS, pixel_x), to->behind.middle_x = from(bent_x, pixel_x);
    to->behind.above = from(bent_y - ICE_BLURS, pixel_y), to->behind.below = from(bent_y + ICE_BLURS, pixel_y), to->behind.middle_y = from(bent_y, pixel_y);
    to->reflected.x = from(x + nx * far, pixel_x), to->reflected.y = from(y + ny * far, pixel_y);
}

/* The steps of a row of pixels: for each pixel of the figure and those next to it, where alone it can be seen. */
static struct { struct shape *shape; const struct figure *figure; SDL_AtomicInt next; } work;
static void row_find(struct shape *s, const struct figure *f, int32_t row) {
    struct steps box = steps_of(f);
    int32_t y = box.top / N + row;
    struct step *to = s->steps + s->rows[row].from;
    for (int32_t v = y * N; v < (y + 1) * N; v++)
        for (int32_t u = box.left; u < box.right; u++) {
            if (!s->near[y][u / N]) {
                u |= N - 1;                             /* on to the next pixel */
                continue;
            }
            struct surface p;
            float covers = surface_at(f, u, v, &p);
            if (covers <= 0 && !f->own[y * WIDTH + u / N]) continue;
            memset(to, 0, sizeof *to);
            if (covers > 0) step_find(to, f, u, v, &p);
            to->u = (int16_t)(u - f->left * N), to->v = (int16_t)(v - f->top * N);
            to->covers = covers;
            to++;
        }
    s->rows[row].count = (int32_t)(to - s->steps) - s->rows[row].from;
}
static int rows_find(void *unused) {
    (void)unused;
    for (int32_t row; (row = SDL_AddAtomicInt(&work.next, 1)) < work.shape->row_count;) row_find(work.shape, work.figure, row);
    return 0;
}

static bool shape_find(struct shape *s, const struct figure *f) {
    enum { HELPERS = 5 };
    struct steps box = steps_of(f);
    int32_t top = box.top / N, room = 0;
    memset(s->near, 0, sizeof s->near);
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++)
            for (int32_t k = 0; k < 9 && f->own[y * WIDTH + x]; k++) {
                int32_t cx = x + k % 3 - 1, cy = y + k / 3 - 1;
                if (cx >= 0 && cy >= 0 && cx < WIDTH && cy < HEIGHT) s->near[cy][cx] = true;
            }
    s->row_count = box.bottom / N - top;
    for (int32_t row = 0; row < s->row_count; row++) {
        s->rows[row].from = room, s->rows[row].count = 0;
        for (int32_t x = 0; x < WIDTH; x++) room += s->near[top + row][x] * N * N;
    }
    if (room > s->room) {
        free(s->steps);
        s->room = 0;
        s->steps = malloc((size_t)room * sizeof *s->steps);
        if (!s->steps) return false;
        s->room = room;
    }
    surface_find(f);
    work.shape = s, work.figure = f;
    SDL_SetAtomicInt(&work.next, 0);
    SDL_Thread *helpers[HELPERS];
    int32_t count = SDL_GetNumLogicalCPUCores() - 1;
    count = count > HELPERS ? HELPERS : count;
    for (int32_t i = 0; i < count; i++) helpers[i] = SDL_CreateThread(rows_find, "ice", NULL);
    rows_find(0);
    for (int32_t i = 0; i < count; i++) SDL_WaitThread(helpers[i], NULL);       /* does nothing for one that didn't start */
    return true;
}

static bool is_made_of(const struct shape *s, const struct figure *f, int32_t edges) {
    if (!s->used || s->width != f->right - f->left || s->height != f->bottom - f->top || s->from_x != f->left - f->x || s->from_y != f->top - f->y) return false;
    if (s->mirrored != f->mirrored || s->edges != edges) return false;
    for (int32_t y = 0; y < s->height; y++)
        if (memcmp(s->own + y * s->width, f->own + (f->top + y) * WIDTH + f->left, (size_t)s->width)) return false;
    return true;
}

/* That of a figure. The one that hasn't been used for the longest time makes room for it. */
static const struct shape *shape_of(const struct figure *f) {
    static uint32_t time;
    int32_t edges = (f->left == 0) | (f->right == WIDTH) << 1 | (f->top == 0) << 2 | (f->bottom == HEIGHT) << 3;        /* of the screen: there it isn't round */
    struct shape *oldest = shapes;
    time++;
    for (struct shape *s = shapes; s < shapes + SHAPES; s++) {
        if (is_made_of(s, f, edges)) {
            s->used = time;
            return s;
        }
        if (s->used < oldest->used) oldest = s;
    }
    struct shape *s = oldest;
    s->used = 0;
    if (!shape_find(s, f)) return 0;
    s->used = time;
    s->width = f->right - f->left, s->height = f->bottom - f->top;
    s->from_x = f->left - f->x, s->from_y = f->top - f->y;
    s->mirrored = f->mirrored, s->edges = edges;
    for (int32_t y = 0; y < s->height; y++) memcpy(s->own + y * s->width, f->own + (f->top + y) * WIDTH + f->left, (size_t)s->width);
    return s;
}

/* ---- the window ------------------------------------------------------------------------------------------------- */

typedef float rgb __attribute__((vector_size(16)));     /* red, green, blue and nothing */

static rgb rgb_of(struct ice_color c) { return (rgb){c.r, c.g, c.b, 0}; }
static int32_t within(int32_t v, int32_t least, int32_t end) { return v < least ? least : v >= end ? end - 1 : v; }
static uint32_t byte(float v) { return v <= 0 ? 0 : v >= 1 ? 255 : (uint32_t)(v * 255); }

/* Draw a figure with the corner of the `frame` at (left, top) of the window, in steps of 1/N. With a `menu` only where that isn't, nor anything
   in front of the figure. After ice_prepare(). */
void ice_draw(const struct figure *f, const uint8_t *frame, uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    enum { OF_ROBOT = 49 /* one of its colours */ };
    const struct shape *s = shape_of(f);
    if (!s) return;                                     /* no memory: it looks as in the original */
    rgb seen[256], colors[256], light = rgb_of(ice_white());
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        colors[i] = (rgb){r / 63.0f, g / 63.0f, b / 63.0f, 0};
        seen[i] = rgb_of(ice_seen((uint8_t)i));
    }
    float opacity = (float)f->opacity / 255;
    for (int32_t row = 0; row < s->row_count; row++) {
        const struct step *end = s->steps + s->rows[row].from + s->rows[row].count;
        for (const struct step *p = s->steps + s->rows[row].from; p < end; p++) {
            int32_t u = f->left * N + p->u, v = f->top * N + p->v, x = left + u, y = top + v;
            if (x < 0 || y < 0 || x >= WIDTH * N || y >= HEIGHT * N) continue;
            int32_t px = u / N, py = v / N, i = py * WIDTH + px;
            if (menu && (menu[i] || !f->seen[i])) continue;
            if (!f->own[i] && f->after[i] != f->behind[i]) continue;                        /* a part of the picture that isn't the robot stays */
            rgb color = colors[f->behind[i]];
            if (p->covers > 0) {
                const uint8_t *middle = f->behind + within(py + p->behind.middle_y, ICE_SEES_FROM, HEIGHT) * WIDTH;
                const uint8_t *above = f->behind + within(py + p->behind.above, ICE_SEES_FROM, HEIGHT) * WIDTH, *below = f->behind + within(py + p->behind.below, ICE_SEES_FROM, HEIGHT) * WIDTH;
                int32_t column = within(px + p->behind.middle_x, 0, WIDTH);
                rgb through = seen[middle[within(px + p->behind.left, 0, WIDTH)]] + seen[middle[within(px + p->behind.right, 0, WIDTH)]] + seen[above[column]] + seen[below[column]];
                rgb mirrored = seen[frame[within(py + p->reflected.y, ICE_SEES_FROM, HEIGHT) * WIDTH + within(px + p->reflected.x, 0, WIDTH)]];
                rgb ice = through * (rgb){p->through, p->through, p->through_blue, 0} + mirrored * p->mirror + light * (rgb){p->light[0], p->light[1], p->light[2], 0};
                if (news_photo_finds_robots) ice = colors[OF_ROBOT];
                else if (f->heat > 0 && f->own[i]) ice += (colors[f->after[i]] - ice) * f->heat;
                color += (ice - color) * (p->covers * opacity);
            }
            int32_t to = y * WIDTH * N + x;
            window[to] = byte(color[0]) | byte(color[1]) << 8 | byte(color[2]) << 16 | 0xFF000000u;
            glow_layer[to] = f->own[i] ? f->glow[i] : 0;
            if (y < *first) *first = y;
            if (y >= *last) *last = y + 1;
        }
    }
}
