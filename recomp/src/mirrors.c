/* The walls of the Ice Pit reflect the robots, what they throw, the spheres, the ice and the floor. Not part of the original.
 * Those of the Stadium do, too, but they are of steel: what is seen in them is worked out in steel.c, and the rest is done here.
 *
 * Reflections are drawn over the game's frame whenever the picture goes to the window, as rain is (rain.c), and only where that
 * frame shows a bare wall, so that everything is in front of them. They can't be in the frame itself: the game looks for the
 * robots' colours there to find out what hits them. The fight doesn't know of them, and nothing in it may read what is here.
 *
 * Each column of the frame looks at one place of a wall, and from there on into the room, to a place where the robots
 * fight and to the floor before and behind that. What is seen there is what the frame has in that place. The walls aren't even:
 * their texture is taken for a relief, which bends the reflections (relief_find). They have the pixels of the frame, each of which is
 * a mix of all that it covers, so nothing in them is sharp. */
#include <math.h>

#include "dents.h"
#include "guest.h"
#include "icepit.h"
#include "mirrors.h"
#include "particles.h"
#include "portraits.h"
#include "runtime.h"
#include "shadows.h"
#include "shot.h"
#include "steel.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE, GROUND = 190 };
enum { WALL_FIRST = 96, WALL_LAST = 135, JOINT = 104 };             /* the wall's colours in the arena's picture; darker than JOINT: between two slabs */
#define STRENGTH 0.6                    /* of the reflections: 1 = a perfect mirror */
#define FLOOR_STRENGTH 0.4
#define JOINT_STRENGTH 0.4              /* and of that, between the slabs */

/* The room as in `rooms` (particles.c): x from the middle of the screen, z behind the robots, both in pixels as large as they
   are where the robots fight. */
#define HORIZON 112.0
#define DISTANCE 290.0
#define WALL_HEIGHT 142.0               /* above the horizon */
struct point { double x, z; };
/* The visible walls, from left to right. `turned` is the direction each one faces as a mirror, in degrees from straight at the
   window. Really the outer ones are turned by 83 and the inner ones by 32 degrees; but then nothing would be seen in the outer
   ones, and in the inner ones only a robot near the opposite wall. */
static const struct { struct point from, to; double turned; } walls[] = {
    {{-165, 0}, {-143, 172}, 50}, {{-143, 172}, {0, 261}, 11}, {{0, 261}, {143, 172}, -11}, {{143, 172}, {165, 0}, -50},
};

static bool there, worked_out;          /* the reflections of the frame that is shown */
static bool steel;                      /* the walls are those of the Stadium */

/* What each column of the frame shows. */
static struct column {
    int8_t wall;                        /* or -1 */
    int16_t first, last;                /* its rows on the wall */
    float x;                            /* the place in the frame that is seen there; it can be outside */
    float away;                         /* how much smaller it is than in the frame */
} columns[WIDTH];

/* The pixel of the arena's picture that is the floor seen there, or -1, and how clearly. */
enum { FLOOR_ROWS = 60, FLOOR_FROM = 125 };
static int32_t floor_at[FLOOR_ROWS][WIDTH];
static uint8_t floor_part[FLOOR_ROWS][WIDTH];

/* How far the relief of the wall moves what is seen in it, in pixels. */
static struct { float x, y; } bent[WIDTH * HEIGHT];
#define BENDS 34.0                      /* by the slope of the relief */
#define SHIFTS 11.0                     /* and by its height */
#define MOST_BENT 6.0f

/* A frame: the arena without anything in it, and all that is reflected, as it is seen from behind. 0 = nothing there. */
struct scene {
    uint8_t background[WIDTH * HEIGHT], colors[WIDTH * HEIGHT];
    bool reflects[GLIDE_THINGS];
};
static struct scene drawn, shown;
static uint8_t before[WIDTH * HEIGHT], moving[WIDTH * HEIGHT];
static uint8_t clear[WIDTH * HEIGHT];   /* how well the wall reflects there, 0..255 */

/* ---- the room ------------------------------------------------------------------------------------------------ */

static void column_prepare(int32_t c) {
    struct column *to = &columns[c];
    double across = (c + 0.5 - WIDTH / 2) / DISTANCE;                   /* for each step in depth */
    *to = (struct column){-1, 0, 0, -1000, 1};
    for (uint32_t i = 0; i < FLOOR_ROWS; i++) floor_at[i][c] = -1;
    for (uint32_t i = 0; i < sizeof walls / sizeof *walls; i++) {
        struct point a = walls[i].from, b = walls[i].to;
        double along = (across * (DISTANCE + a.z) - a.x) / (b.x - a.x - across * (b.z - a.z));
        if (along < 0 || along > 1) continue;
        struct point wall = {a.x + along * (b.x - a.x), a.z + along * (b.z - a.z)};
        double depth = DISTANCE + wall.z, size = DISTANCE / depth;
        int32_t foot = GROUND - 4;                                      /* the lowest course is in the shadow of the edge */
        double top = HORIZON - WALL_HEIGHT * size, bottom = HORIZON + (foot - HORIZON) * size;
        to->wall = (int8_t)i;
        to->first = (int16_t)(top < 0 ? 0 : lround(top));
        to->last = (int16_t)lround(bottom);

        /* the way back into the room, for each step in depth of the way there */
        double angle = walls[i].turned * 3.14159265358979 / 180, out_x = -sin(angle), out_z = cos(angle);
        double hits = across * out_x + out_z;
        struct point way = {across - 2 * hits * out_x, 1 - 2 * hits * out_z};
        if (way.z >= 0) return;
        double steps = -wall.z / way.z;
        to->away = (float)((depth + steps) / DISTANCE);
        to->x = (float)(WIDTH / 2 + wall.x + steps * way.x);

        for (int32_t row = 0; row < FLOOR_ROWS; row++) {
            double y = row + FLOOR_FROM + 0.5, far = DISTANCE * (GROUND - HORIZON) / (y - HORIZON), rest = far - depth;
            if (rest < 0) break;
            struct point p = {wall.x + rest * way.x, wall.z + rest * way.z};
            if (DISTANCE + p.z <= 0) continue;
            double near = DISTANCE / (DISTANCE + p.z), u = WIDTH / 2 + p.x * near, v = HORIZON + (GROUND - HORIZON) * near;
            if (u < 0 || u >= WIDTH || v >= HEIGHT) continue;
            double part = (HEIGHT - v) / 14;                            /* the nearest part of the floor isn't in the picture */
            floor_at[row][c] = (int32_t)v * WIDTH + (int32_t)u;
            floor_part[row][c] = (uint8_t)(255 * (part > 1 ? 1 : part));
        }
        return;
    }
}

/* The average of a square around each pixel. */
static void smooth(float *to, const float *from, int32_t reach) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            float sum = 0;
            int32_t n = 0;
            for (int32_t v = y - reach; v <= y + reach; v++)
                for (int32_t u = x - reach; u <= x + reach; u++)
                    if (u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) sum += from[v * WIDTH + u], n++;
            to[y * WIDTH + x] = sum / n;
        }
}

static float at_most(float v, float most) { return v < -most ? -most : v > most ? most : v; }

/* Take the texture for a relief: what is bright is higher. Its slopes bend what is seen in it, and each slab and streak shows it
   a little beside the next one. */
static void relief_find(const uint8_t *picture) {
    static float light[WIDTH * HEIGHT], near[WIDTH * HEIGHT], wide[WIDTH * HEIGHT];
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++)
        light[i] = picture[i] < WALL_FIRST ? 0 : picture[i] > WALL_LAST ? 0.5f : (float)(picture[i] - WALL_FIRST) / (WALL_LAST - WALL_FIRST);
    smooth(near, light, 1);
    smooth(wide, light, 6);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x, left = x ? i - 1 : i, right = x < WIDTH - 1 ? i + 1 : i, up = y ? i - WIDTH : i, down = y < HEIGHT - 1 ? i + WIDTH : i;
            float height = near[i] - wide[i];
            bent[i].x = at_most((float)(BENDS * (near[right] - near[left]) / 2 + SHIFTS * height), MOST_BENT);
            bent[i].y = at_most((float)(BENDS * (near[down] - near[up]) / 2 + SHIFTS * 0.6 * height), MOST_BENT);
        }
}

/* Where a wall can be seen in the arena's picture: the pillars have other colours, but not the bowls of the torches. */
static void walls_find(const uint8_t *picture) {
    static const struct { int16_t x0, y0, x1, y1; } bowls[] = {{30, 80, 50, 104}, {107, 90, 124, 107}, {193, 90, 210, 107}, {269, 80, 289, 104}};
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
        uint8_t color = picture[i];
        int32_t x = i % WIDTH, y = i / WIDTH;
        clear[i] = color < WALL_FIRST || color > WALL_LAST ? 0 : color < JOINT ? (uint8_t)(255 * JOINT_STRENGTH) : 255;
        for (uint32_t k = 0; k < sizeof bowls / sizeof *bowls; k++)
            if (color <= JOINT + 1 && x >= bowls[k].x0 && x < bowls[k].x1 && y >= bowls[k].y0 && y < bowls[k].y1) clear[i] = 0;
    }
}

/* A fight is about to begin; the arena is in the frame buffer. */
void mirrors_begin(void) {
    static bool prepared;
    steel = U8(g_arena) == ARENA_STADIUM;
    there = (U8(g_arena) == ARENA_ICE_PIT || steel) && particles_smooth();
    if (!there) return;
    memset(&drawn, 0, sizeof drawn);
    memset(&shown, 0, sizeof shown);
    worked_out = false;
    if (steel) {
        steel_begin(mem + U32(U32(g_buttons) + 0x14));
        return;
    }
    walls_find(mem + U32(U32(g_buttons) + 0x14));
    relief_find(mem + U32(U32(g_buttons) + 0x14));
    for (int32_t c = 0; c < WIDTH && !prepared; c++) column_prepare(c);
    prepared = true;
}
void mirrors_stop(void) { there = false; }
bool mirrors_there(void) { return there; }

/* ---- the frame ------------------------------------------------------------------------------------------------ */

/* The background is in the frame buffer, and the drawings come now. */
void mirrors_frame_begin(void) {
    if (!there) return;
    memcpy(drawn.background, mem + U32(g_frame_buffer), sizeof drawn.background);
    memset(drawn.colors, 0, sizeof drawn.colors);
    memset(drawn.reflects, 0, sizeof drawn.reflects);
}

/* Whether an object of the arena is a lamp for a round won, which hangs in front of the picture and not in the room. */
bool mirrors_is_lamp(uint32_t number) {
    gptr o = ARENA_OBJECT_AT(U32(g_buttons), number);
    return !U32(o + OBJECT_SCRIPT) && (U16(o + OBJECT_KIND) >> 6 & 0xFF) == LAMP_KIND;
}

/* Around drawing a sprite, to find out what it changes. From behind, what is drawn first is in front. */
void mirrors_part_begin(void) {
    if (there) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void mirrors_part_end(uint32_t thing) {
    enum { LAMPS_END = 20 /* the rows of the lamps for the rounds won */, TORCHES = 4 /* animations 1 to 4 */ };
    const uint8_t *now = mem + U32(g_frame_buffer);
    if (!there) return;
    if (!steel && thing > GLIDE_ANIMATION && thing <= GLIDE_ANIMATION + TORCHES) {       /* their mist is no more than a haze on the wall */
        for (uint32_t i = 0; i < WIDTH * HEIGHT; i++)
            if (now[i] != before[i]) drawn.background[i] = now[i];
    }
    if (thing < GLIDE_OBJECT || thing >= GLIDE_ANIMATION) return;
    bool robot = thing >= GLIDE_ROBOT;
    if (!robot && mirrors_is_lamp(thing - GLIDE_OBJECT)) return;
    if (robot) drawn.reflects[thing] = true;
    for (uint32_t i = robot ? 0 : LAMPS_END * WIDTH; i < WIDTH * HEIGHT; i++) {
        if (now[i] == before[i]) continue;
        drawn.reflects[thing] = true;
        bool sphere = !steel && now[i] >= 152 && now[i] <= 159;   /* they are pale, see pearl.c */
        if (!drawn.colors[i]) drawn.colors[i] = sphere ? (uint8_t)(227 + (now[i] - 152) / 2) : dents_color(i, now[i]);
    }
}

void mirrors_frame_shown(void) {
    if (there) shown = drawn, worked_out = false;
}

/* ---- the window ------------------------------------------------------------------------------------------------- */

struct color { float r, g, b; };
static struct color palette[256];

/* Returns whether it has changed. */
static bool palette_read(void) {
    static struct color last[256];
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        palette[i] = (struct color){r / 63.0f, g / 63.0f, b / 63.0f};
    }
    bool changed = memcmp(last, palette, sizeof last);
    memcpy(last, palette, sizeof last);
    return changed;
}

/* The reflections, for each pixel of the frame: the colours multiplied by the opacity, 0..1. */
static struct { struct color color; float opacity; } reflected[WIDTH * HEIGHT];

/* What is seen of `colors` around (x, y), in a rectangle of this size: returns how much of it something covers. */
static float look(const uint8_t *colors, float x, float y, float width, float height, struct color *sum) {
    enum { MOST = 6 };
    int32_t across = (int32_t)ceilf(width), down = (int32_t)ceilf(height), n = 0;
    across = across < 2 ? 2 : across > MOST ? MOST : across, down = down < 2 ? 2 : down > MOST ? MOST : down;
    *sum = (struct color){0, 0, 0};
    for (int32_t k = 0; k < down; k++) {
        int32_t v = (int32_t)floorf(y + height * ((k + 0.5f) / down - 0.5f));
        for (int32_t i = 0; i < across && v >= 0 && v < HEIGHT; i++) {
            int32_t u = (int32_t)floorf(x + width * ((i + 0.5f) / across - 0.5f));
            uint8_t color = u >= 0 && u < WIDTH ? colors[v * WIDTH + u] : 0;
            if (color) sum->r += palette[color].r, sum->g += palette[color].g, sum->b += palette[color].b, n++;
        }
    }
    float all = (float)(across * down);
    sum->r /= all, sum->g /= all, sum->b /= all;
    return n / all;
}

/* Work out the reflections of `colors`. */
static void reflect(const uint8_t *colors) {
    const float SOFT = 1.5f;            /* a pixel shows a little of what the next ones do, too */
    memset(reflected, 0, sizeof reflected);
    for (int32_t x = 0; x < WIDTH; x++) {
        if (columns[x].wall < 0) continue;
        for (int32_t y = columns[x].first; y < columns[x].last; y++) {
            int32_t i = y * WIDTH + x;
            if (!clear[i]) continue;
            int32_t column = x + (int32_t)lroundf(bent[i].x), side = bent[i].x < 0 ? 1 : -1;
            column = column < 0 ? 0 : column >= WIDTH ? WIDTH - 1 : column;
            while (columns[column].wall != columns[x].wall) column += side;             /* not beyond the edge of the wall */
            const struct column *at = &columns[column], *next = column + 1 < WIDTH && columns[column + 1].wall == at->wall ? at + 1 : at - 1;
            float row = y + 0.5f + bent[i].y, strength = clear[i] / 255.0f;
            struct color sum = {0, 0, 0};
            float opacity = 0;

            int32_t k = (int32_t)row - FLOOR_FROM;
            if (k >= 0 && k < FLOOR_ROWS && floor_at[k][column] >= 0) {
                int32_t f = floor_at[k][column];
                float part;
                part = look(shown.background, f % WIDTH + 0.5f, f / WIDTH + 0.5f, 3, 2, &sum);
                opacity = (float)FLOOR_STRENGTH * floor_part[k][column] / 255 * strength;
                float full = part > 0 ? opacity / part : 0;
                sum.r *= full, sum.g *= full, sum.b *= full;
            }

            struct color seen;
            float across = fabsf(next->x - at->x), covers = look(colors, at->x + (bent[i].x - lroundf(bent[i].x)) * across,
                (float)HORIZON + (row - (float)HORIZON) * at->away, across * SOFT, at->away * SOFT, &seen) * (float)STRENGTH * strength;
            if (covers > 0) {
                float full = (float)STRENGTH * strength;
                sum.r = seen.r * full + sum.r * (1 - covers), sum.g = seen.g * full + sum.g * (1 - covers), sum.b = seen.b * full + sum.b * (1 - covers);
                opacity = covers + opacity * (1 - covers);
            }
            reflected[i].color = sum;
            reflected[i].opacity = opacity;
        }
    }
}

/* How bright the arena's pixel `i` is in this colour, which a shadow has made of it, compared with its own. */
static float left_in_shadow(int32_t i, uint8_t color) {
    const struct color *a = &palette[color], *b = &palette[shown.background[i]];
    float now = a->r + a->g + a->b, own = b->r + b->g + b->b;
    return now < own ? now / own : 1;
}
static bool is_shadow(int32_t i, uint8_t color) {
    const gptr darker = 0x8C37B;        /* REMAP_SHADOW in sprite.c */
    uint8_t once = U8(darker + shown.background[i]);
    return color == once || color == U8(darker + once);
}

/* Draw them into the window, where the frame's corner is at (left, top) in steps of 1/N. With a `frame` only where that shows the
   bare arena and no `menu`. */
static void put(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
        float opacity = reflected[i].opacity;
        if (opacity <= 0 || (menu && menu[i]) || (frame && frame[i] != shown.background[i])) continue;
        uint32_t r = (uint32_t)(reflected[i].color.r * 255), g = (uint32_t)(reflected[i].color.g * 255), b = (uint32_t)(reflected[i].color.b * 255);
        uint32_t a = (uint32_t)(opacity * 255), rest = 255 - a;
        for (int32_t v = 0; v < N; v++) {
            int32_t sy = i / WIDTH * N + v + top;
            if (sy < 0 || sy >= HEIGHT * N) continue;
            for (int32_t u = 0; u < N; u++) {
                int32_t sx = i % WIDTH * N + u + left;
                if (sx < 0 || sx >= WIDTH * N) continue;
                uint32_t *to = &window[sy * WIDTH * N + sx], t = *to;
                *to = t ? (r + (t & 0xFF) * rest / 255) | (g + (t >> 8 & 0xFF) * rest / 255) << 8 | (b + (t >> 16 & 0xFF) * rest / 255) << 16 | (a + (t >> 24) * rest / 255) << 24
                        : r | g << 8 | b << 16 | a << 24;
            }
            if (sy < *first) *first = sy;
            if (sy >= *last) *last = sy + 1;
        }
    }
}

/* A colour with so much of its light, of 256. */
static uint32_t darkened(uint32_t color, uint32_t light) {
    return ((color & 0xFF00FF) * light >> 8 & 0xFF00FF) | ((color & 0xFF00) * light >> 8 & 0xFF00) | (color & 0xFF000000u);
}

/* The same for the steel walls, which hide what is there; also where a shadow falls on them. */
static void put_steel(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    enum { ALL_OF_IT = 256 };
    for (int32_t y = 0; y < HEIGHT; y++) {
        const uint32_t *walls = steel_row(y * N);
        int32_t columns[WIDTH], count = 0;
        uint32_t lights[WIDTH];
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            if (!walls[x] || (menu && menu[i])) continue;
            bool bare = !frame || frame[i] == shown.background[i];
            if (!bare && !is_shadow(i, frame[i])) continue;
            columns[count] = x;
            lights[count++] = bare ? ALL_OF_IT : (uint32_t)(ALL_OF_IT * left_in_shadow(i, frame[i]));
        }
        for (int32_t v = y * N; v < (y + 1) * N && count; v++) {
            int32_t sy = v + top;
            if (sy < 0 || sy >= HEIGHT * N) continue;
            uint32_t *line = window + sy * WIDTH * N;
            walls = steel_row(v);
            for (int32_t k = 0; k < count; k++) {
                int32_t from = columns[k] * N + left, to = from + N;
                uint32_t color = lights[k] == ALL_OF_IT ? walls[columns[k]] : darkened(walls[columns[k]], lights[k]);
                if (from < 0) from = 0;
                if (to > WIDTH * N) to = WIDTH * N;
                for (int32_t u = from; u < to; u++) line[u] = color;
            }
            if (sy < *first) *first = sy;
            if (sy >= *last) *last = sy + 1;
        }
    }
}

/* Over the frame that is shown. */
void mirrors_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!there) return;
    bool changed = palette_read() || !worked_out;
    if (steel) {
        steel_reflect(shown.colors);
        put_steel(window, left, top, frame, menu, first, last);
        shadows_draw(window, left, top, shown.colors, frame, shown.background, menu, first, last);
        return;
    }
    if (changed) reflect(shown.colors);                 /* the window is drawn more often than the frame changes */
    worked_out = true;
    put(window, left, top, frame, menu, first, last);
}

/* In slow motion the picture is put together from its parts (glide.c). First give all of them, each with its corner at (x, y) in
   steps of 1/N; then draw the reflections, when nothing but the background is in the window. */
void mirrors_scene_begin(void) { memset(moving, 0, sizeof moving); }
void mirrors_scene_part(uint32_t thing, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    if (!there || !shown.reflects[thing]) return;
    int32_t left = (int32_t)lround((double)x / N), top = (int32_t)lround((double)y / N);
    for (int32_t row = 0; row < height; row++)
        for (int32_t column = 0; column < width; column++) {
            int32_t i = row * width + column, u = left + column, v = top + row;
            if (solid[i] && u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT && !moving[v * WIDTH + u])
                moving[v * WIDTH + u] = !steel && colors[i] >= 152 && colors[i] <= 159 ? (uint8_t)(227 + (colors[i] - 152) / 2) : colors[i];
        }
}
void mirrors_scene_draw(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    if (!there) return;
    palette_read();
    if (steel) {
        steel_reflect(moving);
        put_steel(window, left, top, 0, 0, &first, &last);
        shadows_draw(window, left, top, moving, 0, 0, 0, &first, &last);
        return;
    }
    reflect(moving);
    worked_out = false;
    put(window, left, top, 0, 0, &first, &last);
}

/* There a shadow has just been drawn, with its corner at (x, y): it falls on the steel, too. */
void mirrors_over_shadow(uint32_t *window, int32_t left, int32_t top, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y) {
    if (!there || !steel) return;
    for (int32_t v = 0; v < height * N; v++)
        for (int32_t u = 0; u < width * N; u++) {
            int32_t from = v / N * width + u / N, fx = x + u, fy = y + v;
            if (!solid[from] || fx < 0 || fy < 0 || fx >= WIDTH * N || fy >= HEIGHT * N) continue;
            int32_t i = fy / N * WIDTH + fx / N, sx = left + fx, sy = top + fy;
            uint32_t color = steel_row(fy)[fx / N];
            if (color && sx >= 0 && sy >= 0 && sx < WIDTH * N && sy < HEIGHT * N) window[sy * WIDTH * N + sx] = darkened(color, (uint32_t)(256 * left_in_shadow(i, colors[from])));
        }
}
