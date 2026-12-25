/* afover.cpp - what happens to a robot in each tick of a fight: timers, the end of its move, getting over
 * being stunned, falling, landing and hitting the walls, rewritten from the recompiled code. */
#include <stdlib.h>

#include "har.h"
#include "icepit.h"
#include "float.h"
#include "stadium.h"

enum { GROUND = 190 * 256, GROUND_Y = 190, LEFT_WALL_X = 20, RIGHT_WALL_X = 300, CLOSE = 4 * 256 };

static int32_t pixel(int32_t fixed) { return (int16_t)(fixed >> 8); }
static int32_t pixels(int32_t speed) { return abs(speed) >> 8; }        /* a speed without its direction */

/* ---- facing the opponent ------------------------------------------------------------------------ */

static void face_opponent(gptr har, gptr opponent) {
    ICOUNT(12);
    uint32_t state = U8(har + HAR_STATE), direction = U8(har + HAR_DIRECTION);
    int32_t x = I32(har + HAR_X), other = I32(opponent + HAR_X);
    if (U32(har + HAR_FROZEN)) return;
    if ((U16(har + 0x9C) || state == STATE_BLOCK || state == STATE_BLOCK_LOW) && har_faces_left(har) == har_faces_left(opponent))
        har_face(har, !har_faces_left(har));
    if (U32(har + 0xA0) || U32(har + 0xA4)) return;
    if (direction == 3 || direction == 4 || direction == 6 || direction == 7) {
        ICOUNT(18);
        bool wrong = har_faces_left(har) ? x + CLOSE < other : x - CLOSE > other;
        if (wrong && !(U8(har + HAR_SIDE) & HAR_BUSY)) har_face(har, !har_faces_left(har));
    }
    if (!har_grounded(har) || !har_grounded(opponent)) return;
    if (state != STATE_STAND && state != STATE_CROUCH && state != STATE_BLOCK && state != STATE_BLOCK_LOW &&
        !(state == STATE_GET_UP && U32(har + HAR_TICK) <= 3)) return;
    ICOUNT(18);
    if (har_faces_left(har) && other - CLOSE > x) har_face(har, false);
    if (!har_faces_left(har) && other + CLOSE < x) har_face(har, true);
}

/* ---- the colour a robot takes on, by a script or a hit -------------------------------------------- */

static void tint(gptr har) {
    if (!U8(har + HAR_TINT)) return;
    ICOUNT(75);
    bool paused = U8(g_replay_flags) & 2;
    if (!paused) U8(har + HAR_TINT_TICK)++;
    int32_t tick = U8(har + HAR_TINT_TICK), from = U16(har + HAR_TINT_FROM) & 0x1FF, to = U16(har + HAR_TINT_FROM + 2) & 0x1FF;
    int32_t full = U16(har + HAR_TINT_IN) & 0x1FF, level = 0;
    uint16_t phase = U16(har + HAR_TINT_PHASE);
    int32_t in = U16(har + HAR_TINT_IN) >> 9, hold = phase & 0x7F, out = phase >> 7 & 0x7F;
    switch (phase >> 14) {                               /* 3 doesn't happen */
    case 0:
        if (in) level = from + (full - from) * tick / in;
        if (tick < in || paused) break;
        U16(har + HAR_TINT_PHASE) = (uint16_t)((phase & 0x3FFF) | 0x4000);
        U8(har + HAR_TINT_TICK) = 0;
        break;
    case 1:
        level = full;
        if (tick < hold || paused) break;
        U16(har + HAR_TINT_PHASE) = (uint16_t)((phase & 0x3FFF) | 0x8000);
        U8(har + HAR_TINT_TICK) = 0;
        break;
    case 2:
        if (out) level = to + (out - tick) * (full - to) / out;
        if (tick >= out && !paused) U8(har + HAR_TINT) = 0;
        break;
    }
    if (!(U8(g_video_options) & 1)) return;
    gptr color = g_robot_palette + U8(har + HAR_TINT) * 3u;
    palette_tint(g_screen, U8(color), U8(color + 1), U8(color + 2), level, har_side(har) * 48 + 1, 47, U16(har + HAR_TINT_MODE) & 1);
}

/* ---- the end of a move --------------------------------------------------------------------------- */

/* A throw can leave the opponent behind the robot, as Jaguar's suplex does. Turn round before the player's next input counts, and
   take the direction that is held already for what it is now: back and kick was only a kick. The original turned a tick or more
   later, once a direction had been read or the opponent was on the ground. */
static void turn_after_throw(gptr har, gptr opponent) {
    enum { HISTORY = 20 };
    int32_t x = I32(har + HAR_X), other = I32(opponent + HAR_X);
    if (har_faces_left(har) ? other - CLOSE <= x : other + CLOSE >= x) return;
    har_face(har, !har_faces_left(har));
    static const uint8_t mirrored[9] = {0, 1, 8, 7, 6, 5, 4, 3, 2};
    uint32_t direction = U8(har + HAR_DIRECTION);
    if (direction > 8 || mirrored[direction] == direction) return;
    direction = mirrored[direction];
    U8(har + HAR_DIRECTION) = (uint8_t)direction;
    U32(har + HAR_DIR_LAST) = direction;
    U32(har + HAR_DIR_TIME) = 0;
    gmemcpy(har + HAR_HISTORY + 1, har + HAR_HISTORY, HISTORY - 1);
    U8(har + HAR_HISTORY) = (uint8_t)"589632147"[direction];
}

/* The robot's move has ended: go on standing, crouching or falling. */
static void end_move(gptr har, gptr opponent) {
    ICOUNT(80);
    uint32_t state = U8(har + HAR_STATE), direction = U8(har + HAR_DIRECTION);
    gptr m = har_move(har);
    U8(har + HAR_READY) |= 1;
    if (!(U8(m + MOVE_HITS) & 0x0F)) har_wear_move(har, (int32_t)state, -4);
    U8(opponent + HAR_BLOCKED_STATE) = 0;
    if (!(U8(har + 0x944) & 1)) I32(m + MOVE_VALUE) -= 4;
    U32(opponent + HAR_AI_SEEN) = 0;
    U8(har + 0x944) &= 0xFE;
    U8(m + MOVE_HITS) = 0x10;
    if (state == STATE_BLOCK || state == STATE_BLOCK_LOW) U32(har + HAR_AI_SEEN) = 0;
    if (U8(opponent + HAR_FLAGS) & HAR_THROWING) return;

    ICOUNT(35);
    bool beaten = pilot_beaten(har_pilot(har)), stays = U8(har + HAR_LINKED) & 0x10;
    U32(har + HAR_TICK) = 0;
    U32(har + HAR_IDLE_TIME) = 0;
    if (!har_grounded(har)) {
        U8(har + HAR_STATE) = STATE_JUMP;
        if (beaten && !stays) {
            U8(har + HAR_STATE) = STATE_HURT;
            anim_set_script(har_move(har), 0x80092 /* "M900" */);
        }
        return;
    }
    if (FIXED && move_category(m) == CAT_THROW) turn_after_throw(har, opponent);
    bool down = direction >= 4 && direction <= 6;
    bool crouches = down && ((U8(har + HAR_JUMP_FLAGS) & 0x40) || !(U8(har + HAR_FACING) & 0x7C));
    U8(har + HAR_STATE) = crouches ? STATE_CROUCH : STATE_STAND;
    if (beaten && !stays) har_launch(har, -5, -9, 0x80097 /* "D300" */);
    if (pilot_beaten(har_other_pilot(har)) && !(U8(opponent + HAR_FACING) & 0x7C)) {
        U8(har + HAR_STATE) = STATE_STAND;
        U8(har + HAR_FLAGS3) &= 0x7F;
    }
}

/* Move the script of the robot's move on, and see whether it has ended. */
static void advance_move(gptr har, gptr opponent) {
    ICOUNT(26);
    uint32_t state = U8(har + HAR_STATE);
    if (state == STATE_STAND || state == STATE_CROUCH) {
        U32(har + HAR_IDLE_TIME) += U32(har + HAR_IDLE_SPEED);
        I32(har + HAR_TICK) = I32(har + HAR_IDLE_TIME) >> 8;
    } else if (state != STATE_JUMP) {
        U32(har + HAR_TICK)++;
        if (state == STATE_GET_UP) U16(har + HAR_IMMUNE) = 0xFFFF;
    }
    gptr m = har_move(har);
    uint32_t held = U8(har + HAR_BONUS) >> 1 & 3;
    if (held) {
        ICOUNT(45);
        if (held == 1) I32(har + HAR_TICK) = I16(m + MOVE_TICKS) + 1;
        if (!(U8(har_pilot(har) + PILOT_FLAGS) & 2) && move_category(har_move(opponent)) != CAT_SCRAP)
            U8(har + HAR_BONUS) = (uint8_t)((U8(har + HAR_BONUS) & 0xF9) | ((held - 1) & 3) << 1);
    }
    bool walks = U8(har + HAR_FLAGS3) & 0x80;
    if ((uint32_t)(int32_t)I16((walks ? MOVE(har, STATE_WALK) : m) + MOVE_TICKS) > U32(har + HAR_TICK)) return;
    if (!walks && (U8(har + HAR_BONUS) & 6)) return;
    end_move(har, opponent);
}

/* ---- being stunned ------------------------------------------------------------------------------- */

/* The robot gets over being hit, the faster the more health it has left and the less it does. A robot
   that is stunned already can only get out of it. */
static void recover(gptr har) {
    static const struct { double health, least; } doing[] = {
        {0.5555555555555556, 0.07200000000000001},      /* standing, crouching */
        {0.9259259259259259, 0.108},                    /* blocking */
        {0.30864197530864196, 0.018},                   /* jumping */
        {0.1851851851851852, 0.009000000000000001},     /* anything else but attacks */
    };
    gptr pilot = har_pilot(har);
    uint32_t state = U8(har + HAR_STATE);
    ICOUNT(18);
    if (pilot_beaten(pilot)) return;
    if (I32(har + HAR_STUN) > 0) {
        int kind = state == STATE_STAND || state == STATE_CROUCH || state == STATE_WON ? 0
                 : state == STATE_BLOCK || state == STATE_BLOCK_LOW ? 1 : state == STATE_JUMP ? 2 : 3;
        if (kind != 3 || state < FIRST_ATTACK) {
            ICOUNT(55);
            int32_t health = I16(pilot + PILOT_HEALTH), max = I16(pilot + PILOT_HEALTH_MAX);
            double sum = dbl_add(dbl_from_int(health), dbl_mul(dbl_from_int(max), doing[kind].health));
            float part = flt_div(flt_from_dbl(sum), flt_from_int(max));
            int32_t stunned = (int32_t)(((int64_t)I32(har + HAR_STUN) << 8) / I32(har + HAR_STUN_MAX));
            float rate = flt_from_dbl(dbl_mul(dbl_from_int(fixed_mul(I32(har + HAR_STUN_RATE), stunned)), 1.0 / 256));
            I32(har + HAR_STUN) -= dbl_to_fixed(dbl_add(dbl_from_flt(flt_mul(part, rate)), doing[kind].least));
        }
        if (I32(har + HAR_STUN) < 0) I32(har + HAR_STUN) = 0;
    } else if (state == STATE_STUNNED) {
        ICOUNT(15);
        float rate = flt_from_dbl(dbl_mul(dbl_from_int(I32(har + HAR_STUN_RATE)), 1.0 / 256));
        I32(har + HAR_STUN) += dbl_to_fixed(dbl_mul(dbl_from_flt(rate), 1.4));
    }
}

/* HAR_STUN below 0 is a robot that is stunned, on its way back to 0. */
static void stun(gptr har, gptr opponent) {
    ICOUNT(20);
    uint32_t state = U8(har + HAR_STATE);
    bool beaten = pilot_beaten(har_pilot(har));
    if (I32(har + HAR_STUN) < 0 && !beaten) {
        if (state == STATE_STUNNED) {
            if (U8(har + HAR_BUTTONS) & 3) I32(har + HAR_STUN) += 2 * 256, U32(har + HAR_TICK)++;     /* pressing buttons helps */
        } else if (har_grounded(har) && state != STATE_GET_UP && state != STATE_HURT && !(U8(opponent + HAR_FLAGS) & HAR_THROWING)) {
            U8(har + HAR_STATE) = STATE_STUNNED;
        }
    }
    if (U8(har + HAR_STATE) == STATE_STUNNED && I32(har + HAR_STUN) > 0)
        I32(har + HAR_TICK) = I16(MOVE(har, STATE_STUNNED) + MOVE_TICKS);
    recover(har);
    if (U16(har + HAR_STUN_WAIT)) {
        U32(har + HAR_STUN) = 0;
        if (U8(har + HAR_STATE) != STATE_HURT) U16(har + HAR_STUN_WAIT)--;
        if (I16(har + HAR_STUN_WAIT) < 0) U16(har + HAR_STUN_WAIT) = 0;
    }
    if (I32(har + HAR_STUN) < I32(har + HAR_STUN_MAX) || beaten) return;
    ICOUNT(40);
    float over = flt_from_dbl(dbl_mul(dbl_from_int(I32(har + HAR_STUN) - I32(har + HAR_STUN_MAX)), 1.0 / 256));
    I32(har + HAR_STUN) = dbl_to_fixed(dbl_add(dbl_mul(dbl_from_flt(over), -2.5), -60.0));
    add_points(har_side(har) ^ 1, 20);
    if (!har_grounded(har) || U8(har + HAR_STATE) != STATE_HURT) return;
    gptr s = g_message_buffer, m = MOVE(har, STATE_HURT);
    gstrcpy(s, U32(m + MOVE_SCRIPT));
    ICOUNT(50 + 11 * strlen(gstr(s)));
    gstrcpy(s + (uint32_t)strlen(gstr(s)), 0x8009C /* "-x-20ox-20L1-ox-20L2-x-20zzs4l25sp13M1-zzM2" */);
    anim_set_script(m, s);
}

/* ---- falling and landing --------------------------------------------------------------------------- */

static void scrap(gptr har, uint32_t count, uint32_t width) {
    ICOUNT(9);
    arena_spawn_scrap(pixel(I32(har + HAR_X)), GROUND_Y, count, width);
}

/* A robot thrown down hard bounces once, and the screen shakes. */
static void bounce(gptr har) {
    ICOUNT(16);
    int32_t speed = I32(har + HAR_SPEED_Y);
    if ((I32(har + HAR_Y) + speed + I32(har + HAR_GRAVITY)) >> 8 <= GROUND_Y) return;
    if (U8(har + HAR_STATE) != STATE_HURT || speed >> 8 <= 6) return;
    ICOUNT(60);
    U16(har + HAR_IMMUNE) = 0xFFFF;
    scrap(har, 6, 80);
    I32(har + HAR_SPEED_Y) = -3 * 256;
    I32(har + HAR_SPEED_X) /= 2;
    I32(har + HAR_Y) = GROUND - 256;
    U8(har + HAR_PUSHED) |= 4;
    gptr m = MOVE(har, STATE_HURT);
    anim_set_script(m, 0x80068 /* "l20s4sp13zzN3-zzM100" */);
    bool heavy = I8(har_pilot(har) + PILOT_MODEL) >= 10;
    if (heavy) anim_set_script(m, 0x8007D /* "l40s4sp13zzN3-zzM100" */);
    arena_shake(U32(g_buttons), 0, pixel(heavy ? I32(har + HAR_SPEED_Y) : I32(har + HAR_SPEED_Y) / 3));
    U32(har + HAR_TICK) = 0;
}

/* A robot with a move that doesn't end in the air has landed: go on with it, or stand. */
static void land_from_move(gptr har, gptr m) {
    ICOUNT(35);
    uint32_t state = U8(har + HAR_STATE);
    int32_t tick = I32(har + HAR_LAND_TICK);
    if (tick) {
        I32(har + HAR_TICK) = tick < 0 ? I16(m + MOVE_TICKS) + tick : tick;
    } else if (U8(har + HAR_JUMP_FLAGS) & 8) {
        uint32_t then = U8(m + MOVE_THEN);
        move_link(MOVE(har, then), state);
        U8(har + HAR_STATE) = U8(har_move(har) + MOVE_THEN);
        U32(har + HAR_TICK) = 0;
    } else {
        U8(har + HAR_STATE) = STATE_STAND;
        int32_t volume = U8(har + HAR_JUMP_FLAGS + 1) & 2 ? 45 : 25;
        if (U8(har + HAR_SIDE) & HAR_FLYING) {
            volume = (fixed_mul(I32(har + HAR_SPEED_Y), I32(har + HAR_FLY_Y)) >> 8) - 5;
            volume = (volume < 0 ? 0 : volume) * 3 + 10;
        }
        har_play_sound(har, 9, I32(har + HAR_X) >> 8, (uint32_t)volume, 0, 0);
        U32(har + HAR_TICK) = 0;
        U16(har + HAR_IMMUNE) = 0xFFFF;
    }
    scrap(har, 2, 40);
}

static void land(gptr har, gptr opponent) {
    ICOUNT(85);
    gptr pilot = har_pilot(har), m = har_move(har);
    bool flying = U8(har + HAR_SIDE) & HAR_FLYING;
    uint32_t other_category = move_category(har_move(opponent));
    U8(har + HAR_JUMP_WAIT) = 3;
    if (flying) U8(har + HAR_FLAGS) = (U8(har + HAR_FLAGS) & 0xF0) | 5;
    if (I8(pilot + PILOT_MODEL) == 10 && U8(g_match_kind) == 2) arena_shake(U32(g_buttons), 0, pixel(I32(har + HAR_SPEED_Y) / 3));
    if (move_category(m) == CAT_JUMPING && flying) {
        U8(har + HAR_FACING) &= 0x83;
        scrap(har, 2, 40);
    }
    if (pilot_beaten(pilot) && !(U8(pilot + PILOT_FLAGS) & 2) && other_category != CAT_SCRAP) {
        ICOUNT(30);
        int32_t lost = I16(U8(har + HAR_FLAGS3) & 0x40 ? g_rounds_won1 : g_rounds_won2);
        bool gives_up = (U8(MOVE(har, STATE_GIVES_UP) + MOVE_FLAGS) & 0x40) && lost > (U16(g_options2) >> 1 & 3) &&
                        U8(g_match_kind) == 2 && !U8(g_net_mode) && U8(har + HAR_INPUT) == 5;
        U8(har + HAR_STATE) = gives_up ? STATE_GIVES_UP : STATE_LOST;
        U32(har + HAR_TICK) = 0;
        scrap(har, 5, 80);
    } else if (U8(har + HAR_STATE) == STATE_HURT) {
        ICOUNT(30);
        U16(har + HAR_IMMUNE) = 0xFFFF;
        if (other_category != CAT_SCRAP && other_category != CAT_DESTRUCTION)
            har_play_sound(har, 4, I32(har + HAR_X) >> 8, 10, 0, 10);
        if (!pilot_beaten(pilot)) {
            anim_set_script(MOVE(har, STATE_HURT), 0x800C8 /* "zzO7-bj2zzO2" */);
            U32(har + HAR_TICK) = 0;
            scrap(har, 4, 80);
        } else if (!(U8(har + HAR_BONUS) & 6)) {
            anim_set_script(MOVE(har, STATE_HURT), 0x800D5 /* "ghd3O1000" */);
        }
    } else if (move_category(m) != CAT_THROW) {
        land_from_move(har, m);
    }
    I32(har + HAR_Y) = GROUND;
    if (flying) U32(har + HAR_REELING) = 7;
    if (!(U8(har + HAR_SIDE) & HAR_MOVED)) U32(opponent + HAR_REELING) = 5;
    U32(har + HAR_SPEED_Y) = 0;
    U32(har + HAR_SPEED_X) = 0;
}

static void fall(gptr har, gptr opponent) {
    ICOUNT(5);
    if (!U32(har + HAR_SPEED_Y) && I32(har + HAR_Y) >= GROUND) return;
    ICOUNT(35);
    bool over = U32(g_fight_over);
    if (I32(har + HAR_SPEED_Y) > 13 * 256 && !over) I32(har + HAR_SPEED_Y) = 13 * 256;
    if (!(U16(har + HAR_FLAGS6) & 0x4000)) {
        I32(har + HAR_Y) += I32(har + HAR_SPEED_Y);
        I32(har + HAR_SPEED_Y) += over && (U8(har + HAR_BONUS) & 6) ? 230 : I32(har + HAR_GRAVITY);
    }
    if (U8(har + HAR_LINKED) & 0x80) I32(har + HAR_Y) -= I32(har + HAR_SPEED_Y);
    U8(har + HAR_LINKED) &= 0x7F;
    if (I32(har + HAR_Y) >= GROUND && I32(har + HAR_SPEED_Y) >> 8 > 0 && !(U8(har + HAR_SIDE) & 4)) land(har, opponent);
}

/* Slide on, by a pixel a tick less each tick on the ground. */
static void slide(gptr har) {
    ICOUNT(5);
    if (!U32(har + HAR_SPEED_X) || U16(har + HAR_FLAGS6) & 0x4000) return;
    ICOUNT(20);
    I32(har + HAR_X) += I32(har + HAR_SPEED_X);
    if (I32(har + HAR_Y) < GROUND) return;
    if (I32(har + HAR_SPEED_X) < 0) I32(har + HAR_SPEED_X) += 256;
    if (I32(har + HAR_SPEED_X) > 0) I32(har + HAR_SPEED_X) -= 256;
    if (pixels(I32(har + HAR_SPEED_X)) <= 1) I32(har + HAR_SPEED_X) = 0;
}

/* ---- the walls ------------------------------------------------------------------------------------- */

/* Moves that push the robot off a wall go on with their next move there. */
static void wall_move(gptr har) {
    ICOUNT(9);
    int32_t x = I32(har + HAR_X);
    if (x >= LEFT_WALL_X * 256 && x <= RIGHT_WALL_X * 256) return;
    ICOUNT(13);
    gptr m = har_move(har);
    if (!U8(m + MOVE_THEN) || !(U8(har + HAR_PUSHED) & 0x20) || pilot_beaten(har_other_pilot(har))) return;
    ICOUNT(75);
    (x < LEFT_WALL_X * 256 ? button20_start : button21_start)(I32(har + HAR_SPEED_X) >> 8);
    move_link(MOVE(har, U8(m + MOVE_THEN)), U8(har + HAR_STATE));
    U8(har + HAR_STATE) = U8(har_move(har) + MOVE_THEN);
    U8(har_move(har) + MOVE_HITS) = 0x10;
    U32(har + HAR_TICK) = 0;
    if (U8(har + HAR_SIDE) & 0x80) return;
    if (I32(har + HAR_X) >> 8 > RIGHT_WALL_X) I32(har + HAR_X) = RIGHT_WALL_X * 256;
    if (I32(har + HAR_X) >> 8 < LEFT_WALL_X) I32(har + HAR_X) = LEFT_WALL_X * 256;
}

/* A robot thrown against a wall bounces off it, if it is fast enough for the arena (0x81D20) and the arena's
   hazards are on, or otherwise faster than 7 pixels a tick. */
static void wall_bounce(gptr har, gptr opponent) {
    ICOUNT(5);
    int32_t x = I32(har + HAR_X) >> 8, push = I32(har + HAR_SPEED_X);
    if (har_grounded(har) || U8(har + HAR_STATE) != STATE_HURT || (x >= LEFT_WALL_X && x <= RIGHT_WALL_X)) return;
    if (pixels(push) <= 2 || U8(opponent + HAR_FLAGS) & HAR_THROWING) return;
    ICOUNT(35);
    U8(har + HAR_LINKED) |= 0x10;
    int32_t speed = (int32_t)(((int64_t)abs(push) << 8) / I32(har + HAR_FLY_X));     /* without the robot's own factor */
    bool hazards = U8(g_options) & 0x10;
    if (hazards ? (speed + 0x80) >> 8 > I16(0x81D20 + arena_base() * 2u) : speed >> 8 > 7) {
        ICOUNT(95);
        gptr arena = U32(g_buttons);
        U8(har + HAR_PUSHED) |= 4;
        anim_set_script(har_move(har), 0x800DF /* "hQ1-hQ7-x-3Q5-x-2L5-x-2M900" */);
        U8(har + HAR_BONUS) &= 0xF9;
        arena_shake(arena, pixel(push), 0);
        har_hit_wall(pixel(I32(har + HAR_X)), pixel(I32(har + HAR_Y)), (uint32_t)((speed >> 8) / 2), har_side(har));
        stadium_slam(x, 0.45f + (float)speed / (20 << 8));
        U8(opponent + HAR_FLAGS) &= (uint8_t)~HAR_THROWING;
        bool left = I32(har + HAR_X) >> 8 < 160;
        har_face(har, left);
        I32(har + HAR_X) = (left ? LEFT_WALL_X + 2 : RIGHT_WALL_X - 2) * 256;
        int32_t voice = screen_play_sound(arena, 16, I32(har + HAR_X) >> 8, (uint32_t)(pixels(I32(har + HAR_SPEED_X)) * 3 + 30), 13, 0);
        if (U32(g_fight_over)) voice_set_fade(voice, 50, 60);
        U32(har + HAR_TICK) = 0;
        U32(har + HAR_SPEED_Y) = 0x4C;
    } else {
        (x < 160 ? button20_start : button21_start)(push >> 8);
        stadium_slam(x, 0.1f + (float)speed / (20 << 8));
    }
    U32(har + HAR_SPEED_X) = 0;
}

/* ---- all of it ---------------------------------------------------------------------------------------- */

/* Hold a robot that was hit in the air for some ticks (bits 1..5 of HAR_AIR_FLAGS); near a wall it jumps
   off it early. */
static void hold_in_air(gptr har, gptr opponent) {
    uint32_t left = U8(har + HAR_AIR_FLAGS) >> 1 & 0x1F;
    if (!left) return;
    ICOUNT(30);
    left = (left - 1) & 0x1F;
    U8(har + HAR_AIR_FLAGS) = (uint8_t)((U8(har + HAR_AIR_FLAGS) & 0xC1) | left << 1);
    U32(har + HAR_SPEED_X) = 0;
    U32(har + HAR_SPEED_Y) = 0;
    U32(har + HAR_TICK)--;
    int32_t x = I32(opponent + HAR_X);
    if (left != 6 || (x >= 24 * 256 && x <= 296 * 256)) return;
    ICOUNT(25);
    U8(har + HAR_AIR_FLAGS) &= 0xC1;
    U16(har + HAR_JUMP_FLAGS) = (U16(har + HAR_JUMP_FLAGS) & 0xFEFF) | 0x80;
    U8(har + HAR_STATE) = STATE_JUMP;
    I32(har + HAR_SPEED_X) = fixed_mul(x < 24 * 256 ? 6 * 256 : -6 * 256, I32(har + HAR_FLY_X));
    I32(har + HAR_SPEED_Y) = fixed_mul(-6 * 256, I32(har + HAR_FLY_Y));
}

/* Count down the small timers kept in bits of the robot's flags. */
static void count_down(gptr har, gptr opponent) {
    ICOUNT(34);
    if (U8(har + HAR_JUMP_WAIT)) U8(har + HAR_JUMP_WAIT)--;
    else if (U8(har + HAR_CROUCH_TIME) < 40) U8(har + HAR_CROUCH_TIME)++;
    if (U8(har + HAR_FLAGS) & 0x0F) U8(har + HAR_FLAGS)--;
    if (pilot_beaten(har_pilot(har)) || pilot_beaten(har_other_pilot(har))) U8(har + HAR_FLAGS3) &= 0x7F;
    if ((U8(har + HAR_FACING) & 0x7C) && U8(har + HAR_STATE) != STATE_HURT) U8(har + HAR_FACING) -= 4;
    uint32_t hits = U8(har + HAR_CHAIN) & 0x7F;
    if (hits && !(U8(opponent + HAR_FACING) & 0x7C) && U8(opponent + HAR_STATE) != STATE_HURT) {
        ICOUNT(55);
        gptr text = stack_alloc(100);
        call_guest(w_ltoa, hits + 1, text, 10, 0);
        gstrcpy(text + (uint32_t)strlen(gstr(text)), lang_string(0xCB));
        har_show_points(har, text, U16(har + HAR_CHAIN_POINTS) * U32(g_points_factor) * 4, 0xFF);
        stack_free(100);
        U8(har + HAR_CHAIN) &= 0x80;
        U16(har + HAR_CHAIN_POINTS) = 0;
    }
    if (U8(har + HAR_STATE) == STATE_GET_UP) U8(har + HAR_FACING) &= 0x83;
    if (U8(har + HAR_FLAGS6) & 0x0F) U8(har + HAR_FLAGS6)--;
}

/* A tick in the life of a robot. */
void har_tick(gptr har) {
    ICOUNT(50);
    gptr opponent = U32(har + HAR_OPPONENT);
    uint32_t state = U8(har + HAR_STATE);
    U8(har + HAR_READY) &= 0xFE;
    if (U32(g_fight_over)) har_end_combo(har);
    if (I32(har + HAR_Y) >= GROUND && !(U8(har + HAR_SIDE) & 4) && !U32(har + HAR_SPEED_Y)) {
        if (U8(har + HAR_SIDE) & HAR_FLYING) af_moves_clear_flag10(opponent);
        U8(har + HAR_SIDE) &= (uint8_t)~HAR_FLYING;
        U8(har + HAR_AIR_FLAGS) &= 0xFE;
        I32(har + HAR_Y) = GROUND;
    }
    if ((U8(g_options_hi) & 4) && !har_grounded(har) && (U8(har + HAR_SIDE) & HAR_FLYING)) U8(har + HAR_SIDE) |= HAR_MOVED;
    face_opponent(har, opponent);
    if ((U8(opponent + HAR_FLAGS) & HAR_THROWING) && U8(har_move(opponent) + MOVE_OBJECT) > U32(opponent + HAR_TICK) &&
        !pilot_beaten(har_other_pilot(har)))
        U32(har + HAR_TICK) = U32(opponent + HAR_TICK);
    if (state == STATE_GET_UP && I32(har + HAR_STUN) >= 0) U32(har + HAR_REELING) = 7;
    if (state == STATE_HURT && I32(har + HAR_STUN) >= 0 && har_grounded(har)) U32(har + HAR_REELING) = 4;
    if (state == STATE_BLOCK || state == STATE_BLOCK_LOW) U32(har + HAR_REELING) = 2;
    tint(har);
    if (U32(g_fight_wait)) {
        U32(har + HAR_SPEED_X) = 0;
        U32(har + HAR_SPEED_Y) = 0;
        I32(har + HAR_Y) = GROUND;
    }
    hold_in_air(har, opponent);
    if (U8(g_replay_flags) & 2) return;

    if (U8(har + HAR_POINTS_WAIT)) U8(har + HAR_POINTS_WAIT)--;
    else U8(har + HAR_POINTS_Y) = 0;
    if (U32(har + HAR_FROZEN)) {
        U32(har + HAR_FROZEN)--;
        return;
    }
    count_down(har, opponent);
    ICOUNT(20);
    state = U8(har + HAR_STATE);
    uint32_t direction = U8(har + HAR_DIRECTION);
    if (state == STATE_CROUCH && !(direction >= 4 && direction <= 6)) {
        U8(har + HAR_STATE) = (uint8_t)(state = STATE_STAND);
        U32(har + HAR_IDLE_TIME) = 0;
        U32(har + HAR_TICK) = 0;
    }
    if (pilot_beaten(har_other_pilot(har)) && har_grounded(opponent) && har_grounded(har) && !(U8(opponent + HAR_FACING) & 0x7C) &&
        !(I32(har + HAR_SPEED_X) >> 8) && !(I32(har + HAR_SPEED_Y) >> 8) && (state == STATE_CROUCH || state == STATE_STAND)) {
        U8(har + HAR_STATE) = STATE_WON;
        U32(har + HAR_TICK) = 0;
    }
    bounce(har);
    advance_move(har, opponent);
    stun(har, opponent);

    ICOUNT(16);
    if (U8(har + HAR_NEXT_STATE) != 0xFF) {
        ICOUNT(35);
        U8(har + HAR_STATE) = U8(har + HAR_NEXT_STATE);
        gptr m = har_move(har);
        U8(m + MOVE_HITS) = 0x10;
        if (move_category(m) == CAT_THROW) har_face(har, I32(har + HAR_X) >= I32(opponent + HAR_X));
        U8(har + HAR_NEXT_STATE) = 0xFF;
    }
    gptr m = har_move(har);
    if ((U8(har + HAR_FLAGS) & HAR_THROWING) && U8(m + MOVE_OBJECT) == U32(har + HAR_TICK)) {
        ICOUNT(20);                                      /* let go of the opponent, which is when it is hurt */
        uint32_t power = U8(m + MOVE_POWER);
        har_take_hit(opponent, -1, -1, (int32_t)power, (int32_t)(power / 2), m, 1);
    }
    m = har_move(har);
    if (U8(har + HAR_STATE) == STATE_HURT && !(U8(opponent + HAR_FLAGS) & HAR_THROWING) && I32(har + HAR_Y) >= GROUND &&
        !(U8(har + HAR_SIDE) & 4) && I32(har + HAR_SPEED_Y) >= 0 && (U8(m + MOVE_FLAGS) & 0x1F) == 12 && U32(har + HAR_TICK) > 5)
        U32(har + HAR_SPEED_Y) = 256;
    fall(har, opponent);
    slide(har);
    state = U8(har + HAR_STATE);
    if (U32(har + HAR_REELING) && state != STATE_HURT && state != STATE_GET_UP) U32(har + HAR_REELING)--;
    wall_move(har);
    wall_bounce(har, opponent);

    ICOUNT((MOVES - FIRST_ATTACK) * 5);
    for (int32_t i = FIRST_ATTACK; i < MOVES; i++) {     /* moves that can't be started again at once */
        uint16_t wait = U16(MOVE(har, i) + MOVE_STATE);
        if (!(wait & 0x7FE0) || (U32(opponent + HAR_FROZEN) && (wait & 0x8000))) continue;
        ICOUNT(12);
        U16(MOVE(har, i) + MOVE_STATE) = (uint16_t)(wait - 0x20);
    }
}
