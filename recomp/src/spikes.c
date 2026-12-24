/* Smooth spikes in the Danger Room. Not part of the original.
 *
 * Each of the five spikes that come out of the back has only five pictures, shown for 10 ticks each, and 14 when it is all the way
 * out. When the arena has been loaded, one is made for every tick between two of them, so that a spike moves in every frame. This is
 * linear: each point goes straight from where it is in one picture to where it is in the next, always at the same speed.
 *
 * A picture shows two things that move differently: the spike, and its shadow, which falls down the back wall and then along the floor.
 * They are taken apart, and each is described by its lines (columns, or rows) from one end to the other, and by where each line begins
 * and ends. The colours between these edges are stretched with them.
 *
 * The scripts stay as they are, with the time in which a spike hits: it is all the way out exactly then. The fight never sees any of
 * this: what touches a robot looks for the colours of robots alone, and a frame takes as long as before (draw_list_instead). */
#include <math.h>
#include <stdlib.h>

#include "har.h"
#include "spikes.h"

enum { FIRST_SPIKE = 1, SPIKES = 5, FROM_ABOVE = 4 /* this one points at the floor, the others to the sides */ };    /* animations of the arena */
enum { PICTURES = 5 /* the first is all the way out */, WAYS = PICTURES - 1, STEPS = 10 /* ticks from one to the next */, BETWEEN = STEPS - 1 };
enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, MOST_TICKS = 200 };
enum { FLOOR = 147 /* the row where the back wall ends and shadows bend */, LOWEST_TIP = 142 /* row of a spike */ };

/* The colours of the arena go from black to the brightest in even steps. Those of spikes also have some blue. */
enum { BLACK = 135, BRIGHTEST = 159, FIRST_COLOR = 97, LAST_COLOR = 155 };

/* ---- taking a picture apart --------------------------------------------------------------------------------- */

/* A spike or a shadow. Its lines are the columns of the screen, or the rows if `rows`. Those from `first` to `last` have something, from
   `from` until just before `to`. */
struct shape {
    bool rows;
    int32_t first, last;
    double from[WIDTH], to[WIDTH];
    double value[HEIGHT][WIDTH];        /* a spike's colour, or how dark a shadow is, 0..1; 0 = nothing there */
};
struct picture { struct shape spike, shadow; };

static double *shape_at(struct shape *s, int32_t line, int32_t across) { return s->rows ? &s->value[line][across] : &s->value[across][line]; }

/* Find the lines of a shape and their ends. False if there is nothing. */
static bool shape_measure(struct shape *s) {
    int32_t lines = s->rows ? HEIGHT : WIDTH, length = s->rows ? WIDTH : HEIGHT;
    s->first = -1;
    for (int32_t i = 0; i < lines; i++) {
        int32_t from = 0, to = length;
        while (from < length && !*shape_at(s, i, from)) from++;
        if (from == length) continue;
        while (!*shape_at(s, i, to - 1)) to--;
        if (s->first < 0) s->first = i;
        else for (int32_t k = s->last + 1; k < i; k++) {        /* close a gap */
            double part = (double)(k - s->last) / (i - s->last);
            s->from[k] = s->from[s->last] + (from - s->from[s->last]) * part;
            s->to[k] = s->to[s->last] + (to - s->to[s->last]) * part;
        }
        s->from[i] = from, s->to[i] = to, s->last = i;
    }
    return s->first >= 0;
}

/* The edges of a spike are straight, but its pixels make stairs of them, other ones in each picture. Even them out, or the pictures in
   between would get teeth. */
static void ends_smooth(const struct shape *s, double *ends) {
    enum { REACH = 6 };
    double smooth[WIDTH];
    for (int32_t i = s->first; i <= s->last; i++) {
        int32_t reach = REACH, count = 0;               /* as far to both sides, so that what is straight stays as it is */
        if (reach > i - s->first) reach = i - s->first;
        if (reach > s->last - i) reach = s->last - i;
        smooth[i] = 0;
        for (int32_t k = i - reach; k <= i + reach; k++) smooth[i] += ends[k], count++;
        smooth[i] /= count;
    }
    memcpy(ends + s->first, smooth + s->first, (size_t)(s->last - s->first + 1) * sizeof *ends);
}

static bool is_alone(uint8_t colors[HEIGHT][WIDTH], int32_t x, int32_t y) {
    for (int32_t v = y - 1; v <= y + 1; v++)
        for (int32_t u = x - 1; u <= x + 1; u++)
            if ((u != x || v != y) && u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT && colors[v][u]) return false;
    return true;
}

/* How bright a colour of the arena is, 0..1. */
static double brightness(uint8_t color) {
    return color <= BLACK || color > BRIGHTEST ? 0 : (double)(color - BLACK) / (BRIGHTEST - BLACK);
}

/* Take the spike and its shadow apart. The spike is above: in each column it goes on until something black comes, which only the
   shadow has, or a gap. It has smaller holes, too, such as the one above the ledge that some have at the back. */
static bool picture_read(gptr sprite, gptr background, bool from_above, struct picture *p) {
    enum { GAP = 6 };
    static uint8_t colors[HEIGHT][WIDTH];
    sprite_to_pixels(sprite, 0, 0, colors);
    memset(p, 0, sizeof *p);
    p->spike.rows = from_above;
    p->shadow.rows = true;
    for (int32_t x = 0; x < WIDTH; x++) {
        int32_t y = 0, end = 0;
        while (y < HEIGHT && (!colors[y][x] || is_alone(colors, x, y))) y++;
        if (y <= LOWEST_TIP) {
            int32_t gap = 0;
            for (end = y; end < HEIGHT && colors[end][x] != BLACK && gap < GAP; end++) gap = colors[end][x] ? 0 : gap + 1;
        }
        for (; y < HEIGHT; y++) {
            if (!colors[y][x] || is_alone(colors, x, y)) continue;
            if (y < end) {
                p->spike.value[y][x] = colors[y][x];
                continue;
            }
            double lit = brightness(U8(background + (uint32_t)(y * WIDTH + x))), left = brightness(colors[y][x]);
            p->shadow.value[y][x] = left < lit ? 1 - left / lit : lit > 0 ? 0 : 1;
        }
    }
    if (!shape_measure(&p->spike) || !shape_measure(&p->shadow)) return false;

    for (int32_t y = 0; y < HEIGHT; y++)                /* the shadow goes on behind the spike */
        for (int32_t x = 0; x < WIDTH; x++)
            if (p->spike.value[y][x] && y >= p->shadow.first && y <= p->shadow.last && x >= p->shadow.from[y] && x < p->shadow.to[y]) p->shadow.value[y][x] = 1;
    if (!from_above) ends_smooth(&p->spike, p->spike.from), ends_smooth(&p->spike, p->spike.to);
    return p->shadow.first < FLOOR && p->shadow.last > FLOOR;
}

/* ---- pictures in between ------------------------------------------------------------------------------------ */

static double mix(double a, double b, double part) { return a + (b - a) * part; }

/* An edge at a place along the lines, whose middles are at 0.5, 1.5 and so on. */
static double edge(const struct shape *s, const double *ends, double at) {
    at = fmin(fmax(at - 0.5, s->first), s->last);
    int32_t line = (int32_t)at;
    return line == s->last ? ends[line] : mix(ends[line], ends[line + 1], at - line);
}

/* What is at `share` (0..1) of the way from one edge to the other. Where an edge has been evened out, what is next to it counts. */
static double value_at(struct shape *s, double at, double share) {
    int32_t line = (int32_t)fmin(fmax(floor(at), s->first), s->last), length = s->rows ? WIDTH : HEIGHT;
    int32_t i = (int32_t)fmin(floor(mix(s->from[line], s->to[line], share)), ceil(s->to[line]) - 1);
    for (int32_t away = 0; away <= 1; away++) {
        if (i - away >= 0 && *shape_at(s, line, i - away)) return *shape_at(s, line, i - away);
        if (i + away < length && *shape_at(s, line, i + away)) return *shape_at(s, line, i + away);
    }
    return 0;
}

/* Go through the pixels that a shape has at `part` (0..1) of the way from `a` to `b`, with what each of these two has there. Along the
   lines, its ends move, and so does what lies between them; `bend` is a line that stays where it is, or 0. */
static void shape_between(struct shape *a, struct shape *b, int32_t bend, double part, void (*put)(int32_t x, int32_t y, double, double, double)) {
    double ends[3][3] = {{a->first, b->first}, {bend, bend}, {a->last + 1, b->last + 1}};
    for (int32_t i = 0; i < 3; i++) ends[i][2] = mix(ends[i][0], ends[i][1], part);
    for (int32_t line = (int32_t)floor(ends[0][2]); line < ends[2][2]; line++) {
        double middle = line + 0.5;
        if (middle < ends[0][2] || middle >= ends[2][2]) continue;
        const double *before = ends[bend && middle >= bend ? 1 : 0], *after = ends[bend && middle < bend ? 1 : 2];
        double share = (middle - before[2]) / (after[2] - before[2]);
        double in_a = mix(before[0], after[0], share), in_b = mix(before[1], after[1], share);
        double from = mix(edge(a, a->from, in_a), edge(b, b->from, in_b), part), to = mix(edge(a, a->to, in_a), edge(b, b->to, in_b), part);
        int32_t first = (int32_t)ceil(from - 0.5), end = (int32_t)ceil(to - 0.5);
        if (first == end) first = (int32_t)floor((from + to) / 2), end = first + 1;     /* a tip is never thinner than a pixel */
        for (int32_t i = first; i < end; i++) {
            double across = fmin(fmax((i + 0.5 - from) / (to - from), 0), 1);
            put(a->rows ? i : line, a->rows ? line : i, value_at(a, in_a, across), value_at(b, in_b, across), part);
        }
    }
}

static uint8_t result[HEIGHT][WIDTH];
static gptr background, palette;

static void put_shadow(int32_t x, int32_t y, double a, double b, double part) {
    uint8_t under = U8(background + (uint32_t)(y * WIDTH + x));
    double dark = mix(a, b, part);
    if (dark <= 0) return;
    result[y][x] = (uint8_t)(BLACK + lround(brightness(under) * (1 - dark) * (BRIGHTEST - BLACK)));
}

static void put_spike(int32_t x, int32_t y, double a, double b, double part) {
    if (part < 0.5 ? !a : !b) return;                   /* a hole */
    if (!a) a = b;
    if (!b) b = a;
    double wanted[3], best = INFINITY;
    for (uint32_t i = 0; i < 3; i++) wanted[i] = mix(U8(palette + (uint32_t)a * 3 + i), U8(palette + (uint32_t)b * 3 + i), part);
    for (uint32_t color = FIRST_COLOR; color <= LAST_COLOR; color++) {
        double distance = 0;
        for (uint32_t i = 0; i < 3; i++) distance += (U8(palette + color * 3 + i) - wanted[i]) * (U8(palette + color * 3 + i) - wanted[i]);
        if (distance < best) best = distance, result[y][x] = (uint8_t)color;
    }
}

static void picture_between(struct picture *a, struct picture *b, double part, gptr sprite) {
    memset(result, 0, sizeof result);
    shape_between(&a->shadow, &b->shadow, FLOOR, part, put_shadow);
    shape_between(&a->spike, &b->spike, 0, part, put_spike);
    int32_t left = WIDTH, top = HEIGHT, right = 0, bottom = 0;
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            if (!result[y][x]) continue;
            if (x < left) left = x;
            if (y < top) top = y;
            if (x >= right) right = x + 1;
            if (y >= bottom) bottom = y + 1;
        }
    if (right > left) sprite_from_pixels(sprite, &result[top][left], WIDTH, left, top, right - left, bottom - top);
}

/* ---- the spikes ----------------------------------------------------------------------------------------------- */

static gptr sprites;                    /* BETWEEN for each of the WAYS of each spike; made once and kept */
static bool made;                       /* without a mistake */
static bool there;                      /* the screen that is shown now is the Danger Room, and has them */
static struct {
    int32_t ticks;                      /* the length of its script */
    struct { uint8_t picture, step; } at[MOST_TICKS];   /* so many steps from this picture to the next one, which is less far out */
} spikes[SPIKES];

static gptr sprite_between(int32_t spike, int32_t number, int32_t step) {
    return sprites + (uint32_t)((spike * WAYS + number) * BETWEEN + step - 1) * 0x10;
}

static bool spike_make_sprites(gptr button, int32_t spike) {
    static struct picture pictures[PICTURES];
    for (int32_t i = 0; i < PICTURES; i++) {
        gptr sprite = button + BTN_SPRITES + (uint32_t)i * 0x10;
        if (!U32(sprite + SPRITE_DATA) || !picture_read(sprite, background, spike == FROM_ABOVE, &pictures[i])) return false;
    }
    for (int32_t i = 0; i < WAYS; i++)
        for (int32_t step = 1; step < STEPS; step++) {
            gptr sprite = sprite_between(spike, i, step);
            picture_between(&pictures[i], &pictures[i + 1], (double)step / STEPS, sprite);
            if (!U32(sprite + SPRITE_DATA)) return false;
        }
    return true;
}

/* Which picture to show at each tick, from the script: a letter for each picture, with a number of ticks behind it. On its way out a
   spike leaves each of them when its letter begins, and on its way back it gets there when the letter ends. So it moves all the time
   but while it is all the way out. */
static bool spike_read_script(gptr button, int32_t spike) {
    int32_t numbers[MOST_TICKS], lengths[MOST_TICKS], count = 0, ticks = 0;
    for (const char *c = gstr(U32(button + BTN_SCRIPT)); *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        if (*c >= 'A' + PICTURES || count == MOST_TICKS) return false;
        numbers[count] = *c - 'A';
        lengths[count++] = atoi(c + 1);
    }
    for (int32_t i = 0; i < count; i++) {
        bool goes_out = i + 1 < count && numbers[i + 1] == numbers[i] - 1, goes_back = i && numbers[i - 1] == numbers[i] - 1;
        for (int32_t k = 0; k < lengths[i]; k++) {
            if (ticks == MOST_TICKS) return false;
            int32_t picture = numbers[i], step = 0;
            if (goes_out) picture--, step = STEPS - k * STEPS / lengths[i];
            else if (goes_back) picture--, step = (k + 1) * STEPS / lengths[i];
            spikes[spike].at[ticks].picture = (uint8_t)picture;
            spikes[spike].at[ticks++].step = (uint8_t)step;
        }
    }
    spikes[spike].ticks = ticks;
    return ticks > 0;
}

/* The Danger Room has just been loaded. */
void spikes_prepare(gptr screen) {
    enum { LOADED = 0x40, COUNT = SPIKES * WAYS * BETWEEN };
    if (!FIXED || U16(screen + SCREEN_FILE_WIDTH) != WIDTH || U16(screen + SCREEN_FILE_HEIGHT) != HEIGHT) return;
    for (int32_t i = 0; i < SPIKES; i++) {
        gptr button = BUTTON(screen, FIRST_SPIKE + i);
        if (!(U8(button + BTN_STYLE) & LOADED) || U8(button + BTN_SPRITE_COUNT) != PICTURES || !spike_read_script(button, i)) return;
    }
    if (!sprites) {
        sprites = mem_alloc(COUNT * 0x10);
        if (!sprites) return;
        background = U32(screen + 0x14);
        palette = g_desert_palettes;                    /* the first one in the file, whichever is used now */
        for (uint32_t i = 0; i < COUNT; i++) {
            memset(mem + sprites + i * 0x10, 0, 0x10);
            sprite_init(sprites + i * 0x10);
        }
        for (int32_t i = 0; i < SPIKES; i++)
            if (!spike_make_sprites(BUTTON(screen, FIRST_SPIKE + i), i)) return;
        made = true;
    }
    there = made;
}

/* Another screen comes. */
void spikes_leave(void) { there = false; }

/* What to show at a tick of the screen's animation `number` instead of `sprite`, which its script asks for; 0 = nothing else. */
gptr spikes_picture(int32_t number, int32_t tick, gptr sprite) {
    int32_t i = number - FIRST_SPIKE;
    if (!there || i < 0 || i >= SPIKES || tick < 0) return 0;
    tick %= spikes[i].ticks;
    int32_t picture = spikes[i].at[tick].picture, step = spikes[i].at[tick].step;
    gptr own = BUTTON(U32(g_buttons), number) + BTN_SPRITES;
    if (sprite < own || sprite >= own + PICTURES * 0x10) return 0;
    if (step == STEPS) picture++, step = 0;             /* the next one itself */
    gptr shown = step ? sprite_between(i, picture, step) : own + (uint32_t)picture * 0x10;
    return shown == sprite ? 0 : shown;
}
