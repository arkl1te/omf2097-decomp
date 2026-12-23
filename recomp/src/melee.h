/* Shared by the files about choosing pilots and robots. */
#pragma once
#include "har.h"

#define SCREEN_KIND U8(g_melee_screen_kind)
enum { PILOTS = 0, ROBOTS = 1, NEITHER = 100 };
enum { COLUMNS = 5, PORTRAITS = 10, PORTRAIT_WIDTH = 60, PORTRAIT_HEIGHT = 40 };
enum { FREE_PILOTS = 5, FREE_ROBOTS = 3, ARENAS = 5 };  /* all that the shareware version has, without g_melee_extra */
enum { NOVA = 10 };                                     /* a robot that has no portrait */

/* What there is for each player, side 0 or 1. */
#define HAR(side) U32(g_player1 + 4 * (uint32_t)(side))
#define PILOT(side) U32(g_pilot1 + 4 * (uint32_t)(side))
#define CHOICE(side) I16((side) ? g_melee_choice2 : g_melee_choice1)
#define CHOSEN(side) U16(g_melee_chosen + 2 * (uint32_t)(side))
#define WAIT(side) U16(g_melee_state + 2 + 2 * (uint32_t)(side))
#define OPPONENT_DRAWN U16(g_melee_state)

static inline bool by_computer(int side) { return U8(HAR(side) + HAR_INPUT) == INPUT_COMPUTER; }
static inline int32_t model_of(gptr pilot) { return I8(pilot + PILOT_MODEL); }

/* Abilities, in the order the screen shows them. */
enum { POWER, AGILITY, ENDURANCE, ABILITIES };

static inline uint32_t ability(gptr pilot, int which) {
    return which == POWER ? pilot_power(pilot) : which == AGILITY ? pilot_agility(pilot) : pilot_endurance(pilot);
}

static inline void ability_set(gptr pilot, int which, uint32_t value) {
    if (which == POWER) U16(pilot + PILOT_ABILITIES) = (uint16_t)((U16(pilot + PILOT_ABILITIES) & 0xC07F) | (value & 0x7F) << 7);
    else if (which == AGILITY) U16(pilot + PILOT_ABILITIES) = (uint16_t)((U16(pilot + PILOT_ABILITIES) & 0xFF80) | (value & 0x7F));
    else U8(pilot + PILOT_ENDURANCE) = (uint8_t)((U8(pilot + PILOT_ENDURANCE) & 0x80) | (value & 0x7F));
}

static inline int32_t portrait_x(int32_t index) { return I16(g_portrait_pos + 4 * (uint32_t)index); }
static inline int32_t portrait_y(int32_t index) { return I16(g_portrait_pos + 4 * (uint32_t)index + 2); }

void set_own_colors(gptr pilot);              /* pilots.c */
