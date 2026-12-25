/* The end of the one-player game: the pilot in the lift, and the ship that flies to the moon. Not part of the original.
 *
 * The lift has 21 pictures, shown for 12 ticks each, and the ship 72, for 10 to 20 ticks, so both went on in jerks, 5 to 10 times
 * per second. The moon moves by whole pixels, in the end only ten times per second. The game still draws them like that, but the
 * window shows what is between the pictures, at fractions of a pixel. Each picture is seen as it is at the moment when the game
 * starts to show it, so everything takes as long as before.
 *
 * In the lift, the lamps of the shaft, their light on the wall and their reflections in the visor and on the helmet go along the
 * way that they take in the pictures (`movers`). The light on the face is a round spot that goes down at one constant speed. The
 * rest fades from one picture to the next.
 *
 * Of the ship it is worked out from its light where each picture has it, and how large and how slanted it is. In between, both
 * pictures are laid on top of each other where the ship is by then, and one fades into the other.
 *
 * Nothing of the game reads what is here. */
#include <math.h>
#include <stdlib.h>

#include "finale.h"
#include "guest.h"
#include "particles.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { BOTTOM = 150 };                  /* the text is below */
enum { SPRITE_STEP = 0x10, NO_SPRITE = WIDTH /* a sprite wider than that is an empty one */ };
#define TICKS 100.0                     /* in a second */

static enum scene { NOTHING, LIFT, SPACE } scene;

/* A frame of the game. */
struct frame {
    uint8_t scene[ALL];                 /* without the text */
    uint8_t whole[ALL];                 /* with it */
    int32_t tick;                       /* of the lift's animations, or since the ship's part began */
};
static struct frame frames[2], *drawn = &frames[0], *shown = &frames[1];
static uint8_t last_whole[ALL];         /* the frame before: the screen is copied piece by piece */
static uint8_t background[ALL];
static bool any_shown, leaving;
static int32_t ticks;                   /* since this part began */
static double tick_zero;                /* seconds: when tick 0 was */

static uint32_t palette[256];           /* the colours at this moment, for all that is drawn */

static double seconds(void) { return (double)now_ns() / 1e9; }
static double clamp01(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static int32_t channel(uint32_t color, int c) { return (int32_t)(color >> 8 * c & 0xFF); }

/* Draw a sprite over `to`, and note in `solid`, if any, where it has something: see draw_runs in sprite.c. */
static void sprite_copy(gptr sprite, uint8_t *to, uint8_t *solid) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t x = 0, y = 0;
    if (U16(sprite + SPRITE_WIDTH) > NO_SPRITE) return;
    for (uint32_t at = 0; data && at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) x = (int32_t)n;
        if (code == ROW) y = (int32_t)n, x = 0;
        if (code != PIXELS) continue;
        for (uint32_t i = 0; i < n; i++) {
            int32_t u = I16(sprite + SPRITE_X) + x + (int32_t)i, v = I16(sprite + SPRITE_Y) + y;
            if (u < 0 || v < 0 || u >= WIDTH || v >= HEIGHT) continue;
            to[v * WIDTH + u] = U8(data + at + i);
            if (solid) solid[v * WIDTH + u] = 1;
        }
        at += n;
    }
}

/* A colour of the screen's file, 0..63 each. */
static int32_t own_color(uint8_t color, int c) { return U8(g_robot_palette + color * 3u + (uint32_t)c); }

/* Where in a picture made of pixels a point of the window lies, along one axis: on pixel `first`, and `part` of it on the next
   one. A point covers `size` of a pixel, so that borders between pixels are sharp but move by less than a point. */
struct place { int32_t first; double part; };
static struct place place_of(double at, double size) {
    double from = floor(at - 0.5);
    return (struct place){(int32_t)from, clamp01((at - 0.5 - from - 0.5) / size + 0.5)};
}

/* ---- the lift: when it is loaded --------------------------------------------------------------------------- */

enum { PICTURES = 21, PICTURE_TICKS = 12, ROUND = PICTURES * PICTURE_TICKS };
enum { FACES = 3, LAMPS = 1, PILOT = 10 };              /* animations of the screen; pilots from there on */
enum { COLUMN_COLOR = 72 };                             /* what the lamps are on */

static uint8_t pictures[PICTURES][ALL];                 /* in the order they are shown, with all of their parts */
static uint8_t taken[PICTURES][ALL];                    /* 1 + the mover that a pixel belongs to */

/* What goes along a way. Its pixels are those in the box, and less than `reach` away from the point on the way, that differ from
   the background and have the right colour. */
enum kind { LIGHT, BLUE, CYAN, SHINE /* cyan while the face is lit, as eyes are blue; then blue */ };
enum { LAMP_LEFT, LAMP_RIGHT, LAMP_BEHIND };              /* the first movers */
enum { MOST_POINTS = 18 };
static const struct mover {
    enum kind kind;
    bool lamp;                                          /* they light the wall and the column in different ways */
    bool fades;                                         /* before the first picture and after the last one */
    int32_t first, last;                                /* pictures */
    int32_t left, top, right, bottom;                   /* the box */
    int32_t before_x, before_y, after_x, after_y;       /* the reach; 0 = all of the box */
    float way[MOST_POINTS][2];                          /* one point for each picture, x and y */
} movers[] = {
    {LIGHT, true, false, 3, 8, 0, 0, 66, BOTTOM, 0, 0, 0, 0, {{53, 5}, {50.7f, 30}, {48.3f, 55}, {45.7f, 82}, {43, 110}, {40.3f, 138}}},
    {LIGHT, true, false, 3, 8, 258, 0, WIDTH, BOTTOM, 0, 0, 0, 0, {{279, 5}, {281.6f, 30}, {284.2f, 55}, {287, 82}, {290, 110}, {293, 138}}},
    {LIGHT, true, false, 3, 4, 126, 0, 202, 22, 0, 0, 0, 0, {{166, 5}, {166, 30}}},
    {BLUE, false, true, 10, 13, 88, 94, 128, 130, 0, 0, 0, 0, {{122.4f, 98.3f}, {119.8f, 106.1f}, {116.2f, 115.1f}, {114.6f, 121.6f}}},
    {BLUE, false, true, 10, 13, 199, 94, 240, 130, 0, 0, 0, 0, {{203.7f, 98.6f}, {206.1f, 106.2f}, {209.9f, 114.9f}, {211.6f, 121.4f}}},
    {SHINE, false, true, 4, 20, 165, 50, 213, 113, 9, 8, 24, 26,
     {{191.8f, 54}, {192.1f, 57}, {192, 60.5f}, {191.6f, 64.4f}, {190.8f, 68.7f}, {189.8f, 73}, {188.5f, 77.2f}, {186.6f, 81.8f}, {183.8f, 86},
      {180.9f, 90.4f}, {178, 94.6f}, {175.8f, 97.3f}, {174, 99.3f}, {172.8f, 101}, {171.8f, 102.6f}, {170.8f, 103.9f}, {170, 105}}},
    {BLUE, false, true, 13, 20, 128, 80, 153, 113, 6, 6, 6, 6,
     {{135.6f, 85.5f}, {137, 88.5f}, {139, 92}, {141.4f, 95.4f}, {143.7f, 97.6f}, {146, 99.2f}, {147.8f, 100.4f}, {149.2f, 101.6f}}},
    {CYAN, false, true, 1, 4, 180, 20, 222, 50, 10, 9, 10, 9, {{193, 25.5f}, {202, 30.5f}, {207.5f, 36}, {210, 41}}},
};
enum { MOVERS = sizeof movers / sizeof *movers };
static struct box { int32_t left, top, right, bottom; } boxes[MOVERS][PICTURES];       /* of its pixels in each picture */
static uint8_t seen_on[MOVERS][ALL];                    /* nothing else of the picture is in front of it here */

/* The light on the face: a round spot with soft edges, which crosses it once. The pictures from `FACE_FROM` to `FACE_TO`, dark in the
   first and the last one, show it only three times. Its lower edge is at `lower` in picture 6 and its upper edge at `upper` in picture
   8, both measured in the middle of the edge and bent as said here, and all of it moves by `FACE_SPEED` rows in the time of a picture.
   That is so for each of the pilots. */
enum { FACE_FROM = 5, FACE_TO = 9, FACE_LEFT = 118, FACE_TOP = 50, FACE_RIGHT = 214, FACE_BOTTOM = 113 };
#define FACE_SPEED 40.0
#define FACE_SOFT 20.0                  /* rows from dark to light */
static uint8_t face_there[ALL];         /* this pixel gets light */
static uint8_t face_lit[ALL];           /* its colour in full light */

/* Where a mover is at `time`, in pictures. It goes on at the same speed before the first one and after the last one. */
static void way_at(const struct mover *m, double time, double *x, double *y) {
    int32_t count = m->last - m->first, i = (int32_t)floor(time) - m->first;
    i = i < 0 ? 0 : i >= count ? count - 1 : i;
    double part = time - m->first - i;
    *x = m->way[i][0] + (m->way[i + 1][0] - m->way[i][0]) * part;
    *y = m->way[i][1] + (m->way[i + 1][1] - m->way[i][1]) * part;
}

static bool belongs(const struct mover *m, int32_t k, int32_t x, int32_t y) {
    enum { EYES_DARK = 8 /* from this picture on */, NECK_LEFT = 200, NECK_TOP = 94 /* the wall behind it has a mover of its own */ };
    int32_t at = y * WIDTH + x, more[3];
    uint8_t now = pictures[k][at];
    if (now == background[at]) return false;
    if (m->after_x) {
        double way_x, way_y;
        way_at(m, k, &way_x, &way_y);
        if (x < way_x - m->before_x || x > way_x + m->after_x || y < way_y - m->before_y || y > way_y + m->after_y) return false;
        if (now == pictures[k - 1][at] && now == pictures[(k + 1) % PICTURES][at]) return false;
    }
    for (int c = 0; c < 3; c++) more[c] = own_color(now, c) - own_color(background[at], c);
    enum kind kind = m->kind == SHINE ? (k < EYES_DARK ? CYAN : BLUE) : m->kind;
    if (m->kind == SHINE && x >= NECK_LEFT && y >= NECK_TOP) return false;
    if (kind == BLUE) return more[2] - more[0] > 5;
    if (kind == CYAN) return more[1] - more[0] > 14 && more[2] - more[0] > 14;
    return true;
}

/* The shoulders are in front of the lamps, and the helmet of the one behind it. */
static bool lamp_seen(int32_t i, int32_t x, int32_t y) {
    enum { HELMET = 14 /* row */, WALL_FROM = 3, WALL_TO = 8 /* colours */, BESIDE = 171 /* right of its top */ };
    if (i == LAMP_LEFT) return y < 147.8 - 0.205 * x;
    if (i == LAMP_RIGHT) return y < 134.8 + 0.21 * (x - 264);
    uint8_t color = background[y * WIDTH + x];
    if (y < HELMET || (color >= WALL_FROM && color <= WALL_TO)) return true;
    return color == COLUMN_COLOR && x >= BESIDE && pictures[movers[i].first][y * WIDTH + x] != color;
}

static void movers_prepare(void) {
    memset(taken, 0, sizeof taken);
    memset(seen_on, 0, sizeof seen_on);
    for (int32_t i = 0; i < MOVERS; i++) {
        const struct mover *m = &movers[i];
        for (int32_t y = m->top; y < m->bottom; y++)
            for (int32_t x = m->left; x < m->right; x++) seen_on[i][y * WIDTH + x] = m->lamp ? lamp_seen(i, x, y) : m->kind != BLUE || m->after_x;
        for (int32_t k = m->first; k <= m->last; k++) {
            struct box *b = &boxes[i][k];
            *b = (struct box){WIDTH, HEIGHT, 0, 0};
            for (int32_t y = m->top; y < m->bottom; y++)
                for (int32_t x = m->left; x < m->right; x++) {
                    int32_t at = y * WIDTH + x;
                    if (taken[k][at] || !belongs(m, k, x, y)) continue;
                    if (m->lamp && !seen_on[i][at]) continue;
                    taken[k][at] = (uint8_t)(i + 1);
                    seen_on[i][at] = 1;
                    if (x < b->left) b->left = x;
                    if (y < b->top) b->top = y;
                    if (x >= b->right) b->right = x + 1;
                    if (y >= b->bottom) b->bottom = y + 1;
                }
        }
    }
}

/* Find what the light on the face falls on, and what that looks like in full light. */
static void face_prepare(void) {
    enum { MUCH = 12, NEAR = 2, ENOUGH = 8 /* pixels of skin or hair around one, such as an eye */ };
    static uint8_t warm[ALL];                           /* gets redder: no reflection of a lamp */
    memset(warm, 0, sizeof warm);
    memset(face_there, 0, sizeof face_there);
    for (int32_t y = FACE_TOP; y < FACE_BOTTOM; y++)
        for (int32_t x = FACE_LEFT; x < FACE_RIGHT; x++) {
            int32_t at = y * WIDTH + x, most = 0;
            uint8_t dark = pictures[FACE_FROM][at];
            for (int32_t k = FACE_FROM + 1; k < FACE_TO; k++) {
                int32_t more = 0;
                for (int c = 0; c < 3 && !taken[k][at]; c++) more += own_color(pictures[k][at], c) - own_color(dark, c);
                if (more > most) most = more, face_lit[at] = pictures[k][at];
            }
            face_there[at] = most >= MUCH;
            warm[at] = face_there[at] && own_color(face_lit[at], 0) - own_color(dark, 0) >= MUCH / 2;
        }
    for (int32_t y = FACE_TOP; y < FACE_BOTTOM; y++)
        for (int32_t x = FACE_LEFT; x < FACE_RIGHT; x++) {
            int32_t around = 0;
            for (int32_t v = y - NEAR; v <= y + NEAR; v++)
                for (int32_t u = x - NEAR; u <= x + NEAR; u++) around += warm[v * WIDTH + u];
            if (around < ENOUGH) face_there[y * WIDTH + x] = 0;
        }
}

/* How much of the light a point of the face has at `time`, in pictures, 0..1. */
static double face_light(int32_t x, int32_t y, double time) {
    const double MIDDLE = 163, lower = 91.5, upper = 88;
    double aside = (x - MIDDLE) * (x - MIDDLE);
    double below = lower - 0.007 * aside + (time - 6) * FACE_SPEED - y, above = upper + 0.016 * aside + (time - 8) * FACE_SPEED - y;
    double light = clamp01(below / FACE_SOFT + 0.5) - clamp01(above / FACE_SOFT + 0.5);
    return light < 0 ? 0 : light;
}

static bool lift_prepare(uint32_t photo) {
    static const char SCRIPT[] = "U12-T12-S12-R12-Q12-P12-O12-N12-M12-L12-K12-J12-I12-H12-G12-F12-E12-D12-C12-B12-A12-d1";
    gptr parts[2] = {BUTTON(U32(g_buttons), LAMPS), BUTTON(U32(g_buttons), PILOT + photo)};
    for (int32_t i = 0; i < 2; i++) {
        if (U8(parts[i] + BTN_SPRITE_COUNT) != PICTURES || !U32(parts[i] + BTN_SCRIPT)) return false;
        if (strncmp(gstr(U32(parts[i] + BTN_SCRIPT)), SCRIPT, sizeof SCRIPT - 1)) return false;
    }
    for (int32_t k = 0; k < PICTURES; k++) {
        memcpy(pictures[k], background, ALL);           /* the face is in there already */
        for (int32_t i = 0; i < 2; i++) sprite_copy(parts[i] + BTN_SPRITES + (uint32_t)(PICTURES - 1 - k) * SPRITE_STEP, pictures[k], NULL);
    }
    movers_prepare();
    face_prepare();
    return true;
}

/* ---- the lift: drawing it ------------------------------------------------------------------------------------- */

/* `part` of `b` over `a`, 0..256. */
static uint32_t mix(uint32_t a, uint32_t b, int32_t part) {
    uint32_t out = 0xFF000000u;
    for (int c = 0; c < 3; c++) out |= (uint32_t)((channel(a, c) * (256 - part) + channel(b, c) * part + 128) >> 8) << 8 * c;
    return out;
}

/* What a picture has at a place, without what moves. */
static uint32_t still_color(int32_t k, int32_t at) { return palette[taken[k][at] ? background[at] : pictures[k][at]]; }

/* What does not move: it fades from picture `k` to the next. In the face, this is only so for what it looks like without the light. */
static void lift_rest(uint32_t *window, int32_t k, double part) {
    int32_t next = (k + 1) % PICTURES, fades = (int32_t)lround(part * 256);
    bool lit = k >= FACE_FROM - 1 && k < FACE_TO, between = k >= FACE_FROM && k < FACE_TO;
    int32_t dark_fades = (int32_t)lround((k - FACE_FROM + part) / (FACE_TO - FACE_FROM) * 256);
    for (int32_t y = 0; y < BOTTOM; y++) {
        uint32_t *to = window + y * N * WIDTH * N;
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t at = y * WIDTH + x;
            bool face = lit && face_there[at];
            uint32_t color = face && between ? mix(still_color(FACE_FROM, at), still_color(FACE_TO, at), dark_fades)
                                             : mix(still_color(k, at), still_color(next, at), fades);
            if (face) color = mix(color, palette[face_lit[at]], (int32_t)lround(face_light(x, y, k + part) * 256));
            for (int32_t i = 0; i < N; i++) to[x * N + i] = color;
        }
        for (int32_t i = 1; i < N; i++) memcpy(to + i * WIDTH * N, to, WIDTH * N * sizeof *to);
    }
}

/* How much brighter mover `i` makes what is behind it at a point of picture `k`, added to `sum`. False if something is in front
   of that point, so that this picture doesn't tell. */
static bool mover_light(int32_t i, int32_t k, double x, double y, int32_t to, double weight, double *sum) {
    struct place across = place_of(x, 1.0 / N), down = place_of(y, 1.0 / N);
    double light[3] = {0}, known = 0;
    for (int32_t j = 0; j < 4; j++) {
        double part = (j & 1 ? across.part : 1 - across.part) * (j & 2 ? down.part : 1 - down.part);
        int32_t u = across.first + (j & 1), v = down.first + (j >> 1), at = v * WIDTH + u;
        if (part <= 0 || u < 0 || v < 0 || u >= WIDTH || v >= BOTTOM || !seen_on[i][at]) continue;
        if (movers[i].lamp && (background[at] == COLUMN_COLOR) != (background[to] == COLUMN_COLOR)) continue;
        known += part;
        if (taken[k][at] != i + 1) continue;
        for (int c = 0; c < 3; c++) light[c] += part * (channel(palette[pictures[k][at]], c) - channel(palette[background[at]], c));
    }
    if (known <= 0) return false;
    for (int c = 0; c < 3; c++) sum[c] += weight * light[c] / known;
    return true;
}

static void brighten(uint32_t *point, const double *light, double strength) {
    uint32_t color = 0xFF000000u;
    for (int c = 0; c < 3; c++) {
        double value = channel(*point, c) + light[c] * strength;
        color |= (uint32_t)lround(value < 0 ? 0 : value > 255 ? 255 : value) << 8 * c;
    }
    *point = color;
}

static void mover_draw(uint32_t *window, int32_t i, double time) {
    const struct mover *m = &movers[i];
    if (time <= m->first - 1 || time >= m->last + 1) return;
    int32_t now = (int32_t)floor(time), from[2] = {now, now + 1};
    double part = time - now, weight[2] = {1 - part, part}, x, y, dx[2], dy[2], strength = 1;
    if (now < m->first) from[0] = from[1], strength = m->fades ? part : 1;
    if (now >= m->last) from[1] = from[0], strength = m->fades ? 1 - part : 1;
    way_at(m, time, &x, &y);
    struct box b = {WIDTH, HEIGHT, 0, 0};
    for (int32_t j = 0; j < 2; j++) {
        double there_x, there_y;
        const struct box *p = &boxes[i][from[j]];
        way_at(m, from[j], &there_x, &there_y);
        dx[j] = x - there_x, dy[j] = y - there_y;
        if (p->left >= p->right) continue;
        b.left = (int32_t)fmin(b.left, floor(p->left + dx[j]) - 1), b.right = (int32_t)fmax(b.right, ceil(p->right + dx[j]) + 1);
        b.top = (int32_t)fmin(b.top, floor(p->top + dy[j]) - 1), b.bottom = (int32_t)fmax(b.bottom, ceil(p->bottom + dy[j]) + 1);
    }
    if (b.left < m->left) b.left = m->left;
    if (b.top < m->top) b.top = m->top;
    if (b.right > m->right) b.right = m->right;
    if (b.bottom > m->bottom) b.bottom = m->bottom;
    for (int32_t v = b.top * N; v < b.bottom * N; v++)
        for (int32_t u = b.left * N; u < b.right * N; u++) {
            int32_t to = v / N * WIDTH + u / N;
            if (!seen_on[i][to]) continue;
            double sum[3] = {0}, known = 0;
            for (int32_t j = 0; j < 2; j++)
                if (weight[j] > 0 && mover_light(i, from[j], (u + 0.5) / N - dx[j], (v + 0.5) / N - dy[j], to, weight[j], sum)) known += weight[j];
            if (known <= 0 || (sum[0] == 0 && sum[1] == 0 && sum[2] == 0)) continue;
            brighten(&window[v * WIDTH * N + u], sum, strength / known);
        }
}

/* The lamp behind the helmet is never seen whole, so it looks like the left one does where that is. */
static void lamp_behind_draw(uint32_t *window, double time) {
    enum { WHOLE_IN = 5 /* picture */ };
    const struct { double left, right, top, slant; } column = {157, 176, 5, 0}, other = {32, 49, 55, -0.1};     /* and the lamps on them */
    const struct mover *m = &movers[LAMP_BEHIND];
    if (time <= m->first - 1 || time >= m->last + 1) return;
    double way_x, way_y;
    way_at(m, time, &way_x, &way_y);
    for (int32_t v = 0; v < m->bottom * N; v++)
        for (int32_t u = m->left * N; u < m->right * N; u++) {
            int32_t to = v / N * WIDTH + u / N;
            if (!seen_on[LAMP_BEHIND][to]) continue;
            double x = (u + 0.5) / N, down = (v + 0.5) / N - way_y, sum[3] = {0};
            if (x < column.left) x += other.left - column.left;
            else if (x >= column.right) x += other.right - column.right;
            else x = other.left + (x - column.left) * (other.right - other.left) / (column.right - column.left);
            if (mover_light(LAMP_LEFT, WHOLE_IN, x + down * other.slant, down + other.top, to, 1, sum)) brighten(&window[v * WIDTH * N + u], sum, 1);
        }
}

static void lift_draw(uint32_t *window, double tick) {
    double time = tick / PICTURE_TICKS;
    int32_t k = (int32_t)floor(time);
    lift_rest(window, k, time - k);
    for (int32_t i = 0; i < MOVERS; i++) i == LAMP_BEHIND ? lamp_behind_draw(window, time) : mover_draw(window, i, time);
}

/* ---- the ship and the moon: when they are loaded ------------------------------------------------------------- */

enum { MOON = 30, MOON_COMES = 110 /* tick; it is there from 100 on, but starts again and again until then */ };
enum { MOST_TURNS = 20 };
static uint8_t moon[ALL], moon_solid[ALL];
static int32_t moon_left, moon_right, moon_top, moon_bottom;
static double moon_ticks[MOST_TURNS], moon_places[MOST_TURNS];      /* what its script says */
static int32_t moon_count;

/* The ship has four animations, one after the other. Each makes the next one while a picture without a ship is shown, again in
   every frame, so that one starts again and again until that is over. This makes its first picture last longer, but here all of
   it goes a little slower instead, or the ship would hesitate. */
static const struct { int32_t animation, sprites; } flights[] = {{11, 12}, {3, 20}, {4, 20}, {5, 20}};
enum { SHIPS = 72, WHOLE = 3 /* the first picture with all of the ship */, SHIP_WIDTH = 160, SHIP_HEIGHT = 70 };

/* The middle of the ship, how long it is, how much it rises along its length, and how high it is beyond that. */
enum { MIDDLE_X, MIDDLE_Y, LENGTH, RISE, THICKNESS, MEASURES };
static struct ship {
    double from;                        /* tick */
    int32_t x, y, width, height;
    uint8_t color[SHIP_WIDTH * SHIP_HEIGHT], solid[SHIP_WIDTH * SHIP_HEIGHT];
    double own[MEASURES];               /* in the picture */
    double is[MEASURES];                /* the same without the errors from pixels, for where it is shown */
} ships[SHIPS];
static double ship_ends;                /* tick */

/* The right part of the first three pictures is beyond the edge of the screen. So these are fitted to the fourth one. */
static const double cut_off[WHOLE][MEASURES] = {
    {429.10, 84.92, 74.51, -1.94, 18.42}, {338.73, 75.13, 52.70, -1.90, 15.13}, {277.82, 67.75, 39.64, -2.02, 12.33},
};

/* The next letter of a script and its number of ticks, with the last "x=" before it. False at the end. */
static bool script_next(const char **script, char *letter, int32_t *length, int32_t *x) {
    const char *s = *script;
    for (; *s && !(*s >= 'A' && *s <= 'Z'); s++)
        if (s[0] == 'x' && s[1] == '=') *x = atoi(s + 2);
    if (!*s) return false;
    *letter = *s;
    *length = atoi(s + 1);
    *script = s + 1;
    return true;
}

static void ship_measure(struct ship *s) {
    double all = 0, x = 0, y = 0, xx = 0, xy = 0, yy = 0;
    for (int32_t v = 0; v < s->height; v++)
        for (int32_t u = 0; u < s->width; u++) {
            int32_t at = v * SHIP_WIDTH + u;
            double light = 0, px = s->x + u + 0.5, py = s->y + v + 0.5;
            for (int c = 0; c < 3 && s->solid[at]; c++) light += own_color(s->color[at], c);
            all += light, x += light * px, y += light * py, xx += light * px * px, xy += light * px * py, yy += light * py * py;
        }
    if (all <= 0) all = 1;
    const double LEAST = 0.3;
    x /= all, y /= all;
    s->own[MIDDLE_X] = x, s->own[MIDDLE_Y] = y;
    s->own[LENGTH] = fmax(sqrt(fmax(xx / all - x * x, 0)), LEAST);
    s->own[RISE] = (xy / all - x * y) / s->own[LENGTH];
    s->own[THICKNESS] = fmax(sqrt(fmax(yy / all - y * y - s->own[RISE] * s->own[RISE], 0)), LEAST);
}

/* Smooth out what only comes from the ship being a few pixels large. */
static void ships_smooth(void) {
    enum { SMALL_FROM = 20 /* picture */, TIMES = 4 };
    for (int32_t m = 0; m < MEASURES; m++)
        for (int32_t n = 0; n < (m < LENGTH ? 1 : TIMES); n++) {
            double before = ships[SMALL_FROM - 1].is[m];
            for (int32_t i = SMALL_FROM; i + 1 < SHIPS; i++) {
                double now = ships[i].is[m];
                ships[i].is[m] = (before + 2 * now + ships[i + 1].is[m]) / 4;
                before = now;
            }
        }
}

static bool ships_prepare(void) {
    int32_t i = 0, ignored = 0, waits = 0;
    double tick = 0;
    for (uint32_t f = 0; f < sizeof flights / sizeof *flights; f++) {
        gptr b = BUTTON(U32(g_buttons), flights[f].animation);
        if (U8(b + BTN_SPRITE_COUNT) != flights[f].sprites || !U32(b + BTN_SCRIPT)) return false;
        const char *script = gstr(U32(b + BTN_SCRIPT));
        char letter;
        int32_t length, next = 0, first = i;
        double begins = tick;
        while (next < flights[f].sprites && script_next(&script, &letter, &length, &ignored)) {
            if (letter == 'Z') tick += length;
            if (letter == 'Z' && next == 0) continue;
            if (letter != 'A' + next) return false;
            gptr sprite = b + BTN_SPRITES + (uint32_t)next++ * SPRITE_STEP;
            struct ship *s = &ships[i++];
            static uint8_t color[ALL], solid[ALL];
            memset(solid, 0, sizeof solid);
            sprite_copy(sprite, color, solid);
            s->from = tick;
            s->x = I16(sprite + SPRITE_X), s->y = I16(sprite + SPRITE_Y);
            s->width = U16(sprite + SPRITE_WIDTH), s->height = U16(sprite + SPRITE_HEIGHT);
            if (s->x < 0 || s->y < 0 || s->width > SHIP_WIDTH || s->height > SHIP_HEIGHT) return false;
            if (s->x + s->width > WIDTH || s->y + s->height > HEIGHT) return false;
            for (int32_t v = 0; v < s->height; v++) {
                memcpy(s->color + v * SHIP_WIDTH, color + (s->y + v) * WIDTH + s->x, (size_t)s->width);
                memcpy(s->solid + v * SHIP_WIDTH, solid + (s->y + v) * WIDTH + s->x, (size_t)s->width);
            }
            tick += length;
            ship_measure(s);
        }
        if (next < flights[f].sprites) return false;
        double slower = f ? (tick - begins + waits) / (tick - begins) : 1;
        for (int32_t j = first; j < i; j++) ships[j].from = begins + (ships[j].from - begins) * slower;
        tick = begins + (tick - begins) * slower;
        waits = script_next(&script, &letter, &length, &ignored) && letter == 'Z' ? length : 0;
    }
    if (ships[0].x != 275 || ships[0].width != 45 || ships[1].x != 229 || ships[2].x != 196) return false;     /* others need another `cut_off` */
    ship_ends = tick;
    for (i = 0; i < SHIPS; i++) {
        for (int32_t m = 0; i < WHOLE && m < MEASURES; m++) ships[i].own[m] = cut_off[i][m] + (m < LENGTH ? 0.5 : 0);
        memcpy(ships[i].is, ships[i].own, sizeof ships[i].is);
    }
    ships_smooth();
    return true;
}

static bool space_prepare(void) {
    gptr b = BUTTON(U32(g_buttons), MOON), sprite = b + BTN_SPRITES;
    if (U8(b + BTN_SPRITE_COUNT) != 1 || !U32(b + BTN_SCRIPT)) return false;
    memset(moon_solid, 0, sizeof moon_solid);
    sprite_copy(sprite, moon, moon_solid);
    moon_left = I16(sprite + SPRITE_X), moon_right = moon_left + U16(sprite + SPRITE_WIDTH);
    moon_top = I16(sprite + SPRITE_Y), moon_bottom = moon_top + U16(sprite + SPRITE_HEIGHT);
    if (moon_left < 0 || moon_top < 0 || moon_right > WIDTH || moon_bottom > BOTTOM) return false;

    const char *script = gstr(U32(b + BTN_SCRIPT));
    char letter;
    int32_t length, x = 0, tick = MOON_COMES;
    for (moon_count = 0; moon_count < MOST_TURNS && script_next(&script, &letter, &length, &x); tick += length)
        moon_ticks[moon_count] = tick, moon_places[moon_count++] = x;
    return moon_count > 2 && ships_prepare();
}

/* ---- the ship and the moon: drawing them ------------------------------------------------------------------------ */

/* A smooth curve from `a` to `b`, which it leaves and reaches with these slopes; `length` is the time in between. */
static double curve(double a, double b, double slope_a, double slope_b, double length, double part) {
    double p2 = part * part, p3 = p2 * part;
    return a * (2 * p3 - 3 * p2 + 1) + b * (3 * p2 - 2 * p3) + length * (slope_a * (p3 - 2 * p2 + part) + slope_b * (p3 - p2));
}

/* The moon never turns around, so its slopes are limited (Fritsch and Butland). */
static double moon_slope(int32_t i) {
    if (i == 0 || i == moon_count - 1) return 0;
    double before = moon_ticks[i] - moon_ticks[i - 1], after = moon_ticks[i + 1] - moon_ticks[i];
    double a = (moon_places[i] - moon_places[i - 1]) / before, b = (moon_places[i + 1] - moon_places[i]) / after;
    if (a * b <= 0) return 0;
    return 3 * (before + after) / ((2 * after + before) / a + (after + 2 * before) / b);
}

static double moon_place(double tick) {
    int32_t i = 0;
    if (tick >= moon_ticks[moon_count - 1]) return moon_places[moon_count - 1];
    while (i + 2 < moon_count && tick >= moon_ticks[i + 1]) i++;
    double length = moon_ticks[i + 1] - moon_ticks[i];
    return curve(moon_places[i], moon_places[i + 1], moon_slope(i), moon_slope(i + 1), length, (tick - moon_ticks[i]) / length);
}

static void moon_draw(uint32_t *window, double tick) {
    if (tick < MOON_COMES) return;
    double dx = moon_place(tick);
    for (int32_t u = (int32_t)floor((moon_left + dx) * N); u < WIDTH * N && u < (moon_right + dx + 1) * N; u++) {
        struct place across = place_of((u + 0.5) / N - dx, 1.0 / N);
        for (int32_t y = moon_top; y < moon_bottom && u >= 0; y++) {
            double sum[3] = {0}, solid = 0;
            for (int32_t j = 0; j < 2; j++) {
                int32_t x = across.first + j;
                double part = j ? across.part : 1 - across.part;
                if (x < 0 || x >= WIDTH || !moon_solid[y * WIDTH + x]) continue;
                solid += part;
                for (int c = 0; c < 3; c++) sum[c] += part * channel(palette[moon[y * WIDTH + x]], c);
            }
            if (solid <= 0) continue;
            for (int32_t v = y * N; v < (y + 1) * N; v++) {
                uint32_t *p = &window[v * WIDTH * N + u], color = 0xFF000000u;
                for (int c = 0; c < 3; c++) color |= (uint32_t)lround(sum[c] + channel(*p, c) * (1 - solid)) << 8 * c;
                *p = color;
            }
        }
    }
}

static double ship_slope(int32_t i, int32_t m) {
    int32_t a = i > 0 ? i - 1 : 0, b = i + 1 < SHIPS ? i + 1 : SHIPS - 1;
    return (ships[b].is[m] - ships[a].is[m]) / (ships[b].from - ships[a].from);
}

/* The ship's measures at `tick`, between pictures `i` and `i` + 1, or beyond the first or last one. */
static void ship_at(int32_t i, double tick, double *is) {
    const struct ship *a = &ships[i], *b = a + 1;
    for (int32_t m = 0; m < MEASURES; m++) {
        double gone = tick - a->from;
        if (gone < 0 || i == SHIPS - 1) is[m] = a->is[m] + gone * ship_slope(i, m);
        else is[m] = curve(a->is[m], b->is[m], ship_slope(i, m), ship_slope(i + 1, m), b->from - a->from, gone / (b->from - a->from));
        if (m == LENGTH || m == THICKNESS) is[m] = fmax(is[m], 0.2);
    }
}

/* What picture `s` has at a point of the ship (along its length and its height), added to `sum`; the fourth is how solid it is.
   False if that point was beyond the edge of the screen. */
static bool ship_color(const struct ship *s, double along, double up, const double *is, double weight, double *sum) {
    double x = s->own[MIDDLE_X] + along * s->own[LENGTH], y = s->own[MIDDLE_Y] + along * s->own[RISE] + up * s->own[THICKNESS];
    if (x >= WIDTH) return false;
    struct place across = place_of(x - s->x, s->own[LENGTH] / is[LENGTH] / N), down = place_of(y - s->y, s->own[THICKNESS] / is[THICKNESS] / N);
    for (int32_t j = 0; j < 4; j++) {
        double part = weight * (j & 1 ? across.part : 1 - across.part) * (j & 2 ? down.part : 1 - down.part);
        int32_t u = across.first + (j & 1), v = down.first + (j >> 1);
        if (s->x + u >= WIDTH) u--;
        if (part <= 0 || u < 0 || v < 0 || u >= s->width || v >= s->height || !s->solid[v * SHIP_WIDTH + u]) continue;
        for (int c = 0; c < 3; c++) sum[c] += part * channel(palette[s->color[v * SHIP_WIDTH + u]], c);
        sum[3] += part;
    }
    return true;
}

static void ship_draw(uint32_t *window, double tick) {
    double is[MEASURES], part, strength = 1;
    int32_t i = 0;
    if (tick >= ship_ends) return;
    while (i + 1 < SHIPS && tick >= ships[i + 1].from) i++;
    ship_at(i, tick, is);
    if (i == SHIPS - 1) part = 0, strength = 1 - (tick - ships[i].from) / (ship_ends - ships[i].from);
    else part = clamp01((tick - ships[i].from) / (ships[i + 1].from - ships[i].from));

    double left = WIDTH, right = 0, top = BOTTOM, bottom = 0;           /* around both pictures */
    for (int32_t k = i; k <= i + 1 && k < SHIPS; k++)
        for (int32_t corner = 0; corner < 4; corner++) {
            const struct ship *s = &ships[k < WHOLE ? WHOLE : k];
            double along = (s->x + (corner & 1 ? s->width : 0) - s->own[MIDDLE_X]) / s->own[LENGTH];
            double up = (s->y + (corner & 2 ? s->height : 0) - s->own[MIDDLE_Y] - along * s->own[RISE]) / s->own[THICKNESS];
            double x = is[MIDDLE_X] + along * is[LENGTH], y = is[MIDDLE_Y] + along * is[RISE] + up * is[THICKNESS];
            left = fmin(left, x - 2), right = fmax(right, x + 2), top = fmin(top, y - 4), bottom = fmax(bottom, y + 4);
        }
    left = fmax(left, 0), right = fmin(right, WIDTH), top = fmax(top, 0), bottom = fmin(bottom, BOTTOM);

    for (int32_t v = (int32_t)(top * N); v < bottom * N; v++)
        for (int32_t u = (int32_t)(left * N); u < right * N; u++) {
            double along = ((u + 0.5) / N - is[MIDDLE_X]) / is[LENGTH];
            double up = ((v + 0.5) / N - is[MIDDLE_Y] - along * is[RISE]) / is[THICKNESS];
            double sum[4] = {0}, known = 0;
            if (part < 1 && ship_color(&ships[i], along, up, is, 1 - part, sum)) known += 1 - part;
            if (part > 0 && ship_color(&ships[i + 1], along, up, is, part, sum)) known += part;
            for (int32_t k = i + 2; known <= 0 && k <= WHOLE; k++)
                if (ship_color(&ships[k], along, up, is, 1, sum)) known = 1;
            if (known <= 0 || sum[3] <= 0) continue;
            double solid = sum[3] / known * strength;
            uint32_t *p = &window[v * WIDTH * N + u], color = 0xFF000000u;
            for (int c = 0; c < 3; c++) color |= (uint32_t)lround(fmin(sum[c] / known * strength + channel(*p, c) * (1 - solid), 255)) << 8 * c;
            *p = color;
        }
}

static void space_draw(uint32_t *window, double tick) {
    for (int32_t y = 0; y < BOTTOM; y++) {
        uint32_t *to = window + y * N * WIDTH * N;
        for (int32_t u = 0; u < WIDTH * N; u++) to[u] = palette[background[y * WIDTH + u / N]];
        for (int32_t i = 1; i < N; i++) memcpy(to + i * WIDTH * N, to, WIDTH * N * sizeof *to);
    }
    moon_draw(window, tick);
    ship_draw(window, tick);
}

/* ---- following the game ------------------------------------------------------------------------------------------ */

/* Part `part` of the ending of the pilot with picture `photo` has been loaded. */
void finale_begin(int32_t part, uint32_t photo) {
    scene = NOTHING;
    any_shown = leaving = false;
    ticks = 0;
    if (!particles_smooth() || !U8(g_melee_extra) || !U32(U32(g_buttons) + 0x14)) return;
    memcpy(background, mem + U32(U32(g_buttons) + 0x14), sizeof background);
    if (part == 1 && lift_prepare(photo)) scene = LIFT;
    if (part == 2 && space_prepare()) scene = SPACE;
}

/* The next frame comes `step` ticks after the last one. */
void finale_step(uint32_t step) { ticks += (int32_t)step; }

/* It is in the frame buffer, but not the text yet. */
void finale_drawn(void) {
    if (scene == NOTHING) return;
    memcpy(drawn->scene, mem + U32(g_frame_buffer), sizeof drawn->scene);
    drawn->tick = scene == LIFT ? I16(BUTTON(U32(g_buttons), LAMPS) + BTN_FRAME) : ticks;
}

/* How far the game is ahead of the time that the window shows, in ticks. The lift starts again and again. */
static double ahead_at(double now) {
    double ahead = shown->tick + 0.5 - (now - tick_zero) * TICKS;
    if (scene == LIFT) ahead -= ROUND * floor(ahead / ROUND + 0.5);
    return ahead;
}

/* The frame is complete, and goes to the screen now. */
void finale_frame_end(void) {
    if (scene == NOTHING) return;
    memcpy(drawn->whole, mem + U32(g_frame_buffer), sizeof drawn->whole);
    memcpy(last_whole, any_shown ? shown->whole : drawn->whole, sizeof last_whole);
    struct frame *f = drawn;
    drawn = shown;
    shown = f;

    /* The game counts whole ticks, and one or two for a frame. Follow it without its jerks. */
    enum { FARTHEST = 5 };
    double now = seconds(), ahead = ahead_at(now);
    if (!any_shown || fabs(ahead) > FARTHEST) tick_zero = now - (shown->tick + 0.5) / TICKS;
    else tick_zero -= ahead * 0.05 / TICKS;
    any_shown = true;
}

/* This part is over, but its picture stays until the next screen has faded it out. */
void finale_leave(void) {
    leaving = true;
    if (!any_shown) scene = NOTHING;
}

/* The tick it is now, with fractions. If no frame comes, everything stands still. */
static double tick_now(void) {
    enum { WAITS = 3 };
    double behind = -ahead_at(seconds()), tick = shown->tick + 0.5 + (behind > WAITS ? WAITS : behind);
    if (scene == LIFT) return tick - ROUND * floor(tick / ROUND);
    return tick < 0 ? 0 : tick;
}

/* Draw the ending as it is at this moment into `window`, all of it. `screen` is what the game shows. Returns false if there is
   nothing to draw; then the game's own picture is right. */
bool finale_draw(uint32_t *window, const uint8_t *screen) {
    if (scene == NOTHING || !any_shown) return false;
    static uint8_t other[ALL];                          /* something is on the screen that isn't part of the scene */
    uint32_t others = 0;
    for (uint32_t i = 0; i < ALL; i++) {
        other[i] = screen[i] != shown->whole[i] && screen[i] != last_whole[i];
        others += other[i];
    }
    if (others > ALL / 4) {                             /* another screen */
        if (leaving) scene = NOTHING;
        return false;
    }
    for (int i = 0; i < 256; i++) {
        uint8_t r, g, b;
        vga_palette_get(i, &r, &g, &b);
        palette[i] = r * 255u / 63 | (g * 255u / 63) << 8 | (b * 255u / 63) << 16 | 0xFF000000u;
    }
    if (scene == LIFT) lift_draw(window, tick_now());
    else space_draw(window, tick_now());
    for (int32_t i = 0; i < ALL; i++) {                 /* the text, and menus */
        if (i < BOTTOM * WIDTH && !other[i] && shown->whole[i] == shown->scene[i]) continue;
        uint32_t color = palette[other[i] ? screen[i] : shown->whole[i]];
        for (int32_t k = 0; k < N * N; k++) window[(i / WIDTH * N + k / N) * WIDTH * N + i % WIDTH * N + k % N] = color;
    }
    return true;
}
