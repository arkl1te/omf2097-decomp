/* afover.cpp - robots hitting each other: which moves hit, blocking, damage, points and the sparks and
 * scrap that fly, rewritten from the recompiled code. */
#include "har.h"
#include "particles.h"
#include "sand.h"
#include "tags.h"
#include "float.h"

/* The script of the hurt robot (move 9) is changed for each hit. */
#define HURT(har) MOVE(har, STATE_HURT)

/* Point stored in the low 10 bits of a word, signed. */
static int32_t point_coordinate(uint16_t v) { return (int16_t)(uint16_t)(v << 6) >> 6; }

/* ---- does a move hit? -------------------------------------------------------------------------- */

/* Does the robot's current move hit the opponent in this tick? Returns 0, or which player it touches.
   Where it does is kept in both robots. */
uint8_t har_check_hit(gptr har) {
    ICOUNT(50);
    gptr opponent = U32(har + HAR_OPPONENT);
    int16_t x = -1, y = -1;
    U8(0x8726A) = (uint8_t)har_side(har);
    if (U8(opponent + HAR_OPEN)) {
        U16(opponent + HAR_IMMUNE) = 0;
        U8(opponent + HAR_FLAGS) |= HAR_CAN_BE_HIT;
    }
    gptr m = har_move(har);
    uint8_t hit;
    if (U8(m + MOVE_STATE) & 8) {                        /* hits wherever the opponent stands */
        if (!har_grounded(opponent) || U32(opponent + HAR_REELING)) return 0;
        U8(opponent + HAR_FLAGS) &= (uint8_t)~HAR_BLOCKING;
        U8(har + HAR_AI_FLAGS) &= 0xEF;
        hit = 1;
    } else {
        gptr points = U32(m + MOVE_POINTS);
        if (points && !point_coordinate(U16(points)) && !point_coordinate(U16(points + 2))) return 0;
        U8(har + HAR_MARK) = 0;
        if (har_immune(opponent, m) && U8(m + MOVE_POWER)) return 0;
        if ((U8(har + HAR_FLAGS) | U8(opponent + HAR_FLAGS)) & HAR_THROWING) return 0;
        hit = (uint8_t)anim_hit_test(m, (int16_t)(I32(har + HAR_X) >> 8), (int16_t)(I32(har + HAR_Y) >> 8), U16(har + HAR_TICK),
                                     har_side(har) + 1, har_faces_left(har));
        if (U8(0x8E4DA)) {
            U8(har + HAR_MARK) = U8(0x8E4DA);
            I32(har + HAR_MARK + 4) = I16(0x8E4E0);
            I32(har + HAR_MARK + 8) = I16(0x8E4E2);
        }
        if (hit) x = I16(0x8E4E4), y = I16(0x8E4E6);
    }
    if (U8(har + HAR_AI_FLAGS) & 0x10) {
        U8(har + HAR_AI_FLAGS) &= 0xEF;
        return 0;
    }
    if (!(U8(opponent + HAR_FLAGS) & HAR_CAN_BE_HIT) && (U8(m + MOVE_POWER) || !har_grounded(opponent))) return 0;
    I32(har + HAR_HIT_X) = x;
    I32(har + HAR_HIT_Y) = y;
    if (!hit) return 0;
    ICOUNT(20);
    I32(opponent + HAR_HIT_X) = x;
    I32(opponent + HAR_HIT_Y) = y;
    U8(opponent + HAR_HIT_FRAME) = U8(m + MOVE_FLAGS) & 0x1F;
    U8(opponent + HAR_HIT_STATE) = U8(har + HAR_STATE);
    return hit;
}

/* Does the move go on, after it has hit, with a throw? */
static bool goes_on_with_throw(gptr har, gptr m) {
    uint32_t then = U8(m + MOVE_THEN);
    ICOUNT(12);
    return then && move_category(MOVE(har, then)) == CAT_THROW;
}

/* Let the moves of both robots hit. When they hit each other at once, one that starts a throw does not
   count. If that beats both, the robot with more left (less below 0) wins. */
void hars_check_hits(void) {
    ICOUNT(55);
    gptr a = U32(g_player1), b = U32(g_player2);
    uint32_t state_a = U8(a + HAR_STATE), state_b = U8(b + HAR_STATE);
    bool hits_a = false, hits_b = false;                /* the first, the second robot hits */
    if (!((U8(a + HAR_FLAGS) | U8(b + HAR_FLAGS)) & HAR_THROWING)) {
        hits_a = har_check_hit(a);
        hits_b = har_check_hit(b);
    }
    if (hits_a && hits_b) {
        ICOUNT(25);
        I32(g_freeze) = -100;
        if (goes_on_with_throw(a, har_move(a))) hits_a = false;
        if (goes_on_with_throw(b, har_move(b))) hits_b = false;
        if (hits_a) har_hit(a, MOVE(b, state_b), 1);
        if (hits_b) har_hit(b, MOVE(a, state_a), 1);
    } else if (hits_a) {
        ICOUNT(15);
        har_hit(b, MOVE(a, state_a), 1);
    } else if (hits_b) {
        ICOUNT(15);
        har_hit(a, MOVE(b, state_b), 1);
    }
    if (U8(a + HAR_FLAGS) & HAR_THROWING) har_hit(b, MOVE(a, state_a), 1);
    if (U8(b + HAR_FLAGS) & HAR_THROWING) har_hit(a, MOVE(b, state_b), 1);
    gptr pilot1 = U32(g_pilot1), pilot2 = U32(g_pilot2);
    if (I16(pilot1 + PILOT_HEALTH) >= 0 || I16(pilot2 + PILOT_HEALTH) >= 0) return;
    U16((I16(pilot1 + PILOT_HEALTH) > I16(pilot2 + PILOT_HEALTH) ? pilot1 : pilot2) + PILOT_HEALTH) = 0;
}

/* ---- objects that belong to a hit: projectiles, sparks ------------------------------------------- */

/* Speed of a robot's objects in percent of a pixel per tick, from its factor. */
static uint8_t object_gravity(gptr har) {
    return (uint8_t)dbl_to_uint(dbl_mul(dbl_from_flt(flt_from_dbl(dbl_mul(dbl_from_int(I32(har + HAR_GRAVITY)), 1.0 / 256))), 100.0));
}

/* Start an object's animation over with another move of its robot. */
static void object_change_move(gptr o, gptr har, gptr m) {
    ICOUNT(40);
    U16(o + OBJECT_FRAME) = 0;
    U32(o + OBJECT_SCRIPT) = m;
    U8(o + OBJECT_GRAVITY) = object_gravity(har);
    U8(m + MOVE_HITS) = 0x10;
}

/* Is there an object of robot `side` that can hit at (x, y)? It goes on with its next move then. */
uint32_t arena_object_hit(gptr arena, int32_t x_arg, int32_t y_arg, int32_t side_arg) {
    ICOUNT(24);
    int16_t x = (int16_t)x_arg, y = (int16_t)y_arg;
    int32_t side = (int16_t)side_arg;
    if (side >= 2 || side < 0) return 0;
    for (int32_t i = 0; i < ARENA_OBJECTS; i++) {
        gptr o = ARENA_OBJECT_AT(arena, i);
        ICOUNT(10);
        if (!(U8(o + OBJECT_FLAGS) & 1)) continue;
        object_cost(arena, o, 4);
        if (!U32(o + OBJECT_SCRIPT) || !(U8(o + OBJECT_LAYER) & 0x10)) continue;
        ICOUNT(10);
        if ((U8(o + OBJECT_LAYER) & 3) != side + 1) continue;
        ICOUNT(65);
        gptr m = U32(o + OBJECT_SCRIPT);
        U8(0x8726A) = (uint8_t)side;
        U32(0x8498C) = (uint32_t)(I32(o + OBJECT_Y) >> 8);
        U32(0x84988) = (uint32_t)(I32(o + OBJECT_X) >> 8);
        move_run_script(m, I16(o + OBJECT_FRAME));
        uint16_t draw = U16(0x84984);                    /* bit 0 mirrored, bit 2 upside down */
        bool mirrored = (U8(o + OBJECT_FLAGS) >> 5 ^ draw) & 1;
        int32_t dx = x - (I32(o + OBJECT_X) >> 8), dy = y - (I32(o + OBJECT_Y) >> 8);
        gptr sprite = m + 0x0C + (U8(m + MOVE_FLAGS) & 0x1Fu) * 16;
        if (!(uint16_t)sprite_hit_test(sprite, (int16_t)(mirrored ? -dx : dx), (int16_t)(draw & 4 ? -dy : dy))) continue;
        ICOUNT(18);
        gptr har = U32(g_player1 + 4 * (uint32_t)side);
        uint32_t next = U8(U32(o + OBJECT_SCRIPT) + MOVE_OBJECT);
        if (next) object_change_move(o, har, MOVE(har, next));
        return 1;
    }
    return 0;
}

/* After robot `player` (1 or 2) was hit: objects of its own that end with that (flag 4) disappear or go
   on with their next move, and those of the other robot with flag 8 disappear. */
void arena_objects_after_hit(gptr arena, int32_t player_arg) {
    ICOUNT(30);
    int32_t player = (int16_t)player_arg, other = (int16_t)((((player_arg - 1) & 0xFFFF) ^ 1) + 1);
    for (int32_t i = 0; i < ARENA_OBJECTS; i++) {
        gptr o = ARENA_OBJECT_AT(arena, i);
        ICOUNT(26);
        int32_t owner = U8(o + OBJECT_LAYER) & 3;
        if (owner == player && (U8(o + OBJECT_LAYER) & 4)) {
            ICOUNT(10);
            if (!(U8(o + OBJECT_LAYER) & 0x10)) {
                arena_object_end(o);
                continue;
            }
            gptr har = U32(g_player1 - 4 + 4 * (uint32_t)player), next = MOVE(har, U8(U32(o + OBJECT_SCRIPT) + MOVE_OBJECT));
            if (U32(o + OBJECT_SCRIPT) == next) return;  /* and the other objects stay, as in the original */
            object_mirror(o, har_faces_left(har));
            object_change_move(o, har, next);
            continue;
        }
        if (owner == other && (U8(o + OBJECT_LAYER) & 8)) arena_object_end(o);
    }
}

/* Between 0 and `range` hundredths, plus `from`. */
static double random_hundredths(uint32_t range, double from) {
    double r = dbl_mul(dbl_from_int((int32_t)random_below(range)), 0.01);
    return from ? dbl_add(r, from) : r;
}

/* Whether the robot is being destroyed, by a move for that or as Kreissack is when beaten. Some moves only say so (PILOT_FLAGS)
   after it has exploded. */
bool har_is_destroyed(gptr har) {
    return U8(har_pilot(har) + PILOT_FLAGS) & 4 || U8(har + HAR_STATE) == STATE_GIVES_UP ||
           move_category(har_move(U32(har + HAR_OPPONENT))) == CAT_DESTRUCTION;
}

/* How many pieces a robot is blown into: the more, the heavier it is, whoever destroys it. The original has 20 to 50, by the
   move, and mostly 40.

   The game has no masses, so these are volumes, in 100 cubic pixels. They are measured in the pictures of the turning robots in
   the mech lab: what lies inside the outline from all 20 sides (see "Explosions" in the README). */
static int32_t explosion_pieces(gptr har) {
    enum { USUAL = 80, MEDIUM = 249 /* the mean volume */ };
    static const uint16_t volume[] = {
        /* Jaguar */ 152, /* Shadow */ 211, /* Thorn */ 217, /* Pyros */ 327, /* Electra */ 154, /* Katana */ 220,
        /* Shredder */ 204, /* Flail */ 427, /* Gargoyle */ 369, /* Chronos */ 163, /* Nova */ 296,
    };
    uint32_t model = U8(har_pilot(har) + PILOT_MODEL);
    return USUAL * (model < sizeof volume / sizeof *volume ? volume[model] : MEDIUM) / MEDIUM;
}

/* While a robot is being destroyed, the window shows so many times the sparks and scrap that there are in the game. */
enum { SPARKS_SHOWN = 4, SCRAP_SHOWN = 2 };

/* Let sparks (move 7) and scrap (moves 12 to 14) of a robot fly from (x, y), away from the opponent or
   in the direction the script's "angle" tag gives. `count` is a measure of the hit's force; EXPLOSION and more
   is a robot blown up. The random numbers restart from the network frame number, so both sides of a
   network game see the same. */
void har_scatter(gptr har, int32_t x_arg, int32_t y_arg, uint32_t unused, uint32_t unused2, uint32_t facing_arg, int32_t count,
                 uint32_t side) {
    (void)unused, (void)unused2;
    ICOUNT(50);
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg;
    int16_t force = (int16_t)count;
    uint8_t facing = (uint8_t)facing_arg;
    U32(g_rand_seed_count) = U32(g_net_frame);
    random_seed(0);
    if (!count || U8(g_hidden_appears)) return;
    if (count < 1) count = 1;
    ICOUNT(60);
    uint16_t left = !(I32(har + HAR_X) > I32(U32(har + HAR_OPPONENT) + HAR_X));
    if (U32(g_fight_over)) left = facing;
    if (FIXED && force >= EXPLOSION && har_is_destroyed(har)) count = explosion_pieces(har) + 1;
    if (FIXED && force >= EXPLOSION) sand_explosion(x, y);
    if (U8(g_cheat_level)) count *= U8(g_cheat_level) + 1;

    float speed_x = left ? -3.0f : 3.0f, speed_y = -3.0f;
    if (U16(TAG_ANGLE)) {                                  /* the angle, in degrees */
        double angle = dbl_mul(dbl_from_int(I16(TAG_ANGLE)), 0.0174533);
        double across = dbl_mul(dbl_cos(angle), 4.5);
        speed_x = flt_from_dbl(left ? across : dbl_mul(across, -1.0));
        speed_y = flt_from_dbl(dbl_mul(dbl_sin(dbl_mul(dbl_from_int(I16(TAG_ANGLE)), 0.0174533)), 4.5));
    }
    gptr arena = U32(g_buttons);
    bool mirrored = !(facing & 1);
    bool destroyed = FIXED && har_is_destroyed(har);

    cost_free_begin();
    if (force < EXPLOSION) {
        ICOUNT(15);
        gptr sparks = MOVE(har, MOVE_SPARKS);
        for (int32_t i = 0; (int16_t)i < count * 3; i++) {
            ICOUNT(35);
            int32_t at_y = (int32_t)random_below(9) + y - 4, at_x = (int32_t)random_below(9) + x - 4;
            int32_t slot = (int16_t)arena_object_add(arena, (int16_t)at_x, (int16_t)at_y, 0, sparks, 0, 1);
            if (!slot) continue;
            ICOUNT(125);
            gptr o = ARENA_OBJECT_AT(arena, slot);
            object_set_player(o, har_side(har) + 1);
            object_mirror(o, mirrored);
            object_skip_frames(o, random_below(3) + 1);
            double r = random_hundredths(400, -2.0), across = dbl_mul(dbl_from_flt(speed_x), 1.7);
            I32(o + OBJECT_SPEED_X) = dbl_to_fixed(left ? dbl_add(across, r) : dbl_sub(across, r));
            r = random_hundredths(400, -2.0);
            I32(o + OBJECT_SPEED_Y) = dbl_to_fixed(dbl_sub(dbl_from_flt(speed_y), r));
            U8(o + OBJECT_GRAVITY) = (uint8_t)(random_below(30) + 40);
            if (destroyed) particles_add(o, SPARKS_SHOWN - 1, &(struct scatter){x, y, 4, 4, speed_x * 1.7, speed_y, 2, 2});
        }
    }

    /* the same as below, for those that only the window shows */
    struct scatter others = {x, y, 0, 0, speed_x, speed_y, 2.5, 2.5};
    if (U32(g_fight_over) && force >= EXPLOSION) {
        bool low = U8(har + HAR_STATE) == STATE_HURT;
        others = (struct scatter){x, y - (low ? 9.5 : 49.5), 40, low ? 9.5 : 44.5, 0, -6, 8, 8};
    } else if (U32(g_fight_over)) {
        others = (struct scatter){x, y, 7, 7, speed_x, speed_y, 1.5, 2};
    }
    uint32_t layer = force > 10 ? 5 : force > 5 ? 4 : 3;
    for (int32_t i = 0; (int16_t)i < count - 1; i++) {
        ICOUNT(50);
        gptr scrap = MOVE(har, random_below(3) + MOVE_SCRAP);
        int32_t slot = (int16_t)arena_object_add(arena, x, y, 0, scrap, 0, layer);
        if (!slot) continue;
        ICOUNT(120);
        gptr o = ARENA_OBJECT_AT(arena, slot);
        U8(o + OBJECT_FLAGS) |= 0x80;
        U32(o + OBJECT_SCRIPT) = scrap;
        object_mirror(o, mirrored);
        double r;
        if (!U32(g_fight_over)) {
            r = random_hundredths(500, 0);
            double from = dbl_from_flt(speed_x);
            I32(o + OBJECT_SPEED_X) = dbl_to_fixed(left ? dbl_add(dbl_add(from, r), -2.5) : dbl_sub(from, dbl_add(r, -2.5)));
            r = random_hundredths(500, 0);
            I32(o + OBJECT_SPEED_Y) = dbl_to_fixed(dbl_add(dbl_add(dbl_from_flt(speed_y), r), -2.5));
            int32_t cheat = U8(g_cheat_level);
            if (cheat) {
                ICOUNT(36);
                int32_t more = (int32_t)random_below((uint32_t)(cheat * 50)) - cheat * 25;
                I32(o + OBJECT_SPEED_X) += dbl_to_fixed(dbl_mul(dbl_from_int(more), 0.02));
                more = (int32_t)random_below((uint32_t)(cheat * 50)) - cheat * 35;
                I32(o + OBJECT_SPEED_Y) += dbl_to_fixed(dbl_mul(dbl_from_int(more), 0.02));
            }
        } else if (force >= EXPLOSION) {                        /* from anywhere of the robot, far up */
            I32(o + OBJECT_Y) += U8(har + HAR_STATE) == STATE_HURT ? -(int32_t)random_below(20) * 256
                                                                   : (-(int32_t)random_below(90) - 5) * 256;
            I32(o + OBJECT_X) += ((int32_t)random_below(80) - 40) * 256;
            I32(o + OBJECT_SPEED_X) = dbl_to_fixed(random_hundredths(1600, -8.0));
            I32(o + OBJECT_SPEED_Y) = dbl_to_fixed(random_hundredths(1600, -14.0));
        } else {
            I32(o + OBJECT_X) = ((int32_t)random_below(15) - 7 + x) * 256;
            I32(o + OBJECT_Y) = ((int32_t)random_below(15) - 7 + y) * 256;
            r = random_hundredths(300, left ? 0 : -1.5);
            double from = dbl_from_flt(speed_x);
            I32(o + OBJECT_SPEED_X) = dbl_to_fixed(left ? dbl_add(dbl_add(from, r), -1.5) : dbl_sub(from, r));
            r = random_hundredths(400, 0);
            I32(o + OBJECT_SPEED_Y) = dbl_to_fixed(dbl_add(dbl_add(dbl_from_flt(speed_y), r), -2.0));
        }
        U8(o + OBJECT_BOUNCE) |= 0x0A;
        object_set_player(o, side + 1);
        U8(o + OBJECT_GRAVITY) = 60;
        U16(o + OBJECT_FRAME) = (uint16_t)random_below(20);
        if (U8(g_arena) != 2 && U8(g_arena) != 4) U8(o + OBJECT_FLAGS) |= 0x40;       /* arenas with walls */
        if (destroyed) particles_add(o, SCRAP_SHOWN - 1, &others);
    }
    cost_free_end();
    U32(g_rand_seed_count) = U32(g_net_frame);
    random_seed(0);
}

/* ---- points ------------------------------------------------------------------------------------- */

void add_points(uint32_t side, int32_t points) { I32(g_points + 4 * side) += points * I32(g_points_factor); }

/* Let `text` and a number of points (0 = none) rise from a robot. `flags` bit 0: they fly to the
   player's points at the top, bit 1: they bring them. The computer gets none. */
void har_show_points(gptr har, gptr text, uint32_t points, uint32_t flags) {
    enum { CHAR = 6, TOP = 30, RIGHT = 319 };
    ICOUNT(125);
    bool computer = U8(har + HAR_INPUT) == 5;
    int32_t target_x = 4, target_y = 33;
    if (computer || U8(g_demo)) points = 0;
    gptr s = g_message_buffer;
    gstrcpy(s, text);
    gstrcpy(s + (uint32_t)strlen(gstr(s)), 0x80195 /* " " */);
    number_format(s + (uint32_t)strlen(gstr(s)), (int32_t)points);
    int32_t length = (int32_t)strlen(gstr(s)) * CHAR;
    ICOUNT(5 * length / CHAR * 6);
    int16_t x = (int16_t)((I32(har + HAR_X) >> 8) - length / 2);
    int16_t y = (int16_t)((I32(har + HAR_Y) >> 8) - 75 + U8(har + HAR_POINTS_Y));
    if (computer) U8(s + (uint32_t)(length / CHAR) - 2) = 0;      /* without the " 0" */
    else if (!points) U8(s) = 0;
    length = (int32_t)strlen(gstr(s)) * CHAR;
    if (U8(har + HAR_FLAGS3) & 0x40) target_x = (int16_t)(316 - length);
    if (y < TOP) y = TOP;
    if (x < 0) x = 0;
    if ((uint32_t)(length + x) > RIGHT) x = (int16_t)(RIGHT - length);
    if (U32(g_fight_over)) x = (int16_t)(160 - length / 2), y = 90;
    int32_t slot = (int16_t)arena_object_add(U32(g_buttons), x, y, 0, 0, s, 15);
    if (slot) {
        ICOUNT(35);
        gptr o = ARENA_OBJECT_AT(U32(g_buttons), slot);
        if (flags & 2) U32(o + OBJECT_POINTS) = points / 100;
        if (flags & 1) {
            I32(o + OBJECT_SPEED_Y) = dbl_to_fixed(dbl_mul(dbl_from_int(target_y - y), 1.0 / 51));
            I32(o + OBJECT_SPEED_X) = dbl_to_fixed(dbl_mul(dbl_from_int(target_x - x), 1.0 / 51));
        }
        U16(o + OBJECT_LIFE) = 51;
    }
    U8(har + HAR_POINTS_Y) += 10;
}

/* ---- damage ------------------------------------------------------------------------------------- */

/* Take damage and stun from a move. */
void har_take_damage(gptr har, int32_t damage_arg, int32_t stun_arg, gptr m) {
    ICOUNT(20);
    int16_t damage = (int16_t)damage_arg, stun = (int16_t)stun_arg;
    if (U32(g_fight_over)) return;
    gptr opponent = U32(har + HAR_OPPONENT);
    if (move_category(m) != CAT_ARENA && damage) {
        ICOUNT(60);
        gptr pilot = har_other_pilot(har);
        int32_t power = (int32_t)pilot_power(pilot);
        if (U8(g_match_kind) == 2) {
            damage = (int16_t)((int16_t)(damage * (power + 20) / 30) + 1);
        } else {
            damage = (int16_t)((int16_t)(damage * (power + 25) / 35) + 1);
            stun = (int16_t)(stun * (power + 35) / 45);
        }
        U16(pilot + PILOT_HITS) = (uint16_t)((U16(pilot + PILOT_HITS) & 0xFE00) | ((U16(pilot + PILOT_HITS) + 1) & 0x1FF));
        U16(pilot + PILOT_DAMAGE_DONE) =
            (uint16_t)((U16(pilot + PILOT_DAMAGE_DONE) & 0xF000) | ((U16(pilot + PILOT_DAMAGE_DONE) + damage) & 0xFFF));
    }
    if (U8(g_match_kind) == 1) {                         /* tournaments: the parts bought for the robot count */
        ICOUNT(25);
        uint32_t part = U8(m + MOVE_PART);
        bool arms = part != 2 && part != 4, legs = part != 1 && part != 3;    /* others use both */
        float factor = arms && legs ? flt_mul(FLT(opponent + HAR_POWER_LEGS), FLT(opponent + HAR_POWER_ARMS))
                                    : FLT(opponent + (arms ? HAR_POWER_ARMS : HAR_POWER_LEGS));
        float hurt = flt_from_int(damage);
        if (arms) hurt = flt_mul(hurt, FLT(opponent + HAR_POWER_ARMS));
        if (legs) hurt = flt_mul(hurt, FLT(opponent + HAR_POWER_LEGS));
        damage = (int16_t)flt_to_int(hurt);
        stun = (int16_t)dbl_to_int(dbl_mul(dbl_from_int(stun), dbl_mul(dbl_from_flt(factor), 10.0 / 13)));
    }
    if (damage) {
        ICOUNT(18);
        gptr pilot = har_pilot(har);
        float hurt = flt_div(flt_from_int(damage), FLT(har + HAR_ARMOR));
        U16(pilot + PILOT_HEALTH) = (uint16_t)flt_to_int(flt_sub(flt_from_int(I16(pilot + PILOT_HEALTH)), hurt));
    }
    if (U8(har + HAR_STATE) == STATE_STUNNED || (U16(har + HAR_STUN_WAIT) && move_category(har_move(opponent)) == CAT_THROW)) {
        ICOUNT(20);
        U32(har + HAR_STUN) = 0;
        U16(har + HAR_STUN_WAIT) = 20;
    } else if (!U16(har + HAR_STUN_WAIT) && stun && I32(har + HAR_STUN) >= 0) {
        ICOUNT(45);
        if (U8(har + HAR_AIR_FLAGS) & 1) stun /= 2;
        double d = dbl_from_int(stun);
        I32(har + HAR_STUN) += dbl_to_fixed(dbl_add(dbl_mul(d, 2.0), 12.0));
        if (U8(har + HAR_CHAIN) & 0x7F) I32(har + HAR_STUN) += dbl_to_fixed(d);
    }
    net_send_health();
}

/* Choose what the computer does after its robot was hit: one of five moods, by the chances (percent)
   of its pilot. */
static void choose_mood(gptr pilot) {
    uint32_t chances[5] = {
        U16(pilot + PILOT_MOOD) >> 4 & 0x7Fu, U16(pilot + PILOT_MOOD + 2) & 0x7Fu, U16(pilot + PILOT_MOOD + 2) >> 7 & 0x7Fu,
        U16(pilot + PILOT_MOOD + 4) & 0x7Fu, U16(pilot + PILOT_MOOD + 4) >> 7 & 0x7Fu,
    };
    for (uint32_t mood = 0; mood < 5; mood++) {
        ICOUNT(10);
        if (chances[mood] <= random_below(100)) continue;
        U8(pilot + PILOT_MOOD) = (uint8_t)((U8(pilot + PILOT_MOOD) & 0xF0) | mood);
        return;
    }
}

/* End a robot's combo, and show it if it had more than 3 hits. */
void har_end_combo(gptr har) {
    ICOUNT(15);
    uint32_t combo = U16(har + HAR_COMBO) & 0x3FF;
    if (combo > 3) {
        ICOUNT(55);
        gptr text = stack_alloc(100);
        call_guest(w_ltoa, combo, text, 10, 0);
        gstrcpy(text + (uint32_t)strlen(gstr(text)), lang_string(0xCA));
        har_show_points(har, text, U16(har + HAR_COMBO_POINTS) * U32(g_points_factor), 0xFF);
        stack_free(100);
    }
    U16(har + HAR_COMBO) &= 0xFC00;
    U16(har + HAR_COMBO_POINTS) = 0;
}

/* Count a hit for the attacker's combo, and for hits on a robot that is already flying. The combo of the
   robot that is hit ends. */
static void count_combo(gptr har, gptr opponent, uint32_t score) {
    ICOUNT(45);
    U16(opponent + HAR_COMBO) = (uint16_t)((U16(opponent + HAR_COMBO) & 0xFC00) | ((U16(opponent + HAR_COMBO) + 1) & 0x3FF));
    U16(opponent + HAR_COMBO_POINTS) += (uint16_t)score;
    har_end_combo(har);
    if (U8(har + HAR_STATE) == STATE_HURT) {
        ICOUNT(23);
        U16(opponent + HAR_CHAIN_POINTS) += (uint16_t)score;
        U8(opponent + HAR_CHAIN) = (uint8_t)((U8(opponent + HAR_CHAIN) & 0x80) | ((U8(opponent + HAR_CHAIN) + 1) & 0x7F));
    }
    if (!(U8(opponent + HAR_CHAIN) & 0x7F)) U16(opponent + HAR_CHAIN_POINTS) = (uint16_t)score;
}

/* The factor of a robot's own weight and strength, as the game rounds it. */
static double fly_factor(int32_t factor) { return dbl_from_flt(flt_from_dbl(dbl_mul(dbl_from_int(factor), 1.0 / 256))); }

/* Throw a robot that was hit in the air on: its speed depends on the move's power, and its script gets
   an ending, a different one when it is beaten or stunned. */
static void keep_flying(gptr har, gptr opponent, gptr m, int32_t away) {
    ICOUNT(30);
    uint32_t category = move_category(m);
    if (U8(har + HAR_SIDE) & HAR_FLYING) {
        ICOUNT(30);
        U8(har + HAR_AIR_FLAGS) |= 1;
        gptr attack = har_move(opponent);
        if (U8(attack + MOVE_NEEDS + 1) & 0x10) U16(opponent + HAR_FLAGS6) = (U16(opponent + HAR_FLAGS6) & 0xC00F) | 0x160;
        if ((U8(attack + MOVE_NEEDS) & 4) && category != CAT_ARENA && move_category(attack) != CAT_THROW) {
            ICOUNT(25);
            bool jumping = move_category(attack) == CAT_JUMPING;
            U32(opponent + HAR_SPEED_X) = 0;
            U32(opponent + HAR_SPEED_Y) = 0;
            U8(opponent + HAR_AIR_FLAGS) = (uint8_t)((U8(opponent + HAR_AIR_FLAGS) & 0xC1) | (jumping ? 0x12 : 0x14));
            if (jumping) I32(opponent + HAR_TICK) = I16(attack + MOVE_TICKS) / 2;
        }
    }
    gptr s = g_message_buffer;
    if (U32(m + MOVE_VICTIM)) gstrcpy(s, U32(m + MOVE_VICTIM));
    bool down = I16(har_pilot(har) + PILOT_HEALTH) < 0 || I32(har + HAR_STUN) >= I32(har + HAR_STUN_MAX);
    gstrcpy(s + (uint32_t)strlen(gstr(s)), down ? 0x80158 /* "-L3-M5000" */ : 0x80162 /* "-L2-M5-L2" */);
    ICOUNT(130 + 6 * strlen(gstr(s)));
    U8(har + HAR_SIDE) |= HAR_FLYING;
    anim_set_script(HURT(har), s);

    uint32_t power = U8(m + MOVE_POWER);
    double up = dbl_add(dbl_mul(dbl_from_flt(flt_sub(30.0f, flt_from_uint(power))), 2.0 / 15), 6.5);
    I32(har + HAR_SPEED_Y) = dbl_to_fixed(dbl_mul(dbl_mul(up, -1.0), fly_factor(I32(har + HAR_FLY_Y))));
    if (U8(opponent + HAR_AIR_FLAGS) & 0x3E) {
        ICOUNT(32);
        up = dbl_add(dbl_mul(dbl_from_uint(power), 2.0 / 21), 3.5);
        I32(har + HAR_SPEED_Y) = dbl_to_fixed(dbl_mul(dbl_mul(up, -1.0), fly_factor(I32(har + HAR_FLY_Y))));
    }
    double across = dbl_mul(dbl_add(dbl_mul(dbl_from_uint(power), 1.0 / 6), 2.0), dbl_from_int(away));
    I32(har + HAR_SPEED_X) = dbl_to_fixed(dbl_mul(across, fly_factor(I32(har + HAR_FLY_X))));
    I32(opponent + HAR_SPEED_X) = fixed_mul(I32(opponent + HAR_SPEED_X), 179);        /* the attacker gets slower */
}

/* A robot takes a hit at (x, y), or from nowhere when they are -1: damage, points and combos, its
   flight and what flies off it. `first` is 0 for the later hits of one move. */
void har_take_hit(gptr har, int32_t x_arg, int32_t y_arg, int32_t damage_arg, int32_t stun_arg, gptr m, uint32_t first) {
    ICOUNT(75);
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg, away = har_faces_left(har) ? 1 : -1;
    int16_t damage = (int16_t)damage_arg, stun = (int16_t)stun_arg;
    uint32_t side = har_side(har), category = move_category(m);
    gptr opponent = U32(har + HAR_OPPONENT), pilot = har_pilot(har), other_pilot = har_other_pilot(har);

    U8(har + HAR_BONUS) &= 0xF9;
    U8(0x8726A) = (uint8_t)side;
    if ((U8(har + HAR_SIDE) & HAR_FLYING) || !har_grounded(har)) U8(m + MOVE_STATE) |= 0x10;
    U8(har + HAR_AI_FLAGS) &= 0x9F;
    choose_mood(pilot);
    U32(har + HAR_HIT_BY) = m;
    int32_t percent = U8(opponent + HAR_DAMAGE_PERCENT) & 0x7F;
    damage = (int16_t)(damage * percent / 100);
    if (percent < 100) damage++;
    stun = (int16_t)(stun * percent / 100);

    /* The values of moves change, which the computer chooses by. */
    ICOUNT(90);
    if (!har_grounded(opponent)) {
        float gain = flt_mul(flt_mul(FLT(other_pilot + PILOT_WEAR), flt_from_int(damage + 10)), 1.0f / 3);
        I32(opponent + HAR_AI_JUMPS) = flt_to_int(flt_add(flt_from_int(I32(opponent + HAR_AI_JUMPS)), gain));
    }
    if (U32(har + HAR_HIT_BY))
        har_wear_move(opponent, U8(m + MOVE_NUMBER), flt_to_int(flt_mul(flt_from_int(-(damage + 4)), FLT(other_pilot + PILOT_WEAR))));
    if (!har_grounded(har)) {
        float loss = flt_mul(flt_mul(FLT(pilot + PILOT_WEAR), flt_from_int(damage + 25)), 0.5f);
        I32(har + HAR_AI_JUMPS) = flt_to_int(flt_sub(flt_from_int(I32(har + HAR_AI_JUMPS)), loss));
    }
    har_wear_move(har, U8(har + HAR_STATE), damage * 2);

    if (har_move(opponent) == m && har_grounded(opponent) && har_grounded(har)) har_face(har, !har_faces_left(opponent));
    if (U8(m + MOVE_STATE) & 2) {                        /* freezes the robot, and hitting it then ends that */
        ICOUNT(18);
        if (U32(har + HAR_FROZEN)) {
            U32(har + HAR_FROZEN) = 0;
            U32(har + HAR_STUN) = 0;
        } else {
            I32(har + HAR_FROZEN) = damage;
            U32(har + HAR_REELING) = 0;
            add_points(side ^ 1, U8(m + MOVE_SCORE));
        }
        return;
    }
    ICOUNT(30);
    U32(har + HAR_FROZEN) = 0;
    U8(opponent + 0x944) |= 1;
    add_points(side ^ 1, U8(m + MOVE_SCORE));
    if (category != CAT_THROW && category != CAT_ARENA && (uint8_t)first && !(U8(m + MOVE_NEXT) & 0x7F))
        count_combo(har, opponent, U8(m + MOVE_SCORE));

    if (!har_grounded(har) && (U8(har + HAR_SIDE) & HAR_FLYING))
        ICOUNT(27), har_take_damage(har, (int16_t)(damage * 100 / 60), (int16_t)(stun * 100 / 50), m);
    else
        ICOUNT(6), har_take_damage(har, damage, stun, m);
    if (category != CAT_ARENA) U8(har + HAR_FACING) &= 0x83;
    U32(opponent + HAR_REELING) = 3;
    if (category == CAT_THROW) return;

    ICOUNT(45);
    U8(har + HAR_STATE) = STATE_HURT;                    /* so the original's script for crouching robots never runs */
    if (U32(m + MOVE_VICTIM)) anim_set_script(HURT(har), U32(m + MOVE_VICTIM));
    if (category != CAT_ARENA) move_count_hit(m);
    U32(har + HAR_TICK) = 0;
    if ((U8(opponent + HAR_PUSHED) & 0x10) && category != CAT_PROJECTILE)
        har_launch(har, -5, -9, 0x8012A /* "A1-s01l50B2-C2-L5-M400" */);
    if (category == CAT_JUMPING && strlen(gstr(m + MOVE_KEYS)) <= 1) {
        uint32_t option = U16(g_options_hi) & 3;         /* KNOCK DOWN: 1 with kicks, 2 with punches, 3 with both */
        uint8_t key = U8(m + MOVE_KEYS);
        if (((option & 1) && key == 'K') || ((option & 2) && key == 'P'))
            har_launch(har, -4, -9, 0x80141 /* "A1-s01l50B2-C2-L5-M400" */);
    }
    if (!har_grounded(har)) {
        keep_flying(har, opponent, m, away);
    } else if (I16(HURT(har) + MOVE_TICKS) < 20) {       /* pushed back, by at least 7 pixels a tick */
        ICOUNT(24);
        double d = dbl_add(dbl_mul(dbl_from_int(I16(HURT(har) + MOVE_TICKS) - 3), 1 / 1.45), 0.5);
        int32_t speed = away * dbl_to_fixed(d);
        if (speed > 0 && speed < 7 * 256) speed = 7 * 256;
        if (speed <= 0 && speed > -7 * 256) speed = -7 * 256;
        I32(har + HAR_SPEED_X) = speed;
    }

    uint32_t force = U8(m + MOVE_BLOCK_TICKS);
    if (x > 0 && y > 0 && !U32(g_fight_over)) {
        ICOUNT(60);
        int32_t count = (force > 3) + (force > 11) + (force > 13) + (force > 15);
        int32_t speed = flt_to_int(flt_from_dbl(dbl_mul(dbl_from_int(I32(har + HAR_SPEED_X)), 1.0 / 256)));
        har_scatter(har, x, y, (uint32_t)speed, (uint32_t)-4, har_faces_left(har), count, side);
    }
    ICOUNT(30);
    uint32_t shake = force * 10;
    U16(g_shake) = (uint16_t)(shake > 20 ? 20 : shake < 6 ? 6 : shake);
    if (I16(pilot + PILOT_HEALTH) < 0 && category == CAT_ARENA) U8(pilot + PILOT_FLAGS) |= 1;
    if (I32(har + HAR_STUN) < 0) {
        ICOUNT(15);
        I32(har + HAR_STUN) -= flt_to_int(flt_mul(flt_from_int(stun * 4), 256.0f));
        if (har_grounded(har) && U8(har + HAR_STATE) == STATE_HURT) {
            gptr s = g_message_buffer;
            gstrcpy(s, U32(HURT(har) + MOVE_SCRIPT));
            ICOUNT(45 + 11 * strlen(gstr(s)));
            gstrcpy(s + (uint32_t)strlen(gstr(s)), 0x8016C /* "-x-20ox-20L1-ox-20L2-x-20zzM1-zzM2" */);
            anim_set_script(HURT(har), s);
        }
    }
    har_run_move_script(har, U8(har + HAR_STATE), I16(har + HAR_TICK));
}

/* Block a move: some damage gets through, the robot is pushed back and stands in its guard for as long
   as the move says. */
void har_block(gptr har, gptr m) {
    ICOUNT(60);
    gptr opponent = U32(har + HAR_OPPONENT), pilot = har_pilot(har);
    int32_t away = har_faces_left(har) ? 1 : -1;
    U32(har + HAR_HIT_BY) = m;
    if (U8(har + HAR_STATE) >= FIRST_ATTACK)
        har_wear_move(opponent, U8(m + MOVE_NUMBER), flt_to_int(flt_mul(FLT(har_other_pilot(har) + PILOT_WEAR), 20.0f)));
    if (I16(pilot + PILOT_HEALTH) < U8(m + MOVE_BLOCK_DAMAGE)) {      /* that would beat it: a hit after all */
        U8(har + HAR_FLAGS) &= (uint8_t)~HAR_BLOCKING;
        har_hit(har, m, 1);
        return;
    }
    ICOUNT(35);
    int32_t ticks = U8(m + MOVE_BLOCK_TICKS);
    int32_t volume = (ticks - 3) * 30;
    volume = volume < 10 ? 10 : volume > 60 ? 60 : volume;
    move_count_hit(m);
    U8(har + HAR_BLOCKED_STATE) = U8(opponent + HAR_STATE);
    if (U8(m + MOVE_THEN) && (U8(opponent + HAR_AI_FLAGS) & 8)) {        /* the attack goes on all the same */
        ICOUNT(34);
        gptr next = MOVE(opponent, U8(har_move(opponent) + MOVE_THEN));
        move_link(next, U8(opponent + HAR_STATE));
        U8(opponent + HAR_STATE) = U8(m + MOVE_THEN);
        U8(m + MOVE_HITS) &= 0xF0;
        U8(opponent + HAR_SIDE) &= (uint8_t)~HAR_MOVED;
        U8(opponent + HAR_FLAGS) &= (uint8_t)~HAR_THROWING;
        U32(opponent + HAR_TICK) = 0;
    }
    if (!ticks) return;
    U8(har + HAR_STATE) = U8(har + HAR_STATE) == STATE_CROUCH ? STATE_BLOCK_LOW : STATE_BLOCK;
    if ((U8(MOVE(har, MOVE_SPARKS) + MOVE_FLAGS) & 0x40) && move_category(m) != CAT_PROJECTILE) {
        ICOUNT(55);
        har_play_sound(har, 6, 0, (uint32_t)volume, 0, 0);
        gptr scrape = MOVE(har, MOVE_SCRAPE);
        int32_t slot = (int16_t)arena_object_add(U32(g_buttons), I16(opponent + HAR_HIT_X), I16(opponent + HAR_HIT_Y), 0, scrape, 0, 0);
        if (slot) {
            gptr o = ARENA_OBJECT_AT(U32(g_buttons), slot);
            U32(o + OBJECT_SCRIPT) = scrape;
            object_mirror(o, har_faces_left(har));
            U32(o + OBJECT_SPEED_X) = U32(har + HAR_SPEED_X);
            object_set_player(o, har_side(har) + 1);
        }
    }
    ICOUNT(120);
    gptr s = g_message_buffer;                          /* the guard, letter A, for `ticks` - 1 ticks */
    gstrcpy(s, 0x8018F /* "A0" */);
    anim_set_script(har_move(har), 0x80192 /* "A0" */);
    int32_t shown = ticks - 1 > 1 ? ticks - 1 : 2;
    double push = dbl_mul(dbl_from_int(away), dbl_add(dbl_mul(dbl_from_int(ticks - 2), 0.7407407407407408 /* 1 / 1.35 */), 1.0));
    I32(har + HAR_SPEED_X) = dbl_to_fixed(push);
    call_guest(w_ltoa, (uint32_t)shown, s + 1, 10, 0);
    U16(pilot + PILOT_HEALTH) -= U8(m + MOVE_BLOCK_DAMAGE);
    U16(har_move(har) + MOVE_TICKS) = (uint16_t)ticks;
    U32(har + HAR_TICK) = 0;
    anim_set_script(har_move(har), s);
    int32_t shake = ticks / 2;
    U16(g_shake) = (uint16_t)(shake < 3 ? 3 : shake > 10 ? 10 : shake);
    /* The original calls an empty function here for a hit with a position. */
}

/* Go on with move `then` after move `m` has hit `har`: the attacker's robot takes it up at once, and the
   script it gives the robot that is hit replaces the one of `m`. */
static void attack_goes_on(gptr har, gptr opponent, gptr m, uint32_t then) {
    ICOUNT(75);
    gptr next = MOVE(opponent, U8(har_move(opponent) + MOVE_THEN));
    move_link(next, U8(opponent + HAR_STATE));
    next = MOVE(opponent, then);
    U8(opponent + HAR_STATE) = (uint8_t)then;
    if (move_category(next) == CAT_THROW) U8(opponent + HAR_FLAGS) |= HAR_THROWING;
    U8(opponent + HAR_SIDE) &= (uint8_t)~HAR_MOVED;
    U8(next + MOVE_HITS) = 0x10;
    U32(opponent + HAR_TICK) = 0;
    U8(opponent + HAR_LINKED) |= 0x80;
}

/* Move `m` hits robot `har`, or tries to. Returns 0 if it doesn't, 1 if it did or was blocked, and 100
   for moves that only go on. `first` is 0 for the hits of moves that follow in the same tick. */
uint32_t har_hit(gptr har, gptr m, uint32_t first) {
    ICOUNT(60);
    gptr opponent = U32(har + HAR_OPPONENT);
    uint32_t category = move_category(m), state = U8(har + HAR_STATE);
    if (category == CAT_ARENA && U32(g_fight_over)) return 0;
    if (U8(har + HAR_OPEN) && !(U8(m + MOVE_STATE) & 0x10)) {
        ICOUNT(9);
        U8(opponent + HAR_FLAGS) &= (uint8_t)~HAR_THROWING;
        U16(har + HAR_IMMUNE) = 0;
        U8(har + HAR_FLAGS) = (uint8_t)((U8(har + HAR_FLAGS) & ~HAR_BLOCKING) | HAR_CAN_BE_HIT);
    }
    if ((state == STATE_BLOCK_LOW || state == STATE_BLOCK) && category != CAT_ARENA) {
        ICOUNT(20);
        if (!move_has_hits_left(har_move(opponent)) && (U8(opponent + HAR_PUSHED) & 2)) {
            U32(har + HAR_TICK) = 0;                     /* stay in the guard */
            return 0;
        }
        if (move_has_hits_left(m)) {
            uint8_t direction = U8(har + HAR_DIRECTION);
            U8(har + HAR_STATE) = (uint8_t)(state = direction >= 4 && direction <= 6 ? STATE_CROUCH : STATE_STAND);
        }
    }
    if (!move_has_hits_left(m)) return 0;

    if (category != CAT_THROW && arena_object_hit(U32(g_buttons), I16(opponent + HAR_HIT_X), I16(opponent + HAR_HIT_Y), (int32_t)har_side(har))) {
        ICOUNT(18);                                      /* its projectile gets in the way: 40% less damage from now on */
        uint32_t percent = U8(har + HAR_DAMAGE_PERCENT) & 0x7F;
        U8(har + HAR_FLAGS) &= (uint8_t)~HAR_BLOCKING;
        U8(har + HAR_DAMAGE_PERCENT) =
            (uint8_t)((U8(har + HAR_DAMAGE_PERCENT) & 0x80) | (dbl_to_uint(dbl_mul(dbl_from_uint(percent), 0.6)) & 0x7F));
    }
    arena_objects_after_hit(U32(g_buttons), (int32_t)har_side(har) + 1);
    ICOUNT(50);
    if ((har_immune(har, m) || !(U8(har + HAR_FLAGS) & HAR_CAN_BE_HIT)) && !(U8(opponent + HAR_FLAGS) & HAR_THROWING)) return 0;
    if (category == CAT_THROW) U32(har + HAR_FROZEN) = 0;
    uint32_t then = U8(m + MOVE_THEN);
    bool throws = then && move_category(MOVE(opponent, then)) == CAT_THROW;
    if (throws && (int16_t)object_target_distance(har) > U8(m + MOVE_RANGE) && !(U8(m + MOVE_NEEDS) & 2)) return 0;

    if (U8(har + HAR_FACING) & 1) U8(har + HAR_FLAGS) &= (uint8_t)~HAR_BLOCKING;
    if (U8(har + HAR_FLAGS) & HAR_BLOCKING) {
        ICOUNT(30);
        bool low = state == STATE_CROUCH || state == STATE_BLOCK_LOW, high = state == STATE_STAND || state == STATE_BLOCK;
        bool blocked = (category == CAT_PROJECTILE || category == CAT_SPECIAL) && (low || high);
        if (category == CAT_LOW || category == CAT_MIDDLE || category == CAT_HIGH) blocked |= low;
        if (category == CAT_HIGH || category == CAT_JUMPING || category == CAT_MIDDLE) blocked |= high;
        if (blocked) {
            har_block(har, m);
            return 1;
        }
    }
    if (throws && !(U8(har + HAR_FACING) & 0x80)) {
        ICOUNT(20);
        if (U8(har + HAR_FLAGS) & 0x0F) return 0;
        if (U32(har + HAR_REELING) && (U8(m + MOVE_POWER) || har_grounded(opponent))) return 0;
        move_count_hit(m);
    }
    if (har_faces_left(har) == har_faces_left(opponent) && !(U8(m + MOVE_STATE) & 2)) har_face(har, !har_faces_left(har));
    if (state == STATE_STUNNED && category == CAT_THROW) {
        U32(har + HAR_STUN) = 0;
        U16(har + HAR_STUN_WAIT) = 20;
    }

    gptr next = MOVE(opponent, then);
    if (then && then < MOVES && (U8(next + MOVE_FLAGS) & 0x40)) {
        ICOUNT(15);
        if (U8(m + MOVE_NEEDS) & 2) return 100;
        attack_goes_on(har, opponent, m, then);
        if (state != STATE_HURT) first = 0;
        if (!(U8(opponent + HAR_CHAIN) & 0x80)) {
            ICOUNT(30);
            uint32_t number = U8(m + MOVE_NUMBER);
            if (then != number && U8(next + MOVE_THEN) != number && U8(next + MOVE_NUMBER) != then)
                har_hit(har, next, !(move_category(next) == CAT_THROW && U8(m + MOVE_POWER)));
            gptr script = U32(next + MOVE_VICTIM);
            if (script && strlen(gstr(script)) > 2) anim_set_script(HURT(har), script);
        }
        U8(m + MOVE_HITS) &= 0xF0;
    }

    gptr script = U32(m + MOVE_VICTIM);
    if (category == CAT_THROW) {
        ICOUNT(20);
        U8(har + HAR_STATE) = STATE_HURT;
        if (script) anim_set_script(HURT(har), script);
        U8(har + HAR_FLAGS) &= (uint8_t)~HAR_THROWING;
        U32(har + HAR_TICK) = U32(opponent + HAR_TICK);
        if (U32(opponent + HAR_TICK) == 1) {
            U32(har + HAR_SPEED_X) = 0;
            U32(har + HAR_SPEED_Y) = 0;
            har_face(har, !har_faces_left(opponent));
        }
    } else if (U8(m + MOVE_POWER) || throws) {
        ICOUNT(20);
        uint32_t power = U8(m + MOVE_POWER);
        har_take_hit(har, I16(opponent + HAR_HIT_X), I16(opponent + HAR_HIT_Y), (int32_t)power, (int32_t)power, m, (uint8_t)first);
        script = U32(m + MOVE_VICTIM);
        if (category != CAT_JUMPING && script && U8(script) == 'k') {   /* "k" and a script: thrown away from the attacker */
            har_face(har, !har_faces_left(opponent));
            har_launch(har, -5, -8, script + 1);
        }
    }
    if (!(U8(opponent + HAR_CHAIN) & 0x80) && then && U32(next + MOVE_VICTIM)) anim_set_script(HURT(har), U32(next + MOVE_VICTIM));

    ICOUNT(20);
    if (I16(har_pilot(har) + PILOT_HEALTH) >= 0) return 1;
    gptr s = g_message_buffer;                          /* beaten: explosions at the end */
    gstrcpy(s, U32(har_move(har) + MOVE_SCRIPT));
    uint32_t length = (uint32_t)strlen(gstr(s));
    ICOUNT(60 + 18 * length);
    uint8_t letter = U8(s + length - 2);
    if (letter == 'A' || letter == 'D' || letter == 'G') {
        gptr end = s + length - 3;
        gstrcpy(end + (uint32_t)strlen(gstr(end)), 0x80102 /* "-x-20ox-20L1-ox-20L2-x-20s4l25sp13M1-M2" */);
    }
    anim_set_script(har_move(har), s);
    return 1;
}

/* ---- the arena hurts ----------------------------------------------------------------------------- */

/* Hurt robot `side` with a hit from nowhere, carried out by a temporary move. */
void har_hurt(uint32_t power, gptr script, uint32_t category, uint32_t side) {
    ICOUNT(30);
    gptr m = stack_alloc(0x238), har = U32(g_player1 + 4 * (uint8_t)side);
    if (FIXED) gmemset(m, 0, 0x230);    /* move_init leaves some fields alone */
    move_init(m);
    U8(m + MOVE_CATEGORY) = (uint8_t)category;
    U8(m + MOVE_POWER) = (uint8_t)power;
    if (script && FIXED) {
        str_assign(m + MOVE_VICTIM, script);
        har_take_hit(har, -1, -1, (int16_t)power, (int16_t)power, m, 1);
        U32(har + HAR_HIT_BY) = 0;      /* the move is gone after this */
    }
    move_free(m);
    stack_free(0x238);
}

/* Robot `side` was thrown against the wall at (x, y): the wall's animation, its damage if it has any
   (electric walls), points for the other player and `count` pieces of dust. */
void har_hit_wall(int32_t x_arg, int32_t y_arg, uint32_t count_arg, uint32_t side_arg) {
    enum { LEFT_WALL = 20, RIGHT_WALL = 21, SPARKS = 22, DUST = 24, WALL_DAMAGE = BTN_GROUP, WALL_POINTS = 0x37F };
    ICOUNT(65);
    int32_t x = (int16_t)x_arg, y = (int16_t)y_arg, count = (uint8_t)count_arg;
    uint32_t side = (uint8_t)side_arg;
    bool left = x < 160;
    gptr arena = U32(g_buttons), wall = BUTTON(arena, left ? LEFT_WALL : RIGHT_WALL);
    uint32_t damage = U8(wall + WALL_DAMAGE);
    bool hazards = U8(g_options) & 0x10;
    if (((U8(g_options) & 0x80) && !damage) || (hazards && damage)) {
        U16(wall + BTN_FRAME) = 0;
        U8(wall + BTN_FLAGS) |= 1;
    }
    if ((U8(BUTTON(arena, SPARKS) + BTN_STYLE) & 0x40) && hazards) {
        ICOUNT(20);
        int32_t slot = (int16_t)arena_object_add(arena, x, y, SPARKS, 0, 0, 10);
        if (slot) {
            gptr o = ARENA_OBJECT_AT(arena, slot);
            if (left) U16(o + OBJECT_DRAW_FLAGS) = 1;
            U8(o + OBJECT_FLAGS) |= side ? 0x10 : 4;
        }
    }
    if (!damage) anim_set_script(HURT(U32(g_player1 + 4 * side)), left ? 0x8001D : 0x8004F /* "hQ10-x-3Q5-x-2L5-x-2M900" */);
    else if (hazards) {
        ESP -= 32;                                      /* what the original has on the stack here */
        har_hurt(damage, left ? 0x80004 : 0x80036 /* the same */, CAT_ARENA, side);
        ESP += 32;
    }
    add_points(side ^ 1, U8(wall + WALL_POINTS));
    U16(g_shake) = 25;

    if (!(U8(BUTTON(arena, DUST) + BTN_STYLE) & 0x40)) return;
    cost_free_begin();
    for (int32_t i = 0; i < count; i++) {
        ICOUNT(75);
        int32_t at_y = i * 60 / count + (int32_t)random_below((uint32_t)(60 / count + 1)) + y - 60 - 10;
        int32_t at_x = (int32_t)random_below(10);
        int32_t slot = (int16_t)arena_object_add(arena, (int16_t)(left ? x + at_x : x - at_x), (int16_t)at_y, DUST, 0, 0, 2);
        if (!slot) continue;
        gptr o = ARENA_OBJECT_AT(arena, slot);
        if (!left) U16(o + OBJECT_DRAW_FLAGS) = 1;
        object_skip_frames(o, random_below(3) + 1);
    }
    cost_free_end();
}
