/* melee.cpp - what a robot's player wants it to do: reading the controls, and the computer's decisions,
 * rewritten from the recompiled code. */
#include <stdlib.h>

#include "har.h"

/* Directions as in the high nibble of an input, for a robot that faces right. */
enum { UP = 1, UP_FORWARD, FORWARD, DOWN_FORWARD, DOWN, DOWN_BACK, BACK, UP_BACK };

/* Bits of HAR_AI_FLAGS. */
enum { AI_FORWARD = 0x02, AI_BACK = 0x04, AI_THROW = 0x20, AI_LOW = 0x40 };

/* What the computer does after a hit, PILOT_MOOD. */
enum { MOOD_WILD = 1, MOOD_JUMPS = 2, MOOD_BLOCKS = 3, MOOD_ANGRY = 4 };

/* Bits of a robot that say what its player should answer to. */
#define DEFENDS(har) (U8((har) + HAR_LINKED) & 8)               /* the opponent attacks */
#define ATTACKS(har) (U8((har) + HAR_JUMP_FLAGS) & 0x20)        /* a chance to attack */

#define OBJECT_HEIGHT 0x90E6C           /* int16: how high above the ground the object is that comes close */
#define THROW_RANGE I16(g_throw_range)        /* the setting, in percent */
#define CPU_LEVEL U8(g_cpu_level)

static uint32_t mood(gptr har) { return U16(har_pilot(har) + PILOT_MOOD) & 0x0F; }
static bool chance(uint32_t of, int32_t n) { ICOUNT(9); return (int32_t)random_below(of) < n; }         /* n out of `of` */
static bool in_10000(int32_t n) { return chance(10001, n); }
static void go(gptr har, uint32_t direction) { ICOUNT(5), U8(har + HAR_AI_INPUT) = (uint8_t)((U8(har + HAR_AI_INPUT) & 0x0F) | direction << 4); }
static uint32_t current_state(gptr har) { return U8(har + HAR_STATE); }

/* ---- the computer chooses a move ---------------------------------------------------------------------- */

/* Choose a move that goes well with the opponent's move `m`, or an object's, and enter its keys. The
   moves are tried in random order. Each says in bits (+0x1E4) what it is good for; `wanted` has those that
   fit, `needed` those it can't do without. */
void ai_answer_move(gptr har, gptr m) {
    enum { MOVE_AIMS = 0x1E4, ORDER = 0x90E70 };
    ICOUNT(75 + 12 + MOVES * 24);
    gptr opponent = U32(har + HAR_OPPONENT), pilot = har_pilot(har);
    uint32_t state = current_state(opponent), wanted = 0, needed = 0, weight = 7, range = har_range(har);
    bool other = U8(m + MOVE_NUMBER) != state;           /* not the opponent's current move: an object */
    int32_t max = I16(pilot + PILOT_HEALTH_MAX), skill = I32(har + HAR_AI_SKILL);
    skill += (max - I16(pilot + PILOT_HEALTH)) * skill / max * 2 / 3;       /* better with less health left */
    if (other) needed = 0xFFFF, weight = 70;
    if (mood(har) == MOOD_BLOCKS) skill = skill / 4 < 5 ? 5 : skill / 4;

    for (uint32_t i = 0; i < MOVES; i++) U8(ORDER + i) = (uint8_t)i;
    for (uint32_t i = 0; i < MOVES; i++) {
        uint32_t k = random_below(MOVES);
        uint8_t t = U8(ORDER + i);
        U8(ORDER + i) = U8(ORDER + k);
        U8(ORDER + k) = t;
    }
    if (!(U8(opponent + HAR_FLAGS) & HAR_CAN_BE_HIT)) return;
    int32_t ahead = I32(opponent + HAR_X) - I32(har + HAR_X);
    if (har_faces_left(har) ? ahead >= 0 : -ahead >= 0) return;
    if (state == STATE_STUNNED && har_grounded(har) && (int16_t)object_target_distance(har) > 55) return;

    ICOUNT(150);
    uint32_t category = move_category(m);
    if (category == CAT_HIGH || state == STATE_STAND) wanted |= 0x02;
    if (category == CAT_LOW || state == STATE_CROUCH) wanted |= 0x04;
    if (category == CAT_MIDDLE) wanted |= 0x08;
    if (!other && range <= 3) {
        static const struct { uint16_t aim; uint8_t weight; } in_air[4] = {{0x80, 35}, {0x01, 28}, {0x20, 9}, {0x40, 0}},
                                                             on_ground[4] = {{0x100, 35}, {0x200, 20}, {0x400, 15}, {0x800, 11}};
        bool grounded = har_grounded(opponent);
        wanted |= (grounded ? on_ground : in_air)[range].aim;
        needed |= (grounded ? on_ground : in_air)[range].aim;
        weight = (grounded ? on_ground : in_air)[range].weight;
        if (grounded && range >= 2 && DEFENDS(har) && !ATTACKS(har)) weight = range == 2 ? 11 : 14;
    }
    if (!har_grounded(opponent) && !other && DEFENDS(har)) weight >>= 1;
    if (category == CAT_PROJECTILE) wanted = I16(OBJECT_HEIGHT) > U8(har + 0x8E3) + 12 ? 0x10 : 0x2000;
    if (ATTACKS(har)) weight *= 2;
    else if (DEFENDS(har)) weight >>= 1;
    uint32_t may_start = U16(har + HAR_MAY_START);
    if (may_start && may_start != 0xFFFF) weight = har_grounded(har) ? weight * 2 : weight >> 1;
    if (!har_grounded(opponent)) {
        if (U8(m + MOVE_THEN)) weight >>= 3;
        else if (!ATTACKS(har)) weight >>= 1;
    }
    bool blocking = U8(opponent + HAR_FLAGS) & HAR_BLOCKING, helpless = I32(opponent + HAR_STUN) < 0 || U32(opponent + HAR_FROZEN);
    if (!blocking) weight *= 2;
    if (!har_grounded(opponent) && ATTACKS(har)) weight <<= 3;
    if (helpless && chance(3000, skill) && THROW_RANGE > 90) U8(har + HAR_AI_FLAGS) |= AI_THROW;
    if (mood(har) == MOOD_ANGRY && helpless && chance(1000, skill) && THROW_RANGE > 90) U8(har + HAR_AI_FLAGS) |= AI_THROW;
    if ((U8(har + HAR_AI_FLAGS) & AI_THROW) && !other) weight = 0;
    if (!har_grounded(har)) {
        static const uint8_t jumping[4] = {140, 115, 40, 2};
        if (range <= 3) weight = jumping[range];
        weight <<= 2;
        if (!har_grounded(opponent)) weight *= 2;
    }
    if (mood(har) == MOOD_WILD) weight *= 2;
    if (!har_grounded(opponent)) {
        if (I32(opponent + HAR_SPEED_Y) < -5 * 256) weight <<= 2;
        if (I32(opponent + HAR_SPEED_Y) < 2 * 256) weight *= 2;
    }
    gptr current = har_move(opponent);
    bool still_hits = U32(opponent + HAR_TICK) < U32(current + MOVE_LAST_HIT) && move_has_hits_left(current);
    if (!still_hits && (U8(current + MOVE_POWER) || U8(current + MOVE_THEN)) && range < 2 && !other && state >= FIRST_ATTACK) {
        U8(har + HAR_JUMP_FLAGS) |= 0x20;                /* it missed: strike back */
        U8(har + HAR_LINKED) &= 0xF7;
        weight = (uint32_t)scale_by_factor((int32_t)weight, I16(pilot + 0xC6)) << 2;
    }
    if (!blocking) weight *= 2;
    int32_t until_last_hit = (int32_t)(U32(current + MOVE_LAST_HIT) - U32(opponent + HAR_TICK));

    for (uint32_t i = FIRST_ATTACK; i < MOVES; i++) {
        ICOUNT(16);
        gptr a = MOVE(har, U8(ORDER + i));
        if (!(uint16_t)har_can_start(har, U8(ORDER + i))) continue;
        uint32_t aims = U16(a + MOVE_AIMS), kind = move_category(a);
        if (!(U8(a + MOVE_FLAGS) & 0x40) || !(aims & wanted)) continue;
        ICOUNT(270);
        int32_t odds = 3650, special = 100;              /* the less a move is good for, the more special it is */
        for (uint32_t bit = 0; bit < 16; bit++)
            if (aims >> bit & 1) special >>= 1;
        if (other) special = 180;
        special++;
        if (kind == CAT_THROW) {
            ICOUNT(25);
            special = 100;
            odds >>= 1;
            if (DEFENDS(har)) odds >>= 1;
            if (U8(har + HAR_AI_FLAGS) & AI_THROW) {
                odds >>= 1;
                if (!random_below((uint32_t)skill)) U8(har + HAR_AI_FLAGS) &= (uint8_t)~AI_THROW;
            }
            if (ATTACKS(har)) odds >>= 1;
            weight = (uint32_t)skill * 2;
        }
        bool not_low = (U8(har + HAR_AI_FLAGS) & AI_LOW) && kind != CAT_LOW && kind != CAT_THROW;
        int32_t first_hit = I32(a + MOVE_FIRST_HIT);
        if (not_low) odds *= 6;
        if (har_grounded(opponent) && until_last_hit > first_hit && !other && state >= FIRST_ATTACK) {        /* quick enough? */
            ICOUNT(26);
            odds = scale_by_factor(odds >> 1, I16(pilot + 0xC4));
            odds = scale_by_factor(odds, I32(MOVE(opponent, U8(m + MOVE_NUMBER)) + MOVE_VALUE) / 6);
        }
        if (ATTACKS(har) && !other) odds = scale_by_factor(odds, U8(a + MOVE_POWER) * 2);
        if (mood(har) == MOOD_ANGRY) {
            if (state >= FIRST_ATTACK && har_grounded(opponent) && until_last_hit > first_hit + 1) odds >>= 2;
            if (not_low) odds = (int32_t)((uint32_t)odds << 2);
        }
        if (state == STATE_HURT && (uint32_t)I16(opponent + 0x970 + STATE_HURT * 0x230 + MOVE_TICKS) - U32(opponent + HAR_TICK) > (uint32_t)first_hit)
            odds = scale_by_factor(odds, U8(a + MOVE_POWER) * 16 + 320);
        odds = scale_by_factor(odds, I32(a + MOVE_VALUE)) + (odds >> 3);
        if (!(aims & needed)) continue;
        if (random_below((uint32_t)odds * 2) > (uint32_t)special * weight * (uint32_t)skill >> 7) continue;
        har_press_keys(har, a + MOVE_KEYS);
        return;
    }
}

/* ---- the computer reacts to objects ------------------------------------------------------------------ */

struct near_object { gptr o, move; int32_t distance, category; bool behind; };

/* An object of the opponent, such as a projectile, is near: jump over it, duck, or hit it. */
static void answer_object(gptr har, gptr opponent, struct near_object *n, int32_t nerve) {
    enum { DUCK = DOWN << 4 };
    ICOUNT(130);
    gptr o = n->o;
    int32_t x = I32(har + HAR_X), at = I32(o + OBJECT_X), distance = n->distance = abs((at - x) >> 8);
    int32_t skill = I32(har + HAR_AI_SKILL);
    n->behind = har_faces_left(har) ? x + 25 < at : x - 25 > at;       /* 25/256 of a pixel, as in the original */
    if (n->behind) U32(har + HAR_AI_SEEN_OBJECT) = 0;
    int32_t height = I16(OBJECT_HEIGHT) = (int16_t)(190 - (I32(o + OBJECT_Y) >> 8));
    n->move = U32(o + OBJECT_SCRIPT);
    n->category = (int32_t)move_category(n->move);
    bool can_hit = U8(o + OBJECT_LAYER) & 0x10;
    int32_t odds = scale_by_factor(10001, I32(n->move + MOVE_VALUE));
    if (I16(o + OBJECT_FRAME) >= I32(n->move + MOVE_LAST_HIT) || (can_hit && chance((uint32_t)odds, skill * 20))) {
        if (!can_hit) return;
        ICOUNT(20);
        if (distance < 120) har_set_range(har, distance < 40 ? 0 : distance < 80 ? 1 : 2);
        ai_answer_move(har, n->move);
        return;
    }

    ICOUNT(80);
    odds = scale_by_factor(5000, I32(opponent + HAR_AI_JUMPS));
    uint32_t of = (uint32_t)odds, number = U8(n->move + MOVE_NUMBER);
    if (distance < 200 && distance > 70 && height < 40 && chance(of, nerve * 60)) go(har, UP_FORWARD);
    if (distance < 160 && distance > 90 && height < 60 && chance(of, skill * 12)) {
        go(har, UP_FORWARD);
        har_queue_input(har, DUCK);
    }
    if (distance < 90 && distance > 60 && height < 40 && chance(of, skill * 25)) go(har, UP);
    if (distance < 120 && height > 35 && in_10000(nerve * 40)) {
        U32(har + HAR_AI_SEEN_OBJECT) = number;
        go(har, DOWN_BACK);
    }
    if (distance < 200 && distance > 85 && height < 65 && chance(of, nerve * 35 + 200)) go(har, UP_FORWARD);
    if (distance < 160 && distance > 120 && height < 80 && chance(of, nerve * 22 + 200)) go(har, UP_FORWARD);
    if (!random_below(4)) har_queue_input(har, DUCK);
    if (distance < 90 && height < 30 && n->category == CAT_LOW) {
        if (in_10000(nerve * 60)) {
            U32(har + HAR_AI_SEEN_OBJECT) = number;
            go(har, DOWN_BACK);
        }
    } else if (distance < 60 && (in_10000(nerve * 120) || current_state(har) == STATE_CROUCH)) {
        go(har, n->category == CAT_JUMPING ? BACK : DOWN_BACK);
        U32(har + HAR_AI_SEEN_OBJECT) = number;
    }
    if (can_hit && n->behind && distance && in_10000(nerve * 100)) {
        U8(har + HAR_AI_FLAGS) |= AI_FORWARD;
        go(har, FORWARD);
    }
}

/* Block an object that is close. */
static void block_object(gptr har, const struct near_object *n, int32_t nerve) {
    if (!har_grounded(har)) return;
    ICOUNT(60);
    uint32_t number = U8(n->move + MOVE_NUMBER);
    if (n->distance < 95 && I16(OBJECT_HEIGHT) < 90 && n->category != CAT_JUMPING && in_10000(nerve * 100) &&
        U8(har + HAR_AI_INPUT) >> 4 != UP_FORWARD) {
        go(har, DOWN_BACK);
        U32(har + HAR_AI_SEEN_OBJECT) = number;
    }
    if (number == U32(har + HAR_AI_SEEN_OBJECT) && n->distance < 75) {
        U8(har + HAR_AI_INPUT) &= 0xFC;
        go(har, n->category == CAT_JUMPING ? BACK : DOWN_BACK);
    }
    if (n->distance < 100 && !(U8(n->o + OBJECT_LAYER) & 0x10) && har_range(har) < 3) ai_answer_move(har, n->move);
}

/* ---- the computer's decisions -------------------------------------------------------------------------- */

/* Walk, jump and duck by the robot's likings and the pilot's mood. */
static void choose_direction(gptr har, gptr opponent, int32_t nerve) {
    ICOUNT(130);
    int32_t forward = I32(har + HAR_AI_FORWARD), back = I32(har + HAR_AI_BACK), jumps = I32(har + HAR_AI_JUMPS);
    int32_t range = (int32_t)har_range(har), skill = I32(har + HAR_AI_SKILL);
    uint32_t feels = mood(har);
    uint8_t *flags = &U8(har + HAR_AI_FLAGS);
    bool in_air = !har_grounded(opponent);
    if (current_state(opponent) == STATE_CROUCH) {
        bool blocking = U8(opponent + HAR_FLAGS) & HAR_BLOCKING;
        if ((blocking && in_10000(nerve * 10 + 20) && THROW_RANGE > 90) || (in_10000(nerve * 4 + 20) && THROW_RANGE > 90)) *flags |= AI_THROW;
        if (!blocking && in_10000(nerve * 10 + 20)) *flags |= AI_LOW;
    }
    if (U32(opponent + HAR_FROZEN) || current_state(opponent) == STATE_STUNNED) {
        U8(har + HAR_JUMP_FLAGS) |= 0x20;
        *flags |= AI_FORWARD;
        U8(har + HAR_LINKED) &= 0xF7;
    }
    if (*flags & AI_FORWARD) {
        if (in_10000(300)) *flags &= (uint8_t)~AI_FORWARD;
        go(har, FORWARD);
    } else if (in_10000((ATTACKS(har) ? 15 * skill : 0) + forward * 14 + 320)) {
        *flags |= AI_FORWARD;
    }
    if (*flags & AI_BACK) {
        if (in_10000(forward * 6 + 160)) *flags &= (uint8_t)~AI_BACK;
        go(har, BACK);
    } else if (in_10000(back * 12 + 150)) {
        *flags |= AI_BACK;
    }
    if ((*flags & AI_BACK) && (*flags & AI_FORWARD)) *flags &= (uint8_t)~(AI_BACK | AI_FORWARD);

    if (in_air && in_10000(jumps + 90 + (feels == MOOD_ANGRY ? skill : 0))) go(har, UP_BACK);
    if ((*flags & AI_FORWARD) && in_10000(jumps + 70)) go(har, UP_FORWARD);
    if (range != 3 && in_10000(range * jumps * 2 + 80)) go(har, UP_FORWARD);
    if (feels == MOOD_JUMPS && (*flags & AI_FORWARD) && in_10000(jumps + 70)) go(har, UP_FORWARD);
    if ((*flags & AI_BACK) && in_10000(jumps + 50)) go(har, UP_BACK);
    if (feels == MOOD_JUMPS && (*flags & AI_BACK) && in_10000(jumps + 50)) go(har, UP_BACK);
    if (in_air && range > 1) random_below(10001);        /* for nothing, as in the original */
    if (feels == MOOD_JUMPS && (chance(5000, jumps * 3 + 90) || (chance(5000, jumps * 5 + 100) && in_air))) {
        if (chance(15, 10)) go(har, UP_FORWARD);
        if (chance(15, 5)) go(har, UP);
        if (chance(15, 7)) go(har, UP_BACK);
    }
    if (in_10000(jumps * 2 + 90) || (in_10000(jumps * 4 + 100) && in_air)) {
        if (chance(5, 10)) go(har, UP_FORWARD);          /* always */
        if (chance(5, 6)) go(har, UP);
        if (chance(5, 7)) go(har, UP_BACK);
    }
}

/* Is it time to block the opponent's move? */
static bool blocks(gptr har, gptr opponent, int32_t nerve) {
    ICOUNT(60);
    gptr m = har_move(opponent);
    uint32_t state = current_state(opponent), range = har_range(har);
    int32_t odds = 10001 >> 1, value = I32(m + MOVE_VALUE);
    if (U32(m + MOVE_FIRST_HIT) + 2 > U32(opponent + HAR_TICK) && state >= FIRST_ATTACK)
        odds = scale_by_factor(10001, 500 / (I32(m + MOVE_FIRST_HIT) + 1));
    if (state >= FIRST_ATTACK && value > 0) odds = scale_by_factor(odds, value);
    if (!har_grounded(opponent)) odds >>= 2;
    if (current_state(har) == STATE_GET_UP) odds >>= 4;
    static const uint8_t factor[3] = {64, 32, 8};
    if (range > 2 || !chance((uint32_t)odds, nerve * factor[range])) return false;
    har_update_move_state(har, m);
    return true;
}

/* The fight is over: scrap or destroy the opponent, if this robot has won. */
static void finish_opponent(gptr har) {
    ICOUNT(8);
    if (!U32(g_fight_over) || random_below(2) || pilot_beaten(har_pilot(har)) || U8(g_match_kind) != 2 || CPU_LEVEL < 3) return;
    for (int32_t i = 0; i < MOVES; i++) {
        ICOUNT(24);
        if (!(uint16_t)har_can_start(har, i)) continue;
        gptr m = MOVE(har, i);
        uint32_t category = move_category(m);
        if ((category == CAT_SCRAP && !random_below(300)) ||
            ((category == CAT_DESTRUCTION || category == CAT_SPECIAL) && !random_below(100) && CPU_LEVEL >= 4)) {
            har_press_keys(har, m + MOVE_KEYS);
            return;
        }
    }
}

/* Decide what the computer's robot does, and leave it as an input at HAR_AI_INPUT. Whole moves go into
   the queue of its inputs at once. */
static void ai_decide(gptr har) {
    ICOUNT(110);
    gptr opponent = U32(har + HAR_OPPONENT), current = har_move(opponent);
    int32_t nerve = I32(har + HAR_AI_BLOCKS) / 4 + 2;
    U8(har + 0x944) &= 0xE1;
    if (mood(har) == MOOD_BLOCKS) nerve *= 3;
    if (mood(har) == MOOD_ANGRY) nerve *= 2;
    if (!(U8(har + HAR_SIDE) & HAR_BUSY)) U16(har + HAR_MAY_START) = 0xFFFF;
    if (U32(g_fight_wait) || U32(har + HAR_FROZEN)) return;
    if (DEFENDS(har) && !ATTACKS(har) && current_state(opponent) == U32(har + HAR_AI_SEEN) &&
        U32(current + MOVE_LAST_HIT) > U32(opponent + HAR_TICK) && move_has_hits_left(current)) {
        har_update_move_state(har, current);             /* go on blocking */
        U8(har + HAR_AI_INPUT) &= 0xFC;
        return;
    }
    if (U32(g_fight_over) && (U8(g_match_kind) == 1 || CPU_LEVEL < 5)) return;

    ICOUNT(110);
    int32_t dx = (I32(opponent + HAR_X) - I32(har + HAR_X)) >> 8, dy = (I32(opponent + HAR_Y) - I32(har + HAR_Y)) >> 8;
    int32_t distance = (int32_t)fixed_sqrt((int32_t)((uint32_t)(dx * dx + dy * dy) << 8)) >> 8;
    if (!har_grounded(har)) distance = distance * 3 / 5;
    har_set_range(har, distance < 40 ? 0 : distance < 85 ? 1 : distance < 140 ? 2 : 3);
    U8(har + HAR_AI_INPUT) &= 0x0C;
    U8(har + HAR_JUMP_FLAGS) &= 0xDF;
    U8(har + HAR_LINKED) &= 0xF7;
    if (U8(current + MOVE_POWER) || U8(current + MOVE_THEN)) {
        U8(har + HAR_LINKED) |= 8;
        U8(har + HAR_AI_FLAGS) &= (uint8_t)~(AI_THROW | AI_LOW);
    }
    if (U8(har + HAR_AI_FLAGS) & AI_THROW) U8(har + HAR_AI_FLAGS) &= (uint8_t)~AI_LOW;
    int32_t skill = I32(har + HAR_AI_SKILL);
    bool all_hits_made = (U8(current + MOVE_HITS) & 0x0F) >= (U8(current + MOVE_HITS_TOTAL) & 0x0F);
    if (!har_grounded(opponent) && all_hits_made && !(U8(opponent + HAR_SIDE) & HAR_MOVED) && har_range(har) < 2 &&
        (int32_t)random_below((uint32_t)skill) + skill > 60) {
        U8(har + HAR_JUMP_FLAGS) |= 0x20;
        U8(har + HAR_LINKED) &= 0xF7;
    }
    if (!har_range(har) && !DEFENDS(har)) U8(har + HAR_JUMP_FLAGS) |= 0x20;
    choose_direction(har, opponent, nerve);

    struct near_object n = {0};
    int32_t slot = (int16_t)arena_find_near_object(U32(g_buttons), har_side(har));
    ICOUNT(40);
    if (slot) {
        n.o = ARENA_OBJECT_AT(U32(g_buttons), slot);
        U8(har + HAR_JUMP_FLAGS) &= 0xDF;
    }
    if (U8(har + HAR_AI_FLAGS) & AI_THROW) {
        U8(har + HAR_AI_FLAGS) = (uint8_t)((U8(har + HAR_AI_FLAGS) | AI_FORWARD) & ~AI_BACK);
        go(har, FORWARD);
    }
    if (DEFENDS(har) && !ATTACKS(har) && har_grounded(har) && blocks(har, opponent, nerve)) return;
    bool busy = U8(har + HAR_SIDE) & HAR_BUSY;
    if (!(busy && !U16(har + HAR_MAY_START)) && !(har_range(har) > 1 && slot)) ai_answer_move(har, har_move(opponent));
    if (slot) answer_object(har, opponent, &n, nerve);

    ICOUNT(75);
    uint32_t state = current_state(opponent);
    if ((I32(har + HAR_X) < I32(opponent + HAR_X)) == har_faces_left(har) && !busy)      /* faces away: so block */
        go(har, current_state(har) == STATE_CROUCH ? DOWN_BACK : BACK);
    if ((state == STATE_GET_UP || (state == STATE_HURT && I32(opponent + HAR_Y) > 150)) && har_range(har) <= 1 && in_10000(nerve * 40)) {
        U8(har + HAR_AI_FLAGS) |= AI_BACK;               /* get out of the way */
        U8(har + HAR_AI_INPUT) &= 0xFC;
        if (I32(har + HAR_X) < 30 * 256 || I32(har + HAR_X) > 290 * 256 || chance(100, 9)) {
            go(har, UP);
            if (chance(100, 40)) go(har, UP_BACK);
            if (chance(100, 40)) go(har, UP_FORWARD);
        }
    }
    if (state == STATE_STUNNED) {
        if (in_10000(skill * 100)) U8(har + HAR_AI_FLAGS) |= AI_FORWARD;
        go(har, FORWARD);
    }
    if (slot && n.distance < 80 && n.category == CAT_JUMPING && in_10000(nerve * 100)) go(har, BACK);
    if (slot) block_object(har, &n, nerve);
    if ((U8(har + HAR_JUMP_FLAGS) & 0x10) && har_grounded(har)) {
        ICOUNT(40);
        int32_t of = 300, value = I32(har_move(opponent) + MOVE_VALUE);
        if (value > 0 && state >= FIRST_ATTACK) of = scale_by_factor(300, value);
        if (chance((uint32_t)of, nerve)) {
            if (chance(100, I32(har + HAR_AI_FORWARD) / 3 + 50)) go(har, UP_FORWARD);
            if (chance(100, 50)) go(har, UP);
            if (chance(100, I32(har + HAR_AI_BACK) / 3 + 50)) go(har, UP_BACK);
        }
    }
    finish_opponent(har);
}

/* ---- reading the controls ------------------------------------------------------------------------------- */

/* A button that may be held (bit 2 of HAR_JUMP_FLAGS): pressing it counts for some time, and holding it
   for no longer. */
static uint32_t held_button(gptr har, uint32_t input, uint32_t button, gptr until, uint32_t now) {
    enum { TIME = 15 };
    if (!(input & button) || !(U8(har + HAR_JUMP_FLAGS) & 4)) {
        U8(har + HAR_FLAGS3) &= (uint8_t)~button;
    } else if (U8(har + HAR_FLAGS3) & button) {
        if (!U32(until)) input &= ~button;
    } else {
        U8(har + HAR_FLAGS3) |= (uint8_t)button;
        U32(until) = now + TIME;
    }
    return input;
}

/* Read the controls of a robot, or with `computer_too` let the computer decide what its robot does, and
   queue the input if it has changed. */
void har_poll_input(gptr har, uint32_t computer_too) {
    enum { ALT = 56, CTRL = 29, SPACE = 57 };
    uint32_t now = (uint32_t)get_ticks(), controller = U8(har + HAR_INPUT);
    ICOUNT(35);
    if (controller == 9 || (controller == 5 && !(uint8_t)computer_too) || U8(g_playing)) return;
    ICOUNT(110);
    if (U32(har + HAR_PUNCH_UNTIL) < now || U32(har + HAR_PUNCH_UNTIL) - 15 > now) U32(har + HAR_PUNCH_UNTIL) = 0;
    if (U32(har + HAR_KICK_UNTIL) < now || U32(har + HAR_KICK_UNTIL) - 15 > now) U32(har + HAR_KICK_UNTIL) = 0;
    U8(U32(g_controls) + 0x432) &= 0xFC;
    uint32_t input;
    if (controller == 5) {
        ai_decide(har);
        har_mirror_direction(har, har + HAR_AI_INPUT);
        input = U32(har + HAR_AI_INPUT);
    } else {
        input = read_controls(U32(g_controls), controller);
    }
    U32(har + 0x38) = input;
    if (U32(har + HAR_DIR_HOLD) && U32(har + HAR_DIR_SINCE) && !((input ^ U32(har + HAR_BUTTONS)) & 0xF0) &&
        (uint32_t)get_ticks() - U32(har + HAR_DIR_SINCE) > U32(har + HAR_DIR_HOLD)) {
        U32(har + HAR_DIR_SINCE) = 0;
        input &= 0xFFFFFF0F;
    }
    if (controller == 8 && U8(g_pause_allowed)) {        /* the right side of the keyboard alone: Alt, Ctrl and Space too */
        uint32_t other = U8(U32(har + HAR_OPPONENT) + HAR_INPUT);
        if (other != 7 && other != 1 && other != 2) {
            if (U8(g_key_down + ALT) || U8(g_key_down + CTRL)) input |= 1;
            if (U8(g_key_down + SPACE)) input |= 2;
        }
    }
    input = held_button(har, input, 1, har + HAR_PUNCH_UNTIL, now);
    input = held_button(har, input, 2, har + HAR_KICK_UNTIL, now);
    if (U8(g_pause_allowed)) {
        if (U32(har + HAR_PUNCH_UNTIL)) input |= 1;
        if (U32(har + HAR_KICK_UNTIL)) input |= 2;
    }
    if ((input ^ U32(har + HAR_BUTTONS)) & 0xFF) har_queue_input(har, input);
}
