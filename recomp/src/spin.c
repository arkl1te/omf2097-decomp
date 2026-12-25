/* Flail's spinning throw. Not part of the original.
 *
 * Flail holds the opponent with its chain and turns around several times, ever faster, before it lets go. The game has eight poses of
 * Flail for that, 45 degrees apart, but only one picture of the opponent, which it moves to the left and to the right. Which of the two
 * is in front for half of the time depended on who is the first player: the second player's Flail always hid its opponent.
 *
 * Here the opponent goes around Flail: behind it in one half of the turn and in front in the other, larger when it is near, with its
 * face to Flail, and its head swings out the faster it gets. How it looks from each side is in the mech lab's file, where each robot
 * turns around in 20 pictures. What is between them is made from the nearest one.
 *
 * Flail gets a picture for each tick on the way from one pose to the next. As in poses.c it is made of parts between joints. The
 * joints go around in circles, seen from the side, and each part is taken from the nearer one of the two poses.
 *
 * Each pose comes at the same moment as before. Only the window shows these pictures (draw_list_pose), so fights, recordings and
 * network games don't change. */
#include <math.h>
#include <stdlib.h>

#include "har.h"
#include "points.h"
#include "poses.h"
#include "shared.h"
#include "spin.h"

enum { FLAIL = 7, SPIN = 20, SIDES = 2 };               /* HAR_MODEL; the move */
enum { LEFT = PICTURE_LEFT, TOP = PICTURE_TOP, WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };
enum { A, B, C, D, E, F, G, H, POSES };
enum { ROBOT_COLORS = 48, SHADES = 16, RAMPS = ROBOT_COLORS / SHADES };
enum { BLUE = 1, ORANGE = 2, GRAY = 4, ANY = 7, GRAY_RAMP = 2 };     /* the three colours of a robot, as they are named here */
#define POSE_STEP 45.0                                       /* degrees from pose to pose */

typedef pose_picture picture;

static double cosine(double degrees) { return cos(degrees * M_PI / 180); }
static double sine(double degrees) { return sin(degrees * M_PI / 180); }

/* ---- the turn ------------------------------------------------------------------------------------------------ */

/* How many ticks the script shows each pose, from A on. The opponent flies away after the last one, a D. */
static const uint8_t lengths[] = {8, 7, 6, 5, 4, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
enum { STEPS = sizeof lengths, MOST_TICKS = 100 };
/* Where the script puts the opponent in each pose, in front of Flail, and whether it turns it around there. */
static const struct { int8_t x; bool turned; } script_places[POSES] = {{35, 0}, {20, 0}, {0, 0}, {-20, 1}, {-35, 1}, {-20, 1}, {0, 1}, {20, 0}};

/* For each tick how far Flail has turned since the last pose, 0..1. At first the opponent is in front of it, on the right for a Flail that
   faces right, and then it goes away from the viewer. */
static struct moment { uint8_t pose; double part; uint8_t own, opponent; /* the numbers of their pictures; NONE = the pose itself */ } moments[MOST_TICKS];
static int32_t ticks, own_count, opponent_count;        /* 0 = not worked out yet */
enum { NONE = 0xFF, OWN_MOST = 48, OPPONENT_MOST = SPIN_SPRITES - OWN_MOST };

static double angle_at(int32_t tick) { return POSE_STEP * (moments[tick].pose + moments[tick].part); }

/* How far the opponent leans back, in degrees: it no longer changes when the turns are the fastest. */
static double lean_at(int32_t tick) {
    enum { LEAST = 8, MOST = 32, FASTEST_FROM = 55 };
    return LEAST + (MOST - LEAST) * fmin(1, (double)tick / FASTEST_FROM);
}

static void moments_make(void) {
    const double SETS_OFF = 1.25;                       /* the first step begins more slowly */
    ticks = own_count = opponent_count = 0;
    for (int32_t i = 0; i < STEPS; i++)
        for (int32_t k = 0; k < lengths[i]; k++) {
            struct moment *m = &moments[ticks];
            *m = (struct moment){(uint8_t)(i % POSES), (double)k / lengths[i], NONE, NONE};
            if (!i) m->part = pow(m->part, SETS_OFF);
            for (int32_t j = 0; j < ticks; j++) {
                if (moments[j].pose != m->pose || moments[j].part != m->part) continue;
                m->own = moments[j].own;
                if (lean_at(j) == lean_at(ticks)) m->opponent = moments[j].opponent;
            }
            if (m->own == NONE && m->part > 0 && own_count < OWN_MOST) m->own = (uint8_t)own_count++;
            if (m->opponent == NONE && opponent_count < OPPONENT_MOST) m->opponent = (uint8_t)opponent_count++;
            ticks++;
        }
}

/* ---- laying pictures down ------------------------------------------------------------------------------------ */

/* A pixel looks at so many places in the picture it is made from, across and down, and gets the shade that most of them have, or 0. */
enum { FINE = 3 };
struct votes { int32_t covered, counts[RAMPS], sums[RAMPS]; };
static void vote(struct votes *v, uint8_t color) {
    v->covered++;
    v->counts[color / SHADES]++;
    v->sums[color / SHADES] += color % SHADES;
}
static uint8_t votes_color(const struct votes *v) {
    int32_t best = 0;
    if (v->covered * 2 < FINE * FINE) return 0;
    for (int32_t r = 1; r < RAMPS; r++)
        if (v->counts[r] > v->counts[best]) best = r;
    int32_t color = best * SHADES + (v->sums[best] + v->counts[best] / 2) / v->counts[best];
    return (uint8_t)(color ? color : 1);
}
static struct point inside_pixel(int32_t x, int32_t y, int32_t i) { return (struct point){x + (i % FINE + 0.5) / FINE, y + (i / FINE + 0.5) / FINE}; }

/* ---- Flail --------------------------------------------------------------------------------------------------- */

/* Its joints. Left and right are Flail's own. */
enum joint {
    WHEEL_L, WHEEL_R, SPINE_TOP, SPINE_END, HOOK_L, HOOK_R /* where the arms with the chain begin */, HAND_L, HAND_R, CHAIN /* its middle */,
    SHOULDER_L, SHOULDER_R, ELBOW_L, ELBOW_R, FIST_L, FIST_R, JOINTS
};
static const struct point joints[POSES][JOINTS] = {
    [A] = {{9, -6}, {5, -4.5}, {1, -30}, {5, -12}, {11, -44}, {-2, -44}, {35, -48}, {31, -50.5}, {48, -55},
           {-12, -38}, {-13, -37}, {-20, -40}, {-28, -39.5}, {-32, -43}, {-49, -40.5}},
    [B] = {{-7, -7}, {19, -5}, {4, -30}, {6, -12}, {-8, -45}, {26, -44.5}, {9, -50.5}, {45, -49}, {28, -52},
           {-21, -36}, {29, -36}, {-33, -38.5}, {14, -38}, {-55, -43.5}, {11.5, -42}},
    [C] = {{-12.5, -7}, {26, -7}, {7, -30}, {7, -12}, {-19, -45}, {34, -44}, {-13, -48}, {35, -47}, {10, -51},
           {-27, -36}, {41, -37}, {-28, -40.5}, {45, -39.5}, {-45, -47}, {68, -41}},
    [D] = {{-9, -6}, {23, -7}, {10.5, -30}, {7.5, -12}, {-13, -47}, {30, -44}, {-29, -50}, {12, -49}, {-14, -52},
           {-11, -34}, {41, -36}, {-1, -41}, {53, -38}, {4, -49}, {75, -38}},
    [E] = {{3, -4.5}, {9, -7}, {11, -30}, {8, -12}, {8, -46}, {3, -43}, {-24, -53}, {-13, -45.5}, {-35, -54},
           {13, -34}, {20, -37}, {33, -41}, {34, -36}, {57, -47}, {47, -36.5}},
    [F] = {{16, -6}, {-8, -7}, {9, -30}, {7.5, -12}, {27, -44.5}, {-5, -41}, {4, -54}, {-31, -47.5}, {-32, -56.5},
           {35, -36}, {-12, -36}, {48, -40}, {-2, -37}, {69, -44}, {8, -38}},
    [G] = {{25, -7}, {-13.5, -7}, {6, -30}, {6, -12}, {31.5, -42}, {-20, -41}, {30, -53}, {-27, -49.5}, {2, -59.5},
           {40, -36}, {-27, -33}, {42, -38}, {-28, -36}, {46, -41}, {-39.5, -36.5}},
    [H] = {{23, -7}, {-9, -6}, {3, -30}, {5, -12}, {21, -42}, {-20, -42}, {41, -50.5}, {-1, -51}, {36, -58.5},
           {29, -36}, {-30, -36}, {21, -37}, {-41, -38}, {15, -39}, {-64, -38}},
};
/* What is seen of its body, from the left to the right. */
static const struct { double from, to; } bodies[POSES] = {{-13, 16}, {-23, 30}, {-31, 46}, {-21, 42}, {-3, 21}, {-13, 41}, {-30, 41}, {-33, 30}};
enum { BODY_TOP = -49, BODY_END = -30, PRONGS_END = -22, SPINE_WIDEST = 6 };

enum part {
    WHEEL_LEFT, WHEEL_RIGHT, AXLE, SPINE, BODY, HOOK_LEFT, HOOK_RIGHT, CHAIN_LEFT, CHAIN_RIGHT, ARM_LEFT, ARM_RIGHT, FOREARM_LEFT, FOREARM_RIGHT,
    FIST_LEFT, FIST_RIGHT, PARTS
};
#define BIT(part) (1u << (part))
/* Two joints with half of the width of what is between them, or one joint with half of the width and height around it, which doesn't turn
   on the picture. Then the colours that it has beside the body and in front of it, and where it is around Flail, in degrees from its
   front to its left. */
static const struct { uint8_t from, to; double width, height; uint8_t colors, colors_on_body; double around; } parts_table[PARTS] = {
    [WHEEL_LEFT] = {WHEEL_L, WHEEL_L, 10.5, 11.5, ANY, ANY, 90}, [WHEEL_RIGHT] = {WHEEL_R, WHEEL_R, 10.5, 11.5, ANY, ANY, -90},
    [AXLE] = {WHEEL_L, WHEEL_R, 2.5, 0, ANY, ANY, 0}, [SPINE] = {SPINE_TOP, SPINE_END, 5, 0, ANY, 0, 0}, [BODY] = {0, 0, 0, 0, ANY, ANY, 0},
    [HOOK_LEFT] = {HOOK_L, HAND_L, 2.8, 0, BLUE, BLUE, 50}, [HOOK_RIGHT] = {HOOK_R, HAND_R, 2.8, 0, BLUE, BLUE, -50},
    [CHAIN_LEFT] = {HAND_L, CHAIN, 2.4, 0, GRAY, 0, 0}, [CHAIN_RIGHT] = {HAND_R, CHAIN, 2.4, 0, GRAY, 0, 0},
    [ARM_LEFT] = {SHOULDER_L, ELBOW_L, 2.6, 0, ANY, BLUE | ORANGE, 110}, [ARM_RIGHT] = {SHOULDER_R, ELBOW_R, 2.6, 0, ANY, BLUE | ORANGE, -110},
    [FOREARM_LEFT] = {ELBOW_L, FIST_L, 3, 0, ANY, BLUE | ORANGE, 128}, [FOREARM_RIGHT] = {ELBOW_R, FIST_R, 3, 0, ANY, BLUE | ORANGE, -128},
    [FIST_LEFT] = {FIST_L, FIST_L, 7.5, 7, ANY, ANY, 130}, [FIST_RIGHT] = {FIST_R, FIST_R, 7.5, 7, ANY, ANY, -130},
};
/* The parts that are behind others in a pose, so that nothing or too little is seen of them. */
static const uint16_t hidden[POSES] = {
    [A] = BIT(WHEEL_LEFT) | BIT(AXLE) | BIT(ARM_LEFT) | BIT(FOREARM_LEFT) | BIT(FIST_LEFT), [B] = BIT(ARM_RIGHT) | BIT(FOREARM_RIGHT) | BIT(HOOK_LEFT), [C] = BIT(HOOK_RIGHT),
    [D] = BIT(HOOK_RIGHT), [E] = BIT(WHEEL_RIGHT) | BIT(AXLE) | BIT(ARM_RIGHT), [F] = BIT(ARM_RIGHT) | BIT(FOREARM_RIGHT) | BIT(FIST_RIGHT),
    [G] = BIT(ARM_LEFT) | BIT(FOREARM_LEFT), [H] = BIT(ARM_LEFT) | BIT(FOREARM_LEFT) | BIT(FIST_LEFT),
};

/* So little is seen of the farther fist in pose A that it would only be in the way. */
static bool is_scrap(struct point p, int32_t pose) { return pose == A && p.x > -36 && p.x < -24 && p.y < -42; }

static struct point pixel_middle(int32_t x, int32_t y) { return (struct point){LEFT + x + 0.5, TOP + y + 0.5}; }
static double outside(double at, double from, double to) { return at < from ? from - at : at > to ? at - to : 0; }

/* How near a part is when Flail has turned by `angle`: below 0 it is behind the middle of the body. */
static double nearness(enum part part, double angle) {
    return part == BODY ? 0 : part == SPINE ? -0.02 : part == AXLE ? -0.03 : -sine(angle + parts_table[part].around);
}

/* How far a pixel is from a part of a pose; below 0 inside. For the body it is 0 there, so that what lies over it comes first. The
   prongs hang down from the body, beside the spine. */
static double from_part(struct point p, enum part part, int32_t pose) {
    const struct point *j = joints[pose];
    if (part == BODY) {
        bool prong = p.y > BODY_END && p.y < PRONGS_END && from_line(p, j[SPINE_TOP], j[SPINE_END]) > SPINE_WIDEST;
        return hypot(outside(p.x, bodies[pose].from, bodies[pose].to), prong ? 0 : outside(p.y, BODY_TOP, BODY_END));
    }
    if (parts_table[part].from == parts_table[part].to)
        return fmax(fabs(p.x - j[parts_table[part].from].x) - parts_table[part].width, fabs(p.y - j[parts_table[part].from].y) - parts_table[part].height);
    return from_line(p, j[parts_table[part].from], j[parts_table[part].to]) - parts_table[part].width;
}

static void parts_find(picture p, int32_t pose, picture parts) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            struct point at = pixel_middle(x, y);
            bool on_body = at.x > bodies[pose].from && at.x < bodies[pose].to && at.y > BODY_TOP && at.y < BODY_END;
            double nearest = 1e9;
            parts[y][x] = PARTS;
            for (enum part part = 0; part < PARTS && p[y][x] && !is_scrap(at, pose); part++) {
                uint8_t colors = !on_body ? parts_table[part].colors : nearness(part, POSE_STEP * pose) < 0 ? 0 : parts_table[part].colors_on_body;
                if (hidden[pose] & BIT(part) || !(colors >> p[y][x] / SHADES & 1)) continue;
                double d = from_part(at, part, pose);
                if (d < nearest) nearest = d, parts[y][x] = (uint8_t)part;
            }
        }
}

/* The body without what is in front of it: there it goes on as it is beside that, towards its middle and beyond. */
static void body_make(picture p, picture parts, int32_t pose, picture body) {
    int32_t middle = (int32_t)((bodies[pose].from + bodies[pose].to) / 2) - LEFT;
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            int32_t l = x, r = x, to = x;
            body[y][x] = parts[y][x] == BODY ? p[y][x] : 0;
            if (body[y][x] || !p[y][x] || y + TOP >= BODY_END) continue;
            while (l >= 0 && parts[y][l] != BODY) l--;
            while (r < WIDTH && parts[y][r] != BODY) r++;
            if (l < 0 || r == WIDTH) continue;
            while (to >= 0 && to < WIDTH && (parts[y][to] != BODY || p[y][to] / SHADES != GRAY_RAMP)) to += x < middle ? 1 : -1;
            if (to >= 0 && to < WIDTH) body[y][x] = p[y][to];
        }
}

/* The circle around Flail that a joint goes along, seen from the side: the one that fits all poses best. */
struct circle { struct point middle, c, s; };
static struct point on_circle(const struct circle *o, double steps) { return plus(o->middle, plus(times(o->c, cosine(POSE_STEP * steps)), times(o->s, sine(POSE_STEP * steps)))); }

/* Where a joint is on its way from a pose to the next one. */
static struct point joint_between(enum joint joint, int32_t pose, double part) {
    struct circle o = {{0, 0}, {0, 0}, {0, 0}};
    for (int32_t i = 0; i < POSES; i++) {
        o.middle = plus(o.middle, times(joints[i][joint], 1.0 / POSES));
        o.c = plus(o.c, times(joints[i][joint], 2 * cosine(POSE_STEP * i) / POSES));
        o.s = plus(o.s, times(joints[i][joint], 2 * sine(POSE_STEP * i) / POSES));
    }
    struct point before = minus(joints[pose][joint], on_circle(&o, pose)), after = minus(joints[(pose + 1) % POSES][joint], on_circle(&o, pose + 1));
    return plus(on_circle(&o, pose + part), plus(times(before, 1 - part), times(after, part)));
}

/* The body is an oblong seen from the side. */
static void body_between(int32_t pose, double part, double *from, double *to) {
    int32_t next = (pose + 1) % POSES;
    double wide = pow(sine(POSE_STEP * (pose + part)), 2), before = pow(sine(POSE_STEP * pose), 2), after = pow(sine(POSE_STEP * (pose + 1)), 2);
    double width1 = bodies[pose].to - bodies[pose].from, width2 = bodies[next].to - bodies[next].from, way = (wide - before) / (after - before);
    double width = sqrt(width1 * width1 * (1 - way) + width2 * width2 * way);
    double middle = (bodies[pose].from + bodies[pose].to) / 2 * (1 - part) + (bodies[next].from + bodies[next].to) / 2 * part;
    *from = middle - width / 2, *to = middle + width / 2;
}

/* An arm begins at one end of the body, and goes with that. */
static bool at_right_end(enum joint shoulder, int32_t pose) { return joints[pose][shoulder + 2 /* its elbow */].x > (bodies[pose].from + bodies[pose].to) / 2; }
static struct point place_between(enum joint joint, int32_t pose, double part) {
    struct point p = joint_between(joint, pose, part);
    int32_t next = (pose + 1) % POSES;
    double from, to;
    if ((joint != SHOULDER_L && joint != SHOULDER_R) || at_right_end(joint, pose) != at_right_end(joint, next)) return p;
    bool right = at_right_end(joint, pose);
    body_between(pose, part, &from, &to);
    double before = joints[pose][joint].x - (right ? bodies[pose].to : bodies[pose].from), after = joints[next][joint].x - (right ? bodies[next].to : bodies[next].from);
    p.x = (right ? to : from) + before * (1 - part) + after * part;
    return p;
}

/* Something of the part is within a pixel of this place. */
static bool part_is_near(picture parts, enum part part, struct point at) {
    double left = floor(at.x) - LEFT, top = floor(at.y) - TOP;
    if (!(left > -2 && top > -2 && left < WIDTH + 1 && top < HEIGHT + 1)) return false;
    for (int32_t y = (int32_t)top - 1; y <= (int32_t)top + 1; y++)
        for (int32_t x = (int32_t)left - 1; x <= (int32_t)left + 1; x++)
            if (x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT && parts[y][x] == part) return true;
    return false;
}

static picture poses[POSES], parts_of[POSES], bodies_of[POSES];

/* How badly a part of a pose fits when it gets another length. It is worse to make it longer. */
static double stretched(enum part part, int32_t pose, double to) {
    double own = length(minus(joints[pose][parts_table[part].to], joints[pose][parts_table[part].from]));
    return to > own ? 2 * log(to / fmax(own, 1)) : log(own / fmax(to, 1));
}

static void part_lay(enum part part, int32_t pose, double way, picture result) {
    enum { SHORT = 7, WIDEST = 17 /* pixels: no part goes farther from the line between its joints */ };
    int32_t next = (pose + 1) % POSES, which = way < 0.5 ? pose : next;
    struct point a = place_between(parts_table[part].from, pose, way), b = place_between(parts_table[part].to, pose, way);
    if (parts_table[part].from != parts_table[part].to && !((hidden[pose] | hidden[next]) & BIT(part)))
        which = stretched(part, pose, length(minus(b, a))) <= stretched(part, next, length(minus(b, a))) ? pose : next;
    if (hidden[which] & BIT(part)) which = which == pose ? next : pose;
    if (hidden[which] & BIT(part)) return;
    if (pose == B && way < 0.5 && (part == ARM_RIGHT || part == FOREARM_RIGHT)) return;      /* still behind the fist */
    const struct point own_a = joints[which][parts_table[part].from], own_b = joints[which][parts_table[part].to];
    struct point moved = minus(middle(own_a, own_b), middle(a, b));
    double from = 0, to = 0, own_width = bodies[which].to - bodies[which].from;
    bool moves_only = parts_table[part].from == parts_table[part].to || length(minus(own_b, own_a)) < SHORT || length(minus(b, a)) < SHORT;
    struct { double x0, y0, x1, y1; } box = {fmin(a.x, b.x) - WIDEST, fmin(a.y, b.y) - WIDEST, fmax(a.x, b.x) + WIDEST, fmax(a.y, b.y) + WIDEST};
    if (part == BODY) {
        body_between(pose, way, &from, &to);
        box.x0 = from - 4, box.x1 = to + 4, box.y0 = BODY_TOP - WIDEST, box.y1 = PRONGS_END + 4;
    }
    for (int32_t y = (int32_t)fmax(box.y0 - TOP, 0); y < HEIGHT && y < box.y1 - TOP; y++)
        for (int32_t x = (int32_t)fmax(box.x0 - LEFT, 0); x < WIDTH && x < box.x1 - LEFT; x++) {
            struct point p = pixel_middle(x, y);
            if (part != BODY && from_line(p, a, b) > WIDEST) continue;
            struct votes votes = {0};
            for (int32_t i = -1; i < FINE * FINE; i++) {        /* first the middle: most pixels are nowhere near */
                struct point at = i < 0 ? p : plus(inside_pixel(x, y, i), (struct point){LEFT, TOP});
                if (part == BODY) at.x = bodies[which].from + (at.x - from) * own_width / (to - from);
                else at = moves_only ? plus(at, moved) : place_by_line(at, a, b, own_a, own_b);
                if (i < 0 && part != BODY && !part_is_near(parts_of[which], part, at)) break;
                double u = floor(at.x) - LEFT, v = floor(at.y) - TOP;
                if (i < 0 || !(u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT)) continue;
                int32_t column = (int32_t)u, row = (int32_t)v;
                uint8_t color = part == BODY ? bodies_of[which][row][column] : parts_of[which][row][column] == part ? poses[which][row][column] : 0;
                if (color) vote(&votes, color);
            }
            uint8_t color = votes_color(&votes);
            if (color) result[y][x] = color;
        }
}

/* Holes of a pixel or two open where parts have moved apart. */
static void close_holes(picture p) {
    static picture old;
    memcpy(old, p, sizeof old);
    for (int32_t y = 1; y < HEIGHT - 1; y++)
        for (int32_t x = 1; x < WIDTH - 1; x++) {
            if (old[y][x] || !picture_ends_at(old, x, y, -1, 0, 2) || !picture_ends_at(old, x, y, 1, 0, 2)) continue;
            if (!picture_ends_at(old, x, y, 0, -1, 2) || !picture_ends_at(old, x, y, 0, 1, 2)) continue;
            p[y][x] = old[y][x - 1] ? old[y][x - 1] : old[y][x + 1] ? old[y][x + 1] : old[y - 1][x] ? old[y - 1][x] : old[y + 1][x];
        }
}

static void flail_between(int32_t pose, double way, picture result) {
    struct { uint8_t part; double near; } order[PARTS];                /* from the back to the front */
    double angle = POSE_STEP * (pose + way);
    for (int32_t i = 0; i < PARTS; i++) {
        double near = nearness((enum part)i, angle);
        int32_t k = i;
        for (; k && order[k - 1].near > near; k--) order[k] = order[k - 1];
        order[k].part = (uint8_t)i, order[k].near = near;
    }
    memset(result, 0, sizeof(picture));
    for (int32_t i = 0; i < PARTS; i++) part_lay(order[i].part, pose, way, result);
    close_holes(result);
    picture_remove_specks(result);
}

/* ---- the opponent -------------------------------------------------------------------------------------------- */

/* The pictures of the mech lab, all from the same place: turned by 18 degrees each, first seen from the front, and then more and more
   from its left. */
enum { MODELS = 11, VIEWS = 20, VIEW_WIDTH = 160, VIEW_HEIGHT = 110, VIEW_LEFT = 76, AXIS = 155 /* where it turns around */ };
#define VIEW_STEP 18.0
#define SEEN_FROM_ABOVE 0.23                            /* what is nearer by a pixel is so much lower there */
static struct view { uint8_t colors[VIEW_HEIGHT][VIEW_WIDTH]; } views[MODELS][VIEWS];
static int32_t grounds[MODELS];                         /* the rows their feet are on; 0 = there are no pictures */

static void view_read(struct view *view, const uint8_t *data, uint32_t size, int32_t left, int32_t top) {
    enum { COLUMN, PIXELS, ROW, END };
    int32_t x = 0, y = 0;
    for (uint32_t at = 0; at + 2 <= size;) {
        uint32_t code = (uint32_t)(data[at] | data[at + 1] << 8), n = code >> 2;
        at += 2;
        if ((code & 3) == END) break;
        if ((code & 3) == COLUMN) x = (int32_t)n;
        if ((code & 3) == ROW) y = (int32_t)n, x = 0;
        if ((code & 3) != PIXELS) continue;
        for (uint32_t i = 0; i < n && at + i < size; i++) {
            int32_t u = left - VIEW_LEFT + x + (int32_t)i, v = top + y;
            uint8_t color = data[at + i];
            if (u >= 0 && v >= 0 && u < VIEW_WIDTH && v < VIEW_HEIGHT) view->colors[v][u] = color < ROBOT_COLORS ? color : color % SHADES;
        }
        at += n;
    }
}

/* See screen_load and button_load in load.c, and anim_load in anim.c. */
static void views_load(void) {
    enum { HEADER = 9, NUMBER = 4, TEXT = 12, ANIMATIONS = 50, FIRST = 15 /* the robots' */, SPRITE_HEADER = 12 };
    uint32_t size = 0;
    gptr file = file_read(0x80CA4 /* "mechlab.bk" */, &size), button = file + HEADER, end = file + size;
    if (!file) return;
    while (button + TEXT + 2 < end && U8(button + NUMBER) < ANIMATIONS) {
        uint32_t model = U8(button + NUMBER) - (uint32_t)FIRST;
        gptr at = button + TEXT, next = file + U32(button);
        if (model < MODELS) {
            at += 2 + U16(at);
            uint32_t points = U16(at + 8), count = U8(at + 10), i = 0;
            at += 11 + 4 * points;
            at += 2 + U16(at) + 1;
            for (uint32_t extra = U8(at++); extra && at < end; extra--) at += 2 + U16(at) + 1;
            for (; i < count && i < VIEWS && at + SPRITE_HEADER + U16(at) <= end; i++, at += SPRITE_HEADER + U16(at))
                view_read(&views[model][i], mem + at + SPRITE_HEADER, U16(at), I16(at + 2), I16(at + 4));
            for (int32_t y = 0; y < VIEW_HEIGHT && i == VIEWS; y++)
                for (int32_t x = 0; x < VIEW_WIDTH; x++)
                    if (views[model][0].colors[y][x]) grounds[model] = y + 1;
        }
        if (next <= button) break;
        button = next;
    }
    mem_free(file);
}

/* The place in a picture of the robot, `turned` so far, of what is seen at `p` once it has turned `by` a few degrees more. Its arms are
   stretched out to the sides, so they become longer or shorter, and one comes nearer. The rest is about round and stays. */
static struct point place_in_view(struct point p, double turned, double by) {
    const double TRUNK = 9, NARROW = 0.25;
    double was = cosine(turned), is = cosine(turned + by), beyond = fabs(p.x) - TRUNK;
    if (beyond <= 0 || fabs(was) < NARROW || fabs(is) < NARROW / 2) return p;
    double own = beyond * fabs(was / is), side = p.x < 0 ? -1 : 1;
    p.y -= SEEN_FROM_ABOVE * side * (beyond * sine(turned + by) / is - own * sine(turned) / was);
    p.x = side * (TRUNK + own);
    return p;
}

/* The robot `model` when Flail has turned by `angle` and it leans back by `lean`, as a sprite that the game draws with the script's flags
   and at the script's place for this pose. `first` is the player's first colour. */
static void opponent_make(int32_t model, int32_t pose, double angle, double lean, uint8_t first, gptr sprite) {
    enum { SIZE = 240, HALF = SIZE / 2 };
    static uint8_t made[HEIGHT][SIZE];
    static bool near[VIEW_HEIGHT][VIEW_WIDTH];
    const double FAR = 37, MIDDLE = 4, HELD_AT = -46, FEET = 3;         /* pixels from Flail's place */
    const double LARGER = 0.1, LOWER = 5;                               /* when it is nearest, by a tenth and in pixels */
    double turned = 5 * VIEW_STEP - angle, c = cosine(angle), s = sine(angle), upright = cosine(lean), back = -sine(lean), size = 1 - LARGER * s;
    int32_t number = (int32_t)lround(turned / VIEW_STEP);
    double by = turned - number * VIEW_STEP;
    turned = number * VIEW_STEP;
    const struct view *view = &views[model][((number % VIEWS) + VIEWS) % VIEWS];
    /* what is (across, down) from where it is held gets to (xx * across + xy * down, yx * across + yy * down) */
    double xx = (c * c * upright + s * s) * size, xy = back * c * size, yx = -c * back * size, yy = (upright - back * SEEN_FROM_ABOVE * s) * size;
    double area = xx * yy - xy * yx, x0 = MIDDLE + FAR * c, y0 = HELD_AT - LOWER * s;
    bool mirrored = !script_places[pose].turned;
    int32_t from_x = script_places[pose].x, left = SIZE, right = 0, top = HEIGHT, bottom = 0;

    memset(near, 0, sizeof near);
    for (int32_t y = 1; y < VIEW_HEIGHT - 1; y++)
        for (int32_t x = 1; x < VIEW_WIDTH - 1; x++)
            for (int32_t i = 0; view->colors[y][x] && i < 9; i++) near[y - 1 + i / 3][x - 1 + i % 3] = true;
    memset(made, 0, sizeof made);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < SIZE; x++) {
            struct votes votes = {0};
            for (int32_t i = -1; i < FINE * FINE; i++) {
                struct point p = i < 0 ? (struct point){x + 0.5, y + 0.5} : inside_pixel(x, y, i);
                p = (struct point){p.x - HALF, p.y + TOP};      /* in the sprite; then from Flail, and from where it is held */
                p = (struct point){(mirrored ? from_x - p.x : from_x + p.x) - x0, p.y - y0};
                p = (struct point){(p.x * yy - p.y * xy) / area, (p.y * xx - p.x * yx) / area};
                p = place_in_view(p, turned, by);
                int32_t u = (int32_t)floor(p.x + AXIS + 0.5) - VIEW_LEFT, v = (int32_t)floor(p.y + HELD_AT - FEET) + grounds[model];
                bool there = u >= 0 && v >= 0 && u < VIEW_WIDTH && v < VIEW_HEIGHT && near[v][u];
                if (i < 0 && !there) break;                     /* most pixels are nowhere near */
                if (i >= 0 && there && view->colors[v][u]) vote(&votes, view->colors[v][u]);
            }
            uint8_t color = votes_color(&votes);
            if (!color) continue;
            made[y][x] = (uint8_t)(color + first);
            if (x < left) left = x;
            if (x >= right) right = x + 1;
            if (y < top) top = y;
            bottom = y + 1;
        }
    if (right > left) sprite_from_pixels(sprite, &made[top][left], SIZE, left - HALF, top + TOP, right - left, bottom - top);
}

/* ---- when they are shown ------------------------------------------------------------------------------------- */

static gptr sprites[SIDES];             /* SPIN_SPRITES for each player: Flail's own, and then those of the robot as Flail's opponent */
static struct { bool spins /* it is a Flail whose throw is the one known here */, seen; int32_t model; } robots[SIDES];

/* The next letter of a script, with its number of ticks and the tags before it. */
struct shown { const char *tags; int32_t tags_length, letter, length; };
static bool script_next(const char **script, struct shown *s) {
    const char *c = *script;
    s->tags = c;
    while (*c && (*c < 'A' || *c > 'Z')) c++;
    if (!*c) return false;
    s->tags_length = (int32_t)(c - s->tags);
    s->letter = *c++;
    s->length = atoi(c);
    while (*c >= '0' && *c <= '9') c++;
    *script = *c == '-' ? c + 1 : c;
    return true;
}

/* The scripts of Flail and its opponent are the ones that all of this was made for. */
static bool scripts_known(gptr m) {
    enum { HELD = 'C' };
    if (U8(m + 0x0A) <= POSES || !U32(m + MOVE_VICTIM)) return false;
    const char *own = gstr(U32(m + MOVE_SCRIPT)), *opponent = gstr(U32(m + MOVE_VICTIM));
    struct shown s;
    for (int32_t tick = 0; tick < ticks;) {
        if (!script_next(&own, &s)) return false;
        for (int32_t i = 0; i < s.length; i++, tick++)
            if (tick == ticks || s.letter != 'A' + moments[tick].pose) return false;
    }
    for (int32_t tick = 0; tick < ticks;) {
        if (!script_next(&opponent, &s)) return false;
        const char *x = memchr(s.tags, 'x', (size_t)s.tags_length);
        bool turned = memchr(s.tags, 'r', (size_t)s.tags_length);
        for (int32_t i = 0; i < s.length; i++, tick++) {
            if (tick == ticks || s.letter != HELD || turned != script_places[moments[tick].pose].turned) return false;
            if (-(x ? atoi(x + 1) : 0) != script_places[moments[tick].pose].x) return false;
        }
    }
    return true;
}

/* The poses are the pictures that the joints are for. */
static bool poses_known(gptr m) {
    static const int16_t boxes[POSES][4] = {{-56, -57, 106, 64}, {-62, -54, 112, 60}, {-53, -53, 132, 58}, {-33, -56, 114, 62},
                                            {-37, -58, 102, 64}, {-36, -60, 112, 66}, {-47, -61, 98, 66}, {-72, -60, 120, 66}};
    for (uint32_t i = 0; i < POSES; i++) {
        gptr s = m + 0x0C + i * 0x10;
        if (!U32(s + SPRITE_DATA) || I16(s + SPRITE_X) != boxes[i][0] || I16(s + SPRITE_Y) != boxes[i][1] || I16(s + SPRITE_WIDTH) != boxes[i][2] ||
            I16(s + SPRITE_HEIGHT) != boxes[i][3]) return false;
    }
    return true;
}

/* The first of a player's three colours: the second player's robots have others. */
static uint8_t first_color(gptr sprite) {
    static uint8_t colors[200][SCREEN_PITCH];
    int32_t second = 0, all = 0;
    sprite_to_pixels(sprite, 160, 130, colors);
    for (int32_t i = 0; i < 200 * SCREEN_PITCH; i++) {
        uint8_t color = colors[i / SCREEN_PITCH][i % SCREEN_PITCH];
        if (!color || color >= 2 * ROBOT_COLORS) continue;
        all++;
        second += color >= ROBOT_COLORS;
    }
    return second * 2 > all ? ROBOT_COLORS : 0;
}

static void own_pictures_make(gptr m, uint32_t side) {
    static picture between;
    uint8_t first = first_color(m + 0x0C);
    for (uint32_t i = 0; i < POSES; i++) {
        picture_read(m + 0x0C + i * 0x10, poses[i]);
        for (int32_t y = 0; y < HEIGHT; y++)
            for (int32_t x = 0; x < WIDTH; x++)
                if (poses[i][y][x]) poses[i][y][x] = (uint8_t)(poses[i][y][x] - first) % ROBOT_COLORS;
        parts_find(poses[i], (int32_t)i, parts_of[i]);
        body_make(poses[i], parts_of[i], (int32_t)i, bodies_of[i]);
    }
    for (int32_t tick = 0, made = 0; tick < ticks; tick++) {
        if (moments[tick].own != made) continue;
        flail_between(moments[tick].pose, moments[tick].part, between);
        for (int32_t y = 0; y < HEIGHT; y++)
            for (int32_t x = 0; x < WIDTH; x++)
                if (between[y][x]) between[y][x] = (uint8_t)(between[y][x] + first);
        sprite_from_pixels(sprites[side] + (uint32_t)made++ * 0x10, between[0], WIDTH, LEFT, TOP, WIDTH, HEIGHT);
    }
}

/* A robot has just been loaded. Any one can be thrown. */
void spin_prepare(gptr har) {
    enum { HELD = 2 };                                  /* its picture in the script, of STATE_HURT */
    static bool loaded;
    uint32_t side = har_side(har);
    int32_t model = I16(har + HAR_MODEL);
    gptr m = MOVE(har, SPIN), hurt = MOVE(har, STATE_HURT) + 0x0C + HELD * 0x10;
    if (!ticks) moments_make();
    if (!loaded) views_load();
    loaded = true;
    robots[side].seen = false;
    robots[side].spins = model == FLAIL && move_category(m) == CAT_THROW && scripts_known(m);
    if (model < 0 || model >= MODELS || !grounds[model] || !U32(hurt + SPRITE_DATA)) return;
    if (!sprites[side]) {
        sprites[side] = mem_alloc(SPIN_SPRITES * 0x10);
        if (!sprites[side]) return;
        memset(mem + sprites[side], 0, SPIN_SPRITES * 0x10);
        robots[side].model = -1;
    }
    robots[side].seen = true;
    if (robots[side].model == model) return;            /* they are still there */
    robots[side].model = model;
    uint8_t first = first_color(hurt);
    for (int32_t tick = 0, made = 0; tick < ticks; tick++)
        if (moments[tick].opponent == made)
            opponent_make(model, moments[tick].pose, angle_at(tick), lean_at(tick), first, sprites[side] + (uint32_t)(OWN_MOST + made++) * 0x10);
    if (robots[side].spins && poses_known(m)) own_pictures_make(m, side);
}

/* It is Flail in its turn, or its opponent. */
static bool in_time(gptr har) { return I32(har + HAR_TICK) >= 0 && I32(har + HAR_TICK) < ticks; }
static bool turns(gptr har) { return robots[har_side(har)].spins && U8(har + HAR_STATE) == SPIN && in_time(har); }
static bool is_turned(gptr har) {
    gptr thrower = U32(har + HAR_OPPONENT);
    return thrower && turns(thrower) && U8(har + HAR_STATE) == STATE_HURT && in_time(har);
}
bool spin_goes_on(gptr har) { return turns(har) || is_turned(har); }

/* Where in the draw list the opponent belongs: behind Flail or in front of it. 0 = nothing goes round. */
int32_t spin_place(gptr har, int32_t behind, int32_t in_front) {
    if (!is_turned(har)) return 0;
    return sine(angle_at(I32(har + HAR_TICK))) > 0.01 ? behind : in_front;
}

/* What the window shows instead of the pose of the robot's move `m`, which is drawn now; 0 = nothing else. */
gptr spin_picture(gptr har, gptr m) {
    enum { HELD = 2 };
    uint32_t side = har_side(har), number;
    int32_t shown = U16(m + MOVE_FLAGS) & 0x1F;
    if (m != har_move(har) || !robots[side].seen || !spin_goes_on(har)) return 0;
    const struct moment *now = &moments[I32(har + HAR_TICK)];
    if (turns(har)) {
        if (shown != now->pose || now->own == NONE) return 0;
        number = now->own;
    } else {
        if (shown != HELD || now->opponent == NONE) return 0;
        number = OWN_MOST + (uint32_t)now->opponent;
    }
    gptr s = sprites[side] + number * 0x10;
    return U32(s + SPRITE_DATA) ? s : 0;
}

/* All that a player's robot has, by number; 0 = there is none with this number. */
gptr spin_sprite(uint32_t side, uint32_t i) {
    if (i >= SPIN_SPRITES || !robots[side].seen || (i < OWN_MOST && !robots[side].spins)) return 0;
    return sprites[side] + i * 0x10;
}
