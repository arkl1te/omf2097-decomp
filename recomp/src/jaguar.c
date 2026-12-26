/* Smoother suplex, strong crouching punch, roundhouse kick, sweep and jump for Jaguar. Not part of the original.
 *
 * The four attacks go through five to eleven poses, and each is there for one to four ticks, only the arm stretched out in the punch for six. Here there are
 * other pictures on the way from one pose to the next, in the punch and the kicks more than one with each tick, one after the other while the window waits for
 * the next frame (jaguar_steps). They are made when Jaguar is loaded.
 *
 * The punch and the kicks turn Jaguar's body around, so that other sides of it come into view, and swing arms and legs towards the viewer and away. Their
 * pictures are made of the two poses before and after them, whose pixels go along with the limbs that they are on (limbs.c). jaguar_body.h says how these are
 * turned in each pose. In the suplex and the jump Jaguar is seen from the side and tips over by up to a quarter from one pose to the next. There the pictures
 * are made from its stiff parts (between.c), and jaguar_joints.h says where their joints are in each pose. In between everything swings around the joint it
 * hangs from. Only the legs go straight in the suplex, as the feet stay on the ground.
 *
 * In a jump forwards or back Jaguar turns over in the air. The game chooses the pose by how fast it rises or falls, and skips some if that changes quickly,
 * which depends on the pilot. Here that way is cut into many small steps (flip_make), and in each frame the window goes on to where Jaguar will be in the next.
 *
 * In the suplex the game shows the opponent in only three positions, 40 to 100 degrees apart. In the ticks between them they are turned on around
 * their middle, which goes on a curve over Jaguar (turned.c). As this only needs the middle of each picture, it works for every robot.
 *
 * Each pose comes at the same moment as before, with its sounds and with what it does to the opponent. Only the window shows these pictures
 * (draw_list_pose), so fights, recordings and network games don't change. */
#include <stdio.h>
#include <stdlib.h>

#include "between.h"
#include "flail.h"
#include "har.h"
#include "jaguar.h"
#include "jaguar_body.h"
#include "jaguar_joints.h"
#include "turned.h"

enum { JAGUAR = 0, SIDES = 2 };                         /* HAR_MODEL */
enum { WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };
enum { MOST_POSES = 13, MOST_TICKS = 40, MOST_STEPS = 4 /* pictures in a frame */ };

typedef pose_picture picture;

/* The moves. While Jaguar holds pose E in the first two, it only leaves it in the last `leaves` ticks: in the suplex the opponent hits the ground
   then, and stays for a moment. */
enum { SUPLEX, PUNCH, KICK, SWEEP, ATTACKS, FLIP = ATTACKS, KINDS };
enum { POSE_E = 4, ALWAYS = 99 };
enum { THEN_STANDS = 1, THEN_CROUCHES = 2 };            /* what comes after the last pose, if it is on the way there: as poses of their own, with the next numbers */
static const struct kind {
    uint8_t move, sprites, leaves, quick /* so many pictures with each tick, at least */, then;
    const struct pose *pose;            /* where the joints are in each, */
    const struct known_pose *known;     /* or how the limbs are turned, */
    const limb_pose (*between)[POSES_BETWEEN];          /* and how on the way to each from the one before it, or from the last one if it is one of `then` */
} kinds[KINDS] = {
    [SUPLEX] = {20, 5, 2, 1, 0, suplex_poses, 0, 0},
    [PUNCH] = {32, 5, 3, 2, 0, 0, punch_limbs, punch_ways},
    [KICK] = {24, 8, ALWAYS, 2, THEN_STANDS, 0, kick_limbs, kick_ways},
    [SWEEP] = {33, 11, ALWAYS, 2, THEN_STANDS | THEN_CROUCHES, 0, sweep_limbs, sweep_ways},
    [FLIP] = {STATE_JUMP, 8, ALWAYS, 1, 0, flip_poses, 0, 0},
};
#define FLIP_SCRIPT "A120-B20-C10-D10-E10-F10-G10-rfE10-rfF10-rfG10-rfH10-D10-C10-B20-A120"
_Static_assert((int)MOST_POSES >= (int)FLIP_POSES, "MOST_POSES");
enum { FLIP_LIFT = 40 };        /* its feet are below the robot's place, so for the pictures all is so much higher */

/* ---- the pictures of Jaguar --------------------------------------------------------------------------------- */

/* The way from one pose to a later one in the file, of which `part`/`parts` are done. */
struct way { uint8_t kind, from, to, part, parts; };
static struct way ways[JAGUAR_WAYS];
static int32_t way_count;
static bool ways_made;
static struct body bodies[KINDS][MOST_POSES];           /* without joints where the limbs are known instead */
enum { MOST_CHANGES = 40 };
static struct change { uint8_t kind, from, to; struct moving *moving; } changes[MOST_CHANGES];         /* those from one pose to another with known limbs */
static int32_t change_count;
static double reach[KINDS][PARTS];
static picture made[JAGUAR_WAYS], flips[JAGUAR_FLIPS];
static bool is_made[JAGUAR_WAYS];       /* if not, the pose itself is shown */
static picture_origins origins[JAGUAR_PICTURES];        /* where the pixels of them are from, for the dents: see jaguar_origin */
static struct point flip_moves[FLIP_KEYS];              /* so far from where the game has it, see flip_center */

static uint32_t hidden_in(int32_t kind, int32_t pose) { return kinds[kind].pose[pose < kinds[kind].sprites ? pose : pose - FLIP_TURNED_E + FLIP_E].hidden; }

/* Where the joints are then. */
static void joints_between(int32_t kind, int32_t one, int32_t other, double t, struct point *j) {
    const struct point *a = bodies[kind][one].joints, *b = bodies[kind][other].joints;
    const int32_t swinging = kind == FLIP ? CHAIN : CHAIN - LEGS_OF_CHAIN;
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

/* Each part is taken from the nearer pose, or from the other one if it can't be seen there. What only another part covers there is taken from the other
   one, too. */
static struct piece piece_of(int32_t kind, int32_t from, int32_t to, double t, uint8_t part) {
    const int32_t nearer = t <= 0.5 ? from : to, farther = from + to - nearer;
    const bool near = !(hidden_in(kind, nearer) & BIT(part)), far = !(hidden_in(kind, farther) & BIT(part));
    return (struct piece){part, (int8_t)(near ? nearer : far ? farther : NOWHERE), near && far ? (int8_t)farther : NOWHERE};
}

static void picture_of(int32_t kind, int32_t from, int32_t to, double t, const struct point *j, picture result, struct origin (*from_where)[WIDTH]) {
    struct piece pieces[PARTS];
    int32_t count = 0;
    for (int32_t i = 0; i < PARTS; i++) {
        pieces[count] = piece_of(kind, from, to, t, in_order[i]);
        if (pieces[count].from != NOWHERE) count++;
    }
    picture_between_from(shapes, pieces, count, bodies[kind], j, reach[kind], result, from_where);
}

/* The number of a change from one pose to another; -1 = it isn't there. */
static int32_t change_find(const struct way *w) {
    int32_t i = change_count - 1;
    while (i >= 0 && (changes[i].kind != w->kind || changes[i].from != w->from || changes[i].to != w->to)) i--;
    return i;
}
static const struct known_pose *known_pose(const struct kind *kind, int32_t pose) {
    return pose < kind->sprites ? &kind->known[pose] : pose == kind->sprites ? stand_limbs : crouch_limbs;
}
static void change_make(int32_t number) {
    struct change *c = &changes[number];
    const struct kind *kind = &kinds[c->kind];
    if (c->to != c->from + 1 && (c->from != kind->sprites - 1 || c->to < kind->sprites)) return;            /* the script goes another way */
    const limb_pose *poses[WAY_POSES] = {&known_pose(kind, c->from)->limbs};
    for (int32_t i = 0; i < POSES_BETWEEN; i++) poses[i + 1] = &kind->between[c->to - 1][i];
    poses[WAY_POSES - 1] = &known_pose(kind, c->to)->limbs;
    c->moving = moving_new(&jaguar_limbs, bodies[c->kind][c->from].picture, bodies[c->kind][c->to].picture, poses);
}

static void way_make(int32_t number) {
    const struct way *w = &ways[number];
    const double t = (double)w->part / w->parts;
    struct point j[JOINTS];
    if (kinds[w->kind].pose) {
        joints_between(w->kind, w->from, w->to, t, j);
        picture_of(w->kind, w->from, w->to, t, j, made[number], origins[number]);
        is_made[number] = true;
        return;
    }
    const int32_t change = change_find(w);
    is_made[number] = change >= 0 && changes[change].moving && moving_picture(changes[change].moving, t, made[number], origins[number]);
    if (!is_made[number]) return;
    for (int32_t i = 0; i < WIDTH * HEIGHT; i++) {
        struct origin *o = &origins[number][i / WIDTH][i % WIDTH];
        if (o->body != NOWHERE) o->body = (int8_t)(o->body ? w->to : w->from);
    }
}

/* All of them. */
static void ways_make(void) {
    change_count = 0;
    for (int32_t i = 0; i < way_count; i++)
        if (!kinds[ways[i].kind].pose && change_find(&ways[i]) < 0 && change_count < MOST_CHANGES)
            changes[change_count++] = (struct change){ways[i].kind, ways[i].from, ways[i].to, 0};
    make_all(change_make, change_count);
    make_all(way_make, way_count);
    for (int32_t i = 0; i < change_count; i++) moving_free(changes[i].moving);
    change_count = 0;
    ways_made = true;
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
    picture_of(FLIP, flip_way[i].pose, flip_way[i + 1].pose, t, j, flips[number], origins[JAGUAR_WAYS + number]);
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

/* The number of a way, which is new if it isn't known yet; -1 = there is no room, or the pictures have already been made. */
static int32_t way_find(int32_t kind, int32_t from, int32_t to, int32_t part, int32_t parts) {
    if (from > to) {
        int32_t before = from;
        from = to, to = before, part = parts - part;
    }
    for (int32_t n = 2; n <= part; n++)
        while (part % n == 0 && parts % n == 0) part /= n, parts /= n;
    const struct way w = {(uint8_t)kind, (uint8_t)from, (uint8_t)to, (uint8_t)part, (uint8_t)parts};
    for (int32_t i = 0; i < way_count; i++)
        if (!memcmp(&ways[i], &w, sizeof w)) return i;
    if (way_count == JAGUAR_WAYS || ways_made) return -1;
    ways[way_count] = w;
    return way_count++;
}

/* ---- when they are shown ------------------------------------------------------------------------------------ */

static gptr sprites[SIDES];             /* JAGUAR_PICTURES of them for each player, whose robots have colours of their own; made once and kept */
enum { MOST_LETTERS = 160 };
static struct timetable {               /* of a move */
    char script[MOST_LETTERS];          /* the one that it is for */
    int32_t ticks;                      /* its length; 0 = only the original's poses are shown */
    uint8_t steps[MOST_TICKS];          /* so many pictures one after the other in the time of the frame, */
    int16_t shown[MOST_TICKS][MOST_STEPS];              /* and their numbers; -1 = the pose itself */
    int16_t crouching[MOST_TICKS][MOST_STEPS];          /* the same if Jaguar will crouch then */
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

static gptr pose_sprite(gptr har, const struct kind *kind, int32_t pose) {
    if (pose < kind->sprites) return move_sprite(MOVE(har, kind->move), (uint32_t)pose);
    return move_sprite(MOVE(har, pose == kind->sprites ? STATE_STAND : STATE_CROUCH), 0);
}
static int32_t poses_of(const struct kind *kind) { return kind->sprites + (kind->then & THEN_STANDS ? 1 : 0) + (kind->then & THEN_CROUCHES ? 1 : 0); }

static bool are_the_poses(gptr har, const struct kind *kind) {
    if (U8(MOVE(har, kind->move) + 0x0A) != kind->sprites) return false;
    for (int32_t i = 0; i < poses_of(kind); i++) {
        const gptr s = pose_sprite(har, kind, i);
        const int16_t x = I16(s + SPRITE_X), y = I16(s + SPRITE_Y), width = I16(s + SPRITE_WIDTH), height = I16(s + SPRITE_HEIGHT);
        const struct pose *p = kind->pose ? &kind->pose[i] : 0;
        const struct known_pose *k = kind->known ? known_pose(kind, i) : 0;
        if (!U32(s + SPRITE_DATA)) return false;
        if (p && (x != p->x || y != p->y || width != p->width || height != p->height)) return false;
        if (k && (x != k->x || y != k->y || width != k->width || height != k->height)) return false;
    }
    return true;
}

/* Find out from a script (letters for the poses, with a number of ticks behind each) when to show which picture. */
static void script_read(const char *script, int32_t number, struct timetable *t) {
    enum { MOST = 16 };
    const struct kind *kind = &kinds[number];
    int32_t letters[MOST], lengths[MOST], count = 0, ticks = 0;
    memset(t, 0, sizeof *t);
    snprintf(t->script, sizeof t->script, "%s", script);
    for (const char *c = script; *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        const int32_t length = atoi(c + 1);
        if (count == MOST || *c - 'A' >= kind->sprites) return;
        if (length) letters[count] = *c - 'A', lengths[count++] = length;
    }
    for (int32_t i = 0; i < count; i++) {
        const bool last = i + 1 == count;
        const int32_t next = last ? kind->sprites : letters[i + 1], crouches = !last ? next : kind->then & THEN_CROUCHES ? kind->sprites + 1 : -1;
        const bool goes = last ? kind->then & THEN_STANDS : letters[i] != next;
        int32_t way = lengths[i] - 1;           /* so many ticks of the pose are on the way to the next one */
        if (letters[i] == POSE_E && way > kind->leaves) way = kind->leaves;
        for (int32_t k = 0; k < lengths[i]; k++, ticks++) {
            int32_t tick = k - (lengths[i] - 1 - way), steps = kind->quick * (lengths[i] <= kind->quick ? 2 : 1);
            if (ticks == MOST_TICKS) return;
            if (!goes || tick < 0) steps = 1;
            t->steps[ticks] = (uint8_t)steps;
            for (int32_t step = 0; step < MOST_STEPS; step++) {
                const int32_t part = tick * steps + step, parts = (way + 1) * steps;
                const bool between = goes && tick >= 0 && step < steps && part > 0;
                t->shown[ticks][step] = (int16_t)(between ? way_find(number, letters[i], next, part, parts) : -1);
                t->crouching[ticks][step] = (int16_t)(between && crouches >= 0 ? way_find(number, letters[i], crouches, part, parts) : -1);
            }
        }
    }
    t->ticks = ticks;
}

/* The game chooses the script of a punch or kick when the fight begins, after the robot was loaded: in a tournament by how fast the pilot's arms and legs are
   (har_prepare_moves). These are the others that it may have. */
enum { OTHER_SCRIPTS = 11 };
static const char *other_script(gptr m, uint32_t i) {
    enum { EXTRA = 0x1A0 };                             /* see ANIM_EXTRA in anim.c */
    const gptr s = U32(m + EXTRA + 4 * i);
    return s ? gstr(s) : "";
}
/* When to show which picture in a move, by the script that it has now. */
static const struct timetable *timetable(gptr har, int32_t number) {
    const uint32_t side = har_side(har);
    struct timetable *t = &moves[side][number];
    const char *script = gstr(U32(MOVE(har, kinds[number].move) + MOVE_SCRIPT));
    if (flips_over[side] && strncmp(script, t->script, sizeof t->script - 1)) script_read(script, number, t);
    return t;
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
        for (int32_t i = 0; i < poses_of(&kinds[kind]); i++) {
            const struct pose *p = kinds[kind].pose ? &kinds[kind].pose[i] : 0;
            struct body *body = &bodies[kind][i];
            const int32_t lift = kind == FLIP ? FLIP_LIFT : 0;
            picture_read_lifted(pose_sprite(har, &kinds[kind], i), lift, body->picture);
            if (!p) continue;
            for (int32_t k = 0; k < JOINTS; k++) {
                body->joints[k] = p->joints[k];
                if (lift) body->joints[k].y -= lift;
            }
            body_parts_find(body, shapes, PARTS, p->hidden, reach[kind]);
        }
    for (int32_t i = FLIP_TURNED_E; i < FLIP_POSES; i++) body_turn(&bodies[FLIP][i - FLIP_TURNED_E + FLIP_E], &bodies[FLIP][i]);
    flip_center();
}

static void make_sprites(gptr har, uint32_t side) {
    if (sprites[side]) return;
    sprites[side] = mem_alloc(JAGUAR_PICTURES * 0x10);
    if (!sprites[side]) return;
    memset(mem + sprites[side], 0, JAGUAR_PICTURES * 0x10);
    bodies_make(har);
    ways_make();
    make_all(flip_make, JAGUAR_FLIPS);
    for (int32_t i = 0; i < way_count; i++)
        if (is_made[i]) sprite_from_pixels(sprites[side] + (uint32_t)i * 0x10, made[i][0], WIDTH, PICTURE_LEFT, PICTURE_TOP, WIDTH, HEIGHT);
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
        static struct timetable other;
        const gptr m = MOVE(har, kinds[i].move);
        const char *script = gstr(U32(m + MOVE_SCRIPT));
        bool known = are_the_poses(har, &kinds[i]);
        if (known && i == FLIP) known = !strcmp(script, FLIP_SCRIPT);
        if (known && i != FLIP) script_read(script, i, &moves[side][i]), known = moves[side][i].ticks;
        if (!known) {
            memset(moves[side], 0, sizeof moves[side]);
            return;
        }
        for (uint32_t k = 0; i != FLIP && k < OTHER_SCRIPTS; k++) script_read(other_script(m, k), i, &other);          /* their pictures are made, too */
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
static void attack_steps(gptr har, gptr m, const struct timetable *t, int32_t tick) {
    const uint32_t side = har_side(har), direction = U8(har + HAR_DIRECTION);
    const bool crouches = direction >= 4 && direction <= 6;             /* as in end_move in tick.c */
    const int16_t *shown = crouches ? t->crouching[tick] : t->shown[tick];
    now[side].steps = t->steps[tick];
    for (uint32_t i = 0; i < now[side].steps; i++) {
        gptr s = sprite_at(side, shown[i]);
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
    while (number < ATTACKS && m != MOVE(har, kinds[number].move)) number++;
    const struct timetable *t = number < ATTACKS ? timetable(har, number) : 0;
    if (!jumps && (!t || tick < 0 || tick >= t->ticks)) return held_picture(har, m);
    if (jumps) flip_steps(har, m);
    else attack_steps(har, m, t, tick);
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
        if (state == kinds[i].move && I32(har + HAR_TICK) < timetable(har, i)->ticks) return true;
    return false;
}

/* All that a player's robot has, by number: Jaguar's own pictures, and those of any robot in the suplex. 0 = there is none with this number. */
gptr jaguar_sprite(uint32_t side, uint32_t i) {
    if (i >= JAGUAR_PICTURES) return held_sprites[side] && i < JAGUAR_SPRITES ? held_sprites[side] + (i - JAGUAR_PICTURES) * 0x10 : 0;
    return I16(U32(g_player1 + 4 * side) + HAR_MODEL) == JAGUAR && sprites[side] ? sprites[side] + i * 0x10 : 0;
}

/* The number of one of these pictures that are made of the game's own ones, or -1. */
int32_t jaguar_made(uint32_t side, gptr sprite) {
    uint32_t i = (sprite - sprites[side]) / 0x10;
    return sprites[side] && sprite >= sprites[side] && i < JAGUAR_PICTURES && I16(U32(g_player1 + 4 * side) + HAR_MODEL) == JAGUAR ? (int32_t)i : -1;
}

/* From which of the game's pictures the pixel (x, y) of the picture `number` is, and from which pixel there. 0 = it only fills a gap. So marks on
   the robot stay on the same places of it. */
gptr jaguar_origin(uint32_t side, int32_t number, int32_t x, int32_t y, int32_t *from_x, int32_t *from_y) {
    const int32_t kind = number < JAGUAR_WAYS ? ways[number].kind : FLIP, lift = kind == FLIP ? FLIP_LIFT : 0;
    const gptr sprite = sprites[side] + (uint32_t)number * 0x10;
    x += I16(sprite + SPRITE_X) - PICTURE_LEFT, y += I16(sprite + SPRITE_Y) - PICTURE_TOP - lift;
    if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) return 0;
    const struct origin *o = &origins[number][y][x];
    if (o->body == NOWHERE) return 0;
    int32_t pose = o->body, u = o->x, v = o->y;
    if (kind == FLIP && pose >= FLIP_TURNED_E) pose += FLIP_E - FLIP_TURNED_E, u = -2 * PICTURE_LEFT - 1 - u, v = -2 * (PICTURE_TOP + FLIP_LIFT) - v;            /* as in body_turn */
    const gptr from = pose_sprite(U32(g_player1 + 4 * side), &kinds[kind], pose);
    *from_x = u + PICTURE_LEFT - I16(from + SPRITE_X), *from_y = v + PICTURE_TOP + lift - I16(from + SPRITE_Y);
    return *from_x >= 0 && *from_y >= 0 && *from_x < I16(from + SPRITE_WIDTH) && *from_y < I16(from + SPRITE_HEIGHT) ? from : 0;
}
