/* Dents and scratches on the robots in a fight. Not part of the original.
 *
 * The mechanic's screen after a tournament fight shows the robot with as many marks on it as it has lost health (damage_draw in
 * shop.c). Here the robots have them during the fight, too, and they are the same ones: a set of marks is laid out for each robot
 * on the mechanic's picture of it. The fight shows them on the same parts of the robot (follow.c), as large as they are there in
 * proportion, and the mechanic then shows this set as well. The more health is lost, the more of them are there. A robot that is
 * repaired for the next round has none, and gets others.
 *
 * Only the window shows them in a fight. The game looks for the robots' colours in its frame to find out what hits them, and shots,
 * shadows and light change these colours by their shades. So while the game draws a robot it is only noted which of its pixels have
 * a mark, and the frame stays as it is. The fight itself never sees any of this. */
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>

#include "dents.h"
#include "follow.h"
#include "har.h"
#include "jaguar.h"
#include "particles.h"
#include "poses.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200 };
enum { ROBOT_COLORS = 48, SHADES = 16 };                /* a robot has three colours; the second player's come after the first one's */
enum { SPRITES = 25, SPRITE_RECORD = 0x10 };            /* of a move */

#define SCALE 0.62                      /* how large the robots of fights are, compared with those on the mechanic's screen */
#define CLEARER 1.3                     /* thin scratches would be fainter here, as each pixel is larger on the robot: they change the shades by so much more */

/* ---- the marks ------------------------------------------------------------------------------------------------ */

/* What the mechanic's screen shows: its marks, and its picture of each robot, both where they are drawn from. */
enum { MARKS = 6, MARK_WIDTH = 32, MARK_HEIGHT = 24, SAME = 16, MODELS = 11, LARGEST = 160 };
static struct mark { int32_t x, y, width, height; uint8_t shades[MARK_HEIGHT][MARK_WIDTH]; } marks[MARKS];     /* sixteenths of the shade; 0 = nothing there */
static struct portrait { int32_t x, y, width, height; uint8_t colors[LARGEST][LARGEST]; } portraits[MODELS];    /* 0 = not the robot */
static uint32_t mark_count, portrait_count;

/* The pixels of a sprite: see draw_runs in sprite.c. */
static void pixels_read(uint8_t *to, int32_t pitch, int32_t rows, const uint8_t *data, uint32_t size) {
    enum { COLUMN, PIXELS, ROW, END };
    uint32_t row = 0, column = 0;
    for (uint32_t at = 0; at + 2 <= size;) {
        uint32_t code = (uint32_t)(data[at] | data[at + 1] << 8), n = code >> 2;
        at += 2;
        if ((code & 3) == END) break;
        if ((code & 3) == COLUMN) column = n;
        if ((code & 3) == ROW) row = n, column = 0;
        if ((code & 3) != PIXELS) continue;
        for (uint32_t i = 0; i < n && at + i < size; i++)
            if (row < (uint32_t)rows && column + i < (uint32_t)pitch) to[row * (uint32_t)pitch + column + i] = data[at + i];
        at += n;
    }
}

static int32_t at_most(int32_t n, int32_t most) { return n < 0 ? 0 : n > most ? most : n; }

/* They are in the file of the mechanic's screen: see screen_load and button_load in load.c, and anim_load in anim.c. */
static void marks_load(void) {
    enum { HEADER = 9, NUMBER = 4, TEXT = 12, ANIMATIONS = 50, ROBOTS = 5, DAMAGE = 9 /* VS_ROBOTS, VS_DAMAGE */, SPRITE_HEADER = 12 };
    uint32_t size = 0;
    gptr file = file_read(0x80FB1 /* "vs.bk" */, &size), button = file + HEADER, end = file + size;
    if (!file) return;
    while (button + TEXT + 2 < end && U8(button + NUMBER) < ANIMATIONS) {
        uint32_t number = U8(button + NUMBER);
        gptr at = button + TEXT, next = file + U32(button);
        if (number == ROBOTS || number == DAMAGE) {
            at += 2 + U16(at);
            uint32_t points = U16(at + 8), count = U8(at + 10);
            at += 11 + 4 * points;
            at += 2 + U16(at) + 1;
            for (uint32_t extra = U8(at++); extra && at < end; extra--) at += 2 + U16(at) + 1;
            for (; count && at + SPRITE_HEADER + U16(at) <= end; count--, at += SPRITE_HEADER + U16(at)) {
                const uint8_t *data = mem + at + SPRITE_HEADER;
                int32_t x = I16(at + 2), y = I16(at + 4), width = I16(at + 6), height = I16(at + 8);
                if (number == DAMAGE && mark_count < MARKS) {
                    struct mark *m = &marks[mark_count++];
                    m->x = x, m->y = y, m->width = at_most(width, MARK_WIDTH), m->height = at_most(height, MARK_HEIGHT);
                    pixels_read(m->shades[0], MARK_WIDTH, MARK_HEIGHT, data, U16(at));
                } else if (number == ROBOTS && portrait_count < MODELS) {
                    struct portrait *p = &portraits[portrait_count++];
                    p->x = x, p->y = y, p->width = at_most(width, LARGEST), p->height = at_most(height, LARGEST);
                    pixels_read(p->colors[0], LARGEST, LARGEST, data, U16(at));
                    for (uint32_t i = 0; i < LARGEST; i++)
                        for (uint32_t k = 0; k < LARGEST; k++)
                            if (p->colors[i][k] >= ROBOT_COLORS) p->colors[i][k] = 0;       /* the hangar */
                }
            }
        }
        if (next <= button) break;
        button = next;
    }
    mem_free(file);
}

/* ---- the spots on each robot ---------------------------------------------------------------------------------- */

enum { MOST_PICTURES = 1000, NONE = -1 };
static struct robot {
    bool asked;
    SDL_AtomicInt ready;                /* the other thread is done with it */
    int32_t count;                      /* the first one is that of the mechanic's screen, as large as in fights */
    struct body bodies[MOST_PICTURES];
    struct spots *spots;                /* for each picture */
    int16_t pictures[MOVES][SPRITES], poses[POSES_SPRITES];   /* their numbers; NONE = nothing to put marks on */
} robots[MODELS];                       /* kept until the game ends, as the pictures of a robot are always the same */

/* Go through a sprite's data: calls `run` with the place in the data of each run of pixels, and in the picture. */
static void runs_visit(gptr sprite, void (*run)(uint32_t at, int32_t x, int32_t y, uint32_t count, void *with), void *with) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t x = 0, y = 0;
    for (uint32_t at = 0; data && at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) x = (int32_t)n;
        if (code == ROW) y = (int32_t)n, x = 0;
        if (code != PIXELS) continue;
        run(at, x, y, n, with);
        at += n;
    }
}

struct copy { gptr data; uint8_t *colors; int32_t width, height, seen; };
static void run_copy(uint32_t at, int32_t x, int32_t y, uint32_t count, void *with) {
    struct copy *c = with;
    for (uint32_t i = 0; i < count; i++) {
        uint8_t color = U8(c->data + at + i);
        if (color >= 2 * ROBOT_COLORS || y >= c->height || x + (int32_t)i >= c->width) continue;        /* effects aren't a part of it */
        color %= ROBOT_COLORS;
        c->colors[y * c->width + x + (int32_t)i] = color;
        c->seen += color != 0;
    }
}

/* Copy the picture for the other thread. Returns its number, or NONE if it shows no robot, but sparks or a shot. */
static int16_t picture_add(struct robot *r, gptr sprite, int16_t before) {
    enum { SMALLEST = 300 /* pixels */ };
    struct copy c = {U32(sprite + SPRITE_DATA), 0, I16(sprite + SPRITE_WIDTH), I16(sprite + SPRITE_HEIGHT), 0};
    if (r->count == MOST_PICTURES || !c.data || c.width <= 0 || c.height <= 0 || c.width > WIDTH || c.height > HEIGHT) return NONE;
    c.colors = calloc((size_t)c.width, (size_t)c.height);
    if (!c.colors) return NONE;
    runs_visit(sprite, run_copy, &c);
    if (c.seen < SMALLEST) {
        free(c.colors);
        return NONE;
    }
    r->bodies[r->count] = (struct body){c.colors, (int16_t)c.width, (int16_t)c.height, before, false};
    return (int16_t)r->count++;
}

/* What is behind the railings in front of the robot is about like what is above or below them. */
static uint8_t portrait_color(const struct portrait *p, int32_t x, int32_t y) {
    enum { RAILING = 10 };
    int32_t up = 0, down = 0;
    if (x >= p->width || y >= p->height) return 0;
    while (up <= RAILING && (y - up < 0 || !p->colors[y - up][x])) up++;
    while (down <= RAILING && (y + down >= p->height || !p->colors[y + down][x])) down++;
    if (up > RAILING || down > RAILING) return 0;
    return p->colors[up <= down ? y - up : y + down][x];
}

/* The mechanic's picture as large as those of fights. */
static bool portrait_add(struct robot *r, const struct portrait *p) {
    enum { FINE = 3 };                                  /* looks at so many places in each pixel, across and down */
    int32_t width = (int32_t)(p->width * SCALE), height = (int32_t)(p->height * SCALE);
    uint8_t *colors = width > 0 && height > 0 ? calloc((size_t)width, (size_t)height) : 0;
    if (!colors) return false;
    for (int32_t i = 0; i < width * height; i++) {
        int32_t counts[ROBOT_COLORS / SHADES] = {0}, sums[ROBOT_COLORS / SHADES] = {0}, all = 0, best = 0;
        for (int32_t k = 0; k < FINE * FINE; k++) {
            uint8_t color = portrait_color(p, (int32_t)((i % width + (k % FINE + 0.5) / FINE) / SCALE), (int32_t)((i / width + (k / FINE + 0.5) / FINE) / SCALE));
            if (color) counts[color / SHADES]++, sums[color / SHADES] += color % SHADES, all++;
        }
        for (int32_t k = 1; k < ROBOT_COLORS / SHADES; k++)
            if (counts[k] > counts[best]) best = k;
        if (all * 2 <= FINE * FINE) continue;
        int32_t color = best * SHADES + (sums[best] + counts[best] / 2) / counts[best];
        colors[i] = (uint8_t)(color ? color : 1);
    }
    r->bodies[r->count++] = (struct body){colors, (int16_t)width, (int16_t)height, NONE, false};
    return true;
}

static void pictures_copy(struct robot *r, gptr har) {
    enum { SPRITE_COUNT = 0x0A, FIRST_SPRITE = 0x0C };
    static struct { gptr data; int16_t number; } known[MOVES * SPRITES];        /* many moves share pictures */
    uint32_t known_count = 0;
    memset(r->pictures, 0xFF, sizeof r->pictures);
    memset(r->poses, 0xFF, sizeof r->poses);
    for (uint32_t move = 1; move < MOVES; move++) {
        gptr m = MOVE(har, move);
        int16_t before = NONE;
        if (move == MOVE_SPARKS || (move >= MOVE_SCRAP && move < MOVE_SCRAP + 3)) continue;
        for (uint32_t i = 0; i < U8(m + SPRITE_COUNT) && i < SPRITES; i++) {
            gptr sprite = m + FIRST_SPRITE + i * SPRITE_RECORD;
            uint32_t k = 0;
            while (k < known_count && known[k].data != U32(sprite + SPRITE_DATA)) k++;
            if (k == known_count) known[known_count].data = U32(sprite + SPRITE_DATA), known[known_count++].number = picture_add(r, sprite, before);
            before = r->pictures[move][i] = known[k].number;
            if (before != NONE && (move == STATE_STAND || move == STATE_WON)) r->bodies[before].upright = true;
        }
    }
    for (uint32_t i = 0; i < POSES_SPRITES; i++) {
        gptr sprite = poses_sprite(har_side(har), i);
        if (sprite && jaguar_made(har_side(har), sprite) < 0) r->poses[i] = picture_add(r, sprite, NONE);              /* see made_put for the others */
    }
}

static SDL_Thread *thread;
static struct robot *wanted[2];

static int robots_follow(void *unused) {
    (void)unused;
    for (uint32_t i = 0; i < 2; i++) {
        struct robot *r = wanted[i];
        if (!r) continue;
        spots_follow(r->bodies, r->count, 0, r->spots);
        for (int32_t k = 0; k < r->count; k++) free((void *)r->bodies[k].colors);
        SDL_SetAtomicInt(&r->ready, 1);
    }
    return 0;
}

static int32_t model_of(uint32_t side) { return I16(U32(g_player1 + 4 * side) + HAR_MODEL); }

/* A fight is about to begin, and both robots are loaded. Their first marks are needed some seconds later. */
void dents_prepare(void) {
    static bool loaded;
    if (!particles_smooth()) return;
    if (!loaded) marks_load();
    loaded = true;
    if (thread) SDL_WaitThread(thread, NULL);           /* it is done long ago, unless the last fight was given up at once */
    thread = NULL;
    memset(wanted, 0, sizeof wanted);
    for (uint32_t side = 0; side < 2 && mark_count && portrait_count == MODELS; side++) {
        int32_t model = model_of(side);
        if (model < 0 || model >= MODELS || robots[model].asked) continue;
        struct robot *r = &robots[model];
        r->asked = true;
        if (!portrait_add(r, &portraits[model])) continue;
        pictures_copy(r, U32(g_player1 + 4 * side));
        r->spots = calloc((size_t)r->count, sizeof *r->spots);
        if (r->spots) wanted[side] = r;
    }
    if (wanted[0] || wanted[1]) thread = SDL_CreateThread(robots_follow, "dents", NULL);
}

/* ---- which marks a robot has ---------------------------------------------------------------------------------- */

/* damage_draw draws 170 marks when all of the health is lost. Each takes four of the game's random numbers, which repeat after 256:
   so only the first 64 are in places of their own, and all others go over these again and make them deeper. */
enum { ALL_LOST = 170, PLACES = 64 };
static struct layout {
    uint32_t pattern, made;             /* other marks for each robot and round; `made` = the ones that are laid out, 0 = none */
    int32_t model;
    struct place {
        uint8_t mark, flags;            /* as damage_draw gives them to sprite_draw_with2: 1 = mirrored */
        int32_t x, y;
        int32_t left, top;              /* the mark's corner in the picture of the robot */
        bool hits;                      /* something of the robot; then a place on that, in the middle of what it hits */
        double middle_x, middle_y;
    } places[PLACES];
} layouts[2] = {{.pattern = 1}, {.pattern = 1000001}};

/* So many marks belong to the health a pilot's robot has lost. */
static int32_t marks_wanted(uint32_t side) {
    gptr pilot = U32(g_pilot1 + 4 * side);
    int32_t most = I16(pilot + PILOT_HEALTH_MAX), left = I16(pilot + PILOT_HEALTH);
    return most <= 0 || left >= most ? 0 : (most - left) * ALL_LOST / most;
}

/* Always the same for a number. */
static uint32_t scattered(uint32_t n) {
    n = (n ^ 0x9E3779B9u) * 0x85EBCA6Bu;
    n = (n ^ n >> 13) * 0xC2B2AE35u;
    return n ^ n >> 16;
}

/* The shade of a mark at a pixel of the robot's picture; 0 = it doesn't change that one. */
static uint8_t place_shade(const struct layout *l, const struct place *p, int32_t x, int32_t y) {
    const struct portrait *robot = &portraits[l->model];
    const struct mark *m = &marks[p->mark];
    int32_t u = x - p->left, v = y - p->top;
    if (x < 0 || y < 0 || x >= robot->width || y >= robot->height || !robot->colors[y][x]) return 0;
    if (u < 0 || v < 0 || u >= m->width || v >= m->height) return 0;
    return m->shades[v][p->flags & 1 ? m->width - 1 - u : u];
}

/* Lay out the marks of a robot, as damage_draw does: anywhere in the left half of the screen, so that many miss the robot. */
static void layout_make(struct layout *l, int32_t model) {
    enum { SPREAD_X = 160, SPREAD_Y = 140, ROBOT_X = 160 /* robot_picture_draw */ };
    const struct portrait *robot = &portraits[model];
    l->made = l->pattern, l->model = model;
    for (uint32_t i = 0; i < PLACES; i++) {
        struct place *p = &l->places[i];
        uint32_t n = l->pattern * PLACES * 4 + i * 4;
        p->flags = (uint8_t)(scattered(n) % 3);
        p->y = (int32_t)(scattered(n + 1) % SPREAD_Y), p->x = (int32_t)(scattered(n + 2) % SPREAD_X);
        p->mark = (uint8_t)(scattered(n + 3) % mark_count);
        const struct mark *m = &marks[p->mark];         /* see place_x and place_y in sprite.c */
        p->left = (p->flags & 1 ? p->x + 1 - m->x - m->width : p->x + m->x) - ROBOT_X - robot->x;
        p->top = p->y + m->y - robot->y;
        double x = 0, y = 0, count = 0, nearest = 1e9;
        for (int32_t k = 0; k < m->width * m->height; k++)
            if (place_shade(l, p, p->left + k % m->width, p->top + k / m->width)) x += k % m->width, y += k / m->width, count++;
        p->hits = count > 0;
        for (int32_t k = 0; k < m->width * m->height; k++) {
            double away = hypot(k % m->width - x / count, k / m->width - y / count);
            if (!place_shade(l, p, p->left + k % m->width, p->top + k / m->width) || away >= nearest) continue;
            nearest = away;
            p->middle_x = p->left + k % m->width + 0.5, p->middle_y = p->top + k / m->width + 0.5;
        }
    }
}

/* The mark number `i` that the mechanic's screen draws on the first player's robot, if this has had some in its last fight. */
bool dents_mark(int32_t i, int32_t *x, int32_t *y, uint32_t *which, uint32_t *flags) {
    const struct layout *l = &layouts[0];
    if (!FIXED || !l->made || l->made != l->pattern || I8(U32(g_pilot1) + PILOT_MODEL) != l->model) return false;
    const struct place *p = &l->places[i % PLACES];
    *x = p->x, *y = p->y, *which = p->mark, *flags = p->flags;
    return true;
}

/* The robot's picture with the marks, 0 = nothing there. Each pixel is looked at in FINE x FINE places, as the marks are smaller here:
   a pixel gets the average of what they would be on the mechanic's screen. */
enum { FINE = 3 };
static struct { int32_t width, height; uint8_t colors[HEIGHT][WIDTH], fine[HEIGHT * FINE][WIDTH * FINE]; } picture;

/* Where a place of the robot is in this picture of it: as far from the nearest spot as in the first picture. */
static bool place_find(const struct robot *r, int32_t number, const struct place *p, double *x, double *y) {
    const double FARTHEST = 12;
    const struct spots *first = &r->spots[0], *here = &r->spots[number];
    double nearest = FARTHEST;
    for (int32_t i = 0; i < here->count; i++) {
        const struct spot *s = &here->spots[i], *from = &first->spots[s->number];      /* there they are in the order of their numbers */
        double u = p->middle_x * SCALE - from->x - 0.5, v = p->middle_y * SCALE - from->y - 0.5;
        if (hypot(u, v) >= nearest) continue;
        nearest = hypot(u, v);
        *x = s->x + 0.5 + u, *y = s->y + 0.5 + v;
    }
    return nearest < FARTHEST;
}

/* One changes the shades that are there already, exactly as `darken` in shop.c does. */
static void mark_put(const struct layout *l, const struct place *p, double x, double y) {
    const struct mark *m = &marks[p->mark];
    int32_t x0 = (int32_t)((x + (p->left - p->middle_x) * SCALE) * FINE) - 1, x1 = x0 + (int32_t)(m->width * SCALE * FINE) + 3;
    int32_t y0 = (int32_t)((y + (p->top - p->middle_y) * SCALE) * FINE) - 1, y1 = y0 + (int32_t)(m->height * SCALE * FINE) + 3;
    for (int32_t v = y0 < 0 ? 0 : y0; v < y1 && v < picture.height * FINE; v++)
        for (int32_t u = x0 < 0 ? 0 : x0; u < x1 && u < picture.width * FINE; u++) {
            uint32_t color = picture.fine[v][u], shade;
            if (!color) continue;
            shade = place_shade(l, p, (int32_t)floor(p->middle_x + ((u + 0.5) / FINE - x) / SCALE), (int32_t)floor(p->middle_y + ((v + 0.5) / FINE - y) / SCALE));
            if (!shade) continue;
            shade = color % SHADES * shade / SAME;
            picture.fine[v][u] = (uint8_t)(color - color % SHADES + (shade < SHADES ? shade : SHADES - 1));
        }
}

/* Put so many marks on the robot in `picture`. */
static void marks_put(const struct robot *r, int32_t number, struct layout *l, int32_t count) {
    double x[PLACES], y[PLACES];
    bool there[PLACES];
    for (int32_t v = 0; v < picture.height * FINE; v++)
        for (int32_t u = 0; u < picture.width * FINE; u++) picture.fine[v][u] = picture.colors[v / FINE][u / FINE];
    for (int32_t i = 0; i < PLACES; i++) there[i] = l->places[i].hits && i < count && place_find(r, number, &l->places[i], &x[i], &y[i]);
    for (int32_t i = 0; i < count; i++)
        if (there[i % PLACES]) mark_put(l, &l->places[i % PLACES], x[i % PLACES], y[i % PLACES]);
    for (int32_t v = 0; v < picture.height; v++)
        for (int32_t u = 0; u < picture.width; u++) {
            uint32_t color = picture.colors[v][u], sum = 0;
            if (!color) continue;
            for (int32_t k = 0; k < FINE * FINE; k++) sum += picture.fine[v * FINE + k / FINE][u * FINE + k % FINE] % SHADES;
            double own = color % SHADES, shade = own + ((double)sum / (FINE * FINE) - own) * CLEARER;
            int32_t shown = (int32_t)lround(shade < 0 ? 0 : shade > SHADES - 1 ? SHADES - 1 : shade);
            if (color < SHADES && !shown) shown = 1;    /* its darkest shade isn't the robot's, but nothing */
            picture.colors[v][u] = (uint8_t)(color - color % SHADES + (uint32_t)shown);
        }
}

/* ---- noting them while the frame is drawn --------------------------------------------------------------------- */

/* For a pixel with a mark the colour it has in the frame and the one to show. Both 0 = none. What has another colour by now is
   covered by something. */
struct note { uint8_t color, dented; };
static struct note notes[WIDTH * HEIGHT], notes_kept[WIDTH * HEIGHT], notes_shown[WIDTH * HEIGHT];
static uint8_t frame_drawn[WIDTH * HEIGHT], frame_shown[WIDTH * HEIGHT];
static bool drawing, complete, any_drawn, any_shown;
bool dents_noted;                       /* there are some in this frame, so all that is drawn has to be looked at */

static bool on_robot;                   /* a robot with marks is being drawn */
static gptr robot_data;
static uint8_t dented[0x10000];         /* for each pixel in its data the colour with the marks */

static void run_take(uint32_t at, int32_t x, int32_t y, uint32_t count, void *with) {
    (void)with;
    for (uint32_t i = 0; i < count && y < HEIGHT && x + (int32_t)i < WIDTH; i++) {
        uint8_t color = U8(robot_data + at + i);
        picture.colors[y][x + (int32_t)i] = color < 2 * ROBOT_COLORS ? color % ROBOT_COLORS : 0;
    }
}
static void run_dent(uint32_t at, int32_t x, int32_t y, uint32_t count, void *with) {
    (void)with;
    for (uint32_t i = 0; i < count && at + i < sizeof dented; i++) {
        uint8_t color = U8(robot_data + at + i), marked = y < HEIGHT && x + (int32_t)i < WIDTH ? picture.colors[y][x + (int32_t)i] : 0;
        dented[at + i] = marked ? (uint8_t)(color - color % ROBOT_COLORS + marked) : color;
    }
}

void dents_frame_begin(bool fight) {
    drawing = fight && particles_smooth();
    if (dents_noted) memset(notes, 0, sizeof notes);
    dents_noted = false;
}

/* The number of a robot's picture. */
static int32_t picture_of(const struct robot *r, uint32_t side, gptr sprite) {
    uint32_t at = sprite - MOVE(U32(g_player1 + 4 * side), 0), move = at / 0x230, i = (at % 0x230 - 0x0C) / SPRITE_RECORD;
    if (move < MOVES && i < SPRITES) return r->pictures[move][i];
    for (i = 0; i < POSES_SPRITES; i++)
        if (sprite == poses_sprite(side, i)) return r->poses[i];
    return NONE;
}

/* How much the marks change the shades of one of the game's pictures, kept for some of them. */
enum { KEPT = 6 };
struct changes { gptr data; uint32_t pattern; int32_t count; int8_t shades[PICTURE_HEIGHT][PICTURE_WIDTH]; };
static const struct changes *changes_of(uint32_t side, gptr sprite, const struct robot *r, struct layout *l, int32_t count) {
    static struct changes kept[2][KEPT];
    static uint32_t next[2];
    static uint8_t own[HEIGHT][WIDTH];
    int32_t number = picture_of(r, side, sprite);
    if (number == NONE) return 0;
    for (uint32_t i = 0; i < KEPT; i++)
        if (kept[side][i].data == U32(sprite + SPRITE_DATA) && kept[side][i].pattern == l->made && kept[side][i].count == count) return &kept[side][i];
    struct changes *c = &kept[side][next[side]++ % KEPT];
    c->data = U32(sprite + SPRITE_DATA), c->pattern = l->made, c->count = count;
    picture.width = I16(sprite + SPRITE_WIDTH), picture.height = I16(sprite + SPRITE_HEIGHT);
    robot_data = c->data;
    memset(picture.colors, 0, sizeof picture.colors);
    runs_visit(sprite, run_take, 0);
    memcpy(own, picture.colors, sizeof own);
    marks_put(r, number, l, count);
    for (int32_t y = 0; y < PICTURE_HEIGHT; y++)
        for (int32_t x = 0; x < PICTURE_WIDTH; x++) c->shades[y][x] = (int8_t)(picture.colors[y][x] % SHADES - own[y][x] % SHADES);
    return c;
}

/* Put the marks on one of the pictures between two poses (jaguar.c), from the poses that its pixels are from. Looked for anew in each of these pictures, they
   would jump to and fro, as they are only found about where they are. */
static void made_put(uint32_t side, gptr sprite, int32_t number, const struct robot *r, struct layout *l, int32_t count) {
    static int8_t shades[HEIGHT][WIDTH];
    struct { gptr sprite; const struct changes *changes; } last = {0, 0};
    const int32_t width = I16(sprite + SPRITE_WIDTH), height = I16(sprite + SPRITE_HEIGHT);
    for (int32_t y = 0; y < height; y++)
        for (int32_t x = 0; x < width; x++) {
            int32_t u, v;
            gptr from = jaguar_origin(side, number, x, y, &u, &v);
            if (from && from != last.sprite) last.sprite = from, last.changes = changes_of(side, from, r, l, count);
            shades[y][x] = from && last.changes && u < PICTURE_WIDTH && v < PICTURE_HEIGHT ? last.changes->shades[v][u] : 0;
        }
    picture.width = width, picture.height = height;
    robot_data = U32(sprite + SPRITE_DATA);
    memset(picture.colors, 0, sizeof picture.colors);
    runs_visit(sprite, run_take, 0);
    for (int32_t y = 0; y < height; y++)
        for (int32_t x = 0; x < width; x++) {
            int32_t color = picture.colors[y][x], shade = color % SHADES + shades[y][x], darkest = color < SHADES;   /* the first one isn't the robot's, but nothing */
            if (color) picture.colors[y][x] = (uint8_t)(color - color % SHADES + (shade < darkest ? darkest : shade > SHADES - 1 ? SHADES - 1 : shade));
        }
}

/* Around drawing a sprite. */
void dents_sprite_begin(gptr sprite, uint32_t thing) {
    on_robot = false;
    if (!drawing || thing < GLIDE_ROBOT || thing >= GLIDE_ANIMATION) return;
    uint32_t side = thing - GLIDE_ROBOT;
    struct layout *l = &layouts[side];
    int32_t model = model_of(side), count = marks_wanted(side), number;
    if (!count && l->made == l->pattern) l->pattern++;
    if (!count || model < 0 || model >= MODELS || !SDL_GetAtomicInt(&robots[model].ready)) return;
    const int32_t made = jaguar_made(side, sprite);
    if (made >= 0) {
        if (l->made != l->pattern || l->model != model) layout_make(l, model);
        made_put(side, sprite, made, &robots[model], l, count);
        runs_visit(sprite, run_dent, 0);
        on_robot = dents_noted = true;
        return;
    }
    if ((number = picture_of(&robots[model], side, sprite)) == NONE) return;
    picture.width = I16(sprite + SPRITE_WIDTH), picture.height = I16(sprite + SPRITE_HEIGHT);
    robot_data = U32(sprite + SPRITE_DATA);
    memset(picture.colors, 0, sizeof picture.colors);
    runs_visit(sprite, run_take, 0);
    if (l->made != l->pattern || l->model != model) layout_make(l, model);
    marks_put(&robots[model], number, l, count);
    runs_visit(sprite, run_dent, 0);
    on_robot = dents_noted = true;
}
void dents_sprite_end(void) { on_robot = false; }

/* A run of its pixels has been drawn to `at`. `shaded`: with half of its shade (shade_dithered in screen.c), as when it is frozen. */
void dents_run(gptr at, gptr from, uint32_t count, bool mirrored, bool shaded) {
    uint32_t to = at - U32(g_frame_buffer);
    if (to >= WIDTH * HEIGHT || to + count > WIDTH * HEIGHT) return;
    for (uint32_t i = 0; i < count; i++) {
        gptr source = from + (mirrored ? count - 1 - i : i);
        uint8_t now = U8(at + i), color = U8(source);
        struct note *n = &notes[to + i];
        if (!on_robot) {                                /* something else, which can have the same colour */
            if (n->dented && color == now) *n = (struct note){0, 0};
            continue;
        }
        uint8_t marked = dented[(source - robot_data) & 0xFFFF];
        if (color == now) *n = marked != color ? (struct note){now, marked} : (struct note){0, 0};
        else if (shaded && color < 2 * ROBOT_COLORS && now / SHADES == color / SHADES && marked != color)
            *n = (struct note){now, (uint8_t)(now - color % SHADES / 2 + marked % SHADES / 2)};
    }
}

/* Around drawing a pose that isn't left in the frame (pose_draw in sprite.c). */
void dents_pose_begin(void) {
    if (drawing) memcpy(notes_kept, notes, sizeof notes);
}
void dents_pose_end(void) {
    if (drawing) memcpy(notes, notes_kept, sizeof notes);
}

/* What the window shows for a pixel of the frame being drawn. */
uint8_t dents_color(uint32_t pixel, uint8_t color) {
    return dents_noted && notes[pixel].dented && notes[pixel].color == color ? notes[pixel].dented : color;
}

/* Put them on a copy of the frame; for the news on the last one of the fight itself, when nobody looks for robots in it any more. */
void dents_put(uint8_t *frame) {
    if (!dents_noted) return;
    for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) frame[i] = dents_color(i, frame[i]);
}

/* The drawings are complete. A menu may be drawn over them. */
void dents_frame_end(void) {
    complete = true;
    any_drawn = dents_noted;
    if (any_drawn) memcpy(frame_drawn, mem + U32(g_frame_buffer), sizeof frame_drawn);
    drawing = false;
}

/* The frame goes to the screen now. */
void dents_frame_shown(void) {
    if (!complete) return;                              /* the same one again, as when a menu closes */
    complete = false;
    any_shown = any_drawn;
    if (!any_shown) return;
    memcpy(notes_shown, notes, sizeof notes_shown);
    memcpy(frame_shown, frame_drawn, sizeof frame_shown);
}

/* ---- the window ----------------------------------------------------------------------------------------------- */

/* Put them on the picture of the screen, whose memory is shown from `origin` on. */
void dents_show(uint8_t *rgba, uint32_t origin) {
    enum { PAUSED = 2 };
    if (!any_shown) return;
    const gptr screen = U32(g_screen + SCREEN_PIXELS2);
    uint32_t others = 0;
    for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) others += U8(screen + i) != frame_shown[i];
    if (others > WIDTH * HEIGHT / 2 && !(U8(g_replay_flags) & PAUSED)) {        /* another screen has taken its place; menus are large, too */
        any_shown = false;
        return;
    }
    for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) {
        uint32_t from = origin + i - screen;
        if (from >= WIDTH * HEIGHT || !notes_shown[from].dented || U8(screen + from) != notes_shown[from].color) continue;
        uint8_t rgb[3];
        vga_palette_get(notes_shown[from].dented, &rgb[0], &rgb[1], &rgb[2]);
        for (int k = 0; k < 3; k++) rgba[4 * i + k] = (uint8_t)(rgb[k] * 255 / 63);
    }
}
