/* Marks in the sand of the Desert: footprints, trails, and holes where something hits the ground. Not part of the original.
 *
 * The sand has a height at each place of the ground. Whatever touches it presses it down, and what it pushes away piles up
 * around it; where that gets too steep the sand slides back. The wind (wind.c) undoes the marks: slowly while there is only a breeze,
 * and within seconds in a gust. Between the rounds, when it gets later in the Desert, more time goes by.
 *
 * In the picture the sand has colours of its own, from dark to bright, at every time of day. A mark makes some pixels of the
 * background darker or brighter by choosing another one of these, before anything else is drawn on it. So shadows, the slow
 * motion and the photo for the news need to know nothing of it. The fight doesn't either, and nothing in it may read what is
 * here: it looks for the robots' colours in the frame (anim_hit_test), and the sand never gets one of those. */
#include <math.h>

#include "har.h"
#include "icepit.h"
#include "particles.h"
#include "sand.h"
#include "tags.h"
#include "wind.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, GROUND = 190 };
enum { DARKEST = 97, BRIGHTEST = 127 };                 /* the colours of the sand; no others in the picture are among them */
enum { MARK_DARKEST = 101, MARK_BRIGHTEST = 120 };      /* of these, for marks: the darkest would be black in a shadow, and only the dunes are white */

/* The ground, from the foot of the dunes to the lower edge of the screen, in cells: so many for each pixel across and down.
   Lengths are in pixels as large as they are where the robots fight, see struct room in particles.c. */
enum { FIRST_ROW = 145, ROWS = HEIGHT - FIRST_ROW, FINER = 2, ACROSS = WIDTH * FINER, DOWN = ROWS * FINER };
#define HORIZON 97.0
#define DISTANCE 290.0
#define STEEPEST 0.6                    /* sand doesn't stay steeper than that: about 31 degrees */
#define DEEPEST 9.0
#define HIGHEST 3.5

static float height[DOWN][ACROSS];      /* 0 = as in the arena's picture */
static float wide[DOWN], deep[DOWN];    /* the size of the cells in a row */
static bool held[DOWN][ACROSS];         /* something stands there: the sand can't slide into that */
static uint8_t picture[HEIGHT][WIDTH];  /* the arena's own colours, */
static uint8_t marked[HEIGHT][WIDTH];   /* and those with the marks */
static bool there;

/* Also not in a self-test, which can begin in the middle of a fight. */
static bool leaves_marks(void) { return there && particles_smooth(); }

/* A part of the ground: cells from x0 to x1 - 1 and so on. */
struct area { int32_t x0, y0, x1, y1; };
static struct area moving;              /* where the sand may still slide */
static struct area changed;             /* what has to be drawn anew */

static const struct area nothing = {ACROSS, DOWN, 0, 0};
static bool is_empty(struct area a) { return a.x0 >= a.x1 || a.y0 >= a.y1; }

static struct area clipped(struct area a) {
    return (struct area){a.x0 < 0 ? 0 : a.x0, a.y0 < 0 ? 0 : a.y0, a.x1 > ACROSS ? ACROSS : a.x1, a.y1 > DOWN ? DOWN : a.y1};
}
static struct area wider(struct area a, int32_t x, int32_t y) { return clipped((struct area){a.x0 - x, a.y0 - y, a.x1 + x, a.y1 + y}); }
static void add(struct area *to, struct area a) {
    if (is_empty(a)) return;
    if (a.x0 < to->x0) to->x0 = a.x0;
    if (a.y0 < to->y0) to->y0 = a.y0;
    if (a.x1 > to->x1) to->x1 = a.x1;
    if (a.y1 > to->y1) to->y1 = a.y1;
}

/* What a robot did in the last frame, by its side: whether and where it stood on the ground, the row below its lowest pixel, and
   the highest one of these while it stands or walks. */
static struct { bool touched; struct area feet; int32_t bottom, usual; } robots[2];

static bool paused(void) { return U8(g_replay_flags) & 2; }

/* A number from -1 to 1 that is always the same for the same place: the grains of the sand. */
static double grain(uint32_t x, uint32_t y) {
    uint32_t n = x * 0x9E3779B9u ^ y * 0x85EBCA6Bu;
    n = (n ^ n >> 15) * 0xC2B2AE35u;
    n = (n ^ n >> 13) * 0x27D4EB2Fu;
    return (n ^ n >> 16) / 2147483647.5 - 1;
}

/* The same for cells, but it changes smoothly from one to the next: how uneven the sand is. */
static double uneven(int32_t column, int32_t row) {
    enum { X = 9, Y = 4 };
    uint32_t i = (uint32_t)column / X, j = (uint32_t)row / Y;
    double a = (double)(column % X) / X, b = (double)(row % Y) / Y;
    return (grain(i, j) * (1 - a) + grain(i + 1, j) * a) * (1 - b) + (grain(i, j + 1) * (1 - a) + grain(i + 1, j + 1) * a) * b;
}

/* ---- the ground --------------------------------------------------------------------------------------------- */

/* The place of a cell on the ground, and the row of a depth. */
static double x_of(int32_t column, int32_t row) { return (column + 0.5 - ACROSS / 2) * wide[row]; }
static double z_of(int32_t row) { return DISTANCE * ((GROUND - HORIZON) / (FIRST_ROW + (row + 0.5) / FINER - HORIZON) - 1); }
static double row_at(double z) { return (HORIZON + (GROUND - HORIZON) * DISTANCE / (DISTANCE + z) - FIRST_ROW) * FINER; }

/* The sand that is pushed away, for each cell, and the cells that something presses on now: it is put around these, near the place
   that it comes from. */
static float pushed[DOWN][ACROSS], spread[DOWN][ACROSS];
static bool pressed[DOWN][ACROSS];

/* The mean of `around` cells to each side, along a line of `count` cells that are `step` apart. */
static void blur_line(const float *from, float *to, int32_t count, int32_t step, int32_t around) {
    double sum = 0;
    for (int32_t i = 0; i < around && i < count; i++) sum += from[i * step];
    for (int32_t i = 0; i < count; i++) {
        if (i + around < count) sum += from[(i + around) * step];
        if (i - around - 1 >= 0) sum -= from[(i - around - 1) * step];
        to[i * step] = (float)(sum > 0 ? sum / (2 * around + 1) : 0);
    }
}

static void pile_up(struct area a, double part) {
    enum { REACH_X = 7, REACH_Y = 2 };                  /* cells, twice */
    struct area around = wider(a, 2 * REACH_X, 2 * REACH_Y);
    int32_t width = around.x1 - around.x0, rows = around.y1 - around.y0;
    double all = 0, free = 0;
    for (int32_t y = around.y0; y < around.y1; y++)
        for (int32_t x = around.x0; x < around.x1; x++) all += pushed[y][x];
    if (all > 0) {
        for (int pass = 0; pass < 2; pass++) {
            for (int32_t y = around.y0; y < around.y1; y++) blur_line(&pushed[y][around.x0], &spread[y][around.x0], width, 1, REACH_X);
            for (int32_t x = around.x0; x < around.x1; x++) blur_line(&spread[around.y0][x], &pushed[around.y0][x], rows, ACROSS, REACH_Y);
        }
        for (int32_t y = around.y0; y < around.y1; y++)
            for (int32_t x = around.x0; x < around.x1; x++) {
                if (pressed[y][x]) pushed[y][x] = 0;
                else free += pushed[y][x] *= (float)(1 + 0.8 * uneven(x, y));
            }
        for (int32_t y = around.y0; y < around.y1 && free > 0; y++)
            for (int32_t x = around.x0; x < around.x1; x++) {
                double h = height[y][x] + pushed[y][x] * part * all / free;
                if (pushed[y][x] > 0) height[y][x] = (float)(h > HIGHEST ? HIGHEST : h);
            }
    }
    for (int32_t y = around.y0; y < around.y1; y++) {
        memset(&pushed[y][around.x0], 0, (size_t)width * sizeof **pushed);
        memset(&pressed[y][around.x0], 0, (size_t)width * sizeof **pressed);
    }
    if (!(all > 0)) return;
    add(&moving, wider(around, 2, 2));
    add(&changed, wider(around, 2, 2));
}

static void press_cell(int32_t x, int32_t y, double to) {
    pressed[y][x] = true;
    if (height[y][x] <= to) return;
    pushed[y][x] = (float)(height[y][x] - to);
    height[y][x] = (float)to;
}

/* A round hole around (x, z), with a rim: `radius` wide and `depth` deep. */
static void hole(double x, double z, double radius, double depth) {
    double near = DISTANCE / (DISTANCE + z);
    if (!leaves_marks() || near <= 0) return;
    struct area a = {(int32_t)floor((WIDTH / 2 + (x - radius) * near) * FINER) - 1, (int32_t)floor(row_at(z + radius)) - 1,
                     (int32_t)ceil((WIDTH / 2 + (x + radius) * near) * FINER) + 2, (int32_t)ceil(row_at(z - radius < 1 - DISTANCE ? 1 - DISTANCE : z - radius)) + 2};
    a = clipped(a);
    if (is_empty(a)) return;
    uint32_t seed = (uint32_t)(int32_t)lround(x * 7 + z * 31);
    for (int32_t row = a.y0; row < a.y1; row++)
        for (int32_t column = a.x0; column < a.x1; column++) {
            double dx = x_of(column, row) - x, dz = z_of(row) - z, way = hypot(dx, dz);
            /* not quite round: some directions reach further, smoothly from one to the next */
            double turn = (atan2(dz, dx) + 3.14159265358979) * 9 / 6.28318530717959, between = turn - floor(turn);
            uint32_t k = (uint32_t)turn % 9;
            double further = grain(seed, k) * (1 - between) + grain(seed, (k + 1) % 9) * between, part = way / (radius * (1 + 0.18 * further));
            if (part >= 1) continue;
            double to = height[row][column] - depth * (1 - part * part);
            press_cell(column, row, to < -DEEPEST ? -DEEPEST : to);
        }
    pile_up(a, 0.55);
}

/* Between two cells that are `apart`, sand slides down until it isn't too steep. */
static bool slide(float *a, float *b, double apart) {
    double more = *a - *b, most = STEEPEST * apart, over = fabs(more) - most;
    if (over <= 0) return false;
    float moves = (float)(copysign(over, more) * 0.24);
    *a -= moves;
    *b += moves;
    return over > 0.02;
}

static void settle(void) {
    enum { TIMES = 3 /* in each frame */ };
    if (is_empty(moving)) return;
    add(&changed, wider(moving, 3, 3));
    struct area next = nothing;
    for (int i = 0; i < TIMES && (!i || !is_empty(next)); i++) {
        next = nothing;
        for (int32_t y = moving.y0; y < moving.y1; y++)
            for (int32_t x = moving.x0; x < moving.x1; x++) {
                if (held[y][x]) continue;
                bool any = x + 1 < ACROSS && !held[y][x + 1] && slide(&height[y][x], &height[y][x + 1], wide[y]);
                any |= y + 1 < DOWN && !held[y + 1][x] && slide(&height[y][x], &height[y + 1][x], (deep[y] + deep[y + 1]) / 2);
                if (any) add(&next, (struct area){x, y, x + 1, y + 1});
            }
    }
    moving = is_empty(next) ? nothing : wider(next, TIMES, TIMES);
}

/* The wind carries sand from the piles into the holes: marks move a little with it, get softer, and level out. What stands on the sand
   holds it. */
static void blow(void) {
    enum { EACH = 3 /* frames */ };
    const float SECONDS = EACH / 48.0f, LEVELS = 0.6f /* of a mark, in a second, by a wind of 1 */, CREEPS = 2.4f /* cells in a second */, GONE = 0.04f;
    static int32_t waits;
    static float levels[ACROSS], creeps[ACROSS], old[ACROSS];
    if (!wind_blows() || ++waits % EACH) return;
    int32_t from = wind_direction() > 0 ? -1 : 1;
    for (int32_t x = 0; x < ACROSS; x++) {
        float wind = wind_on_ground(x / FINER);
        levels[x] = 1 - expf(-LEVELS * SECONDS * powf(wind, 1.35f));
        creeps[x] = CREEPS * SECONDS * wind * fabsf(wind_direction());
    }
    struct area blown = nothing;
    for (int32_t y = 0; y < DOWN; y++) {
        float *row = height[y];
        int32_t first = ACROSS, last = -1;
        for (int32_t x = 0; x < ACROSS; x++)
            if (row[x] != 0) first = x < first ? x : first, last = x;
        if (last < 0) continue;
        memcpy(old, row, sizeof old);
        first = first ? first - 1 : 0, last = last < ACROSS - 1 ? last + 1 : last;
        for (int32_t x = first; x <= last; x++) {
            int32_t beside = x + from;
            if (held[y][x]) continue;
            float comes = beside >= 0 && beside < ACROSS && !held[y][beside] ? old[beside] : old[x];
            float now = (old[x] + (comes - old[x]) * creeps[x]) * (1 - levels[x]);
            row[x] = fabsf(now) < GONE ? 0 : now;
        }
        add(&blown, (struct area){first, y, last + 1, y + 1});
    }
    if (!is_empty(blown)) add(&changed, wider(blown, 3, 3));
}

/* ---- what leaves marks ---------------------------------------------------------------------------------------- */

/* For each column of a sprite the row below its lowest pixel, 0 = nothing there. See draw_runs in sprite.c. Returns the lowest of all. */
static int32_t sprite_soles(gptr sprite, int32_t soles[WIDTH]) {
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t row = 0, column = 0, lowest = 0;
    memset(soles, 0, WIDTH * sizeof *soles);
    for (uint32_t at = 0; data && at < U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at);
        int32_t n = (int32_t)(code >> 2);
        at += 2;
        if ((code & 3) == 3) break;
        if ((code & 3) == 0) column = n;
        if ((code & 3) == 2) row = n, column = 0;
        if ((code & 3) != 1) continue;
        at += (uint32_t)n;
        for (int32_t i = column; i < column + n && i < WIDTH; i++)
            if (row + 1 > soles[i]) soles[i] = row + 1;
        if (row + 1 > lowest) lowest = row + 1;
    }
    return lowest;
}

/* A robot is drawn: its feet, or whatever of it is on the ground, press on the sand. Those that slide leave a trail. */
void sand_robot(gptr har, gptr sprite, int32_t x, int32_t y) {
    enum { FLIP = 4, LIFTED = 5 /* rows; what is higher above its lowest point isn't on the ground */, SOLE = 4 /* rows from front to back */ };
    enum { FALLS = 4 /* pixels in a frame: slower is a step */ };
    const double WEIGHT = 2.2, HARDER = 0.28, MOST = 6;  /* how deep it gets by standing, and for each pixel per frame of a fall */
    if (!leaves_marks() || !drawing_fight || paused()) return;
    uint32_t side = har_side(har);
    int32_t soles[WIDTH], lowest = sprite_soles(sprite, soles), top = y + I16(sprite + SPRITE_Y), bottom = top + lowest;
    int32_t before = robots[side].bottom;
    bool touched = robots[side].touched, whole = U8(TAG_POS_X) == 100 && U8(TAG_POS_Y) == 100 && !(U16(TAG_DRAW) & FLIP);
    robots[side].bottom = bottom;
    robots[side].touched = lowest && whole && bottom >= robots[side].usual - 3;
    struct area feet = robots[side].feet;
    robots[side].feet = nothing;
    if (!robots[side].touched) {
        if (!is_empty(feet)) add(&moving, wider(feet, 2, 2));    /* they don't hold the sand any more */
        return;
    }

    int32_t fell = touched ? 0 : bottom - before;       /* in this frame, or as fast as the game says */
    int32_t speed = I32(har + HAR_SPEED_Y) >> 8;
    if (!touched && speed > fell) fell = speed;
    double depth = WEIGHT + (fell > FALLS ? fell * HARDER : 0);
    if (depth > MOST) depth = MOST;

    bool mirrored = (U16(TAG_DRAW) ^ har_faces_left(har)) & 1;
    struct area a = nothing;
    for (int32_t i = 0; i < I16(sprite + SPRITE_WIDTH) && i < WIDTH; i++) {
        if (soles[i] <= lowest - LIFTED) continue;
        int32_t column = mirrored ? x - I16(sprite + SPRITE_X) - i : x + I16(sprite + SPRITE_X) + i, last = (top + soles[i] - FIRST_ROW) * FINER;
        double here = depth * (1 - (double)(lowest - soles[i]) / LIFTED);
        for (int32_t k = 0; k < SOLE * FINER; k++) {
            int32_t row = last - 1 - k;
            double round = (k + 0.5) / (SOLE * FINER) * 2 - 1;
            if (row < 0 || row >= DOWN || column < 0 || column >= WIDTH) continue;
            for (int32_t c = column * FINER; c < (column + 1) * FINER; c++) {
                press_cell(c, row, -here * (1 - round * round * 0.6) * (1 + 0.35 * uneven(c, row)));
                held[row][c] = true;
                add(&a, (struct area){c, row, c + 1, row + 1});
            }
        }
    }
    robots[side].feet = a;
    if (memcmp(&a, &feet, sizeof a) && !is_empty(feet)) add(&moving, wider(feet, 2, 2));
    if (!is_empty(a)) pile_up(a, fell > FALLS ? 0.75 : 0.5);
}

/* Something small falls on the ground at (x, z), `speed` pixels in a frame: a piece of scrap. */
void sand_hit(double x, double z, double speed) {
    if (speed > 9) speed = 9;
    hole(x, z, 1.8 + 0.22 * speed, 0.7 + 0.2 * speed);
}

/* Sand has gathered around something that lies at (x, z), so high. */
void sand_heap(double x, double z, double radius, double high) {
    double near = DISTANCE / (DISTANCE + z);
    if (!leaves_marks() || near <= 0) return;
    struct area a = clipped((struct area){(int32_t)floor((WIDTH / 2 + (x - radius) * near) * FINER), (int32_t)floor(row_at(z + radius)),
                                          (int32_t)ceil((WIDTH / 2 + (x + radius) * near) * FINER) + 1, (int32_t)ceil(row_at(fmax(z - radius, 1 - DISTANCE))) + 1});
    if (is_empty(a)) return;
    for (int32_t row = a.y0; row < a.y1; row++)
        for (int32_t column = a.x0; column < a.x1; column++) {
            double part = hypot(x_of(column, row) - x, z_of(row) - z) / (radius * (1 + 0.3 * uneven(column, row))), to = high * (1 - part * part);
            if (part < 1 && height[row][column] < to) height[row][column] = (float)to;
        }
    add(&moving, wider(a, 2, 2));
    add(&changed, wider(a, 2, 2));
}

/* An object of the arena is new: is it a shot of the jets that hits the ground? */
void sand_object(gptr o) {
    enum { SHOT = 13 /* the animation of the sand that it throws up */ };
    if (!leaves_marks() || paused() || U32(o + OBJECT_SCRIPT) || (U16(o + OBJECT_KIND) >> 6 & 0xFF) != SHOT) return;
    double row = (I32(o + OBJECT_Y) >> 8) - HORIZON, near = row / (GROUND - HORIZON);
    if (row > 0) hole(((I32(o + OBJECT_X) >> 8) - WIDTH / 2) / near, DISTANCE / near - DISTANCE, 5, 3.2);
}

/* A robot explodes, at a place of the screen: usually in its chest, as it stands there. */
void sand_explosion(int32_t x, int32_t y) {
    enum { CHEST = 125, TOO_HIGH = 25 };
    double part = (double)(y - TOO_HIGH) / (CHEST - TOO_HIGH);
    if (part > 1) part = 1;
    if (part > 0) hole(x - WIDTH / 2, 0, 30 * sqrt(part), 7.5 * part);
}

/* ---- the fight -------------------------------------------------------------------------------------------------- */

/* The lowest row of a robot that stands or walks, which isn't the same for all of them. */
static int32_t usual_bottom(gptr har) {
    static const uint8_t moves[] = {STATE_STAND, STATE_WALK};
    int32_t highest = HEIGHT, soles[WIDTH];
    for (uint32_t m = 0; m < sizeof moves; m++)
        for (uint32_t i = 0; i < U8(MOVE(har, moves[m]) + 0x0A); i++) {
            gptr sprite = MOVE(har, moves[m]) + 0x0C + i * 16;
            int32_t lowest = sprite_soles(sprite, soles), bottom = GROUND + I16(sprite + SPRITE_Y) + lowest;
            if (lowest && bottom < highest) highest = bottom;
        }
    return highest < HEIGHT ? highest : GROUND;
}

/* A fight is about to begin: both robots and the arena are loaded. */
void sand_begin(void) {
    there = U8(g_arena) == ARENA_DESERT && particles_smooth() && U32(U32(g_buttons) + 0x14);
    if (!there) return;
    memcpy(picture, mem + U32(U32(g_buttons) + 0x14), sizeof picture);          /* see frame_save */
    memcpy(marked, picture, sizeof marked);
    memset(height, 0, sizeof height);
    memset(held, 0, sizeof held);
    memset(pushed, 0, sizeof pushed);
    memset(pressed, 0, sizeof pressed);
    moving = changed = nothing;
    for (int32_t row = 0; row < DOWN; row++) {
        double y = FIRST_ROW + (row + 0.5) / FINER - HORIZON;
        wide[row] = (float)((GROUND - HORIZON) / y / FINER);
        deep[row] = (float)(DISTANCE * (GROUND - HORIZON) / (y * y) / FINER);
    }
    for (uint32_t side = 0; side < 2; side++) {
        robots[side].usual = usual_bottom(U32(g_player1 + 4 * side));
        robots[side].bottom = robots[side].usual;
        robots[side].touched = true;
        robots[side].feet = nothing;
    }
}

void sand_stop(void) { there = false; }

/* Between two rounds: the wind has blown sand into the marks. */
void sand_time_goes_by(void) {
    const float LEFT = 0.5f;
    if (!leaves_marks()) return;
    particles_get_covered(1 - LEFT);
    for (int32_t y = 0; y < DOWN; y++)
        for (int32_t x = 0; x < ACROSS; x++) height[y][x] *= LEFT;
    changed = (struct area){0, 0, ACROSS, DOWN};
    for (uint32_t side = 0; side < 2; side++) robots[side].touched = true;     /* they are just there */
}

/* ---- the picture -------------------------------------------------------------------------------------------------- */

static float pixel_height(int32_t x, int32_t y) {       /* of the two cells beside each other, from the row of cells y on two */
    x = x < 0 ? 0 : x >= WIDTH ? WIDTH - 1 : x;
    float sum = 0;
    for (int32_t i = 0; i < 2; i++) {
        int32_t row = y + i < 0 ? 0 : y + i >= DOWN ? DOWN - 1 : y + i;
        sum += height[row][2 * x] + height[row][2 * x + 1];
    }
    return sum / 4;
}

/* The colour of a pixel of the ground. The sun is low, in the middle of the horizon: what slopes away from the screen is bright, what
   slopes towards it is dark, and beside the middle also what faces the sun from there. */
static uint8_t color_at(int32_t x, int32_t y) {
    const double BY_DEPTH = 22, BY_SIDE = 11, IN_HOLES = 1.2, GRAINS = 0.8;
    const double SUN = 165;
    uint8_t own = picture[y][x];
    if (own < DARKEST || own > BRIGHTEST) return own;
    int32_t row = (y - FIRST_ROW) * FINER;
    double here = pixel_height(x, row);
    double slope = (pixel_height(x, row + 1) - pixel_height(x, row - 1)) / (2 * deep[row]);
    double sideways = (pixel_height(x + 1, row) - pixel_height(x - 1, row)) / (4 * wide[row]) * (x - SUN) / (WIDTH / 2);
    double more = BY_DEPTH * slope + BY_SIDE * sideways + (here < 0 ? IN_HOLES * here : 0);
    if (fabs(more) < 0.5 && fabs(here) < 0.15) return own;
    int32_t least = own < MARK_DARKEST ? own : MARK_DARKEST, most = own > MARK_BRIGHTEST ? own : MARK_BRIGHTEST;
    if (more < 0 && own > least) more = (own - least) * (exp(more / (own - least)) - 1);        /* the darker, the slower */
    double grains = fabs(more) + fabs(here) < 1 ? GRAINS * (fabs(more) + fabs(here)) : GRAINS;      /* a mark that is nearly gone has none */
    int32_t color = own + (int32_t)lround(more + grains * grain((uint32_t)x, (uint32_t)y));
    return (uint8_t)(color < least ? least : color > most ? most : color);
}

/* The background is in the frame buffer, and the robots have been noted: draw the marks into it. Only what has changed on the
   screen since the last frame is copied there, so note that, too; like dust it costs the fight no time. */
void sand_draw(void) {
    enum { CELL = 32 };
    if (!leaves_marks()) return;
    if (!paused()) {
        settle();
        blow();
        memset(held, 0, sizeof held);
    }
    cost_free_begin();
    if (!is_empty(changed)) {
        for (int32_t y = FIRST_ROW + changed.y0 / FINER; y < FIRST_ROW + (changed.y1 + FINER - 1) / FINER; y++)
            for (int32_t x = changed.x0 / FINER; x < (changed.x1 + FINER - 1) / FINER; x++) {
                uint8_t color = color_at(x, y);
                if (color == marked[y][x]) continue;
                marked[y][x] = color;
                cell_mark((uint32_t)(y * (WIDTH / CELL) + x / CELL));
            }
        changed = nothing;
    }
    cost_free_end();
    uint8_t *frame = mem + U32(g_frame_buffer);
    for (int32_t y = FIRST_ROW; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++)
            if (marked[y][x] != picture[y][x] && frame[y * WIDTH + x] == picture[y][x]) frame[y * WIDTH + x] = marked[y][x];
}
