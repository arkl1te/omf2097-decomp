/* The shot of Jaguar's Concussion Cannon, with a trail that follows its flight, and Chronos's crystal, which turns smoothly. Not part
 * of the original.
 *
 * The original has one picture of it, a streak that always lies flat, and moves that with each of its frames. In hyper mode the
 * player steers the shot, so that it flies up, down or slowly with the same streak behind it.
 *
 * Here the trail is the way the shot has really come in the last few frames: it bends with it, and is shorter the slower the shot
 * is. In between the game's frames it flies on, as sparks do (particles.c). It is as thick as what hits, and in straight flight as
 * long, too: the points that the game looks at (anim_hit_test) are a flat lozenge of 33 x 7 pixels, 28 of them behind the shot.
 * Where it hits something it goes on as a burst, whose pictures are the original's, but turned the way the shot flew.
 *
 * The game's frame keeps the streak, as the game looks there for the robots' colours to find out what hits them, and the streak
 * hides some. So it is taken out of the window's picture alone. The fight itself never sees any of this.
 *
 * Chronos's crystal has three pictures, a yellow, a red and a blue one, for three frames each. They show the same outline, and an edge in
 * front that goes from the right to the left by a third of the width from each to the next. Here it does so all the time, and the
 * colour goes from one to the next meanwhile. What is left of the crystal when it hits (move 37) is as it was. */
#include <math.h>

#include "glow.h"
#include "har.h"
#include "particles.h"
#include "runtime.h"
#include "shot.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, N = PARTICLE_SCALE, GROUND = 190 };
enum { JAGUAR = 0, CHRONOS = 9, MOVE_BURST = 37, MOVE_SHOT = 38, MOVE_SLOW_SHOT = 39 /* only of Chronos: it stops and stays there for a moment */, MOVE_SIZE = 0x230 };
enum { BURST_MAX = 40 };                                /* the size of its pictures */
enum { COLDEST = 224, HOTTEST = 231 };                  /* its colours, from dark blue to nearly white */
enum { MOST = 8 /* shots at a time */, PAST = 8 /* places of each that are known */ };

/* Its shape. Lengths are in pixels, sideways; a pixel is TALL times as high as it is wide. Times are in frames. */
#define TALL 1.2
#define THICK (3.5 * TALL)              /* half of it */
#define THICK_FRONT (2.6 * TALL)        /* where the shot is, for the game */
#define TIP 4.5                         /* so far in front of that place it ends, at full speed */
#define HEAD_BACK 2.0                   /* and so far behind it is the middle of its round head */
#define FULL_SPEED 9.0                  /* as it leaves the cannon */
#define TRAIL 4.0                       /* what it has flown in this time is its trail */
#define TRAIL_THINS 2.2                 /* from here on it gets thinner */
#define TRAIL_HITS 3.1                  /* so much of it hits in straight flight; the rest fades */
#define SHADOW_Y 188.5                  /* the row in which its shadow lies, */
#define FLAT 0.25                       /* a quarter as high as what casts it */

/* The crystal. Its places are in pixels, from that of the object; left and right are the other way round when it is mirrored.
   It casts no shadow, as its scripts don't ask for one. */
#define EDGE 0.55                       /* half as thick as its edges are */
enum { PICTURES = 3, PICTURE_TIME = 3 /* frames */, SHADES = 4 };
static const uint8_t crystal_colors[PICTURES] = {204, 180, 172};        /* the darkest shade of each picture */

struct place { double x, y; };
struct shot {
    uint16_t thing;
    bool casts_shadow;
    uint32_t flight;                    /* tells it from an earlier one with the same number */
    int32_t frames;                     /* since it was fired */
    double from;                        /* where in this time the window showed it when the frame came */
    struct place past[PAST];            /* where it was in each frame, by its number % PAST */
    struct place way;                   /* the direction it flew in, of length 1, in the units of its shape */
    bool burst, mirrored, crystal;
    int16_t x, y, width, height;        /* the burst's picture: its corner, from that place, */
    uint8_t colors[BURST_MAX][BURST_MAX];       /* and its colours, 0 = nothing there */
    uint8_t after[WIDTH * HEIGHT];      /* the frame after it was drawn */
    bool covered[WIDTH * HEIGHT];       /* what has been drawn over it */
};
struct scene { int count; struct shot shots[MOST]; };
static struct scene scenes[2], *drawn = &scenes[0], *shown = &scenes[1];
static bool was_there;                  /* in the frame before the one that is shown */
static bool complete;                   /* a frame has been drawn that hasn't been shown yet */

/* The flight of each object that is a shot. */
static struct flight { uint32_t number, age; int32_t frames; struct place past[PAST], way; } flights[ARENA_OBJECTS];
static uint32_t flight_count;

/* The frame without them: where one is seen, what is below it and how that shines. */
struct below { bool there; uint8_t shot, color, glow; };
static struct below below[WIDTH * HEIGHT], below_shown[WIDTH * HEIGHT];
static uint8_t before[WIDTH * HEIGHT], before_glow[WIDTH * HEIGHT];
static uint32_t shadow_drawn;           /* the thing whose shadow has just been drawn, 0 = none */
static uint8_t seen[WIDTH * HEIGHT];    /* the frame that is shown, without them */

/* ---- following the game's objects --------------------------------------------------------------------------- */

void shots_clear(void) {
    drawn->count = shown->count = 0;
    was_there = complete = false;
    memset(flights, 0, sizeof flights);
}

static bool is_of_move(gptr sprite, int16_t robot, uint32_t move) {
    for (uint32_t side = 0; side < 2; side++) {
        gptr har = U32(g_player1 + 4 * side);
        if (I16(har + HAR_MODEL) == robot && sprite - MOVE(har, move) < MOVE_SIZE) return true;
    }
    return false;
}

static bool is_burst(gptr sprite) { return is_of_move(sprite, JAGUAR, MOVE_BURST); }
static bool is_crystal(gptr sprite) { return is_of_move(sprite, CHRONOS, MOVE_SHOT) || is_of_move(sprite, CHRONOS, MOVE_SLOW_SHOT); }

/* Whether a sprite of the fight is one of the shots, or the burst of Jaguar's. */
bool shot_is(gptr sprite) { return is_of_move(sprite, JAGUAR, MOVE_SHOT) || is_burst(sprite) || is_crystal(sprite); }

/* Copy the picture of a burst: see draw_runs in sprite.c. */
static void copy_picture(struct shot *s, gptr sprite) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    uint32_t row = 0, column = 0;
    memset(s->colors, 0, sizeof s->colors);
    s->x = I16(sprite + SPRITE_X), s->y = I16(sprite + SPRITE_Y);
    s->width = I16(sprite + SPRITE_WIDTH), s->height = I16(sprite + SPRITE_HEIGHT);
    if (s->width > BURST_MAX) s->width = BURST_MAX;
    if (s->height > BURST_MAX) s->height = BURST_MAX;
    for (uint32_t at = 0; data && at < U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) column = n;
        if (code == ROW) row = n, column = 0;
        if (code != PIXELS) continue;
        for (uint32_t i = 0; i < n && row < BURST_MAX && column + i < BURST_MAX; i++) s->colors[row][column + i] = U8(data + at + i);
        at += n;
    }
}

/* Note where the object is in this frame. A frame that is drawn again, as in a pause, changes nothing. */
static const struct flight *flight_go_on(uint32_t index, bool burst) {
    gptr o = ARENA_OBJECT_AT(U32(g_buttons), index);
    struct flight *f = &flights[index];
    uint32_t age = U32(o + OBJECT_AGE);
    if (f->number && age == f->age) return f;
    if (!f->number || age != f->age + 1) *f = (struct flight){.number = ++flight_count, .frames = -1, .way = {U8(o + OBJECT_FLAGS) & 0x20 ? -1 : 1, 0}};
    f->age = age;
    f->frames++;
    f->past[f->frames % PAST] = (struct place){I32(o + OBJECT_X) / 256.0 + 0.5, I32(o + OBJECT_Y) / 256.0 + 0.5};       /* the middle of the pixel */
    if (!burst && f->frames) {
        struct place a = f->past[(f->frames - 1) % PAST], b = f->past[f->frames % PAST];
        double x = b.x - a.x, y = (b.y - a.y) * TALL, length = hypot(x, y);
        if (length > 0.1) f->way = (struct place){x / length, y / length};
    }
    return f;
}

/* ---- the frame ---------------------------------------------------------------------------------------------- */

void shots_frame_begin(void) {
    if (drawn->count) memset(below, 0, sizeof below);
    drawn->count = 0;
}

static const uint8_t *frame_now(void) { return mem + U32(g_frame_buffer); }

/* Around drawing its sprite, or before that its shadow. */
void shot_part_begin(void) {
    memcpy(before, frame_now(), sizeof before);
    for (uint32_t i = 0; i < sizeof before; i++) before_glow[i] = glow_drawn(i);
}
void shot_part_end(gptr sprite, uint32_t thing, bool shadow) {
    if (thing < GLIDE_OBJECT || thing >= GLIDE_OBJECT + ARENA_OBJECTS || drawn->count == MOST) return;
    struct shot *s = &drawn->shots[drawn->count];
    const uint8_t *now = frame_now();
    for (uint32_t i = 0; i < sizeof before; i++) {
        struct below *b = &below[i];
        if (now[i] == before[i]) continue;
        if (!b->there || b->shot != before[i]) *b = (struct below){true, 0, before[i], before_glow[i]};
        b->shot = now[i];
    }
    if (shadow) {                                       /* it comes first */
        shadow_drawn = thing;
        return;
    }
    s->thing = (uint16_t)thing;
    s->casts_shadow = shadow_drawn == thing;
    shadow_drawn = 0;
    s->burst = is_burst(sprite);
    s->crystal = is_crystal(sprite);
    if (s->burst) copy_picture(s, sprite);
    s->mirrored = U8(ARENA_OBJECT_AT(U32(g_buttons), thing - GLIDE_OBJECT) + OBJECT_FLAGS) & 0x20;
    const struct flight *f = flight_go_on(thing - GLIDE_OBJECT, s->burst);
    s->way = f->way;
    s->flight = f->number;
    s->frames = f->frames;
    memcpy(s->past, f->past, sizeof s->past);
    memcpy(s->after, now, sizeof s->after);
    drawn->count++;
}

static bool is_shot(const struct below *b, uint8_t color) { return b->there && b->shot == color; }

/* The frame is complete: take them out of this copy of it. */
void shots_frame_end(uint8_t *frame) {
    complete = true;
    if (!drawn->count) return;
    for (int k = 0; k < drawn->count; k++) {
        struct shot *s = &drawn->shots[k];
        for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) s->covered[i] = frame[i] != s->after[i] && !is_shot(&below[i], frame[i]);
    }
    for (uint32_t i = 0; i < WIDTH * HEIGHT; i++) {
        below[i].there = is_shot(&below[i], frame[i]);
        if (below[i].there) frame[i] = below[i].color;
    }
}

/* What a moment shows of its time: from where it was seen when the frame came to where the game has it. */
static double time_seen(const struct shot *s) { return s->from + (s->frames - s->from) * glide_progress(); }

/* The frame, now without them, goes to the screen. */
void shots_frame_shown(const uint8_t *frame) {
    if (!complete) return;                              /* the same one again, as when a menu closes */
    complete = false;
    for (int k = 0; k < drawn->count; k++) {
        struct shot *s = &drawn->shots[k];
        s->from = s->frames;
        for (int i = 0; i < shown->count; i++) {
            const struct shot *old = &shown->shots[i];
            if (old->flight == s->flight) s->from = old->frames == s->frames ? old->from : fmax(time_seen(old), s->frames - 2);
        }
    }
    was_there = shown->count;
    struct scene *s = drawn;
    drawn = shown;
    shown = s;
    drawn->count = 0;
    if (!shown->count) return;
    memcpy(below_shown, below, sizeof below_shown);
    memset(below, 0, sizeof below);
    memcpy(seen, frame, sizeof seen);
}

/* ---- its shape ------------------------------------------------------------------------------------------------ */

/* Where it was at some time, in the units of its shape. */
static struct place place_at(const struct shot *s, double time) {
    int32_t first = s->frames >= PAST ? s->frames - PAST + 1 : 0;
    if (time < first) time = first;
    int32_t i = (int32_t)time, next = i < s->frames ? i + 1 : i;
    struct place a = s->past[i % PAST], b = s->past[next % PAST];
    double part = time - i;
    return (struct place){a.x + (b.x - a.x) * part, (a.y + (b.y - a.y) * part) * TALL};
}

/* What is seen at each step of the window, while one is drawn: how much it covers and how hot it is, both 0..1. */
struct light { float covers, heat; };
static struct light lights[HEIGHT * N][WIDTH * N];
struct area { int32_t x0, y0, x1, y1; };

/* A piece of it, from a to b, with round ends. */
struct end { struct place at; double thick, covers, heat; };

/* Add a piece to `lights`, which has `steps` steps in a pixel. A shadow lies flat on the ground: `flat` is how much lower than wide.
   A shot is cold at its edge, but not the thin lines of the crystal. */
static void piece_add(struct end a, struct end b, int32_t steps, double flat, bool cold_edge, struct area *all) {
    double most = fmax(a.thick, b.thick) + 1.0 / steps, along_x = b.at.x - a.at.x, along_y = b.at.y - a.at.y;
    double length = along_x * along_x + along_y * along_y, down = TALL / flat;
    struct area r = {(int32_t)floor((fmin(a.at.x, b.at.x) - most) * steps), (int32_t)floor((fmin(a.at.y, b.at.y) - most) / down * steps),
                     (int32_t)ceil((fmax(a.at.x, b.at.x) + most) * steps), (int32_t)ceil((fmax(a.at.y, b.at.y) + most) / down * steps)};
    if (r.x0 < 0) r.x0 = 0;
    if (r.y0 < 0) r.y0 = 0;
    if (r.x1 > WIDTH * steps) r.x1 = WIDTH * steps;
    if (r.y1 > HEIGHT * steps) r.y1 = HEIGHT * steps;
    if (r.x0 >= r.x1 || r.y0 >= r.y1) return;
    if (r.x0 < all->x0) all->x0 = r.x0;
    if (r.y0 < all->y0) all->y0 = r.y0;
    if (r.x1 > all->x1) all->x1 = r.x1;
    if (r.y1 > all->y1) all->y1 = r.y1;
    for (int32_t v = r.y0; v < r.y1; v++)
        for (int32_t u = r.x0; u < r.x1; u++) {
            double x = (u + 0.5) / steps - a.at.x, y = (v + 0.5) / steps * down - a.at.y;
            double part = length > 0 ? (x * along_x + y * along_y) / length : 0;
            part = part < 0 ? 0 : part > 1 ? 1 : part;
            double thick = a.thick + (b.thick - a.thick) * part, away = hypot(x - part * along_x, y - part * along_y);
            double edge = (thick - away) * steps + 0.5;                 /* smooth over one step */
            if (edge <= 0) continue;
            double inside = fmin(away / thick, 1), covers = (a.covers + (b.covers - a.covers) * part) * fmin(edge, 1);
            double heat = (a.heat + (b.heat - a.heat) * part) * (cold_edge ? 1 - inside * sqrt(inside) : 1);
            struct light *l = &lights[v][u];
            if (covers > l->covers) l->covers = (float)covers;
            if (heat > l->heat) l->heat = (float)heat;
        }
}

/* The trail so long ago. All of it can be `shorter`, a part of 1. */
static struct end trail_end(const struct shot *s, double time, double ago, double shorter) {
    struct place at = place_at(s, time - ago);
    ago /= shorter;
    const double HOT = 0.4, COLD = 0.28;                /* up to here it is as hot as the head; heat where it ends */
    double thick = fmin(THICK, THICK_FRONT + ago * FULL_SPEED / HEAD_BACK * (THICK - THICK_FRONT));
    if (ago > TRAIL_THINS) thick = THICK * (1 - 0.85 * (ago - TRAIL_THINS) / (TRAIL - TRAIL_THINS));
    double covers = ago > TRAIL_HITS ? (TRAIL - ago) / (TRAIL - TRAIL_HITS) : 1;
    double heat = ago > HOT ? 1 - (1 - COLD) * (ago - HOT) / (TRAIL - HOT) : 1;
    return (struct end){at, thick, covers, heat};
}

/* The burst: its picture, turned from where the robot looks to where the shot flew. */
static struct area burst_shape(const struct shot *s, int32_t steps, bool shadow) {
    const double SHADOW = 0.6;                          /* it is thin, and so is its shadow */
    struct place at = place_at(s, time_seen(s));
    struct area area = {WIDTH * N, HEIGHT * N, 0, 0};
    double side = s->mirrored ? -1 : 1, x0 = 1000, y0 = 1000, x1 = -1000, y1 = -1000;
    for (int i = 0; i < 4; i++) {                       /* its corners */
        double along = s->x - 0.5 + (i & 1 ? s->width : 0), across = (s->y - 0.5 + (i & 2 ? s->height : 0)) * TALL * side;
        double x = along * s->way.x - across * s->way.y, y = along * s->way.y + across * s->way.x;
        x0 = fmin(x0, x), x1 = fmax(x1, x), y0 = fmin(y0, y), y1 = fmax(y1, y);
    }
    if (shadow) {
        double ground = SHADOW_Y * TALL / FLAT, from = at.x + x0 + THICK, to = at.x + x1 - THICK;
        if (from > to) from = to = (from + to) / 2;
        piece_add((struct end){{from, ground}, THICK, SHADOW, 0}, (struct end){{to, ground}, THICK, SHADOW, 0}, steps, FLAT, true, &area);
        return area;
    }
    area = (struct area){(int32_t)floor((at.x + x0) * steps), (int32_t)floor((at.y + y0) / TALL * steps),
                         (int32_t)ceil((at.x + x1) * steps), (int32_t)ceil((at.y + y1) / TALL * steps)};
    if (area.x0 < 0) area.x0 = 0;
    if (area.y0 < 0) area.y0 = 0;
    if (area.x1 > WIDTH * steps) area.x1 = WIDTH * steps;
    if (area.y1 > HEIGHT * steps) area.y1 = HEIGHT * steps;
    for (int32_t v = area.y0; v < area.y1; v++)
        for (int32_t u = area.x0; u < area.x1; u++) {
            double x = (u + 0.5) / steps - at.x, y = (v + 0.5) / steps * TALL - at.y;
            int32_t column = (int32_t)floor(x * s->way.x + y * s->way.y + 0.5) - s->x;
            int32_t row = (int32_t)floor((y * s->way.x - x * s->way.y) / TALL * side + 0.5) - s->y;
            if (column < 0 || row < 0 || column >= s->width || row >= s->height) continue;
            uint8_t color = s->colors[row][column];
            if (color >= COLDEST && color <= HOTTEST) lights[v][u] = (struct light){1, (color - COLDEST) / (float)(HOTTEST - COLDEST)};
        }
    return area;
}

/* How far the crystal has turned, in pictures: 0 = as in the yellow one, with which it starts, 1 = the red one, 2 = the blue one, and so on
   up to 3. */
static double crystal_turn(const struct shot *s) { return fmod(fmax(time_seen(s), 0) / PICTURE_TIME, PICTURES); }

/* The crystal: its outline, and the edge in front with the corner on it, which goes from the right to the left. */
static struct area crystal_shape(const struct shot *s, int32_t steps) {
    enum { TOP, LEFT, RIGHT, BOTTOM, FRONT, CORNERS };
    const double LIT = 0.75, IN_LIGHT = 0.6, IN_SHADE = 0.35;       /* how bright the middle of an edge is; all corners are */
    static const struct { uint8_t from, to; bool left, front; } edges[] = {
        {TOP, LEFT, true, false}, {TOP, RIGHT, false, false}, {LEFT, BOTTOM, true, false}, {RIGHT, BOTTOM, false, false},
        {TOP, FRONT, true, false}, {LEFT, FRONT, true, true}, {FRONT, RIGHT, true, true}, {FRONT, BOTTOM, true, false},
    };
    struct place corners[CORNERS] = {{0, -9}, {-9, -4.4}, {8, -4.4}, {-0.5, 13}};
    double part = fmod(crystal_turn(s) + 1, PICTURES) / PICTURES;       /* in the blue picture it is at both ends */
    corners[FRONT] = (struct place){corners[RIGHT].x + (corners[LEFT].x - corners[RIGHT].x) * part, -4};
    struct place at = place_at(s, time_seen(s));
    for (int i = 0; i < CORNERS; i++)
        corners[i] = (struct place){at.x + (s->mirrored ? -corners[i].x : corners[i].x), at.y + corners[i].y * TALL};
    struct area area = {WIDTH * N, HEIGHT * N, 0, 0};
    for (uint32_t i = 0; i < sizeof edges / sizeof *edges; i++) {
        struct place a = corners[edges[i].from], b = corners[edges[i].to];
        struct end from = {a, EDGE, 1, 1}, to = {b, EDGE, 1, 1};
        struct end middle = {{(a.x + b.x) / 2, (a.y + b.y) / 2}, EDGE, 1, edges[i].front ? LIT : edges[i].left ? IN_LIGHT : IN_SHADE};
        piece_add(from, middle, steps, 1, false, &area);
        piece_add(middle, to, steps, 1, false, &area);
    }
    return area;
}

/* Put all of it into `lights`, as it is seen now. */
static struct area shape(const struct shot *s, int32_t steps, bool shadow) {
    if (s->crystal) return crystal_shape(s, steps);
    if (s->burst) return burst_shape(s, steps, shadow);
    const double BENDS[] = {HEAD_BACK / FULL_SPEED, 0.4, TRAIL_THINS, TRAIL_HITS};     /* where trail_end isn't linear */
    double time = time_seen(s), flat = shadow ? FLAT : 1, ground = SHADOW_Y * TALL / FLAT;
    struct area area = {WIDTH * N, HEIGHT * N, 0, 0};

    /* from where it is back through each place it was in, and each change of the shape */
    double ends = fmin(TRAIL, time), shorter = ends / TRAIL;            /* it begins at the cannon, and is as pointed there */
    struct end last = trail_end(s, time, 0, 1);
    if (shadow) last.at.y = ground;
    for (double ago = 0; ago < ends;) {
        double next = ends, frame = time - ceil(time - ago - 1e-6) + 1;
        if (frame > ago + 1e-6 && frame < next) next = frame;
        for (uint32_t i = 0; i < sizeof BENDS / sizeof *BENDS; i++)
            if (BENDS[i] * shorter > ago + 1e-6 && BENDS[i] * shorter < next) next = BENDS[i] * shorter;
        struct end e = trail_end(s, time, next, shorter);
        if (shadow) e.at.y = ground;
        piece_add(last, e, steps, flat, true, &area);
        last = e;
        ago = next;
    }

    /* its round head, and the tip: the faster the longer */
    struct place at = place_at(s, time), earlier = place_at(s, time - 1);
    double x = at.x - earlier.x, y = shadow ? 0 : at.y - earlier.y, speed = hypot(x, y), fast = fmin(speed / FULL_SPEED, 1);
    if (shadow) at.y = ground;
    if (speed > 0) x *= fast / speed, y *= fast / speed;
    struct end head = {{at.x - HEAD_BACK * x, at.y - HEAD_BACK * y}, THICK, 1, 1}, tip = {{at.x + TIP * x, at.y + TIP * y}, 0, 1, 1};
    tip.thick = THICK * (1 - fast) + 0.5 * fast;
    if (fast < 1) tip.at = (struct place){head.at.x + (tip.at.x - head.at.x) * fast, head.at.y + (tip.at.y - head.at.y) * fast};
    piece_add(head, tip, steps, flat, true, &area);
    return area;
}

/* ---- its colours ---------------------------------------------------------------------------------------------- */

/* A colour as the eye sees it (Oklab): how light and how strong it is, and its hue. */
struct tone { double light, strong, hue; };

static struct tone tone_of(uint8_t color) {
    uint8_t rgb[3];
    double c[3];
    vga_palette_get(color, &rgb[0], &rgb[1], &rgb[2]);
    for (int k = 0; k < 3; k++) c[k] = pow(rgb[k] / 63.0, 2.2);
    double l = cbrt(0.4122 * c[0] + 0.5363 * c[1] + 0.0515 * c[2]), m = cbrt(0.2119 * c[0] + 0.6807 * c[1] + 0.1074 * c[2]);
    double s = cbrt(0.0883 * c[0] + 0.2817 * c[1] + 0.6300 * c[2]);
    double a = 1.9780 * l - 2.4286 * m + 0.4506 * s, b = 0.0259 * l + 0.7828 * m - 0.8087 * s;
    return (struct tone){0.2105 * l + 0.7936 * m - 0.0041 * s, hypot(a, b), atan2(b, a)};
}

static void tone_to_color(struct tone t, float rgb[3]) {
    double a = t.strong * cos(t.hue), b = t.strong * sin(t.hue);
    double l = t.light + 0.3963 * a + 0.2158 * b, m = t.light - 0.1056 * a - 0.0639 * b, s = t.light - 0.0895 * a - 1.2915 * b;
    l = l * l * l, m = m * m * m, s = s * s * s;
    double c[3] = {4.0767 * l - 3.3077 * m + 0.2310 * s, -1.2684 * l + 2.6098 * m - 0.3413 * s, -0.0042 * l - 0.7034 * m + 1.7076 * s};
    for (int k = 0; k < 3; k++) rgb[k] = (float)(63 * pow(fmin(fmax(c[k], 0), 1), 1 / 2.2));
}

/* The colours from cold to hot, 0..63 each. Returns the number of the hottest. The crystal's go around the circle of hues, from yellow over
   red and blue back to yellow: mixed directly, blue and yellow would be grey on the way. */
static int heat_colors(const struct shot *s, float colors[HOTTEST - COLDEST + 1][3]) {
    if (!s->crystal) {
        for (int i = 0; i <= HOTTEST - COLDEST; i++) {
            uint8_t r, g, b;
            vga_palette_get(COLDEST + i, &r, &g, &b);
            colors[i][0] = r, colors[i][1] = g, colors[i][2] = b;
        }
        return HOTTEST - COLDEST;
    }
    double turn = crystal_turn(s), part = turn - floor(turn);
    int picture = (int)turn % PICTURES;
    for (int i = 0; i < SHADES; i++) {
        struct tone a = tone_of((uint8_t)(crystal_colors[picture] + i)), b = tone_of((uint8_t)(crystal_colors[(picture + 1) % PICTURES] + i));
        double way = remainder(b.hue - a.hue, 2 * M_PI);
        if (way > 0.8 * M_PI) way -= 2 * M_PI;          /* blue and yellow lie nearly opposite: always go on in the same direction */
        tone_to_color((struct tone){a.light + (b.light - a.light) * part, a.strong + (b.strong - a.strong) * part, a.hue + way * part}, colors[i]);
    }
    return SHADES - 1;
}

/* The nearest colour of the game. */
static uint8_t heat_color(const struct shot *s, float heat) {
    if (!s->crystal) return (uint8_t)(COLDEST + lround(heat * (HOTTEST - COLDEST)));
    return (uint8_t)(crystal_colors[lround(crystal_turn(s)) % PICTURES] + lround(heat * (SHADES - 1)));
}

/* ---- the window -------------------------------------------------------------------------------------------------- */

static void put(uint32_t *to, float r, float g, float b, float a) {     /* 0..63, and 0..1 */
    uint32_t t = *to;
    float rest = 1 - a, one = a * 255 / 63;
    uint32_t red = (uint32_t)(r * one + (t & 0xFF) * rest), green = (uint32_t)(g * one + (t >> 8 & 0xFF) * rest);
    uint32_t blue = (uint32_t)(b * one + (t >> 16 & 0xFF) * rest), alpha = (uint32_t)(a * 255 + (t >> 24) * rest + 0.5f);
    *to = red | green << 8 | blue << 16 | alpha << 24;
}

/* Draw one, or its shadow, with the frame's corner at (left, top) of the window, in steps of 1/N. With a `menu` only where that
   isn't, and nothing else is in front of it. */
static void draw(uint32_t *window, const struct shot *s, bool shadow, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    const gptr darker = 0x8C37B;                        /* REMAP_SHADOW in sprite.c */
    const float DARK = 0.78f;                           /* as those of scrap (particles.c) */
    float colors[HOTTEST - COLDEST + 1][3];
    int hottest = heat_colors(s, colors);
    struct area area = shape(s, N, shadow);
    for (int32_t v = area.y0; v < area.y1; v++)
        for (int32_t u = area.x0; u < area.x1; u++) {
            struct light l = lights[v][u];
            int32_t i = v / N * WIDTH + u / N, sx = left + u, sy = top + v;
            lights[v][u] = (struct light){0, 0};
            if (l.covers <= 0 || (menu && (menu[i] || s->covered[i])) || sx < 0 || sy < 0 || sx >= WIDTH * N || sy >= HEIGHT * N) continue;
            uint32_t at = (uint32_t)(sy * WIDTH * N + sx);
            if (shadow) {
                uint8_t r, g, b;
                vga_palette_get(U8(darker + seen[i]), &r, &g, &b);
                put(&window[at], r, g, b, l.covers * DARK);
            } else {
                float heat = l.heat * hottest, part = heat - (int)heat;
                const float *a = colors[(int)heat], *b = colors[(int)heat < hottest ? (int)heat + 1 : hottest];
                put(&window[at], a[0] + (b[0] - a[0]) * part, a[1] + (b[1] - a[1]) * part, a[2] + (b[2] - a[2]) * part, l.covers);
                float glow = glow_of_shot(!s->crystal) * l.covers;
                glow_layer[at] = (uint8_t)(glow + glow_layer[at] * (1 - l.covers));
            }
            if (sy < *first) *first = sy;
            if (sy >= *last) *last = sy + 1;
        }
}

/* Whether there are any, or have been in the frame before, which can still be on a part of the screen. */
bool shots_there(void) { return shown->count || was_there; }

/* How the frame without them shines where one was, in the `color` it has there. */
uint8_t shots_glow_below(uint32_t pixel, uint8_t color) {
    const gptr picture = U32(U32(g_buttons) + 0x14);    /* the arena without anything in it, see screen_collect_drawings */
    if (!shown->count || !below_shown[pixel].there) return glow_shown(pixel);
    if (below_shown[pixel].glow || pixel < GLOW_FROM * WIDTH || !picture || U8(picture + pixel) != color) return below_shown[pixel].glow;
    return glow_of_background()[color];
}

void shots_draw(uint32_t *window, int32_t left, int32_t top, const uint8_t *menu, int32_t *first, int32_t *last) {
    for (int k = 0; k < shown->count; k++)
        if (shown->shots[k].casts_shadow) draw(window, &shown->shots[k], true, left, top, menu, first, last);
    for (int k = 0; k < shown->count; k++) draw(window, &shown->shots[k], false, left, top, menu, first, last);
}

/* In slow motion the picture is put together from its parts (glide.c). Draws `thing` or its shadow, if it is a shot. */
bool shot_scene_draw(uint32_t *window, uint32_t thing, bool shadow, int32_t left, int32_t top) {
    int32_t first = 0, last = 0;
    for (int k = 0; k < shown->count && thing; k++) {
        if (shown->shots[k].thing != thing) continue;
        draw(window, &shown->shots[k], shadow, left, top, 0, &first, &last);
        return true;
    }
    return false;
}

/* Put them into a picture of the game's size for the walls that reflect them (mirrors.c), behind what is there already. */
void shots_reflect(uint8_t *colors) {
    for (int k = 0; k < shown->count; k++) {
        struct area area = shape(&shown->shots[k], 1, false);
        for (int32_t y = area.y0; y < area.y1; y++)
            for (int32_t x = area.x0; x < area.x1; x++) {
                struct light l = lights[y][x];
                lights[y][x] = (struct light){0, 0};
                if (l.covers >= 0.5f && !colors[y * WIDTH + x]) colors[y * WIDTH + x] = heat_color(&shown->shots[k], l.heat);
            }
    }
}
