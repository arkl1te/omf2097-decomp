/* Smoother walk, strong crouching punch, sweep and standing kick for the robot Shadow. Not part of the original.
 *
 * These go through four to seven poses, and each stays for one to four ticks. When Shadow is loaded, PARTS_OF_WAY - 1 pictures are made on the way
 * from each pose to the next, from its stiff parts (between.c). shadow_joints.h says where their joints are in each pose. The game goes through some of
 * the ways backwards, too, and how long they take depends on the pilot, so in each frame the picture is shown that is nearest to how far Shadow is.
 *
 * In the attacks the window shows some of them one after the other while it waits for the next frame (shadow_robot_steps). In the walk there is only one
 * for each frame: the whole robot moves on with the frames, and its feet would slip to and fro on the ground otherwise.
 *
 * Each pose comes at the same moment as before, with its sounds and with what it does to the opponent. Only the window shows these pictures
 * (draw_list_pose), so fights, recordings and network games don't change. */
#include <stdio.h>
#include <stdlib.h>

#include "between.h"
#include "har.h"
#include "shadow_joints.h"
#include "shadow_robot.h"
#include "shared.h"

enum { SHADOW = 1, SIDES = 2 };                         /* HAR_MODEL */
enum { WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };
enum { MOST_POSES = SWEEP_POSES, MOST_TICKS = 64, MOST_STEPS = 4 /* pictures in a frame */, PARTS_OF_WAY = 12 };

typedef pose_picture picture;

/* The moves. */
static const struct kind { uint8_t move, poses; const struct pose *pose; int32_t aside; /* so much farther left are its pictures made, for the room there is */ } kinds[KINDS] = {
    [WALK] = {STATE_WALK, WALK_POSES, walk_poses, 0},
    [PUNCH] = {31, PUNCH_POSES, punch_poses, 0},
    [SWEEP] = {19, SWEEP_POSES, sweep_poses, 20},
    [KICK] = {42, KICK_POSES, kick_poses, 10},
};

/* ---- the pictures of Shadow --------------------------------------------------------------------------------- */

/* The parts from the back to the front. */
static const uint8_t in_order[PARTS] = {
    FAR_HAND, FAR_FOREARM, FAR_ARM, FAR_SHOULDER_PAD, REAR_FOOT, REAR_SHIN, REAR_THIGH, LEAD_FOOT, LEAD_SHIN, LEAD_THIGH,
    WAIST, NEAR_SHOULDER_PAD, CHEST, HEAD, NEAR_ARM, NEAR_HAND, NEAR_FOREARM,
};
/* In the punch the rear leg is in front, */
static const uint8_t in_order_punching[PARTS] = {
    FAR_HAND, FAR_FOREARM, FAR_ARM, FAR_SHOULDER_PAD, LEAD_FOOT, LEAD_SHIN, LEAD_THIGH, REAR_FOOT, REAR_SHIN, REAR_THIGH,
    WAIST, NEAR_SHOULDER_PAD, CHEST, HEAD, NEAR_ARM, NEAR_HAND, NEAR_FOREARM,
};
/* in the standing kick it is in front of the waist, too, */
static const uint8_t in_order_kicking[PARTS] = {
    FAR_HAND, FAR_FOREARM, FAR_ARM, FAR_SHOULDER_PAD, LEAD_FOOT, LEAD_SHIN, LEAD_THIGH, WAIST, REAR_FOOT, REAR_SHIN, REAR_THIGH,
    NEAR_SHOULDER_PAD, CHEST, HEAD, NEAR_ARM, NEAR_HAND, NEAR_FOREARM,
};
/* and when Shadow has turned around, its other side. */
static const uint8_t in_order_turned[PARTS] = {
    REAR_FOOT, REAR_SHIN, REAR_THIGH, NEAR_SHOULDER_PAD, NEAR_ARM, NEAR_HAND, NEAR_FOREARM, WAIST, CHEST, HEAD,
    LEAD_FOOT, LEAD_SHIN, LEAD_THIGH, FAR_SHOULDER_PAD, FAR_ARM, FAR_HAND, FAR_FOREARM,
};

/* The way from each pose to the next one in the file. */
static const struct way {
    uint8_t kind, from;
    const uint8_t *order;
    enum { SWINGS /* everything around the joint it hangs from */, TURNS_TRUNK /* trunk_keep */, TURNS /* corners_go */, TURNS_FAR /* whole_make */ } how;
    uint32_t second, first;             /* parts that are always taken from this pose, as less is seen of them in the other one */
} ways[] = {
    {WALK, WALK_A, in_order}, {WALK, WALK_B, in_order}, {WALK, WALK_C, in_order}, {WALK, WALK_D, in_order},
    {PUNCH, PUNCH_A, in_order_punching}, {PUNCH, PUNCH_B, in_order_punching, TURNS_TRUNK}, {PUNCH, PUNCH_C, in_order_punching},
    {SWEEP, SWEEP_A, 0, TURNS_FAR}, {SWEEP, SWEEP_B, in_order_punching, TURNS}, {SWEEP, SWEEP_C, in_order_punching, TURNS, BIT(LEAD_THIGH)},
    {SWEEP, SWEEP_D, in_order_turned, TURNS, BIT(FAR_FOREARM)}, {SWEEP, SWEEP_E, in_order_turned, TURNS}, {SWEEP, SWEEP_F, 0, TURNS_FAR},
    {KICK, KICK_A, in_order_kicking, .first = BIT(LEAD_THIGH) | BIT(REAR_THIGH) | BIT(REAR_SHIN) | BIT(REAR_FOOT)}, {KICK, KICK_B, in_order_kicking, TURNS_TRUNK}, {KICK, KICK_C, in_order_kicking, .second = BIT(REAR_SHIN)},
};
enum { WAYS = sizeof ways / sizeof *ways, PER_WAY = PARTS_OF_WAY - 1 };
_Static_assert(WAYS * PER_WAY == SHADOW_PICTURES, "the number of the pictures");

static const struct shape *shapes_of(int32_t kind) { return kind == SWEEP ? shapes_turning : shapes; }

static struct body bodies[KINDS][2 * MOST_POSES];      /* the second half: with what the arms hide of the trunk, see trunk_bare */
static double reach[KINDS][PARTS];
static picture made[SHADOW_PICTURES];

static struct point between(struct point a, struct point b, double t) { return plus(a, times(minus(b, a), t)); }

/* In the sweep the trunk is bent as one between its three corners, so it has the same outline halfway from both poses. */
static struct point with_trunk(struct point p, const struct point *own, const struct point *j) {
    return place_by_corners(p, (struct point[]){own[CHEST_NEAR], own[CHEST_FAR], own[HIP]}, (struct point[]){j[CHEST_NEAR], j[CHEST_FAR], j[HIP]});
}
static void corners_go(const struct way *w, double t, const struct point *a, const struct point *b, struct point *j) {
    static const uint8_t pads[][3] = {{NEAR_PAD, NEAR_PAD_END, NEAR_SHOULDER_PAD}, {FAR_PAD, FAR_PAD_END, FAR_SHOULDER_PAD}};
    const uint32_t hidden = kinds[w->kind].pose[w->from].hidden, later = kinds[w->kind].pose[w->from + 1].hidden;
    for (int32_t i = 0; i < 2; i++)     /* one that is only seen in one of the poses goes along with the trunk */
        for (int32_t k = 0; k < 2; k++) {
            if (hidden & BIT(pads[i][2])) j[pads[i][k]] = with_trunk(b[pads[i][k]], b, j);
            else if (later & BIT(pads[i][2])) j[pads[i][k]] = with_trunk(a[pads[i][k]], a, j);
        }
    const struct point *own = t <= 0.5 ? a : b;
    j[NECK] = with_trunk(own[NECK], own, j);
    j[CROWN] = plus(j[NECK], between(minus(a[CROWN], a[NECK]), minus(b[CROWN], b[NECK]), t));
    if (w->from == SWEEP_B) {           /* the shin that is folded below the thigh swings out over the ground, and points to the viewer a little then */
        const double seen = 1 - 0.35 * sin(3.14159 * t);
        static const uint8_t joints[][2] = {{REAR_ANKLE, REAR_KNEE}, {REAR_HEEL, REAR_ANKLE}, {REAR_TOES, REAR_ANKLE}};
        for (uint32_t i = 0; i < 3; i++) {
            const uint8_t end = joints[i][0], start = joints[i][1];
            j[end] = swing_part(j[start], times(minus(a[end], a[start]), seen), times(minus(b[end], b[start]), seen), t);
        }
    }
    static const uint8_t arms[][2] = {{NEAR_SHOULDER, NEAR_FINGERS}, {FAR_SHOULDER, FAR_FINGERS}};
    j[REAR_HIP] = with_trunk(own[REAR_HIP], own, j);
    for (int32_t i = 0; i < 2; i++) {   /* the arms hang from the shoulders */
        const struct point moved = minus(with_trunk(own[arms[i][0]], own, j), j[arms[i][0]]);
        for (int32_t k = arms[i][0]; k <= arms[i][1]; k++) j[k] = plus(j[k], moved);
    }
    if (w->from == SWEEP_E)             /* the far arm is folded in front of the trunk, which nobody has seen below it: it only is when Shadow is seen from there */
        for (int32_t i = FAR_SHOULDER; i <= FAR_FINGERS; i++) {
            j[i] = with_trunk(own[i], own, j);
            if (t <= 0.5) j[i] = plus(j[i], times(minus(minus(b[i], b[FAR_SHOULDER]), minus(a[i], a[FAR_SHOULDER])), t / 2));
        }
}

/* Where the joints are then. */
static void joints_between(const struct way *w, double t, struct point *j) {
    const struct point *a = bodies[w->kind][w->from].joints, *b = bodies[w->kind][w->from + 1].joints;
    const struct point none = {-kinds[w->kind].aside, 0};
    struct point from[JOINTS], to[JOINTS];
    for (int32_t i = 0; i < JOINTS; i++) {
        from[i] = a[i], to[i] = b[i];
        if (from[i].x == none.x && from[i].y == none.y) from[i] = plus(to[i], minus(a[CHEST_END], b[CHEST_END]));
        if (to[i].x == none.x && to[i].y == none.y) to[i] = plus(from[i], minus(b[CHEST_END], a[CHEST_END]));
        j[i] = between(from[i], to[i], t);
    }
    if (w->how == TURNS) corners_go(w, t, a, b, j);
    if (w->kind == KICK) {              /* the knee swings forward, with the shin and the foot */
        const struct point knee = swing_part(j[REAR_HIP], minus(a[REAR_KNEE], a[REAR_HIP]), minus(b[REAR_KNEE], b[REAR_HIP]), t), moved = minus(knee, j[REAR_KNEE]);
        for (int32_t i = REAR_KNEE; i <= REAR_TOES; i++) j[i] = plus(j[i], moved);
    }
    if (w->how != SWINGS) return;
    for (int32_t i = 0; i < CHAIN; i++) {
        int32_t end = chain[i][0], start = chain[i][1];
        j[end] = swing_part(j[start], minus(from[end], from[start]), minus(to[end], to[start]), t);
    }
}

static bool trunk_of_second(const struct way *w, double t) { return t > (w->how == TURNS_TRUNK ? 0.3 : 0.5); }       /* early, as an arm uncovers it */

/* Where Shadow turns, the two poses show other sides of its trunk, and none in between can be made of them. There it stays as it is in the nearer
   pose, and only goes along with the hip and leans. The arms swing from its shoulders, and the leg that kicks from its side. */
static void trunk_keep(const struct body *body, struct point *j) {
    static const uint8_t joints[] = {CROWN, CHEST_NEAR, CHEST_FAR, CHEST_END, BELLY, NEAR_PAD, NEAR_PAD_END, FAR_PAD, FAR_PAD_END, REAR_HIP};
    static const uint8_t arms[][4] = {{NEAR_SHOULDER, NEAR_ELBOW, NEAR_WRIST, NEAR_FINGERS}, {FAR_SHOULDER, FAR_ELBOW, FAR_WRIST, FAR_FINGERS}};
    const struct point *own = body->joints;
    const struct point way = minus(j[NECK], j[HIP]), own_way = minus(own[NECK], own[HIP]);
    j[NECK] = plus(j[HIP], times(way, length(own_way) / length(way)));                  /* it doesn't get longer */
    for (uint32_t i = 0; i < sizeof joints; i++) j[joints[i]] = place_by_line(own[joints[i]], own[HIP], own[NECK], j[HIP], j[NECK]);
    for (int32_t i = 0; i < 2; i++) {
        const struct point moved = minus(place_by_line(own[arms[i][0]], own[HIP], own[NECK], j[HIP], j[NECK]), j[arms[i][0]]);
        for (int32_t k = 0; k < 4; k++) j[arms[i][k]] = plus(j[arms[i][k]], moved);
    }
}

static uint8_t color_kind(uint8_t color) { return (uint8_t)(1 << color / 16 % 3); }     /* PART_BLUE and so on */
static bool is_trunk(uint8_t part) { return part == CHEST + 1 || part == WAIST + 1; }
static bool is_arm(uint8_t part) { return part > NEAR_ARM && part <= FAR_HAND + 1; }

/* What an arm hides of the trunk gets the colours above or below it, whichever is nearer, but not those of the trimmings. */
static void trunk_bare(const struct body *body, struct body *bare) {
    enum { FARTHEST = 12 };             /* pixels */
    *bare = *body;
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
        const int32_t x = i % WIDTH, y = i / WIDTH;
        int32_t best = FARTHEST + 1;
        bool between = true;            /* two other parts, and not beside the robot */
        if (!is_arm(body->parts[y][x])) continue;
        bare->parts[y][x] = 0;
        for (int32_t down = -1; down <= 1; down += 2) {
            int32_t far = 1;
            while (far < FARTHEST && y + down * far > 0 && y + down * far < HEIGHT - 1 && is_arm(body->parts[y + down * far][x])) far++;
            between &= body->parts[y + down * far][x] && !is_arm(body->parts[y + down * far][x]);
            while (far < FARTHEST && y + down * far > 0 && y + down * far < HEIGHT - 1 && color_kind(body->picture[y + down * far][x]) == PART_ORANGE) far++;
            const int32_t from = y + down * far;
            if (!is_trunk(body->parts[from][x]) || far >= best) continue;
            best = far;
            bare->picture[y][x] = body->picture[from][x], bare->parts[y][x] = body->parts[from][x];
        }
        if (!between) bare->parts[y][x] = 0;
    }
}

/* Each part is taken from the nearer pose, or from the other one if it can't be seen there. What only another part covers there is taken from the other
   one, too, but not where the two show other sides of it. */
static struct piece piece_of(const struct way *w, double t, uint8_t part) {
    const bool later = part < REAR_THIGH ? trunk_of_second(w, t) : t > 0.5, second = (later || w->second & BIT(part)) && !(w->first & BIT(part));
    const int32_t nearer = w->from + second, farther = w->from + !second;
    const bool near = !(kinds[w->kind].pose[nearer].hidden & BIT(part)), far = !(kinds[w->kind].pose[farther].hidden & BIT(part));
    if (BIT(part) & PADS && !near) return (struct piece){part, NOWHERE, NOWHERE};
    struct piece piece = {part, (int8_t)(near ? nearer : far ? farther : NOWHERE), near && far ? (int8_t)farther : NOWHERE};
    if (w->how == TURNS_TRUNK && part < REAR_THIGH) piece.other = is_trunk((uint8_t)(part + 1)) ? (int8_t)(MOST_POSES + nearer) : NOWHERE;
    if (w->how == TURNS || (w->kind == KICK && w->from != KICK_C && part >= REAR_THIGH && part <= REAR_FOOT)) piece.other = NOWHERE;     /* that leg is in front */
    return piece;
}

/* Where Shadow turns so far that its two poses have nothing in common, it is shown as in the first one, then as in another pose that is mirrored, and then as in the
   second one. Each is slanted as a whole for its foot and its head to go straight from where they are in the first to where they are in the second. */
static struct body wholes[sizeof mirrored / sizeof *mirrored][3];
static void body_mirror(const struct body *body, int32_t across, struct body *result) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            const int32_t from = across - 1 - 2 * PICTURE_LEFT - x;
            result->picture[y][x] = from >= 0 && from < WIDTH ? body->picture[y][from] : 0;
        }
    for (int32_t i = 0; i < JOINTS; i++) result->joints[i] = (struct point){across - body->joints[i].x, body->joints[i].y};
}
static void whole_corners(struct point foot, struct point head, struct point *j) { j[0] = foot, j[1] = head, j[2] = plus(foot, (struct point){20, 0}); }
static void wholes_make(void) {
    for (uint32_t i = 0; i < sizeof mirrored / sizeof *mirrored; i++) {
        wholes[i][0] = bodies[SWEEP][mirrored[i].from];
        body_mirror(&bodies[SWEEP][mirrored[i].pose], mirrored[i].across - 2 * kinds[SWEEP].aside, &wholes[i][1]);
        wholes[i][2] = bodies[SWEEP][mirrored[i].from + 1];
        for (int32_t k = 0; k < 3; k++) {
            struct body *b = &wholes[i][k];
            for (int32_t n = 0; n < WIDTH * HEIGHT; n++) b->parts[n / WIDTH][n % WIDTH] = b->picture[n / WIDTH][n % WIDTH] != 0;
            whole_corners(b->joints[LEAD_ANKLE], b->joints[CROWN], b->joints);
        }
    }
}
static void whole_make(int32_t from, double t, picture result) {
    static const struct shape whole = {3, {0, 1, 2}, 0, 0};
    static const double all = 110;      /* pixels: farther than anything is from the three points */
    const struct body *b = wholes[from != mirrored[0].from];
    const struct piece piece = {0, t < 0.25 ? 0 : t <= 0.75 ? 1 : 2, NOWHERE};
    struct point j[3];
    whole_corners(between(b[0].joints[0], b[2].joints[0], t), between(b[0].joints[1], b[2].joints[1], t), j);
    picture_between(&whole, &piece, 1, b, j, &all, result);
}

static void picture_make(int32_t number) {
    const struct way *w = &ways[number / PER_WAY];
    const double t = (number % PER_WAY + 1.0) / PARTS_OF_WAY;
    if (w->how == TURNS_FAR) {
        whole_make(w->from, t, made[number]);
        return;
    }
    struct piece pieces[PARTS];
    struct point j[JOINTS];
    int32_t count = 0;
    joints_between(w, t, j);
    if (w->how == TURNS_TRUNK) trunk_keep(&bodies[w->kind][w->from + trunk_of_second(w, t)], j);
    for (int32_t i = 0; i < PARTS; i++) {
        pieces[count] = piece_of(w, t, w->order[i]);
        if (pieces[count].from != NOWHERE) count++;
    }
    picture_between(shapes_of(w->kind), pieces, count, bodies[w->kind], j, reach[w->kind], made[number]);
}

/* ---- when they are shown ------------------------------------------------------------------------------------ */

static gptr sprites[SIDES];             /* SHADOW_PICTURES of them for each player, whose robots have colours of their own; made once and kept */
static struct script {                  /* of each move, as it is for this pilot */
    char text[160];
    int32_t ticks;                      /* its length; 0 = only the original's poses are shown */
    struct { uint8_t from, to, tick, ticks; } at[MOST_TICKS];           /* the pose at each tick, the next one, and how much of the time between them has gone by */
} scripts[SIDES][KINDS];
static struct {
    uint32_t steps;
    gptr pictures[MOST_STEPS];
    gptr move;                          /* this was when Shadow was in this move, */
    int32_t time;                       /* at this time of it */
} now[SIDES];

static gptr move_sprite(gptr m, uint32_t i) { return m + 0x0C + i * 0x10; }

static bool are_the_poses(gptr m, const struct kind *kind) {
    if (U8(m + 0x0A) != kind->poses) return false;
    for (uint32_t i = 0; i < kind->poses; i++) {
        const struct pose *p = &kind->pose[i];
        gptr s = move_sprite(m, i);
        if (!U32(s + SPRITE_DATA) || I16(s + SPRITE_X) != p->x || I16(s + SPRITE_Y) != p->y || I16(s + SPRITE_WIDTH) != p->width ||
            I16(s + SPRITE_HEIGHT) != p->height) return false;
    }
    return true;
}

/* Read a script: letters for the poses, with a number of ticks behind each. The walk begins again after its last pose. */
static bool script_read(gptr m, int32_t kind, struct script *script) {
    enum { MOST = 16 };
    int32_t letters[MOST + 1], lengths[MOST], count = 0, ticks = 0;
    memset(script, 0, sizeof *script);
    snprintf(script->text, sizeof script->text, "%s", gstr(U32(m + MOVE_SCRIPT)));
    for (const char *c = gstr(U32(m + MOVE_SCRIPT)); *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        int32_t length = atoi(c + 1);
        if (count == MOST || *c - 'A' >= kinds[kind].poses) return false;
        if (!length) continue;
        letters[count] = *c - 'A', lengths[count++] = length;
    }
    if (!count) return false;
    letters[count] = letters[kind == WALK ? 0 : count - 1];
    for (int32_t i = 0; i < count; i++) {
        const int32_t from = letters[i], to = letters[i + 1];
        for (int32_t k = 0; k < lengths[i]; k++, ticks++) {
            if (ticks == MOST_TICKS) return false;
            script->at[ticks].from = (uint8_t)from, script->at[ticks].to = (uint8_t)(abs(to - from) == 1 ? to : from);
            script->at[ticks].tick = (uint8_t)k, script->at[ticks].ticks = (uint8_t)lengths[i];
        }
    }
    script->ticks = ticks;
    return true;
}

static void claims_do(int32_t kind, int32_t pose, struct body *body) {
    for (uint32_t i = 0; i < sizeof claims / sizeof *claims; i++) {
        const struct claim *c = &claims[i];
        const uint8_t *joints = shapes_of(kind)[c->part].joints;
        for (int32_t k = 0; k < WIDTH * HEIGHT && c->kind == kind && c->pose == pose; k++) {
            const struct point p = {PICTURE_LEFT + k % WIDTH + 0.5 + kinds[kind].aside, PICTURE_TOP + k / WIDTH + 0.5};
            const uint8_t color = body->picture[k / WIDTH][k % WIDTH];
            if (!color || !(c->colors & color_kind(color)) || from_line(p, c->from, c->to) > c->width) continue;
            body->parts[k / WIDTH][k % WIDTH] = (uint8_t)(c->part + 1);
            reach[kind][c->part] = fmax(reach[kind][c->part], from_line(p, kinds[kind].pose[pose].joints[joints[0]], kinds[kind].pose[pose].joints[joints[1]]));
        }
    }
}

static void bodies_make(gptr har) {
    static uint8_t colors[200][SCREEN_PITCH];
    memset(reach, 0, sizeof reach);
    for (int32_t kind = 0; kind < KINDS; kind++)
        for (uint32_t i = 0; i < kinds[kind].poses; i++) {
            const struct pose *p = &kinds[kind].pose[i];
            struct body *body = &bodies[kind][i];
            sprite_to_pixels(move_sprite(MOVE(har, kinds[kind].move), i), -PICTURE_LEFT - kinds[kind].aside, -PICTURE_TOP, colors);
            for (int32_t y = 0; y < HEIGHT; y++) memcpy(body->picture[y], colors[y], WIDTH);
            for (int32_t k = 0; k < JOINTS; k++) body->joints[k] = minus(p->joints[k], (struct point){kinds[kind].aside, 0});
            body_parts_find(body, shapes_of(kind), PARTS, p->hidden | (kind == SWEEP ? BIT(WAIST) : 0), reach[kind]);
            claims_do(kind, (int32_t)i, body);
            trunk_bare(body, &bodies[kind][MOST_POSES + i]);
        }
    wholes_make();
}

static void make_sprites(gptr har, uint32_t side) {
    if (sprites[side]) return;
    sprites[side] = mem_alloc(SHADOW_PICTURES * 0x10);
    if (!sprites[side]) return;
    memset(mem + sprites[side], 0, SHADOW_PICTURES * 0x10);
    bodies_make(har);
    make_all(picture_make, SHADOW_PICTURES);
    for (int32_t i = 0; i < SHADOW_PICTURES; i++)
        sprite_from_pixels(sprites[side] + (uint32_t)i * 0x10, made[i][0], WIDTH, PICTURE_LEFT + kinds[ways[i / PER_WAY].kind].aside, PICTURE_TOP, WIDTH, HEIGHT);
}

/* A robot has just been loaded. */
void shadow_robot_prepare(gptr har) {
    uint32_t side = har_side(har);
    memset(scripts[side], 0, sizeof scripts[side]);
    memset(&now[side], 0, sizeof now[side]);
    if (I16(har + HAR_MODEL) != SHADOW) return;
    for (int32_t i = 0; i < KINDS; i++) {
        gptr m = MOVE(har, kinds[i].move);
        if (are_the_poses(m, &kinds[i]) && script_read(m, i, &scripts[side][i])) continue;
        memset(scripts[side], 0, sizeof scripts[side]);
        return;
    }
    make_sprites(har, side);
    if (!sprites[side]) memset(scripts[side], 0, sizeof scripts[side]);
}

/* What is shown at a time, in ticks and parts of them, of the move `m`. */
static gptr picture_at(gptr m, uint32_t side, int32_t kind, double time) {
    const int32_t tick = (int32_t)time;
    int32_t from = scripts[side][kind].at[tick].from, to = scripts[side][kind].at[tick].to, way = 0;
    int32_t part = (int32_t)lround((scripts[side][kind].at[tick].tick + time - tick) / scripts[side][kind].at[tick].ticks * PARTS_OF_WAY);
    if (from == to || part == 0) return move_sprite(m, (uint32_t)from);
    if (part == PARTS_OF_WAY) return move_sprite(m, (uint32_t)to);
    if (from > to) from = to, part = PARTS_OF_WAY - part;
    while (ways[way].kind != kind || ways[way].from != from) way++;
    gptr s = sprites[side] + (uint32_t)(way * PER_WAY + part - 1) * 0x10;
    return U32(s + SPRITE_DATA) ? s : move_sprite(m, scripts[side][kind].at[tick].from);
}

/* What the window shows instead of the pose of the robot's move `m`, which is drawn now; 0 = nothing else. */
gptr shadow_robot_picture(gptr har, gptr m) {
    enum { TICK = 256 };                /* HAR_IDLE_TIME, which also goes by while it walks */
    uint32_t side = har_side(har);
    int32_t kind = 0;
    gptr last = now[side].move == m && now[side].steps ? now[side].pictures[now[side].steps - 1] : 0;
    now[side].steps = 0;
    while (kind < KINDS && m != MOVE(har, kinds[kind].move)) kind++;
    if (kind == KINDS || (kind == WALK ? U8(har + HAR_STATE) != STATE_STAND : U8(har + HAR_STATE) != kinds[kind].move)) return 0;
    /* the game chooses the script when the fight begins, after the robot was loaded: in a tournament by how fast the pilot's arms and legs are */
    struct script *script = &scripts[side][kind];
    if (scripts[side][WALK].ticks && strncmp(gstr(U32(m + MOVE_SCRIPT)), script->text, sizeof script->text - 1)) script_read(m, kind, script);
    const int32_t time = kind == WALK ? I32(har + HAR_IDLE_TIME) : I32(har + HAR_TICK) * TICK;
    if (time < 0 || time >= scripts[side][kind].ticks * TICK) return 0;
    const bool stands_still = last && now[side].time == time;
    now[side].move = m, now[side].time = time;
    if (stands_still) {                 /* a hit holds it for some frames: it doesn't begin anew */
        now[side].steps = 1, now[side].pictures[0] = last;
        return last;
    }
    const uint8_t ticks = scripts[side][kind].at[time / TICK].ticks;
    now[side].steps = kind == WALK ? 1 : ticks == 3 ? 4 : 3;            /* so that they are at whole parts of the way */
    for (uint32_t i = 0; i < now[side].steps; i++) now[side].pictures[i] = picture_at(m, side, kind, (double)time / TICK + (double)i / now[side].steps);
    return now[side].pictures[0];
}

/* So many pictures are shown one after the other in the time of this frame, */
uint32_t shadow_robot_steps(uint32_t side) { return now[side].steps; }
/* and these are they. The first one, number 0, is that of shadow_robot_picture. */
gptr shadow_robot_later(uint32_t side, uint32_t step) { return step < now[side].steps ? now[side].pictures[step] : 0; }

/* One of these moves goes on, or Shadow stands and could begin to walk, which it does all the time: the frame is always taken apart then, as its look
   would change a little otherwise (poses_wanted). */
bool shadow_robot_goes_on(gptr har) {
    uint32_t side = har_side(har), state = U8(har + HAR_STATE);
    bool moves = state == STATE_STAND;
    for (int32_t i = PUNCH; i < KINDS; i++) moves |= state == kinds[i].move;
    return scripts[side][WALK].ticks && moves;
}

/* All that a player's Shadow has, by number. 0 = there is none with this number. */
gptr shadow_robot_sprite(uint32_t side, uint32_t i) {
    return I16(U32(g_player1 + 4 * side) + HAR_MODEL) == SHADOW && sprites[side] && i < SHADOW_PICTURES ? sprites[side] + i * 0x10 : 0;
}
