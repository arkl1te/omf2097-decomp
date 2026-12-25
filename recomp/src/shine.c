/* The robots shine in the light of the Stadium's lamps. Not part of the original.
 *
 * In the original the lamps light the middle of the arena: a robot gets brighter colours there, and darker ones towards the walls and
 * in the air (tint_by_place in arena.c). Here the metal of a robot in this light also reflects the lamps: the ones on the left on
 * what is turned to the left, the others on the right, so that the highlights wander over it as it walks. The better it is lit, the
 * stronger they are, and outside of the light it looks as before.
 *
 * The robots are pictures of models with flat faces and hard edges, and a few round parts, and their shades already show which is
 * which. So the light must not make them any rounder: neighbouring pixels of about the same shade are taken for one face
 * (faces_find), and a face catches the light as a whole. Which way it is turned is guessed from where it lies on its part of the
 * robot, and from how bright the game has it.
 *
 * The light only moves a pixel along the shades that the robot has in this colour, by fractions of one: up in faces turned to a lamp,
 * more towards the end near it, and a little down in the others. So it looks as if the robot were drawn like that. The lamps' own
 * colour is no more than a touch on the brightest of it.
 *
 * All this is drawn over the game's frame whenever the picture goes to the window. It can't be in the frame itself:
 * the game looks for the robots' colours there to find out what hits them. The fight doesn't know of it, and nothing in it may read
 * what is here. */
#include <math.h>
#include <stdlib.h>

#include "dents.h"
#include "guest.h"
#include "icepit.h"
#include "particles.h"
#include "runtime.h"
#include "shine.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { ROBOT_COLORS = 48, SHADES = 16 };                /* a robot has three colours; the second player's come after the first one's */

#define SHEEN 4.0f                      /* by how many shades faces turned to a lamp get brighter */
#define WIDE 8                          /* how exactly they must be turned to it */
#define SHADE 0.9f                      /* by how many shades the others get darker */
#define GLINT 1.0f                      /* by how many more edges get brighter */
#define HIGHLIGHT 0.30f                 /* how much of the lamps' colour is in the brightest places, 0..1 */

/* The lamps, in the frame's pixels: the middle of each row, and how far in front of the robots it is taken to be. In the picture
   they aren't in front of them, but then nothing of their light would be reflected to us. */
static const struct lamp { float x, y, z; } lamps[] = {{66, 53, 100}, {253, 53, 100}};
#define FULLY_LIT 40.0f                 /* the level of the game's light from which on they are at their strongest; it is 50 at most */

static bool there;
static uint8_t lamp_color;              /* in the palette, so that the light fades with the picture and changes with a flash */

/* The robots in a frame: their colours, 0 = none there, and how well each is lit, 0..1. */
struct frame { uint8_t colors[ALL]; float lit[2]; };
static struct frame drawn, shown;
static uint8_t before[ALL];
static bool worked_out;                 /* the light of the frame that is shown */

/* What the light does to a pixel: by how many shades it changes, and how much of the lamps' colour is mixed in, 0..1. */
struct light { float shades, lamp; };
static struct light lights[ALL];

/* ---- the fight ------------------------------------------------------------------------------------------------ */

/* A fight is about to begin, and the arena is loaded. */
void shine_begin(void) {
    enum { FIRST = 96 /* those before are the robots' */, LAST = 239 };
    there = U8(g_arena) == ARENA_STADIUM && particles_smooth();
    if (!there) return;
    memset(&drawn, 0, sizeof drawn);
    memset(&shown, 0, sizeof shown);
    worked_out = false;
    const uint8_t *picture = mem + U32(U32(g_buttons) + 0x14);
    int32_t most = -1;
    for (int32_t i = 0; i < ALL; i++) {                 /* nothing in the picture is brighter than the lamps */
        gptr rgb = g_robot_palette + 3u * picture[i];
        int32_t light = U8(rgb) + U8(rgb + 1) + U8(rgb + 2);
        if (picture[i] >= FIRST && picture[i] <= LAST && light > most) most = light, lamp_color = picture[i];
    }
}
void shine_stop(void) { there = false; }
bool shine_there(void) { return there; }

/* ---- the frame ------------------------------------------------------------------------------------------------ */

static bool is_robot(uint32_t thing) { return thing >= GLIDE_ROBOT && thing < GLIDE_ANIMATION; }
static bool is_metal(uint8_t color) { return color < 2 * ROBOT_COLORS && color % ROBOT_COLORS; }     /* not its lightning and flames */

/* How well the game lights a robot where it is now, 0..1. */
static float lit_now(uint32_t side) {
    enum { COLORS_CHANGE = 1, LIGHT = 0x80 /* the settings */ };
    if (!(U8(g_video_options) & COLORS_CHANGE) || !(U8(g_options) & LIGHT)) return 0;
    float part = (float)robot_light(U32(g_player1 + 4 * side)) / FULLY_LIT;
    part = part < 0 ? 0 : part > 1 ? 1 : part;
    return part * part * (3 - 2 * part);                /* without an edge where the light begins */
}

void shine_frame_begin(void) {
    if (there) memset(&drawn, 0, sizeof drawn);
}

/* Around drawing a sprite, to find out which pixels are a robot's. */
void shine_part_begin(uint32_t thing) {
    if (there && is_robot(thing)) memcpy(before, mem + U32(g_frame_buffer), sizeof before);
}
void shine_part_end(uint32_t thing) {
    if (!there || !is_robot(thing)) return;
    drawn.lit[thing - GLIDE_ROBOT] = lit_now(thing - GLIDE_ROBOT);
    const uint8_t *now = mem + U32(g_frame_buffer);
    for (uint32_t i = 0; i < ALL; i++)
        if (now[i] != before[i]) drawn.colors[i] = is_metal(now[i]) ? now[i] : 0;
}

/* The drawings are complete: leave out what something else covers, and add the marks. */
void shine_frame_end(void) {
    const uint8_t *now = mem + U32(g_frame_buffer);
    if (!there) return;
    for (uint32_t i = 0; i < ALL; i++)
        if (drawn.colors[i]) drawn.colors[i] = drawn.colors[i] == now[i] ? dents_color(i, now[i]) : 0;
}

void shine_frame_shown(void) {
    if (!there) return;
    shown = drawn;
    worked_out = false;
}

/* ---- the light ------------------------------------------------------------------------------------------------- */

/* The average of a square around each pixel of the robot, twice. */
static void smooth(float *values, const uint8_t *metal, int32_t width, int32_t height, int32_t reach) {
    static float sums[ALL];
    for (int32_t pass = 0; pass < 4; pass++) {          /* across, down, and again */
        int32_t step = pass % 2 ? width : 1, length = pass % 2 ? height : width;
        for (int32_t i = 0; i < width * height; i++) {
            if (!metal[i]) continue;
            int32_t at = pass % 2 ? i / width : i % width;
            float sum = 0;
            for (int32_t k = -reach; k <= reach; k++)
                if (at + k >= 0 && at + k < length) sum += values[i + k * step];
            sums[i] = sum / (float)(2 * reach + 1);
        }
        for (int32_t i = 0; i < width * height; i++) values[i] = metal[i] ? sums[i] : 0;
    }
}

/* How far each pixel stands out, in pixels: more the farther it is from the edge of its part. */
static void bulge_find(const uint8_t *metal, int32_t width, int32_t height, float *bulge) {
    enum { ROUND = 8 /* pixels: beyond that it is flat */ };
    const float ASLANT = 1.4f;
    for (int32_t i = 0; i < width * height; i++) {
        int32_t x = i % width, y = i / width, part = metal[i] / SHADES;
        bool inside = metal[i] && x > 0 && y > 0 && x < width - 1 && y < height - 1;
        for (int32_t k = 0; inside && k < 4; k++) {
            uint8_t next = metal[i + (const int32_t[]){-1, 1, -width, width}[k]];
            inside = next && next / SHADES == part;
        }
        bulge[i] = !metal[i] ? 0 : inside ? ROUND : 0.5f;
    }
    for (int32_t y = 1; y < height - 1; y++)            /* the distances, there and back */
        for (int32_t x = 1; x < width - 1; x++) {
            float *b = &bulge[y * width + x];
            *b = fminf(*b, fminf(fminf(b[-1], b[-width]) + 1, fminf(b[-width - 1], b[-width + 1]) + ASLANT));
        }
    for (int32_t y = height - 2; y > 0; y--)
        for (int32_t x = width - 2; x > 0; x--) {
            float *b = &bulge[y * width + x];
            *b = fminf(*b, fminf(fminf(b[1], b[width]) + 1, fminf(b[width + 1], b[width - 1]) + ASLANT));
        }
    for (int32_t i = 0; i < width * height; i++) {
        float rest = 1 - bulge[i] / ROUND;
        bulge[i] = ROUND * sqrtf(1 - rest * rest);
    }
    smooth(bulge, metal, width, height, 1);
}

/* The shade without the noise of the texture, but with all edges: the average of those around it that differ little. */
static float shade_find(const uint8_t *metal, int32_t width, int32_t height, int32_t i) {
    enum { NOISE = 2 };
    int32_t x = i % width, y = i / width, sum = 0, n = 0;
    for (int32_t v = y ? y - 1 : 0; v <= y + 1 && v < height; v++)
        for (int32_t u = x ? x - 1 : 0; u <= x + 1 && u < width; u++) {
            uint8_t other = metal[v * width + u];
            if (other && other / SHADES == metal[i] / SHADES && abs(other - metal[i]) <= NOISE) sum += other % SHADES, n++;
        }
    return (float)sum / (float)n;
}

/* The faces of the robots: neighbouring pixels of one colour and about the same shade. */
static struct face { int32_t count; float shade, x, y, slope_x, slope_y; float turned, way_x, way_y; /* to the lamps: how much, 0..1, and where they are */ } faces[ALL + 1];
static int32_t face_of[ALL];            /* 0 = none */

static int32_t faces_find(const uint8_t *metal, const float *shades, const float *bulge, int32_t width, int32_t height) {
    const float STEP = 1.1f, APART = 1.7f;              /* shades: between two pixels, and from the average of the face */
    static int32_t waiting[ALL];
    int32_t count = 0;
    memset(face_of, 0, (size_t)(width * height) * sizeof *face_of);
    for (int32_t start = 0; start < width * height; start++) {
        if (!metal[start] || face_of[start]) continue;
        struct face *f = &faces[++count];
        *f = (struct face){0};
        int32_t n = 0;
        waiting[n++] = start;
        face_of[start] = count;
        for (int32_t k = 0; k < n; k++) {
            int32_t i = waiting[k], x = i % width, y = i / width;
            f->count++;
            f->shade += (shades[i] - f->shade) / (float)f->count;
            f->x += (float)x, f->y += (float)y;
            f->slope_x += ((x < width - 1 ? bulge[i + 1] : 0) - (x ? bulge[i - 1] : 0)) / 2;
            f->slope_y += ((y < height - 1 ? bulge[i + width] : 0) - (y ? bulge[i - width] : 0)) / 2;
            const int32_t next[4] = {x ? i - 1 : i, x < width - 1 ? i + 1 : i, y ? i - width : i, y < height - 1 ? i + width : i};
            for (int32_t j = 0; j < 4; j++) {
                int32_t to = next[j];
                if (!metal[to] || face_of[to] || metal[to] / SHADES != metal[i] / SHADES) continue;
                if (fabsf(shades[to] - shades[i]) > STEP || fabsf(shades[to] - f->shade) > APART) continue;
                face_of[to] = count;
                waiting[n++] = to;
            }
        }
        f->x /= (float)n, f->y /= (float)n, f->slope_x /= (float)n, f->slope_y /= (float)n;
    }
    return count;
}

/* How bright a shade is for one that reflects, 0..1. */
static float reflects(float shade) {
    float part = (shade / (SHADES - 1) - 0.3f) / 0.5f;
    part = part < 0 ? 0 : part > 1 ? 1 : part;
    return part * part * (3 - 2 * part);
}

/* How a face is turned to the lamps, with the picture's corner at (left, top) in the frame. */
static void face_turned(struct face *f, float left, float top) {
    float steep = sqrtf(f->slope_x * f->slope_x + f->slope_y * f->slope_y + 1), sum = 0;
    for (uint32_t k = 0; k < sizeof lamps / sizeof *lamps; k++) {
        /* the direction halfway between the lamp and us: what is turned there reflects it */
        float x = lamps[k].x - left - f->x, y = lamps[k].y - top - f->y, z = lamps[k].z, far = sqrtf(x * x + y * y);
        float half = z + sqrtf(far * far + z * z);
        float turned = (-f->slope_x * x - f->slope_y * y + half) / (steep * sqrtf(far * far + half * half));
        if (turned <= 0) continue;
        turned = powf(turned, WIDE);
        sum += turned;
        f->way_x += x / far * turned, f->way_y += y / far * turned;
    }
    f->turned = fminf(1, sum);
    float way = sqrtf(f->way_x * f->way_x + f->way_y * f->way_y);
    if (way > 0) f->way_x /= way, f->way_y /= way;
}

/* Work out the light on the robots in a picture of this size, whose corner is at (left, top) in the frame. */
static void light_find(const uint8_t *metal, int32_t width, int32_t height, float left, float top, const float lit[2], struct light *to) {
    static float bulge[ALL], shades[ALL];
    memset(to, 0, (size_t)(width * height) * sizeof *to);
    if (width < 3 || height < 3 || width * height > ALL) return;
    bulge_find(metal, width, height, bulge);
    for (int32_t i = 0; i < width * height; i++) shades[i] = metal[i] ? shade_find(metal, width, height, i) : 0;
    int32_t count = faces_find(metal, shades, bulge, width, height);
    for (int32_t k = 1; k <= count; k++) face_turned(&faces[k], left, top);
    for (int32_t i = 0; i < width * height; i++) {
        float well = metal[i] ? lit[metal[i] / ROBOT_COLORS] : 0;
        if (well <= 0) continue;
        const struct face *f = &faces[face_of[i]];
        int32_t x = i % width, y = i / width;
        /* more at the end of the face towards the lamps, evenly from the other end on */
        float size = sqrtf((float)f->count) + 1, along = 0.5f + ((x - f->x) * f->way_x + (y - f->y) * f->way_y) / (2 * size);
        along = along < 0 ? 0 : along > 1 ? 1 : along;
        float bright = f->turned * reflects(shades[i]), shine = bright * (0.4f + 0.6f * along);
        float change = SHEEN * shine - SHADE * (1 - bright);
        /* an edge above: what is there is another face that is darker, or nothing of the robot */
        int32_t above = y ? i - width : i;
        if (y && f->count > 3 && face_of[above] != face_of[i] && (!metal[above] || shades[above] + 1.5f < shades[i])) change += GLINT * reflects(shades[i]);
        /* what is bright already gets little of it, or large faces would turn white */
        float room = 1 - shades[i] / (SHADES - 1);
        room = fminf(1, 2 * room);
        if (change > 0) change *= room;
        to[i] = (struct light){change * well, HIGHLIGHT * shine * shine * (0.3f + 0.7f * room) * well};
    }
}

/* ---- the window ------------------------------------------------------------------------------------------------- */

/* The colour of a robot's pixel in this light, 0..1 for each part of it. */
static void lit_color(uint8_t color, struct light light, float rgb[3]) {
    float shade = color % SHADES + light.shades, darkest = color % ROBOT_COLORS < SHADES ? 1 : 0;       /* the first one of all is nothing */
    shade = shade < darkest ? darkest : shade > SHADES - 1 ? SHADES - 1 : shade;
    int32_t below = (int32_t)shade, above = below < SHADES - 1 ? below + 1 : below;
    uint8_t a[3], b[3], lamp[3];
    vga_palette_get(color - color % SHADES + below, &a[0], &a[1], &a[2]);
    vga_palette_get(color - color % SHADES + above, &b[0], &b[1], &b[2]);
    vga_palette_get(lamp_color, &lamp[0], &lamp[1], &lamp[2]);
    for (int k = 0; k < 3; k++) {
        float own = a[k] + (b[k] - a[k]) * (shade - (float)below);
        rgb[k] = (own + (lamp[k] - own) * light.lamp) / 63;
    }
}

/* Light pixel `i` of a picture of robots, whose corner is at (left, top) of the window. */
static void put(uint32_t *window, int32_t left, int32_t top, const uint8_t *metal, const struct light *all, int32_t width, int32_t height, int32_t i, int32_t *first, int32_t *last) {
    if (!metal[i] || (all[i].shades == 0 && all[i].lamp == 0)) return;
    uint8_t own[3];
    float rgb[3], keeps = 1;
    lit_color(metal[i], all[i], rgb);
    vga_palette_get(metal[i], &own[0], &own[1], &own[2]);
    /* so much is kept of what is below, and the rest added: a robot that glows with heat goes on doing so */
    for (int k = 0; k < 3; k++)
        if (own[k]) keeps = fminf(keeps, rgb[k] * 63 / own[k]);
    uint32_t kept = (uint32_t)lroundf(keeps * 255), add[3];
    for (int k = 0; k < 3; k++) add[k] = (uint32_t)lroundf(fmaxf(0, rgb[k] * 255 - own[k] * 255.0f / 63 * keeps));
    for (int32_t v = 0; v < N; v++) {
        int32_t y = top + i / width * N + v;
        if (y < 0 || y >= HEIGHT * N) continue;
        for (int32_t u = 0; u < N; u++) {
            int32_t x = left + i % width * N + u;
            if (x < 0 || x >= WIDTH * N) continue;
            uint32_t *to = &window[y * WIDTH * N + x], t = *to, out = 0;
            for (int k = 0; k < 3; k++) {               /* where the window is empty, the game's picture is below */
                uint32_t part = (t >> 8 * k & 0xFF) * kept / 255 + add[k];
                out |= (part > 255 ? 255 : part) << 8 * k;
            }
            *to = out | (255 - kept + (t >> 24) * kept / 255) << 24;
        }
        if (y < *first) *first = y;
        if (y >= *last) *last = y + 1;
    }
}

/* Over the frame that is shown, whose corner is at (left, top) in steps of 1/N, but not over a `menu`. */
void shine_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!there) return;
    static uint8_t metal[ALL];
    static int32_t x0, y0, width, height;               /* the part of the frame with both robots, and what is next to them */
    if (!worked_out) {                                  /* the window is drawn more often than the frame changes */
        enum { BESIDE = 2 };
        int32_t x1 = 0, y1 = 0;
        x0 = WIDTH, y0 = HEIGHT;
        for (int32_t i = 0; i < ALL; i++) {
            if (!shown.colors[i]) continue;
            int32_t x = i % WIDTH, y = i / WIDTH;
            x0 = x < x0 ? x : x0, x1 = x >= x1 ? x + 1 : x1, y0 = y < y0 ? y : y0, y1 = y + 1;
        }
        x0 = x0 > BESIDE ? x0 - BESIDE : 0, y0 = y0 > BESIDE ? y0 - BESIDE : 0;
        x1 = x1 + BESIDE < WIDTH ? x1 + BESIDE : WIDTH, y1 = y1 + BESIDE < HEIGHT ? y1 + BESIDE : HEIGHT;
        width = x1 > x0 ? x1 - x0 : 0, height = y1 > y0 && width ? y1 - y0 : 0;
        for (int32_t y = 0; y < height; y++) memcpy(metal + y * width, &shown.colors[(y0 + y) * WIDTH + x0], (size_t)width);
        light_find(metal, width, height, (float)x0, (float)y0, shown.lit, lights);
    }
    worked_out = true;
    for (int32_t i = 0; i < width * height; i++)
        if (!menu[(y0 + i / width) * WIDTH + x0 + i % width]) put(window, left + x0 * N, top + y0 * N, metal, lights, width, height, i, first, last);
}

/* In slow motion the picture is put together from its parts (glide.c): over one of them, with its corner at (x, y) of the frame,
   and that one's at (left, top), all in steps of 1/N. */
void shine_scene_part(uint32_t *window, uint32_t thing, const uint8_t *colors, const uint8_t *solid, int32_t width, int32_t height, int32_t x, int32_t y, int32_t left, int32_t top) {
    static uint8_t metal[ALL];
    static struct light part[ALL];
    int32_t first = 0, last = 0;
    if (!there || !is_robot(thing)) return;
    for (int32_t i = 0; i < width * height; i++) metal[i] = solid[i] && is_metal(colors[i]) ? colors[i] : 0;
    light_find(metal, width, height, (float)x / N, (float)y / N, shown.lit, part);
    for (int32_t i = 0; i < width * height; i++)
        put(window, left + x, top + y, metal, part, width, height, i, &first, &last);
}
