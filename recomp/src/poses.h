/* A picture between each two poses of Jaguar's scrap and destruction moves and of its overhead throw, and what other files have for the window (poses.c). Not part of the
   original. */
#pragma once
#include "flail.h"
#include "guest.h"

void poses_prepare(gptr har);
gptr poses_picture(gptr har, gptr m);
bool poses_wanted(void);
bool poses_there(void);
uint32_t poses_steps(uint32_t side);
gptr poses_later(uint32_t side, uint32_t step);
bool poses_upright(uint32_t side);
gptr poses_sprite(uint32_t side, uint32_t i);
enum { OTHER_SPRITES = 390, POSES_SPRITES = OTHER_SPRITES + FLAIL_SPRITES };         /* the numbers are all smaller; Flail's come last */
struct point poses_held_place(uint32_t side, struct point p);

/* For the pictures that are made: the room for one, around the robot's place, 0 where there is nothing. */
enum { PICTURE_LEFT = -82, PICTURE_TOP = -105, PICTURE_WIDTH = 168, PICTURE_HEIGHT = 125 };
typedef uint8_t pose_picture[PICTURE_HEIGHT][PICTURE_WIDTH];
void picture_read(gptr sprite, pose_picture p);
bool picture_ends_at(pose_picture p, int32_t x, int32_t y, int32_t dx, int32_t dy, int32_t reach);
void picture_remove_specks(pose_picture p);
