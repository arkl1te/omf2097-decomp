/* Pictures between two poses of a robot, made of its parts (between.c). For victory.c, katana.c, flail.c, jaguar.c, limbs.c and shadow_robot.c. Not part of
   the original. */
#pragma once
#include "guest.h"
#include "points.h"
#include "poses.h"

enum { MOST_JOINTS = 45, MOST_PARTS = 40 };
enum { PART_BLUE = 1, PART_ORANGE = 2, PART_GRAY = 4 };  /* the three colours of a robot, as they are named here */

/* A stiff part: a stick with two joints, or a plate with three. */
struct shape {
    uint8_t count, joints[3];           /* of a stick, the third is the end of something that sticks out from its middle; 0 = nothing does */
    double width;                       /* how far it goes beyond them */
    uint8_t colors;                     /* what it can have of PART_BLUE and so on; 0 = all */
};
/* One of the robot's own pictures. */
struct body {
    pose_picture picture, parts;        /* and which part each pixel belongs to: 0 = none, else 1 more than its number */
    struct point joints[MOST_JOINTS];
};
/* Where a part is taken from. Where another part covers it there, it is taken from `other`, unless that is NOWHERE. */
enum { NOWHERE = -1 };
struct piece { uint8_t shape; int8_t from, other; };

/* Where a pixel of such a picture is from: one of `bodies`, and the pixel there. */
struct origin { int8_t body; uint8_t x, y; };           /* body: NOWHERE = it only fills a gap */
typedef struct origin picture_origins[PICTURE_HEIGHT][PICTURE_WIDTH];

void body_parts_find(struct body *body, const struct shape *shapes, int32_t count, uint64_t unseen, double *reach);
void picture_between(const struct shape *shapes, const struct piece *pieces, int32_t count, const struct body *bodies, const struct point *j,
                     const double *reach, pose_picture result);
void picture_between_from(const struct shape *shapes, const struct piece *pieces, int32_t count, const struct body *bodies, const struct point *j,
                          const double *reach, pose_picture result, struct origin (*origins)[PICTURE_WIDTH]);
void make_all(void (*make)(int32_t), int32_t count);
