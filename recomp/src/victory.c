/* A smoother way from a destruction to the pose of the winner. Not part of the original.
 *
 * When a robot has destroyed the other one, the game shows it standing for a single frame before its victory pose begins. For most
 * robots both are far from the last pose of the destruction. In that frame the window shows a picture halfway between that pose and
 * the first one of the victory instead. So everything takes as long as before.
 *
 * The picture is made when a robot is loaded, from the robot's stiff parts (between.c). victory_joints.h says where their
 * joints are in both poses; in between they are halfway.
 *
 * Only the window shows the picture (draw_list_pose), so fights, recordings and network games don't change. */
#include <stdlib.h>

#include "between.h"
#include "har.h"
#include "points.h"
#include "poses.h"
#include "victory.h"

enum { SIDES = 2, ROBOTS = 11, WIDTH = PICTURE_WIDTH, HEIGHT = PICTURE_HEIGHT };
enum pose { LAST, VICTORY, POSES };

struct joint {
    struct point at[POSES];
    bool swings;                        /* around the one before it, as arms do; else it goes straight */
};
struct part {
    uint8_t count, joints[3];           /* a stick with two joints, or a plate with three */
    double width;                       /* how far it goes beyond them */
    uint8_t from;                       /* the pose it is taken from */
    bool only_there;                    /* it can't be seen in the other one */
};
struct box { int16_t x, y, width, height; };
struct robot {
    uint8_t move, sprite;               /* what the destruction ends with */
    struct box boxes[POSES];            /* of the two pictures in the file */
    const struct joint *joints;
    const struct part *parts;           /* from the back to the front */
    uint8_t joint_count, part_count;
};
#include "victory_joints.h"

typedef pose_picture picture;

/* ---- the picture in between --------------------------------------------------------------------------------- */

static void picture_make(const struct robot *r, picture pictures[POSES], picture result) {
    static struct body bodies[POSES];
    struct shape shapes[MOST_PARTS];
    struct piece pieces[MOST_PARTS];
    struct point j[MOST_JOINTS];
    double reach[MOST_PARTS] = {0};
    uint64_t unseen[POSES] = {0};
    for (int32_t i = 0; i < r->joint_count; i++) {
        const struct joint *joint = &r->joints[i];
        const struct point *last = r->joints[i].at, *before = i ? r->joints[i - 1].at : 0;
        for (enum pose pose = 0; pose < POSES; pose++) bodies[pose].joints[i] = joint->at[pose];
        j[i] = joint->swings ? swing(j[i - 1], minus(last[LAST], before[LAST]), minus(last[VICTORY], before[VICTORY])) : middle(last[LAST], last[VICTORY]);
    }
    for (int32_t i = 0; i < r->part_count; i++) {
        const struct part *part = &r->parts[i];
        const enum pose other = LAST + VICTORY - part->from;
        shapes[i] = (struct shape){part->count, {part->joints[0], part->joints[1], part->joints[2]}, part->width, 0};
        pieces[i] = (struct piece){(uint8_t)i, (int8_t)part->from, part->only_there ? NOWHERE : (int8_t)other};
        if (part->only_there) unseen[other] |= 1ull << i;
    }
    for (enum pose pose = 0; pose < POSES; pose++) {
        memcpy(bodies[pose].picture, pictures[pose], sizeof(picture));
        body_parts_find(&bodies[pose], shapes, r->part_count, unseen[pose], reach);
    }
    picture_between(shapes, pieces, r->part_count, bodies, j, reach, result);
}

/* ---- when it is shown --------------------------------------------------------------------------------------- */

static gptr sprites[SIDES][ROBOTS];     /* for each player, whose robots have colours of their own; made once and kept */
static struct {
    gptr sprite;                        /* 0 = this robot has none */
    bool ended, left;                   /* the last pose of the destruction has just been drawn, and in which direction */
    bool stands;                        /* the frame after it has been drawn: the robot stands, */
    int32_t idle;                       /* and this was its HAR_IDLE_TIME, which only changes with the next frame */
} winners[SIDES];

static gptr move_sprite(gptr m, uint32_t i) { return m + 0x0C + i * 0x10; }

static bool is_the_picture(gptr m, uint32_t i, const struct box *box) {
    gptr s = move_sprite(m, i);
    return i < U8(m + 0x0A) && U32(s + SPRITE_DATA) && I16(s + SPRITE_X) == box->x && I16(s + SPRITE_Y) == box->y &&
           I16(s + SPRITE_WIDTH) == box->width && I16(s + SPRITE_HEIGHT) == box->height;
}

static const struct robot *robot_of(gptr har) {
    uint32_t model = (uint32_t)I16(har + HAR_MODEL);
    return model < ROBOTS && robots[model].part_count ? &robots[model] : 0;
}

/* A robot has just been loaded. */
void victory_prepare(gptr har) {
    static picture pictures[POSES], between;
    uint32_t side = har_side(har);
    const struct robot *r = robot_of(har);
    memset(&winners[side], 0, sizeof winners[side]);
    if (!FIXED || !r) return;
    gptr last = MOVE(har, r->move), victory = MOVE(har, STATE_WON), *sprite = &sprites[side][I16(har + HAR_MODEL)];
    if (!is_the_picture(last, r->sprite, &r->boxes[LAST]) || !is_the_picture(victory, 0, &r->boxes[VICTORY])) return;
    if (!*sprite) {
        *sprite = mem_alloc(0x10);
        if (!*sprite) return;
        memset(mem + *sprite, 0, 0x10);
        picture_read(move_sprite(last, r->sprite), pictures[LAST]);
        picture_read(move_sprite(victory, 0), pictures[VICTORY]);
        picture_make(r, pictures, between);
        sprite_from_pixels(*sprite, between[0], WIDTH, PICTURE_LEFT, PICTURE_TOP, WIDTH, HEIGHT);
    }
    if (U32(*sprite + SPRITE_DATA)) winners[side].sprite = *sprite;
}

/* What the window shows instead of the pose of the robot's move `m`, which is drawn now; 0 = nothing else. */
gptr victory_picture(gptr har, gptr m) {
    uint32_t side = har_side(har);
    if (!winners[side].sprite) return 0;
    const struct robot *r = robot_of(har);
    bool left = har_faces_left(har);
    int32_t idle = I32(har + HAR_IDLE_TIME);
    if (winners[side].ended && m == MOVE(har, STATE_STAND) && winners[side].left == left && (!winners[side].stands || winners[side].idle == idle)) {
        winners[side].stands = true;
        winners[side].idle = idle;
        return winners[side].sprite;
    }
    winners[side].stands = false;
    winners[side].ended = m == MOVE(har, r->move) && (U16(m + MOVE_FLAGS) & 0x1F) == r->sprite;
    winners[side].left = left;
    return 0;
}

/* The picture that a player's robot has; 0 = none. */
gptr victory_sprite(uint32_t side) { return winners[side].sprite; }
