/* Pictures between the poses of Katana's scrap and destruction moves (katana.c). Not part of the original. */
#pragma once
#include "guest.h"

enum { KATANA_SPRITES = 22 };           /* of a player: see katana_sprite */

void katana_prepare(gptr har);
gptr katana_picture(gptr har, gptr m);
gptr katana_sprite(uint32_t side, uint32_t i);
