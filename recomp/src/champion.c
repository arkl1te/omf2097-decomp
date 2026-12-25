/* The robot that poses at the end of the World Championship. Not part of the original.
 *
 * Each robot has 5 to 11 pictures there, most of them shown for 20 to 30 ticks, so it moved in jerks, 4 times per second. The game
 * still draws them like that, but the window shows the robot on its way from one pose to the next.
 *
 * A robot is made of stiff parts with joints between them. champion_joints.h says where the joints are in each picture. From that
 * follows which part each pixel belongs to. The joints go along smooth curves through their places in the pictures. Each part is laid
 * along them, from both pictures, and one fades into the other. So shades and what can't be seen in one of them change little by little.
 *
 * Each pose is seen as it is at the moment when the game starts to show it, so everything takes as long as before. A pose that the
 * robot stays in is left in time to reach the next one: the way there takes about as long as the others.
 *
 * Nothing of the game reads what is here. */
#include <math.h>
#include <stdlib.h>

#include "champion.h"
#include "guest.h"
#include "particles.h"
#include "runtime.h"
#include "shared.h"

enum { WIDTH = SCREEN_PITCH, HEIGHT = 200, ALL = WIDTH * HEIGHT, N = PARTICLE_SCALE };
enum { BOTTOM = 150 };                  /* no robot is lower */
enum { ROBOTS = 11, FIRST_ROBOT = 10 /* animation of the screen */, MOST_PICTURES = 11, MOST_JOINTS = 30, MOST_PARTS = 24 };
#define TICKS 100.0                     /* in a second */

struct point { double x, y; };
struct part { uint8_t count, joints[3]; float width; };         /* a stick with two joints or a plate with three, and how far it goes beyond them */
#include "champion_joints.h"

static const struct robot *robot;       /* the one shown */
static uint8_t pictures[MOST_PICTURES][ALL];
static uint8_t parts[MOST_PICTURES][ALL];               /* 1 + the part that a pixel belongs to */
static uint32_t borrowed[MOST_PICTURES][ALL];           /* a bit for each part next to it that has it as well, under the others */
static struct point joints[MOST_PICTURES][MOST_JOINTS];
static uint32_t has[2][MOST_PICTURES][ALL];             /* a bit for each part that has this pixel or one beside it; [1] with what it borrows */
static struct box { int32_t left, top, right, bottom; } boxes[2][MOST_PICTURES][MOST_PARTS];    /* around those; empty if right is 0 */

/* ---- which part a pixel belongs to -------------------------------------------------------------------------- */

static struct point plus(struct point a, struct point b) { return (struct point){a.x + b.x, a.y + b.y}; }
static struct point minus(struct point a, struct point b) { return (struct point){a.x - b.x, a.y - b.y}; }
static struct point times(struct point a, double n) { return (struct point){a.x * n, a.y * n}; }
static double dot(struct point a, struct point b) { return a.x * b.x + a.y * b.y; }
static double cross(struct point a, struct point b) { return a.x * b.y - a.y * b.x; }
static double length(struct point a) { return sqrt(dot(a, a)); }
static double clamp01(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

static double from_line(struct point p, struct point a, struct point b) {
    struct point way = minus(b, a);
    return length(minus(p, plus(a, times(way, clamp01(dot(minus(p, a), way) / fmax(dot(way, way), 1e-9))))));
}

/* How far a point is from the joints of a part and what is between them. */
static double from_part(struct point p, const struct part *part, const struct point *j) {
    struct point a = j[part->joints[0]], b = j[part->joints[1]], c = j[part->joints[2]];
    if (part->count == 2) return from_line(p, a, b);
    double one = cross(minus(b, a), minus(p, a)), two = cross(minus(c, b), minus(p, b)), three = cross(minus(a, c), minus(p, c));
    if ((one >= 0 && two >= 0 && three >= 0) || (one <= 0 && two <= 0 && three <= 0)) return 0;
    return fmin(from_line(p, a, b), fmin(from_line(p, b, c), from_line(p, c, a)));
}

/* How to find the place of a point in a part's own picture: x' = x0 + xx * x + xy * y, and so on. */
struct way_back { double x0, xx, xy, y0, yx, yy; };

/* From a part whose joints are at `j` to where they are at `own`. False if it is seen from its edge. */
static bool way_back(const struct part *part, const struct point *j, const struct point *own, struct way_back *w) {
    const uint8_t *k = part->joints;
    struct point a = j[k[0]], u = minus(j[k[1]], a), v, own_a = own[k[0]], own_u = minus(own[k[1]], own_a), own_v;
    if (part->count == 3) {
        v = minus(j[k[2]], a), own_v = minus(own[k[2]], own_a);
    } else {                                            /* a stick can get shorter, but not thinner */
        const double SHORT = 0.5;
        double size = fmax(length(u), 1e-6), own_size = fmax(length(own_u), 1e-6);
        if (size < SHORT) return false;
        v = times((struct point){-u.y, u.x}, 1 / size), own_v = times((struct point){-own_u.y, own_u.x}, 1 / own_size);
    }
    double area = cross(u, v);
    if (fabs(area) < 0.5) return false;
    /* p = a + s * u + t * v; s = cross(p - a, v) / area, t = cross(u, p - a) / area */
    w->xx = (own_u.x * v.y - own_v.x * u.y) / area, w->xy = (-own_u.x * v.x + own_v.x * u.x) / area;
    w->yx = (own_u.y * v.y - own_v.y * u.y) / area, w->yy = (-own_u.y * v.x + own_v.y * u.x) / area;
    w->x0 = own_a.x - w->xx * a.x - w->xy * a.y, w->y0 = own_a.y - w->yx * a.x - w->yy * a.y;
    return true;
}

static struct point go_back(const struct way_back *w, struct point p) {
    return (struct point){w->x0 + w->xx * p.x + w->xy * p.y, w->y0 + w->yx * p.x + w->yy * p.y};
}

static int32_t brightness(uint8_t color) {
    const uint8_t *c = mem + g_robot_palette + color * 3u;
    return c[0] + c[1] + c[2];
}

/* Give each pixel of picture `k` to a part: one that is close, and that has something like it in the pictures before and after. */
static void parts_find(int32_t k, const int32_t *near, int32_t count) {
    enum { AROUND = 1, FAR = 14, TIMES = 3 };
    const double EMPTY = 1.5, DIFFERENT = 1.0 / 60, MATCH = 2.5, NEIGHBOUR = 0.5, THIN = 0.6;
    static float costs[BOTTOM][WIDTH][MOST_PARTS];
    static int32_t light[256];
    struct way_back ways[2][MOST_PARTS];
    bool known[2][MOST_PARTS];
    for (int32_t i = 0; i < 256; i++) light[i] = brightness((uint8_t)i);
    for (int32_t n = 0; n < count; n++)
        for (int32_t i = 0; i < robot->parts; i++) known[n][i] = way_back(&robot->part[i], joints[k], joints[near[n]], &ways[n][i]);

    memset(parts[k], 0, sizeof parts[k]);
    for (int32_t y = 0; y < BOTTOM; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            if (!pictures[k][y * WIDTH + x]) continue;
            int32_t best = 0;
            for (int32_t i = 0; i < robot->parts; i++) {
                const struct part *part = &robot->part[i];
                struct point p = {x + 0.5, y + 0.5};
                double far = fmax(from_part(p, part, joints[k]) - part->width, 0), cost = far;
                for (int32_t n = 0; n < count && far < FAR; n++) {
                    double sum = 0;
                    int32_t seen = 0;
                    for (int32_t j = 0; j < 9 && known[n][i]; j++) {
                        int32_t dx = j % 3 - 1, dy = j / 3 - 1, u = x + dx * AROUND, v = y + dy * AROUND;
                        if (u < 0 || v < 0 || u >= WIDTH || v >= BOTTOM) continue;
                        struct point o = go_back(&ways[n][i], (struct point){u + 0.5, v + 0.5});
                        int32_t ou = (int32_t)floor(o.x), ov = (int32_t)floor(o.y);
                        if (ou < 0 || ov < 0 || ou >= WIDTH || ov >= BOTTOM) continue;
                        uint8_t here = pictures[k][v * WIDTH + u], there = pictures[near[n]][ov * WIDTH + ou];
                        sum += !here != !there ? EMPTY : fmin(abs(light[here] - light[there]) * DIFFERENT, 1);
                        seen++;
                    }
                    cost += (seen ? sum / seen : 1) * MATCH / count;
                }
                if (far >= FAR) cost += MATCH * EMPTY;
                if (far <= 0 && part->count == 2) cost -= THIN;         /* arms and blades are in front of the body */
                costs[y][x][i] = (float)cost;
                if (cost <= costs[y][x][best]) best = i;
            }
            parts[k][y * WIDTH + x] = (uint8_t)(best + 1);
        }

    for (int32_t time = 0; time < TIMES; time++)        /* pixels like to belong to the same part as those around them */
        for (int32_t y = 1; y < BOTTOM - 1; y++)
            for (int32_t x = 1; x < WIDTH - 1; x++) {
                int32_t at = y * WIDTH + x, best = 0;
                if (!parts[k][at]) continue;
                double least = 1e9, bonus[MOST_PARTS + 1] = {0};
                for (int32_t j = 0; j < 9; j++) bonus[parts[k][at + (j / 3 - 1) * WIDTH + j % 3 - 1]] += j == 4 ? 0 : NEIGHBOUR;
                for (int32_t i = 0; i < robot->parts; i++)
                    if (costs[y][x][i] - bonus[i + 1] <= least) least = costs[y][x][i] - bonus[i + 1], best = i;
                parts[k][at] = (uint8_t)(best + 1);
            }
}

/* Around a joint, the parts on both sides of it also have what belongs to the other one: it closes the gap when they turn. */
static void borrow(int32_t k) {
    const double TOGETHER = 9, AROUND = 9;
    memset(borrowed[k], 0, sizeof borrowed[k]);
    for (int32_t a = 0; a < robot->parts; a++)
        for (int32_t b = 0; b < robot->parts; b++) {
            const struct part *one = &robot->part[a], *two = &robot->part[b];
            double nearest = 1e9;
            struct point joint = {0};
            for (int32_t i = 0; i < one->count && a != b; i++) {
                struct point p = joints[k][one->joints[i]];
                double d = from_part(p, two, joints[k]);
                if (d < nearest) nearest = d, joint = p;
            }
            if (nearest > TOGETHER) continue;
            for (int32_t y = (int32_t)fmax(joint.y - AROUND, 0); y < joint.y + AROUND && y < BOTTOM; y++)
                for (int32_t x = (int32_t)fmax(joint.x - AROUND, 0); x < joint.x + AROUND && x < WIDTH; x++)
                    if (parts[k][y * WIDTH + x] == b + 1 && length(minus((struct point){x + 0.5, y + 0.5}, joint)) < AROUND) borrowed[k][y * WIDTH + x] |= 1u << a;
        }
}

static void measure(int32_t k) {
    memset(has[0][k], 0, sizeof has[0][k]);
    memset(has[1][k], 0, sizeof has[1][k]);
    for (int32_t y = 1; y < BOTTOM; y++)
        for (int32_t x = 1; x < WIDTH - 1; x++)
            for (int32_t j = 0; j < 9; j++) {
                int32_t at = y * WIDTH + x, from = at + (j / 3 - 1) * WIDTH + j % 3 - 1;
                if (parts[k][from]) has[0][k][at] |= 1u << (parts[k][from] - 1);
                has[1][k][at] |= borrowed[k][from];
            }
    memset(boxes[0][k], 0, sizeof boxes[0][k]);
    memset(boxes[1][k], 0, sizeof boxes[1][k]);
    for (int32_t y = 0; y < BOTTOM; y++)
        for (int32_t x = 0; x < WIDTH; x++)
            for (int32_t i = 0; i < 2 * robot->parts; i++) {
                struct box *box = &boxes[i & 1][k][i >> 1];
                if (!(has[i & 1][k][y * WIDTH + x] >> (i >> 1) & 1)) continue;
                if (!box->right) *box = (struct box){x, y < 2 ? -20 : y, 0, 0};         /* it may go on above the screen */
                box->left = x < box->left ? x : box->left, box->right = x + 1 > box->right ? x + 1 : box->right;
                box->bottom = y + 1;
            }
}

/* ---- the robot between two pictures -------------------------------------------------------------------------- */

struct color { float r, g, b, solid; };         /* the colours times `solid` */
static struct color layer[BOTTOM * N][WIDTH * N];
static struct box drawn_box;
static float shades[256][3];                    /* the colours at this moment, 0..255 */

/* What a part has at a point of its own picture. */
struct sample { float r, g, b, solid, unknown /* something is in front of it */; };

static float clamp1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

static void sample_at(int32_t k, int32_t part, bool under, float x, float y, float weight, struct sample *s) {
    x += 0.5f, y += 0.5f;                               /* the middles of pixels are whole numbers now, and always above 0 */
    int32_t from_x = (int32_t)x, from_y = (int32_t)y;
    float across = clamp1((x - (float)from_x - 0.5f) * N + 0.5f), down = clamp1((y - (float)from_y - 0.5f) * N + 0.5f);        /* sharp pixels */
    for (int32_t j = 0; j < 4; j++) {
        float share = weight * (j & 1 ? across : 1 - across) * (j & 2 ? down : 1 - down);
        int32_t u = from_x - 1 + (j & 1), v = from_y - 1 + (j >> 1), at = v * WIDTH + u;
        if (share <= 0 || u < 0 || u >= WIDTH || v >= BOTTOM) continue;
        if (v < 0) {                                    /* cut off by the edge of the screen */
            s->unknown += share;
            continue;
        }
        uint8_t color = pictures[k][at], owner = parts[k][at];
        if (!color) continue;
        if (under ? !(borrowed[k][at] >> part & 1) : owner != part + 1) {
            if (under || owner > part + 1) s->unknown += share;         /* if the other one is behind, this one isn't there */
            continue;
        }
        s->r += share * shades[color][0], s->g += share * shades[color][1], s->b += share * shades[color][2];
        s->solid += share;
    }
}

/* Whether a part has something around a point of its own picture; also above the screen, as nobody knows what is there. */
static bool has_at(int32_t k, int32_t part, bool under, float x, float y) {
    if (x < 0 || x >= WIDTH || y < -20 || y >= BOTTOM) return false;
    return has[under][k][(y < 1 ? 1 : (int32_t)y) * WIDTH + (int32_t)x] >> part & 1;
}

/* Lay part `i` along the joints `j`: from picture `a`, and with a share of `t` from picture `b`. */
static void part_draw(int32_t i, bool under, int32_t a, int32_t b, float t, const struct point *j) {
    const struct part *part = &robot->part[i];
    struct way_back to_a, to_b;
    if (!way_back(part, j, joints[a], &to_a) || !way_back(part, j, joints[b], &to_b)) return;
    double left = 1e9, top = 1e9, right = -1e9, bottom = -1e9;
    for (int32_t corner = 0; corner < 8; corner++) {    /* where the boxes of both pictures come to */
        const struct box *box = &boxes[under][corner & 4 ? b : a][i];
        struct way_back there;
        if (!box->right || !way_back(part, joints[corner & 4 ? b : a], j, &there)) continue;
        struct point p = go_back(&there, (struct point){corner & 1 ? box->right : box->left, corner & 2 ? box->bottom : box->top});
        left = fmin(left, p.x), right = fmax(right, p.x), top = fmin(top, p.y), bottom = fmax(bottom, p.y);
    }
    if (right <= 0 || left >= WIDTH) return;
    int32_t x0 = (int32_t)(fmax(left, 0) * N), x1 = (int32_t)(fmin(right, WIDTH) * N), y0 = (int32_t)(fmax(top, 0) * N), y1 = (int32_t)(fmin(bottom, BOTTOM) * N);
    for (int32_t v = y0; v < y1; v++) {
        struct point p = {(x0 + 0.5) / N, (v + 0.5) / N}, start_a = go_back(&to_a, p), start_b = go_back(&to_b, p);
        float ax = (float)start_a.x, ay = (float)start_a.y, bx = (float)start_b.x, by = (float)start_b.y;
        const float ax_step = (float)to_a.xx / N, ay_step = (float)to_a.yx / N, bx_step = (float)to_b.xx / N, by_step = (float)to_b.yx / N;
        for (int32_t u = x0; u < x1; u++, ax += ax_step, ay += ay_step, bx += bx_step, by += by_step) {
            if (!has_at(a, i, under, ax, ay) && !has_at(b, i, under, bx, by)) continue;
            struct sample s = {0};
            sample_at(a, i, under, ax, ay, 1 - t, &s);
            sample_at(b, i, under, bx, by, t, &s);
            if (s.solid <= 0.002f) continue;
            float known = fmaxf(1 - s.unknown, s.solid), solid = s.solid / known, scale = 1 / known;    /* only one of the pictures may know */
            struct color *to = &layer[v][u];
            to->r = to->r * (1 - solid) + s.r * scale, to->g = to->g * (1 - solid) + s.g * scale, to->b = to->b * (1 - solid) + s.b * scale;
            to->solid = to->solid * (1 - solid) + solid;
        }
    }
    drawn_box.left = x0 < drawn_box.left ? x0 : drawn_box.left, drawn_box.right = x1 > drawn_box.right ? x1 : drawn_box.right;
    drawn_box.top = y0 < drawn_box.top ? y0 : drawn_box.top, drawn_box.bottom = y1 > drawn_box.bottom ? y1 : drawn_box.bottom;
}

/* Draw the robot with its joints at `j` over `window`. */
static void robot_draw(uint32_t *window, int32_t a, int32_t b, double t, const struct point *j) {
    drawn_box.left = WIDTH * N, drawn_box.top = BOTTOM * N, drawn_box.right = drawn_box.bottom = 0;
    memset(layer, 0, sizeof layer);
    for (int32_t i = 0; i < robot->parts; i++) part_draw(i, true, a, b, (float)t, j);
    for (int32_t i = 0; i < robot->parts; i++) part_draw(i, false, a, b, (float)t, j);
    for (int32_t v = drawn_box.top; v < drawn_box.bottom; v++)
        for (int32_t u = drawn_box.left; u < drawn_box.right; u++) {
            const struct color *c = &layer[v][u];
            if (c->solid <= 0) continue;
            uint32_t *p = &window[v * WIDTH * N + u], old = *p;
            float rest = 1 - c->solid;
            uint32_t red = (uint32_t)(c->r + (float)(old & 0xFF) * rest + 0.5f), green = (uint32_t)(c->g + (float)(old >> 8 & 0xFF) * rest + 0.5f);
            uint32_t blue = (uint32_t)(c->b + (float)(old >> 16 & 0xFF) * rest + 0.5f);
            *p = red | green << 8 | blue << 16 | 0xFF000000u;
        }
}

/* ---- its way from pose to pose ------------------------------------------------------------------------------ */

/* The poses one after another, with their ticks. A script that starts again is written down until its third round. */
enum { MOST_FRAMES = 20, MOST_VISITS = 3 * MOST_FRAMES };
static struct visit { int32_t picture; double from, length; } visits[MOST_VISITS];
static int32_t visit_count;
static int32_t round_from, round_ticks;         /* the part that comes again and again; `round_ticks` = 0: none */

static void visit_add(int32_t picture, double length) {
    double from = visit_count ? visits[visit_count - 1].from + visits[visit_count - 1].length : 0;
    visits[visit_count] = (struct visit){picture, from, length};
    visit_count++;
}

/* Letters for the pictures with their ticks; "d" and a number before one of them: go on at this tick. */
static bool script_read(const char *s) {
    struct { int32_t picture, from, length; } frames[MOST_FRAMES];
    int32_t count = 0, tick = 0, jump = 0;
    while (*s && !jump) {
        if (*s == '-' || (*s >= '0' && *s <= '9')) s++;
        else if (*s == 'd') jump = atoi(s + 1);
        else if (*s < 'A' || *s >= 'A' + robot->pictures || count == MOST_FRAMES) return false;
        else {
            frames[count].picture = *s - 'A', frames[count].from = tick, frames[count].length = atoi(s + 1);
            tick += frames[count++].length;
            s++;
        }
    }
    if (!count) return false;
    visit_count = round_ticks = 0;
    for (int32_t i = 0; i < count; i++) visit_add(frames[i].picture, frames[i].length);
    if (jump > tick) {                                  /* within the letter that it stands before: its picture stays */
        while (*s && !(*s >= 'A' && *s <= 'Z')) s++;
        if (*s < 'A' || *s >= 'A' + robot->pictures) return false;
        visit_add(*s - 'A', atoi(s + 1));
        return true;
    }
    if (!jump) return true;
    round_from = jump - 1;                              /* the first tick is 1 */
    int32_t first = 0;
    while (first < count - 1 && round_from >= frames[first].from + frames[first].length) first++;
    if (first == count - 1) return true;                /* it only stays as it is */
    round_ticks = tick - round_from;
    for (int32_t again = 0; again < 2; again++)
        for (int32_t i = first; i < count; i++)
            visit_add(frames[i].picture, i > first ? frames[i].length : frames[i].from + frames[i].length - round_from);
    return true;
}

/* How many ticks before the end of its time the robot leaves the pose of visit `i`. */
static double leaves(int32_t i) {
    const double LONG = 60, USUAL = 30;                 /* it stays in poses that are longer */
    double own = visits[i].length, next = i + 1 < visit_count ? visits[i + 1].length : LONG + 1;
    return own <= LONG ? own : next <= LONG ? next : USUAL;
}

/* How fast a joint goes when it is at its place in visit `i`, along one axis; never beyond the places before and after (Fritsch and
   Butland). */
static double speed(int32_t i, int32_t joint, bool down) {
    if (i == 0 || i + 1 >= visit_count || leaves(i) < visits[i].length) return 0;
    const struct point *a = &joints[visits[i - 1].picture][joint], *b = &joints[visits[i].picture][joint], *c = &joints[visits[i + 1].picture][joint];
    double before = leaves(i - 1), after = leaves(i), one = (down ? b->y - a->y : b->x - a->x) / before, two = (down ? c->y - b->y : c->x - b->x) / after;
    if (one * two <= 0) return 0;
    return 3 * (before + after) / ((2 * after + before) / one + (after + 2 * before) / two);
}

/* A smooth curve from `a` to `b`, which it leaves and reaches with these speeds; `ticks` is the time in between. */
static double curve(double a, double b, double speed_a, double speed_b, double ticks, double part) {
    double p2 = part * part, p3 = p2 * part;
    return a * (2 * p3 - 3 * p2 + 1) + b * (3 * p2 - 2 * p3) + ticks * (speed_a * (p3 - 2 * p2 + part) + speed_b * (p3 - p2));
}

/* The robot at `tick`: how much of the way from picture `a` to `b` it has behind it, and its joints. */
static double robot_at(double tick, int32_t *a, int32_t *b, struct point *j) {
    int32_t i = 0;
    while (i + 1 < visit_count && tick >= visits[i + 1].from) i++;
    *a = *b = visits[i].picture;
    double ticks = leaves(i), gone = tick - (visits[i].from + visits[i].length - ticks);
    if (i + 1 == visit_count || gone <= 0 || visits[i + 1].picture == *a) return 0;
    *b = visits[i + 1].picture;
    double part = fmin(gone / ticks, 1);
    for (int32_t k = 0; k < robot->joints; k++) {
        j[k].x = curve(joints[*a][k].x, joints[*b][k].x, speed(i, k, false), speed(i + 1, k, false), ticks, part);
        j[k].y = curve(joints[*a][k].y, joints[*b][k].y, speed(i, k, true), speed(i + 1, k, true), ticks, part);
    }
    return part;
}

/* ---- following the game ------------------------------------------------------------------------------------- */

/* A frame of the game. */
struct frame {
    uint8_t behind[ALL];                /* without the robot */
    uint8_t scene[ALL];                 /* with it */
    uint8_t whole[ALL];                 /* and with the text */
    double tick;                        /* of the robot's poses, see `visits` */
};
static struct frame frames[2], *drawn = &frames[0], *shown = &frames[1];
static uint8_t last_whole[ALL];         /* the frame before: the screen is copied piece by piece */

bool champion_there;
static bool any_shown, leaving;
static int32_t button;                  /* the robot's animation of the screen */
static int32_t last_tick, rounds;
static double tick_zero;                /* seconds: when tick 0 was */

static double seconds(void) { return (double)now_ns() / 1e9; }

/* The parts of every picture, and what else depends on them. */
static void robot_prepare(void) {
    for (int32_t k = 0; k < robot->pictures; k++)
        for (int32_t i = 0; i < robot->joints; i++) {
            const float *place = robot->places[k * robot->joints + i];
            joints[k][i] = (struct point){place[0], place[1]};
        }
    for (int32_t k = 0; k < robot->pictures; k++) {
        int32_t near[MOST_PICTURES], count = 0;         /* the pictures that come before or after this one */
        for (int32_t i = 0; i + 1 < visit_count; i++)
            for (int32_t way = 0; way < 2; way++) {
                int32_t one = visits[i + way].picture, other = visits[i + 1 - way].picture;
                bool new = one == k && other != k;
                for (int32_t n = 0; n < count; n++) new &= near[n] != other;
                if (new && count < 2) near[count++] = other;
            }
        parts_find(k, near, count);
        borrow(k);
        measure(k);
    }
}

/* The screen has been loaded, with the robot `model` (HAR_MODEL). */
void champion_begin(int32_t model) {
    champion_there = any_shown = leaving = false;
    if (!particles_smooth() || model < 0 || model >= ROBOTS) return;
    robot = &robots[model];
    button = FIRST_ROBOT + model;
    gptr b = BUTTON(U32(g_buttons), button);
    if (U8(b + BTN_SPRITE_COUNT) != robot->pictures || !U32(b + BTN_SCRIPT) || !script_read(gstr(U32(b + BTN_SCRIPT)))) return;
    for (int32_t i = 0; i < robot->pictures; i++) {     /* other pictures have their joints elsewhere */
        gptr sprite = b + BTN_SPRITES + (uint32_t)i * 0x10;
        const int16_t *box = robot->boxes[i];
        if (!U32(sprite + SPRITE_DATA) || I16(sprite + SPRITE_X) != box[0] || I16(sprite + SPRITE_Y) != box[1]) return;
        if (I16(sprite + SPRITE_WIDTH) != box[2] || I16(sprite + SPRITE_HEIGHT) != box[3]) return;
        sprite_to_pixels(sprite, 0, 0, (uint8_t (*)[WIDTH])pictures[i]);
    }
    robot_prepare();
    last_tick = rounds = 0;
    champion_there = true;
}

void champion_entry(int32_t i) {
    if (i == button) memcpy(drawn->behind, mem + U32(g_frame_buffer), sizeof drawn->behind);
    if (i == button + 1) memcpy(drawn->scene, mem + U32(g_frame_buffer), sizeof drawn->scene);
}

/* The frame is complete, and goes to the screen now. */
void champion_frame_end(void) {
    if (!champion_there) return;
    memcpy(drawn->whole, mem + U32(g_frame_buffer), sizeof drawn->whole);
    memcpy(last_whole, any_shown ? shown->whole : drawn->whole, sizeof last_whole);
    struct frame *f = drawn;
    drawn = shown;
    shown = f;

    int32_t tick = I16(BUTTON(U32(g_buttons), button) + BTN_FRAME);
    if (round_ticks) {
        if (tick >= round_from + round_ticks) tick -= round_ticks;
        if (tick < last_tick && rounds++) tick_zero += round_ticks / TICKS;     /* the third round is like the second one */
        last_tick = tick;
        if (rounds) tick += round_ticks;
    }
    shown->tick = tick;

    /* The game counts whole ticks, and one or two for a frame. Follow it without its jerks. */
    enum { FARTHEST = 5 };
    double now = seconds(), ahead = shown->tick + 0.5 - (now - tick_zero) * TICKS;
    if (!any_shown || fabs(ahead) > FARTHEST) tick_zero = now - (shown->tick + 0.5) / TICKS;
    else tick_zero -= ahead * 0.05 / TICKS;
    any_shown = true;
}

/* The ending is over, but its picture stays until the next screen has faded it out. */
void champion_leave(void) {
    leaving = true;
    if (!any_shown) champion_there = false;
}

/* The tick it is now, with fractions. If no frame comes, everything stands still. */
static double tick_now(void) {
    enum { WAITS = 3 };
    double tick = (seconds() - tick_zero) * TICKS;
    return tick < 0 ? 0 : tick > shown->tick + WAITS ? shown->tick + WAITS : tick;
}

/* Draw the ending as it is at this moment into `window`, all of it. `screen` is what the game shows. Returns false if there is
   nothing to draw; then the game's own picture is right. */
bool champion_draw(uint32_t *window, const uint8_t *screen) {
    if (!champion_there || !any_shown) return false;
    static uint8_t other[ALL];                          /* something is on the screen that isn't part of the scene */
    uint32_t others = 0, palette[256];
    for (uint32_t i = 0; i < ALL; i++) {
        other[i] = screen[i] != shown->whole[i] && screen[i] != last_whole[i];
        others += other[i];
    }
    if (others > ALL / 4) {                             /* another screen */
        if (leaving) champion_there = false;
        return false;
    }
    for (int i = 0; i < 256; i++) {
        uint8_t c[3];
        vga_palette_get(i, &c[0], &c[1], &c[2]);
        palette[i] = 0xFF000000u;
        for (int k = 0; k < 3; k++) palette[i] |= (c[k] * 255u / 63) << 8 * k, shades[i][k] = (float)(c[k] * 255u / 63);
    }

    int32_t a, b;
    struct point j[MOST_JOINTS];
    double part = robot_at(tick_now(), &a, &b, j);
    bool stands = part <= 0;
    for (int32_t y = 0; y < HEIGHT; y++) {
        uint32_t *row = window + y * N * WIDTH * N;
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t i = y * WIDTH + x;
            uint32_t color = palette[stands && pictures[a][i] ? pictures[a][i] : shown->behind[i]];
            for (int32_t k = 0; k < N; k++) row[x * N + k] = color;
        }
        for (int32_t k = 1; k < N; k++) memcpy(row + k * WIDTH * N, row, WIDTH * N * sizeof *row);
    }
    if (!stands) robot_draw(window, a, b, part, j);
    for (int32_t i = 0; i < ALL; i++) {                 /* the text, and menus */
        if (!other[i] && shown->whole[i] == shown->scene[i]) continue;
        uint32_t color = palette[other[i] ? screen[i] : shown->whole[i]];
        for (int32_t k = 0; k < N * N; k++) window[(i / WIDTH * N + k / N) * WIDTH * N + i % WIDTH * N + k % N] = color;
    }
    return true;
}
