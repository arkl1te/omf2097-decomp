/* Pictures between all poses of Flail, and those without chains for when they hang loose (flail.c). Not part of the original. */
#pragma once
#include "guest.h"
#include "points.h"

enum { FLAIL_SPRITES = 520 };           /* of a player, at most: see flail_sprite */

void flail_prepare(gptr har);
gptr flail_picture(gptr har, gptr m, gptr victory, bool held);
gptr flail_later(uint32_t side);
void flail_hidden(uint32_t side);
bool flail_there(void);
gptr flail_without_chains(gptr har, uint32_t move, uint32_t i);
gptr flail_sprite(uint32_t side, uint32_t i);

/* How it stands in a picture: on its way from one pose to another one. Both are numbers of `flail_poses` in flail_joints.h. */
struct flail_stand { int16_t from, to; double part; };
/* Whether the window shows a player's Flail without its painted chains in the frame that is drawn, so that others hang on it (chains.c). Then: how it
   stands, and will in the next frame, and how strongly the chains are drawn towards where they are painted, 0..1. */
bool flail_shown(uint32_t side, struct flail_stand *now, struct flail_stand *next, double *pull);
struct point flail_joint(const struct flail_stand *stand, int32_t joint);

/* Where the nodes of a chain are painted, see chains.h. */
int32_t flail_chain_painted(int32_t pose, int32_t chain, struct point *nodes);
