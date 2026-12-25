/* Pictures between the poses of Jaguar's suplex, strong crouching punch, roundhouse kick, sweep and jump (jaguar.c). Not part of the original. */
#pragma once
#include "guest.h"
#include "points.h"

enum { JAGUAR_WAYS = 130, JAGUAR_FLIPS = 63, JAGUAR_PICTURES = JAGUAR_WAYS + JAGUAR_FLIPS,
       SUPLEX_HOLDS = 14, JAGUAR_SPRITES = JAGUAR_PICTURES + SUPLEX_HOLDS };             /* of a player, at most: see jaguar_sprite */

void jaguar_prepare(gptr har);
gptr jaguar_picture(gptr har, gptr m);
uint32_t jaguar_steps(uint32_t side);
gptr jaguar_later(uint32_t side, uint32_t step);
bool jaguar_upright(uint32_t side);
bool jaguar_goes_on(gptr har);
bool jaguar_holds(uint32_t side);
struct point jaguar_held_place(uint32_t side, struct point p);
gptr jaguar_sprite(uint32_t side, uint32_t i);
