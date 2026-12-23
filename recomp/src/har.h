/* Fields of robots (HARs), their moves and their pilots, for the files about fights. Positions and
   speeds are 24.8 fixed point. */
#pragma once
#include "guest.h"

#define HAR_STUN_WAIT 0x0C      /* uint16: set while a stunned robot can't be stunned again */
#define HAR_MAY_START 0x0E      /* uint16: one bit for each category of move it may start */
#define HAR_BUTTONS 0x34        /* bit 0 punch, bit 1 kick, bits 4..7 direction (uint32 as queued) */
#define HAR_DIRECTION 0x40      /* uint8: direction as seen by the robot, 0 = none, from 1 = up clockwise */
#define HAR_STATE 0x4C          /* uint8: current move */
#define HAR_INPUT 0x4E          /* uint8: who controls it, 5 = the computer, 9 = the network */
#define HAR_FOLLOW_UP 0x58      /* uint8: move that may cut the current one short */
#define HAR_SITUATION 0x5A      /* uint16: what moves can require, see har_update_state */
#define HAR_IMMUNE 0x5C         /* uint16: one bit for each category of move that can't hit it */
#define HAR_FROZEN 0x6C         /* uint32: ticks it stands still for */
#define HAR_REELING 0x74        /* uint32: ticks since a hit in which it can't be thrown */
#define HAR_DIR_TIME 0x78       /* uint32: ticks since the direction changed */
#define HAR_DIR_LAST 0x7C       /* uint32: that direction */
#define HAR_HIT_X 0x80          /* int32: pixel where it hits or is hit, -1 = none */
#define HAR_HIT_Y 0x84
#define HAR_STUN 0x88           /* int32: from HAR_STUN_MAX on it is stunned */
#define HAR_STUN_MAX 0x90
#define HAR_TICK 0x98           /* uint32: ticks into the current move */
#define HAR_X 0xA8
#define HAR_Y 0xAC
#define HAR_SPEED_Y 0xB0
#define HAR_SPEED_X 0xB4
#define HAR_WALK_FORWARD 0xB8   /* speeds of its own */
#define HAR_WALK_BACK 0xBC
#define HAR_JUMP 0xC0
#define HAR_FAST 0xC4           /* of its objects */
#define HAR_FLY_Y 0xC8          /* factors for being thrown about, 24.8 */
#define HAR_FLY_X 0xCC
#define HAR_OPPONENT 0xF8       /* gptr */
#define HAR_HISTORY 0xFC        /* the last 20 directions, newest first, as digits of the numeric keypad */
#define HAR_QUEUE 0x110         /* queued inputs, one dword each */
#define HAR_QUEUED 0x8E0        /* uint8: how many */
#define HAR_HEIGHT 0x8E4        /* uint8: pixels */
#define HAR_POINTS_Y 0x8E5      /* uint8: where the next number of points is shown */
#define HAR_ARMOR_LEG 0x8F8     /* float: factors of the damage in tournaments */
#define HAR_ARMOR_ARM 0x8FC
#define HAR_ARMOR 0x900         /* float: what the damage is divided by */
#define HAR_HIT_FRAME 0x904     /* uint8: sprite of the move that hit it */
#define HAR_HIT_STATE 0x905     /* uint8: and that move */
#define HAR_DIR_REPEAT 0x906    /* int16: ticks after which a held direction counts again */
#define HAR_MARK 0x910          /* uint8, then x and y (int32): special colour touched, see anim_hit_test */
#define HAR_BLOCKED_STATE 0x91C /* uint8: move of the opponent it blocked */
#define HAR_OPEN 0x91D          /* uint8: anything can hit it */
#define HAR_BONUS 0x930         /* uint8 */
#define HAR_JUMP_FLAGS 0x932    /* uint16: bits 7 back, 8 forward, 9 super jump; bit 6: its move is a low one */
#define HAR_COMBO_POINTS 0x934  /* uint16 */
#define HAR_COMBO 0x936         /* uint16, low 10 bits: hits of the combo so far */
#define HAR_CHAIN_POINTS 0x938  /* uint16: the same for hits on a robot already flying */
#define HAR_CHAIN 0x93C         /* uint8, low 7 bits */
#define HAR_PUSHED 0x93D        /* uint8 */
#define HAR_DAMAGE_PERCENT 0x93E        /* uint8, low 7 bits */
#define HAR_LINKED 0x93F        /* uint8 */
#define HAR_FACING 0x940        /* bit 1: faces left */
#define HAR_FLAGS 0x941         /* see below */
#define HAR_SIDE 0x942          /* uint16, bit 14: second player's robot; low byte: more flags */
#define HAR_FLAGS3 0x943        /* bit 3: near an object, bit 6: second player's, bit 7: walks */
#define HAR_FLAGS5 0x945
#define HAR_AIR_FLAGS 0x948     /* uint8 */
#define HAR_JUMP_WAIT 0x958     /* uint8: can't jump until it is 0 */
#define HAR_CROUCH_TIME 0x959   /* uint8: ticks since it last crouched, for super jumps */
#define HAR_HIT_BY 0x96C        /* gptr: the opponent's move that hit it */
#define HAR_MOVES 0x970

enum { HAR_THROWING = 0x10, HAR_BLOCKING = 0x20, HAR_CAN_BE_HIT = 0x40, HAR_ON_GROUND = 0x80 };        /* HAR_FLAGS */
enum { HAR_MOVED = 0x01, HAR_BUSY = 0x02, HAR_FLYING = 0x08 };                                        /* HAR_SIDE */

/* Moves that every robot has, and categories of moves. */
enum { STATE_JUMP = 1, STATE_GET_UP = 2, STATE_STUNNED = 3, STATE_CROUCH = 4, STATE_BLOCK = 5, STATE_BLOCK_LOW = 6,
       MOVE_SPARKS = 7, MOVE_SCRAPE = 8, STATE_HURT = 9, STATE_STAND = 11, MOVE_SCRAP = 12 /* .. 14 */,
       FIRST_ATTACK = 15, STATE_WON = 48, STATE_LOST = 49 };
enum { CAT_THROW = 2, CAT_LOW = 4, CAT_MIDDLE = 5, CAT_HIGH = 6, CAT_JUMPING = 7, CAT_PROJECTILE = 8, CAT_ARENA = 10,
       CAT_SPECIAL = 11, CAT_SCRAP = 12, CAT_DESTRUCTION = 13 };

#define MOVES 70
#define MOVE(har, i) ((har) + HAR_MOVES + (uint32_t)(i) * 0x230)
#define MOVE_SCRIPT 0x19C       /* gptr: its animation script */
#define MOVE_TICKS 0x1C8        /* int16: how long the script lasts */
#define MOVE_FLAGS 0x1DC        /* uint16: bits 0..4 sprite shown, bit 5 script is running, bit 6 loaded */
#define MOVE_POINTS 0x1E0       /* gptr: its collision points */
#define MOVE_NEEDS 0x1E6        /* uint16: bits of HAR_SITUATION it requires; bit 1: only as a follow-up */
#define MOVE_THEN 0x1F0         /* uint8: move the attacker goes on with after a hit */
#define MOVE_CATEGORY 0x1F1     /* uint8 */
#define MOVE_BLOCK_DAMAGE 0x1F2 /* uint8 */
#define MOVE_BLOCK_TICKS 0x1F3  /* uint8: how long blocking it takes, a measure of its force */
#define MOVE_RANGE 0x1F4        /* uint8: pixels, for throws */
#define MOVE_POWER 0x1F5        /* uint8 */
#define MOVE_OBJECT 0x1F6       /* uint8: move that its object goes on with; ticks for throws */
#define MOVE_PART 0x1F7         /* uint8: the robot's part it uses, 1 and 3 legs, 2 and 4 arms */
#define MOVE_SCORE 0x1F8        /* uint8: points for a hit */
#define MOVE_KEYS 0x1F9         /* input string */
#define MOVE_VICTIM 0x210       /* gptr: script for the robot that is hit */
#define MOVE_STATE 0x220        /* uint16: bit 1 freezes the victim, bit 3 always hits, bit 4 hits open robots,
                                   bits 5..14: can't be started */
#define MOVE_HITS 0x222         /* uint8: bits 0..3 hits made, bits 4..7 hits it can make */
#define MOVE_NEXT 0x224         /* bits 0..6: move linked to this one */
#define MOVE_NUMBER 0x226       /* uint8: which move of its robot it is */
#define MOVE_VALUE 0x228        /* int32: grows with the pilot's and robot's levels, shrinks with each hit */

#define PILOT_MODEL 0x1B        /* int8: robot */
#define PILOT_ENDURANCE 0x20    /* uint16, bits 7..13 */
#define PILOT_FLAGS 0x9B        /* bit 0 beaten by the arena, bit 1 scrapped, bit 2 destroyed */
#define PILOT_DAMAGE_DONE 0xA0  /* uint16, low 12 bits */
#define PILOT_HITS 0xA2         /* uint16, low 9 bits */
#define PILOT_MOOD 0xBE         /* uint16: what the computer does after a hit, chances in percent above */
#define PILOT_WEAR 0xE0         /* float: how fast the values of moves shrink */
#define PILOT_RECOVER 0xE4      /* float: and how fast they come back */
#define PILOT_HEALTH 0x108      /* int16 */
#define PILOT_HEALTH_MAX 0x10A

static inline uint32_t har_side(gptr har) { return (U16(har + HAR_SIDE) >> 14) & 1; }
static inline gptr har_pilot(gptr har) { return U32(g_pilot1 + 4 * har_side(har)); }
static inline gptr har_other_pilot(gptr har) { return U32(g_pilot1 + 4 * (har_side(har) ^ 1)); }
static inline gptr har_move(gptr har) { return MOVE(har, U8(har + HAR_STATE)); }        /* the current one */
static inline uint32_t move_category(gptr m) { return U8(m + MOVE_CATEGORY); }
static inline bool har_faces_left(gptr har) { return U8(har + HAR_FACING) & 2; }
static inline void har_face(gptr har, bool left) { U8(har + HAR_FACING) = (uint8_t)((U8(har + HAR_FACING) & 0xFD) | left << 1); }
static inline bool har_grounded(gptr har) { return U8(har + HAR_FLAGS) & HAR_ON_GROUND; }
static inline bool har_immune(gptr har, gptr m) { return U16(har + HAR_IMMUNE) & 1u << (move_category(m) & 31); }
static inline bool move_has_hits_left(gptr m) { return (U8(m + MOVE_HITS) & 0x0F) < U8(m + MOVE_HITS) >> 4; }
static inline void move_count_hit(gptr m) { U8(m + MOVE_HITS) = (uint8_t)((U8(m + MOVE_HITS) & 0xF0) | ((U8(m + MOVE_HITS) + 1) & 0x0F)); }

/* An object of the arena, ARENA_OBJECT() + OBJECT_BASE. */
#define OBJECT_BASE 0x63FC
#define ARENA_OBJECT_AT(arena, i) (ARENA_OBJECT(arena, i) + OBJECT_BASE)
enum {
    OBJECT_X = 0x00,            /* int32, 24.8 fixed point, as are the speeds */
    OBJECT_Y = 0x04,
    OBJECT_SPEED_X = 0x10,
    OBJECT_SPEED_Y = 0x14,
    OBJECT_MOVE_X = 0x18,       /* added to the position too */
    OBJECT_MOVE_Y = 0x1C,
    OBJECT_GRAVITY = 0x20,      /* uint8, percent of a pixel per tick */
    OBJECT_REPEAT = 0x22,       /* uint16 */
    OBJECT_AGE = 0x24,
    OBJECT_LAYER = 0x28,        /* bits 0..1: player whose colours it uses; bit 2: ends when that robot is hit, bit 3:
                                   when the other one is; bit 4: hits robots, stops at the ground */
    OBJECT_FLAGS = 0x2A,        /* bit 0 active, 2 on the first robot, 4 on the second, 5 mirrored, 6 stopped by the walls */
    OBJECT_BOUNCE = 0x2D,       /* bit 1: stops at the ground and the top, bit 3: bounces off the walls */
    OBJECT_TIMING = 0x32,       /* uint16, bit 7: its frame doesn't advance; bit 8: held still;
                                   bits 10..12: how rarely it skips a frame */
    OBJECT_SCRIPT = 0x34,       /* gptr: the move it belongs to */
    OBJECT_FRAME = 0x3C,        /* int16: ticks into its animation */
    OBJECT_LIFE = 0x3E,         /* uint16: ticks it is shown for */
    OBJECT_POINTS = 0x40,       /* uint32: hundreds of points it brings */
};
static inline void object_set_player(gptr o, uint32_t player) { U8(o + OBJECT_LAYER) = (uint8_t)((U8(o + OBJECT_LAYER) & 0xFC) | (player & 3)); }
static inline void object_mirror(gptr o, bool mirrored) { U8(o + OBJECT_FLAGS) = (uint8_t)((U8(o + OBJECT_FLAGS) & 0xDF) | mirrored << 5); }
static inline void object_skip_frames(gptr o, uint32_t n) { U16(o + OBJECT_TIMING) = (uint16_t)((U16(o + OBJECT_TIMING) & 0xE3FF) | (n & 7) << 10); }
