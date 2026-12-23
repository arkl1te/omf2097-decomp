/* What the tags of an animation script ask for: anim_run_script leaves it in these globals, and who ran
   the script acts on it. Between its letters a script has tags of one to three small letters, some with a
   number. In fights har_animate acts on those of the robots. */
#pragma once
#include "guest.h"

#define TAG_STATE 0x847ECu              /* the block, 0x5C bytes; TAG_DRAW and TAG_SOUND lie elsewhere */
#define TAG_STATE_SIZE 0x5C

/* Values; int16 unless noted. */
#define TAG_ANGLE 0x847ECu              /* ma: direction for scrap, degrees */
#define TAG_FOLLOW_UP 0x847EEu          /* jn: move that may cut this one short */
#define TAG_FLAGS_A 0x847F0u            /* uint16: the "a" tags, see below */
#define TAG_MOVE_X 0x847F2u             /* x+N, x-N: movement in pixels, forwards */
#define TAG_MOVE_Y 0x847F4u
#define TAG_POS_X 0x847F6u              /* xN, yN: size in percent, 100 unless set */
#define TAG_POS_Y 0x847F8u
#define TAG_GROUND 0x847FAu             /* g: on the ground */
#define TAG_STOP 0x847FCu               /* h: stop */
#define TAG_AT_OPPONENT 0x847FEu        /* e: at the opponent's place */
#define TAG_VELOCITY 0x84800u           /* v: x and y are a speed that lasts */
#define TAG_BEHIND 0x84802u             /* w: drawn behind the other robot */
#define TAG_HARMLESS 0x84804u           /* n: doesn't hit */
#define TAG_FLAGS_Z 0x84806u            /* z: one bit for each category of move that can't hit it */
#define TAG_I 0x84808u                  /* i */
#define TAG_SOUND_IF_HIT 0x8480Au       /* t: only sounds if the opponent is hit or blocks */
#define TAG_FLAGS_J 0x8480Eu            /* j: one bit for each category of move it may start */
#define TAG_STEER_X 0x84810u            /* cx, cy (int8): how well it can be steered */
#define TAG_STEER_Y 0x84811u
#define TAG_GO_TO 0x84812u              /* d: tick the script goes on at */
#define TAG_BLEND 0x84814u              /* uint16: most "b" tags, see below */
#define TAG_BLEND_VALUE 0x84816u        /* the number of the last one */
#define TAG_OBJECT 0x84818u             /* m: make an object of move N, 12 = scatter scrap */
#define TAG_OBJECT_X 0x8481Au           /* mx, my: at this place */
#define TAG_OBJECT_Y 0x8481Cu
#define TAG_OFFSET_X 0x84820u           /* ox, oy: the sprite is shown this far away */
#define TAG_OFFSET_Y 0x84822u
#define TAG_SOUND_PRIORITY 0x84824u     /* sp */
#define TAG_OBJECT_LAYER 0x84826u       /* mp */
#define TAG_OBJECT_PLACE 0x84828u       /* mn: place of an object in the draw list */
#define TAG_OBJECT_GRAVITY 0x8482Au     /* mg */
#define TAG_OBJECT_END 0x8482Cu         /* md: remove the objects of move N */
#define TAG_MUSIC_STOP 0x8482Eu         /* smf, smo (int8): song to stop and to start, from 1 */
#define TAG_MUSIC_START 0x8482Fu
#define TAG_OBJECT_COUNT 0x84830u       /* mi */
#define TAG_DAMAGE 0x84838u             /* k: percent of the damage */
#define TAG_FLAGS_U 0x8483Au            /* uint16: most "u" tags, see below */
#define TAG_SHADOW_OFFSET 0x8483Cu      /* bo: see OBJECT_SHADOW */
#define TAG_FLAGS_C 0x8483Eu            /* uint16: most "c" tags */
#define TAG_COUNT 0x84840u              /* q: hits the move makes from here on */
#define TAG_AFTERIMAGE 0x84842u         /* ub: leaves images of itself behind */
#define TAG_SOUND_PITCH 0x84846u        /* sf */
#define TAG_SOUND_VOLUME 0x84848u       /* l */
#define TAG_DRAW 0x84984u               /* uint16, g_draw_flags: bit 0 mirrored (r), bit 2 upside down (f) */
#define TAG_SOUND 0x84994u              /* int32, s: sound to play, 0 = none */
#define TAG_TIME 0x84990u               /* int32: tick at which the current letter ends */
#define SCRIPT_TAIL 0x84390u            /* gptr: where the script was started */

/* Tags without a number, as bits from TAG_STATE on. */
#define TAG_BIT(address, bit) (((address) - TAG_STATE) * 8 + (bit))
enum {
    TAG_AR = TAG_BIT(TAG_FLAGS_A, 0),   /* turns round */
    TAG_AT = TAG_BIT(TAG_FLAGS_A, 1),   /* appears behind the opponent, or at the side the player holds */
    TAG_AF = TAG_BIT(TAG_FLAGS_A, 2),   /* a hit freezes the opponent */
    TAG_AA = TAG_BIT(TAG_FLAGS_A, 3),
    TAG_AI = TAG_BIT(TAG_FLAGS_A, 4),
    TAG_AC = TAG_BIT(TAG_FLAGS_A, 5),   /* faces the middle of the arena */
    TAG_AW = TAG_BIT(TAG_FLAGS_A, 6),
    TAG_AD = TAG_BIT(TAG_FLAGS_A, 7),   /* turns round if the player holds back */
    TAG_AB = TAG_BIT(TAG_FLAGS_A, 10),  /* passes through the walls */
    TAG_AO = TAG_BIT(TAG_FLAGS_A, 11),
    TAG_AS = TAG_BIT(TAG_FLAGS_A, 12),
    TAG_AE = TAG_BIT(TAG_FLAGS_A, 13),
    TAG_AM = TAG_BIT(TAG_FLAGS_A, 14),  /* walks to a place: the opponent's (e) or at the wall (cf), plus x and y */
    TAG_AX = TAG_BIT(TAG_FLAGS_A, 15),
    TAG_BF = TAG_BIT(TAG_BLEND, 0),     /* opacity, 0..255 */
    TAG_BL = TAG_BIT(TAG_BLEND, 3),     /* shakes the screen sideways */
    TAG_BB = TAG_BIT(TAG_BLEND, 4),     /* and up and down */
    TAG_MC = TAG_BIT(TAG_BLEND, 5),
    TAG_BH = TAG_BIT(TAG_BLEND, 6),     /* x and y are the same for every robot */
    TAG_BW = TAG_BIT(TAG_BLEND, 7),
    TAG_BM = TAG_BIT(TAG_BLEND, 8),     /* shows the sprites of move N instead */
    TAG_BX = TAG_BIT(TAG_BLEND, 9),     /* until this */
    TAG_BJ = TAG_BIT(TAG_BLEND, 10),    /* goes on with move N */
    TAG_BE = TAG_BIT(TAG_BLEND, 11),    /* the round doesn't end yet */
    TAG_U = TAG_BIT(TAG_BLEND, 12),     /* drawn in front of everything */
    TAG_B1 = TAG_BIT(TAG_BLEND, 13),    /* the hidden opponent comes after this fight */
    TAG_B2 = TAG_BIT(TAG_BLEND, 14),    /* and appears */
    TAG_BU = TAG_BIT(TAG_BLEND, 15),    /* flies, or is put, to the middle of the arena */
    TAG_US = TAG_BIT(TAG_FLAGS_U, 0),   /* the opponent is scrapped or destroyed now */
    TAG_AL = TAG_BIT(TAG_FLAGS_U, 1),   /* never set: "al" makes the "a" tags a copy of these, plus "at" */
    TAG_BN = TAG_BIT(TAG_FLAGS_U, 2),
    TAG_AG = TAG_BIT(TAG_FLAGS_U, 3),
    TAG_UR = TAG_BIT(TAG_FLAGS_U, 4),
    TAG_UE = TAG_BIT(TAG_FLAGS_U, 5),   /* hits however the opponent stands */
    TAG_UD = TAG_BIT(TAG_FLAGS_U, 6),
    TAG_UH = TAG_BIT(TAG_FLAGS_U, 7),   /* anything can hit it */
    TAG_UZ = TAG_BIT(TAG_FLAGS_U, 8),
    TAG_UF = TAG_BIT(TAG_FLAGS_U, 9),   /* ends the opponent's move if that has "uc" */
    TAG_UC = TAG_BIT(TAG_FLAGS_U, 10),
    TAG_UA = TAG_BIT(TAG_FLAGS_U, 11),  /* the opponent goes on with this move's script for victims */
    TAG_UG = TAG_BIT(TAG_FLAGS_U, 12),
    TAG_UL = TAG_BIT(TAG_FLAGS_U, 13),
    TAG_BY = TAG_BIT(TAG_FLAGS_U, 14),  /* casts no shadow */
    TAG_BK = TAG_BIT(TAG_FLAGS_U, 15),  /* ends the move (unless the opponent is in move N) */
    TAG_VSX = TAG_BIT(TAG_FLAGS_C, 0),
    TAG_VSY = TAG_BIT(TAG_FLAGS_C, 1),
    TAG_CW = TAG_BIT(TAG_FLAGS_C, 2),   /* the opponent bounces off a wall it is thrown against */
    TAG_CF = TAG_BIT(TAG_FLAGS_C, 3),   /* with "am": to the wall farther from the opponent */
    TAG_CP = TAG_BIT(TAG_FLAGS_C, 4),   /* stops the picture for a moment when it hits */
    TAG_CG = TAG_BIT(TAG_FLAGS_C, 5),   /* "d" is for when it lands */
    TAG_CL = TAG_BIT(TAG_FLAGS_C, 6),   /* goes on with another move when it lands */
    TAG_UJ = TAG_BIT(TAG_FLAGS_C, 7),
};
static inline bool tagged(uint32_t tag) { return U8(TAG_STATE + (tag >> 3)) >> (tag & 7) & 1; }
static inline void tag_set(uint32_t tag) { U8(TAG_STATE + (tag >> 3)) |= (uint8_t)(1 << (tag & 7)); }
