/* The Ice Pit (icepit.c), and the numbers of the arenas. */
#pragma once
#include "guest.h"

enum { ARENA_STADIUM = 0, ARENA_DANGER_ROOM = 1, ARENA_FIRE_PIT = 3, ARENA_DESERT = 4, ARENA_ICE_PIT = 5 };       /* g_arena */
#define ARENA_COUNT (FIXED ? 6u : 5u)       /* the original has no Ice Pit */

/* The arena whose file, tables and rules the chosen one has: the Ice Pit is a Fire Pit in all but its looks. */
static inline uint32_t arena_base(void) { return U8(g_arena) == ARENA_ICE_PIT ? ARENA_FIRE_PIT : U8(g_arena); }

void ice_pit_prepare(gptr screen);
void ice_pit_put_out_torches(gptr screen);
bool ice_pit_is_ice(gptr sprite);
bool ice_pit_waits(gptr o, gptr target);
void ice_pit_add_picture(void);
const char *ice_pit_text(int32_t id);
