/* What the game has painted into its pictures and the window draws itself: electricity (electric.c) and fire (fire.c). Not part of
 * the original.
 *
 * The game's frame keeps what is painted, as the game looks there for the robots' colours to find out what hits them, and it hides
 * some. So it is taken out of the window's picture alone, and what it hid of the robot is filled in from around it. This file does
 * that, and knows where in each frame there is any and what has been drawn over it. The fight itself never sees any of this. All
 * times are in the game's frames, so everything slows down and stops with the fight. */
#include <stdlib.h>

#include "glow.h"
#include "har.h"
#include "icepit.h"
#include "painter.h"
#include "particles.h"
#include "runtime.h"

enum { WIDTH = PA_WIDTH, HEIGHT = PA_HEIGHT, ALL = PA_ALL, N = PARTICLE_SCALE, POWER_PLANT = 2 };
static const struct painter *const painters[PAINTED_KINDS] = {[ELECTRICITY] = &electricity, [FIRE] = &fire};

/* ---- what is painted in a sprite ------------------------------------------------------------------------------- */

enum { KEEP = -2, NOTHING = -1 };       /* in `below`: not painted, and nothing of the sprite is behind it */
enum { MOST_LOOKS = 1024 };
static struct look *looks[MOST_LOOKS];

static void looks_forget(void) {
    for (int i = 0; i < MOST_LOOKS; i++) {
        if (!looks[i]) continue;
        if (looks[i]->own) painters[looks[i]->kind]->forget(looks[i]->own);
        free(looks[i]->below);
        free(looks[i]);
    }
    memset(looks, 0, sizeof looks);
}

int16_t picture[DOWN * ACROSS];
uint8_t painted[DOWN * ACROSS];

/* Read a sprite: see draw_runs in sprite.c. */
static void picture_read(gptr sprite, int32_t width, int32_t height) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t row = 0, column = 0;
    for (int32_t i = 0; i < DOWN * ACROSS; i++) picture[i] = -1;
    for (uint32_t at = 0; at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) column = (int32_t)n;
        if (code == ROW) row = (int32_t)n, column = 0;
        if (code != PIXELS) continue;
        for (int32_t i = 0; i < (int32_t)n && row < height; i++)
            if (column + i < width) picture[place(column + i, row)] = U8(data + at + (uint32_t)i);
        at += n;
    }
}

static bool one_ramp(int32_t a, int32_t b) {            /* shades of the same colour */
    enum { ROBOTS = 96, OF_ROBOTS = 16, OF_OTHERS = 8 };
    return a < ROBOTS && b < ROBOTS ? a / OF_ROBOTS == b / OF_ROBOTS : a >= ROBOTS && b >= ROBOTS && a / OF_OTHERS == b / OF_OTHERS;
}

/* What is behind the painted pixels: something of the robot if that is on most sides of them, in the colours to both sides. */
static void below_find(struct look *l) {
    enum { FAR = 11, MOST_SIDES = 5 };
    for (int32_t y = 0; y < l->height; y++)
        for (int32_t x = 0; x < l->width; x++) {
            int32_t i = place(x, y), sides = 0, away[8], seen[8], best = 1000;
            int16_t *to = &l->below[y * l->width + x];
            *to = KEEP;
            if (!painted[i]) continue;
            *to = NOTHING;
            for (int k = 0; k < 8; k++) {
                away[k] = 0, seen[k] = -1;
                for (int32_t u = x, v = y, n = 1; n <= FAR; n++) {
                    u += k >= 1 && k <= 3 ? 1 : k >= 5 ? -1 : 0, v += k >= 3 && k <= 5 ? 1 : k == 7 || k <= 1 ? -1 : 0;
                    if (u < 0 || v < 0 || u >= l->width || v >= l->height) break;
                    if (painted[place(u, v)]) continue;
                    if (is_unpainted(place(u, v))) seen[k] = picture[place(u, v)], away[k] = n, sides++;
                    break;                              /* it is over there */
                }
            }
            if (sides < MOST_SIDES) continue;
            for (int k = 0; k < 4; k++) {               /* the two opposite sides that are nearest */
                int32_t a = seen[k], b = seen[k + 4], both = away[k] + away[k + 4];
                if (a < 0 || b < 0 || both >= best) continue;
                best = both;
                *to = (int16_t)(one_ramp(a, b) ? a + ((b - a) * away[k] + (b > a ? both : -both) / 2) / both : away[k] <= away[k + 4] ? a : b);
            }
        }
}

static struct look *look_make(gptr sprite, uint32_t thing) {
    struct look *l = calloc(1, sizeof *l);
    if (!l) return 0;
    l->sprite = sprite, l->data = U32(sprite + SPRITE_DATA);
    l->width = I16(sprite + SPRITE_WIDTH), l->height = I16(sprite + SPRITE_HEIGHT);
    if (!l->data || l->width <= 0 || l->height <= 0 || l->width > WIDTH || l->height > HEIGHT) return l;
    picture_read(sprite, l->width, l->height);
    for (int k = NOT_PAINTED + 1; k < PAINTED_KINDS && !l->own; k++) {
        memset(painted, 0, sizeof painted);
        l->own = painters[l->kind = (enum painted)k]->make(sprite, thing, l);
    }
    if (l->own && (l->below = malloc((size_t)(l->width * l->height) * sizeof *l->below))) below_find(l);
    else l->kind = NOT_PAINTED;
    return l;
}

/* What is in a sprite, worked out when it is drawn for the first time in a fight: that takes a few milliseconds at most. */
static const struct look *look_of(gptr sprite, uint32_t thing) {
    uint32_t at = scramble(sprite, U32(sprite + SPRITE_DATA)) % MOST_LOOKS;
    for (int i = 0; i < MOST_LOOKS; i++, at = (at + 1) % MOST_LOOKS) {
        if (!looks[at]) return looks[at] = look_make(sprite, thing);
        if (looks[at]->sprite == sprite && looks[at]->data == U32(sprite + SPRITE_DATA)) return looks[at];
    }
    return 0;
}

/* ---- the fence of the Power Plant ----------------------------------------------------------------------------------- */

/* The lightning there strikes the towers outside. In front of them are the fence, with its posts, chains and the rail on top, and the
   platform it stands on. The colours don't tell, as all of it is blue on a blue sky, so this was measured in the picture (ARENA2.BK). */
enum { PLATFORM = 123 /* the first row */, LAST_ROW = PLATFORM - 1 };
static const struct post {
    float top, left, right, left_below, right_below;    /* its first row; its edges at the top of the screen and at LAST_ROW */
    float near;                                         /* how large it is, compared to those at the back */
} posts[] = {
    {0, -3, 5, -7, 0, 2.52f}, {0, 28, 33, 21, 28, 2.07f}, {0, 48, 53, 43, 49, 1.745f}, {2, 63, 67, 59, 63, 1.51f},
    {16, 75.5f, 78.5f, 71, 75, 1.35f}, {26, 84, 87, 80, 83.5f, 1.214f}, {34, 91, 93.5f, 87.5f, 90.5f, 1.095f},
    {41, 96, 97.5f, 93.6f, 96.4f, 1}, {41, 120.5f, 123, 119, 121.6f, 1}, {41, 145, 148, 145, 147.4f, 1}, {41, 170, 172, 170, 172.4f, 1},
    {41, 195.5f, 197.6f, 197, 199, 1}, {41, 220.5f, 222.5f, 222, 225, 1},
    {34, 224, 227.5f, 227, 230, 1.095f}, {26, 230.5f, 234.5f, 234, 237, 1.214f}, {16, 239.5f, 243.7f, 243, 246, 1.35f},
    {2, 250.5f, 255.3f, 254, 258, 1.51f}, {0, 265.5f, 271, 269.7f, 274, 1.745f}, {0, 285, 291, 290, 295, 2.07f}, {0, 312, 330, 318, 330, 2.52f},
};
static const float chains[] = {48, 62, 75.7f, 89.7f, 104, 119.6f};      /* the rows where they hang on the posts at the back */
static uint8_t fence[ALL];              /* where any of it is */

static void post_draw(const struct post *p) {
    for (int32_t y = (int32_t)p->top; y < PLATFORM; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            float down = (y + 0.5f) / LAST_ROW, at = x + 0.5f;
            if (at >= p->left + (p->left_below - p->left) * down && at < p->right + (p->right_below - p->right) * down) fence[y * WIDTH + x] = 1;
        }
}

/* The chain that hangs on two posts next to each other, on the row `height` of those at the back. */
static void chain_draw(const struct post *a, const struct post *b, float height) {
    enum { STEPS = 200 };
    const float EYE = 115.2f, SAGS = 3;                 /* the row that is as high as the eye; how far it hangs down, at the back */
    for (int k = 0; k <= STEPS; k++) {
        float part = (float)k / STEPS, near = 1 / ((1 - part) / a->near + part / b->near);
        float across = a->near == b->near ? part : (near - a->near) / (b->near - a->near);
        float y = EYE + near * (height - EYE + SAGS * 4 * part * (1 - part)), down = y / LAST_ROW;
        float x_a = (a->left + a->right + (a->left_below + a->right_below - a->left - a->right) * down) / 2;
        float x_b = (b->left + b->right + (b->left_below + b->right_below - b->left - b->right) * down) / 2;
        int32_t x = (int32_t)floorf(x_a + (x_b - x_a) * across), end = (int32_t)floorf(y + near / 2 + 0.5f);
        for (int32_t v = (int32_t)floorf(y - near / 2 + 0.5f); v < end; v++)
            if (x >= 0 && x < WIDTH && v >= 0 && v < PLATFORM) fence[v * WIDTH + x] = 1;
    }
}

static void fence_find(void) {
    enum { RAIL = 37, RAIL_END = 43, RAIL_LEFT = 93, RAIL_RIGHT = 221 };
    enum { POSTS = sizeof posts / sizeof *posts, CHAINS = sizeof chains / sizeof *chains };
    if (fence[ALL - 1]) return;                         /* it is always the same */
    memset(fence + PLATFORM * WIDTH, 1, ALL - PLATFORM * WIDTH);
    for (int32_t y = 0; y < RAIL_END; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            float u = x + 0.5f, v = y + 0.5f;
            bool left = u >= 62 + 0.74f * v && u < 71.5f + 0.69f * v, right = u >= 250 - 0.8f * v && u < 258 - 0.93f * v;
            if (left || right || (y >= RAIL && x >= RAIL_LEFT && x < RAIL_RIGHT)) fence[y * WIDTH + x] = 1;
        }
    for (int i = 0; i < POSTS; i++) post_draw(&posts[i]);
    for (int i = 0; i + 1 < POSTS; i++)
        for (int k = 0; k < CHAINS; k++) chain_draw(&posts[i], &posts[i + 1], chains[k]);
}

/* For sparks and scrap outside of it (fence.c): where it is in front of the sky, above PLATFORM. */
const uint8_t *painted_fence(void) {
    fence_find();
    return fence;
}

/* ---- the frame ---------------------------------------------------------------------------------------------------- */

enum { MOST = 72 /* things in a frame */, AROUND = 26 /* pixels around each */, POOL = 1 << 20 };
struct scene { int count; bool choosing; uint32_t used; struct thing things[MOST]; uint8_t after[POOL], covered[POOL]; };
static struct scene scenes[2], *drawn = &scenes[0], *shown = &scenes[1];
static bool was_there;                  /* in the frame before the one that is shown */
static bool complete;                   /* a frame has been drawn that hasn't been shown yet */

/* The frame without them: where one is seen, what is below that and how that shines. */
struct below { bool there; uint8_t paint, color, glow; };
static struct below below[ALL], below_shown[ALL];
static uint8_t before[ALL], before_glow[ALL];

/* What is in front of the parts of the arena among them: the fence, and all that isn't the arena's, such as the bars. */
static uint8_t hidden[ALL], hidden_shown[ALL];
static uint8_t taken[ALL], taken_shown[ALL];            /* the same without the fence, for what is inside of it, but behind the robots */
static uint8_t arena_own[ALL];          /* 1 more than the colour that such a part has there, which also counts as the arena */
static uint8_t has_own[ALL];

/* What the sprite that is being drawn has at each place of the screen, as in `below` of its look; all of it is in `mapped`. */
static int16_t map[ALL];
static struct lit mapped;
static bool map_ready;

/* The screen for choosing a robot shows Electra, too. It has no frames of a fight, so there the time is the real one. */
static bool choosing;                   /* it is being drawn */

static uint32_t frames;                 /* so many have been shown */
static double time_from;                /* and where in this time the window was when the last one came */

void painted_clear(void) {
    drawn->count = shown->count = 0;
    was_there = complete = false;
    drawn->choosing = shown->choosing = false;
    looks_forget();
    for (int k = NOT_PAINTED + 1; k < PAINTED_KINDS; k++) painters[k]->clear();
}

enum { MIRROR = 0x001, FLIP = 0x004, SHADOW = 0x010, REMAP = 0x0E0, SECOND = 0x800 };          /* as in sprite.c */

/* Whether a sprite has something that the window draws. */
bool painted_is(gptr sprite, uint32_t thing, uint32_t mode) {
    if (mode & (SHADOW | REMAP) || U8(g_draw_scale) != 100 || U8(g_draw_scale_x) != 100 || (!thing && !choosing)) return false;
    const struct look *l = look_of(sprite, thing);
    return l && l->own;
}

/* Where the first pixel of a sprite drawn at (x, y) is, and in which direction the others follow: see place_x and place_y in sprite.c. */
static void corner_of(gptr sprite, int32_t x, int32_t y, uint32_t mode, int32_t *left, int32_t *top) {
    *left = mode & MIRROR ? x - I16(sprite + SPRITE_X) : x + I16(sprite + SPRITE_X);
    *top = mode & FLIP ? y - I16(sprite + SPRITE_Y) : y + I16(sprite + SPRITE_Y);
}

/* What it covers, and so many pixels around that, on the screen. */
static struct lit box_of(gptr sprite, int32_t x, int32_t y, uint32_t mode, int32_t more) {
    int32_t left, top, width = I16(sprite + SPRITE_WIDTH), height = I16(sprite + SPRITE_HEIGHT);
    corner_of(sprite, x, y, mode, &left, &top);
    if (mode & MIRROR) left -= width - 1;
    if (mode & FLIP) top -= height - 1;
    struct lit b = {left - more, top - more, left + width + more, top + height + more};
    if (b.x0 < 0) b.x0 = 0;
    if (b.y0 < 0) b.y0 = 0;
    if (b.x1 > WIDTH) b.x1 = WIDTH;
    if (b.y1 > HEIGHT) b.y1 = HEIGHT;
    if (b.x1 < b.x0) b.x1 = b.x0;
    if (b.y1 < b.y0) b.y1 = b.y0;
    return b;
}

/* Around drawing a sprite, or only a part of it, that the window needs without what is painted. */
void painted_hide_begin(gptr sprite, int32_t x, int32_t y, uint32_t mode) {
    const struct look *l = look_of(sprite, 0);
    if (!l || !l->own) return;
    if (!map_ready) mapped = (struct lit){0, 0, WIDTH, HEIGHT};
    for (int32_t v = mapped.y0; v < mapped.y1; v++)
        for (int32_t u = mapped.x0; u < mapped.x1; u++) map[v * WIDTH + u] = KEEP;
    map_ready = true;
    mapped = box_of(sprite, x, y, mode, 0);
    int32_t left, top;
    corner_of(sprite, x, y, mode, &left, &top);
    for (int32_t v = mapped.y0; v < mapped.y1; v++)
        for (int32_t u = mapped.x0; u < mapped.x1; u++) {
            int16_t color = l->below[(mode & FLIP ? top - v : v - top) * l->width + (mode & MIRROR ? left - u : u - left)];
            map[v * WIDTH + u] = mode & SECOND && color >= 0 && color < 48 ? color + 48 : color;
        }
}
void painted_hide_end(void) {
    for (int32_t v = mapped.y0; map_ready && v < mapped.y1; v++)
        for (int32_t u = mapped.x0; u < mapped.x1; u++) map[v * WIDTH + u] = KEEP;
    if (map_ready) mapped = (struct lit){0, 0, 0, 0};
}

/* Whether the pixel that has just been drawn is painted so, and the robot's `color` behind it, or 0 = nothing. */
bool painted_hides(uint32_t pixel, uint8_t *color) {
    if (!map_ready || map[pixel] == KEEP) return false;
    *color = map[pixel] == NOTHING ? 0 : (uint8_t)map[pixel];
    return true;
}

static const uint8_t *frame_now(void) { return mem + U32(g_frame_buffer); }

void painted_frame_begin(void) {
    memset(below, 0, sizeof below);
    memset(has_own, 0, sizeof has_own);
    drawn->count = 0;
    drawn->used = 0;
    drawn->choosing = choosing;
}

/* A sprite is about to be drawn at (x, y). */
void painted_part_begin(gptr sprite, int32_t x, int32_t y, uint32_t mode) {
    struct lit b = box_of(sprite, x, y, mode, 0);
    const uint8_t *now = frame_now();
    for (int32_t v = b.y0; v < b.y1; v++)
        for (int32_t i = v * WIDTH + b.x0; i < v * WIDTH + b.x1; i++) before[i] = now[i], before_glow[i] = glow_drawn((uint32_t)i);
}

/* It has been drawn. In the window `shown_sprite` takes its place, or it is the same. Stays mapped until painted_hide_end. */
void painted_part_end(gptr sprite, gptr shown_sprite, uint32_t thing, int32_t x, int32_t y, uint32_t mode, uint32_t opacity) {
    struct lit b = box_of(shown_sprite, x, y, mode, AROUND);
    uint32_t size = (uint32_t)((b.x1 - b.x0) * (b.y1 - b.y0));
    if (drawn->count == MOST || drawn->used + size > POOL) return;      /* too much: this one stays as it is painted */
    const uint8_t *now = frame_now();
    bool outside = !choosing && thing > GLIDE_ANIMATION && thing <= GLIDE_ANIMATION + 12;       /* the later ones aren't parts of an arena */
    painted_hide_begin(sprite, x, y, mode);
    for (int32_t v = mapped.y0; v < mapped.y1; v++)
        for (int32_t i = v * WIDTH + mapped.x0; i < v * WIDTH + mapped.x1; i++) {
            struct below *at = &below[i];
            if (now[i] == before[i]) continue;
            if (outside) has_own[i] = 1, arena_own[i] = now[i];
            if (map[i] == KEEP) continue;
            if (map[i] != NOTHING) *at = (struct below){true, 0, (uint8_t)map[i], 0};
            else if (!at->there || at->paint != before[i]) *at = (struct below){true, 0, before[i], before_glow[i]};
            at->paint = now[i];
            if (outside) arena_own[i] = at->color;
        }
    const struct look *l = look_of(shown_sprite, thing);
    if (!l || !l->own) return;
    struct thing *t = &drawn->things[drawn->count++];
    int32_t left, top;
    corner_of(shown_sprite, x, y, mode, &left, &top);
    *t = (struct thing){.thing = thing, .look = l, .mirrored = mode & MIRROR, .flipped = mode & FLIP, .outside = outside,
                        .opacity = (float)(opacity & 0xFF) / 255, .x0 = b.x0, .y0 = b.y0, .x1 = b.x1, .y1 = b.y1};
    t->x = left + t->mirrored, t->y = top + t->flipped;
    t->after = drawn->after + drawn->used, t->covered = drawn->covered + drawn->used;
    drawn->used += size;
    for (int32_t v = b.y0; v < b.y1; v++) memcpy(t->after + (v - b.y0) * (b.x1 - b.x0), now + v * WIDTH + b.x0, (size_t)(b.x1 - b.x0));
}

static bool is_paint(const struct below *b, uint8_t color) { return b->there && b->paint == color; }

/* The frame is complete: take them out of this copy of it. */
void painted_frame_end(uint8_t *frame) {
    complete = true;
    for (int k = 0; k < drawn->count; k++) {
        const struct thing *t = &drawn->things[k];
        for (int32_t v = t->y0, n = 0; v < t->y1; v++)
            for (int32_t i = v * WIDTH + t->x0; i < v * WIDTH + t->x1; i++, n++) t->covered[n] = frame[i] != t->after[n] && !is_paint(&below[i], frame[i]);
    }
    for (uint32_t i = 0; i < ALL; i++) {
        below[i].there = is_paint(&below[i], frame[i]);
        if (below[i].there) frame[i] = below[i].color;
    }
    const gptr background = U32(U32(g_buttons) + 0x14); /* the arena without anything in it, see screen_collect_drawings */
    if (drawn->choosing || !background) return;
    bool fenced = arena_base() == POWER_PLANT;
    if (fenced) fence_find();
    for (uint32_t i = 0; i < ALL; i++) {
        taken[i] = frame[i] != U8(background + i) && !(has_own[i] && frame[i] == arena_own[i]);
        hidden[i] = taken[i] || (fenced && fence[i]);
    }
}

/* Around drawing the screen for choosing a pilot or a robot. */
static uint8_t choice[ALL];             /* its last frame without them */
void painted_choice_begin(void) {
    if (!(choosing = particles_smooth())) return;
    painted_frame_begin();
}
bool painted_choice(void) { return choosing; }
void painted_choice_end(void) {
    if (!choosing) return;
    memcpy(choice, frame_now(), sizeof choice);
    painted_frame_end(choice);
    choosing = false;
}
bool painted_choice_shown(void) { return shown->choosing; }

/* ---- time ------------------------------------------------------------------------------------------------------------ */

static double real_time(void) { return (double)now_ns() / 1e9 * 47.8; }        /* in frames of a fight */

static double time_now(void) { return shown->choosing ? real_time() : time_from + (frames - time_from) * glide_progress(); }
static double part_now(void) { return shown->choosing ? real_time() - floor(real_time()) : glide_progress(); }

static bool anything_loose(void) {
    bool any = false;
    for (int k = NOT_PAINTED + 1; k < PAINTED_KINDS; k++) any |= painters[k]->loose();
    return any;
}

static void step(void) {
    for (int k = NOT_PAINTED + 1; k < PAINTED_KINDS; k++) painters[k]->step(shown->things, shown->count);
}

/* The frame, now without them, goes to the screen. In a pause no time goes by. Call it before glide_frame_shown. */
void painted_frame_shown(bool goes_on) {
    static double last;                                 /* real time */
    if (!complete) return;                              /* the same one again, as when a menu closes */
    complete = false;
    if (!drawn->choosing) {
        time_from = shown->choosing ? frames : time_now();
        if (goes_on) frames++;
        if (time_from < (double)frames - 2) time_from = (double)frames - 2;
    }
    was_there = shown->count;
    struct scene *s = drawn;
    drawn = shown;
    shown = s;
    drawn->count = 0;
    memcpy(below_shown, below, sizeof below_shown);
    memcpy(hidden_shown, hidden, sizeof hidden_shown);
    memcpy(taken_shown, taken, sizeof taken_shown);
    if (shown->choosing) {
        const int MOST_STEPS = 10;
        double now = floor(real_time());
        int steps = now - last < MOST_STEPS ? (int)(now - last) : MOST_STEPS;
        for (last = now; steps > 0; steps--) step();
    } else if (goes_on) {
        step();
    }
}

/* ---- the window ------------------------------------------------------------------------------------------------------ */

float lights[HEIGHT][WIDTH];
struct lit lit;

/* Put `lights` into the window, with the frame's corner at (left, top), in steps of 1/N; not where `t` is covered, or one of the others
   is in front of it. */
static void lights_put(const struct painter *painter, uint32_t *window, int32_t left, int32_t top, const struct thing *t, const uint8_t *front, const uint8_t *front2,
                       const uint8_t *menu, int32_t *first, int32_t *last) {
    for (int32_t y = lit.y0; y < lit.y1; y++)
        for (int32_t x = lit.x0; x < lit.x1; x++) {
            float light = lights[y][x];
            int32_t i = y * WIDTH + x;
            uint32_t color;
            uint8_t glow;
            if (light == 0) continue;
            lights[y][x] = 0;
            if ((front && front[i]) || (front2 && front2[i]) || (menu && menu[i])) continue;
            if (t && x >= t->x0 && x < t->x1 && y >= t->y0 && y < t->y1 && t->covered[(y - t->y0) * (t->x1 - t->x0) + x - t->x0]) continue;
            if (!painter->color_of(light, &color, &glow)) continue;
            for (int32_t v = top + y * N; v < top + (y + 1) * N; v++)
                for (int32_t u = left + x * N; u < left + (x + 1) * N; u++) {
                    if (u < 0 || v < 0 || u >= WIDTH * N || v >= HEIGHT * N) continue;
                    window[v * WIDTH * N + u] = color;
                    glow_layer[v * WIDTH * N + u] = glow;
                    if (v < *first) *first = v;
                    if (v >= *last) *last = v + 1;
                }
        }
}

static void lit_begin(void) { lit = (struct lit){WIDTH, HEIGHT, 0, 0}; }

/* Whether there is any, or has been in the frame before, which can still be on a part of the screen. */
bool painted_there(void) { return !shown->choosing && (shown->count || was_there || anything_loose()); }

/* How the frame without them shines where one was. */
bool painted_glow_below(uint32_t pixel, uint8_t *glow) {
    if (!shown->count || !below_shown[pixel].there) return false;
    *glow = below_shown[pixel].glow;
    return true;
}

static void thing_draw(uint32_t *window, const struct thing *t, bool can_be_covered, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    const struct painter *painter = painters[t->look->kind];
    lit_begin();
    painter->draw(t, time_now());
    lights_put(painter, window, left, top, can_be_covered ? t : 0, t->outside && arena_base() == POWER_PLANT ? fence : 0, 0, menu, first, last);
}

static void colors_prepare(void) {
    for (int k = NOT_PAINTED + 1; k < PAINTED_KINDS; k++) painters[k]->colors();
}

/* Draw them over the frame. */
void painted_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    if (!shown->count) return;
    colors_prepare();
    for (int k = 0; k < shown->count; k++) thing_draw(window, &shown->things[k], true, left, top, menu, first, last);
}

/* In slow motion the picture is put together from its parts (glide.c): draw that of `thing`, when the rest of it is there. */
void painted_scene_draw(uint32_t *window, uint32_t thing, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    for (int k = 0; k < shown->count && thing; k++) {
        if (shown->things[k].thing != thing) continue;
        colors_prepare();
        thing_draw(window, &shown->things[k], false, left, top, 0, &first, &last);
    }
}

/* What has come off them: what is `behind` the robots, which are at `front`, or before them. In slow motion there is no `front`, as
   the robots are drawn over it afterwards. */
void painted_loose_draw(uint32_t *window, int32_t left, int32_t top, bool behind, const uint8_t *front, const uint8_t *menu, int32_t *first, int32_t *last) {
    float part = (float)part_now();
    for (int k = NOT_PAINTED + 1; k < PAINTED_KINDS; k++) {
        if (!painters[k]->loose()) continue;
        painters[k]->colors();
        for (enum layer layer = behind ? OUTSIDE : IN_FRONT; layer <= (behind ? BEHIND : IN_FRONT); layer++) {
            const uint8_t *hides = layer == OUTSIDE ? hidden_shown : layer == BEHIND && front ? taken_shown : 0;
            lit_begin();
            painters[k]->loose_draw(layer, part);
            lights_put(painters[k], window, left, top, 0, hides, behind ? front : 0, menu, first, last);
        }
    }
}

/* Draw them over the screen for choosing a robot, with the frame's corner at (left, top). `screen` is what the game shows. False if
   there is none, or that is something else. */
bool painted_choice_draw(uint32_t *window, const uint8_t *screen, int32_t left, int32_t top, int32_t *first, int32_t *last) {
    if (!shown->choosing || (!shown->count && !anything_loose())) return false;
    static uint8_t other[ALL];                          /* what has been drawn over the frame, such as names and boxes */
    uint32_t others = 0;
    *first = HEIGHT * N, *last = 0;
    for (uint32_t i = 0; i < ALL; i++) {
        other[i] = shown->count && screen[i] != choice[i] && !is_paint(&below_shown[i], screen[i]);
        others += other[i];
    }
    if (others > ALL / 4) return false;
    for (int32_t i = 0; i < ALL; i++) {                 /* the frame without it, and one pixel around that, as it may be stretched differently */
        bool ray = false;
        for (int32_t v = -1; v <= 1 && !ray; v++)
            for (int32_t u = -1; u <= 1 && !ray; u++) {
                int32_t k = i + v * WIDTH + u;
                ray = k >= 0 && k < ALL && below_shown[k].there;
            }
        if (!ray || other[i]) continue;
        uint8_t r, g, b;
        vga_palette_get(is_paint(&below_shown[i], screen[i]) ? below_shown[i].color : screen[i], &r, &g, &b);
        for (int32_t k = 0; k < N * N; k++) {
            int32_t sx = left + i % WIDTH * N + k % N, sy = top + i / WIDTH * N + k / N;
            if (sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) continue;
            window[sy * WIDTH * N + sx] = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16 | 0xFF000000u;
            if (sy < *first) *first = sy;
            if (sy >= *last) *last = sy + 1;
        }
    }
    painted_draw(window, left, top, other, first, last);
    painted_loose_draw(window, left, top, false, 0, other, first, last);
    return *first < *last;
}
