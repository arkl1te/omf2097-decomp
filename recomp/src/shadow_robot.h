/* Pictures between the poses of the robot Shadow's walk, strong crouching punch, sweep and standing kick (shadow_robot.c). Not part of the original. Not
   to be confused with the shadows on the ground (shadows.c). */
#pragma once
#include "guest.h"

enum { SHADOW_PICTURES = 176 };         /* of a player: see shadow_robot_sprite */

void shadow_robot_prepare(gptr har);
gptr shadow_robot_picture(gptr har, gptr m);
uint32_t shadow_robot_steps(uint32_t side);
gptr shadow_robot_later(uint32_t side, uint32_t step);
bool shadow_robot_goes_on(gptr har);
gptr shadow_robot_sprite(uint32_t side, uint32_t i);
