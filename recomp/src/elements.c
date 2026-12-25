/* The hidden opponents Fire and Ice, made of fire and ice. Not part of the original.
 *
 * In the original Fire is a Katana in orange, and Ice a Shadow in grey that lets some of the background through, as do the shadows it
 * sends out. The window shows them in other materials: Ice in that of the spheres in the Ice Pit (iceman.c), Fire as embers under a crust
 * (fireman.c), and flames, sparks, mist and frost come off them (vapor.c).
 *
 * Here their pixels are found while the game draws them, and their surface is guessed from the picture: it is round towards the
 * outline, and its shades are taken for a relief, as those of the Ice Pit's walls are (mirrors.c).
 *
 * All this is drawn over the game's frame whenever the picture goes to the window. It can't be in the frame itself: the game looks for
 * the robots' colours there to find out what hits them. The fight doesn't know of it, and nothing in it may read what is here. */
#include <math.h>

#include "dents.h"
#include "elements.h"
#include "glow.h"
#include "guest.h"
#include "har.h"
#include "heat.h"
#include "newsphoto.h"
#include "particles.h"
#include "pearl.h"
#include "runtime.h"

enum { WIDTH = EL_WIDTH, HEIGHT = EL_HEIGHT, ALL = EL_ALL, SHADES = EL_SHADES, N = PARTICLE_SCALE };
enum { MOST = 8 };                      /* figures at a time: Ice and what it sends out */
enum { ROBOT_COLORS = 48 };             /* a robot has three colours; the second player's come after the first one's */
#define ROUND 5.0f                      /* pixels from the outline: beyond that it is flat */
#define STEEP 0.75f                     /* how round it is there */
#define RELIEF 3.2f                     /* how much the shades change the way it is turned */
#define SECONDS 0.021f                  /* of a frame of the fight */

struct scene { int count; uint32_t time; bool hurt; struct figure figures[MOST]; uint8_t frame[ALL]; };
static struct scene scenes[2], *drawn = &scenes[0], *shown = &scenes[1];
static enum element made_of;            /* that of the opponent in this fight */
bool element_drawing;                   /* a figure is being drawn */

/* ---- the frame ------------------------------------------------------------------------------------------------ */

/* A fight is about to begin. */
void elements_begin(void) {
    uint32_t hidden = U8(g_hidden_opponent);
    made_of = particles_smooth() && (hidden == OF_FIRE || hidden == OF_ICE) ? (enum element)hidden : NO_ELEMENT;
    drawn->count = shown->count = 0;
    vapor_clear();
}
void elements_stop(void) { made_of = NO_ELEMENT; }
bool elements_there(void) { return made_of != NO_ELEMENT; }

void elements_frame_begin(void) {
    drawn->count = 0;
    if (!made_of) return;
    gptr har = U32(g_player2);
    drawn->time = U32(g_screen + SCREEN_FRAMES);
    drawn->hurt = har && U8(har + HAR_STATE) == STATE_HURT;
}

/* Around drawing any sprite of the fight at (x, y). */
void element_part_begin(uint32_t thing, bool pose, int32_t x, int32_t y) {
    enum { MIRROR = 0x001, SHADOW = 0x010, REMAPS = 0x0E0, MIXES = 0x300, SEE_THROUGH = 0x400 };             /* as in sprite.c */
    uint32_t flags = U16(g_draw_flags);
    element_drawing = false;
    if (!made_of || drawn->count == MOST || flags & SHADOW) return;
    if (made_of == OF_ICE) element_drawing = thing && thing != GLIDE_ROBOT && flags & SEE_THROUGH;
    else element_drawing = thing == GLIDE_ROBOT + 1 && !(flags & (REMAPS | MIXES));
    if (!element_drawing) return;
    struct figure *f = &drawn->figures[drawn->count];
    f->thing = (uint16_t)thing;
    f->pose = pose;
    f->mirrored = flags & MIRROR;
    f->opacity = U8(g_draw_level);
    f->x = x, f->y = y;
    f->left = WIDTH, f->top = HEIGHT, f->right = f->bottom = 0;
    memset(f->own, 0, sizeof f->own);
    memcpy(f->behind, mem + U32(g_frame_buffer), sizeof f->behind);
}

/* A run of its pixels has been drawn to `at`. */
void element_run(gptr at, gptr from, uint32_t count, bool mirrored) {
    struct figure *f = &drawn->figures[drawn->count];
    uint32_t to = at - U32(g_frame_buffer);
    if (to >= ALL || to + count > ALL) return;
    int32_t x = (int32_t)(to % WIDTH), y = (int32_t)(to / WIDTH);
    for (uint32_t i = 0; i < count; i++) {
        uint8_t color = U8(from + (mirrored ? count - 1 - i : i));
        bool robot = color >= ROBOT_COLORS && color < 2 * ROBOT_COLORS;                 /* not its lightning */
        f->own[to + i] = robot ? (uint8_t)(1 + color % SHADES) : 0;
    }
    if (x < f->left) f->left = x;
    if (x + (int32_t)count > f->right) f->right = x + (int32_t)count;
    if (y < f->top) f->top = y;
    if (y >= f->bottom) f->bottom = y + 1;
}

void element_part_end(void) {
    if (!element_drawing) return;
    element_drawing = false;
    struct figure *f = &drawn->figures[drawn->count];
    if (f->left >= f->right) return;
    drawn->count++;
    memcpy(f->after, mem + U32(g_frame_buffer), sizeof f->after);
    f->heat = (float)heat_of_color(ROBOT_COLORS + 1);
    int32_t step = made_of == OF_ICE ? 2 : 1;              /* the frame has half of its shades */
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            uint32_t i = (uint32_t)(y * WIDTH + x);
            f->glow[i] = glow_drawn(i);
            if (!f->own[i]) continue;
            int32_t shade = f->own[i] + step * (dents_color(i, f->after[i]) - f->after[i]);
            f->own[i] = (uint8_t)(shade < 1 ? 1 : shade > SHADES ? SHADES : shade);
        }
}

/* The drawings are complete. */
void elements_frame_end(void) {
    const uint8_t *now = mem + U32(g_frame_buffer);
    if (!made_of) return;
    memcpy(drawn->frame, now, sizeof drawn->frame);
    for (int k = 0; k < drawn->count; k++)
        for (int32_t i = 0; i < ALL; i++) drawn->figures[k].seen[i] = drawn->figures[k].after[i] == now[i];
}

/* ---- their surface ----------------------------------------------------------------------------------------------- */

/* Fire as the window shows it, with a border of one pixel around it, and how it glows. What isn't covered at all is 0. */
static uint32_t picture[ALL * N * N];
static uint8_t glows[ALL * N * N];
static const struct figure *prepared;   /* the figure of the frame that is shown whose surface is known, 0 = none */

void elements_frame_shown(void) {
    if (!made_of) return;
    struct scene *s = drawn;
    drawn = shown;
    shown = s;
    prepared = 0;
}

/* At each pixel of the frame. */
static float light[ALL], bulge[ALL], height[ALL], slope_x[ALL], slope_y[ALL];

/* The average of the figure in a square around a pixel. */
static float around(const struct figure *f, const float *values, int32_t x, int32_t y, int32_t reach) {
    float sum = 0;
    int32_t n = 0;
    for (int32_t v = y - reach < f->top ? f->top : y - reach; v <= y + reach && v < f->bottom; v++)
        for (int32_t u = x - reach < f->left ? f->left : x - reach; u <= x + reach && u < f->right; u++)
            if (f->own[v * WIDTH + u]) sum += values[v * WIDTH + u], n++;
    return n ? sum / (float)n : 0;
}

/* The same of its light in a wide square, from sums over all that is above and to the left of a pixel. */
static struct { int32_t light, count; } sums[(HEIGHT + 1) * (WIDTH + 1)];
static void sums_find(const struct figure *f) {
    for (int32_t x = f->left; x <= f->right; x++) sums[f->top * (WIDTH + 1) + x].light = sums[f->top * (WIDTH + 1) + x].count = 0;
    for (int32_t y = f->top; y < f->bottom; y++) {
        int32_t bright = 0, count = 0, to = (y + 1) * (WIDTH + 1);
        sums[to + f->left].light = sums[to + f->left].count = 0;
        for (int32_t x = f->left; x < f->right; x++) {
            uint8_t own = f->own[y * WIDTH + x];
            if (own) bright += own - 1, count++;
            sums[to + x + 1].light = sums[to + x + 1 - (WIDTH + 1)].light + bright;
            sums[to + x + 1].count = sums[to + x + 1 - (WIDTH + 1)].count + count;
        }
    }
}
static float wide_light(const struct figure *f, int32_t x, int32_t y) {
    enum { REACH = 5 };
    int32_t x0 = x - REACH < f->left ? f->left : x - REACH, x1 = x + REACH + 1 > f->right ? f->right : x + REACH + 1;
    int32_t y0 = (y - REACH < f->top ? f->top : y - REACH) * (WIDTH + 1), y1 = (y + REACH + 1 > f->bottom ? f->bottom : y + REACH + 1) * (WIDTH + 1);
    int32_t bright = sums[y1 + x1].light - sums[y1 + x0].light - sums[y0 + x1].light + sums[y0 + x0].light;
    int32_t count = sums[y1 + x1].count - sums[y1 + x0].count - sums[y0 + x1].count + sums[y0 + x0].count;
    return count ? (float)bright / (float)(count * (SHADES - 1)) : 0;
}

/* How far a pixel is from the outline, going by the one at (x, y), which is `away` from it. The edge of the screen is no outline. */
static float farther(const struct figure *f, float far, int32_t x, int32_t y, float away) {
    if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) return far;
    bool inside = x >= f->left && x < f->right && y >= f->top && y < f->bottom;
    return fminf(far, (inside ? bulge[y * WIDTH + x] : 0) + away);
}

/* The slope between two pixels next to one at `i`, of which each may be outside of the figure or the screen. */
static float slope(const float *near, int32_t i, int32_t before, int32_t after, bool screen_before, bool screen_after) {
    float round = (after ? bulge[after] : screen_after ? 0 : bulge[i]) - (before ? bulge[before] : screen_before ? 0 : bulge[i]);
    return (STEEP * round + RELIEF * (near[after ? after : i] - near[before ? before : i])) / 2;
}

void surface_find(const struct figure *f) {
    static float near[ALL], rough[ALL];
    const float ASLANT = 1.4f;
    sums_find(f);
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            int32_t i = y * WIDTH + x;
            light[i] = f->own[i] ? (float)(f->own[i] - 1) / (SHADES - 1) : 0;
            bulge[i] = f->own[i] ? ROUND : 0;
        }
    for (int32_t y = f->top; y < f->bottom; y++)        /* the distances, there and back */
        for (int32_t x = f->left; x < f->right; x++) {
            float *far = &bulge[y * WIDTH + x];
            *far = farther(f, farther(f, farther(f, farther(f, *far, x, y - 1, 1), x - 1, y, 1), x - 1, y - 1, ASLANT), x + 1, y - 1, ASLANT);
        }
    for (int32_t y = f->bottom - 1; y >= f->top; y--)
        for (int32_t x = f->right - 1; x >= f->left; x--) {
            float *far = &bulge[y * WIDTH + x];
            *far = farther(f, farther(f, farther(f, farther(f, *far, x, y + 1, 1), x + 1, y, 1), x + 1, y + 1, ASLANT), x - 1, y + 1, ASLANT);
        }
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            int32_t i = y * WIDTH + x;
            if (!f->own[i]) continue;
            float rest = 1 - bulge[i] / ROUND;
            rough[i] = ROUND * sqrtf(1 - rest * rest);
            near[i] = around(f, light, x, y, 1);
            height[i] = near[i] - wide_light(f, x, y);
        }
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++)
            if (f->own[y * WIDTH + x]) bulge[y * WIDTH + x] = around(f, rough, x, y, 1);
    for (int32_t y = f->top; y < f->bottom; y++)
        for (int32_t x = f->left; x < f->right; x++) {
            int32_t i = y * WIDTH + x;
            if (!f->own[i]) continue;
            int32_t l = x > 0 && f->own[i - 1] ? i - 1 : 0, r = x < WIDTH - 1 && f->own[i + 1] ? i + 1 : 0;
            int32_t u = y > 0 && f->own[i - WIDTH] ? i - WIDTH : 0, d = y < HEIGHT - 1 && f->own[i + WIDTH] ? i + WIDTH : 0;
            slope_x[i] = slope(near, i, l, r, x > 0, x < WIDTH - 1);
            slope_y[i] = slope(near, i, u, d, y > 0, y < HEIGHT - 1);
        }
}

/* After surface_find(): the surface at a step of the frame, between the middles of four pixels. Returns how much of it the figure covers, 0..1;
   the outline is without the corners of its pixels. */
float surface_at(const struct figure *f, int32_t u, int32_t v, struct surface *p) {
    float x = ((float)u + 0.5f) / N + 0.5f, y = ((float)v + 0.5f) / N + 0.5f, all = 0;  /* one more than from the middle of the first pixel */
    int32_t left = (int32_t)x - 1, top = (int32_t)y - 1;
    float across = x - (float)(left + 1), down = y - (float)(top + 1);
    const float parts[4] = {(1 - across) * (1 - down), across * (1 - down), (1 - across) * down, across * down};
    *p = (struct surface){0, 0, 0, 0};
    for (int32_t k = 0; k < 4; k++) {
        int32_t cx = left + (k & 1), cy = top + (k >> 1);
        cx = cx < 0 ? 0 : cx >= WIDTH ? WIDTH - 1 : cx, cy = cy < 0 ? 0 : cy >= HEIGHT ? HEIGHT - 1 : cy;
        int32_t i = cy * WIDTH + cx;
        float part = parts[k];
        if (!f->own[i]) continue;
        all += part;
        p->light += light[i] * part, p->height += height[i] * part, p->slope_x += slope_x[i] * part, p->slope_y += slope_y[i] * part;
    }
    if (all > 0) p->light /= all, p->height /= all, p->slope_x /= all, p->slope_y /= all;
    float covers = (all - 0.5f) * N + 0.5f;
    return covers < 0 ? 0 : covers > 1 ? 1 : covers;
}

static float fight_time(void) { return (float)((shown->time + glide_progress()) * SECONDS); }

/* The steps of the frame that it can cover. */
struct steps steps_of(const struct figure *f) {
    struct steps s = {(f->left - 1) * N, (f->top - 1) * N, (f->right + 1) * N, (f->bottom + 1) * N};
    s.left = s.left < 0 ? 0 : s.left, s.top = s.top < 0 ? 0 : s.top;
    s.right = s.right > WIDTH * N ? WIDTH * N : s.right, s.bottom = s.bottom > HEIGHT * N ? HEIGHT * N : s.bottom;
    return s;
}

static struct ice_color colors[256];    /* the palette */

static struct ice_color palette_color(uint8_t color) {
    uint8_t r, g, b;
    vga_palette_get(color, &r, &g, &b);
    return (struct ice_color){r / 63.0f, g / 63.0f, b / 63.0f};
}

static uint32_t mixed(const struct figure *f, int32_t i, struct ice_color color, float covers) {
    if (covers > 0 && f->heat > 0 && f->own[i]) color = ice_mix(color, colors[f->after[i]], f->heat);
    if (news_photo_finds_robots) color = colors[ROBOT_COLORS + 1];
    return ice_pack(ice_mix(colors[f->behind[i]], color, covers * (float)f->opacity / 255));
}

/* Fire changes all the time, but its surface only with the frame. */
static void paint_fire(const struct figure *f) {
    enum { WHITE = 223 /* its colour fades along with the screen */, HEATS = 256, BLOCK = 2 };
    static struct embers embers[ALL * N * N];           /* covers: -1 = it isn't there */
    const float GLOWS = 9;                              /* the halo of the hottest parts, see glow.h */
    struct steps s = steps_of(f);
    struct ice_color ramp[HEATS], white = colors[WHITE];
    float time = fight_time();
    for (int i = 0; i < HEATS; i++) {
        ramp[i] = fire_color((float)i / (HEATS - 1));
        ramp[i].r *= white.r, ramp[i].g *= white.g, ramp[i].b *= white.b;
    }
    if (prepared != f) surface_find(f);
    for (int32_t v = s.top; v < s.bottom && prepared != f; v++)
        for (int32_t u = s.left; u < s.right; u++) {
            struct surface p;
            struct embers *e = &embers[v * WIDTH * N + u];
            int32_t i = v / N * WIDTH + u / N;
            float covers = surface_at(f, u, v, &p);
            bool there = f->own[i] || (covers > 0 && f->after[i] == f->behind[i]);      /* a part of the picture that isn't the robot stays */
            if (there && covers > 0) *e = fire_prepare(f, ((float)u + 0.5f) / N, ((float)v + 0.5f) / N, &p);
            e->covers = there ? covers : -1;
        }
    prepared = f;
    for (int32_t v = s.top; v < s.bottom; v += BLOCK)
        for (int32_t u = s.left; u < s.right; u += BLOCK) {
            float slow = 0, flares = 0;
            bool known = false;
            for (int32_t j = 0; j < BLOCK * BLOCK; j++) {
                int32_t x = u + j % BLOCK, y = v + j / BLOCK, i = y / N * WIDTH + x / N, to = y * WIDTH * N + x;
                const struct embers *e = &embers[to];
                picture[to] = 0;
                if (e->covers < 0) continue;
                if (!known) flares = fire_flares(f, (float)u / N, (float)v / N, time, &slow), known = true;
                float heat = e->covers > 0 ? fire_heat(e, flares, slow) : 0, glow = heat * heat * GLOWS * e->covers;
                picture[to] = mixed(f, i, ramp[(int)(heat * (HEATS - 1))], e->covers);
                glows[to] = glow > f->glow[i] ? (uint8_t)glow : f->glow[i];
            }
        }
}

/* ---- the window ------------------------------------------------------------------------------------------------- */

/* Draw one with the frame's corner at (left, top) of the window, in steps of 1/N. With a `menu` only where that isn't, nor anything
   in front of it. */
static void put(uint32_t *window, const struct figure *f, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (made_of == OF_ICE) {
        ice_draw(f, shown->frame, window, left, top, menu, first, last);
        return;
    }
    struct steps s = steps_of(f);
    paint_fire(f);
    for (int32_t v = s.top; v < s.bottom; v++) {
        int32_t y = top + v;
        if (y < 0 || y >= HEIGHT * N) continue;
        for (int32_t u = s.left; u < s.right; u++) {
            int32_t x = left + u, i = v / N * WIDTH + u / N;
            uint32_t color = picture[v * WIDTH * N + u];
            if (!color || x < 0 || x >= WIDTH * N || (menu && (menu[i] || !f->seen[i]))) continue;
            window[y * WIDTH * N + x] = color;
            glow_layer[y * WIDTH * N + x] = glows[v * WIDTH * N + u];
        }
        if (y < *first) *first = y;
        if (y >= *last) *last = y + 1;
    }
}

static void prepare(void) {
    for (int i = 0; i < 256; i++) colors[i] = palette_color((uint8_t)i);
    if (made_of == OF_ICE) ice_prepare();
}

/* Over the `frame` that is shown, whose corner is at (left, top), but not over a `menu`. `over`: all that is in front of the robots. */
void elements_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *frame, const uint8_t *over, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!made_of) return;
    prepare();
    for (int k = 0; k < shown->count; k++) {
        if (shown->figures[k].pose) continue;
        put(window, &shown->figures[k], left, top, menu, first, last);
        vapor_from(&shown->figures[k], 0, 0);
    }
    vapor_move(made_of, fight_time(), shown->hurt);
    vapor_draw(made_of, window, left, top, frame, over, first, last);
}

/* In slow motion the picture is put together from its parts (glide.c): over that of `thing`, if it is one of them, moved by
   (back_x, back_y) from where the frame has it. When all robots are there, elements_scene_end() draws what comes off them. */
void element_scene_part(uint32_t *window, uint32_t thing, int32_t back_x, int32_t back_y, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    int found = -1;
    for (int k = 0; made_of && thing && k < shown->count; k++)
        if (shown->figures[k].thing == thing && (found < 0 || shown->figures[k].pose)) found = k;
    if (found < 0) return;
    prepare();
    put(window, &shown->figures[found], left + back_x, top + back_y, 0, &first, &last);
    vapor_from(&shown->figures[found], (float)back_x / N, (float)back_y / N);
}
void elements_scene_end(uint32_t *window, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    if (!made_of) return;
    prepare();
    vapor_move(made_of, fight_time(), shown->hurt);
    vapor_draw(made_of, window, left, top, 0, 0, &first, &last);
}
