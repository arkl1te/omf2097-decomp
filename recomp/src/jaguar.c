/* Smoother suplex, strong crouching punch, roundhouse kick, sweep and jump for Jaguar. Not part of the original.
 *
 * The four attacks go through five to eleven poses, and each is there for one to four ticks. Here there is another picture with each tick of the way
 * from one pose to the next, and in the two kicks, which turn Jaguar around once, two to four of them, one after the other while the window waits for the
 * next frame (jaguar_steps). They are made when Jaguar is loaded, from its stiff parts (between.c). jaguar_joints.h says where their joints are in
 * each pose. In between everything swings around the joint it hangs from, and only the legs go straight, as the feet stay on the ground. When Jaguar
 * turns around, as seen from above, everything goes straight.
 *
 * In a jump forwards or back Jaguar turns over in the air. The game chooses the pose by how fast it rises or falls, and goes through more than one of them
 * with each tick. Here that way is cut into many small steps (flip_make), and in each frame the window goes on to where Jaguar will be in the next.
 *
 * In the suplex the game has only three pictures of the opponent, 40 to 100 degrees apart. In the ticks between them they are turned on around
 * their middle, which goes on a curve over Jaguar (turned.c). As this only needs the middle of each picture, it works for every robot.
 *
 * Each pose comes at the same moment as before, with its sounds and with what it does to the opponent. Only the window shows these pictures
 * (draw_list_pose), so fights, recordings and network games don't change. */
#include <stdlib.h>

#include "between.h"
#include "flail.h"
#include "har.h"
#include "jaguar.h"
#include "jaguar_joints.h"
#include "turned.h"

enum { JAGUAR = 0, SIDES = 2 };                         /* HAR_MODEL */
enum { WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };
enum { MOST_POSES = FLIP_POSES, MOST_TICKS = 40, MOST_STEPS = 4 /* pictures in a frame */ };

typedef pose_picture picture;

/* The moves. While Jaguar holds pose E in the first two, it only leaves it in the last `leaves` ticks: in the suplex the opponent hits the ground
   then, and stays for a moment. */
enum { SUPLEX, PUNCH, KICK, SWEEP, ATTACKS, FLIP = ATTACKS, KINDS };
enum { POSE_E = 4, ALWAYS = 99 };
static const struct kind { uint8_t move, sprites, poses, leaves; const struct pose *pose; } kinds[KINDS] = {
    [SUPLEX] = {20, 5, SUPLEX_POSES, 2, suplex_poses},
    [PUNCH] = {32, 5, PUNCH_POSES, 3, punch_poses},
    [KICK] = {24, 8, KICK_POSES, ALWAYS, kick_poses},
    [SWEEP] = {33, 11, SWEEP_POSES, ALWAYS, sweep_poses},
    [FLIP] = {STATE_JUMP, 8, FLIP_ORIGINALS, ALWAYS, flip_poses},
};
#define FLIP_SCRIPT "A120-B20-C10-D10-E10-F10-G10-rfE10-rfF10-rfG10-rfH10-D10-C10-B20-A120"
static bool turns_around(int32_t kind) { return kind == KICK || kind == SWEEP; }
enum { FLIP_LIFT = 40 };        /* its feet are below the robot's place, so for the pictures all is so much higher */

/* ---- the pictures of Jaguar --------------------------------------------------------------------------------- */

/* The way from one pose to a later one in the file, of which `part`/`parts` are done. */
struct way { uint8_t kind, from, to, part, parts; };
static struct way ways[JAGUAR_WAYS];
static int32_t way_count;
static struct body bodies[KINDS][MOST_POSES];
static double reach[KINDS][PARTS];
static picture made[JAGUAR_WAYS], flips[JAGUAR_FLIPS];
static struct point flip_moves[FLIP_KEYS];              /* so far from where the game has it, see flip_center */

static uint32_t hidden_in(int32_t kind, int32_t pose) { return kinds[kind].pose[pose < kinds[kind].poses ? pose : pose - FLIP_TURNED_E + FLIP_E].hidden; }

/* Where the joints are then. */
static void joints_between(int32_t kind, int32_t one, int32_t other, double t, struct point *j) {
    const struct point *a = bodies[kind][one].joints, *b = bodies[kind][other].joints;
    const int32_t swinging = turns_around(kind) ? 0 : kind == FLIP ? CHAIN : CHAIN - LEGS_OF_CHAIN;
    struct point from[JOINTS], to[JOINTS];
    for (int32_t i = 0; i < JOINTS; i++) {
        from[i] = a[i], to[i] = b[i];
        if (from[i].x == 0 && from[i].y == 0) from[i] = plus(to[i], minus(a[CHEST_END], b[CHEST_END]));
        if (to[i].x == 0 && to[i].y == 0) to[i] = plus(from[i], minus(b[CHEST_END], a[CHEST_END]));
        j[i] = plus(from[i], times(minus(to[i], from[i]), t));
    }
    for (int32_t i = 0; i < swinging; i++) {
        int32_t end = chain[i][0], start = chain[i][1];
        j[end] = swing_part(j[start], minus(from[end], from[start]), minus(to[end], to[start]), t);
    }
}

/* As Jaguar begins to punch, its trunk turns so far from one pose to the next that nothing between the two can be made of single arms: they would come
   apart. There the trunk with the head and both arms stays as it is in the nearer pose, and only goes along, from the waist up. */
static bool trunk_is_whole(int32_t kind, int32_t from, int32_t to, double t) {
    return kind == PUNCH && ((from == PUNCH_A && to == PUNCH_B) || (from == PUNCH_C && to == PUNCH_B_BEHIND && t > 0.5));
}
static bool of_trunk(uint8_t part) { return part == HEAD || part == CHEST || (part >= NEAR_ARM && part <= FAR_HAND) || part >= LEFT_SPIKE; }
static void trunk_keep(const struct body *body, struct point *j) {
    static const uint8_t joints[] = {CROWN, CHEST_L, CHEST_R, NEAR_SHOULDER, NEAR_ELBOW, NEAR_WRIST, NEAR_FINGERS, FAR_SHOULDER, FAR_ELBOW, FAR_WRIST, FAR_FINGERS,
                                     SPIKE_L, SPIKE_L_TIP, SPIKE_R, SPIKE_R_TIP};
    const struct point *own = body->joints;
    const struct point from = j[CHEST_END], way = minus(j[NECK], from), own_way = minus(own[NECK], own[CHEST_END]);
    j[NECK] = plus(from, times(way, length(own_way) / length(way)));                    /* it doesn't get longer */
    for (uint32_t i = 0; i < sizeof joints; i++) j[joints[i]] = place_by_line(own[joints[i]], own[CHEST_END], own[NECK], from, j[NECK]);
}

/* Each part is taken from the nearer pose, or from the other one if it can't be seen there. What only another part covers there is taken from the other
   one, too, but not where the two show other sides of it, as Jaguar turns its front to the viewer or away. */
static struct piece piece_of(int32_t kind, int32_t from, int32_t to, double t, uint8_t part) {
    const bool begins = kind == PUNCH && from == PUNCH_A && to == PUNCH_B, to_back = kind == KICK && from == KICK_A;
    const bool turning = kind == SWEEP && ((from == SWEEP_A && to == SWEEP_B) || to == SWEEP_H || to == SWEEP_I);
    const bool to_side = kind == KICK && to == KICK_G, to_front = kind == KICK && to == KICK_H, near_arm = part >= NEAR_ARM && part <= NEAR_HAND;
    const bool opens = kind == PUNCH && from == PUNCH_C && to == PUNCH_D;        /* the far arm is only seen well in PUNCH_D */
    const int32_t nearer = t <= (to_front || to_back ? 0.3 : opens ? 0.4 : 0.5) ? from : to, farther = from + to - nearer;
    const bool near = !(hidden_in(kind, nearer) & BIT(part)), far = !(hidden_in(kind, farther) & BIT(part));
    if (trunk_is_whole(kind, from, to, t) && of_trunk(part)) return (struct piece){part, near ? (int8_t)nearer : NOWHERE, NOWHERE};
    if (begins && (part == SHIN_L || part == FOOT_L)) return (struct piece){part, PUNCH_B, NOWHERE};
    if (to_front && near_arm) return (struct piece){part, KICK_H, NOWHERE};
    if ((to_side || (to_back && nearer == to)) && near_arm && !near) return (struct piece){part, NOWHERE, NOWHERE};
    const bool shoulder = kind == SWEEP && to == SWEEP_B_BEHIND && nearer == SWEEP_C && (part == CHEST || part == NEAR_ARM);
    if (to_side || to_front || turning || shoulder) return (struct piece){part, (int8_t)(near ? nearer : far ? farther : NOWHERE), NOWHERE};
    return (struct piece){part, (int8_t)(near ? nearer : far ? farther : NOWHERE), near && far ? (int8_t)farther : NOWHERE};
}

static void picture_of(int32_t kind, int32_t from, int32_t to, double t, const struct point *j, picture result) {
    struct piece pieces[PARTS];
    int32_t count = 0;
    for (int32_t i = 0; i < PARTS; i++) {
        pieces[count] = piece_of(kind, from, to, t, kind == SWEEP && to != SWEEP_B ? in_order_turned[i] : in_order[i]);
        if (pieces[count].from != NOWHERE) count++;
    }
    picture_between(shapes, pieces, count, bodies[kind], j, reach[kind], result);
}

/* SWEEP_H as a whole on its way from the pose before or to the one after it: see sweep_side. */
static struct body side_view;
static void side_view_make(void) {
    side_view = bodies[SWEEP][SWEEP_H];
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) side_view.parts[i / WIDTH][i % WIDTH] = side_view.picture[i / WIDTH][i % WIDTH] != 0;
    memcpy(side_view.joints, sweep_side[1], sizeof sweep_side[1]);
}
static void side_view_bend(int32_t from, double t, picture result) {
    static const struct shape whole = {3, {0, 1, 2}, 0, 0};
    static const struct piece piece = {0, 0, NOWHERE};
    static const double all = 60;       /* pixels: farther than anything is from the three points */
    struct point j[3];
    for (int32_t i = 0; i < 3; i++) j[i] = plus(sweep_side[from][i], times(minus(sweep_side[from + 1][i], sweep_side[from][i]), t));
    picture_between(&whole, &piece, 1, &side_view, j, &all, result);
}

static void way_make(int32_t number) {
    const double ARM_SINKS = 3;         /* pixels */
    const struct way *w = &ways[number];
    const double t = (double)w->part / w->parts;
    struct point j[JOINTS];
    if (w->kind == SWEEP && ((w->to == SWEEP_H && t > 0.5) || (w->from == SWEEP_H && t <= 0.5))) {
        side_view_bend(w->from - SWEEP_G, t, made[number]);
        return;
    }
    joints_between(w->kind, w->from, w->to, t, j);
    if ((w->kind == PUNCH && w->from == PUNCH_C && w->to == PUNCH_B_BEHIND) || (w->kind == SWEEP && w->from == SWEEP_C && w->to == SWEEP_B_BEHIND)) {            /* the arm goes down a little in between, and the spike on it, too */
        j[SPIKE_R].y += ARM_SINKS * 4 * t * (1 - t);
        j[SPIKE_R_TIP].y += ARM_SINKS * 4 * t * (1 - t);
    }
    if (trunk_is_whole(w->kind, w->from, w->to, t)) trunk_keep(&bodies[w->kind][t <= 0.5 ? w->from : w->to], j);
    picture_of(w->kind, w->from, w->to, t, j, made[number]);
}

/* A picture of the jump: from the first pose of flip_way to the last one in small steps. */
static double flip_step(void) { return (flip_way[FLIP_KEYS - 1].at - flip_way[0].at) / (JAGUAR_FLIPS + 1); }
static void flip_make(int32_t number) {
    const double at = flip_way[0].at + (number + 1) * flip_step();
    struct point j[JOINTS];
    int32_t i = 0;
    while (i + 2 < FLIP_KEYS && at >= flip_way[i + 1].at) i++;
    const double t = (at - flip_way[i].at) / (flip_way[i + 1].at - flip_way[i].at);
    joints_between(FLIP, flip_way[i].pose, flip_way[i + 1].pose, t, j);
    for (int32_t k = 0; k < JOINTS; k++) j[k] = plus(j[k], plus(times(flip_moves[i], 1 - t), times(flip_moves[i + 1], t)));
    picture_of(FLIP, flip_way[i].pose, flip_way[i + 1].pose, t, j, flips[number]);
}

/* A pose of the jump turned by 180 degrees, as the script has it. */
static void body_turn(const struct body *body, struct body *turned) {
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            /* both ways around, a sprite's row 0 begins at the robot's place, and here all is FLIP_LIFT higher */
            int32_t u = -2 * PICTURE_LEFT - 1 - x, v = -2 * (PICTURE_TOP + FLIP_LIFT) - y;
            bool there = u >= 0 && v >= 0 && u < WIDTH && v < HEIGHT;
            turned->picture[y][x] = there ? body->picture[v][u] : 0;
            turned->parts[y][x] = there ? body->parts[v][u] : 0;
        }
    for (int32_t i = 0; i < JOINTS; i++) turned->joints[i] = (struct point){-body->joints[i].x, 1 - 2 * FLIP_LIFT - body->joints[i].y};
}

/* The poses that the script turns around are farther to one side than the others, as they turn around the robot's place and not around its middle.
   Let that middle go evenly, and find out how much each pose is moved for it: by a few pixels. */
static void flip_center(void) {
    static const int32_t weights[] = {1, 2, 3, 2, 1};
    struct point middles[FLIP_KEYS];
    for (int32_t i = 0; i < FLIP_KEYS; i++) {
        const struct body *body = &bodies[FLIP][flip_way[i].pose];
        struct point sum = {0, 0};
        int32_t count = 0;
        for (int32_t k = 0; k < WIDTH * HEIGHT; k++)
            if (body->picture[k / WIDTH][k % WIDTH]) sum = plus(sum, (struct point){k % WIDTH, k / WIDTH}), count++;
        middles[i] = times(sum, 1.0 / (count ? count : 1));
    }
    for (int32_t i = FIRST_TURNING; i <= LAST_TURNING; i++) {
        struct point sum = {0, 0};
        for (int32_t k = -2; k <= 2; k++) sum = plus(sum, times(middles[i + k], weights[k + 2] / 9.0));
        flip_moves[i] = minus(sum, middles[i]);
    }
}

/* The number of a way, which is new if it isn't known yet; -1 = there is no room. */
static int32_t way_find(int32_t kind, int32_t from, int32_t to, int32_t part, int32_t parts) {
    if (kind == PUNCH && from + to == PUNCH_B + PUNCH_C && from != to) {
        if (from == PUNCH_B) from = PUNCH_B_BEHIND;
        else to = PUNCH_B_BEHIND;
    }
    if (kind == SWEEP && from == SWEEP_B && to == SWEEP_C) from = SWEEP_B_BEHIND;
    if (from > to) {
        int32_t before = from;
        from = to, to = before, part = parts - part;
    }
    for (int32_t n = 2; n <= part; n++)
        while (part % n == 0 && parts % n == 0) part /= n, parts /= n;
    const struct way w = {(uint8_t)kind, (uint8_t)from, (uint8_t)to, (uint8_t)part, (uint8_t)parts};
    for (int32_t i = 0; i < way_count; i++)
        if (!memcmp(&ways[i], &w, sizeof w)) return i;
    if (way_count == JAGUAR_WAYS) return -1;
    ways[way_count] = w;
    return way_count++;
}

/* ---- when they are shown ------------------------------------------------------------------------------------ */

static gptr sprites[SIDES];             /* JAGUAR_PICTURES of them for each player, whose robots have colours of their own; made once and kept */
static struct {
    int32_t ticks;                      /* the length of its script; 0 = only the original's poses are shown */
    uint8_t steps[MOST_TICKS];          /* so many pictures one after the other in the time of the frame, */
    int16_t shown[MOST_TICKS][MOST_STEPS];              /* and their numbers; -1 = the pose itself */
} moves[SIDES][ATTACKS];
static bool flips_over[SIDES];          /* its jump is the one that is known here */
static struct {
    uint32_t steps;
    gptr pictures[MOST_STEPS];
    bool upright;                       /* they aren't turned as the script says */
    gptr move;                          /* this was when Jaguar was in this move, at this tick of it, or this fast */
    int32_t tick;
} now[SIDES];

static gptr move_sprite(gptr m, uint32_t i) { return m + 0x0C + i * 0x10; }

static bool are_the_poses(gptr m, const struct kind *kind) {
    if (U8(m + 0x0A) != kind->sprites) return false;
    for (uint32_t i = 0; i < kind->poses; i++) {
        const struct pose *p = &kind->pose[i];
        gptr s = move_sprite(m, p->sprite);
        if (!U32(s + SPRITE_DATA) || I16(s + SPRITE_X) != p->x || I16(s + SPRITE_Y) != p->y || I16(s + SPRITE_WIDTH) != p->width ||
            I16(s + SPRITE_HEIGHT) != p->height) return false;
    }
    return true;
}

/* Find out from a script (letters for the poses, with a number of ticks behind each) when to show which picture. */
static bool script_read(gptr m, uint32_t side, int32_t number) {
    enum { MOST = 16 };
    int32_t letters[MOST], lengths[MOST], count = 0, ticks = 0;
    for (const char *c = gstr(U32(m + MOVE_SCRIPT)); *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        if (count == MOST || *c - 'A' >= kinds[number].sprites) return false;
        letters[count] = *c - 'A';
        lengths[count++] = atoi(c + 1);
    }
    for (int32_t i = 0; i < count; i++) {
        bool goes = i + 1 < count && letters[i] != letters[i + 1];
        int32_t way = lengths[i] - 1;           /* so many ticks of the pose are on the way to the next one */
        if (letters[i] == POSE_E && way > kinds[number].leaves) way = kinds[number].leaves;
        for (int32_t k = 0; k < lengths[i]; k++, ticks++) {
            int32_t tick = k - (lengths[i] - 1 - way), steps = turns_around(number) ? (lengths[i] <= 2 ? 4 : 2) : lengths[i] == 1 ? 2 : 1;
            if (ticks == MOST_TICKS) return false;
            if (!goes || tick < 0) steps = 1;
            moves[side][number].steps[ticks] = (uint8_t)steps;
            for (int32_t step = 0; step < MOST_STEPS; step++) {
                int32_t part = tick * steps + step;
                bool between = goes && tick >= 0 && step < steps && part > 0;
                moves[side][number].shown[ticks][step] = (int16_t)(between ? way_find(number, letters[i], letters[i + 1], part, (way + 1) * steps) : -1);
            }
        }
    }
    moves[side][number].ticks = ticks;
    return ticks;
}

/* Like picture_read, but so much higher. */
static void picture_read_lifted(gptr sprite, int32_t lift, picture p) {
    static uint8_t colors[200][SCREEN_PITCH];
    sprite_to_pixels(sprite, -PICTURE_LEFT, -PICTURE_TOP - lift, colors);
    for (int32_t y = 0; y < HEIGHT; y++) memcpy(p[y], colors[y], WIDTH);
}

static void bodies_make(gptr har) {
    memset(reach, 0, sizeof reach);
    for (int32_t kind = 0; kind < KINDS; kind++)
        for (int32_t i = 0; i < kinds[kind].poses; i++) {
            const struct pose *p = &kinds[kind].pose[i];
            struct body *body = &bodies[kind][i];
            const int32_t lift = kind == FLIP ? FLIP_LIFT : 0;
            picture_read_lifted(move_sprite(MOVE(har, kinds[kind].move), p->sprite), lift, body->picture);
            for (int32_t k = 0; k < JOINTS; k++) {
                body->joints[k] = p->joints[k];
                if (lift) body->joints[k].y -= lift;
            }
            body_parts_find(body, shapes, PARTS, p->hidden, reach[kind]);
        }
    for (int32_t i = FLIP_TURNED_E; i < FLIP_POSES; i++) body_turn(&bodies[FLIP][i - FLIP_TURNED_E + FLIP_E], &bodies[FLIP][i]);
    flip_center();
    side_view_make();
}

static void make_sprites(gptr har, uint32_t side) {
    if (sprites[side]) return;
    sprites[side] = mem_alloc(JAGUAR_PICTURES * 0x10);
    if (!sprites[side]) return;
    memset(mem + sprites[side], 0, JAGUAR_PICTURES * 0x10);
    bodies_make(har);
    make_all(way_make, way_count);
    make_all(flip_make, JAGUAR_FLIPS);
    for (int32_t i = 0; i < way_count; i++)
        sprite_from_pixels(sprites[side] + (uint32_t)i * 0x10, made[i][0], WIDTH, PICTURE_LEFT, PICTURE_TOP, WIDTH, HEIGHT);
    for (int32_t i = 0; i < JAGUAR_FLIPS; i++)
        sprite_from_pixels(sprites[side] + (uint32_t)(JAGUAR_WAYS + i) * 0x10, flips[i][0], WIDTH, PICTURE_LEFT, PICTURE_TOP + FLIP_LIFT, WIDTH, HEIGHT);
}

/* ---- the opponent in the suplex ----------------------------------------------------------------------------- */

/* What the suplex does with it. If the file says something else, only the original's poses are shown. */
#define SUPLEX_VICTIM "egx-35B4-egx-25y-20C4-fregx+7y-81M4-rfegx+32y-90L4-rfegx+35y-80m56my+80C1-rfl40s4egx+35y-80m12my+80C3-gy-1bs5M1-vx+4y-8M2-M200"

/* From which tick on it is in which picture of STATE_HURT, where the game draws that from Jaguar's place if Jaguar faces right, and how far the
   robot has turned in it, in degrees clockwise. */
enum { STANDS = 1, STANDS_TOO = 2, LEANS = 11, LIES = 12 };
static const struct held { uint8_t tick, sprite; struct view view; double turned; } helds[] = {
    {0, STANDS, {true, false, 35, 0}, 0},
    {4, STANDS_TOO, {true, false, 25, -20}, 0},
    {8, LIES, {false, true, -7, -81}, -96},
    {12, LEANS, {false, true, -32, -90}, -137},
    {16, STANDS_TOO, {false, true, -35, -80}, -180},      /* it hits the ground with its head, */
    {20, LIES, {true, false, -35, -1}, -276},             /* and falls on its back */
};
enum { HELDS = sizeof helds / sizeof *helds, HITS_GROUND = 4, STAYS = 2 /* so many ticks on its head */, HELD_TICKS = 20 };

static gptr held_sprites[SIDES];        /* SUPLEX_HOLDS of them, of the robot that the player has now */
static struct turning turnings[SIDES][SUPLEX_HOLDS];    /* how they are turned from the picture that the game shows then */
static bool throws[SIDES];              /* it is a Jaguar whose suplex is the one that is known here */
static const struct turning *held_now[SIDES];

/* The picture that is shown at a tick: which one of the original's it comes after, and how much of the way to the next is done. Returns its
   number, or -1 if it is the original's. */
static int32_t held_at(int32_t tick, int32_t *after, double *part) {
    int32_t number = 0;
    for (int32_t i = 0; i + 1 < HELDS; i++) {
        int32_t first = helds[i].tick + (i == HITS_GROUND ? STAYS : 1), steps = helds[i + 1].tick - first;
        if (tick >= first && tick < first + steps) {
            *after = i, *part = (tick - first + 1.0) / (steps + 1);
            if (i == HITS_GROUND) *part = pow(*part, 1.5);              /* it begins to fall slowly */
            return number + tick - first;
        }
        number += steps;
    }
    return -1;
}

/* A curve through all places: where it is between `p[1]` and `p[2]`. */
static struct point on_curve(const struct point p[4], double t) {
    struct point begins = times(minus(p[2], p[0]), 0.5), ends = times(minus(p[3], p[1]), 0.5);
    double t2 = t * t, t3 = t2 * t;
    return plus(plus(times(p[1], 2 * t3 - 3 * t2 + 1), times(begins, t3 - 2 * t2 + t)), plus(times(p[2], 3 * t2 - 2 * t3), times(ends, t3 - t2)));
}

/* Any robot can be thrown. */
static void make_held(gptr har, uint32_t side) {
    gptr hurt = MOVE(har, STATE_HURT);
    struct point middles[HELDS];
    double bottoms[HELDS];
    if (!held_sprites[side]) {
        held_sprites[side] = mem_alloc(SUPLEX_HOLDS * 0x10);
        if (!held_sprites[side]) return;
        memset(mem + held_sprites[side], 0, SUPLEX_HOLDS * 0x10);
    }
    for (int32_t i = 0; i < HELDS; i++) {
        const struct held *h = &helds[i];
        if (U8(hurt + 0x0A) <= h->sprite || !U32(move_sprite(hurt, h->sprite) + SPRITE_DATA)) return;
        const struct turning own = {.own = h->view, .shown = h->view};
        gptr sprite = flail_without_chains(har, STATE_HURT, h->sprite);
        middles[i] = view_place(&h->view, sprite_middle(sprite));
        bottoms[i] = turned_bottom(&own, sprite);
    }
    for (int32_t tick = 0, i; tick < HELD_TICKS; tick++) {
        double part;
        int32_t number = held_at(tick, &i, &part);
        if (number < 0) continue;
        /* it stands on the ground, and hits it: there the curve has an end */
        const struct point places[4] = {middles[i && i != HITS_GROUND ? i - 1 : i], middles[i], middles[i + 1], middles[i + 1 < HITS_GROUND ? i + 2 : i + 1]};
        const struct held *before = &helds[i], *from = part <= 0.5 ? before : before + 1;
        const double turned = before->turned + (before[1].turned - before->turned) * part;
        gptr sprite = flail_without_chains(har, STATE_HURT, from->sprite);
        struct point to = on_curve(places, part);
        struct turning t = {from->view, before->view, turned - from->turned, middles[from - helds], to};
        if (i == HITS_GROUND) to.y -= fmax(0, turned_bottom(&t, sprite) - fmax(bottoms[i], bottoms[i + 1]));     /* it doesn't go into the ground */
        t.to = to;
        turnings[side][number] = (struct turning){before->view, before->view, turned - before->turned, middles[i], to};
        turned_make(&t, sprite, held_sprites[side] + (uint32_t)number * 0x10);
    }
}

/* The opponent of a robot that does the suplex. */
static gptr held_picture(gptr har, gptr m) {
    gptr thrower = U32(har + HAR_OPPONENT);
    uint32_t side = har_side(har);
    int32_t tick = I32(har + HAR_TICK), after;
    double part;
    held_now[side] = 0;
    if (!thrower || !throws[side ^ 1] || !held_sprites[side] || U8(thrower + HAR_STATE) != kinds[SUPLEX].move || U8(har + HAR_STATE) != STATE_HURT ||
        m != MOVE(har, STATE_HURT) || I32(thrower + HAR_TICK) != tick) return 0;
    int32_t number = held_at(tick, &after, &part);
    if (number < 0 || helds[after].sprite != (U16(m + MOVE_FLAGS) & 0x1F)) return 0;
    gptr s = held_sprites[side] + (uint32_t)number * 0x10;
    if (!U32(s + SPRITE_DATA)) return 0;
    held_now[side] = &turnings[side][number];
    return s;
}

/* Whether the robot is shown with one of these pictures now, and where something of its own picture is there. */
bool jaguar_holds(uint32_t side) { return held_now[side]; }
struct point jaguar_held_place(uint32_t side, struct point p) { return turned_place(held_now[side], p); }

/* ---- what the window shows ---------------------------------------------------------------------------------- */

/* A robot has just been loaded. */
void jaguar_prepare(gptr har) {
    uint32_t side = har_side(har);
    memset(moves[side], 0, sizeof moves[side]);
    memset(&now[side], 0, sizeof now[side]);
    flips_over[side] = false;
    held_now[side] = 0;
    throws[side] = false;
    make_held(har, side);
    if (I16(har + HAR_MODEL) != JAGUAR) return;
    for (int32_t i = 0; i < KINDS; i++) {
        gptr m = MOVE(har, kinds[i].move);
        if (!are_the_poses(m, &kinds[i]) || (i == FLIP ? strcmp(gstr(U32(m + MOVE_SCRIPT)), FLIP_SCRIPT) != 0 : !script_read(m, side, i))) {
            memset(moves[side], 0, sizeof moves[side]);
            return;
        }
    }
    make_sprites(har, side);
    flips_over[side] = sprites[side];
    gptr victim = U32(MOVE(har, kinds[SUPLEX].move) + MOVE_VICTIM);
    throws[side] = victim && !strcmp(gstr(victim), SUPLEX_VICTIM);
}

static gptr sprite_at(uint32_t side, int32_t number) {
    gptr s = number >= 0 ? sprites[side] + (uint32_t)number * 0x10 : 0;
    return s && U32(s + SPRITE_DATA) ? s : 0;
}

/* The picture of a jump at a tick of its script. Straight up, Jaguar goes on to FLIP_C and back. */
static gptr flip_at(gptr m, uint32_t side, double tick, bool turns) {
    enum { MIDDLE = 195 };
    if (!turns && tick <= MIDDLE) tick = fmin(tick, 145);
    if (!turns && tick > MIDDLE) tick = fmax(tick, 245);
    int32_t number = (int32_t)lround((tick - flip_way[0].at) / flip_step()) - 1;
    gptr s = number >= 0 && number < JAGUAR_FLIPS ? sprite_at(side, JAGUAR_WAYS + number) : 0;
    return s ? s : move_sprite(m, FLIP_A);
}

/* The pictures from where Jaguar is in its jump now to where it will be in the next frame: see draw_jumping in animate.c. */
static void flip_steps(gptr har, gptr m) {
    enum { FORWARD = 1, BACK = 0x80, FIRST = 20, PER_PIXEL = 10 };
    uint32_t side = har_side(har);
    bool forward = U8(har + HAR_JUMP_FLAGS + 1) & FORWARD, turns = forward || U8(har + HAR_JUMP_FLAGS) & BACK;
    double speed = I32(har + HAR_SPEED_Y) / 256.0, next = speed + I32(har + HAR_GRAVITY) / 256.0;
    now[side].steps = MOST_STEPS, now[side].upright = true;
    for (int32_t i = 0; i < MOST_STEPS; i++) {
        double then = speed + (next - speed) * i / MOST_STEPS;
        now[side].pictures[i] = flip_at(m, side, ((forward ? then : -then) + FIRST) * PER_PIXEL, turns);
    }
}

/* The same for a tick of an attack. */
static void attack_steps(gptr m, uint32_t side, int32_t number, int32_t tick) {
    now[side].steps = moves[side][number].steps[tick];
    for (uint32_t i = 0; i < now[side].steps; i++) {
        gptr s = sprite_at(side, moves[side][number].shown[tick][i]);
        now[side].pictures[i] = s ? s : move_sprite(m, U16(m + MOVE_FLAGS) & 0x1F);
    }
}

/* What the window shows instead of the pose of the robot's move `m`, which is drawn now; 0 = nothing else. */
gptr jaguar_picture(gptr har, gptr m) {
    uint32_t side = har_side(har);
    bool jumps = m == MOVE(har, STATE_JUMP) && U8(har + HAR_STATE) == STATE_JUMP;
    int32_t number = 0, tick = jumps ? I32(har + HAR_SPEED_Y) : I32(har + HAR_TICK);
    gptr last = now[side].move && now[side].steps ? now[side].pictures[now[side].steps - 1] : 0;
    bool stands_still = last && now[side].move == m && now[side].tick == tick;
    now[side].steps = 0, now[side].upright = false, now[side].move = 0;
    if (!sprites[side] || !flips_over[side]) return held_picture(har, m);
    while (number < ATTACKS && (m != MOVE(har, kinds[number].move) || tick < 0 || tick >= moves[side][number].ticks)) number++;
    if (!jumps && number == ATTACKS) return held_picture(har, m);
    if (jumps) flip_steps(har, m);
    else attack_steps(m, side, number, tick);
    now[side].move = m, now[side].tick = tick;
    if (stands_still) now[side].steps = 1, now[side].pictures[0] = last;                /* a hit holds it for some frames: it doesn't begin anew */
    return now[side].pictures[0];
}

/* So many pictures are shown one after the other in the time of this frame, */
uint32_t jaguar_steps(uint32_t side) { return now[side].steps; }
/* and these are they. The first one, number 0, is that of jaguar_picture. */
gptr jaguar_later(uint32_t side, uint32_t step) { return step < now[side].steps ? now[side].pictures[step] : 0; }
/* They aren't to be mirrored or upside down when the script says so. */
bool jaguar_upright(uint32_t side) { return now[side].upright; }

/* One of these moves goes on, also while it shows the game's own poses. */
bool jaguar_goes_on(gptr har) {
    uint32_t side = har_side(har), state = U8(har + HAR_STATE);
    if (flips_over[side] && state == STATE_JUMP) return true;
    for (int32_t i = 0; i < ATTACKS; i++)
        if (state == kinds[i].move && I32(har + HAR_TICK) < moves[side][i].ticks) return true;
    return false;
}

/* All that a player's robot has, by number: Jaguar's own pictures, and those of any robot in the suplex. 0 = there is none with this number. */
gptr jaguar_sprite(uint32_t side, uint32_t i) {
    if (i >= JAGUAR_PICTURES) return held_sprites[side] && i < JAGUAR_SPRITES ? held_sprites[side] + (i - JAGUAR_PICTURES) * 0x10 : 0;
    return I16(U32(g_player1 + 4 * side) + HAR_MODEL) == JAGUAR && sprites[side] ? sprites[side] + i * 0x10 : 0;
}
