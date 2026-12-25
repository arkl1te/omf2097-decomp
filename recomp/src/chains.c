/* Flail's chains. Not part of the original.
 *
 * They are painted into its pictures, and most of the time they are shown like that. But while Flail is held by its opponent, or falls, it is in a
 * single pose, and so the chains would stand still in the air. Then flail.c cuts them out, and here others hang from the balls at the ends of
 * its two hooks as real ones would. They have weight and keep their speed, so they swing after the hooks, whirl on when Flail is thrown, fall to the
 * ground, slide a little and stay there. They begin as they are painted, and while Flail gets up they are drawn back to that.
 *
 * It all happens in space: x to the right, y down and z towards the viewer, who looks down a little, so that what is nearer is lower on the
 * screen. y is stretched as a pixel is higher than it is wide. A chain that is painted shorter than it is points towards the viewer or away.
 *
 * Only the window shows them, and the fight itself never sees any of this. They move with the frames of the fight, so they slow down and
 * stand still with it, and in between the window shows them on their way from one frame to the next. */
#include <math.h>
#include <stdlib.h>

#include "chains.h"
#include "flail.h"
#include "flail_joints.h"
#include "har.h"
#include "particles.h"
#include "poses.h"
#include "shared.h"

/* What is nearer by a pixel is so much lower on the screen. */
#define SEEN_FROM_ABOVE 0.28

/* How they move. Lengths are in pixels, times in frames. */
#define GRAVITY 0.75
#define AIR 0.985                       /* it keeps so much of its speed in a frame, */
#define SLIDES 0.55                     /* and on the ground */
#define BOUNCES 0.15
#define HEAVY 4.0                       /* the arrowhead weighs so much more than a link */
#define FASTEST 24.0
#define BESIDE 9.0                      /* the hooks are so far in front of the middle of the robot, or behind it */
#define GROUND 193.0                    /* the row of the ground below the middle of the robot */
enum { STEPS = 4 /* in a frame */, ROUNDS = 14 /* to pull the links together */ };

enum { SIDES = 2, WIDTH = SCREEN_PITCH, HEIGHT = 200 };
enum { MIRROR = 0x001, FLIP = 0x004, SHADOW = 0x010, REMAP = 0x0E0 };              /* as in sprite.c */
enum { SHADES = 16, ROBOT_COLORS = 48 };

struct place { double x, y, z; };
static struct place add(struct place a, struct place b) { return (struct place){a.x + b.x, a.y + b.y, a.z + b.z}; }
static struct place sub(struct place a, struct place b) { return (struct place){a.x - b.x, a.y - b.y, a.z - b.z}; }
static struct place mul(struct place a, double n) { return (struct place){a.x * n, a.y * n, a.z * n}; }
static double size_of(struct place a) { return sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

static struct chain {
    struct place now[NODES], old[NODES];                /* in the frame, and a step before */
    struct place shown_from[NODES], shown_to[NODES];    /* from the ball: the window goes from one to the other until the next frame comes */
} chains[SIDES][CHAINS];

/* How a player's Flail is drawn. */
struct robot {
    bool there, frozen;
    int32_t x, y;
    uint32_t flags;
    double pull;                        /* they are drawn towards where they are painted: by this part of the way in a frame */
    struct flail_stand stand, next;
    struct place balls[CHAINS];
    struct point back, front;           /* the ends of its body, in the frame */
};
static struct robot drawn[SIDES], shown[SIDES];

void chains_clear(void) {
    memset(drawn, 0, sizeof drawn);
    memset(shown, 0, sizeof shown);
}

/* ---- the robot ---------------------------------------------------------------------------------------------------- */

static struct place ball_of(uint32_t side, const struct robot *r, int32_t chain);
static struct point in_frame(const struct robot *r, struct point p);

/* A robot is drawn at (x, y) now. */
void chains_robot(gptr har, int32_t x, int32_t y, uint32_t flags) {
    uint32_t side = har_side(har);
    struct robot *r = &drawn[side];
    r->there = flail_shown(side, &r->stand, &r->next, &r->pull) && !(flags & (SHADOW | REMAP));
    r->x = x, r->y = y, r->flags = flags;
    r->frozen = U32(har + HAR_FROZEN);
    if (!r->there) return;
    for (int32_t k = 0; k < CHAINS; k++) r->balls[k] = ball_of(side, r, k);
    r->back = in_frame(r, flail_joint(&r->stand, BODY_BACK));
    r->front = in_frame(r, flail_joint(&r->stand, BODY_FRONT));
}

/* From a place in the robot's picture to one in the frame. */
static struct point in_frame(const struct robot *r, struct point p) {
    return (struct point){r->flags & MIRROR ? r->x + 1 - p.x : r->x + p.x, r->flags & FLIP ? r->y + 1 - p.y : r->y + p.y};
}
/* The robot's sides are where they are when it stands, and change places as it turns around. */
static double near_of(const struct flail_stand *s) { return flail_poses[s->from].near * (1 - s->part) + flail_poses[s->to].near * s->part; }
static double depth_of(const struct flail_stand *stand, int32_t chain) { return (chain == NEAR_CHAIN ? BESIDE : -BESIDE) * near_of(stand); }

/* From a place on the screen, so near, into space. */
static struct place into_space(struct point p, double z) { return (struct place){p.x, p.y * TALL - z * SEEN_FROM_ABOVE, z}; }
static struct point on_screen(struct place p) { return (struct point){p.x, (p.y + p.z * SEEN_FROM_ABOVE) / TALL}; }

static struct place ball_of(uint32_t side, const struct robot *r, int32_t chain) {
    struct point p = flail_joint(&r->stand, chain == NEAR_CHAIN ? BALL_N : BALL_F);
    if (p.x <= -128) p = flail_joint(&r->stand, BODY_FRONT);                /* hidden: about there */
    return into_space(in_frame(r, poses_held_place(side, p)), depth_of(&r->stand, chain));
}

/* ---- where they are painted ---------------------------------------------------------------------------------------------- */

static double link_length(int32_t i) { return i == TIP ? HEAD_LENGTH : CHAIN_LENGTH / LINKS; }     /* between a node and the one before */

/* Where the nodes are in a pose, in the robot's picture and with z, from the ball on. One that is painted shorter than it is comes nearer or goes
   farther away, and then back. Returns how many of them are known. */
static int32_t painted(int32_t pose, int32_t chain, struct place *nodes) {
    struct point at[NODES];
    int32_t known = flail_chain_painted(pose, chain, at);
    double z = 0, side = chain == NEAR_CHAIN ? 1 : -1;
    for (int32_t i = 0; i < known; i++) {
        double across = i ? length(minus(at[i], at[i - 1])) : 0;
        if (i && i <= HEAD) z += sqrt(fmax(0, link_length(i) * link_length(i) - across * across)) * (i <= LINKS / 2 ? side : -side);
        nodes[i] = (struct place){at[i].x - at[0].x, at[i].y - at[0].y, z};
    }
    return known;
}

/* The same on the way from one pose to another. The nodes are in space, from the ball. */
static int32_t painted_on_way(const struct robot *r, const struct flail_stand *stand, int32_t chain, struct place *nodes) {
    struct place other[NODES];
    int32_t known = painted(stand->from, chain, nodes), second = stand->to == stand->from ? known : painted(stand->to, chain, other);
    if (stand->to != stand->from && known && second) {
        if (second < known) known = second;
        for (int32_t i = 0; i < known; i++) nodes[i] = add(mul(nodes[i], 1 - stand->part), mul(other[i], stand->part));
    } else if (second > known) {
        memcpy(nodes, other, sizeof other);
        known = second;
    }
    for (int32_t i = 0; i < known; i++) {
        if (r->flags & MIRROR) nodes[i].x = -nodes[i].x;
        if (r->flags & FLIP) nodes[i].y = -nodes[i].y;
        nodes[i].y -= nodes[i].z * SEEN_FROM_ABOVE;
    }
    return known;
}

/* ---- how they move ---------------------------------------------------------------------------------------------------------- */

static double lightness(int32_t i) { return i == 0 ? 0 : i >= HEAD ? 1 / HEAVY : 1; }

/* Hang it on: as it is painted, or straight down. */
static void chain_begin(uint32_t side, const struct robot *r, int32_t chain) {
    struct chain *c = &chains[side][chain];
    struct place ball = r->balls[chain], nodes[NODES];
    int32_t known = painted_on_way(r, &r->stand, chain, nodes);
    for (int32_t i = 0; i < NODES; i++) {
        c->now[i] = i < known ? add(ball, nodes[i]) : add(c->now[i - 1], (struct place){0, link_length(i), 0});
        c->old[i] = c->now[i];
        c->shown_from[i] = c->shown_to[i] = sub(c->now[i], ball);
    }
}

static void links_pull(struct chain *c) {
    for (int32_t round = 0; round < ROUNDS; round++)
        for (int32_t k = 1; k < NODES; k++) {
            int32_t i = round & 1 ? NODES - k : k;
            struct place way = sub(c->now[i], c->now[i - 1]);
            double size = fmax(size_of(way), 1e-6), a = lightness(i - 1), b = lightness(i);
            way = mul(way, (size - link_length(i)) / size / (a + b));
            c->now[i - 1] = add(c->now[i - 1], mul(way, a));
            c->now[i] = sub(c->now[i], mul(way, b));
        }
    /* stiff enough not to fold up: every second node stays a little away */
    for (int32_t i = 2; i < NODES; i++) {
        struct place way = sub(c->now[i], c->now[i - 2]);
        double size = fmax(size_of(way), 1e-6), least = 0.62 * (link_length(i) + link_length(i - 1)), a = lightness(i - 2), b = lightness(i);
        if (size >= least) continue;
        way = mul(way, 0.5 * (size - least) / size / (a + b));
        c->now[i - 2] = add(c->now[i - 2], mul(way, a));
        c->now[i] = sub(c->now[i], mul(way, b));
    }
}

/* The ground, the robot, which they lie in front of or behind, and the walls. Where a hook is beyond the edge of the screen, its chain comes back
   from there. They stay about as deep in the room as the robot. */
static void chain_collide(struct chain *c, struct point back, struct point front, double beside) {
    const double BODY = 9, THICK = 6, WALL = 3, OFF_WALL = 0.4, DEEP = 22, STILL = 0.12, THIN = 1.2, HEAD_HIGH = 2.5;
    for (int32_t i = 1; i < NODES; i++) {
        struct place *p = &c->now[i], *old = &c->old[i];
        double ground = GROUND * TALL - (i >= HEAD ? HEAD_HIGH : THIN), fell = p->y - old->y;
        if (fabs(p->z) < THICK && from_line((struct point){p->x, p->y}, back, front) < BODY) {
            double to = (fabs(p->z) > 1 ? p->z : beside) < 0 ? -THICK : THICK;
            old->z += to - p->z, p->z = to;
        }
        double hangs = i * CHAIN_LENGTH / LINKS, left = fmin(WALL, c->now[0].x + hangs - 1), right = fmax(WIDTH - WALL, c->now[0].x - hangs + 1);
        if (p->x < left) old->x = left - (old->x - p->x) * OFF_WALL, p->x = left;
        if (p->x > right) old->x = right - (old->x - p->x) * OFF_WALL, p->x = right;
        p->z += (beside - p->z) * (fabs(p->z) > DEEP ? 0.05 : 0.004);
        if (p->y < ground) continue;
        p->y = ground;
        old->y = fell > 0.5 ? ground + fell * BOUNCES : ground;
        double x = (p->x - old->x) * pow(SLIDES, 1.0 / STEPS), z = (p->z - old->z) * pow(SLIDES, 1.0 / STEPS);
        if (hypot(x, z) < STILL) p->x = old->x, p->z = old->z, x = z = 0;
        old->x = p->x - x, old->z = p->z - z;
    }
}

/* One frame. `before` is how the robot was in the last one. */
static void chain_move(uint32_t side, const struct robot *before, const struct robot *r, int32_t chain) {
    struct chain *c = &chains[side][chain];
    struct place nodes[NODES], from = c->now[0], ball = r->balls[chain];
    int32_t known = r->pull > 0 ? painted_on_way(r, &r->next, chain, nodes) : 0;
    double pull = 1 - pow(1 - r->pull, 1.0 / STEPS), air = pow(AIR * (1 - 0.45 * r->pull), 1.0 / STEPS);
    struct point back = {r->back.x, r->back.y * TALL}, front = {r->front.x, r->front.y * TALL};
    if ((before->flags ^ r->flags) & MIRROR)            /* it has turned around: so has all that hangs on it */
        for (int32_t i = 0; i < NODES; i++) {
            c->now[i].x = before->x + r->x + 1 - c->now[i].x;
            c->old[i].x = before->x + r->x + 1 - c->old[i].x;
        }
    if ((before->flags ^ r->flags) & MIRROR) from = c->now[0];
    for (int32_t step = 1; step <= STEPS; step++) {
        c->now[0] = add(from, mul(sub(ball, from), (double)step / STEPS));
        for (int32_t i = 1; i < NODES; i++) {
            struct place way = mul(sub(c->now[i], c->old[i]), air);
            double size = size_of(way);
            if (size > FASTEST / STEPS) way = mul(way, FASTEST / STEPS / size);
            way.y += GRAVITY / (STEPS * STEPS);
            c->old[i] = c->now[i];
            c->now[i] = add(c->now[i], way);
            if (i < known) c->now[i] = add(c->now[i], mul(sub(add(c->now[0], nodes[i]), c->now[i]), pull));
        }
        links_pull(c);
        chain_collide(c, back, front, depth_of(&r->stand, chain));
    }
}

/* The frame goes to the screen now. In a pause no time goes by. */
void chains_frame_shown(bool goes_on) {
    enum { FARTHEST = 70, STRETCHES = 5 /* so many links make up for it */ };
    double part = glide_progress();
    for (uint32_t side = 0; side < SIDES; side++) {
        struct robot *r = &drawn[side], *before = &shown[side];
        if (!goes_on) {
            if (!before->there && r->there) *before = *r, chain_begin(side, r, NEAR_CHAIN), chain_begin(side, r, FAR_CHAIN);
            continue;
        }
        bool new = !before->there || abs(r->x - before->x) > FARTHEST || abs(r->y - before->y) > FARTHEST;
        for (int32_t k = 0; k < CHAINS && r->there; k++) {
            struct chain *c = &chains[side][k];
            if (new) {
                chain_begin(side, r, k);
                continue;
            }
            /* It goes on from where it is seen, but hangs from the ball at once, which jumps with the pose, and with the robot unless that glides. */
            bool turned = (before->flags ^ r->flags) & MIRROR, glides = I32(g_fight_over) > 0;
            struct place jump = turned ? (struct place){0} : sub(before->balls[k], r->balls[k]);
            if (glides && !turned) jump = sub(jump, (struct place){before->x - r->x, (before->y - r->y) * TALL, 0});
            for (int32_t i = 0; i < NODES; i++) {
                c->shown_from[i] = add(mul(c->shown_from[i], 1 - part), mul(c->shown_to[i], part));
                if (turned) c->shown_from[i].x = -c->shown_from[i].x;
                c->shown_from[i] = add(c->shown_from[i], mul(jump, fmin(1, (double)i / STRETCHES)));
            }
            if (!r->frozen) chain_move(side, before, r, k);
            for (int32_t i = 0; i < NODES; i++) c->shown_to[i] = sub(c->now[i], c->now[0]);
        }
        *before = *r;
        r->there = false;
    }
}

/* ---- drawing them --------------------------------------------------------------------------------------------------------------- */

/* They have the pixels and the colours of the robot: grey links and a blue arrowhead. Each second link is seen from its side. */
enum { GRAYS = 2 * SHADES, OUTLINE = GRAYS + 9, HOLE = GRAYS + 2, BRIGHT = GRAYS + 14, EDGE = GRAYS + 12, BLUE_OUTLINE = 9, BLUE_BRIGHT = 15, BLUE_LIT = 13, BLUE_DARK = 4 };
enum { AROUND = 70 /* pixels beside the frame */, ACROSS = WIDTH + 2 * AROUND, DOWN = HEIGHT + 2 * AROUND };
static struct canvas {
    uint8_t colors[DOWN * ACROSS], solid[DOWN * ACROSS];
    int32_t x0, y0, x1, y1;             /* what is used of it */
} canvas;

static void canvas_clear(struct canvas *to) {
    for (int32_t y = to->y0; y < to->y1; y++) memset(&to->solid[y * ACROSS + to->x0], 0, (size_t)(to->x1 - to->x0));
    to->x0 = ACROSS, to->y0 = DOWN, to->x1 = to->y1 = 0;
}

/* The colour of a place beside the line from `a` to `b`, which is `along` it, from 0 to `size`, and `beside` it. 0 = nothing there.
   `up`: how much the side on which `beside` is above 0 looks up, -1..1. */
static uint8_t link_color(bool wide, double along, double beside, double size, double up) {
    const double WIDE = 1.75, NARROW = 0.8, INSIDE = 0.6, LONGER = 2.1;
    double half = wide ? WIDE : NARROW, middle = size / 2, core = fmax(0, middle + LONGER - half);
    double away = hypot(beside, fmax(0, fabs(along - middle) - core));
    if (away > half) return 0;
    if (!wide) return EDGE;
    double to_end = fabs(along - middle) / core;
    if (away < INSIDE && to_end < 1) return to_end < 0.5 ? HOLE : (uint8_t)(GRAYS + 10 + 5 * (to_end - 0.5) * 2);
    return beside * up > 0.6 && fabs(along - middle) > core - 0.5 ? BRIGHT : OUTLINE;
}
static uint8_t head_color(double along, double beside, double size, double up) {
    const double HALF = 5.2, BEHIND = 0.6, RIM = 1.05;
    double part = (along + BEHIND) / (size + BEHIND), half = HALF * (1 - part);
    if (part < 0 || part > 1 || fabs(beside) > half) return 0;
    if (fabs(beside) > half - RIM || along + BEHIND < RIM * 0.8) return BLUE_OUTLINE;
    if (fabs(beside) < 0.5) return BLUE_LIT;
    return beside * up > 0 ? BLUE_BRIGHT : BLUE_DARK;
}

/* Draw a link or the arrowhead, between two places on the screen. */
static void piece_draw(struct canvas *to, struct point a, struct point b, bool head, bool wide, uint8_t first_color) {
    enum { FINE = 3 };                                  /* it looks at so many places in each pixel, across and down */
    const double REACH = head ? 6 : 4;
    a.y *= TALL, b.y *= TALL;
    struct point way = minus(b, a);
    double size = length(way);
    if (size < 0.5) way = (struct point){0, 1}, size = 1;
    way = times(way, 1 / size);
    if (head && size < 5) size = 5;                     /* it points to the viewer, or away */
    double up = -way.x;                                 /* `beside` goes to (-way.y, way.x) */
    b = plus(a, times(way, size));
    int32_t x0 = (int32_t)floor(fmin(a.x, b.x) - REACH) + AROUND, x1 = (int32_t)ceil(fmax(a.x, b.x) + REACH) + AROUND;
    int32_t y0 = (int32_t)floor((fmin(a.y, b.y) - REACH) / TALL) + AROUND, y1 = (int32_t)ceil((fmax(a.y, b.y) + REACH) / TALL) + AROUND;
    x0 = x0 < 0 ? 0 : x0, y0 = y0 < 0 ? 0 : y0, x1 = x1 > ACROSS ? ACROSS : x1, y1 = y1 > DOWN ? DOWN : y1;
    for (int32_t y = y0; y < y1; y++)
        for (int32_t x = x0; x < x1; x++) {
            uint8_t middle = 0, any = 0;
            int32_t covered = 0;
            for (int32_t i = 0; i < FINE * FINE; i++) {
                struct point p = {x - AROUND + (i % FINE + 0.5) / FINE, (y - AROUND + (i / FINE + 0.5) / FINE) * TALL};
                p = minus(p, a);
                double along = dot(p, way), beside = cross(way, p);
                uint8_t color = head ? head_color(along, beside, size, up) : link_color(wide, along, beside, size, up);
                if (!color) continue;
                covered++;
                any = color;
                if (i == FINE * FINE / 2) middle = color;
            }
            if (covered * 2 < FINE * FINE - 1) continue;
            to->colors[y * ACROSS + x] = (uint8_t)((middle ? middle : any) + first_color);
            to->solid[y * ACROSS + x] = 1;
            if (x < to->x0) to->x0 = x;
            if (x >= to->x1) to->x1 = x + 1;
            if (y < to->y0) to->y0 = y;
            if (y >= to->y1) to->y1 = y + 1;
        }
}

/* Draw a player's chains, `part` of the way to where they are by the next frame: 1 = those links that are in front of the robot, 0 = those behind it,
   -1 = all. */
static void chains_draw(struct canvas *to, uint32_t side, int32_t which, double part) {
    const struct robot *r = &shown[side];
    for (int32_t k = 0; k < CHAINS; k++) {
        const struct chain *c = &chains[side][k];
        struct place ball = r->balls[k];
        struct point nodes[NODES];
        double depth[NODES];
        for (int32_t i = 0; i < NODES; i++) {
            struct place p = add(ball, add(mul(c->shown_from[i], 1 - part), mul(c->shown_to[i], part)));
            nodes[i] = on_screen(p), depth[i] = p.z;
        }
        for (int32_t wide = 0; wide < 2; wide++)        /* first those between the others */
            for (int32_t i = 1; i <= HEAD; i++) {
                bool in_front = depth[i] + depth[i - 1] >= 0;
                if ((i & 1) != wide || (which >= 0 && in_front != which)) continue;
                piece_draw(to, nodes[i - 1], nodes[i], false, wide, side ? ROBOT_COLORS : 0);
            }
        if (which < 0 || (depth[HEAD] >= 0) == which) piece_draw(to, nodes[HEAD], nodes[TIP], true, false, side ? ROBOT_COLORS : 0);
    }
}

/* The chains of the robot `thing`, in front of it or behind it. False: there is nothing of them. */
bool chains_picture(uint32_t thing, bool in_front, double part, struct chains_picture *result) {
    uint32_t side = thing - GLIDE_ROBOT;
    if (side >= SIDES || !shown[side].there) return false;
    canvas_clear(&canvas);
    chains_draw(&canvas, side, in_front, part);
    if (canvas.x0 >= canvas.x1) return false;
    static uint8_t colors[DOWN * ACROSS], solid[DOWN * ACROSS];
    int32_t width = canvas.x1 - canvas.x0, height = canvas.y1 - canvas.y0;
    for (int32_t y = 0; y < height; y++) {
        memcpy(colors + y * width, &canvas.colors[(canvas.y0 + y) * ACROSS + canvas.x0], (size_t)width);
        memcpy(solid + y * width, &canvas.solid[(canvas.y0 + y) * ACROSS + canvas.x0], (size_t)width);
    }
    *result = (struct chains_picture){colors, solid, canvas.x0 - AROUND, canvas.y0 - AROUND, width, height};
    return true;
}

/* ---- the shadow on the ground --------------------------------------------------------------------------------------------------- */

/* The game makes it from a picture of the robot. This is the one that the window shows, `pose`, with the chains on it, as they are in the
   window now. */
gptr chains_with_shadow(uint32_t side, gptr pose) {
    enum { LEFT = -128, TOP = -128, SIZE = 256, ROOM = 0xF000 };
    static gptr sprites[SIDES];
    static struct canvas whole;
    static uint8_t made[SIZE][SIZE];
    const struct robot *r = &shown[side];
    if (!r->there || !drawn[side].there) return pose;
    if (!sprites[side]) {
        sprites[side] = mem_alloc(0x10 + ROOM);
        if (!sprites[side]) return pose;
        memset(mem + sprites[side], 0, 0x10);
        U32(sprites[side] + SPRITE_DATA) = sprites[side] + 0x10;
    }
    canvas_clear(&whole);
    chains_draw(&whole, side, -1, 1);
    memset(made, 0, sizeof made);
    for (int32_t y = whole.y0; y < whole.y1; y++)
        for (int32_t x = whole.x0; x < whole.x1; x++) {
            if (!whole.solid[y * ACROSS + x]) continue;
            int32_t u = r->flags & MIRROR ? r->x - (x - AROUND) : x - AROUND - r->x, v = r->flags & FLIP ? r->y - (y - AROUND) : y - AROUND - r->y;
            if (u >= LEFT && v >= TOP && u < LEFT + SIZE && v < TOP + SIZE) made[v - TOP][u - LEFT] = whole.colors[y * ACROSS + x];
        }
    return sprite_with_picture(sprites[side], ROOM, pose, made[0], SIZE, LEFT, TOP, SIZE, SIZE) ? sprites[side] : pose;
}
