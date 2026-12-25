/* Flail's spinning throw: the opponent really goes round, and there are pictures between the poses (spin.c). Not part of the original. */
#pragma once
#include "guest.h"

enum { SPIN_SPRITES = 120 };            /* of a player: see spin_sprite */

void spin_prepare(gptr har);
gptr spin_picture(gptr har, gptr m);
bool spin_goes_on(gptr har);
int32_t spin_place(gptr har, int32_t behind, int32_t in_front);
gptr spin_sprite(uint32_t side, uint32_t i);
