/* Smoother scrap and destruction moves for Katana. Not part of the original.
 *
 * Katana's swords go from one side to the other between two poses. Here there is another picture with each tick of the way: two between most
 * poses. They are made when Katana is loaded, from its stiff parts (between.c). katana_joints.h says where their joints are in each pose.
 * In between, arms and swords swing around the joint they hang from, and everything else goes straight. Each part is taken from the
 * nearer pose, or from one in which it is seen well (`taken`).
 *
 * On some poses there is the trail of a sword. It stays for as long as Katana goes on to the next pose, and gets shorter from its end.
 *
 * The pictures are shown in the last ticks of the first pose. So a move takes as long as before, and each of its own poses comes at the same
 * moment, with its sounds and with what it does to the opponent. Only the window shows them (draw_list_pose), so fights, recordings and
 * network games don't change. */
#include <stdlib.h>

#include "between.h"
#include "har.h"
#include "katana.h"
#include "katana_joints.h"

enum { KATANA = 5, SIDES = 2 };                         /* HAR_MODEL */
enum { WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };
enum { CHANGES = sizeof changes / sizeof *changes, STEPS = 2 /* pictures between two poses */ };
#define TRAIL_SHRINKS 1.5                                /* so much faster than Katana moves: it is gone before the next pose comes */

typedef pose_picture picture;

/* ---- the pictures ------------------------------------------------------------------------------------------- */

static struct body bodies[POSES];
static double reach[PARTS];
static uint8_t trail_left[POSES][HEIGHT][WIDTH];        /* where a trail is: for how much of the way it stays, 1..255 */

/* The trails of a pose, which are not a part of the robot. */
static void trails_find(enum pose_number n) {
    struct body *body = &bodies[n];
    memset(trail_left[n], 0, sizeof trail_left[n]);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++) {
            struct point p = {PICTURE_LEFT + x + 0.5, PICTURE_TOP + y + 0.5};
            double nearest = 0;
            if (body->picture[y][x] / 16 % 3 != 1) continue;                /* they are orange */
            for (int32_t i = 0; i < TRAILS; i++) {
                const struct trail *t = &poses[n].trails[i];
                double whole = 0, before = 0;
                for (int32_t k = 0; k + 1 < t->count; k++) whole += length(minus(t->corners[k + 1], t->corners[k]));
                for (int32_t k = 0; k + 1 < t->count; k++) {
                    struct point a = t->corners[k], way = minus(t->corners[k + 1], a);
                    double d = from_line(p, a, t->corners[k + 1]) - t->width, along = fmax(0, fmin(1, dot(minus(p, a), way) / dot(way, way)));
                    if (d < nearest) nearest = d, trail_left[n][y][x] = (uint8_t)(1 + 254 * (before + along * length(way)) / whole);
                    before += length(way);
                }
            }
        }
}

/* Find out what belongs to what in all poses, whose pictures are in `bodies`. */
static void bodies_prepare(void) {
    static picture whole;
    memset(reach, 0, sizeof reach);
    for (int32_t n = 0; n < POSES; n++) {
        struct body *body = &bodies[n];
        memcpy(body->joints, poses[n].joints, sizeof poses[n].joints);
        trails_find(n);
        memcpy(whole, body->picture, sizeof whole);
        for (int32_t y = 0; y < HEIGHT; y++)
            for (int32_t x = 0; x < WIDTH; x++)
                if (trail_left[n][y][x]) body->picture[y][x] = 0;
        body_parts_find(body, shapes, PARTS, poses[n].hidden, reach);
        memcpy(body->picture, whole, sizeof whole);
    }
}

static struct point part_way(struct point a, struct point b, double t) { return plus(a, times(minus(b, a), t)); }

/* Where the joints are when the part `t` of the way from one pose to the next is done. */
static void joints_between(const struct change *change, double t, struct point *j) {
    static const uint8_t chain[][2] = {
        {ELBOW_L, SHOULDER_L}, {WRIST_L, ELBOW_L}, {SWORD_L, WRIST_L}, {TIP_L, WRIST_L}, {GUARD_L, WRIST_L},
        {ELBOW_R, SHOULDER_R}, {WRIST_R, ELBOW_R}, {SWORD_R, WRIST_R}, {TIP_R, WRIST_R}, {GUARD_R, WRIST_R}};
    const struct point *a = poses[change->from].joints, *b = poses[change->to].joints;
    for (int32_t i = 0; i < JOINTS; i++) {
        struct point from = a[i], to = b[i];
        if (from.y == 0 && from.x == 0) from = plus(to, minus(a[NECK], b[NECK]));
        if (to.y == 0 && to.x == 0) to = plus(from, minus(b[NECK], a[NECK]));
        j[i] = part_way(from, to, t);
    }
    for (uint32_t i = 0; i < sizeof chain / sizeof *chain; i++) {
        int32_t to = chain[i][0], from = chain[i][1];
        if (change->straight && to == WRIST_R) continue;
        j[to] = swing_part(j[from], minus(a[to], a[from]), minus(b[to], b[from]), t);
    }
}

/* From where a part is taken when `nearer` is the pose that is less far away. */
static struct piece piece_of(const struct change *change, uint8_t part, int32_t nearer) {
    int32_t farther = change->from + change->to - nearer;
    bool near = !(poses[nearer].hidden & BIT(part)), far = !(poses[farther].hidden & BIT(part));
    for (uint32_t i = 0; i < sizeof change->taken / sizeof *change->taken; i++)
        if (part && change->taken[i].part == part) return (struct piece){part, (int8_t)change->taken[i].pose, NOWHERE};
    return (struct piece){part, (int8_t)(near ? nearer : far && !(COMES_OUT & BIT(part)) ? farther : NOWHERE), near && far ? (int8_t)farther : NOWHERE};
}

static void way_make(const struct change *change, double t, picture result) {
    struct point j[JOINTS];
    struct piece pieces[PARTS];
    int32_t count = 0;
    joints_between(change, t, j);
    for (int32_t i = 0; i < PARTS; i++) {
        pieces[count] = piece_of(change, change->behind ? in_order_behind[i] : in_order[i], t < 0.5 ? change->from : change->to);
        if (pieces[count].from != NOWHERE) count++;
    }
    picture_between(shapes, pieces, count, bodies, j, reach, result);
    for (int32_t y = 0; y < HEIGHT; y++)
        for (int32_t x = 0; x < WIDTH; x++)
            if (trail_left[change->from][y][x] > 255 * t * TRAIL_SHRINKS) result[y][x] = bodies[change->from].picture[y][x];
}

/* ---- when they are shown ------------------------------------------------------------------------------------ */

enum { MOST_MOVES = 2, MOST_TICKS = 200 };
static gptr sprites[SIDES];             /* KATANA_SPRITES of them for each player, whose robots have colours of their own; made once and kept */
static struct {
    uint8_t move;                       /* 0 = none */
    int32_t ticks;                      /* the length of its script */
    uint8_t shown[MOST_TICKS];          /* 1 more than the number of the picture to show at this tick, 0 = the pose itself */
} moves[SIDES][MOST_MOVES];
_Static_assert(KATANA_SPRITES == CHANGES * STEPS, "the number of pictures");

static gptr move_sprite(gptr m, uint32_t i) { return m + 0x0C + i * 0x10; }

static bool are_the_poses(gptr m) {
    if (U8(m + 0x0A) != POSES) return false;
    for (uint32_t i = 0; i < POSES; i++) {
        gptr s = move_sprite(m, i);
        if (!U32(s + SPRITE_DATA) || I16(s + SPRITE_X) != poses[i].x || I16(s + SPRITE_Y) != poses[i].y ||
            I16(s + SPRITE_WIDTH) != poses[i].width || I16(s + SPRITE_HEIGHT) != poses[i].height) return false;
    }
    return true;
}

static void make_sprites(gptr m, uint32_t side) {
    static picture between;
    if (sprites[side]) return;
    sprites[side] = mem_alloc(KATANA_SPRITES * 0x10);
    if (!sprites[side]) return;
    memset(mem + sprites[side], 0, KATANA_SPRITES * 0x10);
    for (uint32_t i = 0; i < POSES; i++) picture_read(move_sprite(m, i), bodies[i].picture);
    bodies_prepare();
    for (uint32_t i = 0; i < KATANA_SPRITES; i++) {
        way_make(&changes[i / STEPS], (i % STEPS + 1.0) / (STEPS + 1), between);
        sprite_from_pixels(sprites[side] + i * 0x10, between[0], WIDTH, PICTURE_LEFT, PICTURE_TOP, WIDTH, HEIGHT);
    }
}

/* Find out from a script (letters for the poses, with a number of ticks behind each) when to show which picture: one with each of the
   last ticks of a pose, whose first tick always shows the pose itself. */
static bool script_read(gptr m, uint8_t *shown, int32_t *ticks) {
    enum { MOST = 40 };
    int32_t numbers[MOST], lengths[MOST], count = 0;
    for (const char *c = gstr(U32(m + MOVE_SCRIPT)); *c; c++) {
        if (*c < 'A' || *c > 'Z') continue;
        if (count == MOST) return false;
        numbers[count] = *c - 'A';
        lengths[count++] = atoi(c + 1);
    }
    *ticks = 0;
    for (int32_t i = 0; i < count; i++) {
        int32_t change = -1, steps = lengths[i] > STEPS ? STEPS : lengths[i] - 1;
        for (int32_t k = 0; k < CHANGES && i + 1 < count; k++)
            if (changes[k].from == numbers[i] && changes[k].to == numbers[i + 1]) change = k;
        for (int32_t k = 0; k < lengths[i]; k++) {
            int32_t step = k - (lengths[i] - steps);
            if (*ticks == MOST_TICKS) return false;
            shown[(*ticks)++] = (uint8_t)(change < 0 || step < 0 ? 0 : 1 + change * STEPS + step);
        }
    }
    return true;
}

/* A robot has just been loaded. */
void katana_prepare(gptr har) {
    uint32_t side = har_side(har), count = 0;
    memset(moves[side], 0, sizeof moves[side]);
    if (I16(har + HAR_MODEL) != KATANA) return;
    for (uint32_t i = FIRST_ATTACK; i < MOVES && count < MOST_MOVES; i++) {
        gptr m = MOVE(har, i);
        if ((move_category(m) != CAT_SCRAP && move_category(m) != CAT_DESTRUCTION) || !are_the_poses(m)) continue;
        if (!script_read(m, moves[side][count].shown, &moves[side][count].ticks)) continue;
        make_sprites(m, side);
        if (sprites[side]) moves[side][count++].move = (uint8_t)i;
    }
}

/* What the window shows instead of the pose of the robot's move `m`, which is drawn now; 0 = nothing else. */
gptr katana_picture(gptr har, gptr m) {
    uint32_t side = har_side(har);
    int32_t tick = I32(har + HAR_TICK);
    for (uint32_t i = 0; i < MOST_MOVES; i++) {
        if (!moves[side][i].move || m != MOVE(har, moves[side][i].move) || tick < 0 || tick >= moves[side][i].ticks) continue;
        int32_t shown = moves[side][i].shown[tick] - 1;
        if (shown >= 0 && changes[shown / STEPS].from == (U16(m + MOVE_FLAGS) & 0x1F)) return sprites[side] + (uint32_t)shown * 0x10;
    }
    return 0;
}

/* The picture number `i` of those that a player's Katana has; 0 = there is none with this number. */
gptr katana_sprite(uint32_t side, uint32_t i) {
    return I16(U32(g_player1 + 4 * side) + HAR_MODEL) == KATANA && sprites[side] && i < KATANA_SPRITES ? sprites[side] + i * 0x10 : 0;
}
