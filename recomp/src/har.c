/* Robots (HARs) in a fight: movement, input and the values of their moves, rewritten from the
 * recompiled code. Positions and speeds are 24.8 fixed point. */
#include "har.h"
#include "icepit.h"
#include "tags.h"
#include "float.h"

/* Construct a robot for player 1 (second = 0) or 2. */
gptr har_init(gptr har, uint32_t second_arg) {
    ICOUNT(18730);
    uint32_t second = second_arg & 1;
    har = call_guest(w_array_construct, har + HAR_MOVES, MOVES, 0x1B050, 0) - HAR_MOVES;
    memset(mem + har, 0, 0xA294);
    U32(har + 0x48) = 0x19;
    U32(har + 0xD4) = 0x140;
    U32(har + 0xDC) = 0xC8;
    U8(har + HAR_STATE) = 0x0B;
    U8(har + 0x4D) = 0xFF;
    U8(har + 0x932) = 4;
    U16(har + HAR_SIDE) = (uint16_t)(second << 14);
    U8(har + HAR_PLAYER) = (uint8_t)second;
    har_set_controller(har);
    return har;
}

/* Work out what each of a robot's moves is worth: its base value plus a bonus from the pilot
   and robot levels (int16 at +0xCA..+0xD4 of the pilot) that apply to its category (moves with a key
   sequence count as category 11), and at +0x214 a percentage of 100 * (2/3)^n for the n flags
   among bits 0..14 of +0x1E4. */
void har_init_move_values(gptr har) {
    ICOUNT(21 + 9 * MOVES);
    for (int16_t i = 0; i < MOVES; i++) {
        gptr m = MOVE(har, i), pilot = har_pilot(har);
        if (!(U8(m + MOVE_FLAGS) & 0x40)) continue;
        uint32_t category = U8(m + MOVE_CATEGORY), len = (uint32_t)strlen(gstr(m + MOVE_KEYS));
        ICOUNT(276 + len);
        if (len > 2) category = 11;
        int32_t bonus = 0;
        switch (category) {
        case 2: bonus = I16(pilot + PILOT_LIKES) * 9 + 10; break;
        case 11: bonus = I16(pilot + PILOT_LIKES + 2) * 3; break;
        case 7: bonus = I16(pilot + PILOT_LIKES + 4) * 3 + 10; break;
        case 4: bonus = I16(pilot + PILOT_LIKES + 6) * 3; break;
        case 6: bonus = I16(pilot + PILOT_LIKES + 8) * 3; break;
        case 5: bonus = I16(pilot + PILOT_LIKES + 10) * 3; break;
        }
        I32(m + MOVE_VALUE) += bonus;
        U8(m + 0x214) = 100;
        for (int bit = 0; bit < 15; bit++)
            if (U16(m + 0x1E4) >> bit & 1) ICOUNT(9), U8(m + 0x214) = (uint8_t)(U8(m + 0x214) * 2 / 3);
    }
}

/* Lower the value of move `move` (from 15 up) by (damage + 5) * the pilot's factor at +0xE0 / 4,
   and do the same for the moves linked to it. */
void har_wear_move(gptr har, int32_t move, int32_t damage) {
    ICOUNT(8);
    while (move > 0 && move < MOVES) {
        ICOUNT(15);
        if (move >= 15) {
            ICOUNT(13);
            uint32_t f = call_guest(w_int_to_float, (uint32_t)(damage + 5), 0, 0, 0);
            f = call_guest(w_float_mul, f, U32(har_pilot(har) + 0xE0), 0, 0);
            I32(MOVE(har, move) + MOVE_VALUE) -= (int32_t)call_guest(w_float_to_int, f, 0, 0, 0) >> 2;
        }
        int32_t next = U8(MOVE(har, move) + MOVE_NEXT) & 0x7F;
        if (!next || next == move || (U8(MOVE(har, next) + MOVE_NEXT) & 0x7F) == move) return;
        move = next;
    }
}

/* Start a robot's move: on the ground, first turn to face an opponent more than 4 pixels behind. */
void har_start_move(gptr har, uint32_t move_arg) {
    ICOUNT(76);
    int16_t move = (int16_t)move_arg;
    gptr opponent = U32(har + HAR_OPPONENT);
    if (!U32(0x8E4C0)) {
        if (U8(har + HAR_FLAGS) & 0x80) {
            int32_t x = I32(har + HAR_X), other = I32(opponent + HAR_X);
            if ((U8(har + HAR_FACING) & 2) && other - 0x400 > x) U8(har + HAR_FACING) &= 0xFD;
            if (!(U8(har + HAR_FACING) & 2) && other + 0x400 < x) U8(har + HAR_FACING) |= 2;
        }
        gptr pilot = har_pilot(har);                    /* a 12-bit count of moves made */
        U16(pilot + 0xA4) = (U16(pilot + 0xA4) & 0xF000) | ((U16(pilot + 0xA4) + 1) & 0x0FFF);
    }
    U8(har + HAR_STATE) = (uint8_t)move;
    U8(har + 0x942) &= 0xFE;
    U32(har + HAR_TICK) = 0;
    U8(MOVE(har, U8(har + HAR_STATE)) + 0x222) &= 0xF0;
    gptr m = MOVE(har, move);
    U8(m + 0x222) = 0x10;
    U8(m + 0x220) &= 0xFE;
    U8(har + 0x945) &= 0x1F;
    U8(har + 0x942) &= 0xF7;
    U8(har + 0x946) &= 0xF0;
    af_moves_clear_flag10(opponent);
    if (U8(m + MOVE_KEYS) == 'P') U32(har + 0x920) = 0;
    if (U8(m + MOVE_KEYS) == 'K') U32(har + 0x924) = 0;
    if (U8(m + MOVE_CATEGORY) == 2) {
        U8(har + HAR_FLAGS) |= 0x10;
        if (U8(opponent + HAR_STATE) == 3) U32(opponent + 0x88) = 0;
    } else {
        U32(opponent + HAR_HIT_BY) = 0;
        U8(opponent + 0x93D) &= 0xFE;
    }
}

/* Throw a robot into the air (move 9) at speed (forward, vertical), scaled by its factors at
   +0xCC and +0xC8, with `script` (0: the current one) as the animation. */
void har_launch(gptr har, int32_t forward, int32_t vertical, gptr script) {
    ICOUNT(38);
    int32_t direction = U8(har + HAR_FACING) & 2 ? -1 : 1;
    U8(har + HAR_STATE) = 9;
    if (script) {
        anim_set_script(MOVE(har, 9), script);
        U32(har + HAR_TICK) = 0;
    }
    I32(har + HAR_SPEED_Y) = (int32_t)((int64_t)((int32_t)(int16_t)vertical * 256) * I32(har + 0xC8) >> 8);
    I32(har + HAR_SPEED_X) = (int32_t)((int64_t)((int32_t)(int16_t)forward * direction * 256) * I32(har + 0xCC) >> 8);
    U8(har + 0x942) |= 8;
    U8(har + 0x943) &= 0x7F;
}

/* A robot has gone `depth` past a wall while the opponent may be hitting it: push the opponent
   away from the wall (`away`: +1 from the left one, -1 from the right one). */
static void har_push_opponent(gptr har, int32_t depth, int32_t away) {
    gptr opponent = U32(har + HAR_OPPONENT), hit = U32(har + HAR_HIT_BY);
    uint8_t state = U8(har + HAR_STATE);
    bool hit_running = hit && (U8(hit + MOVE_FLAGS) & 0x20);
    bool grounded = U8(har + HAR_FLAGS) & 0x80;
    if (state == 5 || state == 6) {
        if (hit_running) I32(opponent + HAR_X) += away * depth;
        return;
    }
    if (state != 9) return;
    if (U8(opponent + HAR_FLAGS) & 0x10) I32(opponent + HAR_X) += away * depth;
    if (!hit_running || !(U8(opponent + HAR_FLAGS) & 0x80)) return;
    if (grounded) {
        I32(opponent + HAR_X) += away * (depth / 2 + 0x200);
        return;
    }
    /* With option bit 4, an airborne robot hit against the wall sends the opponent sliding back
       once per hit, by a third of the move's power (at most 9 pixels a tick). */
    uint8_t category = U8(hit + MOVE_CATEGORY);
    if (!(U8(g_options_hi) & 4) || category == 2 || category == 7 || U32(har + HAR_TICK) > 2) return;
    if ((U8(har + HAR_FLAGS) | U8(opponent + HAR_FLAGS)) & 0x10) return;
    if (!(U8(har + 0x93D) & 1)) I32(opponent + HAR_SPEED_X) = away * ((U8(hit + MOVE_POWER) + 15) / 3) * 256;
    if (away * I32(opponent + HAR_SPEED_X) > 9 * 256) I32(opponent + HAR_SPEED_X) = away * 9 * 256;
    U8(har + 0x93D) |= 1;
}

/* A robot in the air moving into a wall stops, unless its flag 0x20 of +0x93D is set. */
static void har_stop_at_wall(gptr har, void (*wall_flash)(int32_t)) {
    wall_flash(I32(har + HAR_SPEED_X) >> 8);
    if (!(U8(har + 0x93D) & 0x20)) I32(har + HAR_SPEED_X) = 0;
}

/* Keep a robot between the walls (x = 20 and 299, or 300 on the ground). */
void har_clamp_to_arena(gptr har) {
    int32_t left = 20 << 8, right = (U8(har + HAR_FLAGS) & 0x80 ? 300 : 299) << 8;
    ICOUNT(21);
    if (U8(har + 0x942) & 0x80) return;
    if (I32(har + HAR_X) < left) {
        ICOUNT(22);
        har_push_opponent(har, left - I32(har + HAR_X), 1);
        I32(har + HAR_X) = left;
        if (!(U8(har + HAR_FLAGS) & 0x80) && I32(har + HAR_SPEED_X) < 0 && U8(har + HAR_STATE) != 9)
            ICOUNT(38), har_stop_at_wall(har, button20_start);
    }
    if (I32(har + HAR_X) > right) {
        ICOUNT(22);
        har_push_opponent(har, I32(har + HAR_X) - right, -1);
        I32(har + HAR_X) = right;
        if (!(U8(har + HAR_FLAGS) & 0x80) && I32(har + HAR_SPEED_X) > 0 && U8(har + HAR_STATE) != 9)
            ICOUNT(38), har_stop_at_wall(har, button21_start);
    }
}

static int32_t distance(gptr a, gptr b, uint32_t field) {
    int32_t d = I32(a + field) - I32(b + field);
    return (d < 0 ? -d : d) >> 8;
}

/* Two robots, at least one on the ground and neither with flag 0x10 (nor beaten: the pilots'
   +0x108), may not stand closer than 30 pixels unless the lower one's height (+0x8E4) separates
   them vertically: move both apart a pixel at a time. */
void hars_push_apart(gptr a, gptr b) {
    int32_t height = U8((I32(a + HAR_Y) < I32(b + HAR_Y) ? b : a) + 0x8E4);
    ICOUNT(19);
    if (!((U8(a + HAR_FLAGS) | U8(b + HAR_FLAGS)) & 0x80)) return;
    if (I16(U32(g_pilot1) + 0x108) < 0 || I16(U32(g_pilot2) + 0x108) < 0) return;
    for (;;) {
        ICOUNT(24);
        if (distance(a, b, HAR_X) >= 30 || distance(a, b, HAR_Y) >= height) return;
        if ((U8(a + HAR_FLAGS) | U8(b + HAR_FLAGS)) & 0x10) return;
        int32_t step = I32(a + HAR_X) < I32(b + HAR_X) ? -0x100 : 0x100;
        I32(a + HAR_X) += step;
        I32(b + HAR_X) -= step;
        har_clamp_to_arena(a);
        har_clamp_to_arena(b);
        IRQ_POLL_AT(0x1125Bu);
    }
}

/* Queue an input for a robot (bit 0 punch, bit 1 kick, direction in bits 4..7) unless it equals
   the last one queued. Inputs of a robot not controlled over the network go out as events, and
   the time of the last change of direction is kept at +0x44. */
void har_queue_input(gptr har, uint32_t input) {
    uint32_t count = U8(har + HAR_QUEUED);
    ICOUNT(34);
    if (count && !((U32(har + HAR_QUEUE + 4 * (count - 1)) ^ input) & 0xFF)) {
        ICOUNT(24);
        return;
    }
    ICOUNT(16);
    U32(har + HAR_QUEUE + 4 * count) = input;
    U8(har + HAR_QUEUED)++;
    if (U8(har + HAR_INPUT) == 9 || U8(g_playing)) return;
    gptr data = stack_alloc(4);
    U32(data) = input;
    event_send(2, U8(har + HAR_PLAYER), data);
    if ((U32(har + 0x34) ^ U32(data)) & 0xF0) U32(har + 0x44) = (uint32_t)get_ticks();
    stack_free(4);
    /* The original drops the oldest of 499 queued inputs here, which an 8-bit count never reaches. */
}

/* The same with left and right as seen by the robot. */
void har_queue_mirrored_input(gptr har, uint32_t input) {
    gptr state = stack_alloc(4);
    ICOUNT(12);
    U32(state) = input;
    har_mirror_direction(har, state);
    har_queue_input(har, U32(state));
    stack_free(4);
}

/* Enter a move's key sequence for a computer-controlled robot. Sequences are stored last key
   first: digits are directions on the numeric keypad, P and K punch and kick. */
void har_press_keys(gptr har, gptr keys) {
    /* Direction codes by digit. 7 gives the same as 8, unlike in the player's controls. */
    static const uint8_t direction[10] = {0, 0x60, 0x50, 0x40, 0x70, 0, 0x30, 0x80, 0x80, 0x20};
    uint8_t input = 0;
    ICOUNT(24 + 45);
    for (int32_t i = (int32_t)strlen(gstr(keys)) - 1; i >= 0; i--) {
        uint8_t key = U8(keys + i);
        ICOUNT(30);
        if (key == 'P') input |= 1;
        else if (key == 'K') input |= 2;
        else if (key >= '1' && key <= '9') input = (input & 0x0F) | direction[key - '0'];
        har_queue_mirrored_input(har, input);
    }
}

/* Checksum of a robot, to compare both sides of a network game or a recording with the game. */
uint32_t har_checksum(gptr har) {
    ICOUNT(556);
    static const struct { uint16_t offset, size; } fields[] = {
        {0x30, 2}, {0x906, 2}, {0x90, 4}, {0xD0, 1}, {0xB8, 4}, {0xBC, 4}, {0xC0, 4}, {0xC4, 4}, {0x8E2, 1}, {0x8E3, 1},
    };
    uint32_t sum = data_checksum(har_pilot(har) + 0x10A, 2);
    for (int32_t i = 0; i < MOVES; i++)
        if (U8(MOVE(har, i) + MOVE_FLAGS) & 0x40) sum ^= move_checksum(MOVE(har, i));
    for (unsigned i = 0; i < sizeof fields / sizeof *fields; i++) sum ^= data_checksum(har + fields[i].offset, fields[i].size);
    return sum;
}

/* Choose the scripts of a robot's moves at the start of a fight, by the parts bought for it in a
   tournament or the FIGHT MODE otherwise, and find out in which ticks each move can hit. */
void har_prepare_moves(gptr har) {
    enum { MOVE_EXTRA = 0x1A0 /* gptrs: alternative scripts */, NEVER = 500 };
    ICOUNT(35);
    gptr pilot = har_pilot(har);
    uint32_t hyper = U16(g_options) >> 5 & 1;
    U8(har + HAR_PUSHED) |= 8;                           /* no sounds and colours meanwhile */
    for (int32_t i = 0; i < MOVES; i++) {
        ICOUNT(9);
        gptr m = MOVE(har, i), extra = m + MOVE_EXTRA;
        if (!(U8(m + MOVE_FLAGS) & 0x40)) continue;
        ICOUNT(110);
        uint32_t part = U8(m + MOVE_PART);
        bool enhanced = part == 3 || part == 4 || part == 5 || move_category(m) == CAT_PROJECTILE;
        bool mode_script = enhanced && U32(extra + 4 * hyper) && strlen(gstr(U32(extra + 4 * hyper))) > 1;
        if (U8(g_match_kind) == 2 && mode_script) anim_set_script(m, U32(extra + 4 * hyper));
        if (U8(g_match_kind) != 2 && (part == 1 || part == 2)) {
            uint32_t level = part == 1 ? U16(pilot + 0x1C) >> 10 & 0x1F : U16(pilot + 0x1E) & 0x1F;      /* arm, leg speed */
            if (U32(extra + 4 * level)) anim_set_script(m, U32(extra + 4 * level));
        }
        if (U8(g_match_kind) == 1 && mode_script) anim_set_script(m, U32(extra + 4 * hyper));
        int32_t enhancements = U8(pilot + PILOT_ENHANCED + (uint32_t)I8(pilot + PILOT_MODEL));
        if (enhancements && enhanced)
            for (int32_t k = 0; k <= enhancements; k++) {
                ICOUNT(35);
                gptr script = U32(extra + 4 + 4 * (uint32_t)k);
                if (script && strlen(gstr(script)) > 2) anim_set_script(m, script);
            }

        U8(0x8726A) = (uint8_t)har_side(har);
        if (!U16(m + 8) && !U8(m + MOVE_POWER) && move_category(m) != 9) {       /* no collision points */
            U32(m + MOVE_LAST_HIT) = 0;
            U32(m + MOVE_FIRST_HIT) = NEVER;
            continue;
        }
        bool found = false;
        for (int32_t tick = 0; tick < I16(m + MOVE_TICKS) - 1; tick++) {
            ICOUNT(60);
            anim_run_script(m, tick);
            uint16_t hits = U16(TAG_COUNT);                /* the script says how many hits the move makes */
            if (hits) U8(m + MOVE_HITS_TOTAL) = (uint8_t)((U8(m + MOVE_HITS_TOTAL) & 0xF0) | (hits & 0x0F));
            gptr point = U32(m + MOVE_POINTS);
            for (int32_t k = 0; k < U16(m + 8) && !U16(TAG_HARMLESS); k++, point += 4) {
                ICOUNT(17);
                if (U16(point + 2) >> 10 != (U8(m + MOVE_FLAGS) & 0x1F)) continue;
                if (!found) I32(m + MOVE_FIRST_HIT) = tick;
                I32(m + MOVE_LAST_HIT) = tick;
                found = true;
                k = 300;                                 /* one is enough */
            }
            if (U32(0x84990) && I32(0x84990) - 2 > tick) tick = (int16_t)(U16(0x84990) - 2);      /* to the script's next letter */
        }
    }
    U8(har + HAR_PUSHED) &= 0xF7;
}

/* ---- what a robot can do, and what its player makes it do ------------------------------------- */

/* Work out the state of a robot at the start of a tick: where it is and what it may do. Moves can
   require bits of HAR_SITUATION: 0 = at a wall, 2 always, 3..: the arena, 12 always, 13 = Fire or Ice can
   be called (g_hidden_possible), 14 = the opponent is destroyed. */
void har_update_state(gptr har) {
    enum { WALL_LEFT_X = 21, WALL_RIGHT_X = 298, GROUND_Y = 190 };
    ICOUNT(260);
    gptr opponent = U32(har + HAR_OPPONENT), pilot = har_pilot(har), other_pilot = har_other_pilot(har), m = har_move(har);
    uint32_t state = U8(har + HAR_STATE);
    bool rehit = U8(g_options_hi) & 4;
    uint8_t *flags = &U8(har + HAR_FLAGS);

    U16(har + HAR_SITUATION) = 0x1004;
    U8(har + HAR_SIDE) |= HAR_BUSY;
    *flags &= (uint8_t)~(HAR_ON_GROUND | HAR_BLOCKING);
    U8(har + HAR_FLAGS3) &= 0xF7;
    if (I16(pilot + PILOT_HEALTH) < 0) I32(har + HAR_STUN) = I32(har + HAR_STUN_MAX) - 2;
    if (I32(har + HAR_STUN) < 0 && (U8(opponent + HAR_FLAGS) & HAR_THROWING)) I32(har + HAR_STUN) = 0;
    if ((uint16_t)arena_find_near_object(U32(g_buttons), har_side(har) ^ 1)) U8(har + HAR_FLAGS3) |= 8;
    if (U8(opponent + HAR_FLAGS) & HAR_THROWING) U8(har + HAR_FACING) &= 0x83;
    if (U8(g_hidden_possible)) U8(har + HAR_SITUATION + 1) |= 0x20;
    if (U8(other_pilot + PILOT_FLAGS) & 4) U8(har + HAR_SITUATION + 1) |= 0x40;
    if (I32(har + HAR_X) < WALL_LEFT_X << 8 || I32(har + HAR_X) > WALL_RIGHT_X << 8) U8(har + HAR_SITUATION) |= 1;
    U16(har + HAR_SITUATION) |= (uint16_t)(8u << (arena_base() & 31));
    if (U8(har + HAR_FACING) & 0x7C) *flags = (*flags & 0xF0) | 4;
    if (state == STATE_GET_UP) {
        U32(har + HAR_REELING) = 2;
        *flags = (*flags & 0xF0) | 7;
        U8(har + HAR_PUSHED) &= 0xFB;
    }
    if (state == STATE_STAND || state == STATE_CROUCH) U8(har + HAR_PUSHED) &= 0xFB;
    if ((state == STATE_BLOCK || state == STATE_BLOCK_LOW) && !U32(har + HAR_REELING)) *flags &= 0xF0;

    uint8_t direction_key = U8(m + MOVE_KEYS + 1);
    if (state == STATE_CROUCH || (direction_key >= '1' && direction_key <= '3')) U8(har + HAR_JUMP_FLAGS) |= 0x40;
    else U8(har + HAR_JUMP_FLAGS) &= 0xBF;

    if (I32(har + HAR_Y) >= GROUND_Y << 8 && !(U8(har + HAR_SIDE) & 4) && !U32(har + HAR_SPEED_Y)) {
        *flags |= HAR_ON_GROUND;
        if (U8(har + HAR_BONUS) & 1) *flags &= (uint8_t)~HAR_ON_GROUND;
    }

    /* Can it be hit? */
    *flags |= HAR_CAN_BE_HIT;
    if (state == STATE_HURT || state == STATE_GET_UP || ((U8(har + HAR_SIDE) & HAR_FLYING) && !rehit) ||
        I16(other_pilot + PILOT_HEALTH) < 0) {
        *flags &= (uint8_t)~HAR_CAN_BE_HIT;
        if (state != STATE_HURT) U16(har + HAR_IMMUNE) = 0xFFFF;
    }
    if (state == STATE_HURT && ((*flags & HAR_ON_GROUND) || rehit)) *flags |= HAR_CAN_BE_HIT;
    if (!(*flags & HAR_ON_GROUND)) {
        if (rehit && (U8(har_move(opponent) + MOVE_STATE) & 0x10) && (U8(har + HAR_SIDE) & HAR_FLYING))
            *flags &= (uint8_t)~HAR_CAN_BE_HIT;
        if (rehit && (U8(har + HAR_PUSHED) & 4)) *flags &= (uint8_t)~HAR_CAN_BE_HIT;
        if (I32(har + HAR_STUN) > I32(har + HAR_STUN_MAX) || I32(har + HAR_STUN) < 0) *flags &= (uint8_t)~HAR_CAN_BE_HIT;
    }

    U8(har + HAR_HEIGHT) = move_category(m) == CAT_LOW || state == STATE_BLOCK_LOW || state == STATE_CROUCH ? 30 : 55;
    if (state == STATE_STAND || state == STATE_CROUCH || (state == STATE_JUMP && (U8(har + HAR_SIDE) & HAR_MOVED)))
        U8(har + HAR_SIDE) &= (uint8_t)~HAR_BUSY;
    if (I32(har + HAR_STUN) < 0 || U32(g_fight_over)) U8(har + HAR_SIDE) |= HAR_BUSY;
    if (state == STATE_LOST) {
        U8(har + HAR_SIDE) |= HAR_BUSY;
        *flags |= HAR_ON_GROUND;
    }

    /* Holding the stick away from the opponent blocks. */
    uint8_t direction = U8(har + HAR_DIRECTION);
    if (direction == 7 || direction == 6) {
        int32_t x = I32(har + HAR_X), other = I32(opponent + HAR_X);
        if (har_faces_left(har) ? other - 4 * 256 < x : other + 4 * 256 >= x) *flags |= HAR_BLOCKING;
    }
    if ((direction == 7 || (direction == 3 && (U8(har + HAR_SIDE) & 0x40))) && move_category(har_move(opponent)) == CAT_JUMPING)
        *flags |= HAR_BLOCKING;
    if (U32(har + HAR_FROZEN)) *flags &= (uint8_t)~HAR_BLOCKING;

    if (move_category(m) == CAT_THROW && U8(m + MOVE_OBJECT) > U32(har + HAR_TICK)) {
        *flags |= HAR_THROWING;
        U8(opponent + HAR_FLAGS3) &= 0x7F;
        U8(har + HAR_FLAGS3) &= 0x7F;
    } else {
        *flags &= (uint8_t)~HAR_THROWING;
    }
    if (*flags & HAR_ON_GROUND) U8(har + HAR_LINKED) &= 0xEF;
    if (state == STATE_HURT && (U8(m + MOVE_FLAGS) & 0x1F) == 17) U8(har + HAR_LINKED) |= 0x10;
    if (I32(har + HAR_STUN) > I32(har + HAR_STUN_MAX)) U8(har + HAR_SIDE) |= HAR_BUSY;
}

/* Can the robot start move `move` now? */
uint32_t har_can_start(gptr har, int32_t move_arg) {
    ICOUNT(22);
    int32_t move = (int16_t)move_arg;
    gptr m = MOVE(har, move), opponent = U32(har + HAR_OPPONENT);
    if (!(U8(m + MOVE_FLAGS) & 0x40) || (U16(m + MOVE_STATE) & 0x7FE0)) return 0;
    ICOUNT(40);
    uint32_t category = move_category(m), state = U8(har + HAR_STATE), needs = U16(m + MOVE_NEEDS);
    uint32_t other_flags = U8(har_other_pilot(har) + PILOT_FLAGS);
    bool over = U32(g_fight_over);
    if (category == CAT_SCRAP) {
        ICOUNT(50);
        bool second = U8(har + HAR_FLAGS3) & 0x40;
        /* The last opponent of a one-player game (model 10) can't be scrapped. */
        if (!second && U8(U32(g_player2) + HAR_INPUT) == 5 && I8(U32(g_pilot2) + PILOT_MODEL) == 10 && U8(g_match_kind) != 1) return 0;
        if (I32(g_fight_over) < 21) return 0;
        if (U8(g_match_kind) == 2 && I16(second ? g_rounds_won2 : g_rounds_won1) <= (U16(g_options2) >> 1 & 3)) return 0;    /* not the last round */
        if (state == STATE_STAND || state == STATE_CROUCH) return 0;
        if ((other_flags & 2) && (move_category(har_move(har)) != CAT_SCRAP || U8(har + HAR_FOLLOW_UP) != move)) return 0;
        if (other_flags & 4) return 0;
    }
    if (category == CAT_DESTRUCTION && (other_flags & 4)) return 0;
    if (U8(har + HAR_FOLLOW_UP) == move && ((U16(har + HAR_SITUATION) & needs) == needs || needs == 2)) return 1;
    if (needs & 2) return 0;
    if (category != CAT_SCRAP && category != CAT_DESTRUCTION && over) return 0;
    if (I16(m + MOVE_TICKS) < 2) return 0;
    if (state == STATE_WON && (other_flags & 2)) return 0;
    if ((U16(har + HAR_SITUATION) & needs) != needs) return 0;
    if (!(U16(har + HAR_MAY_START) & 1u << (category & 31))) return 0;
    if (har_grounded(har) && state != STATE_JUMP) {
        if (category == CAT_LOW || category == CAT_MIDDLE || category == CAT_HIGH || category == CAT_PROJECTILE) return 1;
        if (category == CAT_THROW && har_grounded(opponent) && distance(opponent, har, HAR_X) < U8(m + MOVE_RANGE)) return 1;
    } else if (category == CAT_JUMPING && (U8(har + HAR_SIDE) & HAR_MOVED)) {
        return 1;
    }
    if (over && category == CAT_DESTRUCTION && (other_flags & 2)) return 1;
    return over && category == CAT_SCRAP;
}

/* Start the first move that the robot can start and whose keys were pressed. With `strict`, moves that
   are a button alone count only without a direction. */
static bool start_typed_move(gptr har, bool strict) {
    gptr opponent = U32(har + HAR_OPPONENT);
    for (int32_t i = 0; i < MOVES; i++) {
        ICOUNT(17);
        gptr m = MOVE(har, i);
        if (!har_can_start(har, i)) continue;
        ICOUNT(9);
        if (!har_input_matches(m, g_typed_keys)) continue;
        if (strict && strlen(gstr(m + MOVE_KEYS)) <= 1 && U8(har + HAR_DIRECTION)) continue;
        ICOUNT(35);
        U8(opponent + HAR_BLOCKED_STATE) = 0;
        if (move_category(m) == CAT_THROW && (U32(opponent + HAR_REELING) || har_immune(opponent, har_move(har)))) continue;
        har_start_move(har, (uint32_t)i);
        return true;
    }
    return false;
}

/* Start a jump: straight up, or forward or back with `side_speed`. */
static void start_jump(gptr har, int32_t height, bool super, int32_t side_speed, uint32_t direction_flags) {
    ICOUNT(25);
    U8(har + HAR_STATE) = STATE_JUMP;
    I32(har + HAR_SPEED_Y) = fixed_mul(I32(har + HAR_JUMP), height);
    if (direction_flags) I32(har + HAR_SPEED_X) = side_speed;
    U32(har + HAR_TICK) = 0;
    U8(har + HAR_SIDE) |= HAR_MOVED;
    U16(har + HAR_JUMP_FLAGS) = (uint16_t)((U16(har + HAR_JUMP_FLAGS) & 0xF87F) | direction_flags | super << 9);
}

/* Turn the input of this tick into walking, crouching, jumping or a move. */
void har_control(gptr har) {
    enum { GROUND_Y = 190, SUPER_JUMP_TIME = 7 };
    static const uint8_t mirrored[9] = {0, 1, 8, 7, 6, 5, 4, 3, 2};
    ICOUNT(70);
    /* The setting JUMP HEIGHT, in percent, as a factor; it changes how far a jump goes. */
    int32_t across = dbl_to_fixed(dbl_mul(dbl_from_int(I16(g_jump_height)), 0.01));
    if (U8(g_replay_flags) & 2) return;
    uint32_t direction = U8(har + HAR_BUTTONS) >> 4;
    bool left = har_faces_left(har);
    if (left && direction < 9) direction = mirrored[direction];
    U8(har + HAR_FLAGS3) &= 0x7F;
    if (U8(g_match_kind) == 1) across = 0x100;
    bool super = U8(har + HAR_CROUCH_TIME) < SUPER_JUMP_TIME;
    int32_t height = super ? 266 : 212;
    if (U32(har + HAR_FROZEN) || U8(har + HAR_STATE) == STATE_HURT) return;
    bool busy = U8(har + HAR_SIDE) & HAR_BUSY;
    if (!busy) U16(har + HAR_MAY_START) = 0xFFFF;
    if (left) across = -across;
    if (I32(g_fight_wait) > 0) return;

    if (direction >= 4 && direction <= 6 && !busy && har_grounded(har)) U8(har + HAR_STATE) = STATE_CROUCH;
    if (!busy && I16(har_other_pilot(har) + PILOT_HEALTH) >= 0) {
        ICOUNT(40);
        bool can_jump = I32(har + HAR_Y) >> 8 == GROUND_Y && !U8(har + HAR_JUMP_WAIT);
        bool held = U16(har + HAR_FLAGS6) & 0x4000;
        int32_t factor = fixed_mul(332, height), sign = left ? -1 : 1;
        if (direction == 1 && can_jump) {
            start_jump(har, height, super, 0, 0);
        } else if (direction == 2 && can_jump) {
            start_jump(har, height, super, fixed_mul(across, fixed_mul(I32(har + HAR_WALK_FORWARD), factor)), 0x100);
        } else if (direction == 8 && can_jump) {
            start_jump(har, height, super, -fixed_mul(across, fixed_mul(I32(har + HAR_WALK_BACK), factor)), 0x80);
        } else if (direction == 3 && har_grounded(har) && !(U8(har + HAR_READY) & 1)) {
            if (!held) I32(har + HAR_X) += sign * I32(har + HAR_WALK_FORWARD);
            U8(har + HAR_FLAGS3) |= 0x80;
        } else if (direction == 7 && har_grounded(har)) {
            if (!held) I32(har + HAR_X) -= sign * I32(har + HAR_WALK_BACK);
            U8(har + HAR_FLAGS3) |= 0x80;
        }
    }

    if (I32(har + HAR_STUN) >= 0 && (U8(har + HAR_BUTTONS) & 3)) {
        ICOUNT(60);
        U8(g_typed_keys) = U8(har + HAR_BUTTONS) & 1 ? 'P' : 'K';
        gmemcpy(g_typed_keys + 1, har + HAR_HISTORY, 19);
        uint32_t state = U8(har + HAR_STATE);
        bool any = state == STATE_STAND || state == STATE_CROUCH || !har_grounded(har) || U32(g_fight_over);
        if (!start_typed_move(har, true) && any) start_typed_move(har, false);
    }
    U8(har + HAR_READY) &= 0xFE;
}

/* Take in the inputs queued since the last tick: buttons pressed in any of them count, the last
   direction stays, and each new one, or one held for HAR_DIR_REPEAT ticks, joins the history that
   moves are compared with. */
void har_read_inputs(gptr har) {
    enum { HISTORY = 20 };
    ICOUNT(27);
    uint32_t buttons = 0;
    U32(har + HAR_DIR_TIME)++;
    uint32_t count = U8(har + HAR_QUEUED);
    if (!count) return;
    ICOUNT(20);
    for (uint32_t i = 0; i < count; i++) {
        ICOUNT(75);
        gptr queued = har + HAR_QUEUE + 4 * i;
        U32(har + HAR_BUTTONS) = U32(queued);
        buttons |= U32(queued) & 0x0F;
        har_mirror_direction(har, queued);
        uint32_t direction = U8(queued) >> 4;
        if (direction != U32(har + HAR_DIR_LAST) || I16(har + HAR_DIR_REPEAT) <= I32(har + HAR_DIR_TIME)) {
            U32(har + HAR_DIR_TIME) = 0;
            U32(har + HAR_DIR_LAST) = direction;
            if (direction < 9) {
                ICOUNT(7 * HISTORY);
                gmemcpy(har + HAR_HISTORY + 1, har + HAR_HISTORY, HISTORY - 1);
                U8(har + HAR_HISTORY) = (uint8_t)"589632147"[direction];
            }
        }
        U8(har + HAR_DIRECTION) = (uint8_t)direction;
        if (direction >= 4 && direction <= 6) U8(har + HAR_CROUCH_TIME) = 0;
    }
    U8(har + HAR_QUEUED) = 0;
    U8(har + HAR_BUTTONS) |= (uint8_t)buttons;
}

static void step_towards(gptr value, int32_t target) { ICOUNT(13), I32(value) += target > I32(value) ? 1 : -1; }

/* From time to time, as often as the pilot's PILOT_RECOVER says, let the values that the computer chooses
   moves by go a step back to the pilot's own (see har_init_move_values and har_wear_move). */
void har_recover_moves(gptr har) {
    ICOUNT(35);
    gptr pilot = har_pilot(har);
    I32(har + HAR_AI_RECOVER) = flt_to_int(flt_add(flt_from_int(I32(har + HAR_AI_RECOVER)), FLT(pilot + PILOT_RECOVER)));
    if (I32(har + HAR_AI_RECOVER) <= 1) return;
    /* A category without a value of its own takes the last one used, at first whatever the caller had
       in DI, as in the original. */
    int16_t target = (int16_t)DI;
    for (int32_t i = FIRST_ATTACK; i < MOVES; i++) {
        gptr m = MOVE(har, i);
        ICOUNT(8);
        if (!(U8(m + MOVE_FLAGS) & 0x40)) continue;
        ICOUNT(24);
        switch (move_category(m)) {
        case CAT_THROW: target = I16(pilot + PILOT_LIKES); break;
        case CAT_SPECIAL: target = I16(pilot + PILOT_LIKES + 2); break;
        case CAT_JUMPING: target = I16(pilot + PILOT_LIKES + 4); break;
        case CAT_LOW: target = I16(pilot + PILOT_LIKES + 6); break;
        case CAT_HIGH: target = I16(pilot + PILOT_LIKES + 8); break;
        case CAT_MIDDLE: target = I16(pilot + PILOT_LIKES + 10); break;
        }
        I32(m + MOVE_VALUE) += target < I32(m + MOVE_VALUE) ? -1 : 1;
    }
    step_towards(har + HAR_AI_FORWARD, I16(pilot + PILOT_LIKES_FORWARD));
    step_towards(har + HAR_AI_BACK, I16(pilot + PILOT_LIKES_BACK));
    step_towards(har + HAR_AI_JUMPS, I16(pilot + PILOT_LIKES_JUMPS));
    I32(har + HAR_AI_RECOVER)--;
}
