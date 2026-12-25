/* Smooth flames for the torches of the Fire Pit. Not part of the original.
 *
 * Each torch has only four pictures, shown for 4 to 8 ticks each. When the arena has been loaded, seven more are made between
 * each of them and the next, so that a burning torch looks different in nearly every frame. Their scripts stay as they are, with
 * the light on the walls that belongs to them: only the picture is another one (flames_picture). The four themselves are replaced,
 * too, by ones that are made like the others: they also have some of the wall around the flame, and other corners, so among the
 * others they would stand out for a moment, above all as the window draws the fire itself (fire.c). The fight never sees any of this:
 * what touches a robot looks for the colours of robots alone, and a frame takes as long as before (draw_list_instead).
 *
 * A picture in between comes from finding out where each pixel of a flame goes: to one of the next picture, such that all of them
 * together have the shortest ways, neighbours stay together and everything rises a little. Some find no place and go out, mostly
 * at the tips, and others are new, mostly at the bottom. */
#include <math.h>
#include <stdlib.h>

#include "flames.h"

enum { FIRST_TORCH = 1, TORCHES = 4 };                  /* animations of the arena */
enum { PICTURES = 4, STEPS = 8 /* from one picture to the next */, MOST_TICKS = 200 };
enum { WIDTH = 40, HEIGHT = 60, MOST_PIXELS = 500 /* of a flame */, SIDE = 2, ABOVE = 6 /* room around the pictures */ };

/* The colours of flames, from the darkest to the brightest: the heat of a pixel is its place here. 0 = no flame. */
enum { COLDEST = 1, HOTTEST = 9 };
static const uint8_t colors[HOTTEST + 1] = {0, 180, 181, 182, 183, 240, 241, 242, 243, 207};

typedef uint8_t picture[HEIGHT][WIDTH];                 /* the heat of its pixels */

/* ---- where the pixels go ------------------------------------------------------------------------------------ */

#define RISE 4.0                        /* pixels from one picture to the next, less close to the bottom */
#define RISES_FULLY 6.0                 /* so far above it */
#define SIDEWAYS 1.5                    /* how much worse than up and down it is to go there */
#define OTHER_HEAT 0.5                  /* what it costs to change it by 1, squared as the distances are */
#define ALONE 3.0                       /* to go elsewhere than the neighbours */
#define APPEARS 60.0
#define GOES_OUT 60.0
enum { ROUNDS = 3 /* in each the neighbours are those of the one before */, NEAR = 6 };

struct pixel { int32_t x, y, heat; };
struct way { double from_x, from_y, to_x, to_y; int32_t from_heat, to_heat; };      /* heat 0 = it isn't there */

static struct pixel from[MOST_PIXELS], to[MOST_PIXELS];
static int32_t from_count, to_count;
static int32_t costs[MOST_PIXELS][MOST_PIXELS];
static int32_t goes_to[MOST_PIXELS];    /* -1 = nowhere */
static struct way ways[2 * MOST_PIXELS];
static int32_t way_count;

static int32_t pixels_list(picture p, struct pixel *list) {
    int32_t count = 0;
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++)
            if (p[y][x] && count < MOST_PIXELS) list[count++] = (struct pixel){x, y, p[y][x]};
    return count;
}

/* Find the cheapest way to give each pixel of `from` one of `to`, or none, which costs 0 (the others are below that if they
   are worth it). This is the Hungarian method: one pixel after the other gets a place, and those before it move if that helps. */
static void assign(void) {
    enum { NOWHERE = MOST_PIXELS, START, PLACES, FAR = 1 << 30 };
    static int32_t row_price[MOST_PIXELS], price[PLACES], least[PLACES], before[PLACES], who[PLACES];
    static bool done[PLACES];
    memset(row_price, 0, sizeof row_price);
    memset(price, 0, sizeof price);
    for (int32_t j = 0; j < PLACES; j++) who[j] = -1;
    for (int32_t i = 0; i < from_count; i++) {
        for (int32_t j = 0; j < to_count; j++) least[j] = FAR;
        memset(done, 0, sizeof done);
        least[NOWHERE] = FAR;
        who[START] = i;
        int32_t at = START;
        while (at != NOWHERE && who[at] >= 0) {
            int32_t row = who[at], paid = row_price[row], step = FAR, next = NOWHERE;
            const int32_t *cost = costs[row];
            done[at] = true;
            for (int32_t j = 0; j < to_count; j++) {
                if (done[j]) continue;
                int32_t c = cost[j] - paid - price[j];
                if (c < least[j]) least[j] = c, before[j] = at;
                if (least[j] < step) step = least[j], next = j;
            }
            if (-paid < least[NOWHERE]) least[NOWHERE] = -paid, before[NOWHERE] = at;
            if (least[NOWHERE] < step) step = least[NOWHERE], next = NOWHERE;
            row_price[i] += step;
            for (int32_t j = 0; j < to_count; j++) {
                if (done[j]) row_price[who[j]] += step, price[j] -= step;
                else least[j] -= step;
            }
            least[NOWHERE] -= step;
            at = next;
        }
        for (int32_t previous; at != START; at = previous) {
            previous = before[at];
            who[at] = who[previous];
        }
    }
    for (int32_t i = 0; i < from_count; i++) goes_to[i] = -1;
    for (int32_t j = 0; j < to_count; j++)
        if (who[j] >= 0) goes_to[who[j]] = j;
}

static double square(double n) { return n * n; }

/* Work out `ways` from one picture to the next; `bottom` is the last row of a flame. */
static void ways_find(picture one, picture next, int32_t bottom) {
    enum { FINE = 16 };                                 /* costs are whole numbers of 1/16 */
    static double along_x[MOST_PIXELS], along_y[MOST_PIXELS];
    from_count = pixels_list(one, from);
    to_count = pixels_list(next, to);
    for (int32_t round = 0; round < ROUNDS; round++) {
        for (int32_t i = 0; i < from_count; i++) {
            double rise = RISE * fmin(1, (bottom - from[i].y) / RISES_FULLY);
            for (int32_t j = 0; j < to_count; j++) {
                double x = to[j].x - from[i].x, y = to[j].y - from[i].y;
                double cost = SIDEWAYS * square(x) + square(y + rise) + OTHER_HEAT * square(from[i].heat - to[j].heat);
                if (round) cost += ALONE * (square(x - along_x[i]) + square(y - along_y[i]));
                costs[i][j] = (int32_t)(FINE * (cost - APPEARS - GOES_OUT));
            }
        }
        assign();
        for (int32_t i = 0; i < from_count; i++) {      /* how the pixels around this one move */
            double sum = 1e-9, x = 0, y = 0;
            for (int32_t k = 0; k < from_count; k++) {
                int32_t dx = from[k].x - from[i].x, dy = from[k].y - from[i].y;
                if (goes_to[k] < 0 || dx < -NEAR || dx > NEAR || dy < -NEAR || dy > NEAR) continue;
                double weight = exp(-(dx * dx + dy * dy) / 8.0);
                sum += weight;
                x += weight * (to[goes_to[k]].x - from[k].x);
                y += weight * (to[goes_to[k]].y - from[k].y);
            }
            along_x[i] = x / sum;
            along_y[i] = y / sum;
        }
    }

    static bool taken[MOST_PIXELS];
    memset(taken, 0, sizeof taken);
    way_count = 0;
    for (int32_t i = 0; i < from_count; i++) {
        struct pixel a = from[i], b = {a.x, a.y, 0};
        bool goes = goes_to[i] >= 0;
        if (goes) b = to[goes_to[i]], taken[goes_to[i]] = true;
        ways[way_count++] = (struct way){a.x, a.y, b.x, goes ? b.y : a.y - RISE, a.heat, b.heat};
    }
    for (int32_t j = 0; j < to_count; j++)
        if (!taken[j]) ways[way_count++] = (struct way){to[j].x, fmin(bottom, to[j].y + RISE), to[j].x, to[j].y, 0, to[j].heat};
}

/* ---- pictures in between ------------------------------------------------------------------------------------ */

static int by_size(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

/* The picture at `part` (0..1) of the ways. It has as many pixels, and as many of each heat, as fits between the two: so the
   flame keeps its yellow core and its dark red edge. */
static void picture_between(double part, picture result) {
    enum { REACH = 2, ALL = WIDTH * HEIGHT };
    const double SPREAD = 0.6 /* pixels */, FAINTEST = 0.2;
    static double covered[ALL], weights[ALL], heat[ALL], sorted[ALL];
    memset(covered, 0, sizeof covered);
    memset(weights, 0, sizeof weights);
    memset(heat, 0, sizeof heat);
    memset(result, 0, sizeof(picture));
    for (int32_t i = 0; i < way_count; i++) {
        const struct way *w = &ways[i];
        double x = w->from_x + (w->to_x - w->from_x) * part, y = w->from_y + (w->to_y - w->from_y) * part;
        double strength = !w->to_heat ? 1 - part : !w->from_heat ? part : 1;
        double h = fmax(w->from_heat, COLDEST) * (1 - part) + fmax(w->to_heat, COLDEST) * part;
        int32_t column = (int32_t)floor(x), row = (int32_t)floor(y);
        for (int32_t v = row - REACH; v <= row + REACH + 1; v++)
            for (int32_t u = column - REACH; u <= column + REACH + 1; u++) {
                if (u < 0 || v < 0 || u >= WIDTH || v >= HEIGHT) continue;
                double near = strength * exp(-(square(u - x) + square(v - y)) / (2 * SPREAD * SPREAD));
                covered[v * WIDTH + u] += near;
                weights[v * WIDTH + u] += near * near;  /* the nearest one counts most, or the colours would blur */
                heat[v * WIDTH + u] += near * near * h;
            }
    }

    /* The pixels that are covered best. */
    int32_t wanted = (int32_t)(from_count + (to_count - from_count) * part), count = 0;
    for (int32_t i = 0; i < ALL; i++)
        if (covered[i] > FAINTEST) sorted[count++] = covered[i];
    qsort(sorted, (size_t)count, sizeof *sorted, by_size);
    double enough = count > wanted ? sorted[count - 1 - wanted] : FAINTEST;
    count = 0;
    for (int32_t i = 0; i < ALL; i++)
        if (covered[i] > enough) sorted[count++] = heat[i] /= weights[i];
    qsort(sorted, (size_t)count, sizeof *sorted, by_size);

    /* The least heat that gets each colour. */
    double limits[HOTTEST + 1] = {0}, below = 0;
    for (int32_t h = COLDEST; h <= HOTTEST; h++) {
        int32_t first = (int32_t)lround(below * count);
        limits[h] = first < count ? sorted[first] : HOTTEST + 1;
        double share = 0;
        for (int32_t i = 0; i < from_count; i++) share += from[i].heat == h ? (1 - part) / from_count : 0;
        for (int32_t j = 0; j < to_count; j++) share += to[j].heat == h ? part / to_count : 0;
        below += share;
    }
    for (int32_t i = 0; i < ALL; i++) {
        if (covered[i] <= enough) continue;
        int32_t h = COLDEST;
        while (h < HOTTEST && heat[i] >= limits[h + 1]) h++;
        result[i / WIDTH][i % WIDTH] = (uint8_t)h;
    }
}

/* ---- the torches -------------------------------------------------------------------------------------------- */

static gptr sprites;                    /* STEPS for each of the PICTURES of each torch: itself and those after it; made once and kept */
static bool made;                       /* without a mistake */
static bool burning;                    /* the screen that is shown now is the Fire Pit, and has them */
static struct {
    int32_t ticks;                      /* the length of its script */
    struct { uint8_t picture, step; } at[MOST_TICKS];
} torches[TORCHES];

static gptr sprite_between(int32_t torch, int32_t number, int32_t step) {
    return sprites + (uint32_t)((torch * PICTURES + number) * STEPS + step) * 0x10;
}

/* Read the flame in a sprite; the wall around it is in there, too. (left, top) is the picture's corner on the screen. */
static void picture_read(gptr sprite, int32_t left, int32_t top, picture p) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t x = 0, y = 0;
    memset(p, 0, sizeof(picture));
    for (uint32_t at = 0; at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) x = (int32_t)n;
        if (code == ROW) y = (int32_t)n, x = 0;
        if (code != PIXELS) continue;
        for (uint32_t i = 0; i < n; i++) {
            int32_t u = I16(sprite + SPRITE_X) - left + x + (int32_t)i, v = I16(sprite + SPRITE_Y) - top + y;
            for (uint8_t h = COLDEST; h <= HOTTEST; h++)
                if (U8(data + at + i) == colors[h] && u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT) p[v][u] = h;
        }
        at += n;
    }
}

static bool torch_make_sprites(gptr button, int32_t torch) {
    static picture pictures[PICTURES], between;
    int32_t left = SCREEN_PITCH, top = 200, right = 0, bottom = 0;
    for (uint32_t i = 0; i < PICTURES; i++) {
        gptr s = button + BTN_SPRITES + i * 0x10;
        int32_t x = I16(s + SPRITE_X), y = I16(s + SPRITE_Y), end_x = x + I16(s + SPRITE_WIDTH), end_y = y + I16(s + SPRITE_HEIGHT);
        if (!U32(s + SPRITE_DATA)) return false;
        if (x < left) left = x;
        if (y < top) top = y;
        if (end_x > right) right = end_x;
        if (end_y > bottom) bottom = end_y;
    }
    left -= SIDE;
    top -= ABOVE;
    if (right + SIDE - left > WIDTH || bottom - top > HEIGHT) return false;
    for (uint32_t i = 0; i < PICTURES; i++) picture_read(button + BTN_SPRITES + i * 0x10, left, top, pictures[i]);
    for (int32_t i = 0; i < PICTURES; i++) {
        ways_find(pictures[i], pictures[(i + 1) % PICTURES], bottom - 1 - top);
        if (!from_count || !to_count) return false;
        for (int32_t step = 0; step < STEPS; step++) {
            if (step) picture_between((double)step / STEPS, between);
            else memcpy(between, pictures[i], sizeof between);
            for (int32_t k = 0; k < WIDTH * HEIGHT; k++) between[k / WIDTH][k % WIDTH] = colors[between[k / WIDTH][k % WIDTH]];
            sprite_from_pixels(sprite_between(torch, i, step), between[0], WIDTH, left, top, WIDTH, bottom - top);
        }
    }
    return true;
}

/* Which picture to show at each tick, from the script: a letter for each picture, with a number of ticks behind it. */
static bool torch_read_script(gptr button, int32_t torch) {
    const char *script = gstr(U32(button + BTN_SCRIPT));
    int32_t numbers[MOST_TICKS], lengths[MOST_TICKS], count = 0, ticks = 0;
    for (const char *c = script; *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        if (*c >= 'A' + PICTURES || count == MOST_TICKS) return false;
        numbers[count] = *c - 'A';
        lengths[count++] = atoi(c + 1);
    }
    for (int32_t i = 0; i < count; i++) {
        bool goes_on = numbers[(i + 1) % count] == (numbers[i] + 1) % PICTURES;
        for (int32_t k = 0; k < lengths[i]; k++) {
            if (ticks == MOST_TICKS) return false;
            torches[torch].at[ticks].picture = (uint8_t)numbers[i];
            torches[torch].at[ticks++].step = (uint8_t)(goes_on ? (k * STEPS + lengths[i] / 2) / lengths[i] : 0);
        }
    }
    torches[torch].ticks = ticks;
    return ticks > 0;
}

/* The Fire Pit has just been loaded. */
void flames_prepare(gptr screen) {
    enum { LOADED = 0x40, COUNT = TORCHES * PICTURES * STEPS };
    if (!FIXED) return;
    for (int32_t i = 0; i < TORCHES; i++) {
        gptr button = BUTTON(screen, FIRST_TORCH + i);
        if (!(U8(button + BTN_STYLE) & LOADED) || U8(button + BTN_SPRITE_COUNT) < PICTURES || !torch_read_script(button, i)) return;
    }
    if (!sprites) {
        sprites = mem_alloc(COUNT * 0x10);
        for (uint32_t i = 0; i < COUNT; i++) {
            memset(mem + sprites + i * 0x10, 0, 0x10);
            sprite_init(sprites + i * 0x10);
        }
        for (int32_t i = 0; i < TORCHES; i++)
            if (!torch_make_sprites(BUTTON(screen, FIRST_TORCH + i), i)) return;
        made = true;
    }
    burning = made;
}

/* Another screen comes. */
void flames_leave(void) { burning = false; }

/* What to show at a tick of the screen's animation `number` instead of `sprite`, which its script asks for; 0 = nothing else.
   While Ice fights, there is only mist over the torches, from other pictures. */
gptr flames_picture(int32_t number, int32_t tick, gptr sprite) {
    int32_t i = number - FIRST_TORCH;
    if (!burning || i < 0 || i >= TORCHES || tick < 0) return 0;
    tick %= torches[i].ticks;
    int32_t picture = torches[i].at[tick].picture, step = torches[i].at[tick].step;
    if (step >= STEPS || sprite != BUTTON(U32(g_buttons), number) + BTN_SPRITES + (uint32_t)picture * 0x10) return 0;
    return sprite_between(i, picture, step);
}
