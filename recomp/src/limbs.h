/* Pictures between two poses of a robot whose limbs are known (limbs.c). For jaguar.c. Not part of the original. */
#pragma once
#include "between.h"

/* The robot stands in a T, facing the viewer: x goes to the right, y up from the ground, z to the viewer. All sizes are tenths of a pixel. */
enum { BOX_CORNERS = 8, MOST_CORNERS = 12, LIMB_TURNS = 15, POSE_NUMBERS = 3 + 3 * LIMB_TURNS };
struct box {
    int8_t on, turn;                    /* which box before it it hangs on, and which of a pose's turns is its own; NOWHERE = none, it goes along */
    int8_t mirrors;                     /* it is this box on the other side of the robot; NOWHERE = it is given below */
    uint8_t colors;                     /* what it can have of PART_BLUE and so on: joints have the first of the robot's colours, its emblem and eyes the second */
    bool whole;                         /* so small or full of details that it is always taken from one sprite, and never mixed of two */
    int16_t pivot[3];                   /* what it turns around */
    uint8_t rings;                      /* four corners each: 2, or 3 if it has a bend */
    int16_t corners[MOST_CORNERS][3];
};
struct view_of { double scale, tilt, distance, height; };              /* how the game's pictures were made: from so far away, in pixels, tilted down by so much */
struct limbs { int32_t count; const struct box *boxes; struct view_of view; };
/* Where the first box is, and how each part is turned against the one it hangs on: the axis, as long as the angle, in thousandths. */
typedef int16_t limb_pose[POSE_NUMBERS];
enum { POSES_BETWEEN = 3, WAY_POSES = POSES_BETWEEN + 2 };             /* the way from one pose to the next goes through so many others, at equal times */
struct known_pose { int16_t x, y, width, height; limb_pose limbs; };           /* with the box that its sprite has */

struct moving;                          /* a robot on the way from one pose to another */
struct moving *moving_new(const struct limbs *limbs, const pose_picture from, const pose_picture to, const limb_pose *poses[WAY_POSES]);
bool moving_picture(const struct moving *m, double t, pose_picture result, struct origin (*origins)[PICTURE_WIDTH]);
void moving_free(struct moving *m);
