/* The pilots' faces in one- and two-player games (portraits.c). Not part of the original, which has them in tournaments only. */
#pragma once
#include "har.h"
#include "particles.h"

enum { LAMP_KIND = 0x1B };                              /* the arena object */

/* Whether this fight shows them, with the lamps for the rounds won below the bars. */
static inline bool portraits_in_match(void) { return U8(g_match_kind) == MATCH && particles_smooth(); }

gptr portrait_load(uint32_t number);
