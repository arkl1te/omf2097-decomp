/* More pictures for Flail. Not part of the original.
 *
 * Between two poses there is another picture for each tick, up to five, in all moves: when it stands, walks and jumps, in its
 * attacks and when it has won. They are made of its stiff parts (between.c), when a Flail is loaded for the first time. Arms swing around the
 * joint they hang from, and everything else goes straight. Each part is taken from the pose in which it fits better. The chains are cut out
 * first, and what they hid of the robot is filled in from what is around it. Then they are laid down again, link by link, as they are painted in
 * one of the two poses, on the way from one shape to the other. flail_joints.h says where joints and chains are in each picture.
 *
 * While Flail is held by its opponent, or falls and lies on the ground, it hangs there in one pose, and the chains with it. Then the window shows it
 * without them, and others that really move (chains.c), until it has got up again.
 *
 * Each pose comes at the same moment as before, with its sounds and with what it does to the opponent. Only the window shows these
 * pictures (draw_list_pose): the game finds out what touches a robot from its frame, which keeps the original's, so fights, recordings and
 * network games don't change. The spinning throw has its own pictures, with the chain that holds the opponent (spin.c). */
#include <math.h>
#include <stdlib.h>

#include "between.h"
#include "chains.h"
#include "flail.h"
#include "flail_joints.h"
#include "har.h"
#include "particles.h"
#include "spin.h"

enum { FLAIL = 7 /* HAR_MODEL */, SPIN = 20 /* the move with the spinning throw */, SIDES = 2, SPRITES = 25 /* of a move */ };
enum { SHADES = 16, ROBOT_COLORS = 48, BLUE = 0, GRAY = 2 };              /* the three colours of a robot, with 16 shades each */

/* ---- the parts ------------------------------------------------------------------------------------------------ */

/* Two joints more: a wheel and a ball don't turn, so each has a second one right above the first. */
enum { ABOVE_N = NOTED_JOINTS, ABOVE_F, ALL_JOINTS };
enum part {
    BODY, SPINE, AXLE, WHEEL_NEAR, WHEEL_FAR, HOOK_NEAR, HOOK_FAR, ARM_NEAR, FOREARM_NEAR, HAND_NEAR, ARM_FAR, FOREARM_FAR, HAND_FAR, PARTS
};
static const struct shape shapes[PARTS] = {
    [BODY] = {2, {BODY_BACK, BODY_FRONT}, 7}, [SPINE] = {2, {SPINE_TOP, SPINE_END}, 5, PART_BLUE | PART_GRAY},
    [AXLE] = {2, {WHEEL_N, WHEEL_F}, 1.5, PART_GRAY},
    [WHEEL_NEAR] = {2, {WHEEL_N, ABOVE_N}, 11}, [WHEEL_FAR] = {2, {WHEEL_F, ABOVE_F}, 10.5, PART_BLUE | PART_GRAY},
    [HOOK_NEAR] = {2, {HOOK_N, BALL_N}, 3.5, PART_BLUE | PART_GRAY}, [HOOK_FAR] = {2, {HOOK_F, BALL_F}, 3, PART_BLUE | PART_GRAY},
    [ARM_NEAR] = {2, {SHOULDER_N, ELBOW_N}, 4}, [FOREARM_NEAR] = {2, {ELBOW_N, WRIST_N}, 3}, [HAND_NEAR] = {2, {WRIST_N, FINGERS_N}, 6},
    [ARM_FAR] = {2, {SHOULDER_F, ELBOW_F}, 2.5}, [FOREARM_FAR] = {2, {ELBOW_F, WRIST_F}, 2}, [HAND_FAR] = {2, {WRIST_F, FINGERS_F}, 5},
};
/* How near the parts are, from below -1 to above 1, when the _N side is nearer to the viewer. The body is at 0. */
static const float nearness[PARTS] = {
    [BODY] = 0, [SPINE] = -0.03f, [AXLE] = -0.05f, [WHEEL_NEAR] = 0.5f, [WHEEL_FAR] = -0.5f, [HOOK_NEAR] = 0.7f, [HOOK_FAR] = -0.7f,
    [ARM_NEAR] = 0.8f, [FOREARM_NEAR] = 0.9f, [HAND_NEAR] = 1, [ARM_FAR] = -0.8f, [FOREARM_FAR] = -0.9f, [HAND_FAR] = -1,
};
static const uint8_t first_joints[] = {HOOK_N, HOOK_F, SHOULDER_N, SHOULDER_F};         /* what hangs from the body or stands on it */

static bool is_noted(int32_t pose, int32_t joint) { return flail_poses[pose].joints[joint].x != -128; }
static struct point noted(int32_t pose, int32_t joint) { return (struct point){flail_poses[pose].joints[joint].x, flail_poses[pose].joints[joint].y}; }

/* A joint that is hidden in one of the two poses moves along with the body. */
static struct point joint_in(int32_t pose, int32_t other, int32_t joint) {
    if (joint == ABOVE_N || joint == ABOVE_F) return plus(joint_in(pose, other, joint == ABOVE_N ? WHEEL_N : WHEEL_F), (struct point){0, -1});
    if (is_noted(pose, joint) || !is_noted(other, joint)) return noted(pose, joint);
    struct point here = middle(noted(pose, BODY_BACK), noted(pose, BODY_FRONT)), there = middle(noted(other, BODY_BACK), noted(other, BODY_FRONT));
    return plus(noted(other, joint), minus(here, there));
}

static struct point part_way(struct point a, struct point b, double t) { return plus(a, times(minus(b, a), t)); }

static void joints_between(int32_t from, int32_t to, double t, struct point *j) {
    static const uint8_t chain[][2] = {
        {BALL_N, HOOK_N}, {BALL_F, HOOK_F}, {ELBOW_N, SHOULDER_N}, {WRIST_N, ELBOW_N}, {FINGERS_N, WRIST_N}, {ELBOW_F, SHOULDER_F}, {WRIST_F, ELBOW_F}, {FINGERS_F, WRIST_F}};
    struct point a[ALL_JOINTS], b[ALL_JOINTS];
    for (int32_t i = 0; i < ALL_JOINTS; i++) {
        a[i] = joint_in(from, to, i), b[i] = joint_in(to, from, i);
        j[i] = part_way(a[i], b[i], t);
    }
    for (uint32_t i = 0; i < sizeof chain / sizeof *chain; i++) {
        int32_t end = chain[i][0], start = chain[i][1];
        j[end] = swing_part(j[start], minus(a[end], a[start]), minus(b[end], b[start]), t);
    }
}

struct point flail_joint(const struct flail_stand *stand, int32_t joint) {
    struct point j[ALL_JOINTS];
    if (stand->from == stand->to || stand->part <= 0) return noted(stand->from, joint);
    joints_between(stand->from, stand->to, stand->part, j);
    return j[joint];
}

/* ---- cutting out the chains -------------------------------------------------------------------------------------- */

/* The largest picture, chains and all, fits in here. */
enum { CUT_LEFT = -118, CUT_TOP = -120, CUT_WIDTH = 236, CUT_HEIGHT = 192 };
typedef uint8_t whole_picture[CUT_HEIGHT][CUT_WIDTH];

static struct point corner_point(int32_t i) { return (struct point){chain_points[i].x, chain_points[i].y}; }
static struct point cut_middle(int32_t x, int32_t y) { return (struct point){CUT_LEFT + x + 0.5, CUT_TOP + y + 0.5}; }

static double from_way(struct point p, const struct painted_chain *c) {
    double nearest = 1e9;
    for (int32_t i = c->first; i < c->first + c->count; i++) {
        if (chain_points[i].x == BREAK) continue;
        bool goes_on = i + 1 < c->first + c->count && chain_points[i + 1].x != BREAK;
        nearest = fmin(nearest, from_line(p, corner_point(i), corner_point(goes_on ? i + 1 : i)));
    }
    return nearest;
}

/* How far a place is from the arrowhead at the end, 0 inside. */
static double from_head(struct point p, const struct painted_chain *c) {
    double nearest = 1e9;
    bool inside = false;
    for (int32_t i = 0; i < c->corners; i++) {
        struct point a = corner_point(c->first + c->count + i), b = corner_point(c->first + c->count + (i + 1) % c->corners);
        nearest = fmin(nearest, from_line(p, a, b));
        if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) inside = !inside;
    }
    return inside ? 0 : nearest;
}

/* Which pixels are a part of something thin: there is no room for a square of five by five around them. */
static void thin_find(whole_picture p, whole_picture thin) {
    enum { SQUARE = 5 };
    for (int32_t y = 0; y < CUT_HEIGHT; y++)
        for (int32_t x = 0; x < CUT_WIDTH; x++) thin[y][x] = p[y][x] != 0;
    for (int32_t y = 0; y + SQUARE <= CUT_HEIGHT; y++)
        for (int32_t x = 0; x + SQUARE <= CUT_WIDTH; x++) {
            bool full = true;
            for (int32_t i = 0; i < SQUARE * SQUARE && full; i++) full = p[y + i / SQUARE][x + i % SQUARE];
            for (int32_t i = 0; i < SQUARE * SQUARE && full; i++) thin[y + i / SQUARE][x + i % SQUARE] = 0;
        }
}

/* The colour of an arm goes on where a chain has covered it: as it is beside that, along the arm. */
static uint8_t along_arm(whole_picture p, whole_picture cut, struct point at, const struct flail_pose *pose) {
    static const struct { uint8_t from, to; double width; } arms[] = {
        {HOOK_N, BALL_N, 2.4}, {HOOK_F, BALL_F, 2}, {SHOULDER_N, ELBOW_N, 3.4}, {ELBOW_N, WRIST_N, 2.4}, {SHOULDER_F, ELBOW_F, 2}, {ELBOW_F, WRIST_F, 1.8}};
    enum { FARTHEST = 16 };
    for (uint32_t i = 0; i < sizeof arms / sizeof *arms; i++) {
        if (pose->joints[arms[i].from].x == -128) continue;
        struct point a = {pose->joints[arms[i].from].x, pose->joints[arms[i].from].y}, b = {pose->joints[arms[i].to].x, pose->joints[arms[i].to].y};
        double size = length(minus(b, a));
        if (size < 4 || from_line(at, a, b) > arms[i].width) continue;
        struct point way = times(minus(b, a), 1 / size);
        for (int32_t n = 1; n <= FARTHEST; n++)
            for (int32_t to = -1; to <= 1; to += 2) {
                struct point q = plus(at, times(way, n * to));
                double along = dot(minus(q, a), way);
                int32_t x = (int32_t)floor(q.x) - CUT_LEFT, y = (int32_t)floor(q.y) - CUT_TOP;
                if (along < 0 || along > size - 3 || x < 0 || y < 0 || x >= CUT_WIDTH || y >= CUT_HEIGHT || cut[y][x] || !p[y][x]) continue;
                return p[y][x];
            }
    }
    return 0;
}

/* What is behind a chain: something of the robot if that is on most sides, in the colour of the nearer one of two sides. */
static uint8_t behind_it(whole_picture p, whole_picture cut, int32_t x, int32_t y) {
    enum { FAR = 11, MOST_SIDES = 5 };
    static const int8_t ring[8][2] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
    int32_t away[8] = {0}, sides = 0, best = 1000;
    uint8_t seen[8], result = 0;
    for (int32_t k = 0; k < 8; k++)
        for (int32_t n = 1; n <= FAR; n++) {
            int32_t u = x + n * ring[k][0], v = y + n * ring[k][1];
            if (u < 0 || v < 0 || u >= CUT_WIDTH || v >= CUT_HEIGHT) break;
            if (cut[v][u]) continue;
            if (p[v][u]) seen[k] = p[v][u], away[k] = n, sides++;
            break;
        }
    if (sides < MOST_SIDES) return 0;
    for (int32_t k = 0; k < 4; k++) {
        if (!away[k] || !away[k + 4] || away[k] + away[k + 4] >= best) continue;
        best = away[k] + away[k + 4];
        result = away[k] <= away[k + 4] ? seen[k] : seen[k + 4];
    }
    for (int32_t k = 0; k < 8 && !result; k++)
        if (away[k]) result = seen[k];
    return result;
}

/* Take away what isn't connected with the robot. */
static void specks_remove(whole_picture p) {
    enum { SPECK = 14 /* pixels */ };
    bool seen[CUT_HEIGHT][CUT_WIDTH] = {{0}};
    for (int32_t start = 0; start < CUT_WIDTH * CUT_HEIGHT; start++) {
        struct { int16_t x, y; } found[SPECK + 8];
        int32_t count = 0, x0 = start % CUT_WIDTH, y0 = start / CUT_WIDTH;
        if (!p[y0][x0] || seen[y0][x0]) continue;
        found[count].x = (int16_t)x0, found[count++].y = (int16_t)y0;
        for (int32_t i = 0; i < count && count < SPECK; i++)
            for (int32_t k = 0; k < 9 && count < SPECK; k++) {
                int32_t x = found[i].x + k % 3 - 1, y = found[i].y + k / 3 - 1;
                bool known = x < 0 || y < 0 || x >= CUT_WIDTH || y >= CUT_HEIGHT || !p[y][x];
                for (int32_t n = 0; n < count && !known; n++) known = found[n].x == x && found[n].y == y;
                if (!known) found[count].x = (int16_t)x, found[count++].y = (int16_t)y;
            }
        for (int32_t i = 0; i < count; i++) {
            if (count < SPECK) p[found[i].y][found[i].x] = 0;
            seen[found[i].y][found[i].x] = true;
        }
    }
}

/* `chains` gets what is cut out. */
static void chains_cut(whole_picture p, const struct flail_pose *pose, whole_picture chains) {
    enum { DARKEST_GRAY = GRAY * SHADES };
    const double ON_IT = 1.9, NEAR = 4.5, BALL = 3.2, HEAD_EDGE = 1.6, HEAD_NEAR = 3;
    whole_picture thin, cut = {{0}}, whole;
    thin_find(p, thin);
    for (int32_t y = 0; y < CUT_HEIGHT; y++)
        for (int32_t x = 0; x < CUT_WIDTH; x++) {
            uint8_t color = p[y][x];
            struct point at = cut_middle(x, y);
            bool gray = color >= DARKEST_GRAY, on_ball = false;
            if (!color || (color >= SHADES && !gray)) continue;
            for (int32_t i = BALL_N; i <= BALL_F; i += BALL_F - BALL_N)
                on_ball |= pose->joints[i].x != -128 && hypot(at.x - pose->joints[i].x, (at.y - pose->joints[i].y) * 1.15) <= BALL;
            for (int32_t i = 0; i < CHAINS; i++) {
                double way = gray && !on_ball ? from_way(at, &pose->chains[i]) : 1e9, head = from_head(at, &pose->chains[i]);
                if (gray) cut[y][x] |= way < ON_IT || (thin[y][x] && way < NEAR) || head < 1;
                else cut[y][x] |= head < HEAD_EDGE || (thin[y][x] && head < HEAD_NEAR);
            }
        }
    memcpy(whole, p, sizeof whole);
    for (int32_t y = 0; y < CUT_HEIGHT; y++)
        for (int32_t x = 0; x < CUT_WIDTH; x++) {
            chains[y][x] = cut[y][x] ? whole[y][x] : 0;
            if (!cut[y][x]) continue;
            p[y][x] = along_arm(whole, cut, cut_middle(x, y), pose);
            if (!p[y][x]) p[y][x] = behind_it(whole, cut, x, y);
        }
    specks_remove(p);
}

/* ---- the pictures ------------------------------------------------------------------------------------------------ */

/* A finished picture, without the edges around it. The first player's colours. */
struct pixels { uint8_t *colors; int16_t x, y, width, height; };

static void pixels_keep(struct pixels *to, const uint8_t *from, int32_t pitch, int32_t rows, int32_t left, int32_t top) {
    int32_t x0 = pitch, x1 = 0, y0 = rows, y1 = 0;
    for (int32_t i = 0; i < pitch * rows; i++) {
        if (!from[i]) continue;
        int32_t x = i % pitch, y = i / pitch;
        x0 = x < x0 ? x : x0, x1 = x >= x1 ? x + 1 : x1, y0 = y < y0 ? y : y0, y1 = y + 1;
    }
    if (x1 <= x0 || !(to->colors = malloc((size_t)((x1 - x0) * (y1 - y0))))) return;
    to->x = (int16_t)(left + x0), to->y = (int16_t)(top + y0), to->width = (int16_t)(x1 - x0), to->height = (int16_t)(y1 - y0);
    for (int32_t y = y0; y < y1; y++) memcpy(to->colors + (y - y0) * (x1 - x0), from + y * pitch + x0, (size_t)(x1 - x0));
}

/* On the way from a pose to another one with a higher number, `step` of `steps` are done. */
struct way { uint8_t from, to, step, steps; };
enum { MOST_WAYS = FLAIL_SPRITES - FLAIL_POSES, MOST_STEPS = 5 /* pictures between two poses */ };
static struct way ways[MOST_WAYS];
static int32_t way_count;

static whole_picture *originals;                        /* only while they are needed, and then the chains that are cut out of them */
static whole_picture *links;                            /* to which link of a chain each of their pixels belongs: see link_number */
static struct body *bodies;
static uint32_t in_front[FLAIL_POSES], seen[FLAIL_POSES];     /* a bit for each link that is painted over the robot, and that isn't hidden behind something */
static bool loose[FLAIL_POSES];                         /* in this pose they are not painted, but really move, as when it falls */
static struct pixels cuts[FLAIL_POSES], between[MOST_WAYS];
static bool there[FLAIL_POSES];                         /* the file has this picture */
static double reach[PARTS];

/* ---- the painted chains ------------------------------------------------------------------------------------------------ */

/* Where the nodes of a chain are in a pose. Returns how many of them are known: where it goes behind the robot and doesn't come out again, the rest isn't. */
int32_t flail_chain_painted(int32_t pose, int32_t chain, struct point *nodes) {
    enum { MOST = 40 };
    const struct flail_pose *p = &flail_poses[pose];
    const struct painted_chain *c = &p->chains[chain];
    struct point way[MOST], head = {0, 0};
    int32_t count = 0, known = 0, ball = chain == NEAR_CHAIN ? BALL_N : BALL_F;
    double whole = 0, gone = 0;
    if (!c->count && !c->corners) return 0;
    if (p->joints[ball].x != -128) way[count++] = (struct point){p->joints[ball].x, p->joints[ball].y * TALL};
    for (int32_t i = c->first; i < c->first + c->count && count < MOST - 1; i++)
        if (chain_points[i].x != BREAK) way[count++] = (struct point){chain_points[i].x, chain_points[i].y * TALL};
    for (int32_t i = c->first + c->count; i < c->first + c->count + c->corners; i++)
        head = plus(head, (struct point){(double)chain_points[i].x / c->corners, chain_points[i].y * TALL / c->corners});
    if (c->corners && count && length(minus(head, way[count - 1])) > HEAD_LENGTH) way[count++] = head;             /* hidden up to there */
    for (int32_t i = 1; i < count; i++) whole += length(minus(way[i], way[i - 1]));
    if (whole < 1) return 0;
    double step = c->corners || whole > CHAIN_LENGTH ? whole / LINKS : CHAIN_LENGTH / LINKS;
    for (int32_t i = 0, k = 1; i <= LINKS; i++) {
        while (k < count - 1 && gone + length(minus(way[k], way[k - 1])) < i * step) gone += length(minus(way[k], way[k - 1])), k++;
        double part = (i * step - gone) / fmax(length(minus(way[k], way[k - 1])), 1e-6);
        if (part > 1.01 && !c->corners) break;
        nodes[known++] = plus(way[k - 1], times(minus(way[k], way[k - 1]), fmin(part, 1)));
    }
    if (known <= HEAD || !c->corners) return known;
    struct point on = minus(head, nodes[HEAD]);
    if (length(on) < 1) on = minus(nodes[HEAD], nodes[HEAD - 1]);
    nodes[TIP] = plus(nodes[HEAD], times(on, fmin(HEAD_LENGTH, 2 * length(on)) / fmax(length(on), 1e-6)));
    return NODES;
}

/* The link that ends at a node, from 1 on; 0 = none. */
static uint8_t link_number(int32_t chain, int32_t node) { return (uint8_t)(chain * NODES + node); }

/* Find out to which link each pixel of the chains belongs. `body` is the robot without them. */
static void links_find(int32_t pose, whole_picture chains, whole_picture body) {
    const double FAR = 4.5, FAR_FROM_HEAD = 7;          /* what is farther away was cut out with a chain, but isn't one */
    struct point nodes[CHAINS][NODES];
    int32_t known[CHAINS], all[CHAINS * NODES] = {0}, over[CHAINS * NODES] = {0};
    for (int32_t k = 0; k < CHAINS; k++) known[k] = flail_chain_painted(pose, k, nodes[k]);
    for (int32_t y = 0; y < CUT_HEIGHT; y++)
        for (int32_t x = 0; x < CUT_WIDTH; x++) {
            struct point p = cut_middle(x, y);
            bool blue = chains[y][x] < SHADES;
            double nearest = blue ? FAR_FROM_HEAD : FAR;
            uint8_t *link = &links[pose][y][x];
            *link = 0;
            if (!chains[y][x]) continue;
            p.y *= TALL;
            for (int32_t k = 0; k < CHAINS; k++)
                for (int32_t i = blue ? TIP : 1; i < known[k] && (blue || i <= HEAD); i++) {
                    double d = from_line(p, nodes[k][i - 1], nodes[k][i]);
                    if (d < nearest) nearest = d, *link = link_number(k, i);
                }
            all[*link]++;
            over[*link] += body[y][x] != 0;
        }
    const double COVERS = 1.4;                          /* so many pixels for each one of its length */
    for (int32_t k = 0; k < CHAINS; k++)
        for (int32_t i = 1; i < known[k]; i++) {
            uint8_t number = link_number(k, i);
            in_front[pose] |= (uint32_t)(over[number] * 2 > all[number]) << number;
            seen[pose] |= (uint32_t)(all[number] && all[number] >= COVERS * length(minus(nodes[k][i], nodes[k][i - 1]))) << number;
        }
}

static double whole_length(const struct point *nodes, int32_t count) {
    double sum = 0;
    for (int32_t i = 1; i < count; i++) sum += length(minus(nodes[i], nodes[i - 1]));
    return sum;
}

/* From where to take a link: one of the two poses, or if it is hidden in both, another link that lies like it. */
struct source { int32_t pose, node; };
static struct source link_source(int32_t pose, int32_t other, int32_t chain, int32_t node, int32_t in_pose, int32_t in_other) {
    for (int32_t away = 0; away < (node == TIP ? 2 : HEAD); away += 2)
        for (int32_t k = 0; k < 4; k++) {
            int32_t i = node + (k & 1 ? -away : away), from = k & 2 ? other : pose;
            if (i >= 1 && i < (k & 2 ? in_other : in_pose) && (node == TIP) == (i == TIP) && seen[from] >> link_number(chain, i) & 1) return (struct source){from, i};
        }
    return (struct source){pose, node};
}

/* Lay a chain down as it is after the part `t` of the way between two poses, where Flail's joints are at `j`: each link turns from how it lies in one
   to how it lies in the other. `front`: only the links in front of the robot, else those behind it. */
static void chain_lay(int32_t from, int32_t to, double t, int32_t chain, const struct point *j, bool front, whole_picture result) {
    enum { FINE = 4, BESIDE = 6 /* pixels that belong to a link, at most */, RAMPS = ROBOT_COLORS / SHADES };
    const double SHORT = 0.6;
    struct point a[NODES], b[NODES], here[NODES];
    int32_t ball = chain == NEAR_CHAIN ? BALL_N : BALL_F, in_a = flail_chain_painted(from, chain, a), in_b = flail_chain_painted(to, chain, b);
    bool second = t >= 0.5;
    if (!in_a || !in_b) second = !in_a;
    else if (whole_length(second ? b : a, second ? in_b : in_a) < SHORT * whole_length(second ? a : b, second ? in_a : in_b)) second = !second;
    const struct point *own = second ? b : a;
    int32_t pose = second ? to : from, known = second ? in_b : in_a;
    if (!known) return;
    if (!in_a || !in_b || is_noted(from, ball) != is_noted(to, ball)) {     /* the two don't begin at the same place: it only moves along */
        struct point was = middle(noted(pose, BODY_BACK), noted(pose, BODY_FRONT)), is = middle(j[BODY_BACK], j[BODY_FRONT]), by = minus(is, was);
        by.y *= TALL;
        for (int32_t i = 0; i < known; i++) here[i] = plus(own[i], by);
    } else {
        double turn = 0;
        here[0] = is_noted(from, ball) ? (struct point){j[ball].x, j[ball].y * TALL} : part_way(a[0], b[0], t);
        for (int32_t i = 1; i < known; i++) {
            struct point one = minus(own[i], own[i - 1]);
            double angle = atan2(one.y, one.x), size = length(one);
            if (i < in_a && i < in_b) {
                struct point in_from = minus(a[i], a[i - 1]), in_to = minus(b[i], b[i - 1]);
                double by = atan2(cross(in_from, in_to), dot(in_from, in_to));
                turn = i == 1 ? by : by + 2 * M_PI * round((turn - by) / (2 * M_PI));     /* the same way around as the one before */
                angle = atan2(in_from.y, in_from.x) + turn * t, size = length(in_from) + (length(in_to) - length(in_from)) * t;
            } else {
                angle += second ? turn * (t - 1) : turn * t;
            }
            here[i] = plus(here[i - 1], (struct point){size * cos(angle), size * sin(angle)});
        }
    }
    double near = flail_poses[from].near * (1 - t) + flail_poses[to].near * t;
    for (int32_t i = 1; i < known; i++) {
        struct source source = link_source(pose, second ? from : to, chain, i, known, second ? in_a : in_b);
        const struct point *nodes = source.pose == from ? a : b;
        struct point p0 = here[i - 1], p1 = here[i], q0 = nodes[source.node - 1], q1 = nodes[source.node];
        uint8_t number = link_number(chain, source.node), place = link_number(chain, i);
        bool hidden = !(seen[from] >> place & 1) || !(seen[to] >> place & 1);      /* in one of them: then it comes from behind something, or goes there */
        bool over = (in_front[from] | in_front[to]) >> place & 1 || (!hidden && (chain == NEAR_CHAIN ? near > 0.5 : near < -0.5));
        bool moves_only = length(minus(p1, p0)) < 1 || length(minus(q1, q0)) < 1;
        if (over != front) continue;
        int32_t x0 = (int32_t)floor(fmin(p0.x, p1.x)) - BESIDE - CUT_LEFT, x1 = (int32_t)ceil(fmax(p0.x, p1.x)) + BESIDE - CUT_LEFT;
        int32_t y0 = (int32_t)floor(fmin(p0.y, p1.y) / TALL) - BESIDE - CUT_TOP, y1 = (int32_t)ceil(fmax(p0.y, p1.y) / TALL) + BESIDE - CUT_TOP;
        for (int32_t y = y0 < 0 ? 0 : y0; y < y1 && y < CUT_HEIGHT; y++)
            for (int32_t x = x0 < 0 ? 0 : x0; x < x1 && x < CUT_WIDTH; x++) {
                int32_t counts[RAMPS] = {0}, sums[RAMPS] = {0}, covered = 0, best = 0;
                for (int32_t n = 0; n < FINE * FINE; n++) {
                    struct point p = {CUT_LEFT + x + (n % FINE + 0.5) / FINE, (CUT_TOP + y + (n / FINE + 0.5) / FINE) * TALL};
                    p = moves_only ? plus(p, minus(q0, p0)) : place_by_line(p, p0, p1, q0, q1);
                    double u = floor(p.x) - CUT_LEFT, v = floor(p.y / TALL) - CUT_TOP;
                    if (!(u >= 0 && v >= 0 && u < CUT_WIDTH && v < CUT_HEIGHT) || links[source.pose][(int32_t)v][(int32_t)u] != number) continue;
                    uint8_t color = originals[source.pose][(int32_t)v][(int32_t)u];
                    covered++, counts[color / SHADES]++, sums[color / SHADES] += color % SHADES;
                }
                if (covered * 2 < FINE * FINE) continue;
                for (int32_t r = 1; r < RAMPS; r++)
                    if (counts[r] > counts[best]) best = r;
                int32_t color = best * SHADES + (sums[best] + counts[best] / 2) / counts[best];
                result[y][x] = (uint8_t)(color ? color : 1);
            }
    }
}

/* ---- the robot ---------------------------------------------------------------------------------------------------------- */

/* When it jumps, its pictures are far below its place, and so it needs another one to fit. */
static int32_t lift(int32_t pose) {
    enum { LOWEST = PICTURE_TOP + PICTURE_HEIGHT - 2, JUMP = 50 };
    return flail_poses[pose].y + flail_poses[pose].height > LOWEST + JUMP / 5 ? JUMP : 0;
}

static void body_make(int32_t n) {
    struct body *body = &bodies[n];
    uint64_t unseen = 0;
    double own_reach[PARTS] = {0};
    if (!there[n]) return;
    whole_picture chains;
    chains_cut(originals[n], &flail_poses[n], chains);
    links_find(n, chains, originals[n]);
    pixels_keep(&cuts[n], originals[n][0], CUT_WIDTH, CUT_HEIGHT, CUT_LEFT, CUT_TOP);
    for (int32_t y = 0; y < PICTURE_HEIGHT; y++)
        for (int32_t x = 0; x < PICTURE_WIDTH; x++) {
            int32_t u = x + PICTURE_LEFT - CUT_LEFT, v = y + PICTURE_TOP - CUT_TOP + lift(n);
            body->picture[y][x] = u >= 0 && v >= 0 && u < CUT_WIDTH && v < CUT_HEIGHT ? originals[n][v][u] : 0;
        }
    for (int32_t i = 0; i < ALL_JOINTS; i++) body->joints[i] = minus(joint_in(n, n, i), (struct point){0, lift(n)});
    for (int32_t i = 0; i < PARTS; i++)
        if (!is_noted(n, shapes[i].joints[0])) unseen |= 1ull << i;
    body_parts_find(body, shapes, PARTS, unseen, own_reach);
    memcpy(originals[n], chains, sizeof chains);
}

/* How badly a part of a pose fits: the farther away that is, and the more it has to be stretched. */
static double misfit(int32_t pose, enum part part, const struct point *j, double away) {
    const uint8_t *n = shapes[part].joints;
    double own = length(minus(bodies[pose].joints[n[1]], bodies[pose].joints[n[0]])), here = length(minus(j[n[1]], j[n[0]]));
    double stretch = log(fmax(here, 1) / fmax(own, 1));
    return away + (stretch > 0 ? 1.5 * stretch : -0.5 * stretch);
}

static void way_make(int32_t number) {
    pose_picture result;
    const struct way *w = &ways[number];
    double t = (double)w->step / w->steps, near = flail_poses[w->from].near * (1 - t) + flail_poses[w->to].near * t;
    struct { struct piece piece; double near; } order[PARTS];
    struct piece pieces[PARTS];
    struct point j[ALL_JOINTS];
    int32_t count = 0;
    joints_between(w->from, w->to, t, j);
    for (int32_t i = 0; i < ALL_JOINTS; i++) j[i].y -= lift(w->from);
    struct point one = minus(noted(w->from, BODY_FRONT), noted(w->from, BODY_BACK)), two_way = minus(noted(w->to, BODY_FRONT), noted(w->to, BODY_BACK));
    if (dot(one, two_way) < 0) {                        /* it is seen from its end, and turns around there: the narrower one only moves */
        struct point here = middle(j[BODY_BACK], j[BODY_FRONT]), half = times(length(one) < length(two_way) ? one : two_way, 0.5);
        j[BODY_BACK] = minus(here, half), j[BODY_FRONT] = plus(here, half);
    }
    for (int32_t i = 0; i < PARTS; i++) {
        bool in_from = is_noted(w->from, shapes[i].joints[0]), in_to = is_noted(w->to, shapes[i].joints[0]);
        if ((!in_from && t < 0.5) || (!in_to && t >= 0.5) || (!in_from && !in_to)) continue;            /* it comes out, or goes behind something */
        bool second = !in_from || (in_to && misfit(w->to, i, j, 1 - t) < misfit(w->from, i, j, t));
        if (i == BODY && dot(one, two_way) < 0) second = length(two_way) <= length(one);
        struct piece piece = {(uint8_t)i, (int8_t)(second ? 1 : 0), (int8_t)(in_from && in_to ? !second : NOWHERE)};
        double at = nearness[i] * near + (nearness[i] > 0.6 || nearness[i] < -0.6 ? 0.05 : 0);
        int32_t k = count++;
        for (; k && order[k - 1].near > at; k--) order[k] = order[k - 1];
        order[k].piece = piece, order[k].near = at;
    }
    for (int32_t i = 0; i < count; i++) pieces[i] = order[i].piece;
    struct body *two = malloc(2 * sizeof *two);   /* picture_between takes small numbers only */
    if (!two) return;
    memcpy(&two[0], &bodies[w->from], sizeof *two);
    memcpy(&two[1], &bodies[w->to], sizeof *two);
    picture_between(shapes, pieces, count, two, j, reach, result);
    free(two);
    if (loose[w->from] && loose[w->to]) {
        pixels_keep(&between[number], result[0], PICTURE_WIDTH, PICTURE_HEIGHT, PICTURE_LEFT, PICTURE_TOP + lift(w->from));
        return;
    }
    whole_picture all = {{0}};
    for (int32_t i = 0; i < ALL_JOINTS; i++) j[i].y += lift(w->from);
    for (int32_t front = 0; front < 2; front++) {
        for (int32_t k = CHAINS - 1; k >= 0; k--) chain_lay(w->from, w->to, t, k, j, front, all);
        for (int32_t i = 0; i < PICTURE_WIDTH * PICTURE_HEIGHT && !front; i++) {
            int32_t x = i % PICTURE_WIDTH + PICTURE_LEFT - CUT_LEFT, y = i / PICTURE_WIDTH + PICTURE_TOP + lift(w->from) - CUT_TOP;
            if (result[i / PICTURE_WIDTH][i % PICTURE_WIDTH] && y < CUT_HEIGHT) all[y][x] = result[i / PICTURE_WIDTH][i % PICTURE_WIDTH];
        }
    }
    pixels_keep(&between[number], all[0], CUT_WIDTH, CUT_HEIGHT, CUT_LEFT, CUT_TOP);
}

/* ---- the scripts --------------------------------------------------------------------------------------------------- */

static bool goes_round(uint32_t move) { return move == STATE_STUNNED || move == STATE_WALK || move == STATE_STAND; }

/* Where a script is at a tick: the letter's number, the next one's, and how far it has got. */
struct script_place { int32_t letter, next, tick, length; };
static bool script_find(const char *script, int32_t tick, bool round, struct script_place *place) {
    int32_t first = -1;
    for (const char *c = script; *c;) {
        if (*c < 'A' || *c > 'Z') {
            c++;
            continue;
        }
        int32_t letter = *c++ - 'A', ticks = atoi(c);
        if (first < 0) first = letter;
        while (*c >= '0' && *c <= '9') c++;
        if (tick >= ticks) {
            tick -= ticks;
            continue;
        }
        *place = (struct script_place){letter, letter, tick, ticks};
        while (*c && (*c < 'A' || *c > 'Z')) c++;
        if (*c) place->next = *c - 'A';
        else if (round) place->next = first;
        return true;
    }
    return false;
}

/* So many of the ticks of a pose are used for the way to the next one: the last ones, up to MOST_STEPS. */
static int32_t steps_of(const struct script_place *p) { return p->length - 1 < MOST_STEPS ? p->length - 1 : MOST_STEPS; }

/* The way with the lower number first, and in small numbers. */
static struct way way_of(int32_t from, int32_t to, int32_t step, int32_t steps) {
    for (int32_t n = 2; n <= steps; n++)
        while (step % n == 0 && steps % n == 0) step /= n, steps /= n;
    if (from > to) return (struct way){(uint8_t)to, (uint8_t)from, (uint8_t)(steps - step), (uint8_t)steps};
    return (struct way){(uint8_t)from, (uint8_t)to, (uint8_t)step, (uint8_t)steps};
}
static int32_t way_find(struct way w) {
    for (int32_t i = 0; i < way_count; i++)
        if (!memcmp(&ways[i], &w, sizeof w)) return i;
    return -1;
}
static void way_add(int32_t from, int32_t to, int32_t step, int32_t steps) {
    struct way w = way_of(from, to, step, steps);
    if (from != to && way_count < MOST_WAYS && lift(from) == lift(to) && way_find(w) < 0) ways[way_count++] = w;
}

/* ---- when they are shown ------------------------------------------------------------------------------------------- */

enum { UNKNOWN = -1 };
static gptr sprites[SIDES];             /* for each player, whose robots have colours of their own: first the poses, then the ways */
static struct {
    bool known;
    int16_t numbers[MOVES][SPRITES];    /* of the pictures of its moves */
} robots[SIDES];
static struct {
    bool there;                         /* the window shows one of these pictures */
    bool hangs;                         /* its chains move by themselves, */
    struct flail_stand now, next;       /* and this is where they hang */
    double pull;
    int32_t later;                      /* the picture for the second half of the frame; UNKNOWN = the same */
} shown[SIDES];

/* When it whirls around with its chains, it turns by half of a quarter with every pose, and each is there for a tick or two. So these moves also
   have a picture for the time in which the window waits for the next frame. */
static bool whirls(uint32_t move) { return move == 31 || move == 39; }

static gptr move_sprite(gptr m, uint32_t i) { return m + 0x0C + i * 0x10; }
static const char *extra_script(gptr m, uint32_t i) {
    enum { EXTRA = 0x1A0 };                             /* see ANIM_EXTRA in anim.c */
    gptr s = U32(m + EXTRA + 4 * i);
    return s ? gstr(s) : "";
}

static int32_t number_of(gptr sprite) {
    if (!U32(sprite + SPRITE_DATA)) return UNKNOWN;
    for (int32_t i = 0; i < FLAIL_POSES; i++) {
        const struct flail_pose *p = &flail_poses[i];
        if (I16(sprite + SPRITE_X) == p->x && I16(sprite + SPRITE_Y) == p->y && I16(sprite + SPRITE_WIDTH) == p->width && I16(sprite + SPRITE_HEIGHT) == p->height &&
            U16(sprite + SPRITE_SIZE) == p->size) return i;
    }
    return UNKNOWN;
}

/* The pixels of a sprite, see draw_runs in sprite.c. The second player's colours become the first one's. */
static void original_read(gptr sprite, whole_picture p) {
    enum { COLUMN, PIXELS, ROW, END };
    gptr data = U32(sprite + SPRITE_DATA);
    int32_t x = 0, y = 0;
    for (uint32_t at = 0; at + 2 <= U16(sprite + SPRITE_SIZE);) {
        uint32_t code = U16(data + at) & 3, n = U16(data + at) >> 2;
        at += 2;
        if (code == END) break;
        if (code == COLUMN) x = (int32_t)n;
        if (code == ROW) y = (int32_t)n, x = 0;
        if (code != PIXELS) continue;
        for (uint32_t i = 0; i < n; i++) {
            int32_t u = I16(sprite + SPRITE_X) - CUT_LEFT + x + (int32_t)i, v = I16(sprite + SPRITE_Y) - CUT_TOP + y;
            if (u >= 0 && v >= 0 && u < CUT_WIDTH && v < CUT_HEIGHT) p[v][u] = U8(data + at + i) % ROBOT_COLORS;
        }
        at += n;
    }
}

/* Between all poses that follow each other in a script, and those that make it stand up after its last blow (see victory.c). */
static void ways_find(gptr har, uint32_t side) {
    enum { SCRIPTS = 11, LAST_POSE = 'L' - 'A', LAST_MOVE = 37 };
    for (uint32_t move = 1; move < MOVES; move++) {
        gptr m = MOVE(har, move);
        if (move == STATE_HURT || !U32(m + MOVE_SCRIPT)) continue;
        for (uint32_t i = 0; i < SCRIPTS; i++) {
            const char *script = i ? extra_script(m, i - 1) : gstr(U32(m + MOVE_SCRIPT));
            struct script_place p;
            for (int32_t tick = 0; script_find(script, tick, goes_round(move), &p); tick += p.length) {
                if (p.letter >= SPRITES || p.next >= SPRITES) continue;
                int32_t from = robots[side].numbers[move][p.letter], to = robots[side].numbers[move][p.next], steps = steps_of(&p);
                for (int32_t k = 1; k <= steps && from >= 0 && to >= 0; k++) way_add(from, to, k, steps + 1);
                for (int32_t k = 1; k <= 2 * steps + 1 && from >= 0 && to >= 0 && whirls(move) && steps < 2; k += 2) way_add(from, to, k, 2 * (steps + 1));
            }
        }
    }
    int32_t last = robots[side].numbers[LAST_MOVE][LAST_POSE], won = robots[side].numbers[STATE_WON][0];
    if (last >= 0 && won >= 0) way_add(last, won, 1, 2);
}

/* All that is only done once, for the first Flail. */
static bool pictures_make(gptr har, uint32_t side) {
    static bool done;
    if (done) return way_count;
    done = true;
    originals = calloc(FLAIL_POSES, sizeof *originals);
    links = calloc(FLAIL_POSES, sizeof *links);
    bodies = calloc(FLAIL_POSES, sizeof *bodies);
    if (originals && links && bodies) {
        for (uint32_t move = 1; move < MOVES; move++)
            for (uint32_t i = 0; i < SPRITES; i++) {
                int32_t n = robots[side].numbers[move][i];
                if (n >= 0 && (move == STATE_HURT || move == STATE_GET_UP || move == STATE_LOST)) loose[n] = true;
                if (n < 0 || there[n]) continue;
                original_read(move_sprite(MOVE(har, move), i), originals[n]);
                there[n] = true;
            }
        for (int32_t i = 0; i < PARTS; i++) reach[i] = shapes[i].width + (i == BODY ? 9 : 4);
        ways_find(har, side);
        make_all(body_make, FLAIL_POSES);
        make_all(way_make, way_count);
    }
    free(originals), free(links), free(bodies);
    originals = links = 0, bodies = 0;
    return way_count;
}

static void sprite_give(gptr sprite, const struct pixels *p, uint8_t first_color) {
    static uint8_t colors[CUT_WIDTH * CUT_HEIGHT];
    if (!p->colors) return;
    for (int32_t i = 0; i < p->width * p->height; i++) colors[i] = p->colors[i] ? (uint8_t)(p->colors[i] + first_color) : 0;
    sprite_from_pixels(sprite, colors, p->width, p->x, p->y, p->width, p->height);
}

/* A robot has just been loaded. */
void flail_prepare(gptr har) {
    uint32_t side = har_side(har);
    robots[side].known = shown[side].there = shown[side].hangs = false;
    shown[side].later = UNKNOWN;
    if (I16(har + HAR_MODEL) != FLAIL || !FIXED || !particles_smooth()) return;
    memset(robots[side].numbers, 0xFF, sizeof robots[side].numbers);
    int32_t all = 0;
    for (uint32_t move = 1; move < MOVES; move++)
        for (uint32_t i = 0; i < U8(MOVE(har, move) + 0x0A) && i < SPRITES; i++) {
            int32_t n = move == SPIN ? UNKNOWN : number_of(move_sprite(MOVE(har, move), i));
            robots[side].numbers[move][i] = (int16_t)n;
            all += n >= 0;
        }
    if (all < FLAIL_POSES || !pictures_make(har, side)) return;        /* another file */
    if (!sprites[side]) {
        sprites[side] = mem_alloc(FLAIL_SPRITES * 0x10);
        if (!sprites[side]) return;
        memset(mem + sprites[side], 0, FLAIL_SPRITES * 0x10);
        for (int32_t i = 0; i < FLAIL_POSES + way_count; i++)
            if (i >= FLAIL_POSES || loose[i]) sprite_give(sprites[side] + (uint32_t)i * 0x10, i < FLAIL_POSES ? &cuts[i] : &between[i - FLAIL_POSES], side ? ROBOT_COLORS : 0);
    }
    robots[side].known = true;
}

static gptr sprite_at(uint32_t side, int32_t i) {
    gptr s = sprites[side] + (uint32_t)i * 0x10;
    return U32(s + SPRITE_DATA) ? s : 0;
}

/* A jump shows how fast the robot rises or falls: see draw_jumping in animate.c. */
static double jump_tick(gptr har) {
    bool super = U8(har + HAR_JUMP_FLAGS + 1) & 1;
    double speed = I32(har + HAR_SPEED_Y) / 256.0;
    return ((super ? speed : -speed) + 20) * 10;
}

/* How it stands at a tick of a move, 0 or more frames from now. Returns the number of the picture, or UNKNOWN. */
static int32_t stand_at(gptr har, gptr m, uint32_t move, int32_t tick, struct flail_stand *stand) {
    uint32_t side = har_side(har);
    struct script_place p;
    if (!U32(m + MOVE_SCRIPT) || !script_find(gstr(U32(m + MOVE_SCRIPT)), tick, goes_round(move), &p) || p.letter >= SPRITES || p.next >= SPRITES) return UNKNOWN;
    int32_t from = robots[side].numbers[move][p.letter], to = robots[side].numbers[move][p.next];
    if (from < 0) return UNKNOWN;
    *stand = (struct flail_stand){(int16_t)from, (int16_t)from, 0};
    int32_t steps = steps_of(&p), step = p.tick - (p.length - 1 - steps);
    if (to < 0 || step <= 0) return from;
    int32_t way = way_find(way_of(from, to, step, steps + 1));
    if (way < 0 || !between[way].colors) return from;
    *stand = (struct flail_stand){(int16_t)from, (int16_t)to, (double)step / (steps + 1)};
    return FLAIL_POSES + way;
}

/* The same for the second half of the frame. */
static int32_t stand_later(uint32_t side, const struct flail_stand *now, const struct flail_stand *next) {
    double part = now->from == next->from && next->from != next->to ? (now->part + next->part) / 2 : now->from != now->to ? (now->part + 1) / 2 : 0.5;
    int32_t from = now->from, to = now->to != from ? now->to : next->from != from ? next->from : next->to, steps = (int32_t)lround(1 / fmin(part, 1 - part));
    if (from == to || (now->to != from && next->from != now->to && next->from != from)) return UNKNOWN;
    int32_t way = way_find(way_of(from, to, (int32_t)lround(part * steps), steps));
    return way < 0 || !sprite_at(side, FLAIL_POSES + way) ? UNKNOWN : FLAIL_POSES + way;
}

/* Whether its chains move by themselves now, and how strongly they are drawn towards where they are painted. They begin to when its opponent holds it or
   when it falls, and go on until it has got up. A light hit doesn't do that: it only shows the first pictures of STATE_HURT. */
static bool hangs_loose(gptr har, uint32_t move, uint32_t letter, bool held, double *pull) {
    enum { FALLS_FROM = 'J' - 'A' /* the pictures of STATE_HURT from this one on show it falling and lying */ };
    const double STAGGERS = 0.35;                       /* it has landed on its wheel */
    uint32_t side = har_side(har), category = move_category(har_move(U32(har + HAR_OPPONENT)));
    bool holds = U8(U32(har + HAR_OPPONENT) + HAR_FLAGS) & HAR_THROWING ||          /* see shadow_offset in animate.c */
                 (U8(har + HAR_BONUS) & 6 && (category == CAT_SCRAP || category == CAT_DESTRUCTION || category == CAT_SPECIAL || category == CAT_THROW));
    *pull = 0;
    if (held) return true;
    if (move == STATE_HURT) {
        if (holds || letter >= FALLS_FROM) return true;
        *pull = STAGGERS;
        return shown[side].hangs;
    }
    if (move == STATE_GET_UP) *pull = fmin(1, (I32(har + HAR_TICK) + 1.0) / I16(MOVE(har, move) + MOVE_TICKS));
    return (move == STATE_GET_UP || move == STATE_LOST) && shown[side].hangs;
}

/* What the window shows instead of the pose of the robot's move `m`, which is drawn now, which can be that pose itself; 0 = nothing else. `victory` is what
   victory.c has for it, and `held`: it is turned with the hands of a thrower (poses.c). */
gptr flail_picture(gptr har, gptr m, gptr victory, bool held) {
    enum { LAST_POSE = 'L' - 'A', LAST_MOVE = 37 };
    uint32_t side = har_side(har), move = (m - MOVE(har, 0)) / 0x230, letter = U16(m + MOVE_FLAGS) & 0x1F;
    int32_t pose = robots[side].known && move < MOVES && letter < SPRITES ? robots[side].numbers[move][letter] : UNKNOWN, number = UNKNOWN;
    shown[side].later = UNKNOWN;
    shown[side].there = false;
    if (pose < 0 || spin_goes_on(har)) {
        shown[side].hangs = false;
        return 0;
    }
    struct flail_stand now = {(int16_t)pose, (int16_t)pose, 0}, next = now;
    shown[side].there = true;
    shown[side].hangs = hangs_loose(har, move, letter, held, &shown[side].pull);
    if (victory) {
        int32_t way = way_find(way_of(robots[side].numbers[LAST_MOVE][LAST_POSE], robots[side].numbers[STATE_WON][0], 1, 2));
        gptr s = way < 0 ? 0 : sprite_at(side, FLAIL_POSES + way);
        return s ? s : victory;
    }
    if (move == STATE_JUMP) {
        number = stand_at(har, m, move, (int32_t)jump_tick(har), &now);
    } else if (move != STATE_HURT) {
        bool other = move == U8(har + HAR_SHOWN_MOVE) && move;
        int32_t tick = other ? I16(har + HAR_SHOWN_TICK) : I32(har + HAR_TICK);
        number = stand_at(har, m, move, tick, &now);
        if (stand_at(har, m, move, tick + 1, &next) == UNKNOWN) next = now;
    }
    /* the script isn't where its ticks say, or this isn't a script of its own, or it gets up and has painted chains */
    if (number == UNKNOWN || now.from != pose || (loose[pose] && !shown[side].hangs)) {
        now = next = (struct flail_stand){(int16_t)pose, (int16_t)pose, 0};
        number = pose;
    }
    shown[side].now = now, shown[side].next = next;
    if (whirls(move)) shown[side].later = stand_later(side, &now, &next);
    gptr s = number == pose && !shown[side].hangs ? move_sprite(m, letter) : sprite_at(side, number);
    if (!s) shown[side].hangs = false;
    return s;
}

/* It is shown in another way, with its painted chains. */
void flail_hidden(uint32_t side) { shown[side].there = shown[side].hangs = false, shown[side].later = UNKNOWN; }

/* Whether the window shows a Flail that isn't the game's own. */
bool flail_there(void) { return shown[0].there || shown[1].there; }

bool flail_shown(uint32_t side, struct flail_stand *now, struct flail_stand *next, double *pull) {
    *now = shown[side].now, *next = shown[side].next, *pull = shown[side].pull;
    return shown[side].hangs;
}

/* What the window shows from the middle of the frame on; 0 = the same as before. */
gptr flail_later(uint32_t side) { return shown[side].later != UNKNOWN ? sprite_at(side, shown[side].later) : 0; }

/* The picture without chains of one of a robot's own sprites, or that sprite if it is no Flail. */
gptr flail_without_chains(gptr har, uint32_t move, uint32_t i) {
    uint32_t side = har_side(har);
    int32_t n = robots[side].known && i < SPRITES ? robots[side].numbers[move][i] : UNKNOWN;
    gptr s = n < 0 ? 0 : sprite_at(side, n);
    return s ? s : move_sprite(MOVE(har, move), i);
}

/* All that a player's Flail has, by number; 0 = there is none with this number. */
gptr flail_sprite(uint32_t side, uint32_t i) {
    if (!robots[side].known || i >= (uint32_t)(FLAIL_POSES + way_count)) return 0;
    return sprites[side] + i * 0x10;
}
